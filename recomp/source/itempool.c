#include "qapi.h"
#include "poolmem.h"
/* 24-byte item/owner record allocator recovered from MAJIK.EXE. */

/*
 * The 24-byte pool record the item family lives in ("get_item1"); the
 * same shape anchors a square's chains, which is why the lockstep shims
 * call it the owner record (catalog 2 and 9).  The Turbo C clear keeps
 * the effects far pointer as a word pair.  Every byte is cleared on
 * allocation.
 */
char item_record_allocation_message[] = "get_item1";

/* Hand out a cleared 24-byte item/owner record: pop the spare list
   (0x5_1572, catalog 2), running the unreferenced-record sweep when it
   is empty, and only then ask the pool heap for fresh bytes
   ("get_item1" on exhaustion). */
qmajik_item far *allocate_item_record(void)
{
    qmajik_item far *allocated_item;
    qmajik_item far *item_to_clear;

    if (spare_item_head == 0) {
        reclaim_released_items();
        if (spare_item_head == 0)
            goto allocate_fresh_item;
    }
    allocated_item = spare_item_head;
    spare_item_head = spare_item_head->next;
    if (spare_item_head != 0)
        spare_item_head->previous = 0;
    --spare_item_count;
    goto clear_item_fields;
allocate_fresh_item:
    allocated_item = (qmajik_item far *)
        allocate_from_pool(sizeof(qmajik_item));
    if (allocated_item == 0)
        report_cell_group_failure(item_record_allocation_message);
    else
        ++item_record_allocated_count;
clear_item_fields:
    item_to_clear = allocated_item;
    item_to_clear->next = 0;
    item_to_clear->previous = 0;
    item_to_clear->level = 0;
    item_to_clear->quality = 0;
    item_to_clear->appearance = 0;
    item_to_clear->grade = 0;
    item_to_clear->row = 0;
    item_to_clear->column = 0;
    item_to_clear->variant = 0;
    item_to_clear->flags = 0;
    item_to_clear->kind = 0;
    item_to_clear->item_class = 0;
    QMAJIK_FAR_POINTER_WORDS(item_to_clear->effects).segment = 0;
    QMAJIK_FAR_POINTER_WORDS(item_to_clear->effects).offset = 0;
    return allocated_item;
}
