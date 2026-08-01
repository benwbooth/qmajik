/* Unnamed doubly-linked insertion helper recovered from MAJIK.EXE. */

struct gapinsert_node {
    struct gapinsert_node far *next;
    struct gapinsert_node far *previous;
};

struct gapinsert_owner {
    char unused_00[8];
    struct gapinsert_node far *head;
};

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
