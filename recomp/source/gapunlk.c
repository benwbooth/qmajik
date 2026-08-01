/* Unnamed chained-node unlink helper recovered from MAJIK.EXE. */

struct gapunlink_node {
    struct gapunlink_node far *next;
    struct gapunlink_node far *previous;
    char unused_08[8];
    unsigned flags;
};

int unlink_unnamed_chain(struct gapunlink_node far *node)
{
    struct gapunlink_node far *cursor;

    cursor = node;
    while (cursor != 0) {
        if ((cursor->flags & 1) == 0)
            break;
        cursor = cursor->next;
    }
    if (node->previous != 0)
        node->previous->next = cursor->next;
    if (cursor->next != 0)
        cursor->next->previous = node->previous;
    node->previous = 0;
    cursor->next = 0;
    return 0;
}
