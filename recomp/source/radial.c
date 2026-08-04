#include "gstate.h"
/* Two-pass circular blast (flash ring around a carved core) recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. */
struct radial_cell {
    int floor_slot;    /* +0x00: indexes the floor list table at 0x40ACA */
    int creature_slot; /* +0x02: indexes the creature list table at 0x40ACE */
    int room_slot;     /* +0x04: indexes the record list table at 0x40AD2 */
    int terrain;       /* +0x06: square kind (2 marked, 3 walled, 6 plain, 8 carved) */
};

typedef struct radial_cell radial_row[50];

#define radial_map \
    (*(radial_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
extern int rand(void);
extern int position_in_bounds(int row, int column);
extern int mark_cell_six();
extern int set_cell_kind();

/* Blast a circle around a point (MAJIK+0x083A2; the shims'
   blast_circle, the mapall TU's carve_disk_with_pillars). Two passes
   over two radii, each walking one quadrant and mirroring it into four
   in a fixed order - every mirrored square draws, so the order is part
   of the seed sequence. The first pass (radius d5+4, bound inclusive)
   resets every square inside to plain, noting already-marked squares
   (kind 2). The second rolls a smaller radius within the first less
   three - falling back to one rather than dividing by zero - and
   rewrites that inner circle carved (kind 8, bound exclusive: the two
   passes really do disagree, as the original does). What is seen is
   always at least as wide as what is rewritten. */
int update_radial_terrain(int center_row, int center_column)
{
    int radius;
    int hit_something;
    register int row_delta;
    register int column_delta;

    radius = rand() % 5 + 4;
    hit_something = 0;
    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0; column_delta <= radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (position_in_bounds(center_row + row_delta,
                                          center_column + column_delta)) {
                    if (radial_map[center_row + row_delta]
                                  [center_column + column_delta].terrain == 2)
                        hit_something = 1;
                    mark_cell_six(center_row + row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column + column_delta)) {
                    if (radial_map[center_row - row_delta]
                                  [center_column + column_delta].terrain == 2)
                        hit_something = 1;
                    mark_cell_six(center_row - row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row + row_delta,
                                          center_column - column_delta)) {
                    if (radial_map[center_row + row_delta]
                                  [center_column - column_delta].terrain == 2)
                        hit_something = 1;
                    mark_cell_six(center_row + row_delta,
                                          center_column - column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column - column_delta)) {
                    if (radial_map[center_row - row_delta]
                                  [center_column - column_delta].terrain == 2)
                        hit_something = 1;
                    mark_cell_six(center_row - row_delta,
                                          center_column - column_delta, 0);
                }
            }
        }
    }

    if (radius - 3 <= 0)
        radius = 1;
    else
        radius = rand() % (radius - 3) + 1;

    for (row_delta = 0; row_delta < radius; ++row_delta) {
        for (column_delta = 0; column_delta < radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (position_in_bounds(center_row + row_delta,
                                          center_column + column_delta))
                    set_cell_kind(center_row + row_delta,
                                         center_column + column_delta, 8, 0);
                if (position_in_bounds(center_row - row_delta,
                                          center_column + column_delta))
                    set_cell_kind(center_row - row_delta,
                                         center_column + column_delta, 8, 0);
                if (position_in_bounds(center_row + row_delta,
                                          center_column - column_delta))
                    set_cell_kind(center_row + row_delta,
                                         center_column - column_delta, 8, 0);
                if (position_in_bounds(center_row - row_delta,
                                          center_column - column_delta))
                    set_cell_kind(center_row - row_delta,
                                         center_column - column_delta, 8, 0);
            }
        }
    }
    return hit_something;
}
