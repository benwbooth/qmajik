#include "gstate.h"
int cdecl __abs__(int value);

struct mark_cell {
    unsigned char value;
    unsigned char flags;
};

struct mark_row {
    struct mark_cell cells[50];
};

struct terrain_cell {
    char unused[6];
    int kind;
};

struct terrain_row {
    struct terrain_cell cells[50];
};

#define map_marks \
    (*(struct mark_row far * near *)(QMAJIK_GAME_DATA_BASE + 315U))
#define grid_cells \
    (*(struct terrain_row far * near *)(QMAJIK_GAME_DATA_BASE + 264U))

int mark_line_path(int start_row, int start_column,
                   int target_row, int target_column,
                   int pass_kind_three)
{
    register int row;
    register int column;
    int row_difference;
    int column_difference;
    int row_magnitude;
    int column_magnitude;
    int cell_kind;
    int intercept;
    int direction;
    int row_step;
    int column_step;

    column = start_column;
    row = start_row;
    map_marks[row].cells[column].flags |= 2;

    row_difference = target_row - row;
    column_difference = target_column - column;
    row_magnitude = __abs__(row_difference);
    column_magnitude = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    intercept = column_difference * row * -1 +
                row_difference * column;

    if (row_magnitude == column_magnitude)
        direction = 1;
    if (column_magnitude > row_magnitude)
        direction = 8;
    if (row_magnitude > column_magnitude)
        direction = 16;
    if (row_magnitude == 0)
        direction = 2;
    if (column_magnitude == 0)
        direction = 4;

    row_magnitude = row_difference;
    column_magnitude = column_difference;
    while (row_difference != 0 || column_difference != 0) {
        switch (direction) {
        case 1:
            row += row_step;
        case 2:
            column += column_step;
            break;
        case 4:
            row += row_step;
            break;
        case 8:
            column += column_step;
            row = (intercept - row_magnitude * column) /
                  (column_magnitude * -1);
            break;
        case 16:
            row += row_step;
            column = (column_magnitude * row + intercept) /
                     row_magnitude;
            break;
        }

        row_difference = target_row - row;
        column_difference = target_column - column;
        map_marks[row].cells[column].flags |= 2;
        cell_kind = grid_cells[row].cells[column].kind;

        if (pass_kind_three == 0) {
            if (cell_kind == 3 || cell_kind == 8)
                break;
        } else if (cell_kind == 8) {
            break;
        }
    }
    return 0;
}
