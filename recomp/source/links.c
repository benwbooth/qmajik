/* Event-queue prepend and the spare-event recycler, recovered from MAJIK.EXE. */

#ifndef QMAJIK_LINK_RECORD_DECLARED
#define QMAJIK_LINK_RECORD_DECLARED
/* The intrusive doubly-linked header every pool record opens with. */
struct link_record {
    struct link_record far *next;
    struct link_record far *previous;
};
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
#ifdef QMAJIK_NATIVE_DATA_C041
#define link_head (*(struct link_record far * near *)QMAJIK_ND000_ADDRESS(305))
#else
struct link_record far *link_head;    /* 0x406A1: the event-queue head */
#endif

/* ENQUEUE_EVENT (MAJIK+0x6923): prepends a record to the event queue. */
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
/* Event record view (see eventnew.c): only the links and the three
   argument pointers matter to the recycler. */
struct queued_event {
    struct queued_event far *next;
    struct queued_event far *previous;
    int due_tick;
    int repeat_period;
    int callback;
    void far *third_argument;
    void far *second_argument;
    void far *first_argument;
};
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
#ifdef QMAJIK_NATIVE_DATA_C041
#define freed_event_head (*(struct queued_event far * near *)QMAJIK_ND000_ADDRESS(291))
#define freed_event_count (*(int near *)QMAJIK_ND000_ADDRESS(254))
#else
struct queued_event far *freed_event_head;   /* 0x40693: the spare-event list */
int freed_event_count;                       /* 0x4066E: spare events on hand */
#endif

int prepend_wide_link(struct queued_event far *record);

/* The event pump's unlink (MAJIK+0x6A3C): detaches an event from the
   queue and pushes it onto the spare-event list. */
int unlink_wide_link(struct queued_event far * far *head,
                     struct queued_event far *record)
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

/* MAJIK+0x6AE0: clears the three argument pointers and prepends the
   record to the spare-event list, counting it. */
int prepend_wide_link(struct queued_event far *record)
{
    if (record != 0) {
        record->third_argument = 0;
        record->second_argument = 0;
        record->first_argument = 0;
        record->next = freed_event_head;
        record->previous = 0;
        if (record->next != 0)
            record->next->previous = record;
        freed_event_head = record;
        ++freed_event_count;
    }
    return 0;
}
#endif

