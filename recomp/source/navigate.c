#include "gstate.h"
/* Actor navigation-direction selection recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x10];
    struct actor_record far *linked_actor;
    char unused_14[0x17];
    unsigned char row;
    unsigned char column;
};

struct shared_navigation_state_record {
    char unused_0000[0x10];
    int column_delta[10];
    int row_delta[10];
    char unused_0038[0x10b];
    struct actor_record far *current_actor;
};

#define shared_navigation_state \
    (*(struct shared_navigation_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int cell_accepts_object(int row, int column);
extern int path_reaches_coordinate(struct actor_record far *actor,
                                   int row, int column);
extern int direction_from_delta(int row_delta, int column_delta);
#ifdef QMAJIK_NAV_TRANSLATION_UNIT
extern int try_actor_direction_fallbacks();
#else
extern int try_actor_direction_fallbacks(struct actor_record far *actor,
                                         int direction);
#endif

void choose_actor_navigation(struct actor_record far *actor)
{
    register int direction;
    register int candidate;

    if (actor->linked_actor != 0) {
        direction = 0;
        if (find_visible_actor(actor->linked_actor->row,
                               actor->linked_actor->column,
                               actor->row, actor->column) != 0) {
            for (candidate = 1; candidate < 10; ++candidate) {
                if (candidate != 5 &&
                    cell_accepts_object(
                        actor->row +
                            shared_navigation_state.row_delta[candidate],
                        actor->column +
                            shared_navigation_state.column_delta[candidate]) !=
                        0 &&
                    path_reaches_coordinate(
                        actor->linked_actor,
                        actor->row +
                            shared_navigation_state.row_delta[candidate],
                        actor->column +
                            shared_navigation_state.column_delta[candidate]) ==
                        0) {
                    direction = candidate;
                    break;
                }
            }
        }
        if (direction == 0)
            direction = direction_from_delta(
                actor->row - actor->linked_actor->row,
                actor->column - actor->linked_actor->column);
    } else {
        direction = direction_from_delta(
            actor->row - shared_navigation_state.current_actor->row,
            actor->column - shared_navigation_state.current_actor->column);
    }
    try_actor_direction_fallbacks(actor, direction);
}
