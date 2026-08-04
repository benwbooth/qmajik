#include "gstate.h"
/* Periodic level-event seeding recovered from MAJIK.EXE. */

/* Event-queue record view: the word at +0x0c is what the event pump
   dispatches on. */
struct event_record {
    struct event_record far *next;      /* +0x00 chain link */
    struct event_record far *previous;  /* +0x04 backward link */
    unsigned int kind;                  /* +0x08 record kind */
    unsigned int handler;               /* +0x0a handler-table index */
    int event_kind;                     /* +0x0c what the event pump dispatches on */
};

/* The event-queue head at DGROUP+0x131 (flat 0x4_06A1). */
#define event_queue \
    (*(struct event_record far **)(QMAJIK_GAME_DATA_BASE + 305U))
/* The dungeon level at DGROUP+0x120 (flat 0x4_0690). */
#define dungeon_level (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))
extern void create_event_record(int first, int second, int third,
                                int fourth, int fifth, int sixth,
                                int seventh, int eighth, int kind, int last);

/* Make sure the level's periodic kind-0x9b event is on the event
   queue, creating it with a period of 700 minus three per level when
   it is missing; past level 50 a faster kind-0xad event (320 minus
   three per level) is queued alongside it. */
int create_level_effects(void)
{
    struct event_record far *node;

    node = event_queue;
    while (node != 0) {
        if (node->event_kind == 0x9b)
            return 0;
        node = node->next;
    }
    create_event_record(700 - dungeon_level * 3, 0, 0, 0, 0, 0, 0,
                        700 - dungeon_level * 3, 0x9b, 0);
    if (dungeon_level > 50)
        create_event_record(320 - dungeon_level * 3, 0, 0, 0, 0, 0, 0,
                            320 - dungeon_level * 3, 0xad, 0);
    return 0;
}
