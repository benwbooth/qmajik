/* Randomized map-area clearing and refill recovered from MAJIK.EXE. */

struct map_cell {
    char unused_00[6];
    int kind;
};

struct map_row {
    struct map_cell cells[50];
};

extern struct map_row far *map_grid;
extern int raw_random(void);
extern int random_below(int upper);
extern int position_in_bounds(int row, int column);
extern int clear_map_position(int row, int column, int mode);
extern int fill_map_position(int row, int column, int kind, int mode);

int clear_random_map_area(int row, int column)
{
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int found_kind_two;
    register int scan_row;
    register int scan_column;

    maximum_row = raw_random() % 6 + row + 2;
    minimum_row = row - 2 - raw_random() % 6;
    maximum_column = raw_random() % 6 + column + 2;
    minimum_column = column - 2 - raw_random() % 6;
    found_kind_two = 0;

    for (scan_row = minimum_row; scan_row <= maximum_row; ++scan_row) {
        for (scan_column = minimum_column;
             scan_column <= maximum_column; ++scan_column) {
            if (position_in_bounds(scan_row, scan_column) != 0) {
                if (map_grid[scan_row].cells[scan_column].kind == 2)
                    found_kind_two = 1;
                clear_map_position(scan_row, scan_column, 0);
            }
        }
    }

    maximum_row = maximum_row - random_below(maximum_row - row) - 1;
    minimum_row = row - random_below(row - minimum_row) + 1;
    maximum_column = random_below(maximum_column - column) + column - 1;
    minimum_column = column - random_below(column - minimum_column) + 1;

    for (scan_row = minimum_row; scan_row <= maximum_row; ++scan_row) {
        for (scan_column = minimum_column;
             scan_column <= maximum_column; ++scan_column) {
            if (position_in_bounds(scan_row, scan_column) != 0)
                fill_map_position(scan_row, scan_column, 8, 0);
        }
    }
    return found_kind_two;
}
