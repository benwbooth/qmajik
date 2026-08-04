/* Event-record construction recovered from MAJIK.EXE (MAJIK+0x68AE/0x6979). */

/* Event record, 28 bytes: due tick at +0x08, repeat period at +0x0a,
   callback number at +0x0c, three argument pointers, integer argument
   (eventdsp.c dispatches these). */
struct event_record {
    struct event_record far *next;
    struct event_record far *previous;
    int due_tick;
    int repeat_period;
    int callback;
    void far *third_argument;
    void far *second_argument;
    void far *first_argument;
    int integer_argument;
};

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
#ifdef QMAJIK_NATIVE_DATA_C041
#define current_tick (*(int near *)QMAJIK_ND000_ADDRESS(286))
#else
int current_tick;                     /* 0x4068E: the game clock */
#endif
#ifndef QMAJIK_CANONICAL_EVENT_DECLS
extern struct event_record far *allocate_event_record(void);
extern int enqueue_event(struct event_record far *record);
#endif

/* SCHEDULE_EVENT (MAJIK+0x68AE): builds an event due `delay` ticks from
   now and prepends it to the queue. A non-zero repeat period makes it
   recur; the callback number indexes the handler table at 0x4E121. */
int create_event_record(int repeat_period, void far *first, void far *second,
                        void far *third, int delay, int callback,
                        int integer_argument)
{
    struct event_record far *record;

    record = allocate_event_record();
    record->due_tick = current_tick + delay;
    record->repeat_period = repeat_period;
    record->callback = callback;
    record->third_argument = third;
    record->second_argument = second;
    record->first_argument = first;
    record->integer_argument = integer_argument;
    enqueue_event(record);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
#ifdef QMAJIK_NATIVE_DATA_C041
#define event_free_head (*(struct event_record far * near *)QMAJIK_ND000_ADDRESS(291))
#define event_free_count (*(int near *)QMAJIK_ND000_ADDRESS(254))
#define event_exhausted_message ((char near *)QMAJIK_ND000_ADDRESS(1121))
#else
struct event_record far *event_free_head;   /* 0x40693: the spare-event list */
int event_free_count;                       /* 0x4066E: spare events on hand */
char event_exhausted_message[] = "ge1";     /* allocation-failure tag */
#endif

extern void far *allocate_from_pool(unsigned bytes);
extern void report_cell_group_failure(char far *message);

/* NEW_EVENT (MAJIK+0x6979): takes a record off the spare-event list, or
   carves a fresh one from the pool, and clears every field. */
struct event_record far *allocate_event_record(void)
{
    struct event_record far *result;
    struct event_record far *record;

    if (event_free_head != 0) {
        record = event_free_head;
        event_free_head = event_free_head->next;
        result = record;
        --event_free_count;
    } else {
        if ((result = allocate_from_pool(sizeof(struct event_record))) == 0)
            report_cell_group_failure(event_exhausted_message);
        record = result;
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
    return result;
}
#endif
