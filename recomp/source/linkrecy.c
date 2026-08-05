#include "qapi.h"
#include "poolmem.h"
/* Plain pool-record recycling recovered from MAJIK.EXE. */

/*
 * Generic pool-record view: only the links and the header flags word
 * matter to the recycler.  Flags 0x80 marks a record already on the
 * free list (catalog 2's simple release).
 */
/* Free a chain of plain pool records: mark each one freed (flags word
   0x80) and push it onto the free list at 0x5_1578 (catalog 2).  A
   chain whose head is already marked is left alone. */
int free_record_chain(qmajik_effect_record far *node)
{
    qmajik_effect_record far *next;

    if (node->flags == QMAJIK_RECORD_FREED)
        return 0;

    while (node != 0) {
        next = node->next;
        node->flags = QMAJIK_RECORD_FREED;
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
