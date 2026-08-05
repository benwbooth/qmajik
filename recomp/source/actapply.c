#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Definition-dispatched actor action application recovered from MAJIK.EXE. */

typedef qmajik_effect_record apply_action;

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7). */
#define apply_map ((qmajik_index_row far *)shared_game_state.grid)

typedef int (far *apply_handler)();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define apply_definitions ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define apply_handlers ((apply_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
qmajik_action_definition apply_definitions[177];
apply_handler apply_handlers[1];
#endif

extern unsigned long far *apply_object_groups;
extern unsigned long far *apply_actor_groups;
extern unsigned char floor_list_table;
#define apply_object_groups \
    (*(unsigned long far * near *)&floor_list_table)
#define apply_actor_groups \
    (*(unsigned long far * near *)(&floor_list_table + 4U))
#ifndef __clang__
extern int resolve_record_position();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int walk_visible_coordinate_line();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#define unavailable_apply_message ((char near *)9713)
#else
static char unavailable_apply_message[] = "action unavailable";
#endif

/* Apply a definition-dispatched action: resolve the target square, walk
   the visible line toward it with strength 10 * effect-adjusted stat
   + 5 * level (at least 10), then run the definition's on-creature,
   on-lying, and always handlers at the square reached.  A non-hero
   actor that is still there banks the action's cost and reports 1. */
int apply_actor_action(qmajik_actor far *actor,
                       apply_action far *action)
{
    unsigned long lying_record;
    unsigned long creature_record;
    int destination_row;
    int destination_column;
    int actor_column;
    int far *row_address;
    int far *column_address;
    int adjusted_stat;
    int strength;
    int row;
    int column;
    int glyph;
    int handler_result;
    register unsigned int definition;
    register int actor_row;

    row = 0;
    column = 0;
    row_address = &row;
    column_address = &column;
    if (resolve_record_position(actor, row_address, column_address) == 0) {
        if (shared_game_state.hero == actor)
            write_message_line(unavailable_apply_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(actor, QMAJIK_TAG_INTELLIGENCE,
                                       actor->stats->base_stats[
                                           QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]);
    strength = adjusted_stat * 10 + actor->level * 5;
    strength = strength < 10 ? 10 : strength;
    glyph = apply_definitions[action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    definition = action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    actor_row = actor->row;
    destination_row = *row_address;
    actor_column = actor->column;
    destination_column = *column_address;
    *row_address = actor_row;
    *column_address = actor_column;

    if (shared_game_state.hero != actor) {
        if (walk_visible_coordinate_line(row_address, column_address,
                                         destination_row, destination_column,
                                         strength, glyph, 0) == 0)
            return 0;
    }
    else {
        walk_visible_coordinate_line(row_address, column_address,
                                     destination_row, destination_column,
                                     strength, glyph, 0);
    }

    actor_row = *row_address;
    actor_column = *column_address;
    handler_result = 0;
    if (apply_definitions[definition].on_creature_handler != 0) {
        if ((creature_record = apply_actor_groups[
                 apply_map[actor_row][actor_column].creature]) != 0)
            handler_result = apply_handlers[
                apply_definitions[definition].on_creature_handler](
                    creature_record, action);
    }
    if (apply_definitions[definition].on_lying_handler != 0) {
        if ((lying_record = apply_object_groups[
                 apply_map[actor_row][actor_column].floor_list]) != 0)
            handler_result = apply_handlers[
                apply_definitions[definition].on_lying_handler](
                    lying_record, action);
    }
    if (apply_definitions[definition].always_handler != 0)
        handler_result = apply_handlers[
            apply_definitions[definition].always_handler](
                action, actor_row, actor_column);

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 &&
        shared_game_state.hero != actor) {
        actor->stored_moves += pace_after_effects(actor);
        return 1;
    }
    return handler_result;
}
