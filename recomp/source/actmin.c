#include "qapi.h"
#include "gstate.h"
/* Effective creature pace recovered from MAJIK.EXE. */

#ifndef __clang__
extern int total_actor_effect();
#endif

/* How far something moves in a turn (lockstep-verified as pace_after_effects,
   MAJIK+0x2DF97): the kind's pace trait adjusted by every kind-0x418 pace
   effect, never below 1 -- or below 2 for the hero, who is never slowed to
   a crawl the way anything else can be. */
int pace_after_effects(qmajik_actor far *actor)
{
    register int effective_pace;

    effective_pace = actor->stats->pace;
    effective_pace = total_actor_effect(actor, QMAJIK_TAG_PACE, effective_pace);
    if (shared_game_state.hero == actor && effective_pace < 2)
        return 2;
    if (effective_pace <= 0)
        return 1;
    return effective_pace;
}
