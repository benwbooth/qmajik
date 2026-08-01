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

struct map_cell {
    char unused_00[6];
    int kind;
};

struct map_row {
    struct map_cell cells[50];
};

struct confusion_shared_state {
    char unused_000[0x143];
    struct actor_record far *focus;
};

extern struct map_row far *map_grid;
extern struct confusion_shared_state confusion_shared;
extern int far direction_column_delta[];
extern int far direction_row_delta[];
extern int random_below(int upper);
extern int find_actor_route(struct actor_record far *actor);
extern int try_actor_direction(struct actor_record far *actor, int direction);
extern void remove_actor_effect(struct actor_record far *actor,
                                struct action_record far *action);
extern void update_flagged_actor(struct actor_record far *actor);
extern void display_confusion_message(char far *message);
extern int attempt_confused_step(struct actor_record far *actor,
                                 int direction);
extern void regenerate_confused_actor(struct actor_record far *actor);

char confusion_message[] = "WHA' HUH?";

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
            display_confusion_message(confusion_message);
        while ((direction = random_below(9)) == 5)
            ;
        attempt_confused_step(actor, direction);
        regenerate_confused_actor(actor);
        return 1;
    }

no_confused_action:
    return 0;
}

int update_actor_wandering(struct actor_record far *actor,
                           struct action_record far *action)
{
    register int result;
    register int direction;

    if ((actor->flags & 2) != 0) {
        if (actor->destination == 0) {
            result = find_actor_route(actor);
            if (result != 0)
                remove_actor_effect(actor, action);
        }
        update_flagged_actor(actor);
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

        result = try_actor_direction(actor, action->direction);
        if (result == 0)
            ++actor->accumulated_value;
        if (result != 0) {
            if (random_below(100) >= 21)
                return 1;
        }

        if (actor->destination != 0)
            goto remove_action;
        if (actor->route == 0)
            result = find_actor_route(actor);
        if (result != 0)
            goto remove_action;
        if (actor->route == 0)
            goto search_directions;

remove_action:
        remove_actor_effect(actor, action);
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
