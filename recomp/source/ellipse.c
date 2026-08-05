#include "gstate.h"
/* Close circular blast (three to six squares) recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. */
typedef struct qmajik_map_cell ellipse_row[QMAJIK_MAP_COLUMNS];

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the grid pointer and the dungeon level are
   read here. */
struct ellipse_shared_state {
    char dgroup_prefix[10];    /* the ten runtime bytes before the first C data object (gstate.h) */
    int chosen_rubble_glyph;   /* +0x0a: the level's rubble glyph word (0x4057A) */
    int view_width;            /* +0x0c: (0x4057C) */
    int view_height;           /* +0x0e: (0x4057E) */
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];      /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];         /* +0x24: per-direction row deltas (0x40594) */
    char direction_ring[40];   /* +0x38: the direction ring pairs mapfeat walks (0x405A8) */
    char glyph_echo[QMAJIK_GLYPH_ECHO_BYTES]; /* +0x60: one-character glyph string */
    char glyph_help_prefix[QMAJIK_GLYPH_HELP_PREFIX_BYTES]; /* +0x62: help-table prefix */
    int map_showing;           /* +0x6c: zero until the dungeon view is on screen (0x405DC) */
    char help_and_message_storage[QMAJIK_HELP_MESSAGE_STORAGE_BYTES];    /* +0x6e: help pointers and message-string storage */
    void far *wipe_tile;       /* +0x100: (0x40670) */
    void far *region_buffer;   /* +0x104: (0x40674) */
    ellipse_row far *grid;     /* +0x108: the 100x50 map grid (0x40678) */
    char reserved_runtime_pointer[4]; /* +0x10c: mapped pointer slot; no reader recovered */
    void far *wipe_image;      /* +0x110: (0x40680) */
    int view_top;              /* +0x114: (0x40684) */
    int view_left;             /* +0x116: (0x40686) */
    char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES];       /* +0x118: view transition words through the scroll margin */
    int game_clock;            /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;         /* +0x120: "DunLev" (0x40690) */
};

#define ellipse_shared \
    (*(struct ellipse_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int rand(void);
extern int ellipse_random_below(int limit);
extern int position_in_bounds(int row, int column);
extern int reset_square();
extern int set_square_kind();

/* Blast a small circle around a point (MAJIK+0x087E9; the shims'
   blast_close_circle, the mapall TU's carve_small_circular_room).
   Reach is d4+3; one quadrant is walked and mirrored into four,
   resetting every square inside to plain and noting already-marked
   squares (kind 2). The spread only stretches the column loop's bound -
   the squared-distance test still cuts at the radius, so the shape
   stays a circle - and, like the density roll, is otherwise only read
   by the scatter block at the end, which is dead in the original: its
   guard is read after the loop indices have passed their bounds. Both
   rolls still move the shared generator on, which is why they are
   kept. */
int blast_close_circle(int center_row, int center_column)
{
    int radius;
    int would_scatter;
    int spread;
    int hit_something;
    register int row_delta;
    register int column_delta;

    radius = rand() % 4 + 3;
    hit_something = 0;
    if (rand() % 30 < ellipse_shared.dungeon_level)
        would_scatter = 1;
    else
        would_scatter = 0;
    spread = ellipse_random_below(3) + 2;

    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0;
             column_delta <= spread * radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (position_in_bounds(center_row + row_delta,
                                           center_column + column_delta)) {
                    if (ellipse_shared.grid[center_row + row_delta]
                                            [center_column + column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                           center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                           center_column + column_delta)) {
                    if (ellipse_shared.grid[center_row - row_delta]
                                            [center_column + column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                           center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row + row_delta,
                                           center_column - column_delta)) {
                    if (ellipse_shared.grid[center_row + row_delta]
                                            [center_column - column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                           center_column - column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                           center_column - column_delta)) {
                    if (ellipse_shared.grid[center_row - row_delta]
                                            [center_column - column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                           center_column - column_delta, 0);
                }
            }
        }
    }

    /* Dead in the original: both loop indices have passed their bounds
       by the time this guard is read. */
    if (would_scatter == 1 && row_delta < radius &&
        column_delta < spread * radius) {
        if (position_in_bounds(center_row + row_delta,
                                   center_column + column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row + row_delta,
                                  center_column + column_delta, 8, 0);
        if (position_in_bounds(center_row - row_delta,
                                   center_column + column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row - row_delta,
                                  center_column + column_delta, 8, 0);
        if (position_in_bounds(center_row + row_delta,
                                   center_column - column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row + row_delta,
                                  center_column - column_delta, 8, 0);
        if (position_in_bounds(center_row - row_delta,
                                   center_column - column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row - row_delta,
                                  center_column - column_delta, 8, 0);
    }
    return hit_something;
}
