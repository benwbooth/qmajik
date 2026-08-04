/* Plain unlink object split from the recovered list-helper catch-all. */

struct node {
    struct node far *next;
    struct node far *previous;
};

/* Unlink a record from its doubly linked list and clear both links. */
int unlink_node(struct node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    record->previous = 0;
    record->next = 0;
    return 0;
}
