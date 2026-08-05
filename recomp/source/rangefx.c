#include "qapi.h"
#include "items.h"
/* Enchantment-window ranged effect recovered from MAJIK.EXE. */

enum range_effect_rule {
    RANGE_EFFECT_ENCHANTMENT_MINIMUM = 30,
    RANGE_EFFECT_ENCHANTMENT_MAXIMUM = 36,
    RANGE_EFFECT_MASTER_KIND_SIGNED = -32750,
    RANGE_EFFECT_SECONDARY_HANDLER = 104,
    RANGE_EFFECT_EVENT_PERIOD = 10,
    RANGE_EFFECT_EVENT_DELAY = 1,
    RANGE_EFFECT_EVENT_CALLBACK = 110
};

#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#else
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#endif
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern int effect_is_resisted(qmajik_item far *target_item,
                              qmajik_pool_record far *source);
#endif
#endif
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern void far * attach_item_effect();
#endif
#else
#ifndef __clang__
extern void far * attach_item_effect();
#endif
#endif
#ifndef __clang__
extern int create_event_record();
#endif

/* If the target's enchantment is in the accepted window and resistance
   fails, attach two copies of master effect 18 carrying the source force.
   The second handles arrival and continues the record run, then an event
   is queued for it. Answers one only when either record was already freed. */
int apply_range_gated_effect(qmajik_item far *target_item,
                             qmajik_pool_record far *source)
{
    qmajik_pool_record far *record;
    register int resisted;

    if (target_item->flags == QMAJIK_RECORD_FREED ||
        source->flags == QMAJIK_RECORD_FREED)
        return 1;

    if ((record = find_record_by_kind(
             target_item->effects, QMAJIK_EFFECT_ENCHANTMENT)) != 0 &&
        record->magnitude >= RANGE_EFFECT_ENCHANTMENT_MINIMUM &&
        record->magnitude <= RANGE_EFFECT_ENCHANTMENT_MAXIMUM) {
        resisted = effect_is_resisted(target_item, source);
        if (resisted != 1) {
            /* The signed value preserves the word representation of
               QMAJIK_MASTER_VARIANT_MARK | master-effect index 18. */
            record = attach_item_effect(target_item,
                                         RANGE_EFFECT_MASTER_KIND_SIGNED, 0,
                                         source->magnitude, 0, 0);
            record = attach_item_effect(target_item,
                                         RANGE_EFFECT_MASTER_KIND_SIGNED, 0,
                                         source->magnitude, QMAJIK_TAG_ARRIVAL,
                                         RANGE_EFFECT_SECONDARY_HANDLER);
            record->flags = QMAJIK_RECORD_RUN_CONTINUES;
            create_event_record(RANGE_EFFECT_EVENT_PERIOD, 0, 0,
                                target_item, record, RANGE_EFFECT_EVENT_DELAY,
                                RANGE_EFFECT_EVENT_CALLBACK, 0);
        }
    }
    return 0;
}
