#include "qapi.h"
#include "gstate.h"
/* Actor directed-walk update recovered from MAJIK.EXE. */

enum directed_walk_rule {
    QMAJIK_DIRECTED_WALK_ESCAPE_KEY = 27,
    QMAJIK_DIRECTED_WALK_DIRECTION_FACES = 9,
    QMAJIK_DIRECTED_WALK_DIRECTION_CENTER = 5,
    QMAJIK_DIRECTED_WALK_SCROLL_MODE = 4
};
#ifndef __clang__
extern int kbhit(void);
#endif
#ifndef __clang__
extern int getch(void);
#endif
#ifndef __clang__
extern void detach_and_free_effect(qmajik_actor far *actor,
                                   qmajik_effect_record far *action);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int object_attempt_step(qmajik_actor far *actor, int direction);
#endif
#ifndef __clang__
extern int refresh_actor_view_edges();
#endif
#ifndef __clang__
extern int adjust_scrolling_view(int row, int column, int direction, int mode,
                                 unsigned char glyph);
#endif
#ifndef __clang__
extern int select_terrain_direction();
#endif

/* Advance a directed walk (the running command) by one step.  Escape
   aborts it (removing the walk record and banking one move); confusion
   effect on the walker randomises the heading.  After a successful step
   the hero's view edges are refreshed and the view scrolled; the corridor
   logic in select_terrain_direction then stops the walk or turns it.
   Returns 0 only when the step itself failed. */
int update_actor_directed_walk(qmajik_actor far *actor,
                               qmajik_effect_record far *action)
{
    int move_result;
    int key;
    int adjustment;
    register int direction;

    if ((key = kbhit()) != 0 &&
        (key = getch()) == QMAJIK_DIRECTED_WALK_ESCAPE_KEY) {
        detach_and_free_effect(actor, action);
        ++actor->stored_moves;
        return 1;
    }

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        while ((direction = random_below(
                    QMAJIK_DIRECTED_WALK_DIRECTION_FACES)) ==
               QMAJIK_DIRECTED_WALK_DIRECTION_CENTER)
            ;
    } else {
        direction = action->magnitude;
    }

    move_result = object_attempt_step(actor, direction);
    if (move_result != 0) {
        if (shared_game_state.hero == actor)
            refresh_actor_view_edges(actor);
        adjustment = adjust_scrolling_view(actor->row, actor->column,
                                           direction,
                                           QMAJIK_DIRECTED_WALK_SCROLL_MODE,
                                           actor->glyph);
        if (adjustment != 0) {
            detach_and_free_effect(actor, action);
            return 1;
        }
    }

    if (move_result == 0) {
        detach_and_free_effect(actor, action);
        adjust_scrolling_view(actor->row, actor->column,
                              direction, QMAJIK_DIRECTED_WALK_SCROLL_MODE,
                              actor->glyph);
    } else {
        if ((adjustment =
                 select_terrain_direction(actor, action->magnitude)) < 0)
            detach_and_free_effect(actor, action);
        if (adjustment > 0)
            action->magnitude = adjustment;
        if (move_result != 0)
            return 1;
    }
    return 0;
}
