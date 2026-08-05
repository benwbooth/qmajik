#include "qapi.h"
#include "gstate.h"
/* Party collection into the shared slot array recovered from MAJIK.EXE. */

typedef qmajik_actor related_node;

/* Head of the live-creature chain (0x4_06AF, catalog 11). */
#define first_creature \
    (*(related_node far **)(QMAJIK_GAME_DATA_BASE + \
        QMAJIK_CREATURE_LIST_OFFSET))

#ifndef QMAJIK_PARLEY_BUFFER_STATE_DEFINED
related_node far *related_results[QMAJIK_PARTY_SLOT_COUNT];
#endif

/* Gather a creature and every live creature owned by it (its party)
   into the shared slot array - at most twenty-four - clearing each
   one's quarry; the slot after the last is zeroed.  Returns the count. */
int collect_party(related_node far *record)
{
    register int count;
    related_node far *node;

    count = 0;
    related_results[count] = record;
    ++count;
    record->quarry = 0L;
    node = first_creature;
    while (node != 0) {
        if (node->leader == record) {
            related_results[count] = node;
            ++count;
            node->quarry = 0L;
        }
        if (count == QMAJIK_MAX_PARTY_FOLLOWERS)
            break;
        node = node->next;
    }
    related_results[count] = 0;
    return count;
}
