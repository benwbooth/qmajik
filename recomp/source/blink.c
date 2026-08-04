#include "gstate.h"
/* Three-cycle map-cell blink recovered from MAJIK.EXE. */

struct blink_actor;

/* One drawn character cell: glyph plus its seen/changed flag byte
   (catalog section 10; CHANGED_BIT is 1). */
struct blink_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct blink_row {
    struct blink_cell cells[50];
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
struct blink_shared_state {
    unsigned char dgroup_head[10];      /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;   /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                     /* +0x0c: map-view squares across */
    int view_height;                    /* +0x0e: map-view squares down */
    int column_steps[10];               /* +0x10: per-direction column deltas */
    int row_steps[10];                  /* +0x24: per-direction row deltas */
    int direction_pairs[20];            /* +0x38: direction-walk word pairs (see gridcalc.c) */
    unsigned char glyph_echo;           /* +0x60: one-character string glyphs are drawn through */
    unsigned char glyph_echo_end;       /* +0x61: its terminator */
    int spare_view_words[5];            /* +0x62: role unrecorded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    char far *state_texts[36];          /* +0x6e: far pointers into the state string block */
    int spare_text_word;                /* +0xfe: role unrecorded */
    void far *run_image;                /* +0x100: run image / wipe tile */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte entries */
    void far *spare_pointer;            /* +0x10c: role unrecorded */
    long wipe_image;                    /* +0x110: saved square image the view is repaired with */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    char spare_clock_bytes[6];          /* +0x118: role unrecorded */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    char spare_level_bytes[7];          /* +0x122: role unrecorded */
    int shown_top;                      /* +0x129: last-drawn view corner */
    int shown_left;                     /* +0x12b */
    char spare_shown_bytes[4];          /* +0x12d: role unrecorded */
    void far *event_queue;              /* +0x131: event/holder list head */
    void far *focus_actor;              /* +0x135: actor the running action applies to */
    int message_line;                   /* +0x139: which message line is next */
    struct blink_row far *screen_cells; /* +0x13b: the drawn character grid */
    long creatures_alive;               /* +0x13f */
    struct blink_actor far *hero;       /* +0x143: the hero (player) pointer */
};

#define shared_blink_state \
    (*(struct blink_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char display_mode;
/* Display-constants words around the public display_mode: square pixel
   width at +26, text draw mode at +40, square pixel height at +50 (the
   same offsets redraw.c and relocate.c use). */
#define blink_cell_width \
    (*(unsigned int far *)(&display_mode + 26U))
#define blink_draw_mode \
    (*(int far *)(&display_mode + 40U))
#define blink_cell_height \
    (*(unsigned int far *)(&display_mode + 50U))
extern int path_reaches_coordinate();
extern int position_is_in_view(int row, int column);
extern void putimage();
extern void moveto(int x, int y);
extern void draw_game_text(int mode, char far *character);

/* Flash `character` over the map square three times when the hero can see
   it and it is inside the view, repainting the saved square image and the
   real glyph between flashes; the empty 16000-count loops pace the blink. */
int blink_map_position(unsigned char character, register int row,
                       register int column)
{
    int cycle;
    int delay;

    if (path_reaches_coordinate(shared_blink_state.hero,
                                  row, column) != 0 &&
        position_is_in_view(row, column) == 1) {
        for (cycle = 0; cycle < 3; ++cycle) {
            putimage(
                (row - shared_blink_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_blink_state.view_left + 1) *
                    blink_cell_height,
                shared_blink_state.wipe_image, 0);
            moveto(
                (row - shared_blink_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_blink_state.view_left + 1) *
                    blink_cell_height);
            shared_blink_state.glyph_echo = character;
            draw_game_text(blink_draw_mode,
                                 &shared_blink_state.glyph_echo);
            for (delay = 1; delay <= 16000; ++delay) {
            }

            putimage(
                (row - shared_blink_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_blink_state.view_left + 1) *
                    blink_cell_height,
                shared_blink_state.wipe_image, 0);
            moveto(
                (row - shared_blink_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_blink_state.view_left + 1) *
                    blink_cell_height);
            if ((shared_blink_state.glyph_echo =
                     shared_blink_state.screen_cells[row]
                         .cells[column].glyph) != ' ')
                draw_game_text(0,
                                     &shared_blink_state.glyph_echo);
            for (delay = 1; delay <= 16000; ++delay) {
            }
        }
    }
    return 0;
}
