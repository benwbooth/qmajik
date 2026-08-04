#include "gstate.h"
/* Escalating pit-trap damage and reinforcement recovered from MAJIK.EXE. */

/* Creature stats block (28 bytes at creature+0x14, see recomp/NAMING.md). */
struct combat_stats {
    unsigned char stat_copy[6];           /* +0x00 working copies of the six stats */
    unsigned char first_base_stat;        /* +0x06 first of the six base stats */
    unsigned char resistance;             /* +0x07 second base stat — the avoidance roll's base */
    unsigned char later_base_stats[4];    /* +0x08 remaining base stats */
    unsigned char to_hit_stat;            /* +0x0c the seventh stat (to-hit) */
    unsigned char damage_stat;            /* +0x0d the eighth stat (damage) */
    int maximum_health;                   /* +0x0e maximum hit points */
    int health;                           /* +0x10 current hit points */
};

/* Creature record (49 bytes, see recomp/NAMING.md). */
struct combat_actor {
    struct combat_actor far *next;        /* +0x00 chain link */
    struct combat_actor far *previous;    /* +0x04 backward link */
    void far *records;                    /* +0x08 the creature's effect chain */
    struct combat_actor far *owner;       /* +0x0c */
    struct combat_actor far *target;      /* +0x10 what it has fixed on */
    struct combat_stats far *stats;       /* +0x14 stats block */
    void far *inventory;                  /* +0x18 carried-item list */
    void far *slots;                      /* +0x1c equipment-slot pointers */
    char before_turn[4];                  /* +0x20 cleared on reuse; no reader found */
    int turn;                             /* +0x24 next-turn credit the scheduler compares */
    unsigned char variant;                /* +0x26 variant template index */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
    unsigned char state_flags;            /* +0x2d */
    unsigned char glyph;                  /* +0x2e display code */
    unsigned char temperament;            /* +0x2f chase-ladder rank */
    unsigned char modes;                  /* +0x30 second flags byte; 0x40 = held (event 0x96 clears it) */
};

/* The triggering effect record; only its magnitude is read. */
struct combat_source {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude */
};

/* Grid entry (8 bytes per map square); only the floor list is used. */
struct combat_cell {
    unsigned int floor_list;              /* +0x00 floor-list table index */
    int creature;                         /* +0x02 creature-list table index */
    int record_list;                      /* +0x04 record-list table index */
    int terrain;                          /* +0x06 the position's kind word */
};

/* The trap record lying on the square; its level word sets the damage. */
struct combat_floor_record {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int damage;                           /* +0x08 the record's level word — the trap's strength */
};

/* Record handed to apply_combat_record, opaque here. */
struct combat_record {
    char opaque[4];
};

typedef struct combat_cell combat_row[50];

extern unsigned char actor_detach_error;
#define combat_map \
    (*(combat_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define combat_clock (*(int far *)(QMAJIK_GAME_DATA_BASE + 286U))
#define combat_actor_head \
    (*(struct combat_actor far * far *)(QMAJIK_GAME_DATA_BASE + 319U))
#define hero \
    (*(struct combat_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define combat_floor_heads \
    (*(struct combat_floor_record far * far * far *)&actor_detach_error)

#ifndef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
extern void apply_combat_record(struct combat_actor far *actor,
                                struct combat_record far *record);
#endif
extern int random_below(int upper);

char combat_resisted_message[] = "you avoid a pit trap";
char combat_initial_message[] = "you fall into a pit!";
char combat_second_message[] = "you hit spikes at the bottom!";
char combat_record_message[] = "you are stunned";
char combat_followup_message[] = "the spikes were poisoned!";
char combat_heavy_message[] = "a boulder falls on your head!";
char combat_reinforcement_message[] = "the trapkeeper arrives!";

/* Resolve a pit trap: an avoidance roll (percentile plus the source's
   amount against the 0x41e-boosted second base stat) may skip it all;
   otherwise the trap record's level word deals escalating harm — the
   fall, spikes past 5, a stun (kind 0x801f) past 10, poison past 15, a
   boulder past 20 — and past 25 a trapkeeper spawns beside the victim,
   fixed on the hero and linked into the creature list. */
int apply_escalating_combat_effect(struct combat_actor far *actor,
                                   struct combat_source far *source)
{
    struct combat_actor far *cursor;
    struct combat_actor far *new_actor;
    struct combat_floor_record far *trap;
    struct combat_record far *record;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;
    register int damage;

    if (rand() % 100 + source->amount <
        total_actor_effect(actor, 0x41e, actor->stats->resistance)) {
        write_message_line(combat_resisted_message);
        return 0;
    }

    trap = combat_floor_heads[
        combat_map[actor->row][actor->column].floor_list];
    damage = trap->damage;
    play_sound_effect(6);
    write_message_line(combat_initial_message);
    actor->stats->health -= damage;

    if (actor->stats->health < 0) {
        destroy_actor(actor);
        return 0;
    }

    actor->modes |= 0x40;
    create_event_record(0, actor, 0, 0, 0, 0,
                        damage * 30, 0x96, 0x40);

    if (damage < 5)
        return 1;
    if (damage > 5) {
        write_message_line(combat_second_message);
        actor->stats->health -= damage;
        if (actor->stats->health < 0) {
            destroy_actor(actor);
            return 1;
        }
    }

    if (damage > 10) {
        write_message_line(combat_record_message);
        record = create_word_record(0x801f, 0, damage, 0, 0);
        apply_combat_record(actor, record);
        recycle_node_chain(record);
    }

    if (damage > 15) {
        write_message_line(combat_followup_message);
        apply_poison(actor, source);
    }

    if (damage > 20) {
        write_message_line(combat_heavy_message);
        actor->stats->health -= damage;
        if (actor->stats->health < 0) {
            destroy_actor(actor);
            return 0;
        }
    }

    if (damage <= 25)
        return 0;

    write_message_line(combat_reinforcement_message);
    row_pointer = &row;
    column_pointer = &column;
    *row_pointer = actor->row;
    *column_pointer = actor->column;

    new_actor = 0;
    while (new_actor == 0) {
        new_actor = create_class_object(random_below(22) - 1,
                                        -1, -1, damage);
    }

    new_actor->target = hero;
    select_record_mode(new_actor, 1);
    new_actor->turn = combat_clock + 1;
    find_open_position(row_pointer, column_pointer);
    place_cell_payload(*row_pointer, *column_pointer, new_actor);

    cursor = new_actor;
    while (cursor->next != 0)
        cursor = cursor->next;
    cursor->next = combat_actor_head;
    if (combat_actor_head != 0)
        cursor->next->previous = cursor;
    combat_actor_head = new_actor;
    return 0;
}

#undef combat_floor_heads
#undef hero
#undef combat_actor_head
#undef combat_clock
#undef combat_map
