#include "gstate.h"
/* Variable-radius terrain clearing and sparse marking recovered from MAJIK.EXE. */

struct circle_cell {
    char unused_00[6];
    int kind;
};

typedef struct circle_cell circle_row[50];

struct circle_shared_state {
    char unused_0000[0x108];
    circle_row far *map;
    char unused_010c[0x14];
    int sparse_mark_threshold;
};

#define circle_shared \
    (*(struct circle_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int rand(void);
extern int position_in_bounds(int row, int column);
extern int mark_cell_six();
extern int set_cell_kind();

int update_variable_circle(int center_row, int center_column)
{
    int radius;
    int sparse_marking;
    int found_kind_two;
    register int row_delta;
    register int column_delta;

    if (rand() % 20 < 19)
        radius = rand() % 6 + 4;
    else
        radius = rand() % 10 + 10;
    found_kind_two = 0;
    if (rand() % 30 < circle_shared.sparse_mark_threshold)
        sparse_marking = 1;
    else
        sparse_marking = 0;

    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0; column_delta <= radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (position_in_bounds(center_row + row_delta,
                                          center_column + column_delta)) {
                    if (circle_shared.map[center_row + row_delta]
                                         [center_column + column_delta].kind ==
                        2)
                        found_kind_two = 1;
                    mark_cell_six(center_row + row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column + column_delta)) {
                    if (circle_shared.map[center_row - row_delta]
                                         [center_column + column_delta].kind ==
                        2)
                        found_kind_two = 1;
                    mark_cell_six(center_row - row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row + row_delta,
                                          center_column - column_delta)) {
                    if (circle_shared.map[center_row + row_delta]
                                         [center_column - column_delta].kind ==
                        2)
                        found_kind_two = 1;
                    mark_cell_six(center_row + row_delta,
                                          center_column - column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column - column_delta)) {
                    if (circle_shared.map[center_row - row_delta]
                                         [center_column - column_delta].kind ==
                        2)
                        found_kind_two = 1;
                    mark_cell_six(center_row - row_delta,
                                          center_column - column_delta, 0);
                }
            }
        }
    }

    if (sparse_marking == 1 && row_delta < radius &&
        column_delta < radius) {
        if (position_in_bounds(center_row + row_delta,
                                  center_column + column_delta) &&
            rand() % 10 < 1)
            set_cell_kind(center_row + row_delta,
                                 center_column + column_delta, 8, 0);
        if (position_in_bounds(center_row - row_delta,
                                  center_column + column_delta) &&
            rand() % 10 < 1)
            set_cell_kind(center_row - row_delta,
                                 center_column + column_delta, 8, 0);
        if (position_in_bounds(center_row + row_delta,
                                  center_column - column_delta) &&
            rand() % 10 < 1)
            set_cell_kind(center_row + row_delta,
                                 center_column - column_delta, 8, 0);
        if (position_in_bounds(center_row - row_delta,
                                  center_column - column_delta) &&
            rand() % 10 < 1)
            set_cell_kind(center_row - row_delta,
                                 center_column - column_delta, 8, 0);
    }
    return found_kind_two;
}
