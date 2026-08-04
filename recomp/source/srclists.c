#include "gstate.h"
/* Global source-list rebuild recovered from MAJIK.EXE. */

struct source_node {
    struct source_node far *next;
    struct source_node far *previous;
};

#ifndef QMAJIK_M34_STATE_DEFINED
struct source_node far *first_source_head;
struct source_node far *source_records[25];
struct source_node far *second_source_head;
#endif

#define shared_source_head \
    (*(struct source_node far * far *)(QMAJIK_GAME_DATA_BASE + 305U))
#define shared_source_013f \
    (*(char far *)(QMAJIK_GAME_DATA_BASE + 319U))
extern void detach_actor_from_cell(void far *record);
extern int link_source_record();
extern void place_cell_payload();
extern int link_source_pair();

int rebuild_source_lists(void)
{
    void far *record;
    register int index;

    index = 0;
    record = source_records[index++];
    second_source_head = 0;
    first_source_head = 0;

    while (record != 0) {
        unlink_node_from(&shared_source_013f, record);
        detach_actor_from_cell(record);
        prepend_node(&second_source_head, record);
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
    place_cell_payload(row, column, record);
    goto append_record;

link_record:
    link_source_pair(source_records[0], record);

append_record:
    prepend_node(&shared_source_013f, record);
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
