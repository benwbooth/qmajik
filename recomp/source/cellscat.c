#include "gstate.h"
/* Star-shaped blast with sparks recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. */
typedef struct qmajik_map_cell scatter_map_row[QMAJIK_MAP_COLUMNS];

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): the blast uses the step tables, the grid pointer
   and the dungeon level. */
struct scatter_shared_state {
    char dgroup_prefix[QMAJIK_DGROUP_PREFIX_BYTES]; /* runtime prefix before the first C object */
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
    scatter_map_row far *grid; /* +0x108: the 100x50 map grid (0x40678) */
    char reserved_runtime_pointer[4]; /* +0x10c: mapped pointer slot; no reader recovered */
    void far *wipe_image;      /* +0x110: (0x40680) */
    int view_top;              /* +0x114: (0x40684) */
    int view_left;             /* +0x116: (0x40686) */
    char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES];       /* +0x118: view transition words through the scroll margin */
    int game_clock;            /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;         /* +0x120: "DunLev" (0x40690) */
};

#define scatter_shared \
    (*(struct scatter_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int __abs__(int operand);
extern int random_scatter_below(int limit);
extern int position_in_bounds(int row, int column);
extern int reset_square();

/* Blast the squares around a point (MAJIK+0x08DE5; the shims'
   blast_around, the mapall TU's carve_spoke_room). The shape is rolled:
   the three-by-three core always goes - and is reset without a bounds
   check, exactly as the original does it - then one coin decides
   whether the blast runs out along the axes or the diagonals (an X or a
   cross, never both), over a reach of d5+4. A second coin has every
   in-bounds square throw two sparks into neighbouring squares (d9
   direction, the middle rerolled; a spark that would land off the map
   is rerolled rather than dropped). Already-marked squares (kind 2)
   set the answer without being rewritten. */
int blast_around(int center_row, int center_column)
{
    int spark_index;
    int hit_something;
    int radius;
    int along_the_axes;
    int throws_sparks;
    int direction;
    register int row_delta;
    register int column_delta;

    if (random_scatter_below(QMAJIK_STAR_SHAPE_ROLL_FACES) <
            QMAJIK_STAR_AXES_ROLL_UNDER)
        along_the_axes = 0;
    else
        along_the_axes = 1;
    if (random_scatter_below(QMAJIK_STAR_SHAPE_ROLL_FACES) <
            QMAJIK_STAR_SPARK_ROLL_UNDER)
        throws_sparks = 0;
    else
        throws_sparks = 1;

    hit_something = 0;
    radius = random_scatter_below(QMAJIK_STAR_RADIUS_ROLL_FACES) +
        QMAJIK_STAR_RADIUS_BASE;
    for (row_delta = radius * -1; row_delta < radius; ++row_delta) {
        for (column_delta = radius * -1;
             column_delta < radius; ++column_delta) {
            if (column_delta < QMAJIK_STAR_CORE_LIMIT &&
                column_delta > -QMAJIK_STAR_CORE_LIMIT &&
                row_delta < QMAJIK_STAR_CORE_LIMIT &&
                row_delta > -QMAJIK_STAR_CORE_LIMIT) {
                if (scatter_shared
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain == QMAJIK_TERRAIN_OCCUPIED)
                    hit_something = 1;
                if (scatter_shared
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain != QMAJIK_TERRAIN_OCCUPIED)
                    reset_square(row_delta + center_row,
                                      column_delta + center_column,
                                      scatter_shared.dungeon_level);
            }

            if (position_in_bounds(row_delta + center_row,
                                           column_delta + center_column) == 0)
                continue;

            if (along_the_axes == 0) {
                if (__abs__(row_delta) == __abs__(column_delta)) {
                    if (scatter_shared
                            .grid[row_delta + center_row]
                                 [column_delta + center_column]
                            .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    if (scatter_shared
                            .grid[row_delta + center_row]
                                 [column_delta + center_column]
                            .terrain != QMAJIK_TERRAIN_OCCUPIED)
                        reset_square(row_delta + center_row,
                                          column_delta + center_column,
                                          scatter_shared.dungeon_level);
                }
            } else if (row_delta == 0 || column_delta == 0) {
                if (scatter_shared
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain == QMAJIK_TERRAIN_OCCUPIED)
                    hit_something = 1;
                if (scatter_shared
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain != QMAJIK_TERRAIN_OCCUPIED)
                    reset_square(row_delta + center_row,
                                      column_delta + center_column,
                                      scatter_shared.dungeon_level);
            }

            if (throws_sparks != 0) {
                for (spark_index = 0;
                     spark_index < QMAJIK_STAR_SPARKS_PER_SQUARE;
                     ++spark_index) {
                    do {
                        direction = random_scatter_below(
                            QMAJIK_STAR_DIRECTION_ROLL_FACES);
                    } while (direction == QMAJIK_DIRECTION_CENTER);
                    while (position_in_bounds(
                               center_row + row_delta +
                                   scatter_shared.row_steps[direction],
                               center_column + column_delta +
                                   scatter_shared.column_steps[direction]) ==
                           0) {
                        do {
                            direction = random_scatter_below(
                                QMAJIK_STAR_DIRECTION_ROLL_FACES);
                        } while (direction == QMAJIK_DIRECTION_CENTER);
                    }
                    reset_square(
                        center_row + row_delta +
                            scatter_shared.row_steps[direction],
                        center_column + column_delta +
                            scatter_shared.column_steps[direction],
                        scatter_shared.dungeon_level);
                }
            }
        }
    }
    return hit_something;
}
