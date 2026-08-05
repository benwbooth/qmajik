#include "gstate.h"
/* Effect-handler wrappers around record creation and dispatch
   recovered from MAJIK.EXE. */

/* Creature-record view (catalog 3); only the square bytes are read. */
struct positioned_record {
    struct positioned_record far *next;     /* +0x00 chain link */
    struct positioned_record far *previous; /* +0x04 backward link */
    void far *effects;                 /* +0x08 the creature's effect chain */
    void far *leader;                  /* +0x0c band leader, when following one */
    void far *quarry;                  /* +0x10 what it has fixed on */
    void far *stats;                   /* +0x14 28-byte stats/kind block */
    void far *inventory;               /* +0x18 pack chain */
    void far *slots;                   /* +0x1c sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];                /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                  /* +0x24 turn credit banked instead of acting */
    unsigned char variant;             /* +0x26 variant template it was made from */
    unsigned char kind_index;          /* +0x27 creature-kind index */
    unsigned char level;               /* +0x28 level */
    unsigned char armour;              /* +0x29 armour byte */
    unsigned char shield;              /* +0x2a shield byte */
    unsigned char row;                 /* +0x2b the square it stands on */
    unsigned char column;              /* +0x2c */
};

extern int direction_from_delta();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
/* Compute the compass direction from one record's square to another's;
   the result is discarded here. */
void apply_record_delta(struct positioned_record far *from,
                        struct positioned_record far *to)
{
    direction_from_delta((unsigned)to->row - (unsigned)from->row,
                         (unsigned)to->column - (unsigned)from->column);
}
#endif

/* A twenty-byte pool record seen as its ten words (catalog 1): word 4
   is the kind, 5 the handler, 7 the tag, 8 the strength, 9 the
   magnitude; words 0..3 are the two chain links. */
struct allocated_words {
    int words[10];
};

extern void far *allocate_pool_record();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Allocate a pool record and fill its header (image 0x21C29; catalog
   MAKE_RECORD), clearing both chain links. */
void far *make_record(kind, strength, magnitude, tag, handler)
int kind;
int strength;
int magnitude;
int tag;
int handler;
{
    struct allocated_words far *record;

    record = allocate_pool_record();
    record->words[4] = kind;
    record->words[8] = strength;
    record->words[9] = magnitude;
    record->words[7] = tag;
    record->words[5] = handler;
    record->words[1] = 0;
    record->words[0] = 0;
    record->words[3] = 0;
    record->words[2] = 0;
    return record;
}
#endif
#endif

/* Creature stats block (catalog 4); the stealth trait byte at +0x1a. */
struct target_detail {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];   /* +0x00 working copies of the six stats */
    unsigned char stats_base[QMAJIK_BASE_STAT_COUNT];  /* +0x06 the six base stats */
    unsigned char seventh_stat;   /* +0x0c to-hit in the combat formulas */
    unsigned char eighth_stat;    /* +0x0d damage in the combat formulas */
    int maximum_hit_points;       /* +0x0e maximum of the hit-point pair */
    int hit_points;               /* +0x10 current hit points */
    unsigned char morale;         /* +0x12 morale pair, low byte */
    unsigned char mana;           /* +0x13 the panel's "Mana" line */
    long experience;              /* +0x14 experience */
    unsigned char pace_now;       /* +0x18 working pace */
    unsigned char pace;           /* +0x19 pace trait byte */
    unsigned char stealth;        /* +0x1a stealth trait byte */
};

/* Creature-record view (catalog 3); the stats pointer at +0x14. */
struct targeted_record {
    struct targeted_record far *next;     /* +0x00 chain link */
    struct targeted_record far *previous; /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *leader;                     /* +0x0c band leader, when following one */
    void far *quarry;                     /* +0x10 what it has fixed on */
    struct target_detail far *stats;      /* +0x14 28-byte stats/kind block */
};

extern int total_actor_effect();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_PARLEY
/* A creature's stealth (image 0x34F95; catalog STEALTH): the stealth
   trait byte plus the total of its kind-0x410 effects. */
