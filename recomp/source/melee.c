#include "qapi.h"
#include "items.h"
#include "gstate.h"
/* Melee-hit damage, weapon wear, armour, and defender reactions,
   recovered from MAJIK.EXE. */

enum melee_rule {
    MELEE_STRENGTH_DAMAGE_THRESHOLD = 18,
    MELEE_STRENGTH_DAMAGE_DIVISOR = 2,
    MELEE_NONHERO_ARMOUR_MULTIPLIER = 3,
    MELEE_MAXIMUM_ARMOUR_PERCENT = 90,
    MELEE_PERCENT_SCALE = 100,
    MELEE_WEAPON_DAMAGE_ROLLED = 1,
    MELEE_HEALTH_MESSAGE_MINIMUM_TIER = 2,
    MELEE_PAIN_ROLL = 20,
    MELEE_PAIN_LIMIT = 3
};

typedef int melee_damage_points;
typedef int melee_armour_percent;

typedef qmajik_effect_record melee_effect;

/* 33-byte item variant descriptor (catalog 7). */
/* Eleven-byte kind entry from a class table (catalog 7). */
/* Game-state block view; only the hero pointer at +0x143 is read. */

extern unsigned char item_definition_data;
/* The per-class kind tables at 0x4_4C67 (catalog 7). */
#define melee_class_tables \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
typedef int (far *melee_handler)(
    qmajik_actor far *actor, melee_effect far *record);
extern unsigned char master_variant_table_end;
/* The handler table at 0x4_E121, indexed by a record's +0x0a word. */
#define melee_handlers \
    ((melee_handler far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))
extern char far shared_message_buffer[];
#define melee_message_buffer shared_message_buffer
#define melee_hands(actor) \
    ((qmajik_equipped_hands far *)(actor)->equipment_slots)
#define melee_effects(actor) \
    ((melee_effect far *)(actor)->effects)

char health_mortally_injured_message[] = " mortally injured!";
char health_slightly_hurt_message[] = " slightly hurt!";
char health_badly_damaged_message[] = " badly damaged!";
char health_wounded_message[] = " wounded!";
char health_seriously_wounded_message[] = " seriously wounded!";
char health_severely_injured_message[] = " severely injured!";
char corrosion_message[] = "the poison corrodes the weapon";
char crumble_message[] = "the weapon crumbles!";
char damage_message_format[] = "you do %d hit points of damage.";
char health_the_message[] = "the ";
char health_monster_message[] = "monster";
char health_is_message[] = " is";
char health_you_are_message[] = "you are";
char pain_message[] = "it screams out in pain!";
char melee_interrupted_message[] = "the spellcast is interrupted!";
char wakes_message[] = "it wakes up!";
#ifndef QMAJIK_POOL_HEALTH_TABLE_DEFINED
char far *melee_health_messages[] = {
    health_mortally_injured_message,
    health_slightly_hurt_message,
    health_badly_damaged_message,
    health_wounded_message,
    health_seriously_wounded_message,
    health_severely_injured_message
};
#endif

#ifndef __clang__
extern int total_actor_effect(qmajik_actor far *actor,
                               int kind, int seed);
#endif
#ifndef __clang__
extern melee_effect far *find_record_by_kind(
    melee_effect far *effects, int kind);
#endif
#ifndef __clang__
extern melee_effect far *find_record_by_tag(
    melee_effect far *effects, int tag);
#endif
#ifndef __clang__
extern void play_sound_effect(qmajik_sound_effect sound);
#endif
#ifndef __clang__
extern void write_message_line(char far *message);
#endif
#ifndef __clang__
extern int remove_actor_record();
#endif
#ifndef __clang__
extern int roll_dice_total(int base, int count, int sides);
#endif
#ifndef __clang__
extern void any_effect_handles(melee_effect far *effects,
                                 int tag,
                                 qmajik_actor far *target);
#endif
#ifndef __clang__
extern int apply_material_reaction(qmajik_actor far *target,
                                qmajik_item far *item, int damage);
#endif
#ifndef __clang__
extern int resolve_actor_attack(qmajik_actor far *attacker,
                                  qmajik_actor far *defender);
#endif
#ifndef __clang__
extern int intercept_damage_with_shield(qmajik_actor far *actor, int damage);
#endif
#ifndef __clang__
extern void sprintf(char far *destination,
                                 char far *format, ...);
