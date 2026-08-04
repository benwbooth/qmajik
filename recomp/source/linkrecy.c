/* Plain pool-record recycling recovered from MAJIK.EXE. */

/*
 * Generic pool-record view: only the links and the header flags word
 * matter to the recycler.  Flags 0x80 marks a record already on the
 * free list (catalog 2's simple release).
 */
struct recycle_node {
    struct recycle_node far *next;      /* +0x00 chain link */
    struct recycle_node far *previous;  /* +0x04 backward link */
    char before_flags[4];               /* +0x08 kind and handler words — untouched here */
    int flags;                          /* +0x0c attach flags; 0x80 = freed */
};

#ifndef QMAJIK_C337_STATE_DEFINED
struct recycle_node far *freed_record_head;
int freed_record_count;
#endif

/* Free a chain of plain pool records: mark each one freed (flags word
   0x80) and push it onto the free list at 0x5_1578 (catalog 2).  A
   chain whose head is already marked is left alone. */
int free_record_chain(struct recycle_node far *node)
{
    struct recycle_node far *next;

    if (node->flags == 0x80)
        return 0;

    while (node != 0) {
        next = node->next;
        node->flags = 0x80;
        node->next = freed_record_head;
        if (freed_record_head != 0)
            freed_record_head->previous = node;
        freed_record_head = node;
        node->previous = 0;
        ++freed_record_count;
        node = next;
    }
    return 0;
}
