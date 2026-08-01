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

extern struct melee_shared_state melee_shared;
extern struct melee_item_definition far * far melee_definition_groups[];
extern int (far *melee_damage_actions[])(
    struct melee_actor far *actor, struct melee_record far *record);
extern char far melee_message_buffer[];

char corrosion_message[1];
char crumble_message[1];
char damage_message_format[1];
char health_the_message[1];
char health_monster_message[1];
char health_is_message[1];
char health_you_are_message[1];
char pain_message[1];
char melee_interrupted_message[1];
char wakes_message[1];
char health_tier_message_0[1];
char health_tier_message_1[1];
char health_tier_message_2[1];
char health_tier_message_3[1];
char health_tier_message_4[1];
char health_tier_message_5[1];
char far *melee_health_messages[] = {
    health_tier_message_0,
    health_tier_message_1,
    health_tier_message_2,
    health_tier_message_3,
    health_tier_message_4,
    health_tier_message_5
};

extern int melee_attribute_sum(struct melee_actor far *actor,
                               int kind, int seed);
extern struct melee_record far *find_melee_primary(
    struct melee_record far *records, int key);
extern struct melee_record far *find_melee_secondary(
    struct melee_record far *records, int key);
extern void play_melee_sound(int sound);
extern void display_melee_message(char far *message);
extern int remove_melee_weapon();
extern int roll_melee_dice(int base, int count, int sides);
extern void dispatch_melee_chain(struct melee_record far *records,
                                 int key,
                                 struct melee_actor far *target);
extern int melee_material_bonus(struct melee_actor far *target,
                                struct melee_item far *item, int damage);
extern int resolve_offhand_attack(struct melee_actor far *attacker,
                                  struct melee_actor far *defender);
extern int wear_melee_armour(struct melee_actor far *actor, int damage);
extern void format_melee_message(char far *destination,
                                 char far *format, ...);
extern void copy_melee_message(char far *destination, char far *source);
extern void append_melee_message(char far *destination, char far *source);
extern char far *describe_melee_actor(struct melee_actor far *actor);
extern int melee_line_of_sight(int first_row, int first_column,
                               int second_row, int second_column);
extern void melee_hit_reaction(struct melee_actor far *actor);
extern int random_melee_value(int maximum);
extern void melee_area_burst(struct melee_actor far *actor);
extern void destroy_melee_actor(struct melee_actor far *actor);
extern void expire_melee_effect(struct melee_actor far *actor,
                                struct melee_record far *record);
extern void set_melee_actor_state(struct melee_actor far *actor, int state);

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

    strength = melee_attribute_sum(
        attacker, 0x406, attacker->statistics->strength);
    damage += (strength - 18) / 2;
    damage = damage < 0 ? 0 : damage;
    damage += melee_attribute_sum(
        attacker, 0x409, attacker->statistics->damage_bonus);

    armour = melee_attribute_sum(defender, 0x1d, 0);
    if (defender != melee_shared.focus)
        armour *= 3;
    armour = armour > 90 ? 90 : armour;

    if (attacker->equipment == 0)
        goto apply_damage;
    weapon_rolled = 0;
    if (attacker->equipment->main_hand == 0)
        goto offhand_gate;

    item = attacker->equipment->main_hand;
    if (find_melee_primary(item->records, 0x4c) != 0) {
        play_melee_sound(0x13);
        if (attacker == melee_shared.focus)
            display_melee_message(corrosion_message);
        --item->durability;
        if (item->durability <= 0) {
            if (attacker->equipment->main_hand ==
                attacker->equipment->off_hand)
                attacker->equipment->off_hand = 0;
            attacker->equipment->main_hand = 0;
            if (attacker == melee_shared.focus)
                display_melee_message(crumble_message);
            item->position_row = 0;
            item->position_column = 0;
            remove_melee_weapon(item, 0);
        }
    }

    descriptors = melee_definition_groups[item->group][item->type].descriptors;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & 0x100) != 0) {
        damage += roll_melee_dice(descriptor->dice_base,
                                  descriptor->dice_count,
                                  descriptor->dice_sides);
        weapon_rolled = 1;
    }
    dispatch_melee_chain(item->records, 0x402, defender);
    if ((defender->flags & 0x80) != 0)
        return 1;
    damage = melee_material_bonus(defender, item, damage);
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
    if (find_melee_primary(item->records, 0x4c) != 0) {
        play_melee_sound(0x13);
        if (attacker == melee_shared.focus)
            display_melee_message(corrosion_message);
        --item->durability;
        if (item->durability <= 0) {
            attacker->equipment->off_hand = 0;
            if (attacker == melee_shared.focus)
                display_melee_message(crumble_message);
            item->position_row = 0;
            item->position_column = 0;
            remove_melee_weapon(item, 0);
        }
    }

    descriptors = melee_definition_groups[item->group][item->type].descriptors;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & 0x100) == 0)
        goto apply_damage;
    if (weapon_rolled != 0) {
        if (resolve_offhand_attack(attacker, defender) == 0)
            goto apply_damage;
        play_melee_sound(1);
    }
    damage += roll_melee_dice(descriptor->dice_base,
                              descriptor->dice_count,
                              descriptor->dice_sides);
    dispatch_melee_chain(item->records, 0x402, defender);
    if ((defender->flags & 0x80) != 0)
        return 1;
    damage = melee_material_bonus(defender, item, damage);
    if ((defender->flags & 0x80) != 0)
        return 1;

