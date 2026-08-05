#include "qapi.h"
#include "records.h"
/* Node insertion object split from the recovered list-helper catch-all. */

/* Splice the record into the chain immediately after `position`. */
int insert_node_after(qmajik_link_node far *position, qmajik_link_node far *record)
{
    record->previous = position;
    record->next = position->next;
    if (record->next != 0)
        record->next->previous = record;
    position->next = record;
    return 0;
}
