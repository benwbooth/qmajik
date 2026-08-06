#include "qapi.h"
#include "records.h"
/* Record construction recovered from MAJIK.EXE. */

/* Canonical 20-byte effect node hung from a 24-byte owner record. */
typedef qmajik_effect_record owner_node;

/* The record the new owner record is hung from, by its contents chain. */
typedef qmajik_pool_record owner_holder;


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
