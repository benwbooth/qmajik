#include "qapi.h"
#include "records.h"
#include "effects.h"
#include "gstate.h"
/* Positioned actor-effect chain application recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the magnitude word is the amount. */
/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
#ifndef QMAJIK_EFFECT_TRANSLATION_UNIT
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#else
extern qmajik_action_definition master_variant_table[];
#define QMAJIK_TYPE_BYTES master_variant_table
#endif
#endif
#ifndef __clang__
extern int apply_bounded_area();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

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
int apply_actor_effect_chain(qmajik_actor far *actor,
                             qmajik_pool_record far *record)
{
    int scaled_amount;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    positioned_actor_row = row;
    positioned_actor_column = column;

    while (record != 0) {
        scaled_amount = record->magnitude /
            ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
                [record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor;
        apply_bounded_area(record, scaled_amount, row, column);
        if ((record->flags & QMAJIK_RECORD_HAS_AUXILIARY) == 0)
            break;
        record = record->next;
    }
    if (shared_game_state.hero != actor)
        actor->stored_moves += pace_after_effects(actor);
    return 1;
}
