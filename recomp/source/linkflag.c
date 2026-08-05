#include "qapi.h"
/* Flagged-node append object split from the recovered list-helper catch-all. */
#include "records.h"

int append_flagged_node(qmajik_effect_record far * far *head,
                        qmajik_effect_record far *record,
                        unsigned int flags)
{
    qmajik_effect_record far *cursor;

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
