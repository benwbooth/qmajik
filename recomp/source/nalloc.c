#include "qapi.h"
#include "poolmem.h"
/* Plain 20-byte pool-record allocator recovered from MAJIK.EXE. */

/*
 * A bare pool record: the shared intrusive header and six payload words
 * (recomp/NAMING.md), twenty bytes in all, every word cleared on
 * allocation.  The free list is the spare-record list at 0x5_156E
 * (catalog 2), refilled by the reclaim sweep before touching the heap.
 */
char common_allocation_message[] = "get_attrib";

/* Hand out a cleared 20-byte pool record: pop the spare list, running
   the unreferenced-record sweep when it is empty, and only then ask the
   pool heap for fresh bytes ("get_attrib" on exhaustion). */
qmajik_effect_record far *allocate_pool_record(void)
{
    qmajik_effect_record far *allocated_record;
    qmajik_effect_record far *record;

    if (spare_record_head == 0) {
        reclaim_freed_records();
        if (spare_record_head == 0)
            goto allocate;
    }
    allocated_record = spare_record_head;
    spare_record_head = spare_record_head->next;
    if (spare_record_head != 0)
        spare_record_head->previous = 0;
    --spare_record_count;
    goto initialize;
allocate:
    allocated_record = (qmajik_effect_record far *)
             allocate_from_pool(sizeof(qmajik_effect_record));
    if (allocated_record == 0)
        report_cell_group_failure(common_allocation_message);
    else
        ++common_allocated_count;
initialize:
    record = allocated_record;
    record->next = 0;
    record->previous = 0;
    record->kind = 0;
    record->handler = 0;
    record->flags = 0;
    record->tag = 0;
    record->strength = 0;
    record->magnitude = 0;
    return allocated_record;
}