apply_damage:
    on_damage = find_melee_secondary(defender->records, 0x405);
    if (on_damage != 0)
        melee_damage_actions[on_damage->selector](defender, on_damage);

    damage = wear_melee_armour(defender, damage);
    armour += melee_attribute_sum(
        defender, 0x40a, defender->statistics->resistance);
    armour = armour > 90 ? 90 : armour;
    damage = damage - (damage * armour) / 100;
    damage = damage < 0 ? 0 : damage;
    defender->statistics->health -= damage;
    remaining_health = defender->statistics->health;

    if (attacker == melee_shared.focus) {
        format_melee_message(melee_message_buffer,
                             damage_message_format, damage);
        display_melee_message(melee_message_buffer);
    }

    if (remaining_health > 0)
        health_tier = defender->statistics->maximum_health / remaining_health;
    else
        health_tier = 0;

    if (health_tier == 0 || health_tier >= 2) {
        if (defender != melee_shared.focus) {
            copy_melee_message(melee_message_buffer, health_the_message);
            if (melee_line_of_sight(
                    melee_shared.focus->row, melee_shared.focus->column,
                    defender->row, defender->column) != 0)
                append_melee_message(melee_message_buffer,
                                     describe_melee_actor(defender));
            else
                append_melee_message(melee_message_buffer,
                                     health_monster_message);
            append_melee_message(melee_message_buffer, health_is_message);
        } else {
            copy_melee_message(melee_message_buffer,
                               health_you_are_message);
        }
        if (health_tier < 5)
            append_melee_message(melee_message_buffer,
                                 melee_health_messages[health_tier]);
        else
            append_melee_message(melee_message_buffer,
                                 melee_health_messages[5]);

        if (defender == melee_shared.focus ||
            melee_line_of_sight(
                melee_shared.focus->row, melee_shared.focus->column,
                defender->row, defender->column) != 0)
            display_melee_message(melee_message_buffer);
    }

    if (defender == melee_shared.focus) {
        melee_hit_reaction(defender);
    } else if (defender->owner == 0 && random_melee_value(20) < 3) {
        display_melee_message(pain_message);
        melee_area_burst(defender);
    }

    if (defender->statistics->health < 0)
        destroy_melee_actor(defender);
    if ((defender->flags & 0x80) != 0)
        return 1;
    if ((run_record = find_melee_primary(defender->records, 0x1a)) != 0)
        expire_melee_effect(defender, run_record);

    if (defender == melee_shared.focus || defender->owner != 0) {
        if ((defender->flags & 1) != 0)
            return 1;
        if (melee_line_of_sight(
                melee_shared.focus->row, melee_shared.focus->column,
                defender->row, defender->column) != 0) {
            if ((defender->flags & 4) != 0)
                display_melee_message(melee_interrupted_message);
            else
                display_melee_message(wakes_message);
        }
    } else {
        defender->state_flags &= 0xfe;
        if ((defender->flags & 2) != 0 &&
            melee_line_of_sight(
                melee_shared.focus->row, melee_shared.focus->column,
                defender->row, defender->column) != 0)
            display_melee_message(wakes_message);
    }
    set_melee_actor_state(defender, 1);
    return 1;
}
