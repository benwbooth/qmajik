#include "qapi.h"
#include "poolmem.h"
/* Slot-bundle and item-chain release recovered from MAJIK.EXE. */

extern char saved_bundle_overflow_message[];
/* Release a sixteen-slot equipment bundle: hand every equipped item
   chain back to the pool, then park the bundle on the saved-bundle
   stack for reuse ("fe1" when all 99 stack slots are taken). */
int release_pointer_bundle(void far * far *bundle)
{
    register int index;
    void far * far *cursor;

    if (bundle != 0) {
        cursor = bundle;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            release_item_chain(*cursor);
            ++cursor;
        }
        if (saved_bundle_count < QMAJIK_SAVED_BUNDLE_LAST_INDEX) {
            ++saved_bundle_count;
            saved_bundles[saved_bundle_count] = bundle;
        } else {
            report_cell_group_failure(saved_bundle_overflow_message);
        }
    }
    return 0;
}

/*
 * 24-byte item/owner record view of the release: the flags word at
 * +0x10 doubles as the released mark, and the effect chain at +0x14
 * is recycled as the record goes (catalog 2's owner-release).
 */
/* Release a chain of 24-byte item/owner records: recycle each one's
   effect chain, mark it released (flags word 0x80) and push it onto
   the released-owner list at 0x5_157C (catalog 2).  A chain whose
   head is already marked is left alone. */
int release_item_chain(qmajik_item far *node)
{
    qmajik_item far *next;

    if (node->flags == QMAJIK_RECORD_FREED)
        return 0;
    while (node != 0) {
        next = node->next;
        free_record_chain((qmajik_effect_record far *)node->effects);
        node->effects = 0;
        node->flags = QMAJIK_RECORD_FREED;
        node->next = released_item_head;
        if (released_item_head != 0)
            released_item_head->previous = node;
        released_item_head = node;
        node->previous = 0;
        ++released_item_count;
        node = next;
    }
    return 0;
}
