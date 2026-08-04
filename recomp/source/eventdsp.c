/* Deferred-event dispatch recovered from MAJIK.EXE (MAJIK+0x706E). */

/* Event record, 28 bytes: due tick at +0x08, repeat period at +0x0a,
   callback number at +0x0c, then the three argument pointers and the
   integer argument (eventnew.c builds these). */
struct deferred_event {
    struct deferred_event far *next;
    struct deferred_event far *previous;
    int due_tick;
    int repeat_period;
    int callback;
    void far *third_argument;
    void far *second_argument;
    void far *first_argument;
    int integer_argument;
};

typedef int (far *event_callback)();

#ifdef QMAJIK_NATIVE_DATA_C041
#define deferred_events (*(struct deferred_event far * near *)QMAJIK_ND000_ADDRESS(305))
#else
struct deferred_event far *deferred_events;   /* 0x406A1: the event-queue head */
#endif
extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define event_callbacks \
    ((event_callback far *)(&master_variant_table_end + 1584U))
#ifdef QMAJIK_CHAIN_TRANSLATION_UNIT
#define classify_event_callback(event)                                  \
    pointer_flag_mask((struct pointer_flags far *)(event))
#define unlink_deferred_event(head, event)                              \
    recycle_event((struct queued_event far * far *)(head),           \
                     (struct queued_event far *)(event))
#else
extern int classify_event_callback(struct deferred_event far *event);
extern void unlink_deferred_event(
    struct deferred_event far * far *head,
    struct deferred_event far *event);
#endif
extern void report_cell_group_failure(char far *message);

#ifdef QMAJIK_NATIVE_DATA_C041
#define event_missing_callback_error ((char near *)QMAJIK_ND000_ADDRESS(1147))
#else
static char event_missing_callback_error[] = "pe1";
#endif

/* Runs every queued event whose due tick equals the clock argument
   (MAJIK+0x706E). The argument-presence mask (1 first, 0x10 second,
   0x100 third, 0x200 integer) picks which stored arguments the callback
   receives. A callback returning 0 with a non-zero repeat period is
   rescheduled that many ticks out; anything else is unlinked and
   recycled. */
int dispatch_deferred_events(int clock)
{
    struct deferred_event far *event;
    struct deferred_event far *next;
    register int result;

    event = deferred_events;
    while (event != 0) {
        next = event->next;
        if (event->due_tick == clock) {
            if (event->callback == 0)
                report_cell_group_failure(event_missing_callback_error);
            result = classify_event_callback(event);
            switch (result) {
            case 0:
                result = event_callbacks[event->callback]();
                break;
            case 1:
                result = event_callbacks[event->callback](
                    event->first_argument);
                break;
            case 0x10:
                result = event_callbacks[event->callback](
                    event->second_argument);
                break;
            case 0x100:
                result = event_callbacks[event->callback](
                    event->third_argument);
                break;
            case 0x11:
                result = event_callbacks[event->callback](
                    event->first_argument, event->second_argument);
                break;
            case 0x101:
                result = event_callbacks[event->callback](
                    event->first_argument, event->third_argument);
                break;
            case 0x110:
                result = event_callbacks[event->callback](
                    event->second_argument, event->third_argument);
                break;
            case 0x111:
                result = event_callbacks[event->callback](
                    event->first_argument, event->second_argument,
                    event->third_argument);
                break;
            case 0x201:
                result = event_callbacks[event->callback](
                    event->first_argument, event->integer_argument);
                break;
            case 0x301:
                result = event_callbacks[event->callback](
                    event->first_argument, event->third_argument,
                    event->integer_argument);
                break;
            }
            if (result == 0 && event->repeat_period != 0)
                event->due_tick = event->repeat_period + clock;
            else
                unlink_deferred_event(&deferred_events, event);
        }
        event = next;
    }
    return 0;
}
