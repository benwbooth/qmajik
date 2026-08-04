#ifndef QMAJIK_LINK_RECORD_DECLARED
#define QMAJIK_LINK_RECORD_DECLARED
struct link_record {
    struct link_record far *next;
    struct link_record far *previous;
};
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
#ifdef QMAJIK_NATIVE_DATA_C041
#define link_head (*(struct link_record far * near *)QMAJIK_ND000_ADDRESS(305))
#else
struct link_record far *link_head;
#endif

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
#endif

#ifndef QMAJIK_WIDE_LINK_RECORD_DECLARED
#define QMAJIK_WIDE_LINK_RECORD_DECLARED
struct wide_link_record {
    struct wide_link_record far *next;
    struct wide_link_record far *previous;
    char unused[6];
    void far *first;
    void far *second;
    void far *third;
};
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
#ifdef QMAJIK_NATIVE_DATA_C041
#define wide_link_head (*(struct wide_link_record far * near *)QMAJIK_ND000_ADDRESS(291))
#define wide_link_count (*(int near *)QMAJIK_ND000_ADDRESS(254))
#else
struct wide_link_record far *wide_link_head;
int wide_link_count;
#endif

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
#endif

