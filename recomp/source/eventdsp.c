#include "qapi.h"
#include "qconst.h"
#include "events.h"
/* Deferred-event dispatch recovered from MAJIK.EXE (MAJIK+0x706E). */

typedef int (far *event_callback)();

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define deferred_events (*(qmajik_event_record far * near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_EVENT_QUEUE_HEAD_OFFSET))
#else
qmajik_event_record far *deferred_events;   /* 0x406A1: the event-queue head */
#endif
extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define event_callbacks \
    ((event_callback far *)(&master_variant_table_end + \
                            QMAJIK_MASTER_HANDLER_TABLE_OFFSET))
#ifdef QMAJIK_CHAIN_TRANSLATION_UNIT
#define classify_event_callback(event)                                  \
    pointer_flag_mask((struct pointer_flags far *)(event))
#define unlink_deferred_event(head, event)                              \
    recycle_event((qmajik_event_record far * far *)(head),              \
                  (qmajik_event_record far *)(event))
#else
#ifndef __clang__
extern int classify_event_callback(qmajik_event_record far *event);
#endif
#ifndef __clang__
extern void unlink_deferred_event(
    qmajik_event_record far * far *head,
    qmajik_event_record far *event);
#endif
#endif
#ifndef __clang__
extern void report_cell_group_failure(char far *message);
#endif

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define event_missing_callback_error ((char near *)QMAJIK_GAME_DATA_ADDRESS(1147))
#else
static char event_missing_callback_error[] = "pe1";
#endif

/* Runs every queued event whose due tick equals the clock argument
   (MAJIK+0x706E). The named argument-presence bits pick which stored
   arguments the callback
   receives. A callback returning 0 with a non-zero repeat period is
   rescheduled that many ticks out; anything else is unlinked and
   recycled. */
int dispatch_deferred_events(int clock)
{
    qmajik_event_record far *event;
    qmajik_event_record far *next;
    register int dispatch_result;

    event = deferred_events;
    while (event != 0) {
        next = event->next;
        if (event->due_tick == clock) {
            if (event->callback == 0)
                report_cell_group_failure(event_missing_callback_error);
            dispatch_result = classify_event_callback(event);
            switch (dispatch_result) {
            case 0:
                dispatch_result = event_callbacks[event->callback]();
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument);
                break;
            case QMAJIK_EVENT_HAS_SECOND_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->second_argument);
                break;
            case QMAJIK_EVENT_HAS_THIRD_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->third_argument);
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT |
                 QMAJIK_EVENT_HAS_SECOND_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument, event->second_argument);
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT |
                 QMAJIK_EVENT_HAS_THIRD_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument, event->third_argument);
                break;
            case QMAJIK_EVENT_HAS_SECOND_ARGUMENT |
                 QMAJIK_EVENT_HAS_THIRD_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->second_argument, event->third_argument);
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT |
                 QMAJIK_EVENT_HAS_SECOND_ARGUMENT |
                 QMAJIK_EVENT_HAS_THIRD_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument, event->second_argument,
                    event->third_argument);
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT |
                 QMAJIK_EVENT_HAS_INTEGER_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument, event->integer_argument);
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT |
                 QMAJIK_EVENT_HAS_THIRD_ARGUMENT |
                 QMAJIK_EVENT_HAS_INTEGER_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument, event->third_argument,
                    event->integer_argument);
                break;
            }
            if (dispatch_result == 0 && event->repeat_period != 0)
                event->due_tick = event->repeat_period + clock;
            else
                unlink_deferred_event(&deferred_events, event);
        }
        event = next;
    }
    return 0;
}
