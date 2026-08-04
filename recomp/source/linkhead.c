#include "gstate.h"
/* Head-aware unlink object split from the recovered list-helper catch-all. */

struct node {
    struct node far *next;
    struct node far *previous;
};

#define node_head \
    (*(struct node far * near *)(QMAJIK_GAME_DATA_BASE + 319U))

int unlink_headed_node(struct node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (node_head == record)
        node_head = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    record->previous = 0;
    record->next = 0;
    return 0;
}

#undef node_head
