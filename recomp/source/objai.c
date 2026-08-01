/* Monster per-turn action selection recovered from MAJIK.EXE. */

#include <stdlib.h>

struct ai_action {
    struct ai_action far *next;
    char unused_04[4];
    unsigned flags;
    int handler;
    char unused_0c[4];
    unsigned mask;
};

struct ai_definition {
    char unused_00[3];
    unsigned char level;
};

struct ai_actor {
    char unused_00[8];
    struct ai_action far *actions;
    char unused_0c[4];
    struct ai_actor far *target;
    struct ai_definition far *definition;
    char unused_18[4];
    void far *carried_items;
    char unused_20[4];
    int turn_tally;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    char unused_2e[2];
    unsigned char action_flags;
};

struct ai_feature {
    char unused_00[0x0b];
    unsigned char kind;
    char unused_0c[8];
    void far *records;
};

struct ai_cell {
    int feature_group;
    char unused_02[6];
};

struct ai_row {
    struct ai_cell cells[50];
};

struct ai_result {
    struct ai_action far *action;
    int used;
};

typedef int (far *ai_handler)(struct ai_actor far *actor,
                              struct ai_action far *action);

extern struct ai_row far * far ai_grid;
extern volatile unsigned long far * far ai_feature_groups;
struct ai_result ai_filter_results[21];
extern ai_handler far ai_handlers[];

extern void retarget_ai_actor(struct ai_actor far *actor);
extern int random_1_to_n(int maximum);
extern void far *find_ai_record(void far *records, int kind);
extern void detach_ai_feature(struct ai_feature far *feature);
extern void insert_ai_feature(struct ai_actor far *actor,
                              struct ai_feature far *feature);
extern int value_band(struct ai_actor far *actor);
extern long ai_has_line_of_sight(int actor_row, int actor_column,
                                 int target_row, int target_column);
extern int collect_filter_nodes(struct ai_actor far *actor, unsigned mask);
extern void show_ai_message(char far *message);
extern int actor_turn_attribute(struct ai_actor far *actor);
extern void regenerate_ai_actor(struct ai_actor far *actor);

char first_missing_action_message[1];
char second_missing_action_message[1];
char third_missing_action_message[1];

int object_ai_turn(struct ai_actor far *actor)
{
    int band;
    int slot;
    int distance;
    int acted;
    int attempts;
    struct ai_action far *action;
    unsigned long feature_address;
    register unsigned mask;
    register int count;

    if ((actor->flags & 2) != 0)
        goto regenerate;

    acted = 0;
    if (actor->target != 0 && (actor->target->flags & 0x80) != 0)
        retarget_ai_actor(actor);

    if (random_1_to_n(20) < 11 && actor->carried_items != 0) {
        if ((feature_address = ai_feature_groups[
                ai_grid[actor->row].cells[actor->column].feature_group]) != 0 &&
            ((struct ai_feature far *)feature_address)->kind < 50 &&
            find_ai_record(
                ((struct ai_feature far *)feature_address)->records,
                0x55) == 0 &&
            find_ai_record(
                ((struct ai_feature far *)feature_address)->records,
                0x56) == 0 &&
            (actor->action_flags & 0x20) == 0 &&
            (actor->action_flags & 0x10) == 0) {
            detach_ai_feature((struct ai_feature far *)feature_address);
            insert_ai_feature(
                actor, (struct ai_feature far *)feature_address);
        }
    }

    distance = abs(actor->row - actor->target->row);
    if (distance < abs(actor->column - actor->target->column))
        distance = abs(actor->column - actor->target->column);

    band = value_band(actor);
    if (actor->target == 0)
        goto no_target;

    if (actor->definition->level <= 10 && distance > 25)
        goto regenerate;
    if (actor->definition->level <= 15 && distance > 50)
        goto regenerate;

    attempts = 0;
    switch (band) {
    case 0:
    case 1:
    case 2:
first_strategy:
        mask = ai_has_line_of_sight(
            actor->row, actor->column,
            actor->target->row, actor->target->column) != 0
            ? 1 : 0x80;
        if (distance > 5)
            mask |= 4;
        else if (distance < 2)
            mask |= 8;
        else
            mask |= 0x800;
        if ((mask & 8) != 0 && random_1_to_n(100) > 80 &&
            (mask & 0x80) != 0) {
            mask |= 1;
            mask &= 0xff7f;
        }

        count = collect_filter_nodes(actor, mask);
        attempts = 0;
first_retry:
        if (count == 0)
            goto no_candidates;
        slot = random_1_to_n(count) - 1;
        if (ai_filter_results[slot].used != 0)
            goto first_retry;
        action = ai_filter_results[slot].action;
        if (action->handler != 0)
            acted = ai_handlers[action->handler](actor, action);
        else
            show_ai_message(first_missing_action_message);
        if (acted != 0 || count == 1)
            goto cleanup;
        ai_filter_results[slot].used = 1;
        ++attempts;
        if (attempts == count)
            goto cleanup;
        goto first_retry;

    case 3:
    case 4:
        if (random_1_to_n(100) >= 75)
            goto first_strategy;
        mask = 0x40;
        if (distance > 5)
            mask |= 4;
        else if (distance < 2)
            mask |= 8;
        else
            mask |= 0x800;

        count = collect_filter_nodes(actor, mask);
        attempts = 0;
second_retry:
        if (count == 0)
            goto no_candidates;
        slot = random_1_to_n(count) - 1;
        if (ai_filter_results[slot].used != 0)
            goto second_retry;
        action = ai_filter_results[slot].action;
        if (action->handler != 0)
            acted = ai_handlers[action->handler](actor, action);
        else
            show_ai_message(second_missing_action_message);
        if (acted != 0 || count == 1)
            goto cleanup;
        ai_filter_results[slot].used = 1;
        ++attempts;
        if (attempts == count)
            goto cleanup;
        goto second_retry;
    }
    goto cleanup;

no_target:
    if (band == 3 || band == 4) {
        mask = 0x40;
        if (distance > 5)
            mask |= 4;
        else if (distance < 2)
            mask |= 8;
        else
            mask |= 0x800;
    } else {
        mask = 0x8000;
    }

    attempts = 0;
    count = collect_filter_nodes(actor, mask);
third_retry:
    if (count == 0)
        goto no_candidates;
    slot = random_1_to_n(count) - 1;
    if (ai_filter_results[slot].used == 0)
        goto third_action;
    goto third_retry;

no_candidates:
    actor->turn_tally += actor_turn_attribute(actor);
    return 1;

third_action:
    action = ai_filter_results[slot].action;
    if (action->handler != 0)
        acted = ai_handlers[action->handler](actor, action);
    else
        show_ai_message(third_missing_action_message);
    if (acted != 0 || count == 1)
        goto cleanup;
    ai_filter_results[slot].used = 1;
    ++attempts;
    if (attempts != count)
        goto third_retry;
    goto cleanup;

cleanup:
    if (acted != 0)
        return 1;
regenerate:
    regenerate_ai_actor(actor);
    return 1;
}
