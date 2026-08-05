#include "qapi.h"
#include "items.h"
/* Scheduled item-effect attachment recovered from MAJIK.EXE. */

/*
 * Partial item-family view of a pool record (recomp/NAMING.md).  Only the
 * flags word at +0x10 is read here; 0x80 there marks a freed record.
 */
typedef qmajik_item scheduled_item;

/* Contextual name for the canonical triggering effect. */
typedef qmajik_effect_record item_effect_source;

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

/* Unless the item is already freed, attach master-variant effect 20 carrying
   the source magnitude and queue its event. Answers one only for a freed
   item. */
int attach_scheduled_item_effect(scheduled_item far *item,
                                 item_effect_source far *source)
{
    void far *attached_effect;

    if (item->flags == QMAJIK_RECORD_FREED)
        return 1;
    /* attach_item_effect(holder, kind, strength, magnitude, tag, handler) */
    attached_effect = attach_item_effect(
        item,
        QMAJIK_MASTER_VARIANT_MARK | QMAJIK_ITEM_TRIGGER_EFFECT_INDEX,
        0, source->magnitude, 0, 0);
    create_event_record(QMAJIK_ITEM_TRIGGER_EVENT_KIND, 0, 0,
                        item, attached_effect,
                        QMAJIK_ITEM_TRIGGER_EVENT_DELAY,
                        QMAJIK_ITEM_TRIGGER_EVENT_HANDLER, 0);
    return 0;
}
