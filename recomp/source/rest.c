#include "gstate.h"
/* Actor rest/recovery update recovered from MAJIK.EXE. */

/*
 * Partial view of the 28-byte stats block at creature+0x14 (catalog
 * section 4).  Resting regenerates the hit-point pair from
 * stats_base[2] and the energy pair from stats_base[3].
 */
struct actor_status {
    unsigned char stat_copy[6];       /* +0x00: working copies of the six base stats */
    unsigned char stats_base_head[2]; /* +0x06: stats_base[0..1], unread here */
    unsigned char health_recovery;    /* +0x08: stats_base[2]; a sixth plus one heals per tick */
    unsigned char energy_recovery;    /* +0x09: stats_base[3]; same formula for energy */
    unsigned char stats_base_tail[2]; /* +0x0a: stats_base[4..5], unread here */
    unsigned char to_hit;             /* +0x0c: seventh stat (to-hit in combat) */
    unsigned char damage;             /* +0x0d: eighth stat (damage in combat) */
    int maximum_health;               /* +0x0e: maximum of the hit-point pair */
    int current_health;               /* +0x10: current hit points (the panel's hits line) */
    unsigned char maximum_energy;     /* +0x12: cap on the byte below (the catalog's morale pair) */
    unsigned char current_energy;     /* +0x13: current energy (the panel's "Mana" line) */
};

/*
 * Bare 20-byte pool record (catalog section 1); rest only looks one up
 * by kind and hands it back for removal.
 */
struct effect_record {
    struct effect_record far *next;      /* +0x00 */
    struct effect_record far *previous;  /* +0x04 */
    int kind;                            /* +0x08: 0x97 = the tiredness effect */
    int handler;                         /* +0x0a */
    int flags;                           /* +0x0c */
    int tag;                             /* +0x0e */
    int strength;                        /* +0x10 */
    int magnitude;                       /* +0x12 */
};

/* Partial view of a creature record, 49 bytes (catalog section 3). */
struct actor_record {
    struct actor_record far *next;      /* +0x00: pool-record chain */
    struct actor_record far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's effect chain */
    void far *owner;                    /* +0x0c: the creature it serves, when recruited */
    void far *quarry;                   /* +0x10: what it has fixed on */
    struct actor_status far *status;    /* +0x14: the 28-byte stats block */
    void far *inventory;                /* +0x18: carried-item list */
    void far *slots;                    /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;              /* +0x20: cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 0x80 = no longer there */
};

/* Game-state view (catalog section 11): only the hero pointer. */
struct shared_actor_state_record {
    char game_state_head[0x143];
    struct actor_record far *hero;      /* +0x143: the hero pointer (0x4_06B3) */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int upper);
extern void draw_hit_points(struct actor_record far *actor);
extern void draw_mana(struct actor_record far *actor);
extern void refresh_actor_view_edges(struct actor_record far *actor);

#ifdef QMAJIK_C2844_SHARED_DATA
char less_tired_message[19];
#else
char less_tired_message[] = "you are less tired";
#endif

/* Per-turn rest tick.  When the actor is the hero an 11-in-20 roll
   regains hits and energy from the two recovery stats; any kind-0x97
   tiredness effect is removed ("you are less tired"); resting banks
   twice the usual action cost.  Gone creatures (state 0x80) skip it. */
int update_actor_rest(struct actor_record far *actor)
{
    struct effect_record far *effect;

    if ((actor->state_flags & 0x80) == 0) {
        if (shared_actor_state.hero == actor &&
            random_below(20) < 11) {
            actor->status->current_health +=
                actor->status->health_recovery / 6 + 1;
            actor->status->current_health =
                actor->status->current_health > actor->status->maximum_health
                    ? actor->status->maximum_health
                    : actor->status->current_health;
            draw_hit_points(actor);

            actor->status->current_energy +=
                actor->status->energy_recovery / 6 + 1;
            actor->status->current_energy =
                actor->status->current_energy > actor->status->maximum_energy
                    ? actor->status->maximum_energy
                    : actor->status->current_energy;
            draw_mana(actor);
        }

        if ((effect = find_record_by_key_8(actor->effects, 0x97)) != 0) {
            remove_actor_effect_chain(actor, effect);
            if (shared_actor_state.hero == actor) {
                write_message_line(less_tired_message);
                draw_hit_points(actor);
            }
        }

        actor->stored_moves += actor_minimum_value(actor) * 2;
        if (shared_actor_state.hero == actor)
            refresh_actor_view_edges(actor);
    }
    return 1;
}
