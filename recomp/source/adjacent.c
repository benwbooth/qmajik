#include "gstate.h"
/* Directional adjacent-terrain test recovered from MAJIK.EXE. */

/* Grid entry; only the terrain word is used. */
struct adjacent_cell {
    char before_terrain[6];             /* +0x00 floor, creature, record indices */
    int terrain;                        /* +0x06 the position's kind word */
};

struct adjacent_row {
    struct adjacent_cell cells[50];
};

extern unsigned char nd000a;
/* The per-direction step tables at 0x4_0594 / 0x4_0580 (catalog 10);
   directions are numpad-style, 5 meaning none. */
#define adjacent_row_offsets ((int far *)&nd000a)
#define adjacent_column_offsets \
    ((int far *)(QMAJIK_GAME_DATA_BASE + 16U))
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define adjacent_grid \
    (*(struct adjacent_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))

/* Answer whether any square of the three-wide band two steps toward
   `direction` has terrain equal to `kind` or to 8 (wall/carved).
   Diagonal directions (1/3/7/9) test both the column band and the
   row band; 2/8 test only the column band, 4/6 only the row band. */
int matching_cell_near_step(register int row, register int column,
                          int direction, int kind)
{
    int row_offset;
    int column_offset;

    row_offset = adjacent_row_offsets[direction] * 2;
    column_offset = adjacent_column_offsets[direction] * 2;

    if (((direction == 9 || direction == 7 ||
          direction == 3 || direction == 1) &&
         (adjacent_grid[row - 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row - 1].cells[column + column_offset].terrain == 8 ||
          adjacent_grid[row].cells[column + column_offset].terrain == 8 ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == 8 ||
          adjacent_grid[row + row_offset].cells[column - 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column - 1].terrain == 8 ||
          adjacent_grid[row + row_offset].cells[column].terrain == 8 ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == 8)) ||
        ((direction == 8 || direction == 2) &&
         (adjacent_grid[row - 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row - 1].cells[column + column_offset].terrain == 8 ||
          adjacent_grid[row].cells[column + column_offset].terrain == 8 ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == 8)) ||
        ((direction == 6 || direction == 4) &&
         (adjacent_grid[row + row_offset].cells[column - 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column - 1].terrain == 8 ||
          adjacent_grid[row + row_offset].cells[column].terrain == 8 ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == 8)))
        return 1;
    return 0;
}
