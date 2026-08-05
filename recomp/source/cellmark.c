#include "qapi.h"
#include "gstate.h"
/* Wall-cell state update recovered from MAJIK.EXE. */

static char wall_message[] = "a wall appears!";

/* Turn an open square (terrain 2) into a wall (terrain 3), mark its
   screen cell changed, and announce it when the acting creature is the
   hero and can see the square. */
int mark_wall_cell(void far *record, int row, int column)
{
    if (shared_game_state.grid[row][column].terrain ==
        QMAJIK_TERRAIN_OCCUPIED) {
        shared_game_state.grid[row][column].terrain = QMAJIK_TERRAIN_WALLED;
        shared_game_state.screen_cells[row][column].flags |=
            QMAJIK_TERRAIN_CHANGED;
        if (shared_game_state.focus_actor == shared_game_state.hero &&
            can_see_coordinate(
                shared_game_state.focus_actor, row, column) != 0)
            write_message_line(wall_message);
    }
    return 0;
}
