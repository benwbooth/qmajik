/* Randomized terrain-cell scatter recovered from MAJIK.EXE. */

struct scatter_map_cell {
    char unused_00[6];
    int terrain_kind;
};

typedef struct scatter_map_cell scatter_map_row[50];

struct scatter_shared_state {
    char unused_0000[0x10];
    int column_delta[10];
    int row_delta[10];
    char unused_0038[0xd0];
    scatter_map_row far *map;
    char unused_010c[0x14];
    int feature_level;
};

extern struct scatter_shared_state scatter_shared;
extern int __abs__(int value);
extern int random_scatter_below(int limit);
extern int scatter_position_in_bounds(int row, int column);
extern void mark_scatter_cell(int row, int column, int level);

int scatter_cells_around(int center_row, int center_column)
{
    int scatter_index;
    int found_kind_two;
    int radius;
    int use_axes;
    int add_neighbors;
    int direction;
    register int row_delta;
    register int column_delta;

    if (random_scatter_below(20) < 11)
        use_axes = 0;
    else
        use_axes = 1;
    if (random_scatter_below(20) < 11)
        add_neighbors = 0;
    else
        add_neighbors = 1;

    found_kind_two = 0;
    radius = random_scatter_below(5) + 4;
    for (row_delta = radius * -1; row_delta < radius; ++row_delta) {
        for (column_delta = radius * -1;
             column_delta < radius; ++column_delta) {
            if (column_delta < 2 && column_delta > -2 &&
                row_delta < 2 && row_delta > -2) {
                if (scatter_shared
                        .map[row_delta + center_row]
                            [column_delta + center_column]
                        .terrain_kind == 2)
                    found_kind_two = 1;
                if (scatter_shared
                        .map[row_delta + center_row]
                            [column_delta + center_column]
                        .terrain_kind != 2)
                    mark_scatter_cell(row_delta + center_row,
                                      column_delta + center_column,
                                      scatter_shared.feature_level);
            }

            if (scatter_position_in_bounds(row_delta + center_row,
                                           column_delta + center_column) == 0)
                continue;

            if (use_axes == 0) {
                if (__abs__(row_delta) == __abs__(column_delta)) {
                    if (scatter_shared
                            .map[row_delta + center_row]
                                [column_delta + center_column]
                            .terrain_kind == 2)
                        found_kind_two = 1;
                    if (scatter_shared
                            .map[row_delta + center_row]
                                [column_delta + center_column]
                            .terrain_kind != 2)
                        mark_scatter_cell(row_delta + center_row,
                                          column_delta + center_column,
                                          scatter_shared.feature_level);
                }
            } else if (row_delta == 0 || column_delta == 0) {
                if (scatter_shared
                        .map[row_delta + center_row]
                            [column_delta + center_column]
                        .terrain_kind == 2)
                    found_kind_two = 1;
                if (scatter_shared
                        .map[row_delta + center_row]
                            [column_delta + center_column]
                        .terrain_kind != 2)
                    mark_scatter_cell(row_delta + center_row,
                                      column_delta + center_column,
                                      scatter_shared.feature_level);
            }

            if (add_neighbors != 0) {
                for (scatter_index = 0; scatter_index < 2;
                     ++scatter_index) {
                    do {
                        direction = random_scatter_below(9);
                    } while (direction == 5);
                    while (scatter_position_in_bounds(
                               center_row + row_delta +
                                   scatter_shared.row_delta[direction],
                               center_column + column_delta +
                                   scatter_shared.column_delta[direction]) ==
                           0) {
                        do {
                            direction = random_scatter_below(9);
                        } while (direction == 5);
                    }
                    mark_scatter_cell(
                        center_row + row_delta +
                            scatter_shared.row_delta[direction],
                        center_column + column_delta +
                            scatter_shared.column_delta[direction],
                        scatter_shared.feature_level);
                }
            }
        }
    }
    return found_kind_two;
}
