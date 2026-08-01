/* Directional adjacent-cell test recovered from MAJIK.EXE. */

struct adjacent_cell {
    char unused_00[6];
    int kind;
};

struct adjacent_row {
    struct adjacent_cell cells[50];
};

extern int far adjacent_row_offsets[];
extern int far adjacent_column_offsets[];
extern struct adjacent_row far * far adjacent_grid;

int adjacent_cell_matches(register int row, register int column,
                          int direction, int kind)
{
    int row_offset;
    int column_offset;

    row_offset = adjacent_row_offsets[direction] * 2;
    column_offset = adjacent_column_offsets[direction] * 2;

    if (((direction == 9 || direction == 7 ||
          direction == 3 || direction == 1) &&
         (adjacent_grid[row - 1].cells[column + column_offset].kind == kind ||
          adjacent_grid[row].cells[column + column_offset].kind == kind ||
          adjacent_grid[row + 1].cells[column + column_offset].kind == kind ||
          adjacent_grid[row - 1].cells[column + column_offset].kind == 8 ||
          adjacent_grid[row].cells[column + column_offset].kind == 8 ||
          adjacent_grid[row + 1].cells[column + column_offset].kind == 8 ||
          adjacent_grid[row + row_offset].cells[column - 1].kind == kind ||
          adjacent_grid[row + row_offset].cells[column].kind == kind ||
          adjacent_grid[row + row_offset].cells[column + 1].kind == kind ||
          adjacent_grid[row + row_offset].cells[column - 1].kind == 8 ||
          adjacent_grid[row + row_offset].cells[column].kind == 8 ||
          adjacent_grid[row + row_offset].cells[column + 1].kind == 8)) ||
        ((direction == 8 || direction == 2) &&
         (adjacent_grid[row - 1].cells[column + column_offset].kind == kind ||
          adjacent_grid[row].cells[column + column_offset].kind == kind ||
          adjacent_grid[row + 1].cells[column + column_offset].kind == kind ||
          adjacent_grid[row - 1].cells[column + column_offset].kind == 8 ||
          adjacent_grid[row].cells[column + column_offset].kind == 8 ||
          adjacent_grid[row + 1].cells[column + column_offset].kind == 8)) ||
        ((direction == 6 || direction == 4) &&
         (adjacent_grid[row + row_offset].cells[column - 1].kind == kind ||
          adjacent_grid[row + row_offset].cells[column].kind == kind ||
          adjacent_grid[row + row_offset].cells[column + 1].kind == kind ||
          adjacent_grid[row + row_offset].cells[column - 1].kind == 8 ||
          adjacent_grid[row + row_offset].cells[column].kind == 8 ||
          adjacent_grid[row + row_offset].cells[column + 1].kind == 8)))
        return 1;
    return 0;
}
