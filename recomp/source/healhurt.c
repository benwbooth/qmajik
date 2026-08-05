#include "qapi.h"
#include "gstate.h"
/* Actor healing or pain effect recovered from MAJIK.EXE. */

enum healing_or_pain_rule {
    HEALING_PAIN_KIND_THREE = 3,
    HEALING_PAIN_KIND_FIVE = 5,
    HEALING_PAIN_KIND_SIX = 6,
    HEALING_PAIN_KIND_NINE = 9,
    HEALING_PAIN_DICE_COUNT = 1,
    HEALING_PAIN_AMOUNT_DIVISOR = 6,
    HEALING_PAIN_DICE_BASE = 6,
    HEALING_RECOVERY_DIVISOR = 30
};
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int roll_dice_total(int count, int sides, int bonus);
#endif
#ifndef __clang__
extern void far *destroy_actor();
#endif
#ifndef __clang__
extern int draw_hit_points(qmajik_actor far *actor);
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char pain_message[] = "the monster cringes in pain!";
static char player_better_message[] = "you feel better";
static char monster_better_message[] = "it feels better";
#endif

/* Healing harms creature kinds 3, 5, 6, and 9 (a d(amount/6+1)+6 roll of
   damage, dying below zero); everyone else regains max*amount/30 hit
   points, capped at maximum, and the hero's panel line is redrawn. */
int apply_healing_or_pain(qmajik_actor far *actor,
                          qmajik_effect_record far *effect)
{
    if (actor->kind_index == HEALING_PAIN_KIND_THREE ||
        actor->kind_index == HEALING_PAIN_KIND_FIVE ||
        actor->kind_index == HEALING_PAIN_KIND_SIX ||
        actor->kind_index == HEALING_PAIN_KIND_NINE) {
        write_message_line(pain_message);
        actor->stats->hit_points -= roll_dice_total(
            HEALING_PAIN_DICE_COUNT,
            effect->magnitude / HEALING_PAIN_AMOUNT_DIVISOR + 1,
            HEALING_PAIN_DICE_BASE);
        if (actor->stats->hit_points < 0)
            destroy_actor(actor);
    } else {
        actor->stats->hit_points += actor->stats->maximum_hit_points *
            effect->magnitude / HEALING_RECOVERY_DIVISOR;
        actor->stats->hit_points =
            actor->stats->hit_points > actor->stats->maximum_hit_points
                ? actor->stats->maximum_hit_points
                : actor->stats->hit_points;
        if (shared_game_state.hero == actor) {
            write_message_line(player_better_message);
            draw_hit_points(actor);
        } else {
            write_message_line(monster_better_message);
        }
    }
    return 1;
}
