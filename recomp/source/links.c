#include "qapi.h"
#include "qconst.h"
#include "events.h"
#include "gstate.h"
/* Event-queue prepend and the spare-event recycler, recovered from MAJIK.EXE. */

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
#define link_head (*(qmajik_event_record far * near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_EVENT_QUEUE_HEAD_OFFSET))

/* ENQUEUE_EVENT (MAJIK+0x6923): prepends a record to the event queue. */
int enqueue_event(qmajik_event_record far *record)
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

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
#define freed_event_head (*(qmajik_event_record far * near *)QMAJIK_GAME_DATA_ADDRESS(291))
#define freed_event_count (*(int near *)QMAJIK_GAME_DATA_ADDRESS(254))

int free_event(qmajik_event_record far *record);

/* The event pump's unlink (MAJIK+0x6A3C): detaches an event from the
   queue and pushes it onto the spare-event list. */
int recycle_event(qmajik_event_record far * far *head,
                  qmajik_event_record far *record)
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
        free_event(record);
    }
    return 0;
}

/* MAJIK+0x6AE0: clears the three argument pointers and prepends the
   record to the spare-event list, counting it. */
int free_event(qmajik_event_record far *record)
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

