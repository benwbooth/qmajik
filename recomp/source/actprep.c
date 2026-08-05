#include "qapi.h"
#include "gstate.h"
/* Creature-turn entry recovered from MAJIK.EXE (MAJIK+0x55F9). */

#ifdef QMAJIK_ACTOR_PREP_TRANSLATION_UNIT
#define initialize_actor_state(actor) \
    update_actor_awareness((struct notice_actor far *)(actor))
#else
#ifndef __clang__
extern void initialize_actor_state(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int pace_after_effects();     /* the creature's pace/speed */
#endif
#ifndef __clang__
extern int object_ai_turn(qmajik_actor far *actor);
#endif

/* The creature turn (MAJIK+0x55F9): a banked (asleep) creature only
   re-rolls its noticing check and banks its pace as turn credit;
   anything else notices once while it still has no quarry, then takes
   its AI turn. */
int creature_turn(qmajik_actor far *actor)
{
    register int turn_result;

    if (actor->state_flags & QMAJIK_CREATURE_ASLEEP) {
        initialize_actor_state(actor);
        actor->stored_moves += pace_after_effects(actor);
        return 0;
    }

    if (actor->quarry == 0)
        initialize_actor_state(actor);
    turn_result = object_ai_turn(actor);
    return turn_result;
}
