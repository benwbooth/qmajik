/* Actor-to-actor attack resolution recovered from MAJIK.EXE. */

struct attack_stats {
    char unused_00[7];
    unsigned char resistance;
    char unused_08[4];
    unsigned char attack;
};

struct attack_item {
    char unused_00[8];
    void far *records;
    char unused_0c[3];
    unsigned char variant;
    char unused_10[2];
    unsigned char subtype;
    unsigned char group;
};

struct attack_equipment {
    struct attack_item far *primary;
    struct attack_item far *secondary;
};

struct attack_actor {
    char unused_00[8];
    void far *records;
    char unused_0c[4];
    struct attack_actor far *target;
    struct attack_stats far *stats;
    char unused_18[4];
    struct attack_equipment far *equipment;
    char unused_20[4];
    int turn;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    char unused_2e[2];
    unsigned char state_flags;
};

struct attack_descriptor {
    char unused_00[4];
    int second;
    int third;
    int first;
    char unused_0a[0x15];
    unsigned int flags;
};

struct attack_subtype {
    char unused_00[5];
    struct attack_descriptor far *descriptors;
    char unused_09[2];
};

struct attack_effect {
    char unused_00[0x12];
    int amount;
};

extern struct attack_subtype far * far attack_groups[];
extern struct attack_actor far * far current_actor;
extern char far attack_message_buffer[];

extern void select_attack_mode(int mode);
extern void far *find_attack_record(void far *records, int kind);
extern int calculate_attack_value(struct attack_actor far *actor,
                                  int kind, int value);
extern int calculate_equipment_bonus(int first, int second, int third);
extern int attack_distance(int first_row, int first_column,
                           int second_row, int second_column);
extern int random_below(int upper);
extern void copy_attack_text(char far *destination, char far *source);
extern void append_attack_text(char far *destination, char far *source);
extern char far *describe_attack_actor(struct attack_actor far *actor);
extern void display_attack_message(char far *message);
extern void repair_attack_actor(struct attack_actor far *actor,
                                int enabled);
extern int calculate_attack_delay(struct attack_actor far *actor);

char attack_message_start[1] = {0};
char attack_hit_message[1] = {0};
char attack_miss_message[1] = {0};
char attack_hidden_target[1] = {0};
char attack_message_end[1] = {0};

int resolve_actor_attack(struct attack_actor far *attacker,
                         struct attack_actor far *target)
{
    struct attack_descriptor far *descriptor;
    struct attack_descriptor far *descriptors;
    struct attack_item far *item;
    struct attack_effect far *effect;
    int result;
    register int chance;
    register int value;

    select_attack_mode(4);

    if (find_attack_record(target->records, 0x4b) != 0 ||
        find_attack_record(target->records, 0x4a) != 0) {
        chance = 91;
    } else {
        chance = calculate_attack_value(attacker, 0x408,
                                        attacker->stats->attack);

        if (attacker->equipment != 0) {
            if (attacker->equipment->primary != 0) {
                item = attacker->equipment->primary;
                descriptors =
                    (attack_groups[item->group] + item->subtype)->descriptors;
                descriptor = descriptors + item->variant;
                if ((descriptor->flags & 0x100) != 0)
                    chance += calculate_equipment_bonus(
                        descriptor->first, descriptor->second,
                        descriptor->third);
            }

            if (attacker->equipment->secondary != 0 &&
                attacker->equipment->secondary !=
                    attacker->equipment->primary) {
                item = attacker->equipment->secondary;
                descriptors =
                    (attack_groups[item->group] + item->subtype)->descriptors;
                descriptor = descriptors + item->variant;
                if ((descriptor->flags & 0x100) != 0)
                    chance += calculate_equipment_bonus(
                        descriptor->first, descriptor->second,
                        descriptor->third);
            }
        }

        value = calculate_attack_value(attacker, 0x41e,
                                       attacker->stats->resistance);
        chance += value;
        value = calculate_attack_value(target, 0x41e,
                                       target->stats->resistance);
        chance -= value;
        chance += calculate_attack_value(target, 0x411, 0);

        if (attack_distance(target->row, target->column,
                            attacker->row, attacker->column) == 0)
            chance += 20;

        if ((effect = find_attack_record(target->records, 0x8f)) != 0)
            chance -= effect->amount;
        if ((target->state_flags & 0x10) != 0)
            chance -= 10;

        chance = chance <= 5 ? 6 : chance;
        chance = chance > 95 ? 95 : chance;
    }

    if (random_below(100) < chance)
        result = 1;
    else
        result = 0;

    if (current_actor == attacker) {
        copy_attack_text(attack_message_buffer, attack_message_start);
        if (result != 0)
            append_attack_text(attack_message_buffer, attack_hit_message);
        else
            append_attack_text(attack_message_buffer, attack_miss_message);

        if (attack_distance(current_actor->row, current_actor->column,
                            target->row, target->column) != 0)
            append_attack_text(attack_message_buffer,
                               describe_attack_actor(target));
        else
            append_attack_text(attack_message_buffer,
                               attack_hidden_target);
        append_attack_text(attack_message_buffer, attack_message_end);
        display_attack_message(attack_message_buffer);

        if ((target->flags & 2) != 0) {
            repair_attack_actor(target, 1);
            target->turn += calculate_attack_delay(target) / 2 + 1;
        }
    }
    target->target = attacker;
    return result;
}
