#include "gstate.h"
/* Random actor phase-away relocation recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3). */
struct phase_actor {
    struct phase_actor far *next;     /* +0x00: pool-record chain */
    struct phase_actor far *previous; /* +0x04 */
    void far *effects;                /* +0x08: the creature's effect chain */
    void far *target;                 /* +0x0c: actor link (chase target) */
    void far *quarry;                 /* +0x10: what it has fixed on */
    void far *stats;                  /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;            /* +0x18: role unrecorded */
    void far *slots;                  /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;            /* +0x20: role unrecorded */
    int stored_moves;                 /* +0x24: banked turn credit */
    unsigned char variant;            /* +0x26: variant template index */
    unsigned char kind_index;         /* +0x27: creature-kind index */
    unsigned char level;              /* +0x28 */
    unsigned char armour;             /* +0x29 */
    unsigned char shield;             /* +0x2a */
    unsigned char row;                /* +0x2b: the square it stands on */
    unsigned char column;             /* +0x2c */
    unsigned char state_flags;        /* +0x2d: hunting/asleep/confused/... bits */
    unsigned char glyph;              /* +0x2e: display code */
    unsigned char temperament;        /* +0x2f: chase-ladder rank */
    unsigned char modes;              /* +0x30: second flags byte; bit 4 cleared on arrival */
};

/* One drawn character cell: glyph plus its seen/changed flag byte. */
struct phase_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct phase_display_cell phase_display_row[50];

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
struct phase_shared_state {
    unsigned char dgroup_head[10];       /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;    /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                      /* +0x0c: map-view squares across */
    int view_height;                     /* +0x0e: map-view squares down */
    int column_steps[10];                /* +0x10: per-direction column deltas */
    int row_steps[10];                   /* +0x24: per-direction row deltas */
    int direction_pairs[20];             /* +0x38: direction-walk word pairs (see gridcalc.c) */
    unsigned char glyph_echo;            /* +0x60: one-character string glyphs are drawn through */
    unsigned char glyph_echo_end;        /* +0x61: its terminator */
    int spare_view_words[5];             /* +0x62: role unrecorded */
    int map_showing;                     /* +0x6c: zero until the dungeon view is on screen */
    char far *state_texts[36];           /* +0x6e: far pointers into the state string block */
    int spare_text_word;                 /* +0xfe: role unrecorded */
    void far *run_image;                 /* +0x100: run image / wipe tile */
    void far *region_buffer;             /* +0x104 */
    void far *grid;                      /* +0x108: the 100x50 grid of 8-byte entries */
    void far *spare_pointer;             /* +0x10c: role unrecorded */
    void far *wipe_image;                /* +0x110: saved square image the view is repaired with */
    int view_top;                        /* +0x114: map corner the view shows */
    int view_left;                       /* +0x116 */
    char spare_clock_bytes[6];           /* +0x118: role unrecorded */
    int game_clock;                      /* +0x11e: the turn counter */
    int dungeon_level;                   /* +0x120 */
    char spare_level_bytes[7];           /* +0x122: role unrecorded */
    int shown_top;                       /* +0x129: last-drawn view corner */
    int shown_left;                      /* +0x12b */
    char spare_shown_bytes[4];           /* +0x12d: role unrecorded */
    void far *event_queue;               /* +0x131: event/holder list head */
    void far *focus_actor;               /* +0x135: actor the running action applies to */
    int message_line;                    /* +0x139: which message line is next */
    phase_display_row far *screen_cells; /* +0x13b: the drawn character grid */
    long creatures_alive;                /* +0x13f */
    struct phase_actor far *hero;        /* +0x143: the hero (player) pointer */
};

/* Partial view of the display-constants block ahead of the public
   display_mode word: square pixel width at display_mode+26 and height at
   display_mode+50 (the offsets blink.c and redraw.c also use). */
struct phase_screen_state {
    unsigned char option_block[0x971];   /* option/display data ahead of the mode word */
    int mode;                            /* +0x971: the display-mode word itself */
    char mode_tail[0x18];                /* +0x973: role unrecorded */
    unsigned int cell_width;             /* +0x98b: square pixel width */
    char width_tail[12];                 /* +0x98d: role unrecorded */
    int draw_mode;                       /* +0x999: text draw mode */
    char draw_tail[8];                   /* +0x99b: role unrecorded */
    unsigned int cell_height;            /* +0x9a3: square pixel height */
};

#define phase_shared (*(struct phase_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define phase_screen                                                \
    (*(struct phase_screen_state far *)                              \
         ((unsigned char far *)&display_mode - 2417U))
extern int random_below(int upper);

static char phase_message[] = "you phase away";

/* Teleport the actor to a random accepting square within ten rows and
   columns: detach it (repainting a phasing hero's old square from the
   saved image), clear mode bit 4, place it, and re-center a phasing
   hero's view. */
int phase_actor_away(struct phase_actor far *actor)
{
    int selected_row;
    int selected_column;
    int display_code;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    play_sound_effect(13);
    detach_actor_from_cell(actor);

    if (phase_shared.hero == actor) {
        moveto(
            (row - phase_shared.view_top + 1) * phase_screen.cell_width,
            (column - phase_shared.view_left + 1) *
                phase_screen.cell_height);
        display_code = map_cell_glyph(row, column);
        if (position_is_in_view(row, column) != 0) {
            putimage(
                (row - phase_shared.view_top + 1) * phase_screen.cell_width,
                (column - phase_shared.view_left + 1) *
                    phase_screen.cell_height,
                phase_shared.wipe_image, 0);
            phase_shared.glyph_echo = (unsigned char)display_code;
            draw_game_text(0, &phase_shared.glyph_echo);
        }
        write_message_line(phase_message);
        phase_shared.screen_cells[row][column].glyph =
            (unsigned char)display_code;
    }

    phase_shared.screen_cells[row][column].flags |= 1;
    selected_row = selected_column = -1;
    while (abs(selected_row - row) > 10 ||
           abs(selected_column - column) > 10 ||
           position_in_bounds(selected_row, selected_column) == 0 ||
           cell_accepts_object(selected_row, selected_column) == 0) {
        selected_row = random_below(100);
        selected_column = random_below(50);
    }

    actor->modes &= 0xfb;
    place_cell_payload(selected_row, selected_column, actor);
    if (phase_shared.hero == actor) {
        if (record_is_in_view(phase_shared.hero) == 0)
            adjust_scrolling_view(
                phase_shared.hero->row,
                phase_shared.hero->column,
                0, 4, phase_shared.hero->glyph);
        refresh_actor_view_edges(actor);
    }
    return 1;
}