#endif
#ifndef __clang__
extern void strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern void strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern char far *describe_related_owner(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
#endif
#ifndef __clang__
extern void visible_actor_reaction(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int random_below(int maximum);
#endif
#ifndef __clang__
extern void create_actor_position_record(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern void destroy_actor(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern void detach_and_free_effect(qmajik_actor far *actor,
                                melee_effect far *record);
#endif
#ifndef __clang__
extern void set_record_state(qmajik_actor far *actor, int state);
#endif

/* Resolve a landed melee hit.  Damage builds from the strength total
   (the amount over 18, halved) and the damage total, plus each wielding
   hand's weapon dice; a poison effect on a weapon
   corrodes it a point per hit until it crumbles.  Only a hero of the
   listed classes with strength past 18 swings the off-hand weapon too.
   The defender's armour totals (grip resistance tripled off-hero, then armour,
   each capped at 90%) shave the damage before it lands; the hit then
   drives the health-tier message, pain squeal, possible death, waking
   or spell interruption, and finally puts the defender in hunting mode
   (hunting). */
int melee_apply_hit_damage(qmajik_actor far *attacker,
                           qmajik_actor far *defender)
{
    qmajik_item_variant far *descriptor;
    qmajik_item_variant far *descriptors;
    qmajik_item far *item = 0;
    melee_effect far *run_record;
    melee_effect far *on_damage;
    int remaining_health;
    int health_tier;
    int strength;
    int variant;
    int weapon_rolled;
    register melee_damage_points damage = 0;
    register melee_armour_percent armour;

    strength = total_actor_effect(
        attacker, QMAJIK_TAG_STRENGTH,
        attacker->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]);
    damage += (strength - MELEE_STRENGTH_DAMAGE_THRESHOLD) /
              MELEE_STRENGTH_DAMAGE_DIVISOR;
    damage = damage < 0 ? 0 : damage;
    damage += total_actor_effect(
        attacker, QMAJIK_TAG_DAMAGE_BONUS, attacker->stats->damage);

    armour = total_actor_effect(defender,
                                QMAJIK_EFFECT_GRIP_RESISTANCE, 0);
    if (defender != shared_game_state.hero)
        armour *= MELEE_NONHERO_ARMOUR_MULTIPLIER;
    armour = armour > MELEE_MAXIMUM_ARMOUR_PERCENT
                 ? MELEE_MAXIMUM_ARMOUR_PERCENT
                 : armour;

    if (melee_hands(attacker) == 0)
        goto apply_damage;
    weapon_rolled = 0;
    if (melee_hands(attacker)->right_hand == 0)
        goto offhand_gate;

    item = melee_hands(attacker)->right_hand;
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_POISON) != 0) {
        play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
        if (attacker == shared_game_state.hero)
            write_message_line(corrosion_message);
        --item->quality;
        if (item->quality <= 0) {
            if (melee_hands(attacker)->right_hand ==
                melee_hands(attacker)->left_hand)
                melee_hands(attacker)->left_hand = 0;
            melee_hands(attacker)->right_hand = 0;
            if (attacker == shared_game_state.hero)
                write_message_line(crumble_message);
            item->row = 0;
            item->column = 0;
            remove_actor_record(item, 0);
        }
    }

    descriptors = melee_class_tables[item->item_class][item->kind].variants;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) != 0) {
        damage += roll_dice_total(descriptor->secondary_dice_base,
                                  descriptor->secondary_dice_count,
                                  descriptor->secondary_dice_faces);
        weapon_rolled = MELEE_WEAPON_DAMAGE_ROLLED;
    }
    any_effect_handles(item->effects, QMAJIK_TAG_ITEM_IMPACT, defender);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    damage = apply_material_reaction(defender, item, damage);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

offhand_gate:
    variant = attacker->variant;
    if (weapon_rolled != 0) {
        if (attacker->kind_index != QMAJIK_HERO_KIND)
            goto apply_damage;
        if (strength <= MELEE_STRENGTH_DAMAGE_THRESHOLD)
            goto apply_damage;
        if (variant != QMAJIK_CLASS_ROW_01 &&
            variant != QMAJIK_CLASS_ROW_21 &&
            variant != QMAJIK_CLASS_ROW_04 &&
            variant != QMAJIK_CLASS_ROW_05 &&
            variant != QMAJIK_CLASS_ROW_03 &&
            variant != QMAJIK_CLASS_ROW_13 &&
            variant != QMAJIK_CLASS_ROW_15 &&
            variant != QMAJIK_CLASS_ROW_06)
            goto apply_damage;
    }
    if (melee_hands(attacker)->left_hand == 0)
        goto apply_damage;
    if (melee_hands(attacker)->left_hand ==
        melee_hands(attacker)->right_hand)
        goto apply_damage;

    item = melee_hands(attacker)->left_hand;
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_POISON) != 0) {
        play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
        if (attacker == shared_game_state.hero)
            write_message_line(corrosion_message);
        --item->quality;
        if (item->quality <= 0) {
            melee_hands(attacker)->left_hand = 0;
            if (attacker == shared_game_state.hero)
                write_message_line(crumble_message);
            item->row = 0;
            item->column = 0;
            remove_actor_record(item, 0);
        }
    }

    descriptors = melee_class_tables[item->item_class][item->kind].variants;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) == 0)
        goto apply_damage;
    if (weapon_rolled != 0) {
        if (resolve_actor_attack(attacker, defender) == 0)
            goto apply_damage;
        play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
    }
    damage += roll_dice_total(descriptor->secondary_dice_base,
                              descriptor->secondary_dice_count,
                              descriptor->secondary_dice_faces);
    any_effect_handles(item->effects, QMAJIK_TAG_ITEM_IMPACT, defender);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    damage = apply_material_reaction(defender, item, damage);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

