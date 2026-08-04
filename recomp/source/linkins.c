/* Node insertion object split from the recovered list-helper catch-all. */

struct node {
    struct node far *next;
    struct node far *previous;
};

/* Splice the record into the chain immediately after `position`. */
int insert_node_after(struct node far *position, struct node far *record)
{
    record->previous = position;
    record->next = position->next;
    if (record->next != 0)
        record->next->previous = record;
    position->next = record;
    return 0;
}
