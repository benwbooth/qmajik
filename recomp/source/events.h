#ifndef QMAJIK_EVENT_TYPES_H
#define QMAJIK_EVENT_TYPES_H

/* Full 28-byte deferred-event record shared by the allocator, queue,
   dispatcher, and level-event scheduler. */
typedef struct qmajik_event_record {
    struct qmajik_event_record far *next;
    struct qmajik_event_record far *previous;
    int due_tick;
    int repeat_period;
    int callback;
    void far *third_argument;
    void far *second_argument;
    void far *first_argument;
    int integer_argument;
} qmajik_event_record;

#endif
