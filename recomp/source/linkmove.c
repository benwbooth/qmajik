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

extern struct linked_move_shared_state linked_move_shared;
extern int __abs__(int value);
extern int random_linked_move_below(int limit);
extern int linked_direction_from_delta(int row_delta, int column_delta);
extern int attempt_linked_actor_direction(
    struct linked_move_actor far *actor, int direction);
extern void remove_linked_actor_effect(
    struct linked_move_actor far *actor,
    struct linked_move_record far *record);
extern struct linked_move_record far *create_linked_move_record(
    struct linked_move_actor far *actor, int kind, int first,
    int amount, int type, int class_value);
extern void update_linked_actor_wandering(
    struct linked_move_actor far *actor,
    struct linked_move_record far *record);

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
        remove_linked_actor_effect(actor, record);
        actor->accumulated_action++;
        goto movement_finished;
    }

    if (random_linked_move_below(100) < 34)
        remove_linked_actor_effect(actor, record);

    direction = linked_direction_from_delta(delta_row, delta_column);
    result = attempt_linked_actor_direction(actor, direction);
    if (result != 0)
        goto movement_finished;

    if (random_linked_move_below(100) < 51)
        choose_right = 1;
    else
        choose_right = 0;

    if (choose_right)
        result = attempt_linked_actor_direction(
            actor, linked_move_shared.neighbors[direction].right);
    else
        result = attempt_linked_actor_direction(
            actor, linked_move_shared.neighbors[direction].left);
    if (result != 0)
        goto movement_finished;

    if (!choose_right)
        result = attempt_linked_actor_direction(
            actor, linked_move_shared.neighbors[direction].right);
    else
        result = attempt_linked_actor_direction(
            actor, linked_move_shared.neighbors[direction].left);
    if (result != 0)
        goto movement_finished;

    if (choose_right) {
        next_direction = linked_move_shared.neighbors[direction].right;
        result = attempt_linked_actor_direction(
            actor, linked_move_shared.neighbors[next_direction].right);
    } else {
        next_direction = linked_move_shared.neighbors[direction].left;
        result = attempt_linked_actor_direction(
            actor, linked_move_shared.neighbors[next_direction].left);
    }
    if (result != 0)
        goto movement_finished;

    if (!choose_right) {
        next_direction = linked_move_shared.neighbors[direction].right;
        result = attempt_linked_actor_direction(
            actor, linked_move_shared.neighbors[next_direction].right);
    } else {
        next_direction = linked_move_shared.neighbors[direction].left;
        result = attempt_linked_actor_direction(
            actor, linked_move_shared.neighbors[next_direction].left);
    }

    if (result == 0) {
        record = create_linked_move_record(
            actor, 0x1a, 0, random_linked_move_below(9), 0x414, 0xa5);
        update_linked_actor_wandering(actor, record);
    }

movement_finished:
    return 1;
}
