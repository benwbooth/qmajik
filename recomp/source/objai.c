#include "gstate.h"
/* Monster per-turn action selection recovered from MAJIK.EXE. */

#include <stdlib.h>

/* Pool-record view of an AI action: an effect on the creature's own
   chain whose handler word picks the routine and whose strength word
   (+0x10) holds the situation bits the filter matches. */
struct ai_action {
    struct ai_action far *next;         /* +0x00 */
    struct ai_action far *previous;     /* +0x04 */
    unsigned kind;                      /* +0x08: effect kind */
    int handler;                        /* +0x0a: index into the handler table below */
    unsigned int flags;                 /* +0x0c: attach flags */
    unsigned int tag;                   /* +0x0e: second identifier */
    unsigned situations;                /* +0x10: bitmask of situations the action suits */
};

/* Head of the 28-byte stats block: the working copies of the first four
   stats; only the intelligence copy at +0x03 is read here. */
struct ai_definition {
    unsigned char strength;             /* +0x00: working stat copies */
    unsigned char agility;              /* +0x01 */
    unsigned char constitution;         /* +0x02 */
    unsigned char intelligence;         /* +0x03: bounds how far it keeps chasing */
};

/* Full creature-record view (49 bytes; recomp/NAMING.md). */
struct ai_actor {
    struct ai_actor far *next;          /* +0x00 */
    struct ai_actor far *previous;      /* +0x04 */
    struct ai_action far *effects;      /* +0x08: its effect chain; the actions live on it */
    void far *leader;                   /* +0x0c: who it follows */
    struct ai_actor far *quarry;        /* +0x10: what it has fixed on */
    struct ai_definition far *stats;    /* +0x14: the stats block above */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers; null = cannot carry */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 2 = asleep/banked, 0x80 = no longer there */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f: chase-ladder rank */
    unsigned char modes;                /* +0x30: 0x10/0x20 block picking things up */
};

/* Item-record view of something lying on a square's floor list. */
struct ai_feature {
    void far *next;                     /* +0x00 */
    void far *previous;                 /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b: only codes under 50 get picked up */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    unsigned int flags;                 /* +0x10 */
    unsigned char kind;                 /* +0x12 */
    unsigned char class_index;          /* +0x13 */
    void far *effects;                  /* +0x14: the item's effect chain */
};

/* Eight-byte grid square (recomp/NAMING.md); only the floor-list slot
   at +0x00 is read here. */
struct ai_cell {
    int floor_slot;                     /* +0x00: indexes the floor-list table (0x40ACA) */
    int creature_slot;                  /* +0x02: indexes the creature-list table (0x40ACE) */
    int record_slot;                    /* +0x04: indexes the record-list table (0x40AD2) */
    int terrain;                        /* +0x06: the square's kind word */
};

struct ai_row {
    struct ai_cell cells[50];
};

/* One slot of the candidate table the action filter fills. */
struct ai_result {
    struct ai_action far *action;
    int used;                           /* set once the action failed this turn */
};

typedef int (far *ai_handler)(struct ai_actor far *actor,
                              struct ai_action far *action);

