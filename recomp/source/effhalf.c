#include "gstate.h"
/* Halve effect magnitudes and clean holders for expired effects. */

/* Partial pool-record view of the effect being halved. */
struct halved_effect {
    struct halved_effect far *next;     /* +0x00 */
    struct halved_effect far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c: 0x80 = freed record */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: what gets halved */
};

/*
 * Partial item-family view of the effect's bearer; the flags word at
 * +0x10 (0x80 = freed) is all that is read.
 */
struct halved_item {
    struct halved_item far *next;       /* +0x00 */
    struct halved_item far *previous;   /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10: 0x80 = freed record */
};

/*
 * Partial creature-record view of the effect's bearer; the state flags
 * at +0x2d (0x80 = no longer there) are all that is read.
 */
struct halved_creature {
    struct halved_creature far *next;     /* +0x00 */
    struct halved_creature far *previous; /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];                 /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 0x80 = no longer there */
};

/*
 * A holder record on the list at 0x406A1: the pair of words at +0x0e/+0x10
 * reads as one far pointer to the record it holds (the reclaim sweeps'
 * held_by +0x0e; recomp/NAMING-catalog.md section 2).
 */
struct holder_record {
    struct holder_record far *next;     /* +0x00 */
    struct holder_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c */
    void far *held;                     /* +0x0e: the record this holder points at */
};

extern int detach_and_free_object_run();
extern int detach_and_free_effect();
extern struct holder_record far * far
    take_holder_of_record();
extern int far recycle_event(
    struct holder_record far * far *head,
    struct holder_record far *record);
/* 0x406A1: the holders / event-queue list head (GAME_DATA+0x131). */
#define link_head \
    (*(struct holder_record far * far *) \
      (QMAJIK_GAME_DATA_BASE + QMAJIK_EVENT_QUEUE_HEAD_OFFSET))

/* Halve an effect on an item-family bearer; fallen under two, the run is
   detached and freed.  Answers 1 when the effect is spent or either
   record was already freed. */
int decay_item_effect_magnitude(struct halved_item far *owner,
                                struct halved_effect far *node)
{
    if (owner->flags == QMAJIK_RECORD_FREED || node->flags == QMAJIK_RECORD_FREED)
        return 1;
    node->magnitude = node->magnitude / QMAJIK_EFFECT_DECAY_DIVISOR;
    if (node->magnitude < QMAJIK_ITEM_EFFECT_MINIMUM_MAGNITUDE) {
        detach_and_free_object_run(owner, node);
        return 1;
    }
    return 0;
}

/* Halve an effect on a creature; fallen under five, it is removed from the
   creature's chain and every holder record still pointing at it is
   unlinked from the holders list at 0x406A1 (so nothing dangles at the
   reclaimed effect).  Answers 1 when the effect is spent or gone. */
int decay_creature_effect_magnitude(struct halved_creature far *owner,
                                    struct halved_effect far *node)
{
    struct holder_record far *related;

    if ((owner->state_flags & QMAJIK_CREATURE_GONE) != 0 || node->flags == QMAJIK_RECORD_FREED)
        return 1;
    node->magnitude = node->magnitude / QMAJIK_EFFECT_DECAY_DIVISOR;
    if (node->magnitude < QMAJIK_CREATURE_EFFECT_MINIMUM_MAGNITUDE) {
        detach_and_free_effect(owner, node);
        goto find_related;
unlink_related:
        recycle_event(&link_head, related);
find_related:
        related = take_holder_of_record(node);
        if (related != 0)
            goto unlink_related;
        return 1;
    }
    return 0;
}
