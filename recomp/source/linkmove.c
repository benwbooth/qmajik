#include "gstate.h"
/* Linked-actor movement fallback recovered from MAJIK.EXE. */

struct linked_move_actor {
    char unused_00[0x10];
    struct linked_move_actor far *linked_actor;
    char unused_14[0x10];
    int accumulated_action;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct linked_move_record {
    char unused;
};

struct linked_direction_neighbors {
    int left;
    int right;
};

struct linked_move_shared_state {
    char unused_0000[0x38];
    struct linked_direction_neighbors neighbors[10];
};

#define linked_move_shared \
    (*(struct linked_move_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int __abs__(int value);
extern int random_below(int limit);
extern int direction_from_delta(int row_delta, int column_delta);
extern int object_attempt_step();
extern int remove_actor_effect_chain();
extern void far *create_at_head_8();
#ifdef QMAJIK_MOVE_TRANSLATION_UNIT
#define update_linked_actor_wandering(actor, record)                    \
    update_actor_wandering(                                             \
        (struct wandering_actor_record far *)(actor),                   \
        (struct wandering_action_record far *)(record))
#else
extern void update_linked_actor_wandering(
    struct linked_move_actor far *actor,
    struct linked_move_record far *record);
#endif

int move_toward_linked_actor(struct linked_move_actor far *actor,
                             struct linked_move_record far *record)
{
    int choose_right;
    int delta_row;
    int delta_column;
    int next_direction;
    register int direction;
    register int result;

    delta_row = actor->linked_actor->row - actor->row;
    delta_column = actor->linked_actor->column - actor->column;
    if (__abs__(delta_row) <= 1 && __abs__(delta_column) <= 1) {
        remove_actor_effect_chain(actor, record);
        actor->accumulated_action++;
        goto movement_finished;
    }

    if (random_below(100) < 34)
        remove_actor_effect_chain(actor, record);

    direction = direction_from_delta(delta_row, delta_column);
    result = object_attempt_step(actor, direction);
    if (result != 0)
        goto movement_finished;

    if (random_below(100) < 51)
        choose_right = 1;
    else
        choose_right = 0;

    if (choose_right)
        result = object_attempt_step(
            actor, linked_move_shared.neighbors[direction].right);
    else
        result = object_attempt_step(
            actor, linked_move_shared.neighbors[direction].left);
    if (result != 0)
        goto movement_finished;

    if (!choose_right)
        result = object_attempt_step(
            actor, linked_move_shared.neighbors[direction].right);
    else
        result = object_attempt_step(
            actor, linked_move_shared.neighbors[direction].left);
    if (result != 0)
        goto movement_finished;

    if (choose_right) {
        next_direction = linked_move_shared.neighbors[direction].right;
        result = object_attempt_step(
            actor, linked_move_shared.neighbors[next_direction].right);
    } else {
        next_direction = linked_move_shared.neighbors[direction].left;
        result = object_attempt_step(
            actor, linked_move_shared.neighbors[next_direction].left);
    }
    if (result != 0)
        goto movement_finished;

    if (!choose_right) {
        next_direction = linked_move_shared.neighbors[direction].right;
        result = object_attempt_step(
            actor, linked_move_shared.neighbors[next_direction].right);
    } else {
        next_direction = linked_move_shared.neighbors[direction].left;
        result = object_attempt_step(
            actor, linked_move_shared.neighbors[next_direction].left);
    }

    if (result == 0) {
        record = create_at_head_8(
            actor, 0x1a, 0, random_below(9), 0x414, 0xa5);
        update_linked_actor_wandering(actor, record);
    }

movement_finished:
    return 1;
}
