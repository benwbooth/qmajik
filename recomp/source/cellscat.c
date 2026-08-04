#include "gstate.h"
/* Star-shaped blast with sparks recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. */
struct scatter_map_cell {
    int floor_slot;    /* +0x00: indexes the floor list table at 0x40ACA */
    int creature_slot; /* +0x02: indexes the creature list table at 0x40ACE */
    int room_slot;     /* +0x04: indexes the record list table at 0x40AD2 */
    int terrain;       /* +0x06: square kind (2 marked, 3 walled, 6 plain, 8 carved) */
};

typedef struct scatter_map_cell scatter_map_row[50];

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): the blast uses the step tables, the grid pointer
   and the dungeon level. */
struct scatter_shared_state {
    char dgroup_prefix[10];    /* the ten runtime bytes before the first C data object (gstate.h) */
    int chosen_rubble_glyph;   /* +0x0a: the level's rubble glyph word (0x4057A) */
    int view_width;            /* +0x0c: (0x4057C) */
    int view_height;           /* +0x0e: (0x4057E) */
    int column_steps[10];      /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];         /* +0x24: per-direction row deltas (0x40594) */
    char direction_ring[40];   /* +0x38: the direction ring pairs mapfeat walks (0x405A8) */
    char glyph_echo[12];       /* +0x60: one-character glyph/echo string; extent undetermined */
    int map_showing;           /* +0x6c: zero until the dungeon view is on screen (0x405DC) */
    char spare_state[0x92];    /* +0x6e: undetermined game-state bytes */
    void far *wipe_tile;       /* +0x100: (0x40670) */
    void far *region_buffer;   /* +0x104: (0x40674) */
    scatter_map_row far *grid; /* +0x108: the 100x50 map grid (0x40678) */
    char spare_pointer[4];     /* +0x10c: undetermined (0x4067C) */
    void far *wipe_image;      /* +0x110: (0x40680) */
    int view_top;              /* +0x114: (0x40684) */
    int view_left;             /* +0x116: (0x40686) */
    char spare_words[6];       /* +0x118: undetermined */
    int game_clock;            /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;         /* +0x120: "DunLev" (0x40690) */
};

#define scatter_shared \
    (*(struct scatter_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int __abs__(int value);
extern int random_scatter_below(int limit);
extern int position_in_bounds(int row, int column);
extern int mark_cell_six();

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
int scatter_cells_around(int center_row, int center_column)
{
    int spark_index;
    int hit_something;
    int radius;
    int along_the_axes;
    int throws_sparks;
    int direction;
    register int row_delta;
    register int column_delta;

    if (random_scatter_below(20) < 11)
        along_the_axes = 0;
    else
        along_the_axes = 1;
    if (random_scatter_below(20) < 11)
        throws_sparks = 0;
    else
        throws_sparks = 1;

    hit_something = 0;
    radius = random_scatter_below(5) + 4;
    for (row_delta = radius * -1; row_delta < radius; ++row_delta) {
        for (column_delta = radius * -1;
             column_delta < radius; ++column_delta) {
            if (column_delta < 2 && column_delta > -2 &&
                row_delta < 2 && row_delta > -2) {
                if (scatter_shared
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain == 2)
                    hit_something = 1;
                if (scatter_shared
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain != 2)
                    mark_cell_six(row_delta + center_row,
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
                            .terrain == 2)
                        hit_something = 1;
                    if (scatter_shared
                            .grid[row_delta + center_row]
                                 [column_delta + center_column]
                            .terrain != 2)
                        mark_cell_six(row_delta + center_row,
                                          column_delta + center_column,
                                          scatter_shared.dungeon_level);
                }
            } else if (row_delta == 0 || column_delta == 0) {
                if (scatter_shared
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain == 2)
                    hit_something = 1;
                if (scatter_shared
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain != 2)
                    mark_cell_six(row_delta + center_row,
                                      column_delta + center_column,
                                      scatter_shared.dungeon_level);
            }

            if (throws_sparks != 0) {
                for (spark_index = 0; spark_index < 2;
                     ++spark_index) {
                    do {
                        direction = random_scatter_below(9);
                    } while (direction == 5);
                    while (position_in_bounds(
                               center_row + row_delta +
                                   scatter_shared.row_steps[direction],
                               center_column + column_delta +
                                   scatter_shared.column_steps[direction]) ==
                           0) {
                        do {
                            direction = random_scatter_below(9);
                        } while (direction == 5);
                    }
                    mark_cell_six(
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
