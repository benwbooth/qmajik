#include "gstate.h"
/* Two-pass radial terrain update recovered from MAJIK.EXE. */

struct radial_cell {
    char unused_00[6];
    int kind;
};

typedef struct radial_cell radial_row[50];

#define radial_map \
    (*(radial_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
extern int rand(void);
extern int position_in_bounds(int row, int column);
extern int mark_cell_six();
extern int set_cell_kind();

int update_radial_terrain(int center_row, int center_column)
{
    int radius;
    int found_kind_two;
    register int row_delta;
    register int column_delta;

    radius = rand() % 5 + 4;
    found_kind_two = 0;
    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0; column_delta <= radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (position_in_bounds(center_row + row_delta,
                                          center_column + column_delta)) {
                    if (radial_map[center_row + row_delta]
                                  [center_column + column_delta].kind == 2)
                        found_kind_two = 1;
                    mark_cell_six(center_row + row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column + column_delta)) {
                    if (radial_map[center_row - row_delta]
                                  [center_column + column_delta].kind == 2)
                        found_kind_two = 1;
                    mark_cell_six(center_row - row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row + row_delta,
                                          center_column - column_delta)) {
                    if (radial_map[center_row + row_delta]
                                  [center_column - column_delta].kind == 2)
                        found_kind_two = 1;
                    mark_cell_six(center_row + row_delta,
                                          center_column - column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column - column_delta)) {
                    if (radial_map[center_row - row_delta]
                                  [center_column - column_delta].kind == 2)
                        found_kind_two = 1;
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
    return found_kind_two;
}
