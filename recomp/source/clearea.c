#include "qapi.h"
#include "gstate.h"
/* Randomized map-area clearing and refill recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. The map_cell/map_row tags are renamed per-fragment by
   mapall.c's clear_area_* defines. */
#define map_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#ifndef __clang__
extern int rand(void);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif
#ifndef __clang__
extern int reset_square();
#endif
#ifndef __clang__
extern int set_square_kind();
#endif

/* Carve a room around a point (MAJIK+0x0869B; the shims' carve_room,
   the mapall TU's carve_rect_room_with_block). Three passes whose draw
   order is what makes a seed reproduce a dungeon: the widest extent -
   four separate d6+2 draws, one per edge - is reset to plain, noting
   any square already marked (kind 2); each edge then shrinks back by
   its own roll; and what is left is filled carved (kind 8). The area
   cleared is therefore always at least as large as the area carved. */
int carve_room(int row, int column)
{
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int found_occupied;
    register int scan_row;
    register int scan_column;

    maximum_row = rand() % 6 + row + 2;
    minimum_row = row - 2 - rand() % 6;
    maximum_column = rand() % 6 + column + 2;
    minimum_column = column - 2 - rand() % 6;
    found_occupied = 0;

    for (scan_row = minimum_row; scan_row <= maximum_row; ++scan_row) {
        for (scan_column = minimum_column;
             scan_column <= maximum_column; ++scan_column) {
            if (position_in_bounds(scan_row, scan_column) != 0) {
                if (map_grid[scan_row].cells[scan_column].terrain == QMAJIK_TERRAIN_OCCUPIED)
                    found_occupied = 1;
                reset_square(scan_row, scan_column, 0);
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
                set_square_kind(scan_row, scan_column, 8, 0);
        }
    }
    return found_occupied;
}
