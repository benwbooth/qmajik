/* Adjacent coordinate/effect wrappers recovered from MAJIK.EXE. */

/* Item-record view (catalog 6); only the square it lies on is read. */
struct compact_position {
    struct compact_position far *next;     /* +0x00 chain link */
    struct compact_position far *previous; /* +0x04 backward link */
    int level;                             /* +0x08 clamped item level */
    unsigned char quality;                 /* +0x0a */
    unsigned char appearance;              /* +0x0b copied from the descriptor */
    unsigned char grade;                   /* +0x0c copied from the descriptor */
    unsigned char row;                     /* +0x0d the square it lies on */
    unsigned char column;                  /* +0x0e */
};

/* Creature-record view (catalog 3); only the square is read here. */
struct actor_position {
    struct actor_position far *next;       /* +0x00 chain link */
    struct actor_position far *previous;   /* +0x04 backward link */
    void far *effects;                     /* +0x08 the creature's effect chain */
    void far *owner;                       /* +0x0c */
    void far *quarry;                      /* +0x10 what it has fixed on */
    void far *stats;                       /* +0x14 28-byte stats/kind block */
    void far *spare_pointer_a;             /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                       /* +0x1c sixteen equipment-slot pointers */
    void far *spare_pointer_b;             /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                      /* +0x24 action cost banked instead of acting */
    unsigned char variant;                 /* +0x26 variant template it was made from */
    unsigned char kind_index;              /* +0x27 creature-kind index */
    unsigned char level;                   /* +0x28 */
    unsigned char armour;                  /* +0x29 */
    unsigned char shield;                  /* +0x2a */
    unsigned char row;                     /* +0x2b the square it stands on */
    unsigned char column;                  /* +0x2c */
};

/* Effect-record view (catalog 1); the magnitude word is the amount. */
struct effect_record {
    struct effect_record far *next;        /* +0x00 chain link */
    struct effect_record far *previous;    /* +0x04 backward link */
    unsigned int kind;                     /* +0x08 kind word; low bits index the variant table */
    unsigned int handler;                  /* +0x0a handler table index */
    unsigned int flags;                    /* +0x0c attach flags */
    unsigned int tag;                      /* +0x0e second identifier */
    unsigned int strength;                 /* +0x10 */
    int amount;                            /* +0x12 magnitude word */
};

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
struct type_definition {
    unsigned char before_divisor[3];       /* +0x00 small constants; no reader recovered here */
    unsigned char amount_divisor;          /* +0x03 scales the amount into a radius */
    unsigned char glyph;                   /* +0x04 glyph drawn while the effect travels */
    char far *name;                        /* +0x05 the variant's display name */
    unsigned int flags;                    /* +0x09 flag word */
    unsigned int strength;                 /* +0x0b master strength word */
    int handler;                           /* +0x0d handler-table index (table at 0x4E121) */
    int on_lying_handler;                  /* +0x0f handler run on what lies at the square */
    int on_creature_handler;               /* +0x11 handler run on the creature at the square */
    int always_handler;                    /* +0x13 handler always run for the square */
    int effect_kind;                       /* +0x15 kind of the per-square record a spread updates */
    unsigned int clear_mask;               /* +0x17 expiry clear mask */
    char before_gone_text[2];              /* +0x19 no reader recovered */
    char far *gone_text;                   /* +0x1b expiry message */
    char entry_tail[2];                    /* +0x1f no reader recovered */
};

#ifndef QMAJIK_EFFECT_TRANSLATION_UNIT
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#else
extern struct type_definition master_variant_table[];
#define QMAJIK_TYPE_BYTES master_variant_table
#endif
#endif
extern int apply_bounded_area();
extern int spread_map_effect();

/* Spread the effect around the item's square with radius amount over
   the variant's divisor, plus one. */
int apply_effect_at_compact_position(struct compact_position far *position,
                                     struct effect_record far *effect)
{
    apply_bounded_area(
        effect,
        effect->amount /
                ((struct type_definition near *)QMAJIK_TYPE_BYTES)
                    [effect->kind & 0x7fff].amount_divisor +
            1,
        position->row, position->column);
    return 0;
}

/* Spread a map effect at the creature's square; the effect record's far
   pointer arrives as its two words and spread_map_effect reassembles it
   on the stack. */
int apply_pair_at_actor_position(struct actor_position far *actor,
                                 int record_offset, int record_segment)
{
    spread_map_effect(record_offset, record_segment,
                      actor->row, actor->column);
    return 1;
}

/* Spread the effect around the creature's square with radius amount
   over the variant's divisor, plus one. */
int apply_effect_at_actor_position(struct actor_position far *actor,
                                   struct effect_record far *effect)
{
    apply_bounded_area(
        effect,
        effect->amount /
                ((struct type_definition near *)QMAJIK_TYPE_BYTES)
                    [effect->kind & 0x7fff].amount_divisor +
            1,
        actor->row, actor->column);
    return 1;
}

/* Spread a map effect at the item's square; the effect record's far
   pointer arrives as its two words. */
int apply_pair_at_compact_position(struct compact_position far *position,
                                   int record_offset, int record_segment)
{
    spread_map_effect(record_offset, record_segment,
                      position->row, position->column);
    return 0;
}
