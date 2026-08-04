#include "gstate.h"
/* Actor-direction fallback search recovered from MAJIK.EXE. */

/* Opaque creature record: the ladder only passes the pointer through. */
struct actor_record {
    char opaque;
};

/* One direction's neighbours: the directions 45 degrees to either side. */
struct direction_neighbors {
    int left;
    int right;
};

/* Game-state view (catalog section 11): the neighbour-direction table
   that follows the two step tables. */
struct shared_direction_state_record {
    char game_state_head[0x10];         /* fields before the step tables */
    int column_delta[10];               /* +0x10: per-direction column steps (0x4_0580) */
    int row_delta[10];                  /* +0x24: per-direction row steps (0x4_0594) */
    struct direction_neighbors neighbors[10]; /* +0x38: rotation pairs (0x4_05A8) */
};

#define shared_direction_state \
    (*(struct shared_direction_state_record far *)QMAJIK_GAME_DATA_BASE)
#ifdef QMAJIK_NAV_TRANSLATION_UNIT
#define update_actor_state(actor)                                     \
    update_actor_rest((struct rest_actor_record far *)(actor))
#else
extern int update_actor_state(struct actor_record far *actor);
#endif

/* Step ladder: try the wanted direction, then veer 45, 90 and 135
   degrees right and left of it in turn.  An actor boxed in on all
   seven bearings rests instead.  (direction is volatile so it stays
   addressable, matching the original code.) */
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
