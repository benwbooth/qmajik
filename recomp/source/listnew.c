#include "qapi.h"
#include "records.h"
/* Record preparation and head insertion recovered from MAJIK.EXE. */

#ifndef QMAJIK_OMIT_RECORD_HEADS
/* A prepared pool record: the fields prepare_record fills (kind,
   strength, magnitude, tag, handler -- recomp/NAMING.md). */
typedef qmajik_effect_record prepared_record;

/* The record a new one is hung from: its own effect chain at +0x08, the
   contents chain at +0x14. */
#ifndef __clang__
extern prepared_record far *allocate_pool_record(void);
#endif
/* prepare_record: writes kind/strength/magnitude/tag/handler and clears
   both links. */
#ifndef __clang__
extern int prepare_record(int far *record, int kind, int strength,
                            int magnitude, int tag, int handler);
#endif

/* LINK_EFFECT (MAJIK+0x66F1): makes a record and prepends it to the
   owner's effect chain at +0x08 (a creature's own effects). */
prepared_record far *prepend_effect_record(qmajik_effect_container far *owner,
                                          int kind, int strength,
                                          int magnitude, int tag,
                                          int handler)
{
    prepared_record far *record;

    record = allocate_pool_record();
    prepare_record((int far *)record, kind, strength, magnitude,
                     tag, handler);
    record->next = owner->effects;
    if (record->next != 0)
        record->next->previous = record;
    owner->effects = record;
    return record;
}

/* MAJIK+0x6767: the same, onto the owner's contents chain at +0x14. */
prepared_record far *prepend_contents_record(qmajik_effect_container far *owner,
                                           int kind, int strength,
                                           int magnitude, int tag,
                                           int handler)
{
    prepared_record far *record;

    record = allocate_pool_record();
    prepare_record((int far *)record, kind, strength, magnitude,
                     tag, handler);
    record->next = owner->contents;
    if (record->next != 0)
        record->next->previous = record;
    owner->contents = record;
    return record;
}
#endif

#ifndef QMAJIK_OMIT_VALUE_NODE
/* Canonical 20-byte effect node hung from a 24-byte owner record. */
typedef qmajik_effect_record owner_node;

/* The record the new owner record is hung from, by its contents chain. */
typedef qmajik_pool_record owner_holder;

#ifndef __clang__
extern owner_node far *allocate_owner_record(void);
#endif

/* MAJIK+0xE18A: makes an owner record, fills its header fields (flags
   cleared), and prepends it to the owner's contents chain at +0x14. */
void prepend_owner_record(owner_holder far *owner, int kind,
                       int strength, int magnitude, int tag,
                       int handler)
{
    owner_node far *record;

    record = allocate_owner_record();
    record->kind = kind;
    record->magnitude = magnitude;
    record->tag = tag;
    record->handler = handler;
    record->strength = strength;
    record->flags = 0;
    record->next = owner->contents;
    record->previous = 0;
    if (record->next != 0)
        record->next->previous = record;
    owner->contents = record;
}
#endif
