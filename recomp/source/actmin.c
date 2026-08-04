#include "gstate.h"
/* Minimum actor-value calculation recovered from MAJIK.EXE. */

struct actor_status {
    char unused_00[0x19];
    unsigned char base_value;
};

struct actor_record {
    char unused_00[0x14];
    struct actor_status far *status;
};

struct current_actor_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define current_actor_record \
    (*(struct current_actor_record far *)QMAJIK_GAME_DATA_BASE)
extern int total_actor_effect();

int actor_minimum_value(struct actor_record far *actor)
{
    register int value;

    value = actor->status->base_value;
    value = total_actor_effect(actor, 0x418, value);
    if (current_actor_record.current_actor == actor && value < 2)
        return 2;
    if (value <= 0)
        return 1;
    return value;
}
