#include "qapi.h"
#include "records.h"
/* Held-record keyed list removals recovered from MAJIK.EXE. */

/*
 * Holder-record view (see sweeps.c): after the shared header a holder
 * keeps a far pointer to what it holds — an item/owner record at
 * +0x12, a creature record at +0x16.
 */
typedef qmajik_holder_record keyed_link;

/* Take from the list the first holder whose held-creature pointer
   (+0x16) matches, unlinked but not freed; null when none does. */
keyed_link far *take_holder_of_creature(
    keyed_link far * far *head, void far *key)
{
    keyed_link far *node;

    node = *head;
    while (node != 0) {
        if (node->held_creature == key) {
            unlink_node_from_tail_order(head, node);
            return node;
        }
        node = node->next;
    }
    return 0;
}

/* Take from the list the first holder whose held-item pointer (+0x12)
   matches, unlinked but not freed; null when none does. */
keyed_link far *take_holder_of_item(
    keyed_link far * far *head, void far *key)
{
    keyed_link far *node;

    node = *head;
    while (node != 0) {
        if (node->held_item == key) {
            unlink_node_from_tail_order(head, node);
            return node;
        }
        node = node->next;
    }
    return 0;
}
