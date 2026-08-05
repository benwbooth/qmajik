#include "qapi.h"
#include "gstate.h"
/* Walled enclosure builder (eleven-by-eleven ring) recovered from MAJIK.EXE. */

#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif
#ifndef __clang__
extern int set_square_kind();
#endif
#ifndef __clang__
extern int reset_square();
#endif
#ifndef __clang__
extern int place_door();
#endif

/* Wall an eleven-by-eleven enclosure around a point (MAJIK+0x099E4; the
   shims' wall_enclosure): the outer box is written walled (kind 3) and
   the nine-by-nine inside reset to plain, so the wall that remains is
   the one-square ring between them; carved squares (kind 8) are left
   alone by both passes. On the first dungeon level only, an entrance
   (place_door, the placer at 1511:000D) lands in the middle
   of a side wall - column plus five when entrance_side is nought, minus
   five otherwise. */
int wall_enclosure(int center_row, int center_column, int entrance_side)
{
    register int row;
    register int column;

    for (row = center_row - 5; row <= center_row + 5; ++row) {
        for (column = center_column - 5;
             column <= center_column + 5; ++column) {
            if (position_in_bounds(row, column) &&
                shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_WALL)
                set_square_kind(row, column, 3, 0);
        }
    }
    for (row = center_row - 4; row <= center_row + 4; ++row) {
        for (column = center_column - 4;
             column <= center_column + 4; ++column) {
            if (position_in_bounds(row, column) &&
                shared_game_state.grid[row][column].terrain !=
                    QMAJIK_TERRAIN_WALL)
                reset_square(row, column, 0);
        }
    }
    if (shared_game_state.dungeon_level == 1) {
        if (entrance_side == 0)
            place_door(center_row, center_column + 5,
                                shared_game_state.dungeon_level);
        else
            place_door(center_row, center_column - 5,
                                shared_game_state.dungeon_level);
    }
    return 0;
}
