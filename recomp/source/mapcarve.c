#include "qapi.h"
#include "gstate.h"
/* Random rectangular map carve recovered from MAJIK.EXE. */

#ifndef __clang__
extern int rand(void);
#endif
#ifndef __clang__
extern int reset_square();
#endif
#ifndef __clang__
extern int set_square_kind();
#endif

/* Carve a rectangular room around a point (MAJIK+0x07F04; the mapall
   TU's carve_random_room): each edge spreads by its own d7+2, clamped
   to the map, and every square inside is reset to plain. Answers
   whether any square was already marked (kind 2). A depth roll (d30
   under the dungeon level) turns on pillar scatter: one inner square in
   ten is written carved (kind 8) instead, which the closing passes turn
   into a wall standing in the room. */
int carve_random_map_rectangle(int center_row, int center_column)
{
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int found_occupied;
    int scatter_pillars;
    register int row;
    register int column;

    if (rand() % 30 < shared_game_state.dungeon_level)
        scatter_pillars = 1;
    else
        scatter_pillars = 0;
    maximum_row = rand() % 7 + center_row + 2;
    maximum_row = maximum_row >= 98 ? 98 : maximum_row;
    minimum_row = center_row - 2 - rand() % 7;
    minimum_row = minimum_row <= 0 ? 1 : minimum_row;
    maximum_column = rand() % 7 + center_column + 2;
    maximum_column = maximum_column >= 48 ? 48 : maximum_column;
    minimum_column = center_column - 2 - rand() % 7;
    minimum_column = minimum_column <= 0 ? 1 : minimum_column;

    found_occupied = 0;
    for (row = minimum_row; row <= maximum_row; ++row) {
        for (column = minimum_column; column <= maximum_column; ++column) {
            if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_OCCUPIED)
                found_occupied = 1;
            reset_square(row, column, 0);
            if (scatter_pillars == 1 &&
                row > minimum_row && row < maximum_row &&
                column > minimum_column && column < maximum_column &&
                rand() % 10 < 1)
                set_square_kind(row, column, 8, 0);
        }
    }
    return found_occupied;
}
