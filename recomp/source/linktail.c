/* Doubly-linked list unlink recovered from MAJIK.EXE. */

struct node {
    struct node far *next;
    struct node far *previous;
};

/* Unlink a record from a doubly-linked list, fixing the head when the
   record led it, and clear both of the record's links. */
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
