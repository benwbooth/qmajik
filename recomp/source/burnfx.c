#include "qapi.h"
#include "gstate.h"
/* Conditional actor-damage effect recovered from MAJIK.EXE. */

enum conditional_fire_rule {
    QMAJIK_FIRE_HIGH_TEMPERAMENT_INDEX = 135,
    QMAJIK_FIRE_LOW_TEMPERAMENT_INDEX = 136,
    QMAJIK_FIRE_KIND_VULNERABILITY_INDEX = 137,
    QMAJIK_FIRE_HIGH_TEMPERAMENT_MINIMUM = 6,
    QMAJIK_FIRE_LOW_TEMPERAMENT_MAXIMUM = 2,
    QMAJIK_FIRE_VULNERABLE_CREATURE_KIND = 11,
    QMAJIK_FIRE_RETREAT_HEALTH_DIVISOR = 3,
    QMAJIK_FIRE_DAMAGE_BASE = 5
};

#define QMAJIK_FIRE_HIGH_TEMPERAMENT_EFFECT \
    (QMAJIK_MASTER_VARIANT_MARK | QMAJIK_FIRE_HIGH_TEMPERAMENT_INDEX)
#define QMAJIK_FIRE_LOW_TEMPERAMENT_EFFECT \
    (QMAJIK_MASTER_VARIANT_MARK | QMAJIK_FIRE_LOW_TEMPERAMENT_INDEX)
#define QMAJIK_FIRE_KIND_VULNERABILITY_EFFECT \
    (QMAJIK_MASTER_VARIANT_MARK | QMAJIK_FIRE_KIND_VULNERABILITY_INDEX)

static char stops_fighting_message[] = "it quits fighting you";
static char burning_message[] = "it burns like fire!";
static char pain_message[] = "it wails at the pain!";

/* Conditional fire damage: the three master effects select high
   temperaments, low temperaments, or the one vulnerable creature kind.
   The vulnerable kind drops its quarry and stops noticing below one third
   health. Whoever qualifies loses d(magnitude) plus the base damage and
   dies below zero. */
int apply_conditional_damage(qmajik_actor far *actor,
                             qmajik_effect_record far *effect)
{
    switch (effect->kind) {
    case QMAJIK_FIRE_HIGH_TEMPERAMENT_EFFECT:
        if (actor->temperament < QMAJIK_FIRE_HIGH_TEMPERAMENT_MINIMUM)
            return 0;
        break;
    case QMAJIK_FIRE_LOW_TEMPERAMENT_EFFECT:
        if (actor->temperament > QMAJIK_FIRE_LOW_TEMPERAMENT_MAXIMUM)
            return 0;
        break;
    case QMAJIK_FIRE_KIND_VULNERABILITY_EFFECT:
        if (actor->kind_index != QMAJIK_FIRE_VULNERABLE_CREATURE_KIND)
            return 0;
        if (actor->stats->hit_points <
            actor->stats->maximum_hit_points /
                QMAJIK_FIRE_RETREAT_HEALTH_DIVISOR) {
            write_message_line(stops_fighting_message);
            actor->quarry = 0;
            actor->modes |= QMAJIK_CREATURE_NEVER_NOTICES;
        }
        break;
    }

    actor->stats->hit_points -=
        random_below(effect->magnitude) + QMAJIK_FIRE_DAMAGE_BASE;
    if (shared_game_state.hero == actor)
        write_message_line(burning_message);
    else
        write_message_line(pain_message);
    if (actor->stats->hit_points < 0)
        destroy_actor(actor);
    return 0;
}

#undef QMAJIK_FIRE_KIND_VULNERABILITY_EFFECT
#undef QMAJIK_FIRE_LOW_TEMPERAMENT_EFFECT
#undef QMAJIK_FIRE_HIGH_TEMPERAMENT_EFFECT
