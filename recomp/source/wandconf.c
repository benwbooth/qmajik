#include "qapi.h"
#include "wanddef.h"

/* Confusion tick, two chances in twenty (d20 < 2): a leader the
   creature has not fixed on becomes its quarry instead; otherwise
   it blurts the message (when it is the hero), steps in a random
   non-5 direction, and rests. */
int object_confusion_effect_tick(qmajik_actor far *actor)
{
    register int direction;

    if (random_below(WANDERING_NOTICE_ROLL_FACES) <
        WANDERING_NOTICE_ROLL_SUCCESS_COUNT) {
        if (actor->leader != 0 &&
            actor->leader != actor->quarry) {
            actor->quarry = actor->leader;
            goto no_confused_action;
        }
        if (actor == confusion_shared.hero)
            write_message_line(confusion_message);
        while ((direction = random_below(WANDERING_DIRECTION_ROLL_FACES)) ==
               QMAJIK_DIRECTION_CENTER)
            ;
        object_attempt_step(actor, direction);
        update_actor_rest(actor);
        return 1;
    }

no_confused_action:
    return 0;
}
