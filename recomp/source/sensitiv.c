#include "gstate.h"
/* Sensitivity-effect creation recovered from MAJIK.EXE. */

struct source_item {
    char unused_00[8];
    unsigned int type;
    char unused_0a[8];
    int amount;
};

struct current_actor_record {
    char unused_0000[0x143];
    void far *current_actor;
};

#define current_actor_record \
    (*(struct current_actor_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char type_table[];
extern void far *create_at_head_8();
extern int create_event_record();
extern int sprintf();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
static char message_buffer[1092] = {0};
static char sensitive_format[] = "you are sensitive to %s";
#endif

int create_sensitivity(void far *actor, struct source_item far *item)
{
    void far *effect;
    unsigned int type = item->type & 0x7fff;

    effect = create_at_head_8(
        actor,
        *(int far *)(type_table + type * 33 + 0x15),
        0, item->amount, 0x3f0, 0x73);
    create_event_record(0, actor, 0, 0, effect, 0x1e, 0x8e, 0);
    if (current_actor_record.current_actor == actor) {
        sprintf(
            message_buffer, sensitive_format,
            *(char far * far *)(type_table + type * 33 + 0x1b));
        write_message_line(message_buffer);
    }
    return 1;
}
