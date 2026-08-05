#include "qconst.h"
/* Scheduled item-effect attachment recovered from MAJIK.EXE. */

/*
 * Partial item-family view of a pool record (recomp/NAMING.md).  Only the
 * flags word at +0x10 is read here; 0x80 there marks a freed record.
 */
struct scheduled_item {
    struct scheduled_item far *next;    /* +0x00: chain link */
    struct scheduled_item far *previous;/* +0x04 */
    int level;                          /* +0x08: the clamped level the factory fills */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d: the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f: variant within the kind's table */
    int flags;                          /* +0x10: 0x80 = freed record */
};

/*
 * Partial pool-record view of the triggering record; only the magnitude
 * word at +0x12 is read.
 */
struct item_effect_source {
    struct item_effect_source far *next;      /* +0x00 */
    struct item_effect_source far *previous;  /* +0x04 */
    unsigned int kind;                  /* +0x08: record kind word */
    unsigned int handler;               /* +0x0a: handler-table index */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: carried over to the new effect */
};

#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * attach_item_effect();
#else
extern void far * attach_item_effect();
#endif
extern int create_event_record();

/* Unless the item is already freed, attach master-variant effect 20 carrying
   the source magnitude and queue its event. Answers one only for a freed
   item. */
int attach_scheduled_item_effect(struct scheduled_item far *item,
                                 struct item_effect_source far *source)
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
