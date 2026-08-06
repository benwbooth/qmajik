#define QMAJIK_TURBO_CALL_HEADER "prlcall.h"
#include "qapi.h"
#include "actors.h"
#include "parldata.h"
/*
 * Parley, appraisal, exchange, and supporting combat logic.
 *
 * The original module used two routines through alternate, ABI-compatible
 * names.  Keeping those aliases inside this translation unit lets Turbo C
 * emit its native PUSH CS / near CALL form without an OMF code slicer.
 */

/* The party slot array: twenty-five far pointers shared by the level
   transition (source_records, srclists.c) and the party collector
   (related_results, partycol.c).  Slot 0 holds the player (newgame.c). */
enum parley_storage_layout {
    PARLEY_RESERVED_STATE_BYTES = 400
};

/* Runtime state in the original data-group order. */
void far *shared_far_buffer = 0;           /* shared workspace (bufalloc.c) */
unsigned int shared_far_buffer_size = QMAJIK_INITIAL_FAR_BUFFER_BYTES;
void far *shared_far_buffer_cursor = 0;
static unsigned char parley_reserved_state[PARLEY_RESERVED_STATE_BYTES] = {0};
                                        /* Unreferenced spacer that preserves
                                           the original data-group layout. */
int shared_far_buffer_ready = 0;
qmajik_holder_record far *first_source_head = 0;
parley_party_slot_storage parley_party_slots = {{0}};
qmajik_link_node far *second_source_head = 0;

/* Effective "seeing" score: effect 0x410 totalled over the stats byte
   at +0x1a; sight.c turns 100 minus this into its notice threshold. */
int effective_seeing(qmajik_actor far *actor)
{
    register int effective_stealth;

    effective_stealth = actor->stats->stealth;
    effective_stealth = total_actor_effect(
        actor, QMAJIK_TAG_SEEING, effective_stealth);
    return effective_stealth;
}

typedef int (far *parley_effect_handler)(
    void far *target,
    qmajik_effect_record far *effect, int running_to_hit);

