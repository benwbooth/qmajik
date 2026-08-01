struct link_record {
    struct link_record far *next;
    struct link_record far *previous;
};

struct link_record far *link_head;

int prepend_link(struct link_record far *record)
{
    if (record != 0) {
        record->next = link_head;
        record->previous = 0;
        link_head = record;
        if (record->next != 0)
            record->next->previous = record;
    }
    return 0;
}

struct wide_link_record {
    struct wide_link_record far *next;
    struct wide_link_record far *previous;
    char unused[6];
    void far *first;
    void far *second;
    void far *third;
};

struct wide_link_record far *wide_link_head;
int wide_link_count;

int prepend_wide_link(struct wide_link_record far *record);

int unlink_wide_link(struct wide_link_record far * far *head,
                     struct wide_link_record far *record)
{
    if (record != 0) {
        if (record->previous != 0)
            record->previous->next = record->next;
        if (record->next != 0)
            record->next->previous = record->previous;
        if (*head == record)
            *head = record->next;
        record->next = 0;
        record->previous = 0;
        prepend_wide_link(record);
    }
    return 0;
}

int prepend_wide_link(struct wide_link_record far *record)
{
    if (record != 0) {
        record->first = 0;
        record->second = 0;
        record->third = 0;
        record->next = wide_link_head;
        record->previous = 0;
        if (record->next != 0)
            record->next->previous = record;
        wide_link_head = record;
        ++wide_link_count;
    }
    return 0;
}
