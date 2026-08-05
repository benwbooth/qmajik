#include "qapi.h"
#include "events.h"
#include "gstate.h"
/* Event-record construction recovered from MAJIK.EXE (MAJIK+0x68AE/0x6979). */

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
#define current_tick (*(int near *)QMAJIK_GAME_DATA_ADDRESS(286))
#ifndef QMAJIK_CANONICAL_EVENT_DECLS
#endif

/* SCHEDULE_EVENT (MAJIK+0x68AE): builds an event due `delay` ticks from
   now and prepends it to the queue. A non-zero repeat period makes it
   recur; the callback number indexes the handler table at 0x4E121. */
int create_event_record(int repeat_period, void far *first_argument,
                        void far *second_argument,
                        void far *third_argument, int delay, int callback,
                        int integer_argument)
{
    qmajik_event_record far *record;

    record = allocate_event_record();
    record->due_tick = current_tick + delay;
    record->repeat_period = repeat_period;
    record->callback = callback;
    record->third_argument = third_argument;
    record->second_argument = second_argument;
    record->first_argument = first_argument;
    record->integer_argument = integer_argument;
    enqueue_event(record);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
#define event_free_head (*(qmajik_event_record far * near *)QMAJIK_GAME_DATA_ADDRESS(291))
#define event_free_count (*(int near *)QMAJIK_GAME_DATA_ADDRESS(254))
#define event_exhausted_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(1121))


/* NEW_EVENT (MAJIK+0x6979): takes a record off the spare-event list, or
   carves a fresh one from the pool, and clears every field. */
qmajik_event_record far *allocate_event_record(void)
{
    qmajik_event_record far *allocated_event;
    qmajik_event_record far *record;

    if (event_free_head != 0) {
        record = event_free_head;
        event_free_head = event_free_head->next;
        allocated_event = record;
        --event_free_count;
    } else {
        if ((allocated_event = allocate_from_pool(sizeof(qmajik_event_record))) == 0)
            report_cell_group_failure(event_exhausted_message);
        record = allocated_event;
    }
    record->next = 0;
    record->previous = 0;
    record->due_tick = 0;
    record->repeat_period = 0;
    record->callback = 0;
    record->third_argument = 0;
    record->second_argument = 0;
    record->first_argument = 0;
    record->integer_argument = 0;
    return allocated_event;
}
#endif
