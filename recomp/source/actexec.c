#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Actor-selected action execution recovered from MAJIK.EXE. */

/* Contextual name for the canonical effect record used as an action. */
typedef qmajik_effect_record action_item;

/* Head of the master variant-table entry (33 bytes, image 0x4CA50;
   catalog 7); the divisor and the travelling glyph are read here. */
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define action_definitions ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define action_aborted_message ((char near *)9713)
#else
qmajik_action_definition action_definitions[128] = { { { 0 }, 1, 0 } };
static char action_aborted_message[] = "aborted";
#endif

/* The shared "where the action landed" words at type bytes
   +6625/+6627. */
#ifdef QMAJIK_TYPEDATA_INTERNAL
#define action_destination_row (*(int near *)6625)
#define action_destination_column (*(int near *)6627)
#else
int action_destination_row;
int action_destination_column;
#endif

/* The hero pointer at game-state +0x143 (catalog 11). */
#define action_focus_actor \
    (*(qmajik_actor far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#ifndef __clang__
extern int resolve_record_position();
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int walk_visible_coordinate_line();
#endif
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define apply_action_item apply_bounded_area
#else
#ifndef __clang__
extern void apply_action_item(action_item far *item, int amount,
                              int row, int column);
#endif
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif

/* Execute a selected action: resolve the target square, walk the
   visible line toward it with strength 10 * effect-adjusted stat
   + 5 * level (at least 10), park the reached square in the shared
   destination words, then apply each record of the action chain there
   (amount over its variant's divisor) while flag bit 1 chains the run
   on.  A non-hero actor banks the action's cost. */
int execute_selected_action(qmajik_actor far *actor,
                            action_item far *item)
{
    int destination_row;
    int destination_column;
    int actor_column;
    int far *row_address;
    int far *column_address;
    int adjusted_stat;
    int item_amount;
    int walk_row;
    int walk_column;
    unsigned char glyph;
    register int strength;
    register int actor_row;

    walk_row = 0;
    walk_column = 0;
    row_address = &walk_row;
    column_address = &walk_column;
    if (resolve_record_position(actor, row_address, column_address) == 0) {
        if (action_focus_actor == actor)
            write_message_line(action_aborted_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(
        actor, QMAJIK_TAG_INTELLIGENCE,
        actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]);
    strength = adjusted_stat * 10 + actor->level * 5;
    strength = strength < 10 ? 10 : strength;
    glyph =
        action_definitions[item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;

    actor_row = actor->row;
    destination_row = *row_address;
    actor_column = actor->column;
    destination_column = *column_address;
    *row_address = actor_row;
    *column_address = actor_column;

    if (action_focus_actor != actor) {
        if (walk_visible_coordinate_line(
                row_address, column_address,
                destination_row, destination_column, strength,
                glyph, 0) == 0)
            return 0;
    } else {
        walk_visible_coordinate_line(row_address, column_address,
                                     destination_row, destination_column,
                                     strength, glyph, 0);
    }

    actor_row = *row_address;
    actor_column = *column_address;
    action_destination_row = actor_row;
    action_destination_column = actor_column;
    while (item != 0) {
        item_amount =
            item->magnitude /
            action_definitions[item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor;
        apply_action_item(item, item_amount, actor_row, actor_column);
        if ((item->flags & 2) == 0)
            break;
        item = item->next;
    }

    if (action_focus_actor != actor)
        actor->stored_moves += pace_after_effects(actor);
    return 1;
}
