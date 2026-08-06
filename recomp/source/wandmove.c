#include "qapi.h"
#include "wanddef.h"

/* Wander tick: an asleep/banked creature with no leader rolls its
   awareness and drops the wander effect once it notices something.
   Otherwise it keeps walking the direction stored in the effect's
   magnitude word, re-rolling a non-5 direction when the stored one is
   out of range, banking a move on a blocked step, and -- one time in
   five after a successful step -- looking for an open-floor (kind 2)
   neighbour to turn toward, or dropping the effect when it has a
   leader or has noticed something. */
int update_actor_wandering(qmajik_actor far *actor,
                           qmajik_pool_record far *action)
{
    register int attempt;
    register int direction;

    if ((actor->state_flags & 2) != 0) {
        if (actor->leader == 0) {
            attempt = update_actor_awareness(actor);
            if (attempt != 0)
                detach_and_free_effect(actor, action);
        }
        update_actor_rest(actor);
    } else {
        if (action->magnitude == 0)
            goto choose_direction;
        if (action->magnitude < QMAJIK_DIRECTION_SOUTHWEST)
            goto choose_direction;
        if (action->magnitude > QMAJIK_DIRECTION_NORTHEAST)
            goto choose_direction;
        if (action->magnitude != QMAJIK_DIRECTION_CENTER)
            goto direction_ready;
choose_direction:
        while ((action->magnitude =
                    random_below(WANDERING_DIRECTION_ROLL_FACES)) ==
               QMAJIK_DIRECTION_CENTER)
            ;
direction_ready:

        attempt = object_attempt_step(actor, action->magnitude);
        if (attempt == 0)
            ++actor->stored_moves;
        if (attempt != 0) {
            if (random_below(WANDERING_TURN_ROLL_FACES) >=
                WANDERING_TURN_ROLL_MINIMUM)
                return 1;
        }

        if (actor->leader != 0)
            goto remove_action;
        if (actor->quarry == 0)
            attempt = update_actor_awareness(actor);
        if (attempt != 0)
            goto remove_action;
        if (actor->quarry == 0)
            goto search_directions;

remove_action:
        detach_and_free_effect(actor, action);
        goto finished;

search_directions:
        for (attempt = 1; attempt < WANDERING_DIRECTION_ATTEMPT_LIMIT;
             ++attempt) {
            direction = random_below(WANDERING_DIRECTION_ROLL_FACES);
            if (direction == QMAJIK_DIRECTION_CENTER)
                ++direction;
            if (wandering_grid[(unsigned)actor->row +
                               direction_row_delta[direction]]
                    .cells[(unsigned)actor->column +
                           direction_column_delta[direction]]
                    .terrain == QMAJIK_TERRAIN_OCCUPIED) {
                action->magnitude = direction;
                return 1;
            }
        }
finished:
        ;
    }
    return 1;
}

#undef wandering_grid
