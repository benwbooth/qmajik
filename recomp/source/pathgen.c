#include "gstate.h"
/* Randomized terrain path generation recovered from MAJIK.EXE. */

extern int __abs__(int value);

struct pathgen_cell {
    char unused_00[6];
    int kind;
};

typedef struct pathgen_cell pathgen_row[50];

struct pathgen_shared_state {
    char unused_0000[0x10];
    int column_offsets[9];
    char unused_0022[2];
    int row_offsets[9];
    char unused_0036[0xd2];
    pathgen_row far *map;
    char unused_010c[0x14];
    int level;
};

#define pathgen_shared \
    (*(struct pathgen_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int position_in_bounds(int row, int column);
extern int pathgen_random(int limit);
extern int map_has_opposite_open_neighbors(int row, int column);
extern int populate_terrain_cell();
extern int set_cell_state();
extern int mark_cell_six();

int generate_terrain_path(int start_row, int start_column,
                          int target_row, int target_column,
                          int stop_kind)
{
    int row_difference;
    int column_difference;
    int random_limit;
    int add_neighbors;
    int direction;
    int previous_row;
    int previous_column;
    int neighbor_index;
    int started;
    register int row;
    register int column;

    column = start_column;
    row = start_row;
    if (position_in_bounds(row, column) == 0 ||
        position_in_bounds(target_row, target_column) == 0)
        return 0;

    add_neighbors = 0;
    started = 0;
    if (pathgen_random(20) < 2)
        add_neighbors = 1;

    if (pathgen_shared.level < 10)
        random_limit = 200;
    else if (pathgen_shared.level < 20)
        random_limit = 400;
    else
        random_limit = 2000;

    row_difference = target_row - row;
    column_difference = target_column - column;
    previous_row = 0;
    previous_column = 0;
    while (row_difference != 0 || column_difference != 0) {
        if (map_has_opposite_open_neighbors(row, column) != 0 && started != 0) {
            if (previous_row == 0 && previous_column == 0)
                populate_terrain_cell(row, column, pathgen_shared.level);
            previous_row = row;
            previous_column = column;
        }

        if (started != 0 && stop_kind != 0 &&
            pathgen_shared.map[row][column].kind == stop_kind) {
            populate_terrain_cell(previous_row, previous_column,
                              pathgen_shared.level);
            return 0;
        }

        if (started == 0 && pathgen_shared.map[row][column].kind == 3)
            started = 1;

        if (started != 0 && pathgen_random(random_limit) < 2 &&
            pathgen_shared.map[row][column].kind == 3 &&
            map_has_opposite_open_neighbors(row, column) != 0)
            populate_terrain_cell(row, column, pathgen_shared.level);

        if (started != 0)
            set_cell_state(row, column, pathgen_shared.level);

        if (add_neighbors != 0 && started != 0) {
            neighbor_index = 0;
            while (neighbor_index < 2) {
                do {
                    direction = pathgen_random(9);
                } while (direction == 5);
                while (position_in_bounds(
                           row + pathgen_shared.row_offsets[direction],
                           column + pathgen_shared.column_offsets[direction]) == 0) {
                    do {
                        direction = pathgen_random(9);
                    } while (direction == 5);
                }
                mark_cell_six(
                    row + pathgen_shared.row_offsets[direction],
                    column + pathgen_shared.column_offsets[direction],
                    pathgen_shared.level);
                neighbor_index++;
            }
        }

        if (column_difference == 0 ||
            (row_difference * 2) / column_difference != 0)
            row += row_difference / __abs__(row_difference);
        if (row_difference == 0 ||
            (column_difference * 2) / row_difference != 0)
            column += column_difference / __abs__(column_difference);
        row_difference = target_row - row;
        column_difference = target_column - column;
    }
    return 0;
}