apply_damage:
    /* A tag-0x405 record reacts to incoming damage through its handler. */
    on_damage = find_record_by_tag(
        melee_effects(defender), QMAJIK_TAG_TOUCH_PRIMARY);
    if (on_damage != 0)
        melee_handlers[on_damage->handler](defender, on_damage);

    damage = intercept_damage_with_shield(defender, damage);
    armour += total_actor_effect(
        defender, QMAJIK_TAG_ARMOUR_OR_POWER, defender->stats->armour_base);
    armour = armour > MELEE_MAXIMUM_ARMOUR_PERCENT
                 ? MELEE_MAXIMUM_ARMOUR_PERCENT
                 : armour;
    damage = damage - (damage * armour) / MELEE_PERCENT_SCALE;
    damage = damage < 0 ? 0 : damage;
    defender->stats->hit_points -= damage;
    remaining_health = defender->stats->hit_points;

    if (attacker == shared_game_state.hero) {
        sprintf(melee_message_buffer,
                             damage_message_format, damage);
        write_message_line(melee_message_buffer);
    }

    if (remaining_health > 0)
        health_tier = defender->stats->maximum_hit_points / remaining_health;
    else
        health_tier = 0;

    if (health_tier == 0 ||
        health_tier >= MELEE_HEALTH_MESSAGE_MINIMUM_TIER) {
        if (defender != shared_game_state.hero) {
            strcpy(melee_message_buffer, health_the_message);
            if (find_visible_actor(
                    shared_game_state.hero->row, shared_game_state.hero->column,
                    defender->row, defender->column) != 0)
                strcat(melee_message_buffer,
                                     describe_related_owner(defender));
            else
                strcat(melee_message_buffer,
                                     health_monster_message);
            strcat(melee_message_buffer, health_is_message);
        } else {
            strcpy(melee_message_buffer,
                               health_you_are_message);
        }
        if (health_tier < QMAJIK_HEALTH_TIER_MAXIMUM_INDEX)
            strcat(melee_message_buffer,
                                 melee_health_messages[health_tier]);
        else
            strcat(melee_message_buffer,
            melee_health_messages[QMAJIK_HEALTH_TIER_MAXIMUM_INDEX]);

        if (defender == shared_game_state.hero ||
            find_visible_actor(
                shared_game_state.hero->row, shared_game_state.hero->column,
                defender->row, defender->column) != 0)
            write_message_line(melee_message_buffer);
    }

    if (defender == shared_game_state.hero) {
        visible_actor_reaction(defender);
    } else if (defender->leader == 0 &&
               random_below(MELEE_PAIN_ROLL) < MELEE_PAIN_LIMIT) {
        write_message_line(pain_message);
        create_actor_position_record(defender);
    }

    if (defender->stats->hit_points < 0)
        destroy_actor(defender);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    /* Being hit stops the defender's running effect. */
    if ((run_record = find_record_by_kind(
             melee_effects(defender), QMAJIK_EFFECT_REMOVED_ON_HIT)) != 0)
        detach_and_free_effect(defender, run_record);

    if (defender == shared_game_state.hero || defender->leader != 0) {
        if ((defender->state_flags & QMAJIK_CREATURE_HUNTING) != 0)
            return 1;
        if (find_visible_actor(
                shared_game_state.hero->row, shared_game_state.hero->column,
                defender->row, defender->column) != 0) {
            if ((defender->state_flags & QMAJIK_CREATURE_CASTING) != 0)
                write_message_line(melee_interrupted_message);
            else
                write_message_line(wakes_message);
        }
    } else {
        defender->modes &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
        if ((defender->state_flags & QMAJIK_CREATURE_ASLEEP) != 0 &&
            find_visible_actor(
                shared_game_state.hero->row, shared_game_state.hero->column,
                defender->row, defender->column) != 0)
            write_message_line(wakes_message);
    }
    set_record_state(defender, QMAJIK_CREATURE_HUNTING);
    return 1;
}

#undef melee_effects
#undef melee_hands
