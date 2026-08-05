#include "qapi.h"
#include "gstate.h"
/* Burning-damage effect tick recovered from MAJIK.EXE. */

#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int count_effect_amount();
#endif
#ifndef __clang__
extern void far * destroy_actor();
#endif
#ifndef __clang__
extern int write_message_line();
#endif

char actor_damage_message[] = "you are on fire";
char actor_resource_message[] = "you are burned";

/* One tick of burning ("you are on fire"): on a coin flip the effect's
   magnitude, less the victim's kind-9 fire-resistance total (tripled for
   anything that is not the hero, capped at 90%), may come out of the
   victim's hit points.  Answers 1 when the bearer was already gone, the
   effect freed, or the victim dies of it. */
int apply_probabilistic_actor_damage(qmajik_actor far *actor,
                                     qmajik_pool_record far *effect)
{
    register int amount;
    register int resistance;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    if (effect->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(2) - 1) {
        amount = effect->magnitude;
        play_sound_effect(QMAJIK_SOUND_HISS_CONTINUOUS);
        if (shared_game_state.hero == actor && random_below(10) < 4)
            write_message_line(actor_damage_message);

        /* kind 9: the fire-resistance effect total */
        resistance = count_effect_amount(actor, 9);
        if (shared_game_state.hero != actor)
            resistance *= 3;
        resistance = resistance > 90 ? 90 : resistance;
        amount -= amount * resistance / 100;
        amount = amount < 0 ? 0 : amount;

        if (random_below(10) < 6) {
            actor->stats->hit_points -= amount;
            if (shared_game_state.hero == actor)
                write_message_line(actor_resource_message);
        }
        if (actor->stats->hit_points < 0) {
            destroy_actor(actor);
            return 1;
        }
    }
    return 0;
}
