#include "qapi.h"
#include "records.h"
#include "effects.h"
#include "items.h"
/* Positioned record-chain application recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the magnitude word is the amount. */
/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#else
extern qmajik_action_definition master_variant_table[];
#define QMAJIK_TYPE_BYTES master_variant_table
#endif
#ifndef __clang__
extern int apply_bounded_area();
#endif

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
int apply_positioned_chain(qmajik_item far *position,
                           qmajik_pool_record far *record)
{
    int scaled_amount;
    register int row;
    register int column;

    row = position->row;
    column = position->column;
    positioned_row = row;
    positioned_column = column;

    while (record != 0) {
        scaled_amount = record->magnitude /
            ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
                [record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor;
        apply_bounded_area(record, scaled_amount, row, column);
        if ((record->flags & QMAJIK_RECORD_HAS_AUXILIARY) == 0)
            break;
        record = record->next;
    }
    return 0;
}
