#include "qapi.h"
#include "gstate.h"
/* Focused-actor update recovered from MAJIK.EXE. */

enum focused_actor_update_rule {
    QMAJIK_FOCUSED_ACTOR_KIND = 2,
    QMAJIK_FOCUSED_ACTOR_RELEASE_FACES = 20,
    QMAJIK_FOCUSED_ACTOR_RELEASE_BELOW = 5
};
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
/* Maps onto populate_actors' argument slots: kind and variant pair up
   into its kind far-pointer parameter, count -1 takes the census path. */
#ifndef __clang__
extern void apply_update_values(int kind, int variant, int level,
                                int count, int row, int column);
#endif
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif

/* Respawn-effect handler: stocks kind-2 creatures at the effect's
   magnitude level, count taken from the population census.  A non-hero
   bearer pays its pace cost into its banked moves and sheds the effect
   4 times in 20. */
int update_focused_actor(qmajik_effect_record far *record,
                         int row, int column)
{
    apply_update_values(QMAJIK_FOCUSED_ACTOR_KIND, QMAJIK_RANDOM_CHOICE,
                        record->magnitude, QMAJIK_RANDOM_CHOICE,
                        row, column);
    if (shared_game_state.focus_actor != shared_game_state.hero) {
        shared_game_state.focus_actor->stored_moves +=
            pace_after_effects(shared_game_state.focus_actor);
        if (random_below(QMAJIK_FOCUSED_ACTOR_RELEASE_FACES) <
                QMAJIK_FOCUSED_ACTOR_RELEASE_BELOW)
            detach_and_free_effect(shared_game_state.focus_actor, record);
    }
    return 1;
}
