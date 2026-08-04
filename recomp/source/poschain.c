/* Positioned record-chain application recovered from MAJIK.EXE. */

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

/* Effect-record view (catalog 1); the magnitude word is the amount. */
struct effect_record {
    struct effect_record far *next;        /* +0x00 chain link */
    struct effect_record far *previous;    /* +0x04 backward link */
    unsigned int kind;                     /* +0x08 kind word; low bits index the variant table */
    unsigned int handler;                  /* +0x0a handler table index */
    unsigned int flags;                    /* +0x0c attach flags; bit 1 chains the run on */
    unsigned int tag;                      /* +0x0e second identifier */
    unsigned int strength;                 /* +0x10 */
    int amount;                            /* +0x12 magnitude word */
};

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
struct type_definition {
    unsigned char before_divisor[3];       /* +0x00 small constants; no reader recovered here */
    unsigned char amount_divisor;          /* +0x03 scales the magnitude into a radius */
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

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#else
extern struct type_definition master_variant_table[];
#define QMAJIK_TYPE_BYTES master_variant_table
#endif
extern int apply_bounded_area();

/* The shared "where the chain landed" words at type bytes +6625/+6627. */
#ifdef QMAJIK_TYPEDATA_INTERNAL
#define positioned_row (*(int near *)6625)
#define positioned_column (*(int near *)6627)
#else
static int positioned_row;
static int positioned_column;
#endif

/* Apply every record of a chain at the position's square: each is
   spread over a radius of its amount divided by its variant's divisor;
   the run continues while flag bit 1 chains records together.  The
   square is parked in the shared positioned row/column words first. */
int apply_positioned_chain(struct compact_position far *position,
                           struct effect_record far *record)
{
    int scaled_amount;
    register int row;
    register int column;

    row = position->row;
    column = position->column;
    positioned_row = row;
    positioned_column = column;

    while (record != 0) {
        scaled_amount = record->amount /
            ((struct type_definition near *)QMAJIK_TYPE_BYTES)
                [record->kind & 0x7fff].amount_divisor;
        apply_bounded_area(record, scaled_amount, row, column);
        if ((record->flags & 2) == 0)
            break;
        record = record->next;
    }
    return 0;
}
