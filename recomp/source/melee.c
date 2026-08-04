#include "gstate.h"
/* Melee-hit damage, weapon handling, armour, and defender reactions. */

struct melee_record {
    struct melee_record far *next;
    char unused_04[6];
    int selector;
    char unused_0c[2];
    int key;
};

struct melee_statistics {
    char unused_00[6];
    unsigned char strength;
    char unused_07[6];
    unsigned char damage_bonus;
    int maximum_health;
    int health;
    char unused_12[9];
    unsigned char resistance;
};

struct melee_item {
    struct melee_item far *next;
    char unused_04[6];
    unsigned char durability;
    char unused_0b[2];
    unsigned char position_row;
    unsigned char position_column;
    unsigned char variant;
    char unused_10[2];
    unsigned char type;
    unsigned char group;
    struct melee_record far *records;
};

struct melee_equipment {
    struct melee_item far *main_hand;
    struct melee_item far *off_hand;
};

struct melee_actor {
    char unused_00[8];
    struct melee_record far *records;
    struct melee_actor far *owner;
    struct melee_actor far *target;
    struct melee_statistics far *statistics;
    char unused_18[4];
    struct melee_equipment far *equipment;
    char unused_20[6];
    unsigned char subtype;
    unsigned char class_number;
    char unused_28[3];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    char unused_2e[2];
    unsigned char state_flags;
};

struct melee_damage_descriptor {
    char unused_00[0x0a];
    int dice_count;
    int dice_sides;
    int dice_base;
    char unused_10[0x0f];
    unsigned int flags;
};

struct melee_item_definition {
    char unused_00[5];
    struct melee_damage_descriptor far *descriptors;
    char unused_09[2];
};

struct melee_shared_state {
    char unused_0000[0x143];
    struct melee_actor far *focus;
};

#define melee_shared (*(struct melee_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char nd003a;
#define melee_definition_groups \
    ((struct melee_item_definition far * far *)(&nd003a + 16765U))
typedef int (far *melee_damage_action)(
    struct melee_actor far *actor, struct melee_record far *record);
extern unsigned char type_data_tail;
#define melee_damage_actions \
    ((melee_damage_action far *)(&type_data_tail + 1584U))
extern char far shared_message_buffer[];
#define melee_message_buffer shared_message_buffer

char health_tier_message_0[] = " mortally injured!";
char health_tier_message_1[] = " slightly hurt!";
char health_tier_message_2[] = " badly damaged!";
char health_tier_message_3[] = " wounded!";
char health_tier_message_4[] = " seriously wounded!";
char health_tier_message_5[] = " severely injured!";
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
#ifndef QMAJIK_C337_HEALTH_TABLE_DEFINED
char far *melee_health_messages[] = {
    health_tier_message_0,
    health_tier_message_1,
    health_tier_message_2,
    health_tier_message_3,
    health_tier_message_4,
    health_tier_message_5
};
#endif

extern int total_actor_effect(struct melee_actor far *actor,
                               int kind, int seed);
extern struct melee_record far *find_record_by_key_8(
    struct melee_record far *records, int key);
extern struct melee_record far *find_record_by_key_14(
    struct melee_record far *records, int key);
extern void play_sound_effect(int sound);
extern void write_message_line(char far *message);
extern int remove_actor_record();
extern int add_random_rolls(int base, int count, int sides);
extern void visit_action_nodes(struct melee_record far *records,
                                 int key,
                                 struct melee_actor far *target);
extern int apply_material_reaction(struct melee_actor far *target,
                                struct melee_item far *item, int damage);
extern int resolve_actor_attack(struct melee_actor far *attacker,
                                  struct melee_actor far *defender);
extern int intercept_damage_with_shield(struct melee_actor far *actor, int damage);
extern void sprintf(char far *destination,
                                 char far *format, ...);
extern void strcpy(char far *destination, char far *source);
extern void strcat(char far *destination, char far *source);
extern char far *describe_related_owner(struct melee_actor far *actor);
extern int find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
extern void visible_actor_reaction(struct melee_actor far *actor);
extern int random_below(int maximum);
extern void create_actor_position_record(struct melee_actor far *actor);
extern void destroy_actor(struct melee_actor far *actor);
extern void remove_actor_effect_chain(struct melee_actor far *actor,
                                struct melee_record far *record);
extern void select_record_mode(struct melee_actor far *actor, int state);

int melee_apply_hit_damage(struct melee_actor far *attacker,
                           struct melee_actor far *defender)
{
    struct melee_damage_descriptor far *descriptor;
    struct melee_damage_descriptor far *descriptors;
    struct melee_item far *item = 0;
    struct melee_record far *run_record;
    struct melee_record far *on_damage;
    int remaining_health;
    int health_tier;
    int strength;
    int subtype;
    int weapon_rolled;
    register int damage = 0;
    register int armour;

    strength = total_actor_effect(
        attacker, 0x406, attacker->statistics->strength);
    damage += (strength - 18) / 2;
    damage = damage < 0 ? 0 : damage;
    damage += total_actor_effect(
        attacker, 0x409, attacker->statistics->damage_bonus);

    armour = total_actor_effect(defender, 0x1d, 0);
    if (defender != melee_shared.focus)
        armour *= 3;
    armour = armour > 90 ? 90 : armour;

    if (attacker->equipment == 0)
        goto apply_damage;
    weapon_rolled = 0;
    if (attacker->equipment->main_hand == 0)
        goto offhand_gate;

