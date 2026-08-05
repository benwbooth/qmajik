#include "qapi.h"
#include "gstate.h"
/* Focused-actor random actions recovered from MAJIK.EXE. */

enum focus_action_rule {
    FOCUS_ACTION_ROLL_FACES = 20,
    RANDOM_FOCUS_SKIP_THRESHOLD = 4,
    RANDOM_FOCUS_RELEASE_THRESHOLD = 14,
    SOURCE_FOCUS_VARIANT_THRESHOLD = 11,
    SOURCE_FOCUS_RELEASE_THRESHOLD = 5,
    SOURCE_FOCUS_CREATURE_KIND = 3,
    SOURCE_FOCUS_SINGLE_COUNT = 1
};
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int populate_actors();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

/* Breeder-effect handler: after a one-in-five skip, the acting creature
   spawns one more of its own kind, variant, and level beside itself. A
   non-hero spawner usually sheds the effect, then pays its pace
   cost into its banked moves.  The first two arguments are ignored. */
int apply_random_focus_action(int dispatch_context, int dispatch_code,
                              void far *effect)
{
    if (random_below(FOCUS_ACTION_ROLL_FACES) <
        RANDOM_FOCUS_SKIP_THRESHOLD)
        return 0;

    populate_actors(shared_game_state.focus_actor->kind_index,
                    shared_game_state.focus_actor->variant,
                    shared_game_state.focus_actor->level,
                    SOURCE_FOCUS_SINGLE_COUNT,
                    shared_game_state.focus_actor->row,
                    shared_game_state.focus_actor->column);
    if (shared_game_state.focus_actor != shared_game_state.hero) {
        if (random_below(FOCUS_ACTION_ROLL_FACES) <
            RANDOM_FOCUS_RELEASE_THRESHOLD)
            detach_and_free_effect(shared_game_state.focus_actor, effect);
    }
    shared_game_state.focus_actor->stored_moves +=
        pace_after_effects(shared_game_state.focus_actor);
    return 1;
}

/* Spawner-effect handler for kind 3: variant by coin flip, level from
   the effect's magnitude, count selected by the population factory,
   and position arguments passed through. A non-hero spawner sheds the
   effect 4 times in 20 and pays its pace cost. */
int apply_source_focus_action(qmajik_effect_record far *source,
                              int row, int column)
{
    register int mode;

    mode = random_below(FOCUS_ACTION_ROLL_FACES) <
        SOURCE_FOCUS_VARIANT_THRESHOLD ? 0 : 1;
    populate_actors(SOURCE_FOCUS_CREATURE_KIND, mode, source->magnitude,
                    QMAJIK_RANDOM_CHOICE, row, column);
    if (shared_game_state.focus_actor != shared_game_state.hero &&
        random_below(FOCUS_ACTION_ROLL_FACES) <
            SOURCE_FOCUS_RELEASE_THRESHOLD)
        detach_and_free_effect(shared_game_state.focus_actor, source);
    if (shared_game_state.focus_actor != shared_game_state.hero)
        shared_game_state.focus_actor->stored_moves +=
            pace_after_effects(shared_game_state.focus_actor);
    return 1;
}
