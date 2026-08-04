/* Unnamed doubly-linked insertion helper recovered from MAJIK.EXE. */

struct gapinsert_node {
    struct gapinsert_node far *next;
    struct gapinsert_node far *previous;
};

/* Record head of the owner; the chain hangs at +0x08 (the effect-list
   slot every pool record shares). */
struct gapinsert_owner {
    struct gapinsert_owner far *next;     /* +0x00: pool-record chain */
    struct gapinsert_owner far *previous; /* +0x04 */
    struct gapinsert_node far *head;      /* +0x08: head of the owned chain */
};

/* Prepend the node onto the owner's chain at +0x08, fixing the old
   head's back link. */
int insert_unnamed_node(struct gapinsert_owner far *owner,
                        struct gapinsert_node far *node)
{
    node->next = owner->head;
    node->previous = 0;
    if (owner->head != 0)
        node->next->previous = node;
    owner->head = node;
    return 0;
}
