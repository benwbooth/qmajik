/* Flagged-node append object split from the recovered list-helper catch-all. */

struct flagged_node {
    struct flagged_node far *next;
    struct flagged_node far *previous;
    char unused[4];
    unsigned flags;
};

int append_flagged_node(struct flagged_node far * far *head,
                        struct flagged_node far *record, unsigned flags)
{
    struct flagged_node far *cursor;

    cursor = *head;
    record->flags |= flags;
    if (cursor != 0) {
        while (cursor->next != 0)
            cursor = cursor->next;
        record->previous = cursor;
        cursor->next = record;
    } else {
        *head = record;
    }
    return 0;
}
