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

extern struct circle_shared_state circle_shared;
extern int circle_random(void);
extern int circle_position_valid(int row, int column);
extern void clear_circle_position(int row, int column, int value);
extern void mark_circle_position(int row, int column, int kind, int value);

int update_variable_circle(int center_row, int center_column)
{
    int radius;
    int sparse_marking;
    int found_kind_two;
    register int row_delta;
    register int column_delta;

    if (circle_random() % 20 < 19)
        radius = circle_random() % 6 + 4;
    else
        radius = circle_random() % 10 + 10;
    found_kind_two = 0;
    if (circle_random() % 30 < circle_shared.sparse_mark_threshold)
        sparse_marking = 1;
    else
        sparse_marking = 0;

    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0; column_delta <= radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (circle_position_valid(center_row + row_delta,
                                          center_column + column_delta)) {
                    if (circle_shared.map[center_row + row_delta]
                                         [center_column + column_delta].kind ==
                        2)
                        found_kind_two = 1;
                    clear_circle_position(center_row + row_delta,
                                          center_column + column_delta, 0);
                }
                if (circle_position_valid(center_row - row_delta,
                                          center_column + column_delta)) {
                    if (circle_shared.map[center_row - row_delta]
                                         [center_column + column_delta].kind ==
                        2)
                        found_kind_two = 1;
                    clear_circle_position(center_row - row_delta,
                                          center_column + column_delta, 0);
                }
                if (circle_position_valid(center_row + row_delta,
                                          center_column - column_delta)) {
                    if (circle_shared.map[center_row + row_delta]
                                         [center_column - column_delta].kind ==
                        2)
                        found_kind_two = 1;
                    clear_circle_position(center_row + row_delta,
                                          center_column - column_delta, 0);
                }
                if (circle_position_valid(center_row - row_delta,
                                          center_column - column_delta)) {
                    if (circle_shared.map[center_row - row_delta]
                                         [center_column - column_delta].kind ==
                        2)
                        found_kind_two = 1;
                    clear_circle_position(center_row - row_delta,
                                          center_column - column_delta, 0);
                }
            }
        }
    }

    if (sparse_marking == 1 && row_delta < radius &&
        column_delta < radius) {
        if (circle_position_valid(center_row + row_delta,
                                  center_column + column_delta) &&
            circle_random() % 10 < 1)
            mark_circle_position(center_row + row_delta,
                                 center_column + column_delta, 8, 0);
        if (circle_position_valid(center_row - row_delta,
                                  center_column + column_delta) &&
            circle_random() % 10 < 1)
            mark_circle_position(center_row - row_delta,
                                 center_column + column_delta, 8, 0);
        if (circle_position_valid(center_row + row_delta,
                                  center_column - column_delta) &&
            circle_random() % 10 < 1)
            mark_circle_position(center_row + row_delta,
                                 center_column - column_delta, 8, 0);
        if (circle_position_valid(center_row - row_delta,
                                  center_column - column_delta) &&
            circle_random() % 10 < 1)
            mark_circle_position(center_row - row_delta,
                                 center_column - column_delta, 8, 0);
    }
    return found_kind_two;
}