int effective_seeing(struct targeted_record far *record)
{
    register int effective_concealment;

    effective_concealment = record->stats->stealth;
    effective_concealment = total_actor_effect(
        record, QMAJIK_TAG_SEEING, effective_concealment);
    return effective_concealment;
}
#endif

/* Pool-record header view (catalog 1); the magnitude word at +0x12. */
struct value_record {
    struct value_record far *next;     /* +0x00 chain link */
    struct value_record far *previous; /* +0x04 backward link */
    unsigned int kind;                 /* +0x08 record kind word */
    unsigned int handler;              /* +0x0a handler-table index (0x4E121) */
    unsigned int flags;                /* +0x0c flags word */
    unsigned int tag;                  /* +0x0e second identifier */
    unsigned int strength;             /* +0x10 strength word */
    int magnitude;                     /* +0x12 magnitude word */
};

extern void far *attach_item_effect();
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
extern void dispatch_item_action(void far *record, int item_offset,
                                 int item_segment);
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Attach a kind-0x3c effect (tag QMAJIK_TAG_ITEM_USE, handler 0x80) carrying the
   source record's magnitude. */
int create_record_effect(void far *owner,
                         struct value_record far *record)
{
    attach_item_effect(owner, 0x3c, 0, record->magnitude, QMAJIK_TAG_ITEM_USE, 0x80);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Definition-handler wrapper: dispatch the item action for the acting
   creature (DGROUP+0x135, 0x406A5); the target words pushed by the
   dispatch are unread, the item pointer words are forwarded. */
int dispatch_acting_item_success(int target_offset,
                                 int target_segment,
                                 int item_offset, int item_segment)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
                         item_offset, item_segment);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
extern void dispatch_item_action(void far *record, int item_offset,
                                 int item_segment);

/* Same success-reporting dispatch, emitted in the item-effect segment. */
int dispatch_acting_item_success_alt(int target_offset,
                                     int target_segment,
                                     int item_offset, int item_segment)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
                         item_offset, item_segment);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define acting_creature \
    (*(void far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
extern void dispatch_item_action(void far *record, int item_offset,
                                 int item_segment);
/* The zero-returning sibling of the wrappers above. */
int dispatch_acting_item_failure(int target_offset,
                                 int target_segment,
                                 int item_offset, int item_segment)
{
    dispatch_item_action(acting_creature, item_offset, item_segment);
    return 0;
}
#undef acting_creature
#endif

/* Creature-record view (catalog 3); only the state byte is read. */
struct guarded_record {
    struct guarded_record far *next;     /* +0x00 chain link */
    struct guarded_record far *previous; /* +0x04 backward link */
    void far *effects;                 /* +0x08 the creature's effect chain */
    void far *leader;                  /* +0x0c band leader, when following one */
    void far *quarry;                  /* +0x10 what it has fixed on */
    void far *stats;                   /* +0x14 28-byte stats/kind block */
    void far *inventory;               /* +0x18 pack chain */
    void far *slots;                   /* +0x1c sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];                /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;                  /* +0x24 turn credit banked instead of acting */
    unsigned char variant;             /* +0x26 variant template it was made from */
    unsigned char kind_index;          /* +0x27 creature-kind index */
    unsigned char level;               /* +0x28 level */
    unsigned char armour;              /* +0x29 armour byte */
    unsigned char shield;              /* +0x2a shield byte */
    unsigned char row;                 /* +0x2b the square it stands on */
    unsigned char column;              /* +0x2c */
    unsigned char state_flags;         /* +0x2d state bits; 0x80 = no longer there */
};

extern void far * prepend_effect_record();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMBAT
/* Unless the creature is gone, attach a kind-0x8014 effect (master
   variant 0x14; tag 0x3fe, handler 0x2d) carrying the source record's
   magnitude. */
int apply_guarded_effect(struct guarded_record far *record,
                         struct value_record far *source_effect)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    prepend_effect_record(record, 0x8014, 0, source_effect->magnitude,
                          QMAJIK_TAG_PRE_ACTION_PHASE, 0x2d);
    return 0;
}
#endif
