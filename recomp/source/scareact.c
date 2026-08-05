#include "qapi.h"
#include "records.h"
#include "gstate.h"
/* Directional fear-action creation and messaging recovered from MAJIK.EXE. */

enum directional_fear_rule {
    QMAJIK_FLEE_ACTION_KIND = 169,
    QMAJIK_FLEE_ACTION_HANDLER = 140,
    QMAJIK_FLEEING_ACTOR_STATE = 1,
    QMAJIK_FLEE_DIRECTION_FACES = 9,
    QMAJIK_FLEE_NO_MOVEMENT_DIRECTION = 5
};
#ifndef __clang__
extern int apply_record_delta(qmajik_actor far *from,
                              qmajik_actor far *to);
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern int write_message_line();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char scare_action_message[157];
char scare_action_prefix[] = "the ";
char scare_action_suffix[] = " runs away";
char scare_action_self[] = "you are running away";
#endif

/* Start the actor fleeing: take the direction away from the scarer (or
   a random one—the no-movement direction is rerolled), attach a flee
   action carrying it, and report who runs when visible. */
int create_directional_fear_action(qmajik_actor far *actor,
                                   qmajik_effect_record far *source)
{
    register int direction;

    direction = apply_record_delta(shared_game_state.focus_actor, actor);
    if (direction == 0) {
        do {
        } while ((direction = random_below(QMAJIK_FLEE_DIRECTION_FACES)) ==
                 QMAJIK_FLEE_NO_MOVEMENT_DIRECTION);
    }

    set_record_state(actor, QMAJIK_FLEEING_ACTOR_STATE);
    source = prepend_effect_record(
        actor, QMAJIK_FLEE_ACTION_KIND, source->magnitude, direction,
        QMAJIK_TAG_ACTION_PHASE, QMAJIK_FLEE_ACTION_HANDLER);

    if (shared_game_state.hero == actor) {
        write_message_line(scare_action_self);
    } else if (find_visible_actor(shared_game_state.hero->row,
                             shared_game_state.hero->column,
                             actor->row, actor->column) != 0) {
        strcpy(scare_action_message, scare_action_prefix);
        strcat(scare_action_message, describe_related_owner(actor));
        strcat(scare_action_message, scare_action_suffix);
        write_message_line(scare_action_message);
    }
    return 1;
}
