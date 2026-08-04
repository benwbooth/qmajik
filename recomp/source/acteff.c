#include "gstate.h"
/* Positioned actor-effect chain application recovered from MAJIK.EXE. */

/* Creature-record view (catalog 3); the creature the chain lands on. */
struct actor_record {
    struct actor_record far *next;        /* +0x00 chain link */
    struct actor_record far *previous;    /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 28-byte stats/kind block */
    void far *spare_pointer_a;            /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                      /* +0x1c sixteen equipment-slot pointers */
    void far *spare_pointer_b;            /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                     /* +0x24 action cost banked instead of acting */
    unsigned char variant;                /* +0x26 variant template it was made from */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
};

/* Effect-record view (catalog 1); the magnitude word is the amount. */
struct effect_record {
    struct effect_record far *next;       /* +0x00 chain link */
    struct effect_record far *previous;   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 kind word; low bits index the variant table */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags; bit 1 chains the run on */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude word */
};

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
struct type_definition {
    unsigned char before_divisor[3];      /* +0x00 small constants; no reader recovered here */
    unsigned char amount_divisor;         /* +0x03 scales the magnitude into a radius */
    unsigned char glyph;                  /* +0x04 glyph drawn while the effect travels */
    char far *name;                       /* +0x05 the variant's display name */
    unsigned int flags;                   /* +0x09 flag word */
    unsigned int strength;                /* +0x0b master strength word */
    int handler;                          /* +0x0d handler-table index (table at 0x4E121) */
    int on_lying_handler;                 /* +0x0f handler run on what lies at the square */
    int on_creature_handler;              /* +0x11 handler run on the creature at the square */
    int always_handler;                   /* +0x13 handler always run for the square */
    int effect_kind;                      /* +0x15 kind of the per-square record a spread updates */
    unsigned int clear_mask;              /* +0x17 expiry clear mask */
    char before_gone_text[2];             /* +0x19 no reader recovered */
    char far *gone_text;                  /* +0x1b expiry message */
    char entry_tail[2];                   /* +0x1f no reader recovered */
};

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct actor_state_record {
    char game_state_head[0x135];          /* view metrics, tables, queues — unread here */
    void far *acting_creature;            /* +0x135 creature whose turn is being taken */
    int message_line;                     /* +0x139 which message line is next */
    void far *screen_cells;               /* +0x13b screen/terrain grid pointer */
    void far *creature_list;              /* +0x13f head of the creature chain */
    struct actor_record far *hero;        /* +0x143 the hero pointer */
};

#ifndef QMAJIK_EFFECT_TRANSLATION_UNIT
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#else
extern struct type_definition master_variant_table[];
#define QMAJIK_TYPE_BYTES master_variant_table
#endif
#endif
#define actor_state \
    (*(struct actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int apply_bounded_area();
extern int pace_after_effects();

/* The shared "where the chain landed" words at type bytes +6625/+6627. */
#ifdef QMAJIK_TYPEDATA_INTERNAL
#define positioned_actor_row (*(int near *)6625)
#define positioned_actor_column (*(int near *)6627)
#else
int positioned_actor_row;
int positioned_actor_column;
#endif

/* Apply every record of a chain at the actor's own square: each is
   spread over a radius of its amount divided by its variant's divisor;
   the run continues while flag bit 1 chains records together.  The
   square is parked in the shared positioned row/column words, and a
   non-hero actor banks the action's cost. */
int apply_actor_effect_chain(struct actor_record far *actor,
                             struct effect_record far *record)
{
    int scaled_amount;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    positioned_actor_row = row;
    positioned_actor_column = column;

    while (record != 0) {
        scaled_amount = record->amount /
            ((struct type_definition near *)QMAJIK_TYPE_BYTES)
                [record->kind & 0x7fff].amount_divisor;
        apply_bounded_area(record, scaled_amount, row, column);
        if ((record->flags & 2) == 0)
            break;
        record = record->next;
    }
    if (actor_state.hero != actor)
        actor->stored_moves += pace_after_effects(actor);
    return 1;
}
