#include "qapi.h"
#include "gstate.h"
/* Monster per-turn action selection recovered from MAJIK.EXE. */

#include <stdlib.h>

typedef unsigned long ai_floor_item_address;

enum ai_action_rule {
    AI_FILTER_RESULT_COUNT = 21,
    AI_FILTER_RESULTS_OFFSET = 13764,
    AI_FIRST_MISSING_MESSAGE_OFFSET = 17369,
    AI_SECOND_MISSING_MESSAGE_OFFSET = 17373,
    AI_THIRD_MISSING_MESSAGE_OFFSET = 17377,
    AI_PICKUP_ROLL = 20,
    AI_PICKUP_LIMIT = 11,
    AI_PICKUP_APPEARANCE_LIMIT = 50,
    AI_LOW_INTELLIGENCE_LIMIT = 10,
    AI_LOW_INTELLIGENCE_DISTANCE = 25,
    AI_MIDDLE_INTELLIGENCE_LIMIT = 15,
    AI_MIDDLE_INTELLIGENCE_DISTANCE = 50,
    AI_DISTANCE_FARTHER_THAN = 5,
    AI_DISTANCE_ADJACENT_BELOW = 2,
    AI_PERCENT_ROLL = 100,
    AI_REVEAL_ROLL_OVER = 80,
    AI_PRIMARY_STRATEGY_PERCENT = 75,
    AI_FIRST_PRIMARY_BAND = 0,
    AI_SECOND_PRIMARY_BAND = 1,
    AI_THIRD_PRIMARY_BAND = 2,
    AI_FIRST_FLEEING_BAND = 3,
    AI_SECOND_FLEEING_BAND = 4
};

#define AI_SITUATION_TARGET_VISIBLE 0x0001
#define AI_SITUATION_TARGET_FAR 0x0004
#define AI_SITUATION_TARGET_ADJACENT 0x0008
#define AI_SITUATION_FLEEING 0x0040
#define AI_SITUATION_TARGET_NOT_VISIBLE 0x0080
#define AI_SITUATION_TARGET_MIDDLE_DISTANCE 0x0800
#define AI_CLEAR_TARGET_NOT_VISIBLE_MASK 0xff7fU

/* One slot of the candidate table the action filter fills. */
struct ai_result {
    qmajik_pool_record far *action;
    int used;                           /* set once the action failed this turn */
};

typedef int (far *ai_handler)(qmajik_actor far *actor,
                              qmajik_pool_record far *action);

extern unsigned char floor_list_table;
extern unsigned char master_variant_table_end;
#define ai_grid \
    ((qmajik_map_grid_row far *)shared_game_state.grid)
/* The floor-list table at 0x40ACA (catalog section 9). */
#define ai_feature_groups \
    (*(volatile unsigned long far * far *)&floor_list_table)
