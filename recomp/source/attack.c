#include "gstate.h"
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

extern unsigned char nd003a;
#define attack_groups \
    ((struct attack_subtype far * far *)(&nd003a + 16765U))
#define current_actor \
    (*(struct attack_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
extern char far shared_message_buffer[];
#define attack_message_buffer shared_message_buffer

extern int add_random_rolls(int first, int second, int third);
extern int find_visible_actor(int first_row, int first_column,
                              int second_row, int second_column);
extern int random_below(int upper);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *describe_related_owner(struct attack_actor far *actor);
extern void write_message_line(char far *message);
extern void select_record_mode(struct attack_actor far *actor,
                               int enabled);
extern int actor_minimum_value(struct attack_actor far *actor);

char attack_message_start[] = "you ";
char attack_hit_message[] = "hit the ";
char attack_miss_message[] = "try to hit the ";
char attack_hidden_target[] = "monster";
char attack_message_end[] = "!";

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

    play_sound_effect(4);

    if (find_record_by_key_8(target->records, 0x4b) != 0 ||
        find_record_by_key_8(target->records, 0x4a) != 0) {
        chance = 91;
    } else {
        chance = total_actor_effect(attacker, 0x408,
                                    attacker->stats->attack);

        if (attacker->equipment != 0) {
            if (attacker->equipment->primary != 0) {
                item = attacker->equipment->primary;
                descriptors =
                    (attack_groups[item->group] + item->subtype)->descriptors;
                descriptor = descriptors + item->variant;
                if ((descriptor->flags & 0x100) != 0)
                    chance += add_random_rolls(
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
                    chance += add_random_rolls(
                        descriptor->first, descriptor->second,
                        descriptor->third);
            }
        }

        value = total_actor_effect(attacker, 0x41e,
                                   attacker->stats->resistance);
        chance += value;
        value = total_actor_effect(target, 0x41e,
                                   target->stats->resistance);
        chance -= value;
        chance += total_actor_effect(target, 0x411, 0);

        if (find_visible_actor(target->row, target->column,
                               attacker->row, attacker->column) == 0)
            chance += 20;

        if ((effect = find_record_by_key_8(target->records, 0x8f)) != 0)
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
        strcpy(attack_message_buffer, attack_message_start);
        if (result != 0)
            strcat(attack_message_buffer, attack_hit_message);
        else
            strcat(attack_message_buffer, attack_miss_message);

        if (find_visible_actor(current_actor->row, current_actor->column,
                               target->row, target->column) != 0)
            strcat(attack_message_buffer,
                   describe_related_owner(target));
        else
            strcat(attack_message_buffer, attack_hidden_target);
        strcat(attack_message_buffer, attack_message_end);
        write_message_line(attack_message_buffer);

        if ((target->flags & 2) != 0) {
            select_record_mode(target, 1);
            target->turn += actor_minimum_value(target) / 2 + 1;
        }
    }
    target->target = attacker;
    return result;
}
