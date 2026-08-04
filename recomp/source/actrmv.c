#include "gstate.h"
/* Actor removal and relationship cleanup recovered from MAJIK.EXE. */

struct removal_record {
    struct removal_record far *next;
    char unused_0004[0x10];
};

struct removal_actor {
    struct removal_actor far *next;
    struct removal_actor far *previous;
    struct removal_record far *records;
    struct removal_actor far *target;
    struct removal_actor far *owner;
    char unused_0014[0x17];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

#define actor_list \
    (*(struct removal_actor far * far *)(QMAJIK_GAME_DATA_BASE + 319U))
extern int remove_actor_from_cell();
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void far *find_record_by_key_8();
#endif
extern int remove_actor_effect_chain();
extern int write_message_line(char far *message);
extern int update_cell_object_at();

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define missing_owner_record ((char near *)&nd004 + 17365)
#else
static char missing_owner_record[] =
    "actor owner record missing during removal";
#endif

int remove_parley_actor(struct removal_actor far *actor)
{
    struct removal_actor far *scan;
    struct removal_record far *record;

    if ((actor->flags & 0x80) != 0)
        return 0;

    remove_actor_from_cell(actor);
    scan = actor_list;
    while (scan != 0) {
        if (scan->owner == actor)
            scan->owner = 0;
        if (scan->target == actor) {
            scan->target = 0;
            record = find_record_by_key_8(scan->records, 0x58);
            if (record != 0)
                remove_actor_effect_chain(scan, record);
            else
                write_message_line(missing_owner_record);
            record = find_record_by_key_8(scan->records, 0x59);
            if (record != 0)
                remove_actor_effect_chain(scan, record);
            record = find_record_by_key_8(scan->records, 0x81);
            if (record != 0)
                remove_actor_effect_chain(scan, record);
        }
        scan = scan->next;
    }

    update_cell_object_at(actor->row, actor->column);
    return 0;
}
