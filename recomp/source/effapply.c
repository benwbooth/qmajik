#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Definition-driven actor effect removal recovered from MAJIK.EXE. */

extern unsigned char floor_list_table;
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
#define effect_actor_groups \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))
#define effect_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - \
                                      QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#ifndef __clang__
extern int effect_random(int limit);
#endif

#ifndef effect_no_longer
char effect_no_longer[] = "you are no longer as ";
#endif
#ifndef effect_message_buffer
char effect_message_buffer[536];
#endif

/* Unwind an applied definition from the creature standing on the
   source's square: countdown definitions (flag 2) pay the amount off
   and report the fading condition; exact-match effects are removed
   along with their flagged group.  Once no record of the kind remains,
   flag 0x4000 definitions repair the state byte and flag 0x8000 ones
   the mode byte through the actor flag mask. */
int apply_actor_effect(qmajik_item far *source,
                       qmajik_pool_record far *action)
{
    qmajik_pool_record far *effect;
    qmajik_actor far *actor;
    qmajik_actor far *cursor;
    register unsigned int definition;
    register int amount;

    if (action->flags == QMAJIK_RECORD_FREED)
        return 1;

    actor = effect_actor_groups[
        shared_game_state.grid[source->row][source->column].creature];
    if (actor == 0)
        return 1;
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

    definition = action->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    amount = action->magnitude;
    amount = (effect_definitions[definition].flags &
              QMAJIK_DEFINITION_REDUCES_AMOUNT) != 0
                 ? amount / QMAJIK_DEFINITION_REDUCTION_DIVISOR +
                       QMAJIK_DEFINITION_REDUCTION_BASE
                 : amount;
    amount = (effect_definitions[definition].flags &
              QMAJIK_DEFINITION_QUADRUPLES_AMOUNT) != 0
                 ? amount << QMAJIK_DEFINITION_QUADRUPLE_SHIFT
                 : amount;
    amount = (effect_definitions[definition].flags &
              QMAJIK_DEFINITION_NEGATES_AMOUNT) != 0
                 ? amount * -1
                 : amount;

    if ((effect_definitions[definition].flags &
         QMAJIK_DEFINITION_INVALIDATES_ACTORS) != 0) {
        cursor = shared_game_state.creature_list;
        while (cursor != 0) {
            shared_game_state.screen_cells[cursor->row][cursor->column]
                .flags |= QMAJIK_TERRAIN_CHANGED;
            cursor = cursor->next;
        }
    }
    if ((effect_definitions[definition].flags &
         QMAJIK_DEFINITION_INVALIDATES_TERRAIN) != 0)
        mark_terrain_grid();

    effect = find_record_by_kind(
        actor->effects, effect_definitions[definition].effect_kind);
    while (effect != 0) {
        if ((effect_definitions[definition].flags &
             QMAJIK_DEFINITION_STACKS_AMOUNT) != 0) {
            effect->magnitude -= amount;
            if (effect->magnitude == 0)
                goto remove_effect;
            if (shared_game_state.hero == actor) {
                strcpy(shared_message_buffer, effect_no_longer);
                strcat(shared_message_buffer,
                       effect_definitions[definition].gone_text);
                write_message_line(shared_message_buffer);
            }
            goto repair_actor_flags;
        }

        if (effect->magnitude == amount) {
            while (effect->previous != 0 &&
                   (effect->previous->flags &
                    QMAJIK_RECORD_RUN_CONTINUES) != 0)
                effect = effect->previous;
remove_effect:
            detach_and_free_effect(actor, effect);
            goto repair_actor_flags;
        }
        effect = find_record_by_kind(
            effect->next, effect_definitions[definition].effect_kind);
    }
    return 0;

repair_actor_flags:
    if ((effect_definitions[definition].flags &
         QMAJIK_DEFINITION_MODIFIES_STATE) != 0 &&
        find_record_by_kind(
            actor->effects,
            effect_definitions[definition].effect_kind) == 0)
        actor->state_flags &=
            ~(unsigned char)effect_definitions[definition].clear_mask;

    if ((effect_definitions[definition].flags & QMAJIK_DEFINITION_MODIFIES_MODES) != 0 &&
        find_record_by_kind(
            actor->effects,
            effect_definitions[definition].effect_kind) == 0)
        actor->modes &=
            ~(unsigned char)effect_definitions[definition].clear_mask;
    return 0;
}


#undef effect_definitions
#undef effect_actor_groups
