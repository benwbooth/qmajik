#include "qapi.h"
#include "records.h"
/* Doubly-linked list unlink recovered from MAJIK.EXE. */

/* Unlink a record from a doubly-linked list, fixing the head when the
   record led it, and clear both of the record's links. */
int unlink_node_from_tail_order(qmajik_link_node far * far *head,
                                qmajik_link_node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    if (*head == record)
        *head = record->next;
    record->next = 0;
    record->previous = 0;
    return 0;
}
