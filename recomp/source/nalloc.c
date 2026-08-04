/* Plain 20-byte pool-record allocator recovered from MAJIK.EXE. */

/*
 * A bare pool record: the shared intrusive header and six payload words
 * (recomp/NAMING.md), twenty bytes in all, every word cleared on
 * allocation.  The free list is the spare-record list at 0x5_156E
 * (catalog 2), refilled by the reclaim sweep before touching the heap.
 */
struct common_node {
    struct common_node far *next;       /* +0x00 chain link */
    struct common_node far *previous;   /* +0x04 backward link */
    int kind;                           /* +0x08 record kind */
    int handler;                        /* +0x0a handler-table index */
    int flags;                          /* +0x0c attach flags; 0x80 marks a freed record */
    int tag;                            /* +0x0e second identifier */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12 */
};

#ifndef QMAJIK_C337_STATE_DEFINED
struct common_node far *spare_record_head;
int spare_record_count;
int common_allocated_count;
#endif
char common_allocation_message[] = "get_attrib";

/* Hand out a cleared 20-byte pool record: pop the spare list, running
   the unreferenced-record sweep when it is empty, and only then ask the
   pool heap for fresh bytes ("get_attrib" on exhaustion). */
struct common_node far *allocate_pool_record(void)
{
    struct common_node far *result;
    struct common_node far *record;

    if (spare_record_head == 0) {
        reclaim_freed_records();
        if (spare_record_head == 0)
            goto allocate;
    }
    result = spare_record_head;
    spare_record_head = spare_record_head->next;
    if (spare_record_head != 0)
        spare_record_head->previous = 0;
    --spare_record_count;
    goto initialize;
allocate:
    result = (struct common_node far *)
             allocate_from_pool(sizeof(struct common_node));
    if (result == 0)
        report_cell_group_failure(common_allocation_message);
    else
        ++common_allocated_count;
initialize:
    record = result;
    record->next = 0;
    record->previous = 0;
    record->kind = 0;
    record->handler = 0;
    record->flags = 0;
    record->tag = 0;
    record->strength = 0;
    record->magnitude = 0;
    return result;
}
