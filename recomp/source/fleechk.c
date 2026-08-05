#include "qapi.h"
#include "gstate.h"
/* Actor fleeing gate recovered from MAJIK.EXE. */

enum fleeing_vulnerability_kind {
    FLEEING_KIND_THREE = 3,
    FLEEING_KIND_FIVE = 5,
    FLEEING_KIND_SIX = 6,
    FLEEING_KIND_NINE = 9
};
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
#ifndef __clang__
extern void start_actor_fleeing(qmajik_actor far *actor,
                                void far *source);
#endif
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char no_effect_message[] = "it has no effect";
static char fleeing_message[] = "it turns and runs!";
#endif

/* Scare the actor into fleeing when it is one of the vulnerable creature
   kinds (3, 5, 6, 9) and its level does not exceed the acting record's;
   the message is only written while the hero is the one acting. */
int apply_fleeing_if_vulnerable(qmajik_actor far *actor,
                                void far *source)
{
    if ((actor->kind_index == FLEEING_KIND_THREE ||
         actor->kind_index == FLEEING_KIND_FIVE ||
         actor->kind_index == FLEEING_KIND_SIX ||
         actor->kind_index == FLEEING_KIND_NINE) &&
        actor->level <= shared_game_state.focus_actor->level)
        goto actor_flees;

    if (shared_game_state.focus_actor == shared_game_state.hero)
        write_message_line(no_effect_message);
    goto finished;

actor_flees:
    if (shared_game_state.focus_actor == shared_game_state.hero)
        write_message_line(fleeing_message);
    start_actor_fleeing(actor, source);

finished:
    return 0;
}
