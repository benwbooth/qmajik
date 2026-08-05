#include "qapi.h"
#include "gstate.h"
/* Triggered map-cell transition recovered from MAJIK.EXE. */

enum cell_transition_rule {
    CELL_TRANSITION_DROP_ROLL_FACES = 10,
    CELL_TRANSITION_DROP_ROLL_UNDER = 4,
    CELL_TRANSITION_ITEM_CLASS = 9,
    CELL_TRANSITION_ITEM_KIND = 9,
    CELL_TRANSITION_ITEM_LEVEL = 1
};
#ifndef __clang__
extern int random_below(int limit);
#endif

char cell_transition_message[] = "the wall collapses!";

/* Collapse a wall square (terrain 3 becomes 2), with a four-in-ten
   chance of dropping a freshly made class-9 variant-9 object on it,
   mark the screen cell changed, and announce it when the acting
   creature is the hero and can see the square.  The first two words
   are the triggering record's far pointer, unused. */
int trigger_cell_transition(int record_offset, int record_segment,
                            int row, int column)
{
    void far *record;

    (void)record_offset;
    (void)record_segment;
    if (shared_game_state.grid[row][column].terrain ==
        QMAJIK_TERRAIN_WALLED) {
        shared_game_state.grid[row][column].terrain =
            QMAJIK_TERRAIN_OCCUPIED;
        if (random_below(CELL_TRANSITION_DROP_ROLL_FACES) <
            CELL_TRANSITION_DROP_ROLL_UNDER) {
            record = manufacture_item(
                CELL_TRANSITION_ITEM_CLASS, CELL_TRANSITION_ITEM_KIND,
                QMAJIK_RANDOM_CHOICE, CELL_TRANSITION_ITEM_LEVEL,
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
            place_on_map(row, column, record);
        }
        shared_game_state.screen_cells[row][column].flags |=
            QMAJIK_TERRAIN_CHANGED;
        if (shared_game_state.focus_actor == shared_game_state.hero &&
            can_see_coordinate(
                shared_game_state.focus_actor, row, column) != 0)
            write_message_line(cell_transition_message);
    }
    return 0;
}
