/* Global source-list rebuild recovered from MAJIK.EXE. */

struct source_node {
    struct source_node far *next;
    struct source_node far *previous;
};

struct source_node far *first_source_head;
struct source_node far *source_records[25];
struct source_node far *second_source_head;

extern struct source_node far * far shared_source_head;
extern char far shared_source_013f;
extern void register_source_record(void far *shared_source,
                                   void far *record);
extern void activate_source_record(void far *record);
extern void append_source_record(void far *head, void far *record);
extern void link_source_record(void far *shared_source, void far *head,
                               void far *record);
extern void attach_source_record(int row, int column,
                                 struct source_node far *record);
extern void link_source_pair(struct source_node far *first,
                             struct source_node far *second);

int rebuild_source_lists(void)
{
    void far *record;
    register int index;

    index = 0;
    record = source_records[index++];
    second_source_head = 0;
    first_source_head = 0;

    while (record != 0) {
        register_source_record(&shared_source_013f, record);
        activate_source_record(record);
        append_source_record(&second_source_head, record);
        link_source_record(&shared_source_head, &first_source_head, record);
        record = source_records[index++];
    }
    return 0;
}

int merge_source_lists(int row, int column)
{
    struct source_node far *record;
    struct source_node far *cursor;
    register int index;

    index = 0;
    record = source_records[index++];
    attach_source_record(row, column, record);
    goto append_record;

link_record:
    link_source_pair(source_records[0], record);

append_record:
    append_source_record(&shared_source_013f, record);
    record = source_records[index++];
    if (record != 0)
        goto link_record;

    if (first_source_head != 0) {
        cursor = first_source_head;
        while (cursor->next != 0)
            cursor = cursor->next;
        cursor->next = shared_source_head;
        if (shared_source_head != 0)
            cursor->next->previous = cursor;
        shared_source_head = first_source_head;
        first_source_head = 0;
    }
    return 0;
}
