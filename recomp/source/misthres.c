#include "qapi.h"
#include "actors.h"
#include "gstate.h"

/* 33-byte variant descriptor of a kind's variant table (catalog 7). */
/* Count leading descriptors whose rank passes the gate, up to a cap
   (image 0xE22D; the factory's count_entries_within_rank). */
int count_rank_entries_within(qmajik_item_variant far *record,
                            int threshold, int maximum)
{
    int count;

    for (count = 0; record->rank <= threshold && count < maximum; ++count)
        ++record;
    return count;
}
