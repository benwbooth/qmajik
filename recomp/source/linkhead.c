#include "gstate.h"
/* Head-aware unlink object split from the recovered list-helper catch-all. */

struct node {
    struct node far *next;
    struct node far *previous;
};

/* The list head at DGROUP+0x13f (0x4_06AF) -- the catalog's "creatures
   alive" word is the head of this chain. */
#define node_head \
    (*(struct node far * near *)(QMAJIK_GAME_DATA_BASE + 319U))

/* Unlink a record from the doubly linked list whose head sits at
   DGROUP+0x13f, moving the head down when the record was first. */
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
