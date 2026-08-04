/* Tail-order unlink object split from the recovered list-helper catch-all. */

struct node {
    struct node far *next;
    struct node far *previous;
};

int unlink_node_from_tail_order(struct node far * far *head,
                                struct node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    if (*head == record)
        *head = record->next;
    record->next = 0;
    record->previous = 0;
    return 0;
}
