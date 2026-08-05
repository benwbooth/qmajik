#include "qapi.h"
#include "poolmem.h"
/* Creature-record release path recovered from MAJIK.EXE. */

/*
 * Creature-record view of the release (recomp/NAMING.md).  The record
 * goes onto the released-creature list at 0x5_1584 with state byte
 * 0x80 ("no longer there"); the reclaim sweep later moves it to the
 * spare-creature list once no holder still points at it (catalog 2).
 */
/* Release a creature record that is still live: recycle its effect
   chain, hand its item chain and slot bundle back to their pools,
   clear the owner and quarry references, mark it no-longer-there
   (0x80) and push it onto the released-creature list.  The stats
   block stays attached for reuse. */
int release_creature_record(qmajik_actor far *record)
{
    qmajik_actor far *next;

    if (record != 0 && (record->state_flags & QMAJIK_CREATURE_GONE) == 0) {
        next = record->next;
        release_item_chain(record->inventory);
        record->inventory = 0;
        release_pointer_bundle(record->equipment_slots);
        record->equipment_slots = 0;
        free_record_chain((qmajik_effect_record far *)record->effects);
        record->effects = 0;
        record->quarry = 0;
        record->leader = 0;
        record->state_flags = QMAJIK_CREATURE_GONE;
        record->next = released_creature_head;
        if (released_creature_head != 0)
            released_creature_head->previous = record;
        released_creature_head = record;
        record->previous = 0;
        ++released_creature_count;
        record = next;
    }
    return 0;
}
