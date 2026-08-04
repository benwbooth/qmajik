/* Deferred-event callback dispatch recovered from MAJIK.EXE. */

struct deferred_event {
    struct deferred_event far *next;
    char unused_04[4];
    int trigger;
    int repeat_delay;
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
struct deferred_event far *deferred_events;
#endif
extern unsigned char type_data_tail;
#define event_callbacks \
    ((event_callback far *)(&type_data_tail + 1584U))
#ifdef QMAJIK_CHAIN_TRANSLATION_UNIT
#define classify_event_callback(event)                                  \
    pointer_flag_mask((struct pointer_flags far *)(event))
#define unlink_deferred_event(head, event)                              \
    unlink_wide_link((struct wide_link_record far * far *)(head),       \
                     (struct wide_link_record far *)(event))
#else
extern int classify_event_callback(struct deferred_event far *event);
extern void unlink_deferred_event(
    struct deferred_event far * far *head,
    struct deferred_event far *event);
#endif
extern void report_cell_group_failure(char far *message);

#ifdef QMAJIK_NATIVE_DATA_C041
#define event_callback_error ((char near *)QMAJIK_ND000_ADDRESS(1147))
#else
static char event_callback_error[] = "pe1";
#endif

int dispatch_deferred_events(int trigger)
{
    struct deferred_event far *event;
    struct deferred_event far *next;
    register int result;

    event = deferred_events;
    while (event != 0) {
        next = event->next;
        if (event->trigger == trigger) {
            if (event->callback == 0)
                report_cell_group_failure(event_callback_error);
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
            if (result == 0 && event->repeat_delay != 0)
                event->trigger = event->repeat_delay + trigger;
            else
                unlink_deferred_event(&deferred_events, event);
        }
        event = next;
    }
    return 0;
}
