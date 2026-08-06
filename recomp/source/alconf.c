#include "qapi.h"
#include "gstate.h"
/* Current-actor linked-target routines recovered from MAJIK.EXE. */

/* Turn tick for a creature carrying a confusion effect: while confused it
   acts randomly; otherwise, once it has a
   quarry, it attaches a wandering action with the linked-pursuit handler and
   moves toward the quarry. */
int confused_wander_or_pursue_tick(qmajik_actor far *actor,
                                   void far *record)
{
    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0)
        return choose_random_action(actor, record);

    if (actor->quarry != 0) {
        record = prepend_effect_record(
            actor, QMAJIK_EFFECT_WANDERING, 0, 0,
            QMAJIK_TAG_ACTION_PHASE, QMAJIK_HANDLER_LINKED_PURSUIT);
        move_toward_linked_actor(actor, record);
        return 1;
    }
    return 0;
}
