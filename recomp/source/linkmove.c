#include "qapi.h"
#include "gstate.h"
/* Chase step toward the quarry recovered from MAJIK.EXE. */

enum linked_chase_rule {
    LINKED_CHASE_ROLL_FACES = 100,
    LINKED_CHASE_EXPIRE_COUNT = 34,
    LINKED_CHASE_RIGHT_FIRST_COUNT = 51,
    LINKED_CHASE_DIRECTION_FACES = 9
};
#ifndef __clang__
extern int __abs__(int operand);
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int direction_from_delta(int row_delta, int column_delta);
#endif
#ifndef __clang__
extern int object_attempt_step();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifdef QMAJIK_MOVE_TRANSLATION_UNIT
#define update_linked_actor_wandering(actor, action)                    \
    update_actor_wandering(                                             \
        (struct wandering_actor_record far *)(actor),                   \
        (struct wandering_action_record far *)(action))
#else
#ifndef __clang__
extern void update_linked_actor_wandering(
    qmajik_actor far *actor,
    qmajik_pool_record far *action);
#endif
#endif

/* Handler: one chase step toward the quarry. Already adjacent: the
   record is spent and a turn credit banked. Otherwise (the record is
   dropped on 34 rolls in 100 so a chase can lapse) try the direct
   direction, then the neighbour directions in a random order, then the
   second-order neighbours the same way; if every step is refused,
   attach a wandering action with a random direction and run it once.
   Always reports a turn taken. */
int move_toward_linked_actor(qmajik_actor far *actor,
                             qmajik_pool_record far *action)
{
    int choose_right;
    int delta_row;
    int delta_column;
    int next_direction;
    register int direction;
    register int step_result;

    delta_row = actor->quarry->row - actor->row;
    delta_column = actor->quarry->column - actor->column;
    if (__abs__(delta_row) <= 1 && __abs__(delta_column) <= 1) {
        detach_and_free_effect(actor, action);
        actor->stored_moves++;
        goto movement_finished;
    }

    if (random_below(LINKED_CHASE_ROLL_FACES) < LINKED_CHASE_EXPIRE_COUNT)
        detach_and_free_effect(actor, action);

    direction = direction_from_delta(delta_row, delta_column);
    step_result = object_attempt_step(actor, direction);
    if (step_result != 0)
        goto movement_finished;

    /* A 51:49 coin picks which side to sidestep toward first. */
    if (random_below(LINKED_CHASE_ROLL_FACES) <
        LINKED_CHASE_RIGHT_FIRST_COUNT)
        choose_right = 1;
    else
        choose_right = 0;

    if (choose_right)
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[direction].right_turn);
    else
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[direction].left_turn);
    if (step_result != 0)
        goto movement_finished;

    if (!choose_right)
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[direction].right_turn);
    else
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[direction].left_turn);
    if (step_result != 0)
        goto movement_finished;

    if (choose_right) {
        next_direction = shared_game_state.direction_turns[direction].right_turn;
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[next_direction].right_turn);
    } else {
        next_direction = shared_game_state.direction_turns[direction].left_turn;
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[next_direction].left_turn);
    }
    if (step_result != 0)
        goto movement_finished;

    if (!choose_right) {
        next_direction = shared_game_state.direction_turns[direction].right_turn;
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[next_direction].right_turn);
    } else {
        next_direction = shared_game_state.direction_turns[direction].left_turn;
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[next_direction].left_turn);
    }

    if (step_result == 0) {
        action = prepend_effect_record(
            actor, QMAJIK_EFFECT_WANDERING, 0,
            random_below(LINKED_CHASE_DIRECTION_FACES),
            QMAJIK_TAG_ACTION_PHASE, QMAJIK_HANDLER_WANDERING);
        update_linked_actor_wandering(actor, action);
    }

movement_finished:
    return 1;
}
