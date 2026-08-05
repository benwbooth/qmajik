#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Actor touch-action setup recovered from MAJIK.EXE. */

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the travelling glyph is read here. */
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define target_kinds ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#else
qmajik_action_definition target_kinds[1];
#endif
#ifndef __clang__
extern int resolve_record_position();
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int trace_grid_effect();
#endif

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#define aborted_message ((char near *)9713)
#else
char aborted_message[] = "aborted";
#endif

/* Begin a touch action: resolve the target square, then trace the grid
   effect from the actor's square toward it with strength 10 * effect-
   adjusted stat + 5 * level (at least 10), drawing the variant's glyph
   and ignoring blocking terrain.  A non-hero actor that is still there
   banks the action's cost and reports 1. */
int begin_actor_touch(qmajik_actor far *actor,
                      qmajik_effect_record far *target)
{
    unsigned destination_column;
    unsigned actor_row;
    unsigned actor_column;
    unsigned far *row_pointer;
    unsigned far *column_pointer;
    int adjusted_stat;
    unsigned position[2];
    unsigned char glyph;
    int trace_result;
    register int strength;
    register unsigned destination_row;

    position[0] = 0;
    position[1] = 0;
    row_pointer = &position[0];
    column_pointer = &position[1];
    if (resolve_record_position(actor, row_pointer, column_pointer) == 0) {
        if (shared_game_state.hero == actor)
            write_message_line(aborted_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(actor, QMAJIK_TAG_INTELLIGENCE,
        actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]);
    strength = adjusted_stat * QMAJIK_TOUCH_STAT_MULTIPLIER +
               (unsigned)actor->level * QMAJIK_TOUCH_LEVEL_MULTIPLIER;
    strength = strength < QMAJIK_TOUCH_MINIMUM_STRENGTH
                   ? QMAJIK_TOUCH_MINIMUM_STRENGTH : strength;

    glyph = target_kinds[target->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].glyph;
    actor_row = actor->row;
    destination_row = *row_pointer;
    actor_column = actor->column;
    destination_column = *column_pointer;
    *row_pointer = actor_row;
    *column_pointer = actor_column;
    trace_result = trace_grid_effect(target, row_pointer, column_pointer,
                               destination_row, destination_column, strength,
                               glyph, QMAJIK_TRACE_IGNORES_TERRAIN);

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 &&
        shared_game_state.hero != actor) {
        actor->stored_moves += pace_after_effects(actor);
        return 1;
    }
    return trace_result;
}
