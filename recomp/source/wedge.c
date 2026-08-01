/* Directional map-wedge painting recovered from MAJIK.EXE. */

struct wedge_cell {
    char unused_00[6];
    int kind;
};

typedef struct wedge_cell wedge_row[50];

struct wedge_world_state {
    char unused_0000[0x10];
    int column_steps[10];
    int row_steps[10];
    char unused_0038[0xd0];
    wedge_row far *cells;
    char unused_010c[0x14];
    int paint_value;
};

int wedge_direction_order[10] = {0, 2, 3, 6, 1, 5, 9, 4, 7, 8};

extern struct wedge_world_state wedge_world;
extern int random_below(int limit);
extern int wedge_position_is_valid(int row, int column);
extern void paint_wedge_cell(int row, int column, int value);

int paint_directional_wedge(int row, int column, int direction, int size)
{
    int outer_step;
    int sweep_width;
    int sweep_count;
    int direction_index;
    int current_row;
    int current_column;
    int remaining;
    int found_special;
    register int scan_row;
    register int scan_column;

    found_special = 0;
    if (direction == 0)
        direction = random_below(18) / 2;
    current_row = row;
    current_column = column;
    if (size != 0) {
        sweep_width = size * 2;
        sweep_count = size;
    } else {
        sweep_width = random_below(10) + 10;
        sweep_count = random_below(10) + 10;
    }
    direction_index = wedge_direction_order[direction];

    if (wedge_position_is_valid(row, column) != 0) {
        if (wedge_world.cells[row][column].kind == 2)
            found_special = 1;
        if (wedge_world.cells[row][column].kind != 2)
            paint_wedge_cell(row, column, wedge_world.paint_value);
    }

    outer_step = 0;
    while (outer_step < sweep_count) {
        remaining = sweep_width - outer_step * 2;
        scan_row = wedge_world.row_steps[direction_index] + current_row;
        scan_column =
            wedge_world.column_steps[direction_index] + current_column;
        while ((remaining -= 2) > 0) {
            if (wedge_position_is_valid(scan_row, scan_column) != 0) {
                if (wedge_world.cells[scan_row][scan_column].kind == 2)
                    found_special = 1;
                if (wedge_world.cells[scan_row][scan_column].kind != 2)
                    paint_wedge_cell(scan_row, scan_column,
                                     wedge_world.paint_value);
            }
            scan_row = wedge_world.row_steps[direction_index] + scan_row;
            scan_column =
                wedge_world.column_steps[direction_index] + scan_column;
        }
        current_row = wedge_world.row_steps[direction] + current_row;
        current_column = wedge_world.column_steps[direction] + current_column;
        if (wedge_position_is_valid(current_row, current_column) == 0)
            break;
        outer_step++;
    }
    return found_special;
}
