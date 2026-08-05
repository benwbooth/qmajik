#include "qapi.h"
#include "gstate.h"
/* Attack-speed tier from dexterity and held-item weight, recovered from
   MAJIK.EXE. */

/* Tier 1..5 from effective dexterity (breaks at 11/18/25/32), adjusted
   by the held item's grade against effective strength: one tier up when
   twice the grade is under the strength, one down when the grade is
   exactly double it, floored to tier 1 when heavier still. */
int attack_speed_tier(qmajik_actor far *actor)
{
    int score;
    int divisor;
    qmajik_item far *held;
    register int tier;
    register int held_grade;

    score = total_actor_effect(
        actor, QMAJIK_TAG_DEXTERITY,
        actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]);
    if (score < QMAJIK_SPEED_TIER_TWO_THRESHOLD)
        tier = QMAJIK_SPEED_TIER_MINIMUM;
    else if (score < QMAJIK_SPEED_TIER_THREE_THRESHOLD)
        tier = QMAJIK_SPEED_TIER_TWO;
    else if (score < QMAJIK_SPEED_TIER_FOUR_THRESHOLD)
        tier = QMAJIK_SPEED_TIER_THREE;
    else if (score < QMAJIK_SPEED_TIER_FIVE_THRESHOLD)
        tier = QMAJIK_SPEED_TIER_FOUR;
    else
        tier = QMAJIK_SPEED_TIER_FIVE;

    held_grade = 0;
    if (actor->equipment_slots != 0) {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != 0) {
            held = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
            held_grade = held->grade;
            if (held_grade <= 0)
                held_grade = QMAJIK_DEFAULT_HELD_ITEM_GRADE;
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != 0) {
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] !=
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]) {
                held = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
                held_grade = held->grade;
                if (held_grade <= 0)
                    held_grade = QMAJIK_DEFAULT_HELD_ITEM_GRADE;
            }
        }
    }

    divisor = total_actor_effect(
        actor, QMAJIK_TAG_STRENGTH,
        actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]);
    if (held_grade * QMAJIK_LIGHT_ITEM_GRADE_MULTIPLIER / divisor == 0)
        ++tier;
    if (held_grade / divisor == QMAJIK_SPEED_TIER_TWO)
        --tier;
    if (held_grade / divisor > QMAJIK_SPEED_TIER_TWO)
        tier = QMAJIK_SPEED_TIER_MINIMUM;
    tier = tier <= 0 ? QMAJIK_SPEED_TIER_MINIMUM : tier;
    return tier;
}
