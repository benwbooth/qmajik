/* Unnamed far linked-list counter recovered from MAJIK.EXE. */

struct gapcount_node {
    struct gapcount_node far *next;
};

int count_unnamed_nodes(struct gapcount_node far *node)
{
    struct gapcount_node far *cursor;
    int count;

    count = 0;
    cursor = node;
    while (cursor != 0) {
        ++count;
        cursor = cursor->next;
    }
    return count;
}
