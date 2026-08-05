#include "qapi.h"
#include "poolmem.h"
/* Equipment-bundle and item-chain release paths recovered from MAJIK.EXE. */

#ifndef __clang__
extern int release_item_chain(qmajik_item far *item);
#endif
#ifndef __clang__
extern int report_cell_group_failure(char far *message);
#endif
#ifndef __clang__
extern void far *allocate_from_pool(unsigned bytes);
#endif

char pointer_bundle_allocation_message[] = "pointer bundle allocation failed";

/* Return a cleared sixteen-slot equipment bundle, reusing the saved-bundle
   stack before allocating another 64-byte block. */
void far * far *allocate_equipment_slots(void)
{
    void far * far *allocated_bundle;
    void far * far *bundle;

    if (saved_bundle_count != 0) {
        allocated_bundle = (void far * far *)saved_bundles[saved_bundle_count];
        saved_bundles[saved_bundle_count] = 0;
        --saved_bundle_count;
    } else {
        if ((allocated_bundle = (void far * far *)allocate_from_pool(
                QMAJIK_EQUIPMENT_BUNDLE_BYTES)) == 0)
            report_cell_group_failure(pointer_bundle_allocation_message);
    }
    bundle = allocated_bundle;
    bundle[0] = 0;
    bundle[1] = 0;
    bundle[2] = 0;
    bundle[3] = 0;
    bundle[4] = 0;
    bundle[5] = 0;
    bundle[6] = 0;
    bundle[7] = 0;
    bundle[8] = 0;
    bundle[9] = 0;
    bundle[10] = 0;
    bundle[11] = 0;
    bundle[12] = 0;
    bundle[13] = 0;
    bundle[14] = 0;
    bundle[15] = 0;
    return allocated_bundle;
}

/* Release every item chain in an equipment bundle, then retain the bundle
   itself in the bounded reuse stack. */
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

#ifndef __clang__
extern int free_record_chain(void far *record);
#endif

/* Recycle each item's effect chain, mark the item freed, and push it onto
   the reusable item-record list. */
int release_item_chain(qmajik_item far *node)
{
    qmajik_item far *next;

    if (node->flags == QMAJIK_RECORD_FREED)
        return 0;
    while (node != 0) {
        next = node->next;
        free_record_chain(node->effects);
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