    item = attacker->equipment->main_hand;
    if (find_record_by_key_8(item->records, 0x4c) != 0) {
        play_sound_effect(0x13);
        if (attacker == melee_shared.focus)
            write_message_line(corrosion_message);
        --item->durability;
        if (item->durability <= 0) {
            if (attacker->equipment->main_hand ==
                attacker->equipment->off_hand)
                attacker->equipment->off_hand = 0;
            attacker->equipment->main_hand = 0;
            if (attacker == melee_shared.focus)
                write_message_line(crumble_message);
            item->position_row = 0;
            item->position_column = 0;
            remove_actor_record(item, 0);
        }
    }

    descriptors = melee_definition_groups[item->group][item->type].descriptors;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & 0x100) != 0) {
        damage += add_random_rolls(descriptor->dice_base,
                                  descriptor->dice_count,
                                  descriptor->dice_sides);
        weapon_rolled = 1;
    }
    visit_action_nodes(item->records, 0x402, defender);
    if ((defender->flags & 0x80) != 0)
        return 1;
    damage = apply_material_reaction(defender, item, damage);
    if ((defender->flags & 0x80) != 0)
        return 1;

offhand_gate:
    subtype = attacker->subtype;
    if (weapon_rolled != 0) {
        if (attacker->class_number != 0)
            goto apply_damage;
        if (strength <= 18)
            goto apply_damage;
        if (subtype != 1 && subtype != 0x15 && subtype != 4 &&
            subtype != 5 && subtype != 3 && subtype != 0x0d &&
            subtype != 0x0f && subtype != 6)
            goto apply_damage;
    }
    if (attacker->equipment->off_hand == 0)
        goto apply_damage;
    if (attacker->equipment->off_hand == attacker->equipment->main_hand)
        goto apply_damage;

    item = attacker->equipment->off_hand;
    if (find_record_by_key_8(item->records, 0x4c) != 0) {
        play_sound_effect(0x13);
        if (attacker == melee_shared.focus)
            write_message_line(corrosion_message);
        --item->durability;
        if (item->durability <= 0) {
            attacker->equipment->off_hand = 0;
            if (attacker == melee_shared.focus)
                write_message_line(crumble_message);
            item->position_row = 0;
            item->position_column = 0;
            remove_actor_record(item, 0);
        }
    }

    descriptors = melee_definition_groups[item->group][item->type].descriptors;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & 0x100) == 0)
        goto apply_damage;
    if (weapon_rolled != 0) {
        if (resolve_actor_attack(attacker, defender) == 0)
            goto apply_damage;
        play_sound_effect(1);
    }
    damage += add_random_rolls(descriptor->dice_base,
                              descriptor->dice_count,
                              descriptor->dice_sides);
    visit_action_nodes(item->records, 0x402, defender);
    if ((defender->flags & 0x80) != 0)
        return 1;
    damage = apply_material_reaction(defender, item, damage);
    if ((defender->flags & 0x80) != 0)
        return 1;

apply_damage:
    on_damage = find_record_by_key_14(defender->records, 0x405);
    if (on_damage != 0)
        melee_damage_actions[on_damage->selector](defender, on_damage);

    damage = intercept_damage_with_shield(defender, damage);
    armour += total_actor_effect(
        defender, 0x40a, defender->statistics->resistance);
    armour = armour > 90 ? 90 : armour;
    damage = damage - (damage * armour) / 100;
    damage = damage < 0 ? 0 : damage;
    defender->statistics->health -= damage;
    remaining_health = defender->statistics->health;

    if (attacker == melee_shared.focus) {
        sprintf(melee_message_buffer,
                             damage_message_format, damage);
        write_message_line(melee_message_buffer);
    }

    if (remaining_health > 0)
        health_tier = defender->statistics->maximum_health / remaining_health;
    else
        health_tier = 0;

    if (health_tier == 0 || health_tier >= 2) {
        if (defender != melee_shared.focus) {
            strcpy(melee_message_buffer, health_the_message);
            if (find_visible_actor(
                    melee_shared.focus->row, melee_shared.focus->column,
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
        if (health_tier < 5)
            strcat(melee_message_buffer,
                                 melee_health_messages[health_tier]);
        else
            strcat(melee_message_buffer,
                                 melee_health_messages[5]);

        if (defender == melee_shared.focus ||
            find_visible_actor(
                melee_shared.focus->row, melee_shared.focus->column,
                defender->row, defender->column) != 0)
            write_message_line(melee_message_buffer);
    }

    if (defender == melee_shared.focus) {
        visible_actor_reaction(defender);
    } else if (defender->owner == 0 && random_below(20) < 3) {
        write_message_line(pain_message);
        create_actor_position_record(defender);
    }

    if (defender->statistics->health < 0)
        destroy_actor(defender);
    if ((defender->flags & 0x80) != 0)
        return 1;
    if ((run_record = find_record_by_key_8(defender->records, 0x1a)) != 0)
        remove_actor_effect_chain(defender, run_record);

    if (defender == melee_shared.focus || defender->owner != 0) {
        if ((defender->flags & 1) != 0)
            return 1;
        if (find_visible_actor(
                melee_shared.focus->row, melee_shared.focus->column,
                defender->row, defender->column) != 0) {
            if ((defender->flags & 4) != 0)
                write_message_line(melee_interrupted_message);
            else
                write_message_line(wakes_message);
        }
    } else {
        defender->state_flags &= 0xfe;
        if ((defender->flags & 2) != 0 &&
            find_visible_actor(
                melee_shared.focus->row, melee_shared.focus->column,
                defender->row, defender->column) != 0)
            write_message_line(wakes_message);
    }
    select_record_mode(defender, 1);
    return 1;
}
