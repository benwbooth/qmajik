/* Elliptical terrain clearing and sparse marking recovered from MAJIK.EXE. */

struct ellipse_cell {
    char unused_00[6];
    int kind;
};

typedef struct ellipse_cell ellipse_row[50];

struct ellipse_shared_state {
    char unused_0000[0x108];
    ellipse_row far *map;
    char unused_010c[0x14];
    int sparse_mark_threshold;
};

extern struct ellipse_shared_state ellipse_shared;
extern int ellipse_random(void);
extern int ellipse_random_below(int limit);
extern int ellipse_position_valid(int row, int column);
extern void clear_ellipse_position(int row, int column, int value);
extern void mark_ellipse_position(int row, int column, int kind, int value);

int update_elliptical_terrain(int center_row, int center_column)
{
    int radius;
    int sparse_marking;
    int column_scale;
    int found_kind_two;
    register int row_delta;
    register int column_delta;

    radius = ellipse_random() % 4 + 3;
    found_kind_two = 0;
    if (ellipse_random() % 30 < ellipse_shared.sparse_mark_threshold)
        sparse_marking = 1;
    else
        sparse_marking = 0;
    column_scale = ellipse_random_below(3) + 2;

    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0;
             column_delta <= column_scale * radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (ellipse_position_valid(center_row + row_delta,
                                           center_column + column_delta)) {
                    if (ellipse_shared.map[center_row + row_delta]
                                           [center_column + column_delta]
                                               .kind == 2)
                        found_kind_two = 1;
                    clear_ellipse_position(center_row + row_delta,
                                           center_column + column_delta, 0);
                }
                if (ellipse_position_valid(center_row - row_delta,
                                           center_column + column_delta)) {
                    if (ellipse_shared.map[center_row - row_delta]
                                           [center_column + column_delta]
                                               .kind == 2)
                        found_kind_two = 1;
                    clear_ellipse_position(center_row - row_delta,
                                           center_column + column_delta, 0);
                }
                if (ellipse_position_valid(center_row + row_delta,
                                           center_column - column_delta)) {
                    if (ellipse_shared.map[center_row + row_delta]
                                           [center_column - column_delta]
                                               .kind == 2)
                        found_kind_two = 1;
                    clear_ellipse_position(center_row + row_delta,
                                           center_column - column_delta, 0);
                }
                if (ellipse_position_valid(center_row - row_delta,
                                           center_column - column_delta)) {
                    if (ellipse_shared.map[center_row - row_delta]
                                           [center_column - column_delta]
                                               .kind == 2)
                        found_kind_two = 1;
                    clear_ellipse_position(center_row - row_delta,
                                           center_column - column_delta, 0);
                }
            }
        }
    }

    if (sparse_marking == 1 && row_delta < radius &&
        column_delta < column_scale * radius) {
        if (ellipse_position_valid(center_row + row_delta,
                                   center_column + column_delta) &&
            ellipse_random() % 10 < 1)
            mark_ellipse_position(center_row + row_delta,
                                  center_column + column_delta, 8, 0);
        if (ellipse_position_valid(center_row - row_delta,
                                   center_column + column_delta) &&
            ellipse_random() % 10 < 1)
            mark_ellipse_position(center_row - row_delta,
                                  center_column + column_delta, 8, 0);
        if (ellipse_position_valid(center_row + row_delta,
                                   center_column - column_delta) &&
            ellipse_random() % 10 < 1)
            mark_ellipse_position(center_row + row_delta,
                                  center_column - column_delta, 8, 0);
        if (ellipse_position_valid(center_row - row_delta,
                                   center_column - column_delta) &&
            ellipse_random() % 10 < 1)
            mark_ellipse_position(center_row - row_delta,
                                  center_column - column_delta, 8, 0);
    }
    return found_kind_two;
}
