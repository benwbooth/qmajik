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

extern struct shared_direction_state_record shared_direction_state;
extern int attempt_actor_direction(struct actor_record far *actor,
                                   int direction);
extern int update_actor_state(struct actor_record far *actor);

int try_actor_direction_fallbacks(struct actor_record far *actor,
                                  int volatile direction)
{
    register int result;
    register int next_direction;

    result = attempt_actor_direction(actor, direction);
    if (result == 0) {
        result = attempt_actor_direction(
            actor, shared_direction_state.neighbors[direction].right);
        if (result == 0)
            result = attempt_actor_direction(
                actor, shared_direction_state.neighbors[direction].left);
        if (result == 0) {
            next_direction =
                shared_direction_state.neighbors[direction].right;
            result = attempt_actor_direction(
                actor,
                shared_direction_state.neighbors[next_direction].right);
        }
        if (result == 0) {
            next_direction =
                shared_direction_state.neighbors[direction].left;
            result = attempt_actor_direction(
                actor,
                shared_direction_state.neighbors[next_direction].left);
        }
        if (result == 0) {
            next_direction =
                shared_direction_state.neighbors[direction].right;
            next_direction =
                shared_direction_state.neighbors[next_direction].right;
            result = attempt_actor_direction(
                actor,
                shared_direction_state.neighbors[next_direction].right);
        }
        if (result == 0) {
            next_direction =
                shared_direction_state.neighbors[direction].left;
            next_direction =
                shared_direction_state.neighbors[next_direction].left;
            result = attempt_actor_direction(
                actor,
                shared_direction_state.neighbors[next_direction].left);
        }
    }
    if (result == 0)
        update_actor_state(actor);
    return 1;
}
