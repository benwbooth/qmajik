#include "qapi.h"
#include "gstate.h"
/* Actor retreat-direction selection recovered from MAJIK.EXE. */

enum retreat_direction_rule {
    RETREAT_DIRECTION_UNSET = 0
};
#ifndef __clang__
extern int cell_accepts_object(int row, int column);
#endif
#ifndef __clang__
extern int can_see_coordinate(qmajik_actor far *actor,
                                   int row, int column);
#endif
#ifndef __clang__
extern int direction_from_delta(int row_delta, int column_delta);
#endif
#ifdef QMAJIK_NAV_TRANSLATION_UNIT
#ifndef __clang__
extern int try_actor_direction_fallbacks();
#endif
#else
#ifndef __clang__
extern int try_actor_direction_fallbacks(qmajik_actor far *actor,
                                         int direction);
#endif
#endif

/* Pick a retreat direction.  With a quarry that can currently see the
   actor, prefer the first adjacent passable square the quarry cannot
   reach with a straight path (a hiding step); otherwise step directly
   away from the quarry, or away from the hero when nothing has been
   fixed on.  The pick is handed to the fallback ladder, which veers
   around blocked squares. */
void choose_retreat_direction(qmajik_actor far *actor)
{
    register int direction;
    register int candidate;

    if (actor->quarry != 0) {
        direction = RETREAT_DIRECTION_UNSET;
        if (find_visible_actor(actor->quarry->row,
                               actor->quarry->column,
                               actor->row, actor->column) != 0) {
            for (candidate = QMAJIK_DIRECTION_SOUTHWEST;
                 candidate < QMAJIK_DIRECTION_TABLE_ENTRIES; ++candidate) {
                if (candidate != QMAJIK_DIRECTION_CENTER &&
                    cell_accepts_object(
                        actor->row +
                            shared_game_state.row_steps[candidate],
                        actor->column +
                            shared_game_state.column_steps[candidate]) !=
                        0 &&
                    can_see_coordinate(
                        actor->quarry,
                        actor->row +
                            shared_game_state.row_steps[candidate],
                        actor->column +
                            shared_game_state.column_steps[candidate]) ==
                        0) {
                    direction = candidate;
                    break;
                }
            }
        }
        if (direction == RETREAT_DIRECTION_UNSET)
            direction = direction_from_delta(
                actor->row - actor->quarry->row,
                actor->column - actor->quarry->column);
    } else {
        direction = direction_from_delta(
            actor->row - shared_game_state.hero->row,
            actor->column - shared_game_state.hero->column);
    }
    try_actor_direction_fallbacks(actor, direction);
}
