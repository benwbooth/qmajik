#include "qapi.h"
#include "gstate.h"
/* Actor-direction fallback search recovered from MAJIK.EXE. */

#ifdef QMAJIK_NAV_TRANSLATION_UNIT
#define update_actor_state(actor)                                     \
    update_actor_rest((struct rest_actor_record far *)(actor))
#else
#ifndef __clang__
extern int update_actor_state(qmajik_actor far *actor);
#endif
#endif

/* Step ladder: try the wanted direction, then veer 45, 90 and 135
   degrees right and left of it in turn.  An actor boxed in on all
   seven bearings rests instead.  (direction is volatile so it stays
   addressable, matching the original code.) */
int try_actor_direction_fallbacks(qmajik_actor far *actor,
                                  int volatile direction)
{
    register int step_result;
    register int next_direction;

    step_result = object_attempt_step(actor, direction);
    if (step_result == 0) {
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[direction].right_turn);
        if (step_result == 0)
            step_result = object_attempt_step(
                actor, shared_game_state.direction_turns[direction].left_turn);
        if (step_result == 0) {
            next_direction =
                shared_game_state.direction_turns[direction].right_turn;
            step_result = object_attempt_step(
                actor,
                shared_game_state.direction_turns[next_direction].right_turn);
        }
        if (step_result == 0) {
            next_direction =
                shared_game_state.direction_turns[direction].left_turn;
            step_result = object_attempt_step(
                actor,
                shared_game_state.direction_turns[next_direction].left_turn);
        }
        if (step_result == 0) {
            next_direction =
                shared_game_state.direction_turns[direction].right_turn;
            next_direction =
                shared_game_state.direction_turns[next_direction].right_turn;
            step_result = object_attempt_step(
                actor,
                shared_game_state.direction_turns[next_direction].right_turn);
        }
        if (step_result == 0) {
            next_direction =
                shared_game_state.direction_turns[direction].left_turn;
            next_direction =
                shared_game_state.direction_turns[next_direction].left_turn;
            step_result = object_attempt_step(
                actor,
                shared_game_state.direction_turns[next_direction].left_turn);
        }
    }
    if (step_result == 0)
        update_actor_state(actor);
    return 1;
}
