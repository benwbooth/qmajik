/* Two-pass radial terrain update recovered from MAJIK.EXE. */

struct radial_cell {
    char unused_00[6];
    int kind;
};

typedef struct radial_cell radial_row[50];

extern radial_row far *radial_map;
extern int radial_random(void);
extern int radial_position_valid(int row, int column);
extern void clear_radial_position(int row, int column, int value);
extern void mark_radial_position(int row, int column, int kind, int value);

int update_radial_terrain(int center_row, int center_column)
{
    int radius;
    int found_kind_two;
    register int row_delta;
    register int column_delta;

    radius = radial_random() % 5 + 4;
    found_kind_two = 0;
    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0; column_delta <= radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (radial_position_valid(center_row + row_delta,
                                          center_column + column_delta)) {
                    if (radial_map[center_row + row_delta]
                                  [center_column + column_delta].kind == 2)
                        found_kind_two = 1;
                    clear_radial_position(center_row + row_delta,
                                          center_column + column_delta, 0);
                }
                if (radial_position_valid(center_row - row_delta,
                                          center_column + column_delta)) {
                    if (radial_map[center_row - row_delta]
                                  [center_column + column_delta].kind == 2)
                        found_kind_two = 1;
                    clear_radial_position(center_row - row_delta,
                                          center_column + column_delta, 0);
                }
                if (radial_position_valid(center_row + row_delta,
                                          center_column - column_delta)) {
                    if (radial_map[center_row + row_delta]
                                  [center_column - column_delta].kind == 2)
                        found_kind_two = 1;
                    clear_radial_position(center_row + row_delta,
                                          center_column - column_delta, 0);
                }
                if (radial_position_valid(center_row - row_delta,
                                          center_column - column_delta)) {
                    if (radial_map[center_row - row_delta]
                                  [center_column - column_delta].kind == 2)
                        found_kind_two = 1;
                    clear_radial_position(center_row - row_delta,
                                          center_column - column_delta, 0);
                }
            }
        }
    }

    if (radius - 3 <= 0)
        radius = 1;
    else
        radius = radial_random() % (radius - 3) + 1;

    for (row_delta = 0; row_delta < radius; ++row_delta) {
        for (column_delta = 0; column_delta < radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (radial_position_valid(center_row + row_delta,
                                          center_column + column_delta))
                    mark_radial_position(center_row + row_delta,
                                         center_column + column_delta, 8, 0);
                if (radial_position_valid(center_row - row_delta,
                                          center_column + column_delta))
                    mark_radial_position(center_row - row_delta,
                                         center_column + column_delta, 8, 0);
                if (radial_position_valid(center_row + row_delta,
                                          center_column - column_delta))
                    mark_radial_position(center_row + row_delta,
                                         center_column - column_delta, 8, 0);
                if (radial_position_valid(center_row - row_delta,
                                          center_column - column_delta))
                    mark_radial_position(center_row - row_delta,
                                         center_column - column_delta, 8, 0);
            }
        }
    }
    return found_kind_two;
}
