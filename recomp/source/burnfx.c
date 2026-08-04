#include "gstate.h"
/* Conditional actor-damage effect recovered from MAJIK.EXE. */

/* Stats-block view (catalog 4). */
struct status_record {
    char stat_copies[6];            /* +0x00 working copies of the six stats */
    char stats_base[6];             /* +0x06 the six base stats */
    char to_hit;                    /* +0x0c */
    char damage;                    /* +0x0d */
    int maximum_hit_points;         /* +0x0e */
    int hit_points;                 /* +0x10 current hit points */
};

/* Creature record (49 bytes, catalog 3). */
struct burn_actor_record {
    struct burn_actor_record far *next;
    struct burn_actor_record far *previous;
    void far *effects;                  /* +0x08 */
    void far *owner;                    /* +0x0c */
    void far *quarry;                   /* +0x10 what it is fighting */
    struct status_record far *stats;    /* +0x14 */
    void far *spare_pointer_a;          /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                    /* +0x1c */
    void far *spare_pointer_b;          /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24 */
    char variant;                       /* +0x26 */
    unsigned char kind_index;           /* +0x27 creature-kind index */
    char level;                         /* +0x28 */
    char armour;                        /* +0x29 */
    char shield;                        /* +0x2a */
    char row;                           /* +0x2b */
    char column;                        /* +0x2c */
    char state_flags;                   /* +0x2d */
    char glyph;                         /* +0x2e */
    unsigned char temperament;          /* +0x2f chase-ladder rank: 0 timid .. 6 wary */
    unsigned char modes;                /* +0x30 bit 1 = never notices */
};

/* The damaging effect: its kind gates who burns, its magnitude sets
   the dice. */
struct burn_effect_record {
    struct burn_effect_record far *next;
    struct burn_effect_record far *previous;
    unsigned int kind;                  /* +0x08 master-table kind (top bit set) */
    int handler;                        /* +0x0a */
    int flags;                          /* +0x0c */
    int tag;                            /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12 damage die faces */
};

/* Game-state view (catalog 11). */
struct burn_shared_actor_state_record {
    char game_state_head[0x143];
    struct burn_actor_record far *hero;  /* +0x143 the hero pointer */
};

#define burn_shared_actor_state \
    (*(struct burn_shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)

static char stops_fighting_message[] = "it quits fighting you";
static char burning_message[] = "it burns like fire!";
static char pain_message[] = "it wails at the pain!";

/* Conditional fire damage: kind 0x8087 only burns temperaments of six
   and up, 0x8088 only two and down, and 0x8089 only creature kind 0x0b
   -- which below a third of its hits drops its quarry and stops
   noticing (modes bit 1). Whoever qualifies loses d(magnitude)+5 hit
   points and dies below zero. */
int apply_conditional_damage(struct burn_actor_record far *actor,
                             struct burn_effect_record far *effect)
{
    switch (effect->kind) {
    case 0x8087:
        if (actor->temperament < 6)
            return 0;
        break;
    case 0x8088:
        if (actor->temperament > 2)
            return 0;
        break;
    case 0x8089:
        if (actor->kind_index != 0x0b)
            return 0;
        if (actor->stats->hit_points <
            actor->stats->maximum_hit_points / 3) {
            write_message_line(stops_fighting_message);
            actor->quarry = 0;
            actor->modes |= 1;
        }
        break;
    }

    actor->stats->hit_points -= random_below(effect->magnitude) + 5;
    if (burn_shared_actor_state.hero == actor)
        write_message_line(burning_message);
    else
        write_message_line(pain_message);
    if (actor->stats->hit_points < 0)
        destroy_actor(actor);
    return 0;
}
