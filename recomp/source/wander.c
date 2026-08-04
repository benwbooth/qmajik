#include "gstate.h"
/* Random actor-direction update recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x0c];
    void far *destination;
    void far *route;
    char unused_14[0x10];
    int accumulated_value;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct action_record {
    char unused_00[0x12];
    int direction;
};

#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
struct map_cell {
    char unused_00[6];
    int kind;
};

struct map_row {
    struct map_cell cells[50];
};

extern struct map_row far *map_grid;
#endif

struct confusion_shared_state {
    char unused_000[0x143];
    struct actor_record far *focus;
};

#define confusion_shared \
    (*(struct confusion_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char nd000a;
#define direction_column_delta \
    ((int far *)(QMAJIK_GAME_DATA_BASE + 16U))
#define direction_row_delta ((int far *)&nd000a)
extern int random_below();
extern int update_actor_awareness(struct actor_record far *actor);
extern int object_attempt_step();
extern int remove_actor_effect_chain();
extern int update_actor_rest();
extern int write_message_line();
extern int object_attempt_step();
extern int update_actor_rest();

#ifndef QMAJIK_OMIT_CONFUSION_TICK
#ifndef QMAJIK_NATIVE_DATA_STAT
char confusion_message[] = "WHA' HUH?";
#endif

int object_confusion_effect_tick(struct actor_record far *actor)
{
    register int direction;

    if (random_below(20) < 2) {
        if (actor->destination != 0 &&
            actor->destination != actor->route) {
            actor->route = actor->destination;
            goto no_confused_action;
        }
        if (actor == confusion_shared.focus)
            write_message_line(confusion_message);
        while ((direction = random_below(9)) == 5)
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
int update_actor_wandering(struct actor_record far *actor,
                           struct action_record far *action)
{
    register int result;
    register int direction;

    if ((actor->flags & 2) != 0) {
        if (actor->destination == 0) {
            result = update_actor_awareness(actor);
            if (result != 0)
                remove_actor_effect_chain(actor, action);
        }
        update_actor_rest(actor);
    } else {
        if (action->direction == 0)
            goto choose_direction;
        if (action->direction < 1)
            goto choose_direction;
        if (action->direction > 9)
            goto choose_direction;
        if (action->direction != 5)
            goto direction_ready;
choose_direction:
        while ((action->direction = random_below(9)) == 5)
            ;
direction_ready:

        result = object_attempt_step(actor, action->direction);
        if (result == 0)
            ++actor->accumulated_value;
        if (result != 0) {
            if (random_below(100) >= 21)
                return 1;
        }

        if (actor->destination != 0)
            goto remove_action;
        if (actor->route == 0)
            result = update_actor_awareness(actor);
        if (result != 0)
            goto remove_action;
        if (actor->route == 0)
            goto search_directions;

remove_action:
        remove_actor_effect_chain(actor, action);
        goto finished;

search_directions:
        for (result = 1; result < 10; ++result) {
            direction = random_below(9);
            if (direction == 5)
                ++direction;
            if (map_grid[(unsigned)actor->row +
                         direction_row_delta[direction]]
                    .cells[(unsigned)actor->column +
                           direction_column_delta[direction]]
                    .kind == 2) {
                action->direction = direction;
                return 1;
            }
        }
finished:
        ;
    }
    return 1;
}
#endif
