#include "gstate.h"
/* Timed-effect countdown recovered from MAJIK.EXE. */

/* The kind-0x49 companion record apply_definition_effect inserts after
   a timed effect; its magnitude names the definition. */
struct linked_source {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int kind;                             /* +0x08 record kind (0x49 = hero effect) */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int definition;                       /* +0x12 magnitude — the master-variant index */
};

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

/* The timed effect being counted down. */
struct timed_effect {
    unsigned long companion;              /* +0x00 the next pointer, kept as a long */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    unsigned int handler;                 /* +0x0a handler table index */
    int flags;                            /* +0x0c attach flags; 0x80 marks a freed record */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int remaining;                        /* +0x12 magnitude — time left */
};

/* Game-state block view; only the hero pointer is used. */
struct actor_state_record {
    char before_hero[0x143];              /* the game-state block head — unread here */
    struct actor_record far *hero;        /* +0x143 the hero pointer */
};

#define actor_state_record \
    (*(struct actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char master_variant_table[];
#ifndef QMAJIK_MESSAGE_BUFFER_DECLARED
extern char far message_buffer[];
#endif

static char no_longer_message[] = "you are no longer as ";

/* Count a timed effect down by the given amount.  While it still runs
   on the hero and its companion record is a hero effect (kind 0x49),
   reprint the fading condition from the master variant table (+0x1b of
   the 33-byte entry); at exactly zero remove the effect.  Freed records
   (flags 0x80) and gone actors are skipped. */
int update_timed_effect(struct actor_record far *actor,
                        struct timed_effect far *effect, int amount)
{
    unsigned long companion;

    if (effect->flags != 0x80) {
        if ((actor->state_flags & 0x80) == 0) {
            effect->remaining -= amount;
            if (effect->remaining != 0 &&
                actor_state_record.hero == actor) {
                if ((companion = effect->companion) != 0 &&
                    ((struct linked_source far *)companion)->kind == 0x49) {
                    strcpy(message_buffer, no_longer_message);
                    strcat(
                        message_buffer,
                        *(char far * far *)(
                            master_variant_table +
                            ((struct linked_source far *)companion)->definition * 33 +
                            0x1b));
                    write_message_line(message_buffer);
                }
            }
            if (effect->remaining == 0)
                detach_and_free_effect(actor, effect);
        }
    }
    return 1;
}

#undef actor_state_record