extern unsigned char master_variant_table_end;
/* The handler table at 0x4_E121 (master_variant_table_end + 1584). */
#define effect_handlers \
    ((parley_effect_handler *)(&master_variant_table_end + \
                               QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

/* Let every kind-0x408 record on the owner's effect chain run its
   handler over the running value, then add a 1..2 roll (3 minus a d2). */
int run_to_hit_handlers(void far *record, qmajik_item far *owner,
                        int base_to_hit)
{
    qmajik_effect_record far *effect;
    register int adjusted_to_hit;

    adjusted_to_hit = base_to_hit;
    play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
    effect = owner->effects;
    while (effect != 0) {
        effect = (qmajik_effect_record far *)find_record_by_kind(
            effect, QMAJIK_TAG_TO_HIT_BONUS);
        if (effect == 0)
            break;
        if (effect->handler != 0)
            adjusted_to_hit = effect_handlers[effect->handler](
                record, effect, adjusted_to_hit);
        if (effect != 0)
            effect = effect->next;
    }
    return QMAJIK_TO_HIT_BONUS_COMPLEMENT -
           random_below(QMAJIK_TO_HIT_BONUS_ROLL_FACES) +
           adjusted_to_hit;
}

/* ===== Begin inlined source: attack.c ===== */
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
/* ===== End inlined source: attack.c ===== */
#undef hero

/* ===== Begin inlined source: linktier.c ===== */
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
/* ===== End inlined source: linktier.c ===== */

#define actor_record parley_nearby_actor
/* ===== Begin inlined source: nearpos.c ===== */
#include "qapi.h"
#include "actors.h"
/* Expanding-perimeter placement search recovered from MAJIK.EXE. */


/* Walk rings of growing radius (1..7) around the actor's square -
   right/left columns first, then bottom/top rows - and drop the
   payload on the first accepting cell; with no taker it lands at 0,0. */
int place_near_actor(qmajik_actor far *actor, void far *payload)
{
    int actor_column;
    int row;
    int column;
    register int radius;
    register int actor_row;

    actor_row = actor->row;
    actor_column = actor->column;
    for (radius = 1; radius < QMAJIK_NEARBY_SEARCH_RADIUS_END; ++radius) {
        for (row = actor_row - radius; row <= actor_row + radius; ++row) {
            if (cell_accepts_object(row, actor_column + radius)) {
                place_cell_payload(row, actor_column + radius, payload);
                return 1;
            }
            if (cell_accepts_object(row, actor_column - radius)) {
                place_cell_payload(row, actor_column - radius, payload);
                return 1;
            }
        }
        for (column = actor_column - radius;
             column <= actor_column + radius; ++column) {
            if (cell_accepts_object(actor_row + radius, column)) {
                place_cell_payload(actor_row + radius, column, payload);
                return 1;
            }
            if (cell_accepts_object(actor_row - radius, column)) {
                place_cell_payload(actor_row - radius, column, payload);
                return 1;
            }
        }
    }
    place_cell_payload(0, 0, payload);
    return 1;
}
/* ===== End inlined source: nearpos.c ===== */
#undef actor_record

/* ===== Begin inlined source: gather.c ===== */
#include "qapi.h"
#include "actors.h"
/* Nearby-result collection into an intrusive list recovered from MAJIK.EXE. */


/* Drain every matching node for the square from the owner itself, from
   each of its sixteen equipment slots, and from its pack, appending
   each taken result to the output chain. */
int gather_square_records(qmajik_holder_record far * far *holder_head,
                          qmajik_holder_record far * far *output,
                          qmajik_actor far *owner)
{
    qmajik_holder_record far *taken_record;
    qmajik_item far *item;
    qmajik_item far * far *slot;
    register int index;

    if (owner != 0) {
        goto owner_result_check;
owner_result_body:
            if (*output != 0) {
                taken_record->next = *output;
                taken_record->next->previous = taken_record;
            }
            *output = taken_record;
owner_result_check:
        taken_record = take_holder_of_creature(holder_head, owner);
        if (taken_record != 0)
            goto owner_result_body;

        if (owner->equipment_slots != 0) {
            slot = owner->equipment_slots;
            for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
                item = *slot;
                while (item != 0) {
                    goto slot_result_check;
slot_result_body:
                        if (*output != 0) {
                            taken_record->next = *output;
                            taken_record->next->previous = taken_record;
                        }
                        *output = taken_record;
slot_result_check:
                    taken_record = take_holder_of_item(holder_head, item);
                    if (taken_record != 0)
                        goto slot_result_body;
                    item = item->next;
                }
                ++slot;
            }
        }

        item = owner->inventory;
        while (item != 0) {
            goto loose_result_check;
loose_result_body:
                if (*output != 0) {
                    taken_record->next = *output;
                    taken_record->next->previous = taken_record;
                }
                *output = taken_record;
loose_result_check:
            taken_record = take_holder_of_item(holder_head, item);
            if (taken_record != 0)
                goto loose_result_body;
            item = item->next;
        }
    }
    return 0;
}
/* ===== End inlined source: gather.c ===== */

/* ===== Begin inlined source: appraise.c ===== */
#include "qapi.h"
#include "actors.h"
/* Appraise an item from its base value, properties, and seller charisma. */

/* Contextual name for a property record in the canonical effect chain. */
typedef qmajik_effect_record appraisal_effect;

/* 33-byte variant descriptor; the base value sits at +0x10. */
/* Eleven-byte kind entry from a class table (catalog 7). */
/* Item record view (recomp/NAMING.md item family). */
extern unsigned char item_definition_data;
#define value_class_tables \
    ((qmajik_item_kind far * far *)(&item_definition_data + \
        QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* The one variant table whose items are priced per unit: their value
   multiplies by the quantity effect (kind 10). */
#define per_unit_descriptors \
    ((qmajik_item_variant far *)(&item_definition_data + \
        QMAJIK_PER_UNIT_VARIANT_TABLE_OFFSET))

/* Appraise an item: start from its descriptor's base value; per-unit
   kinds multiply it by the quantity effect's magnitude; otherwise each
   master-table property record (kind bit 0x8000) adds 500 per
   magnitude point, skipping flag-chained continuation records.  The
   appraiser's effective charisma (effect 0x462 over base +0x0b) above
   twelve then adjusts the price by (charisma - 24) twelfths - the
   second subtraction is in the original. */
unsigned long appraise_item(
    qmajik_actor far *actor,
    qmajik_item far *object)
{
    qmajik_item_variant far *descriptor;
    appraisal_effect far *record;
    unsigned long appraised_value;
    register int adjustment;

    descriptor = &value_class_tables[object->item_class]
                 [object->kind]
                     .variants[object->variant];
    appraised_value = descriptor->base_value;

    if (value_class_tables[object->item_class]
            [object->kind].variants ==
        per_unit_descriptors) {
        while ((record = find_record_by_kind(
                    object->effects, QMAJIK_EFFECT_QUANTITY)) != 0) {
            appraised_value *= record->magnitude;
            return appraised_value;
        }
        return appraised_value;
    } else {
        record = object->effects;
        while (record != 0) {
            if ((record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
                appraised_value += record->magnitude *
                                   QMAJIK_PROPERTY_VALUE_PER_MAGNITUDE;
            while (record != 0 &&
                   (record->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                record = record->next;
            if (record != 0)
                record = record->next;
        }
    }

    adjustment = total_actor_effect(actor, QMAJIK_TAG_CHARISMA,
                                    actor->stats->base_stats[
                                        QMAJIK_CHARISMA_BASE_STAT_INDEX]);
    adjustment -= QMAJIK_AVERAGE_CHARISMA;
    if (adjustment > 0)
        appraised_value +=
            (appraised_value * (adjustment - QMAJIK_AVERAGE_CHARISMA)) /
            QMAJIK_CHARISMA_PRICE_DIVISOR;
    return appraised_value;
}
/* ===== End inlined source: appraise.c ===== */

/* ===== Begin inlined source: givechng.c ===== */
#include "qapi.h"
#include "qconst.h"
#include "records.h"
/* Parley coin-change construction recovered from MAJIK.EXE. */

/* Contextual name for the canonical coin-count effect. */
typedef qmajik_effect_record change_record;

/* Item record view; only the effect chain is touched. */
struct change_item {
    char record_header[QMAJIK_POOL_RECORD_BYTES];
    change_record far *effects;         /* +0x14 */
};

struct change_actor;


/* Pay an amount out in coins: one class-7 kind-2 item per denomination
   (variants 3..0 = 1000/100/10/1), its quantity effect (kind 10) set
   to the coin count, inserted into the actor's pack. */
int give_parley_change(struct change_actor far *actor, int amount)
{
    struct change_item far *item;
    change_record far *record;
    int index;
    int denomination_variant;
    register int denomination;
    register int count;

    denomination = QMAJIK_COIN_HIGHEST_DENOMINATION;
    denomination_variant = QMAJIK_COIN_HIGHEST_VARIANT;
    index = 0;
    while (index < QMAJIK_COIN_DENOMINATION_COUNT) {
        count = amount / denomination;
        if (count != 0) {
            item = manufacture_item(
                QMAJIK_COIN_ITEM_CLASS, QMAJIK_COIN_ITEM_KIND,
                denomination_variant, QMAJIK_COIN_ITEM_LEVEL,
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
            record = find_record_by_kind(
                item->effects, QMAJIK_EFFECT_QUANTITY);
            if (record != 0)
                record->magnitude = count;
            insert_inventory_chain(actor, item);
        }
        amount -= count * denomination;
        denomination /= QMAJIK_COIN_DENOMINATION_DIVISOR;
        --denomination_variant;
        ++index;
    }
    return 0;
}
/* ===== End inlined source: givechng.c ===== */
/* ===== Begin inlined source: partycol.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "parldata.h"
/* Party collection into the shared slot array recovered from MAJIK.EXE. */

typedef qmajik_actor related_node;

/* Head of the live-creature chain (0x4_06AF, catalog 11). */
#define first_creature \
    (*(related_node far **)(QMAJIK_GAME_DATA_BASE + \
        QMAJIK_CREATURE_LIST_OFFSET))


/* Gather a creature and every live creature owned by it (its party)
   into the shared slot array - at most twenty-four - clearing each
   one's quarry; the slot after the last is zeroed.  Returns the count. */
int collect_party(related_node far *record)
{
    register int count;
    related_node far *node;

    count = 0;
    parley_related_results[count] = record;
    ++count;
    record->quarry = 0L;
    node = first_creature;
    while (node != 0) {
        if (node->leader == record) {
            parley_related_results[count] = node;
            ++count;
            node->quarry = 0L;
        }
        if (count == QMAJIK_MAX_PARTY_FOLLOWERS)
            break;
        node = node->next;
    }
    parley_related_results[count] = 0;
    return count;
}
/* ===== End inlined source: partycol.c ===== */
/* ===== Begin inlined source: srclists.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "parldata.h"
/* Party carry-over between levels recovered from MAJIK.EXE. */

typedef qmajik_link_node source_node;


/* Head of the holders/event list (0x4_06A1, catalog 11). */
#define holders_head \
    (*(qmajik_holder_record far * far *)(QMAJIK_GAME_DATA_BASE + \
                                      QMAJIK_EVENT_QUEUE_HEAD_OFFSET))
/* Head of the live-creature chain (0x4_06AF, catalog 11). */
#define creature_chain_head \
    (*(char far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_CREATURE_LIST_OFFSET))

/* Empty the collected party slots into the transit lists: each record
   is unlinked from the live-creature chain, detached from its square,
   pushed onto second_source_head, and its holder records are drained
   into first_source_head. */
int detach_party_for_transit(void)
{
    void far *record;
    register int index;

    index = 0;
    record = parley_source_records[index++];
    second_source_head = 0;
    first_source_head = 0;

    while (record != 0) {
        unlink_node_from(&creature_chain_head, record);
        detach_actor_from_cell(record);
        prepend_node(&second_source_head, record);
        gather_square_records(&holders_head, &first_source_head,
                              (qmajik_actor far *)record);
        record = parley_source_records[index++];
    }
    return 0;
}

/* Replant the carried party: the first slot record lands on the given
   square, the rest ring outward around it via place_near_actor, all
   rejoin the live-creature chain, and the drained holder records are
   spliced back onto the front of the holders list. */
int replant_party(int row, int column)
{
    source_node far *record;
    qmajik_holder_record far *cursor;
    register int index;

    index = 0;
    record = parley_source_records[index++];
    place_cell_payload(row, column, record);
    goto append_record;

link_record:
    place_near_actor((qmajik_actor far *)parley_source_records[0], record);

append_record:
    prepend_node(&creature_chain_head, record);
    record = parley_source_records[index++];
    if (record != 0)
        goto link_record;

    if (first_source_head != 0) {
        cursor = first_source_head;
        while (cursor->next != 0)
            cursor = cursor->next;
        cursor->next = holders_head;
        if (holders_head != 0)
            cursor->next->previous = cursor;
        holders_head = first_source_head;
        first_source_head = 0;
    }
    return 0;
}
/* ===== End inlined source: srclists.c ===== */
/* ===== Begin inlined source: namefind.c ===== */
#include "qapi.h"
#include "qconst.h"
/* First-letter lookup in the name-template table. */

extern char far * far command_text[];
extern unsigned char far menu_display_data;
/* Fifty-two far pointers at menu_display_data+0xDF2 (catalog 7 NAME_TEMPLATES). */
#define command_text \
    ((char far * far *)(&menu_display_data + \
        QMAJIK_NAME_TEMPLATE_TABLE_OFFSET))

/* Return the index of the first of the fifty-two template strings whose
   first character matches; falls off the table (52) with no match. */
int find_name_template_by_letter(char command)
{
    char text[QMAJIK_ITEM_KIND_NAME_BYTES];
    register int index;

    for (index = 0; index < QMAJIK_NAME_TEMPLATE_COUNT; ++index) {
        strcpy(text, command_text[index]);
        if (command == text[0])
            break;
    }
    return index;
}

#undef command_text
/* ===== End inlined source: namefind.c ===== */
/* ===== Begin inlined source: exchange.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Actor-to-actor object exchange recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer

static char exchange_quantity_prompt[] = "How many? [0 - %d] ";
static char exchange_aborted[] = "exchange aborted";
static char exchange_take_format[] = "you take a%s";
static char exchange_give_format[] = "you give a%s";

/* Move one chosen item from the source to the recipient: a stacked item
   (quantity effect, kind 10) may be split by a typed amount, an item in
   a hand first asks its kind-0x3eb handlers (a nonzero return vetoes
   letting go), and the hero's side of the exchange is reported.
   Returns the item handed over, or null. */
qmajik_item far *exchange_object(qmajik_actor far *source,
                                 qmajik_actor far *recipient)
{
    qmajik_item far *item;
    qmajik_item far *copy;
    qmajik_pool_record far *record;
    int not_in_hands;
    char amount_text[QMAJIK_EXCHANGE_AMOUNT_TEXT_BYTES];
    register int amount;
    register int remainder;

    item = select_applicable_object(source, 0);
    if (item == 0)
        return item;

    remainder = 0;
    if ((record = find_record_by_kind(
             item->effects, QMAJIK_EFFECT_QUANTITY)) != 0) {
        if (record->magnitude > 1) {
            sprintf(message_buffer, exchange_quantity_prompt,
                    record->magnitude);
            write_message_line(message_buffer);
            read_text_input(amount_text);
            amount = atol(amount_text);
        } else
            amount = 1;
        if (amount == 0)
            return 0;
        if (amount < record->magnitude)
            remainder = record->magnitude - amount;
    }

    not_in_hands = 0;
    if (source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item &&
        any_effect_handles(
            source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]->effects,
                           QMAJIK_TAG_FASTENED_ITEM, source) != 0)
        return 0;

    if (source->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item &&
        source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
        any_effect_handles(
            source->equipment_slots[QMAJIK_LEFT_HAND_SLOT]->effects,
                           QMAJIK_TAG_FASTENED_ITEM, source) != 0)
        return 0;

    if (source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
        source->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item)
        not_in_hands = 1;

    if (remainder != 0) {
        /* split the stack: the clone leaves with the typed amount */
        copy = clone_object_record(item);
        record = find_record_by_kind(
            item->effects, QMAJIK_EFFECT_QUANTITY);
        record->magnitude = remainder;
        record = find_record_by_kind(
            copy->effects, QMAJIK_EFFECT_QUANTITY);
        record->magnitude = amount;
        item = copy;
    } else if (not_in_hands != 0) {
        unlink_actor_node(source, item);
    } else {
        if (source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
            source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
        if (source->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
            source->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
    }

    if (insert_inventory_chain(recipient, item) != 0) {
        write_message_line(exchange_aborted);
        return 0;
    }

    if (shared_game_state.hero == recipient) {
        sprintf(message_buffer, exchange_take_format,
                format_item_display_name(item));
    } else if (shared_game_state.hero == source) {
        sprintf(message_buffer, exchange_give_format,
                format_item_display_name(item));
    }
    write_message_line(message_buffer);
    return item;
}
/* ===== End inlined source: exchange.c ===== */

typedef qmajik_link_node parley_list_node;

/* Push a record onto the front of a doubly-linked list. */
int prepend_node(parley_list_node far * far *head,
                 parley_list_node far *record)
{
    record->next = *head;
    record->previous = 0;
    if (*head != 0)
        record->next->previous = record;
    *head = record;
    return 0;
}

/* Unlink a record from a doubly-linked list and clear its links. */
int unlink_node_from(parley_list_node far * far *head,
                     parley_list_node far *record)
{
    if (*head == record)
        *head = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    if (record->previous != 0)
        record->previous->next = record->next;
    record->previous = 0;
    record->next = 0;
    return 0;
}

/* ===== Begin inlined source: bufalloc.c ===== */
#include "qapi.h"
#include "qconst.h"
#include "parldata.h"
/* Fixed-width text padding and the shared far-buffer allocator. */



/* Pad the string with spaces through one complete display line. */
int pad_line_to_forty(char far *text)
{
    register int length;

    length = 0;
    while (*text != 0) {
        ++text;
        ++length;
    }
    while (length < QMAJIK_TEXT_LINE_COLUMNS) {
        *text = ' ';
        ++text;
        ++length;
    }
    *text = 0;
    return 0;
}

/* Claim the shared far buffer: try 32000 bytes and halve on failure;
   under a thousand bytes the "gb1" failure is reported.  The cursor
   starts at the base and the ready flag is cleared. */
int allocate_shared_far_buffer(void)
{
    void far *allocated;

    goto allocate;
retry:
    shared_far_buffer_size = shared_far_buffer_size /
                             QMAJIK_BUFFER_RETRY_DIVISOR;
    if (shared_far_buffer_size < QMAJIK_MINIMUM_FAR_BUFFER_BYTES)
        report_cell_group_failure("gb1");
allocate:
    allocated = farmalloc((unsigned long)shared_far_buffer_size);
    if (!allocated)
        goto retry;
    shared_far_buffer_cursor = shared_far_buffer = allocated;
    shared_far_buffer_ready = 0;
    return 0;
}
/* ===== End inlined source: bufalloc.c ===== */
