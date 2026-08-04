#include "gstate.h"
/* Definition-scaled map-effect spreading recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the magnitude word is the amount. */
struct spread_source {
    struct spread_source far *next;       /* +0x00 chain link */
    struct spread_source far *previous;   /* +0x04 backward link */
    int definition;                       /* +0x08 kind word; low bits index the variant table */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude word */
};

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7). */
struct spread_definition {
    unsigned char before_divisor[3];      /* +0x00 small constants; no reader recovered here */
    unsigned char amount_divisor;         /* +0x03 scales the amount into the spread radius */
    unsigned char glyph;                  /* +0x04 glyph drawn while the effect travels */
    char far *name;                       /* +0x05 the variant's display name */
    unsigned int flags;                   /* +0x09 flag word; 0x10 = marks cross kind-3 squares,
                                             0x80 = the amount adds instead of subtracting */
    unsigned int strength;                /* +0x0b master strength word */
    int handler;                          /* +0x0d handler-table index (table at 0x4E121) */
    int on_lying_handler;                 /* +0x0f handler run on what lies at the square */
    int on_creature_handler;              /* +0x11 handler run on the creature at the square */
    int always_handler;                   /* +0x13 handler always run for the square */
    int effect_kind;                      /* +0x15 kind of the per-square record this spread updates */
    unsigned int clear_mask;              /* +0x17 expiry clear mask */
    char before_gone_text[2];             /* +0x19 no reader recovered */
    char far *gone_text;                  /* +0x1b expiry message */
    char entry_tail[2];                   /* +0x1f no reader recovered */
};

/* Screen/terrain grid cell: glyph plus attribute bits; bit 2 is the
   scratch mark the edge pass leaves and this pass consumes. */
struct spread_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct spread_cell spread_row[50];

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define spread_definitions ((struct spread_definition near *)QMAJIK_TYPE_BYTES)
#else
struct spread_definition spread_definitions[1];
#endif

/* +0x13b screen/terrain grid pointer in the game-state block. */
#define spread_map \
    (*(spread_row far * near *)(QMAJIK_GAME_DATA_BASE + 315U))
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define clamp_spread_row clamp_map_row
#define clamp_spread_column clamp_map_column
#define trace_spread_edge mark_line_path
#else
extern int clamp_spread_row(int row);
extern int clamp_spread_column(int column);
extern void trace_spread_edge(int source_row, int source_column, int row,
                              int column, int blocked);
#endif
extern int update_cell_record_amount();

/* Spread a map effect around a square: the radius is the source amount
   over the variant's divisor plus one (capped at 5 past definition 5),
   the polarity comes from flag 0x80.  Every line from the centre to the
   clamped box edges is marked (stopping at blocking terrain), then each
   marked square's kind record is adjusted by the amount and the mark
   cleared, ring by ring from the centre outward. */
int spread_map_effect(source, row, column)
struct spread_source far *source;
int row;
int column;
{
    int radius;
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int effect_kind;
    int blocked;
    int definition;
    int polarity;
    int test_column;
    register int distance;
    register int test_row;

    radius = source->amount /
             spread_definitions[source->definition & 0x7fff].amount_divisor + 1;
    effect_kind =
        spread_definitions[source->definition & 0x7fff].effect_kind;
    definition = source->definition & 0x7fff;
    if (radius > 4 && (source->definition & 0x7fff) > 5)
        radius = 5;

    if ((spread_definitions[definition].flags & 0x80) != 0)
        polarity = 1;
    else
        polarity = -1;

    minimum_row = row - radius;
    minimum_row = clamp_spread_row(minimum_row);
    maximum_row = row + radius;
    maximum_row = clamp_spread_row(maximum_row);
    minimum_column = column - radius;
    minimum_column = clamp_spread_column(minimum_column);
    maximum_column = column + radius;
    maximum_column = clamp_spread_column(maximum_column);
    if ((spread_definitions[source->definition & 0x7fff].flags & 0x10) == 0)
        blocked = 0;
    else
        blocked = 1;

    for (test_row = minimum_row; test_row <= maximum_row; ++test_row) {
        trace_spread_edge(row, column, test_row, minimum_column, blocked);
        trace_spread_edge(row, column, test_row, maximum_column, blocked);
    }
    for (test_column = minimum_column;
         test_column <= maximum_column; ++test_column) {
        trace_spread_edge(row, column, minimum_row, test_column, blocked);
        trace_spread_edge(row, column, maximum_row, test_column, blocked);
    }

    for (distance = 0; distance <= radius; ++distance) {
        for (test_row = row - distance;
             test_row <= row + distance; ++test_row) {
            if (test_row >= minimum_row && test_row <= maximum_row) {
                if (column - distance >= minimum_column &&
                    (spread_map[test_row][column - distance].flags & 2) != 0) {
                    update_cell_record_amount(test_row, column - distance,
                                              effect_kind, source->amount,
                                              polarity);
                    spread_map[test_row][column - distance].flags &= 0xfd;
                }
                if (column + distance <= maximum_column &&
                    (spread_map[test_row][column + distance].flags & 2) != 0) {
                    update_cell_record_amount(test_row, column + distance,
                                              effect_kind, source->amount,
                                              polarity);
                    spread_map[test_row][column + distance].flags &= 0xfd;
                }
            }
        }

        for (test_column = column - distance;
             test_column <= column + distance; ++test_column) {
            if (test_column >= minimum_column &&
                test_column <= maximum_column) {
                if (row - distance >= minimum_row &&
                    (spread_map[row - distance][test_column].flags & 2) != 0) {
                    update_cell_record_amount(row - distance, test_column,
                                              effect_kind, source->amount,
                                              polarity);
                    spread_map[row - distance][test_column].flags &= 0xfd;
                }
                if (row + distance <= maximum_row &&
                    (spread_map[row + distance][test_column].flags & 2) != 0) {
                    update_cell_record_amount(row + distance, test_column,
                                              effect_kind, source->amount,
                                              polarity);
                    spread_map[row + distance][test_column].flags &= 0xfd;
                }
            }
        }
    }
    return 0;
}
