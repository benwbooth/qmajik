#include "gstate.h"
/* Two-potion mixing recovered from MAJIK.EXE. */

struct mixed_potion_effect {
    char unused_00[0x12];
    int strength;
};

struct mixed_potion {
    char unused_00[0x14];
    struct mixed_potion_effect far *effects;
};

struct potion_pair {
    struct mixed_potion far *first;
    struct mixed_potion far *second;
};

struct potion_mixer_statistics {
    char unused_00[0x10];
    int health;
};

struct potion_mixer {
    char unused_00[0x14];
    struct potion_mixer_statistics far *statistics;
    char unused_18[4];
    struct potion_pair far *potions;
    char unused_20[4];
    int progress;
    char unused_26[2];
    unsigned char rank;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
    char unused_2d[3];
    unsigned char flags;
};

struct potion_mix_shared_state {
    char unused_0000[0x143];
    struct potion_mixer far *focus_actor;
};

#define potion_mix_shared \
    (*(struct potion_mix_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char far nd005;
#define potion_mix_blocked_message \
    (*(char far * far *)(&nd005 + 20))
extern struct mixed_potion far *create_generated_actor(
    int first, int second, int third, int fourth, int fifth, int sixth);

static char two_potions_required[] = "you must have two potions!";
static char mixing_message[] = "you mix the potions together";
static char incantation_message[] =
    "you mutter several arcane incantations...";
static char incantation_words[] = "...XOTLY...ZORAMAFUS...DANEEN!";
static char rumbling_message[] = "you hear a rumbling sound...";
static char potion_explosion_message[] = "the potions explode!";

int mix_carried_potions(struct potion_mixer far *actor)
{
    struct mixed_potion far *first;
    struct mixed_potion far *second;
    struct mixed_potion_effect far *first_effect;
    struct mixed_potion_effect far *second_effect;

    if (potion_mix_shared.focus_actor != actor)
        return 0;
    if ((actor->flags & 4) != 0) {
        write_message_line(potion_mix_blocked_message);
        return 0;
    }

    first = actor->potions->first;
    second = actor->potions->second;
    if (first == 0 || second == 0 ||
        (first_effect = find_record_by_key_14(
             first->effects, 0x41c)) == 0 ||
        (second_effect = find_record_by_key_14(
             second->effects, 0x41c)) == 0) {
        write_message_line(two_potions_required);
        return 0;
    }

    write_message_line(mixing_message);
    write_message_line(incantation_message);
    write_message_line(incantation_words);
    play_sound_effect(7);
    actor->progress += actor_minimum_value(actor) * 3;

    if (actor->rank / 3 + actor->rank <= first_effect->strength ||
        actor->rank / 3 + actor->rank <= second_effect->strength) {
        write_message_line(rumbling_message);
        play_sound_effect(14);
        write_message_line(potion_explosion_message);
        actor->statistics->health -= random_below(6);
        if (actor->statistics->health < 0) {
            destroy_actor(actor);
            return 0;
        }
    } else {
        actor->potions->first = 0;
        place_map_object(actor->row, actor->column, first);
        remove_actor_record(first, 1L);
        actor->potions->second = 0;
        place_map_object(actor->row, actor->column, second);
        remove_actor_record(second, 1L);
        first = create_generated_actor(
            1, 0x0e, -1, actor->rank + 1, -1, -1);
        actor->potions->first = first;
    }
    return 1;
}

#undef potion_mix_blocked_message