extern unsigned char floor_list_table;
extern unsigned char master_variant_table_end;
#define ai_grid \
    (*(struct ai_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
/* The floor-list table at 0x40ACA (catalog section 9). */
#define ai_feature_groups \
    (*(volatile unsigned long far * far *)&floor_list_table)
#ifdef QMAJIK_NATIVE_DATA_C0F48
#define ai_filter_results (*(struct ai_result near (*)[21])((unsigned char near *)&nd004 + 13764))
#else
struct ai_result ai_filter_results[21];
#endif
#define ai_handlers \
    ((ai_handler far *)(&master_variant_table_end + 1584U))

extern void update_actor_awareness(struct ai_actor far *actor);
extern int random_below(int maximum);
extern void far *find_record_by_kind();
extern void detach_object_chain(struct ai_feature far *feature);
extern int insert_inventory_chain();
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern int value_band(struct ai_actor far *actor);
#endif
extern long find_visible_actor();
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern int collect_filter_nodes(struct ai_actor far *actor, unsigned mask);
#endif
extern int write_message_line(char far *message);
extern int pace_after_effects();
extern void update_actor_rest(struct ai_actor far *actor);

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define first_missing_action_message ((char near *)&nd004 + 17369)
#define second_missing_action_message ((char near *)&nd004 + 17373)
#define third_missing_action_message ((char near *)&nd004 + 17377)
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
int object_ai_turn(struct ai_actor far *actor)
{
    int band;
    int slot;
    int distance;
    int acted;
    int attempts;
    struct ai_action far *action;
    unsigned long floor_item;
    register unsigned mask;
    register int count;

    if ((actor->state_flags & 2) != 0)
        goto regenerate;

    acted = 0;
    if (actor->quarry != 0 && (actor->quarry->state_flags & 0x80) != 0)
        update_actor_awareness(actor);

    if (random_below(20) < 11 && actor->equipment_slots != 0) {
        if ((floor_item = ai_feature_groups[
                ai_grid[actor->row].cells[actor->column].floor_slot]) != 0 &&
            ((struct ai_feature far *)floor_item)->appearance < 50 &&
            find_record_by_kind(
                ((struct ai_feature far *)floor_item)->effects,
                0x55) == 0 &&
            find_record_by_kind(
                ((struct ai_feature far *)floor_item)->effects,
                0x56) == 0 &&
            (actor->modes & 0x20) == 0 &&
            (actor->modes & 0x10) == 0) {
            detach_object_chain((struct ai_feature far *)floor_item);
            insert_inventory_chain(
                actor, (struct ai_feature far *)floor_item);
        }
    }

    distance = abs(actor->row - actor->quarry->row);
    if (distance < abs(actor->column - actor->quarry->column))
        distance = abs(actor->column - actor->quarry->column);

    band = value_band(actor);
    if (actor->quarry == 0)
        goto no_target;

    if (actor->stats->intelligence <= 10 && distance > 25)
        goto regenerate;
    if (actor->stats->intelligence <= 15 && distance > 50)
        goto regenerate;

    attempts = 0;
    switch (band) {
    case 0:
    case 1:
    case 2:
first_strategy:
        mask = find_visible_actor(
            actor->row, actor->column,
            actor->quarry->row, actor->quarry->column) != 0
            ? 1 : 0x80;
        if (distance > 5)
            mask |= 4;
        else if (distance < 2)
            mask |= 8;
        else
            mask |= 0x800;
        if ((mask & 8) != 0 && random_below(100) > 80 &&
            (mask & 0x80) != 0) {
            mask |= 1;
            mask &= 0xff7f;
        }

        count = collect_filter_nodes(actor, mask);
        attempts = 0;
first_retry:
        if (count == 0)
            goto no_candidates;
        slot = random_below(count) - 1;
        if (ai_filter_results[slot].used != 0)
            goto first_retry;
        action = ai_filter_results[slot].action;
        if (action->handler != 0)
            acted = ai_handlers[action->handler](actor, action);
        else
            write_message_line(first_missing_action_message);
        if (acted != 0 || count == 1)
            goto cleanup;
        ai_filter_results[slot].used = 1;
        ++attempts;
        if (attempts == count)
            goto cleanup;
        goto first_retry;

    case 3:
    case 4:
        if (random_below(100) >= 75)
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
        slot = random_below(count) - 1;
        if (ai_filter_results[slot].used != 0)
            goto second_retry;
        action = ai_filter_results[slot].action;
        if (action->handler != 0)
            acted = ai_handlers[action->handler](actor, action);
        else
            write_message_line(second_missing_action_message);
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
    slot = random_below(count) - 1;
    if (ai_filter_results[slot].used == 0)
        goto third_action;
    goto third_retry;

no_candidates:
    actor->stored_moves += pace_after_effects(actor);
    return 1;

third_action:
    action = ai_filter_results[slot].action;
    if (action->handler != 0)
        acted = ai_handlers[action->handler](actor, action);
    else
        write_message_line(third_missing_action_message);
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
    update_actor_rest(actor);
    return 1;
}
