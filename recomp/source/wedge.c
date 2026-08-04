#include "gstate.h"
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

#ifdef QMAJIK_NATIVE_DATA_MAP
#define wedge_direction_order (*(int near (*)[10])((unsigned char near *)&nd001))
#else
int wedge_direction_order[10] = {0, 2, 3, 6, 1, 5, 9, 4, 7, 8};
#endif

#define wedge_world \
    (*(struct wedge_world_state far *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int limit);
extern int position_in_bounds(int row, int column);
extern int mark_cell_six();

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

    if (position_in_bounds(row, column) != 0) {
        if (wedge_world.cells[row][column].kind == 2)
            found_special = 1;
        if (wedge_world.cells[row][column].kind != 2)
            mark_cell_six(row, column, wedge_world.paint_value);
    }

    outer_step = 0;
    while (outer_step < sweep_count) {
        remaining = sweep_width - outer_step * 2;
        scan_row = wedge_world.row_steps[direction_index] + current_row;
        scan_column =
            wedge_world.column_steps[direction_index] + current_column;
        while ((remaining -= 2) > 0) {
            if (position_in_bounds(scan_row, scan_column) != 0) {
                if (wedge_world.cells[scan_row][scan_column].kind == 2)
                    found_special = 1;
                if (wedge_world.cells[scan_row][scan_column].kind != 2)
                    mark_cell_six(scan_row, scan_column,
                                     wedge_world.paint_value);
            }
            scan_row = wedge_world.row_steps[direction_index] + scan_row;
            scan_column =
                wedge_world.column_steps[direction_index] + scan_column;
        }
        current_row = wedge_world.row_steps[direction] + current_row;
        current_column = wedge_world.column_steps[direction] + current_column;
        if (position_in_bounds(current_row, current_column) == 0)
            break;
        outer_step++;
    }
    return found_special;
}