#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define ai_filter_results (*(struct ai_result near (*)[AI_FILTER_RESULT_COUNT])((unsigned char near *)&bestiary_data + AI_FILTER_RESULTS_OFFSET))
#else
struct ai_result ai_filter_results[AI_FILTER_RESULT_COUNT];
#endif
#define ai_handlers \
    ((ai_handler far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

#ifndef __clang__
extern void update_actor_awareness(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int random_below(int maximum);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void detach_object_chain(qmajik_item far *feature);
#endif
#ifndef __clang__
extern int insert_inventory_chain();
#endif
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern int value_band(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern int collect_filter_nodes(qmajik_actor far *actor, unsigned mask);
#endif
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern void update_actor_rest(qmajik_actor far *actor);
#endif

#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define first_missing_action_message ((char near *)&bestiary_data + AI_FIRST_MISSING_MESSAGE_OFFSET)
#define second_missing_action_message ((char near *)&bestiary_data + AI_SECOND_MISSING_MESSAGE_OFFSET)
#define third_missing_action_message ((char near *)&bestiary_data + AI_THIRD_MISSING_MESSAGE_OFFSET)
#else
char first_missing_action_message[] = "mm1";
char second_missing_action_message[] = "mm2";
char third_missing_action_message[] = "mm3";
#endif

/* One monster turn.  A sleeping/banked creature (state flag 2) only
   regenerates.  A creature with equipment slots may pick up (11 in 20)
   a plain item lying on its square, unless the item bears a kind-0x55
   or 0x56 effect or the creature's modes 0x10/0x20 forbid it.  Dim
   creatures give up distant quarries (intelligence <= 10 past 25
   squares, <= 15 past 50).  The turn then builds a situation mask -
   quarry visible (1) or not (0x80), farther than 5 (4), adjacent (8),
   or in between (0x800); band 3..4 of value_band usually (75%) swaps in
   the fleeing bit 0x40, and no quarry asks for the idle bit 0x8000 -
   filters the creature's actions by it, and keeps trying randomly
   chosen candidates until one acts.  A candidate with no handler only
   prints its mm1/mm2/mm3 marker.  When nothing acts, or the actor is
   done, its pace cost or rest is banked. */
int object_ai_turn(qmajik_actor far *actor)
{
    int value_band_index;
    int candidate_slot;
    int distance;
    int acted;
    int attempts;
    qmajik_pool_record far *action;
    ai_floor_item_address floor_item;
    register unsigned situation_mask;
    register int candidate_count;

    if ((actor->state_flags & QMAJIK_CREATURE_ASLEEP) != 0)
        goto regenerate;

    acted = 0;
    if (actor->quarry != 0 && (actor->quarry->state_flags & QMAJIK_CREATURE_GONE) != 0)
        update_actor_awareness(actor);

    if (random_below(AI_PICKUP_ROLL) < AI_PICKUP_LIMIT &&
        actor->equipment_slots != 0) {
        if ((floor_item = ai_feature_groups[
                ai_grid[actor->row].cells[actor->column].floor_list]) != 0 &&
            ((qmajik_item far *)floor_item)->appearance <
                AI_PICKUP_APPEARANCE_LIMIT &&
            find_record_by_kind(
                ((qmajik_item far *)floor_item)->effects,
                QMAJIK_EFFECT_CONCEALED_ITEM) == 0 &&
            find_record_by_kind(
                ((qmajik_item far *)floor_item)->effects,
                QMAJIK_EFFECT_HAZARD) == 0 &&
            (actor->modes & QMAJIK_CREATURE_LEVITATED) == 0 &&
            (actor->modes & QMAJIK_CREATURE_FLYING) == 0) {
            detach_object_chain((qmajik_item far *)floor_item);
            insert_inventory_chain(
                actor, (qmajik_item far *)floor_item);
        }
    }

    distance = abs(actor->row - actor->quarry->row);
    if (distance < abs(actor->column - actor->quarry->column))
        distance = abs(actor->column - actor->quarry->column);

    value_band_index = value_band(actor);
    if (actor->quarry == 0)
        goto no_target;

    if (actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] <=
            AI_LOW_INTELLIGENCE_LIMIT &&
        distance > AI_LOW_INTELLIGENCE_DISTANCE)
        goto regenerate;
    if (actor->stats->working_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] <=
            AI_MIDDLE_INTELLIGENCE_LIMIT &&
        distance > AI_MIDDLE_INTELLIGENCE_DISTANCE)
        goto regenerate;

    attempts = 0;
    switch (value_band_index) {
    case AI_FIRST_PRIMARY_BAND:
    case AI_SECOND_PRIMARY_BAND:
    case AI_THIRD_PRIMARY_BAND:
first_strategy:
        situation_mask = find_visible_actor(
            actor->row, actor->column,
            actor->quarry->row, actor->quarry->column) != 0
            ? AI_SITUATION_TARGET_VISIBLE
            : AI_SITUATION_TARGET_NOT_VISIBLE;
        if (distance > AI_DISTANCE_FARTHER_THAN)
            situation_mask |= AI_SITUATION_TARGET_FAR;
        else if (distance < AI_DISTANCE_ADJACENT_BELOW)
            situation_mask |= AI_SITUATION_TARGET_ADJACENT;
        else
            situation_mask |= AI_SITUATION_TARGET_MIDDLE_DISTANCE;
        if ((situation_mask & AI_SITUATION_TARGET_ADJACENT) != 0 &&
            random_below(AI_PERCENT_ROLL) > AI_REVEAL_ROLL_OVER &&
            (situation_mask & AI_SITUATION_TARGET_NOT_VISIBLE) != 0) {
            situation_mask |= AI_SITUATION_TARGET_VISIBLE;
            situation_mask &= AI_CLEAR_TARGET_NOT_VISIBLE_MASK;
        }

        candidate_count = collect_filter_nodes(actor, situation_mask);
        attempts = 0;
first_retry:
        if (candidate_count == 0)
            goto no_candidates;
        candidate_slot = random_below(candidate_count) - 1;
        if (ai_filter_results[candidate_slot].used != 0)
            goto first_retry;
        action = ai_filter_results[candidate_slot].action;
        if (action->handler != 0)
            acted = ai_handlers[action->handler](actor, action);
        else
            write_message_line(first_missing_action_message);
        if (acted != 0 || candidate_count == 1)
            goto cleanup;
        ai_filter_results[candidate_slot].used = 1;
        ++attempts;
        if (attempts == candidate_count)
            goto cleanup;
        goto first_retry;

    case AI_FIRST_FLEEING_BAND:
    case AI_SECOND_FLEEING_BAND:
        if (random_below(AI_PERCENT_ROLL) >= AI_PRIMARY_STRATEGY_PERCENT)
            goto first_strategy;
        situation_mask = AI_SITUATION_FLEEING;
        if (distance > AI_DISTANCE_FARTHER_THAN)
            situation_mask |= AI_SITUATION_TARGET_FAR;
        else if (distance < AI_DISTANCE_ADJACENT_BELOW)
            situation_mask |= AI_SITUATION_TARGET_ADJACENT;
        else
            situation_mask |= AI_SITUATION_TARGET_MIDDLE_DISTANCE;

        candidate_count = collect_filter_nodes(actor, situation_mask);
        attempts = 0;
second_retry:
        if (candidate_count == 0)
            goto no_candidates;
        candidate_slot = random_below(candidate_count) - 1;
        if (ai_filter_results[candidate_slot].used != 0)
            goto second_retry;
        action = ai_filter_results[candidate_slot].action;
        if (action->handler != 0)
            acted = ai_handlers[action->handler](actor, action);
        else
            write_message_line(second_missing_action_message);
        if (acted != 0 || candidate_count == 1)
            goto cleanup;
        ai_filter_results[candidate_slot].used = 1;
        ++attempts;
        if (attempts == candidate_count)
            goto cleanup;
        goto second_retry;
    }
    goto cleanup;

no_target:
    if (value_band_index == AI_FIRST_FLEEING_BAND ||
        value_band_index == AI_SECOND_FLEEING_BAND) {
        situation_mask = AI_SITUATION_FLEEING;
        if (distance > AI_DISTANCE_FARTHER_THAN)
            situation_mask |= AI_SITUATION_TARGET_FAR;
        else if (distance < AI_DISTANCE_ADJACENT_BELOW)
            situation_mask |= AI_SITUATION_TARGET_ADJACENT;
        else
            situation_mask |= AI_SITUATION_TARGET_MIDDLE_DISTANCE;
    } else {
        situation_mask = QMAJIK_AI_IDLE_DECISION;
    }

    attempts = 0;
    candidate_count = collect_filter_nodes(actor, situation_mask);
third_retry:
    if (candidate_count == 0)
        goto no_candidates;
    candidate_slot = random_below(candidate_count) - 1;
    if (ai_filter_results[candidate_slot].used == 0)
        goto third_action;
    goto third_retry;

no_candidates:
    actor->stored_moves += pace_after_effects(actor);
    return 1;

third_action:
    action = ai_filter_results[candidate_slot].action;
    if (action->handler != 0)
        acted = ai_handlers[action->handler](actor, action);
    else
        write_message_line(third_missing_action_message);
    if (acted != 0 || candidate_count == 1)
        goto cleanup;
    ai_filter_results[candidate_slot].used = 1;
    ++attempts;
    if (attempts != candidate_count)
        goto third_retry;
    goto cleanup;

cleanup:
    if (acted != 0)
        return 1;
regenerate:
    update_actor_rest(actor);
    return 1;
}
