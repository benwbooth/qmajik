#include "qapi.h"
#include "itemgen.h"
/* Effect-chain tail insertion used by item and spell generation. */

int attach_generation_record(qmajik_generation_record far * far *head,
                             qmajik_generation_record far *record,
                             unsigned int flags)
{
    qmajik_generation_record far *cursor;

    cursor = *head;
    record->flags |= flags;
    if (cursor != 0) {
        while (cursor->next != 0)
            cursor = cursor->next;
        record->previous = cursor;
        cursor->next = record;
    } else {
        *head = record;
    }
    return 0;
}
