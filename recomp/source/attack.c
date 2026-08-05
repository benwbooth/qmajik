#include "qapi.h"
#include "items.h"
#include "gstate.h"
/* Actor-to-actor attack resolution recovered from MAJIK.EXE. */

typedef qmajik_item attack_item;

/* 33-byte variant descriptor (catalog 7): the dice words and the flag
   word (bit 0x100 = the weapon carries to-hit dice). */
/* Eleven-byte kind entry from a class table (catalog 7). */
/* Effect record view; only the magnitude is read. */
typedef qmajik_effect_record attack_effect;

extern unsigned char item_definition_data;
#define attack_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + \
        QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define hero \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + \
        QMAJIK_HERO_POINTER_OFFSET))
extern char far shared_message_buffer[];
#define attack_message_buffer shared_message_buffer
#define attack_hands(actor) \
    ((qmajik_equipped_hands far *)(actor)->equipment_slots)

#ifndef __clang__
extern int roll_dice_total(int base, int dice_count, int dice_faces);
#endif
#ifndef __clang__
extern int find_visible_actor(int first_row, int first_column,
                              int second_row, int second_column);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern char far *describe_related_owner(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern void write_message_line(char far *message);
#endif
#ifndef __clang__
extern void set_record_state(qmajik_actor far *actor,
                               int enabled);
#endif
#ifndef __clang__
extern int pace_after_effects(qmajik_actor far *actor);
#endif

char attack_message_start[] = "you ";
char attack_hit_message[] = "hit the ";
char attack_miss_message[] = "try to hit the ";
char attack_hidden_target[] = "monster";
char attack_message_end[] = "!";

/* Roll the attack: a helpless target (kind 0x4b or 0x4a effect) is hit
   at 91%; otherwise chance = effective to-hit (effect 0x408 over the
   +0x0c seed) plus each held weapon's to-hit dice (descriptor flag
   0x100), plus the attacker's effective dexterity minus the target's,
   plus the target's kind-0x411 modifier, +20 when the target cannot
   see the attacker, minus a kind-0x8f penalty and 10 more when the
   target is airborne, clamped to 6..95.  The hero's swing prints its
   message, a sleeping target wakes with banked move credit, and the
   target fixes on its attacker.  Returns 1 on a hit. */
int resolve_actor_attack(qmajik_actor far *attacker,
                         qmajik_actor far *target)
{
    qmajik_item_variant far *descriptor;
    qmajik_item_variant far *descriptors;
    attack_item far *item;
    attack_effect far *effect;
    int attack_hit;
    register int chance;
    register int effective_dexterity;

    play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);

    if (find_record_by_kind(
            target->effects, QMAJIK_EFFECT_HELPLESS_PRIMARY) != 0 ||
        find_record_by_kind(
            target->effects, QMAJIK_EFFECT_HELPLESS_SECONDARY) != 0) {
        chance = QMAJIK_HELPLESS_TARGET_HIT_CHANCE;
    } else {
        chance = total_actor_effect(attacker, QMAJIK_TAG_TO_HIT_BONUS,
                                    attacker->stats->to_hit);

        if (attack_hands(attacker) != 0) {
            if (attack_hands(attacker)->right_hand != 0) {
                item = attack_hands(attacker)->right_hand;
                descriptors =
                    (attack_groups[item->item_class] + item->kind)->variants;
                descriptor = descriptors + item->variant;
                if ((descriptor->flags &
                     QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) != 0)
                    chance += roll_dice_total(
                        descriptor->primary_dice_base, descriptor->primary_dice_count,
                        descriptor->primary_dice_faces);
            }

            if (attack_hands(attacker)->left_hand != 0 &&
                attack_hands(attacker)->left_hand !=
                    attack_hands(attacker)->right_hand) {
                item = attack_hands(attacker)->left_hand;
                descriptors =
                    (attack_groups[item->item_class] + item->kind)->variants;
                descriptor = descriptors + item->variant;
                if ((descriptor->flags &
                     QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) != 0)
                    chance += roll_dice_total(
                        descriptor->primary_dice_base, descriptor->primary_dice_count,
                        descriptor->primary_dice_faces);
            }
        }

        effective_dexterity = total_actor_effect(
            attacker, QMAJIK_TAG_DEXTERITY,
            attacker->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]);
        chance += effective_dexterity;
        effective_dexterity = total_actor_effect(
            target, QMAJIK_TAG_DEXTERITY,
            target->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]);
        chance -= effective_dexterity;
        chance += total_actor_effect(
            target, QMAJIK_TAG_TARGET_TO_HIT_MODIFIER, 0);

        if (find_visible_actor(target->row, target->column,
                               attacker->row, attacker->column) == 0)
            chance += QMAJIK_UNSEEN_ATTACKER_BONUS;

        if ((effect = find_record_by_kind(
                 target->effects,
                 QMAJIK_EFFECT_AIRBORNE_HIT_PENALTY)) != 0)
            chance -= effect->magnitude;
        if ((target->modes & QMAJIK_CREATURE_FLYING) != 0)
            chance -= QMAJIK_AIRBORNE_TARGET_PENALTY;

        chance = chance <= QMAJIK_ATTACK_CHANCE_FLOOR_TEST
                     ? QMAJIK_ATTACK_CHANCE_MINIMUM
                     : chance;
        chance = chance > QMAJIK_ATTACK_CHANCE_MAXIMUM
                     ? QMAJIK_ATTACK_CHANCE_MAXIMUM
                     : chance;
    }

    if (random_below(QMAJIK_PERCENT_ROLL_FACES) < chance)
        attack_hit = 1;
    else
        attack_hit = 0;

    if (hero == attacker) {
        strcpy(attack_message_buffer, attack_message_start);
        if (attack_hit != 0)
            strcat(attack_message_buffer, attack_hit_message);
        else
            strcat(attack_message_buffer, attack_miss_message);

        if (find_visible_actor(hero->row, hero->column,
                               target->row, target->column) != 0)
            strcat(attack_message_buffer,
                   describe_related_owner(target));
        else
            strcat(attack_message_buffer, attack_hidden_target);
        strcat(attack_message_buffer, attack_message_end);
        write_message_line(attack_message_buffer);

        if ((target->state_flags & QMAJIK_CREATURE_ASLEEP) != 0) {
            set_record_state(target, 1);
            target->stored_moves +=
                pace_after_effects(target) /
                    QMAJIK_SLEEP_RECOVERY_PACE_DIVISOR +
                1;
        }
    }
    target->quarry = attacker;
    return attack_hit;
}

#undef attack_hands
