#include "gstate.h"
/* Fog-warning predicate recovered from MAJIK.EXE. */

/* Creature record; only the state byte is read. */
struct actor_record {
    struct actor_record far *next;        /* +0x00 chain link */
    struct actor_record far *previous;    /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 the 28-byte stats block */
    void far *inventory;                  /* +0x18 carried-item list */
    void far *slots;                      /* +0x1c equipment-slot pointers */
    char before_stored_moves[4];          /* +0x20 cleared on reuse; no reader found */
    int stored_moves;                     /* +0x24 banked turn credit */
    unsigned char variant;                /* +0x26 variant template index */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
    unsigned char state_flags;            /* +0x2d 0x80 = no longer there */
};

/* The triggering effect record; only the flags word is checked. */
struct condition_record {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int record_kind;             /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    int flags;                            /* +0x0c attach flags; 0x80 marks a freed record */
};

/* Game-state block view; only the hero pointer is used. */
struct shared_actor_state_record {
    char before_hero[0x143];              /* the game-state block head — unread here */
    struct actor_record far *hero;        /* +0x143 the hero pointer */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int upper);
extern int write_message_line(char far *text);

/* Warn the hero about fog: skipped for gone actors and freed records;
   three times in four one of two fog messages is printed. */
int warn_about_fog(struct actor_record far *actor,
                   struct condition_record far *condition)
{
    if ((actor->state_flags & 0x80) != 0 || condition->flags == 0x80)
        return 1;
    if (random_below(4) - 1 && shared_actor_state.hero == actor) {
        if (random_below(10) < 6)
            write_message_line("the fog obscures your vision!");
        else
            write_message_line("a deep fog rises up!");
    }
    return 0;
}
