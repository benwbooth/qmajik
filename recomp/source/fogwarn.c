#include "gstate.h"
/* Fog-warning predicate recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2d];
    unsigned char flags;
};

struct condition_record {
    char unused_00[0x0c];
    int kind;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int upper);
extern int write_message_line(char far *text);

int warn_about_fog(struct actor_record far *actor,
                   struct condition_record far *condition)
{
    if ((actor->flags & 0x80) != 0 || condition->kind == 0x80)
        return 1;
    if (random_below(4) - 1 && shared_actor_state.current_actor == actor) {
        if (random_below(10) < 6)
            write_message_line("the fog obscures your vision!");
        else
            write_message_line("a deep fog rises up!");
    }
    return 0;
}
