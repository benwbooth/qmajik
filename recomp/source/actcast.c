#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Actor-to-actor effect casting and damage resolution recovered from MAJIK.EXE. */

enum actor_cast_rule {
    ACTOR_CAST_NONHERO_RESISTANCE_MULTIPLIER = 3,
    ACTOR_CAST_MAXIMUM_RESISTANCE_PERCENT = 90,
    ACTOR_CAST_TURN_BASE_COST = 1
};

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#define cast_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#else
extern qmajik_action_definition far cast_definitions[];
#endif
#ifndef cast_message_buffer
extern char far cast_message_buffer[];
#endif


static char self_target_debug[] = "ph1";
#ifndef cast_actor_prefix
static char cast_actor_prefix[] = "the ";
#endif
#ifndef cast_actor_suffix
static char cast_actor_suffix[] = " ";
#endif
static char cast_hidden_prefix[] = "it ";
static char cast_attempt_text[] = "tries to ";
#ifndef cast_verb_suffix
static char cast_verb_suffix[] = "s";
#endif
#ifndef cast_player_target
static char cast_player_target[] = " you!";
#endif
#ifndef cast_other_target
static char cast_other_target[] = " the ";
#endif
static char cast_interrupted_text[] = "the spellcast is interrupted";
static char cast_no_hits_text[] = "no hits!";

/* Resolve one creature casting a spell at its target: confused casters
   (kind-0x89 record) step randomly instead; on a hit the target wakes,
   damage rolls off the caster's power plus 0x409 boosts, then shield,
   kind-0x1d resistance (tripled for non-heroes, capped at 90%) and
   armour-based 0x40a resistance whittle it down.  Messages are shown
   only when the hero can see the caster.  The caster pays turn credit
   scaled by its attack tier; a target below zero hits is destroyed. */
int resolve_actor_cast(qmajik_actor far *actor,
                       qmajik_pool_record far *source)
{
    int secondary_resistance;
    int resistance;
    int interrupted;
    qmajik_actor far *target;
    qmajik_pool_record far *record;
    register int damage;
    register int cast_working_state;

    if (actor->quarry == actor)
        write_message_line(self_target_debug);
    if (actor->quarry == 0)
        return 1;

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        while ((cast_working_state =
                    random_below(QMAJIK_DIRECTION_ROLL_FACES)) ==
               QMAJIK_DIRECTION_CENTER)
            ;
        cast_working_state = object_attempt_step(actor, cast_working_state);
        return cast_working_state;
    }

    target = actor->quarry;
    interrupted = 0;
    if ((record = find_record_by_kind(
             target->effects, QMAJIK_EFFECT_REMOVED_ON_HIT)) != 0)
        detach_and_free_effect(target, record);

    if ((cast_working_state =
             actor->state_flags & QMAJIK_CREATURE_HIDDEN) == 0 ||
        (cast_working_state != 0 &&
         (target->state_flags & QMAJIK_CREATURE_SEES_HIDDEN) != 0)) {
        strcpy(cast_message_buffer, cast_actor_prefix);
        strcat(cast_message_buffer, describe_related_owner(actor));
        strcat(cast_message_buffer, cast_actor_suffix);
    } else {
        strcpy(cast_message_buffer, cast_hidden_prefix);
    }

    damage = 0;
    if ((target->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

    if (resolve_actor_attack(actor, target) != 0) {
        play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
        if ((target->state_flags & QMAJIK_CREATURE_CASTING) != 0 ||
            (target->state_flags & QMAJIK_CREATURE_ASLEEP) != 0) {
            set_record_state(target, QMAJIK_CREATURE_HUNTING);
            target->stored_moves =
                shared_game_state.game_clock + ACTOR_CAST_TURN_BASE_COST;
            interrupted = 1;
        }
        strcat(
            cast_message_buffer,
            cast_definitions[source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                .name);
        strcat(cast_message_buffer, cast_verb_suffix);
        damage = total_actor_effect(actor, QMAJIK_TAG_DAMAGE_BONUS,
                                    actor->stats->damage);
    } else {
        strcat(cast_message_buffer, cast_attempt_text);
        strcat(
            cast_message_buffer,
            cast_definitions[source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                .name);
    }

    if (shared_game_state.hero == target) {
        strcat(cast_message_buffer, cast_player_target);
    } else {
        strcat(cast_message_buffer, cast_other_target);
        strcat(cast_message_buffer, describe_related_owner(target));
    }

    if (find_visible_actor(shared_game_state.hero->row,
                           shared_game_state.hero->column,
                           actor->row, actor->column) != 0)
        write_message_line(cast_message_buffer);

    if (damage != 0) {
        damage = intercept_damage_with_shield(target, damage);
        resistance = count_effect_amount(
            target, QMAJIK_EFFECT_GRIP_RESISTANCE);
        if (shared_game_state.hero != target)
            resistance =
                resistance * ACTOR_CAST_NONHERO_RESISTANCE_MULTIPLIER;
        resistance = resistance > ACTOR_CAST_MAXIMUM_RESISTANCE_PERCENT
                         ? ACTOR_CAST_MAXIMUM_RESISTANCE_PERCENT
                         : resistance;
        damage -= (damage * resistance) / QMAJIK_PERCENT_SCALE;

        secondary_resistance = total_actor_effect(
            target, QMAJIK_TAG_ARMOUR_OR_POWER,
            target->stats->armour_base);
        secondary_resistance =
            secondary_resistance > ACTOR_CAST_MAXIMUM_RESISTANCE_PERCENT
                                   ? ACTOR_CAST_MAXIMUM_RESISTANCE_PERCENT
                                   : secondary_resistance;
        damage = damage -
                 (damage * secondary_resistance) / QMAJIK_PERCENT_SCALE;
        target->stats->hit_points -= damage;
        if (target->stats->hit_points > target->stats->maximum_hit_points)
            target->stats->hit_points = target->stats->maximum_hit_points;

        if ((target->leader != 0 || shared_game_state.hero == target) &&
            interrupted != 0)
            write_message_line(cast_interrupted_text);
    }

    cast_working_state = attack_speed_tier(actor);
    if (cast_working_state == 0)
        write_message_line(cast_no_hits_text);
    actor->stored_moves += pace_after_effects(actor) / cast_working_state +
                           ACTOR_CAST_TURN_BASE_COST;
    if (actor->quarry->stats->hit_points < 0)
        destroy_actor(target);
    return 1;
}

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#undef cast_definitions
#endif
