#include "qapi.h"
#include "records.h"
/* Plain unlink object split from the recovered list-helper catch-all. */

/* Unlink a record from its doubly linked list and clear both links. */
int unlink_node(qmajik_link_node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    record->previous = 0;
    record->next = 0;
    return 0;
}
