#include "qapi.h"
#include "gstate.h"
/* Directional adjacent-terrain test recovered from MAJIK.EXE. */

/* Grid entry; only the terrain word is used. */
struct adjacent_cell {
    char before_terrain[6];             /* +0x00 floor, creature, record indices */
    int terrain;                        /* +0x06 the position's kind word */
};

struct adjacent_row {
    struct adjacent_cell cells[QMAJIK_MAP_COLUMNS];
};

extern unsigned char movement_and_startup_data;
/* The per-direction step tables at 0x4_0594 / 0x4_0580 (catalog 10);
   directions are numpad-style, 5 meaning none. */
#define adjacent_row_offsets ((int far *)&movement_and_startup_data)
#define adjacent_column_offsets \
    ((int far *)(QMAJIK_GAME_DATA_BASE + 16U))
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define adjacent_grid \
    (*(struct adjacent_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Answer whether any square of the three-wide band two steps toward
   `direction` has terrain equal to `kind` or to 8 (wall/carved).
   Diagonal directions (1/3/7/9) test both the column band and the
   row band; 2/8 test only the column band, 4/6 only the row band. */
int matching_cell_near_step(register int row, register int column,
                          qmajik_direction direction, int kind)
{
    int row_offset;
    int column_offset;

    row_offset = adjacent_row_offsets[direction] * 2;
    column_offset = adjacent_column_offsets[direction] * 2;

    if (((direction == QMAJIK_DIRECTION_NORTHEAST ||
          direction == QMAJIK_DIRECTION_NORTHWEST ||
          direction == QMAJIK_DIRECTION_SOUTHEAST ||
          direction == QMAJIK_DIRECTION_SOUTHWEST) &&
         (adjacent_grid[row - 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row - 1].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + row_offset].cells[column - 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column - 1].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + row_offset].cells[column].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == QMAJIK_TERRAIN_WALL)) ||
        ((direction == QMAJIK_DIRECTION_NORTH ||
          direction == QMAJIK_DIRECTION_SOUTH) &&
         (adjacent_grid[row - 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == kind ||
          adjacent_grid[row - 1].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + 1].cells[column + column_offset].terrain == QMAJIK_TERRAIN_WALL)) ||
        ((direction == QMAJIK_DIRECTION_EAST ||
          direction == QMAJIK_DIRECTION_WEST) &&
         (adjacent_grid[row + row_offset].cells[column - 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == kind ||
          adjacent_grid[row + row_offset].cells[column - 1].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + row_offset].cells[column].terrain == QMAJIK_TERRAIN_WALL ||
          adjacent_grid[row + row_offset].cells[column + 1].terrain == QMAJIK_TERRAIN_WALL)))
        return 1;
    return 0;
}
