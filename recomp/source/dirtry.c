#include "gstate.h"
/* Actor-direction fallback search recovered from MAJIK.EXE. */

struct actor_record {
    char unused;
};

struct direction_neighbors {
    int left;
    int right;
};

struct shared_direction_state_record {
    char unused_0000[0x38];
    struct direction_neighbors neighbors[10];
};

#define shared_direction_state \
    (*(struct shared_direction_state_record far *)QMAJIK_GAME_DATA_BASE)
#ifdef QMAJIK_NAV_TRANSLATION_UNIT
#define update_actor_state(actor)                                     \
    update_actor_rest((struct rest_actor_record far *)(actor))
#else
extern int update_actor_state(struct actor_record far *actor);
#endif

int try_actor_direction_fallbacks(struct actor_record far *actor,
                                  int volatile direction)
{
    register int result;
    register int next_direction;

    result = object_attempt_step(actor, direction);
    if (result == 0) {
        result = object_attempt_step(
            actor, shared_direction_state.neighbors[direction].right);
        if (result == 0)
            result = object_attempt_step(
                actor, shared_direction_state.neighbors[direction].left);
        if (result == 0) {
            next_direction =
                shared_direction_state.neighbors[direction].right;
            result = object_attempt_step(
                actor,
                shared_direction_state.neighbors[next_direction].right);
        }
        if (result == 0) {
            next_direction =
                shared_direction_state.neighbors[direction].left;
            result = object_attempt_step(
                actor,
                shared_direction_state.neighbors[next_direction].left);
        }
        if (result == 0) {
            next_direction =
                shared_direction_state.neighbors[direction].right;
            next_direction =
                shared_direction_state.neighbors[next_direction].right;
            result = object_attempt_step(
                actor,
                shared_direction_state.neighbors[next_direction].right);
        }
        if (result == 0) {
            next_direction =
                shared_direction_state.neighbors[direction].left;
            next_direction =
                shared_direction_state.neighbors[next_direction].left;
            result = object_attempt_step(
                actor,
                shared_direction_state.neighbors[next_direction].left);
        }
    }
    if (result == 0)
        update_actor_state(actor);
    return 1;
}
