#include "gstate.h"
/* Small record-effect routines recovered from MAJIK.EXE. */

/* The hero pointer at +0x143; the name is shared with other units. */
#define active_record \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + 323U))
extern int write_message_line();

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
char energies_swell_message[] = "your magical energies swell";
#endif
#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
char aura_fades_message[] = "the magical aura fades away";
#endif

#ifndef QMAJIK_EFFECTS_COMMON
#define QMAJIK_EFFECTS_COMMON

/* Creature stats block viewed as the mana meter (28 bytes at +0x14). */
struct charge_meter {
    unsigned char stat_copy[6];           /* +0x00 working copies of the six stats */
    unsigned char stats_base[6];          /* +0x06 the six base stats */
    unsigned char to_hit_stat;            /* +0x0c the seventh stat (to-hit) */
    unsigned char damage_stat;            /* +0x0d the eighth stat (damage) */
    int maximum_hit_points;               /* +0x0e */
    int hit_points;                       /* +0x10 */
    unsigned char maximum;                /* +0x12 the mana pair's ceiling */
    unsigned char current;                /* +0x13 current mana — the panel's Mana line */
};

/* Creature record head; only the stats pointer is used. */
struct effect_owner {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    struct charge_meter far *meter;       /* +0x14 the stats block */
};

/* Effect record; the magnitude word at +0x12 carries the amount. */
struct effect_value {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int value;                            /* +0x12 magnitude */
};

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
/* Restore mana: add a maximum-scaled share (value/30) to the current
   mana, clamped at the ceiling, and tell the hero. */
int add_scaled_charge(struct effect_owner far *owner,
                      struct effect_value far *effect)
{
    owner->meter->current += owner->meter->maximum * effect->value / 30;
    owner->meter->current =
        owner->meter->current > owner->meter->maximum
            ? owner->meter->maximum
            : owner->meter->current;
    if (active_record == owner)
        write_message_line(energies_swell_message);
    return 0;
}
#endif

/* Effect record on the owner's chain; the kind's top bit marks a
   master-variant effect. */
struct effect_node {
    struct effect_node far *next;         /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned kind;                        /* +0x08 kind word; 0x8000 = master-variant effect */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int value;                            /* +0x12 magnitude */
};

/* Record whose contents chain at +0x14 holds the effects. */
struct effect_list_owner {
    struct effect_list_owner far *next;   /* +0x00 chain link */
    struct effect_list_owner far *previous; /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 record kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    unsigned int magnitude;               /* +0x12 */
    struct effect_node far *effects;      /* +0x14 the chain hanging beneath */
};

extern int detach_and_free_object_run();

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
/* Remove the first master-variant effect (kind bit 0x8000) whose
   magnitude is within the threshold, announcing the fading aura. */
int consume_eligible_effect(struct effect_list_owner far *owner,
                            struct effect_value far *threshold)
{
    struct effect_node far *effect;

    effect = owner->effects;
    while (effect != 0) {
        if ((effect->kind & 0x8000) != 0 &&
            effect->value <= threshold->value) {
            detach_and_free_object_run(owner, effect);
            write_message_line(aura_fades_message);
            break;
        }
        effect = effect->next;
    }
    return 1;
}
#endif

#undef active_record
