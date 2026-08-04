/* Positioned record-chain application recovered from MAJIK.EXE. */

struct compact_position {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
};

struct effect_record {
    struct effect_record far *next;
    char unused_04[4];
    unsigned int kind;
    char unused_0a[2];
    unsigned int flags;
    char unused_0e[4];
    int amount;
};

struct type_definition {
    char unused_00[3];
    unsigned char divisor;
    char unused_04[29];
};

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#else
extern struct type_definition type_table[];
#define QMAJIK_TYPE_BYTES type_table
#endif
extern int apply_bounded_area();

#ifdef QMAJIK_TYPEDATA_INTERNAL
#define positioned_row (*(int near *)6625)
#define positioned_column (*(int near *)6627)
#else
static int positioned_row;
static int positioned_column;
#endif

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
                [record->kind & 0x7fff].divisor;
        apply_bounded_area(record, scaled_amount, row, column);
        if ((record->flags & 2) == 0)
            break;
        record = record->next;
    }
    return 0;
}
