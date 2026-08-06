#include "qapi.h"
#include "gstate.h"
#include "events.h"
/* Periodic level-event seeding recovered from MAJIK.EXE. */

/* The event-queue head at DGROUP+0x131 (flat 0x4_06A1). */
#define event_queue \
    (*(qmajik_event_record far **)(QMAJIK_GAME_DATA_BASE + \
                                   QMAJIK_EVENT_QUEUE_HEAD_OFFSET))
/* The dungeon level at DGROUP+0x120 (flat 0x4_0690). */
#define spawn_dungeon_level \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

/* Make sure the level's periodic kind-0x9b event is on the event
   queue, creating it with a period of 700 minus three per level when
   it is missing; past level 50 a faster kind-0xad event (320 minus
   three per level) is queued alongside it. */
int ensure_level_events(void)
{
    qmajik_event_record far *node;

    node = event_queue;
    while (node != 0) {
        if (node->callback == QMAJIK_EVENT_LEVEL_PERIODIC)
            return 0;
        node = node->next;
    }
    create_event_record(700 - spawn_dungeon_level * 3,
                        (void far *)0, (void far *)0, (void far *)0,
                        700 - spawn_dungeon_level * 3,
                        QMAJIK_EVENT_LEVEL_PERIODIC, 0);
    if (spawn_dungeon_level > 50)
        create_event_record(320 - spawn_dungeon_level * 3,
                            (void far *)0, (void far *)0, (void far *)0,
                            320 - spawn_dungeon_level * 3,
                            QMAJIK_EVENT_LEVEL_DEEP, 0);
    return 0;
}
