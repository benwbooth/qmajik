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

struct deferred_event far *deferred_events;
extern event_callback event_callbacks[];
extern int classify_event_callback(struct deferred_event far *event);
extern void unlink_deferred_event(
    struct deferred_event far * far *head,
    struct deferred_event far *event);
extern void show_event_error(char far *message);

static char event_callback_error[] = "pe1";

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
                show_event_error(event_callback_error);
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
            case 0x11:
                result = event_callbacks[event->callback](
                    event->third_argument);
                break;
            case 0x100:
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
