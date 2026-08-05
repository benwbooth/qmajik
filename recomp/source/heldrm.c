#include "qapi.h"
#include "records.h"
/* Remove the holder associated with a particular held record. */

/*
 * Holder-record view (see sweeps.c): only the forward link and the
 * held plain-record pointer at +0x0e matter to this walk.
 */
typedef qmajik_holder_record held_record_holder;

/* Take from the list the first holder whose held-record pointer
   (+0x0e) matches, unlinked but not freed; null when none does. */
held_record_holder far *take_holder_of_record(
    held_record_holder far * far *head, void far *held_record)
{
    held_record_holder far *cursor;

    cursor = *head;
    while (cursor != 0) {
        if (cursor->held_record == held_record) {
            unlink_node_from_tail_order(head, cursor);
            return cursor;
        }
        cursor = cursor->next;
    }
    return 0;
}
