#include "gstate.h"
/* Party collection into the shared slot array recovered from MAJIK.EXE. */

/* Creature record view: owner link at +0x0c, quarry at +0x10 (cleared
   here through its long alias). */
struct related_node {
    struct related_node far *next;
    struct related_node far *previous;
    void far *effects;
    struct related_node far *owner;     /* +0x0c */
    long quarry;                /* +0x10: what it has fixed on */
};

/* Head of the live-creature chain (0x4_06AF, catalog 11). */
#define first_creature \
    (*(struct related_node far **)(QMAJIK_GAME_DATA_BASE + \
        QMAJIK_CREATURE_LIST_OFFSET))

#ifndef QMAJIK_PARLEY_BUFFER_STATE_DEFINED
struct related_node far *related_results[QMAJIK_PARTY_SLOT_COUNT];
#endif

/* Gather a creature and every live creature owned by it (its party)
   into the shared slot array - at most twenty-four - clearing each
   one's quarry; the slot after the last is zeroed.  Returns the count. */
int collect_party(struct related_node far *record)
{
    register int count;
    struct related_node far *node;

    count = 0;
    related_results[count] = record;
    ++count;
    record->quarry = 0L;
    node = first_creature;
    while (node != 0) {
        if (node->owner == record) {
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
