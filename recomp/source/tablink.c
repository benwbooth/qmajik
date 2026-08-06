#include "qapi.h"
#include "actors.h"
#include "bestdata.h"

/* Count the piles on an item chain: records whose flag word has the
   low bit set belong to the pile started by the record before them. */
int count_link_groups(qmajik_item far *record)
{
    int count;

    count = 0;
    while (record != 0) {
        ++count;
        while (record != 0 &&
               (record->flags & QMAJIK_ITEM_CHAINED) != 0)
            record = record->next;
        if (record != 0)
            record = record->next;
    }
    return count;
}
