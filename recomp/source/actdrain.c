#include "qapi.h"
#include "gstate.h"
/* Cold-drain effect tick recovered from MAJIK.EXE. */

#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int count_effect_amount();
#endif
#ifndef __clang__
extern void far * destroy_actor();
#endif

char drain_start_message[] = "you are frostbitten!";
char drain_continue_message[] = "you are freezing";

/* One tick of the cold drain: on a random_below(10) >= 6 roll the effect
   loses a quarter of its magnitude plus one; spent (<= 2) it is removed,
   otherwise the remainder comes out of the victim's hit points after the
   cold-resistance total (tripled for anything that is not the hero,
   capped at 90%).  Answers 1 when the bearer was already gone or dies. */
int apply_actor_resource_drain(qmajik_actor far *actor,
                               qmajik_pool_record far *effect)
{
    register int amount;
    register int resistance;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    if (effect->flags != QMAJIK_RECORD_FREED && random_below(10) >= 6) {
        if (shared_game_state.hero == actor)
            write_message_line(drain_start_message);

        amount = effect->magnitude - effect->magnitude / 4 - 1;
        if (amount <= 2) {
            detach_and_free_effect(actor, effect);
        } else {
            effect->magnitude = amount;
            if (shared_game_state.hero == actor &&
                random_below(10) < 4)
                write_message_line(drain_continue_message);

            resistance = count_effect_amount(
                actor, QMAJIK_EFFECT_COLD_RESISTANCE);
            if (shared_game_state.hero != actor)
                resistance *= 3;
            resistance = resistance > 90 ? 90 : resistance;
            amount -= amount * resistance / 100;
            amount = amount < 0 ? 0 : amount;
            actor->stats->hit_points -= amount;
            if (actor->stats->hit_points < 0) {
                destroy_actor(actor);
                return 1;
            }
        }
    }
    return 0;
}
