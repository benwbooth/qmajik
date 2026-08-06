#include "qapi.h"
#include "records.h"
/* Record construction recovered from MAJIK.EXE. */

/* A prepared pool record: the fields prepare_record fills (kind,
   strength, magnitude, tag, handler -- recomp/NAMING.md). */
typedef qmajik_effect_record prepared_record;

/* The record a new one is hung from: its own effect chain at +0x08, the
   contents chain at +0x14. */
/* prepare_record: writes kind/strength/magnitude/tag/handler and clears
   both links. */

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
