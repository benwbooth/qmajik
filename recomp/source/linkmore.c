#include "records.h"
int insert_node_after(qmajik_link_node far *position, qmajik_link_node far *record)
{
    record->previous = position;
    record->next = position->next;
    if (record->next != 0)
        record->next->previous = record;
    position->next = record;
    return 0;
}

int prepend_node(qmajik_link_node far * far *head, qmajik_link_node far *record)
{
    record->next = *head;
    record->previous = 0;
    if (*head != 0)
        record->next->previous = record;
    *head = record;
    return 0;
}

int unlink_node_from(qmajik_link_node far * far *head, qmajik_link_node far *record)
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

int unlink_node(qmajik_link_node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    record->previous = 0;
    record->next = 0;
    return 0;
}

extern qmajik_link_node far *node_head;

int unlink_headed_node(qmajik_link_node far *record)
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

int unlink_node_from_tail_order(qmajik_link_node far * far *head,
                                qmajik_link_node far *record)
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

int append_flagged_node(qmajik_effect_record far * far *head,
                        qmajik_effect_record far *record,
                        unsigned int flags)
{
    qmajik_effect_record far *cursor;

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
    char kind_and_handler[4];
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
