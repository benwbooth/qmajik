#include "gstate.h"
/* Actor fleeing gate recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x27];
    unsigned char type;
    unsigned char rank;
};

struct action_state_record {
    char unused_0000[0x135];
    struct actor_record far *focus;
    char unused_0139[0x0a];
    struct actor_record far *current_actor;
};

#define action_state \
    (*(struct action_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int write_message_line();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern void start_actor_fleeing(struct actor_record far *actor,
                                void far *source);
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char no_effect_message[] = "it has no effect";
static char fleeing_message[] = "it turns and runs!";
#endif

int apply_fleeing_if_vulnerable(struct actor_record far *actor,
                                void far *source)
{
    if ((actor->type == 3 || actor->type == 5 || actor->type == 6 ||
         actor->type == 9) &&
        actor->rank <= action_state.focus->rank)
        goto actor_flees;

    if (action_state.focus == action_state.current_actor)
        write_message_line(no_effect_message);
    goto finished;

actor_flees:
    if (action_state.focus == action_state.current_actor)
        write_message_line(fleeing_message);
    start_actor_fleeing(actor, source);

finished:
    return 0;
}
