struct node {
    struct node far *next;
    struct node far *previous;
};

int insert_node_after(struct node far *position, struct node far *record)
{
    record->previous = position;
    record->next = position->next;
    if (record->next != 0)
        record->next->previous = record;
    position->next = record;
    return 0;
}

int prepend_node(struct node far * far *head, struct node far *record)
{
    record->next = *head;
    record->previous = 0;
    if (*head != 0)
        record->next->previous = record;
    *head = record;
    return 0;
}

int unlink_node_from(struct node far * far *head, struct node far *record)
{
    if (*head == record)
        *head = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    if (record->previous != 0)
        record->previous->next = record->next;
    record->previous = 0;
    record->next = 0;
    return 0;
}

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

extern struct node far *node_head;

int unlink_headed_node(struct node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (node_head == record)
        node_head = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    record->previous = 0;
    record->next = 0;
    return 0;
}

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

struct recycle_node {
    struct recycle_node far *next;
    struct recycle_node far *previous;
    char unused[4];
    int status;
};

struct recycle_node far *freed_record_head;
int freed_record_count;

int free_record_chain(struct recycle_node far *node)
{
    struct recycle_node far *next;

    if (node->status == 0x80)
        return 0;

    while (node != 0) {
        next = node->next;
        node->status = 0x80;
        node->next = freed_record_head;
        if (freed_record_head != 0)
            freed_record_head->previous = node;
        freed_record_head = node;
        node->previous = 0;
        ++freed_record_count;
        node = next;
    }
    return 0;
}
