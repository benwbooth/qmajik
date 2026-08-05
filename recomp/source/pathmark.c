#include "qapi.h"
#include "gstate.h"
/* Straight-line map-square marking recovered from MAJIK.EXE. */
int cdecl __abs__(int operand);

enum line_path_shape {
    LINE_PATH_DIAGONAL = 1,
    LINE_PATH_VERTICAL = 2,
    LINE_PATH_HORIZONTAL = 4,
    LINE_PATH_MOSTLY_VERTICAL = 8,
    LINE_PATH_MOSTLY_HORIZONTAL = 16
};

/* +0x13b screen/terrain grid pointer and +0x108 grid pointer in the
   game-state block (catalog 11). */
#define map_marks \
    (*(qmajik_display_grid_row far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define grid_cells \
    (*(qmajik_map_grid_row far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Mark bit 2 of every screen-grid square along the line from the start
   toward the target, stopping at blocking terrain: kinds 3 and 8, or
   kind 8 only when pass_kind_three is set.  The area and spread passes
   later process and clear the marked squares. */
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
    map_marks[row].cells[column].flags |= QMAJIK_TERRAIN_SEEN;

    row_difference = target_row - row;
    column_difference = target_column - column;
    row_magnitude = __abs__(row_difference);
    column_magnitude = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    intercept = column_difference * row * -1 +
                row_difference * column;

    /* Select the exact stepping formula for the line's slope. */
    if (row_magnitude == column_magnitude)
        direction = LINE_PATH_DIAGONAL;
    if (column_magnitude > row_magnitude)
        direction = LINE_PATH_MOSTLY_VERTICAL;
    if (row_magnitude > column_magnitude)
        direction = LINE_PATH_MOSTLY_HORIZONTAL;
    if (row_magnitude == 0)
        direction = LINE_PATH_VERTICAL;
    if (column_magnitude == 0)
        direction = LINE_PATH_HORIZONTAL;

    row_magnitude = row_difference;
    column_magnitude = column_difference;
    while (row_difference != 0 || column_difference != 0) {
        switch (direction) {
        case LINE_PATH_DIAGONAL:
            row += row_step;
        case LINE_PATH_VERTICAL:
            column += column_step;
            break;
        case LINE_PATH_HORIZONTAL:
            row += row_step;
            break;
        case LINE_PATH_MOSTLY_VERTICAL:
            column += column_step;
            row = (intercept - row_magnitude * column) /
                  (column_magnitude * -1);
            break;
        case LINE_PATH_MOSTLY_HORIZONTAL:
            row += row_step;
            column = (column_magnitude * row + intercept) /
                     row_magnitude;
            break;
        }

        row_difference = target_row - row;
        column_difference = target_column - column;
        map_marks[row].cells[column].flags |= QMAJIK_TERRAIN_SEEN;
        cell_kind = grid_cells[row].cells[column].terrain;

        if (pass_kind_three == 0) {
            if (cell_kind == QMAJIK_TERRAIN_WALLED ||
                cell_kind == QMAJIK_TERRAIN_WALL)
                break;
        } else if (cell_kind == QMAJIK_TERRAIN_WALL) {
            break;
        }
    }
    return 0;
}
