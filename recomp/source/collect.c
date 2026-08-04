#include "gstate.h"
struct related_node {
    struct related_node far *next;
    char unused[8];
    struct related_node far *owner;
    long value;
};

#define related_head \
    (*(struct related_node far **)(QMAJIK_GAME_DATA_BASE + 319U))

#ifndef QMAJIK_M34_STATE_DEFINED
struct related_node far *related_results[25];
#endif

int collect_related_nodes(struct related_node far *record)
{
    register int count;
    struct related_node far *node;

    count = 0;
    related_results[count] = record;
    ++count;
    record->value = 0L;
    node = related_head;
    while (node != 0) {
        if (node->owner == record) {
            related_results[count] = node;
            ++count;
            node->value = 0L;
        }
        if (count == 24)
            break;
        node = node->next;
    }
    related_results[count] = 0;
    return count;
}
