/* Event-record construction recovered from MAJIK.EXE. */

struct event_record {
    struct event_record far *next;
    struct event_record far *previous;
    int scheduled_at;
    int kind;
    int value_12;
    void far *third;
    void far *second;
    void far *first;
    int value_26;
};

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
#ifdef QMAJIK_NATIVE_DATA_C041
#define current_tick (*(int near *)QMAJIK_ND000_ADDRESS(286))
#else
int current_tick;
#endif
#ifndef QMAJIK_CANONICAL_EVENT_DECLS
extern struct event_record far *allocate_event_record(void);
extern int prepend_link(struct event_record far *record);
#endif

int create_event_record(int kind, void far *first, void far *second,
                        void far *third, int delay, int value_12,
                        int value_26)
{
    struct event_record far *record;

    record = allocate_event_record();
    record->scheduled_at = current_tick + delay;
    record->kind = kind;
    record->value_12 = value_12;
    record->third = third;
    record->second = second;
    record->first = first;
    record->value_26 = value_26;
    prepend_link(record);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
#ifdef QMAJIK_NATIVE_DATA_C041
#define event_free_head (*(struct event_record far * near *)QMAJIK_ND000_ADDRESS(291))
#define event_free_count (*(int near *)QMAJIK_ND000_ADDRESS(254))
#define event_allocation_message ((char near *)QMAJIK_ND000_ADDRESS(1121))
#else
struct event_record far *event_free_head;
int event_free_count;
char event_allocation_message[] = "ge1";
#endif

extern void far *allocate_from_pool(unsigned bytes);
extern void report_cell_group_failure(char far *message);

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
            report_cell_group_failure(event_allocation_message);
        record = result;
    }
    record->next = 0;
    record->previous = 0;
    record->scheduled_at = 0;
    record->kind = 0;
    record->value_12 = 0;
    record->third = 0;
    record->second = 0;
    record->first = 0;
    record->value_26 = 0;
    return result;
}
#endif
