#include "qapi.h"
#include "items.h"
/* Mutating linked-effect callback walk recovered from MAJIK.EXE. */

typedef int (far *effect_handler)(qmajik_item far *owner,
                                  qmajik_pool_record far *effect);

/* The handler table at image 0x4E121, four bytes a slot. */
extern unsigned char master_variant_table_end;
#define effect_handlers \
    ((effect_handler far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

/* Run the handler of every effect of the given kind on each record of
   the owner's flagged chain.  Handlers may mutate the chain: bit 3
   guards against re-entry, and the walk resumes from the saved next
   record — or past the effect's flagged group when that record was
   freed (flags 0x80) meanwhile. */
int walk_mutating_effects(qmajik_item far *owner, qmajik_effect_tag tag)
{
    qmajik_pool_record far *effect;
    qmajik_pool_record far *original_next;
    qmajik_pool_record far *scan;

    while (owner != 0) {
        effect = find_record_by_tag(owner->effects, tag);
        while (effect != 0) {
            original_next = effect->next;
            scan = original_next;
            while (scan != 0 &&
                   (scan->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                scan = scan->next;
            if (scan != 0)
                scan = scan->next;

            if (effect->handler != 0) {
                effect->flags |= QMAJIK_RECORD_HANDLER_RUNNING;
                effect_handlers[effect->handler](owner, effect);
                effect->flags &= QMAJIK_CLEAR_WORD_BIT_3_MASK;
            }

            if (original_next != 0 && original_next->flags != QMAJIK_RECORD_FREED)
                effect = original_next;
            else
                effect = scan;
            effect = find_record_by_tag(effect, tag);
        }

        if ((owner->flags & QMAJIK_ITEM_CHAINED) != 0)
            owner = owner->next;
        else
            owner = 0;
    }
    return 0;
}


#undef effect_handlers
