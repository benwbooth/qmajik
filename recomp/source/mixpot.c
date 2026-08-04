#include "gstate.h"
/* Two-potion mixing recovered from MAJIK.EXE. */

/* Potion effect: found by its tag (0x41c) at +0x0e; the magnitude at
   +0x12 measures the potion's potency. */
struct mixed_potion_effect {
    struct mixed_potion_effect far *next;
    struct mixed_potion_effect far *previous;
    int kind;                       /* +0x08 */
    int handler;                    /* +0x0a */
    int flags;                      /* +0x0c */
    int tag;                        /* +0x0e 0x41c marks the drinkable effect */
    int strength;                   /* +0x10 */
    int magnitude;                  /* +0x12 the potion's potency */
};

/* Item record (catalog 6). */
struct mixed_potion {
    struct mixed_potion far *next;
    struct mixed_potion far *previous;
    int level;                      /* +0x08 */
    unsigned char quality;          /* +0x0a */
    unsigned char appearance;      /* +0x0b */
    unsigned char grade;            /* +0x0c */
    unsigned char row;              /* +0x0d */
    unsigned char column;           /* +0x0e */
    unsigned char variant;          /* +0x0f */
    unsigned int flags;             /* +0x10 */
    unsigned char kind;             /* +0x12 */
    unsigned char class;            /* +0x13 */
    struct mixed_potion_effect far *effects;  /* +0x14 the item's effect chain */
};

/* View of the first two of the sixteen equipment-slot pointers hanging
   at creature+0x1c; the two potions must occupy them. */
struct potion_pair {
    struct mixed_potion far *first;
    struct mixed_potion far *second;
};

/* Stats-block view (catalog 4). */
struct potion_mixer_statistics {
    char stat_copies[6];            /* +0x00 working copies of the six stats */
    char stats_base[6];             /* +0x06 the six base stats */
    char to_hit;                    /* +0x0c */
    char damage;                    /* +0x0d */
    int maximum_hit_points;         /* +0x0e */
    int hit_points;                 /* +0x10 current hit points */
};

/* Creature record (catalog 3). */
struct potion_mixer {
    struct potion_mixer far *next;
    struct potion_mixer far *previous;
    void far *effects;              /* +0x08 */
    void far *owner;                /* +0x0c */
    void far *quarry;               /* +0x10 */
    struct potion_mixer_statistics far *statistics;  /* +0x14 */
    void far *spare_pointer_a;      /* +0x18 cleared on reuse; no reader recovered */
    struct potion_pair far *potions;  /* +0x1c the equipment-slot block */
    void far *spare_pointer_b;      /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 action cost accumulator */
    char variant;                   /* +0x26 */
    char kind_index;                /* +0x27 */
    unsigned char level;            /* +0x28 potions above the mixer's level explode */
    char armour;                    /* +0x29 */
    char shield;                    /* +0x2a */
    unsigned char row;              /* +0x2b */
    unsigned char column;           /* +0x2c */
    char state_flags;               /* +0x2d */
    char glyph;                     /* +0x2e */
    char temperament;               /* +0x2f */
    unsigned char modes;            /* +0x30 bit 0x04 blocks mixing */
};

/* Game-state view (catalog 11). */
struct potion_mix_shared_state {
    char game_state_head[0x143];
    struct potion_mixer far *hero;  /* +0x143 the hero pointer */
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

/* Mix the two potions the hero holds in his first two slots, charging
   triple time. When either potion's tag-0x41c potency reaches the
   mixer's level plus a third of it, they explode for d6 damage;
   otherwise both are put down and destroyed and a fresh potion
   (category 1, variant 0x0e) one level above the mixer lands in the
   first slot. */
int mix_carried_potions(struct potion_mixer far *actor)
{
    struct mixed_potion far *first;
    struct mixed_potion far *second;
    struct mixed_potion_effect far *first_effect;
    struct mixed_potion_effect far *second_effect;

    if (potion_mix_shared.hero != actor)
        return 0;
    if ((actor->modes & 4) != 0) {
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
    actor->stored_moves += actor_minimum_value(actor) * 3;

    if (actor->level / 3 + actor->level <= first_effect->magnitude ||
        actor->level / 3 + actor->level <= second_effect->magnitude) {
        write_message_line(rumbling_message);
        play_sound_effect(14);
        write_message_line(potion_explosion_message);
        actor->statistics->hit_points -= random_below(6);
        if (actor->statistics->hit_points < 0) {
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
            1, 0x0e, -1, actor->level + 1, -1, -1);
        actor->potions->first = first;
    }
    return 1;
}

#undef potion_mix_blocked_message
