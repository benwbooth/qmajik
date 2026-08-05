#include "qapi.h"
#include "gstate.h"
/* Party carry-over between levels recovered from MAJIK.EXE. */

typedef qmajik_link_node source_node;

#ifndef QMAJIK_PARLEY_BUFFER_STATE_DEFINED
source_node far *first_source_head;
source_node far *source_records[QMAJIK_PARTY_SLOT_COUNT];
source_node far *second_source_head;
#endif

/* Head of the holders/event list (0x4_06A1, catalog 11). */
#define holders_head \
    (*(source_node far * far *)(QMAJIK_GAME_DATA_BASE + \
                                      QMAJIK_EVENT_QUEUE_HEAD_OFFSET))
/* Head of the live-creature chain (0x4_06AF, catalog 11). */
#define creature_chain_head \
    (*(char far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_CREATURE_LIST_OFFSET))
#ifndef __clang__
extern void detach_actor_from_cell(void far *record);
#endif
#ifndef __clang__
extern int gather_square_records();
#endif
#ifndef __clang__
extern void place_cell_payload();
#endif
#ifndef __clang__
extern int place_near_actor();
#endif

/* The historical calls pass far pointers as the offset/segment words used by
   the K&R callees.  A host pointer is one argument, so hide the included
   definitions' parameter counts only during editor analysis. */
#ifdef __clang__
#define call_gather_square_records ((int (*)())gather_square_records)
#define call_place_near_actor ((int (*)())place_near_actor)
#else
#define call_gather_square_records gather_square_records
#define call_place_near_actor place_near_actor
#endif

/* Empty the collected party slots into the transit lists: each record
   is unlinked from the live-creature chain, detached from its square,
   pushed onto second_source_head, and its holder records are drained
   into first_source_head (the holders-list address travels through the
   row/column words of gather_square_records's K&R interface). */
int detach_party_for_transit(void)
{
    void far *record;
    register int index;

    index = 0;
    record = source_records[index++];
    second_source_head = 0;
    first_source_head = 0;

    while (record != 0) {
        unlink_node_from(&creature_chain_head, record);
        detach_actor_from_cell(record);
        prepend_node(&second_source_head, record);
        call_gather_square_records(&holders_head, &first_source_head, record);
        record = source_records[index++];
    }
    return 0;
}

/* Replant the carried party: the first slot record lands on the given
   square, the rest ring outward around it via place_near_actor, all
   rejoin the live-creature chain, and the drained holder records are
   spliced back onto the front of the holders list. */
int replant_party(int row, int column)
{
    source_node far *record;
    source_node far *cursor;
    register int index;

    index = 0;
    record = source_records[index++];
    place_cell_payload(row, column, record);
    goto append_record;

link_record:
    call_place_near_actor(source_records[0], record);

append_record:
    prepend_node(&creature_chain_head, record);
    record = source_records[index++];
    if (record != 0)
        goto link_record;

    if (first_source_head != 0) {
        cursor = first_source_head;
        while (cursor->next != 0)
            cursor = cursor->next;
        cursor->next = holders_head;
        if (holders_head != 0)
            cursor->next->previous = cursor;
        holders_head = first_source_head;
        first_source_head = 0;
    }
    return 0;
}
