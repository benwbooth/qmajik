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

int current_tick;
extern struct event_record far *allocate_event_record(void);
extern int prepend_link(struct event_record far *record);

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

struct event_record far *event_free_head;
int event_free_count;
char event_allocation_message[] = "event allocation failed";

extern void far *allocate_memory(unsigned bytes);
extern void allocation_failure(char far *message);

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
        if ((result = allocate_memory(sizeof(struct event_record))) == 0)
            allocation_failure(event_allocation_message);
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
