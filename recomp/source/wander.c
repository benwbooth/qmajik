#include "qapi.h"
#include "gstate.h"
/* Random actor-direction update recovered from MAJIK.EXE. */

enum wandering_rule {
    WANDERING_NOTICE_ROLL_FACES = 20,
    WANDERING_NOTICE_ROLL_SUCCESS_COUNT = 2,
    WANDERING_DIRECTION_ROLL_FACES = 9,
    WANDERING_TURN_ROLL_FACES = 100,
    WANDERING_TURN_ROLL_MINIMUM = 21,
    WANDERING_DIRECTION_ATTEMPT_LIMIT = 10
};

#define wandering_grid \
    (*(qmajik_map_grid_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Game-state block view; only the hero pointer is read. */
#define confusion_shared \
    (*(qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char movement_and_startup_data;
#define direction_column_delta \
    ((int far *)(QMAJIK_GAME_DATA_BASE + 16U))
#define direction_row_delta ((int far *)&movement_and_startup_data)
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int update_actor_awareness(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int object_attempt_step();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int update_actor_rest();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int object_attempt_step();
#endif
#ifndef __clang__
extern int update_actor_rest();
#endif

#ifndef QMAJIK_OMIT_CONFUSION_TICK
#ifndef QMAJIK_NATIVE_DATA_STAT
char confusion_message[] = "WHA' HUH?";
#endif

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
#endif

#ifndef QMAJIK_OMIT_WANDERING_UPDATE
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
#endif

#undef wandering_grid
