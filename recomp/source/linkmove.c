#include "gstate.h"
/* Chase step toward the quarry recovered from MAJIK.EXE. */

/* Creature record (catalog 3). */
struct linked_move_actor {
    struct linked_move_actor far *next;
    struct linked_move_actor far *previous;
    void far *effects;                      /* +0x08 the creature's effect chain */
    void far *owner;                        /* +0x0c the creature it is tamed to */
    struct linked_move_actor far *quarry;   /* +0x10 what it has fixed on */
    void far *stats;                        /* +0x14 */
    void far *pack;                         /* +0x18 carried-inventory chain */
    void far *slots;                        /* +0x1c equipment-slot pointers */
    void far *spare_pointer;                /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                       /* +0x24 action cost accumulator */
    unsigned char variant;                  /* +0x26 */
    unsigned char kind_index;               /* +0x27 */
    unsigned char level;                    /* +0x28 */
    unsigned char armour;                   /* +0x29 */
    unsigned char shield;                   /* +0x2a */
    unsigned char row;                      /* +0x2b */
    unsigned char column;                   /* +0x2c */
};

/* Opaque view of the chase action record being run; only its address
   reaches the removal and rerun helpers. */
struct linked_move_record {
    char detail;
};

/* The neighbour directions either side of each numpad direction, from
   the table at DGROUP+0x38. */
struct linked_direction_neighbors {
    int left;
    int right;
};

struct linked_move_shared_state {
    char state_head_and_steps[0x38];    /* game-state head, then the column (+0x10) and row (+0x24) step tables */
    struct linked_direction_neighbors neighbors[10];
};

#define linked_move_shared \
    (*(struct linked_move_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int __abs__(int value);
extern int random_below(int limit);
extern int direction_from_delta(int row_delta, int column_delta);
extern int object_attempt_step();
extern int detach_and_free_effect();
extern void far *prepend_effect_record();
#ifdef QMAJIK_MOVE_TRANSLATION_UNIT
#define update_linked_actor_wandering(actor, action)                    \
    update_actor_wandering(                                             \
        (struct wandering_actor_record far *)(actor),                   \
        (struct wandering_action_record far *)(action))
#else
extern void update_linked_actor_wandering(
    struct linked_move_actor far *actor,
    struct linked_move_record far *action);
#endif

/* Handler: one chase step toward the quarry. Already adjacent: the
   record is spent and a turn credit banked. Otherwise (the record is
   dropped on 34 rolls in 100 so a chase can lapse) try the direct
   direction, then the neighbour directions in a random order, then the
   second-order neighbours the same way; if every step is refused,
   attach a kind-0x1a wander record (random direction, tag 0x414,
   handler 0xa5) and run it once. Always reports a turn taken. */
int move_toward_linked_actor(struct linked_move_actor far *actor,
                             struct linked_move_record far *action)
{
    int choose_right;
    int delta_row;
    int delta_column;
    int next_direction;
    register int direction;
    register int result;

    delta_row = actor->quarry->row - actor->row;
    delta_column = actor->quarry->column - actor->column;
    if (__abs__(delta_row) <= 1 && __abs__(delta_column) <= 1) {
        detach_and_free_effect(actor, action);
        actor->stored_moves++;
        goto movement_finished;
    }

    if (random_below(100) < 34)
        detach_and_free_effect(actor, action);

    direction = direction_from_delta(delta_row, delta_column);
    result = object_attempt_step(actor, direction);
    if (result != 0)
        goto movement_finished;

    /* A 51:49 coin picks which side to sidestep toward first. */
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
        action = prepend_effect_record(
            actor, 0x1a, 0, random_below(9), 0x414, 0xa5);
        update_linked_actor_wandering(actor, action);
    }

movement_finished:
    return 1;
}
