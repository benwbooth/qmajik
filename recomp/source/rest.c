#include "qapi.h"
#include "records.h"
#include "gstate.h"
/* Actor rest/recovery update recovered from MAJIK.EXE. */

enum actor_rest_rule {
    QMAJIK_HEALTH_RECOVERY_STAT = 2,
    QMAJIK_ENERGY_RECOVERY_STAT = 3,
    QMAJIK_REST_RECOVERY_DIVISOR = 6,
    QMAJIK_REST_RECOVERY_BASE = 1,
    QMAJIK_REST_RECOVERY_ROLL_FACES = 20,
    QMAJIK_REST_RECOVERY_ROLL_BELOW = 11,
    QMAJIK_REST_PACE_MULTIPLIER = 2
};
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern void draw_hit_points(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern void draw_mana(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern void refresh_actor_view_edges(qmajik_actor far *actor);
#endif

#ifdef QMAJIK_NAVIGATION_SHARED_DATA
char less_tired_message[19];
#else
char less_tired_message[] = "you are less tired";
#endif

/* Per-turn rest tick.  When the actor is the hero an 11-in-20 roll
   regains hits and energy from the two recovery stats; any tiredness
   tiredness effect is removed ("you are less tired"); resting banks
   twice the usual action cost.  Gone creatures skip it. */
int update_actor_rest(qmajik_actor far *actor)
{
    qmajik_effect_record far *effect;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0) {
        if (shared_game_state.hero == actor &&
            random_below(QMAJIK_REST_RECOVERY_ROLL_FACES) <
                QMAJIK_REST_RECOVERY_ROLL_BELOW) {
            actor->stats->hit_points +=
                actor->stats->base_stats[QMAJIK_HEALTH_RECOVERY_STAT] /
                    QMAJIK_REST_RECOVERY_DIVISOR +
                QMAJIK_REST_RECOVERY_BASE;
            actor->stats->hit_points =
                actor->stats->hit_points > actor->stats->maximum_hit_points
                    ? actor->stats->maximum_hit_points
                    : actor->stats->hit_points;
            draw_hit_points(actor);

            actor->stats->mana +=
                actor->stats->base_stats[QMAJIK_ENERGY_RECOVERY_STAT] /
                    QMAJIK_REST_RECOVERY_DIVISOR +
                QMAJIK_REST_RECOVERY_BASE;
            actor->stats->mana =
                actor->stats->mana > actor->stats->maximum_mana
                    ? actor->stats->maximum_mana
                    : actor->stats->mana;
            draw_mana(actor);
        }

        if ((effect = find_record_by_kind(
                 actor->effects, QMAJIK_EFFECT_TIRED)) != 0) {
            detach_and_free_effect(actor, effect);
            if (shared_game_state.hero == actor) {
                write_message_line(less_tired_message);
                draw_hit_points(actor);
            }
        }

        actor->stored_moves +=
            pace_after_effects(actor) * QMAJIK_REST_PACE_MULTIPLIER;
        if (shared_game_state.hero == actor)
            refresh_actor_view_edges(actor);
    }
    return 1;
}
