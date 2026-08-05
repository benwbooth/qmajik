#include "gstate.h"
/* Three-cycle map-cell blink recovered from MAJIK.EXE. */

struct blink_actor;

/* One drawn character cell: glyph plus its seen/changed flag byte
   (catalog section 10; CHANGED_BIT is 1). */
/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
struct blink_shared_state {
    unsigned char dgroup_head[10];      /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;   /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                     /* +0x0c: map-view squares across */
    int view_height;                    /* +0x0e: map-view squares down */
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];               /* +0x10: per-direction column deltas */
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];                  /* +0x24: per-direction row deltas */
    int direction_pairs[QMAJIK_DIRECTION_PAIR_WORDS];            /* +0x38: direction-walk word pairs (see gridcalc.c) */
    unsigned char glyph_echo;           /* +0x60: one-character string glyphs are drawn through */
    unsigned char glyph_echo_end;       /* +0x61: its terminator */
    int glyph_help_prefix_words[5];            /* +0x62: ten-byte help-table prefix after the glyph word */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    char far *help_and_message_pointers[36];          /* +0x6e: help pointers and message-string storage */
    int help_and_message_tail_word;                /* +0xfe: final word in the help/message storage region */
    void far *run_image;                /* +0x100: run image / wipe tile */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte entries */
    void far *reserved_runtime_pointer;     /* +0x10c: mapped pointer slot; no reader recovered */
    long wipe_image;                    /* +0x110: saved square image the view is repaired with */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES];   /* +0x118: view transition words through scroll margin */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    char event_allocator_state[QMAJIK_EVENT_ALLOCATOR_STATE_BYTES];   /* +0x122: event free-list head and allocator state */
    int shown_top;                      /* +0x129: last-drawn view corner */
    int shown_left;                     /* +0x12b */
    char event_queue_prefix[QMAJIK_EVENT_QUEUE_STATE_BYTES];      /* +0x12d: state immediately before the event-queue head */
    void far *event_queue;              /* +0x131: event/holder list head */
    void far *focus_actor;              /* +0x135: actor the running action applies to */
    int message_line;                   /* +0x139: which message line is next */
    qmajik_display_grid_row far *screen_cells; /* +0x13b: the drawn character grid */
    long creatures_alive;               /* +0x13f */
    struct blink_actor far *hero;       /* +0x143: the hero (player) pointer */
};

#define shared_blink_state \
    (*(struct blink_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char video_class;
/* Display-constants words around the public video_class: square pixel
   width at +26, text draw mode at +40, square pixel height at +50 (the
   same offsets redraw.c and relocate.c use). */
#define blink_cell_width \
    (*(unsigned int far *)(&video_class + 26U))
#define blink_draw_mode \
    (*(int far *)(&video_class + 40U))
#define blink_cell_height \
    (*(unsigned int far *)(&video_class + 50U))
extern int can_see_coordinate();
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

    if (can_see_coordinate(shared_blink_state.hero,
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
