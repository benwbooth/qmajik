#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Definition-driven actor-effect application recovered from MAJIK.EXE. */

enum definition_event_kind {
    DEFINITION_COUNTDOWN_EVENT = 174,
    DEFINITION_REMOVAL_EVENT = 142
};

extern unsigned char master_variant_table_end;
#define apply_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - \
                                      QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#ifndef apply_message_buffer
extern char far shared_message_buffer[];
#define apply_message_buffer shared_message_buffer
#endif

#ifndef apply_observer_prefix
char apply_observer_prefix[] = "the ";
#endif
char apply_player_prefix[] = "you are ";
char apply_observer_suffix[] = " is ";

/* Apply an effect definition to a creature: stack the amount onto an
   existing record of the same kind, or create a fresh one (with a
   kind-0x49 companion carrying the definition index) — flag-style
   definitions (0x4000/0x8000) set state or mode bits instead of a
   magnitude.  Unless suppressed (bit 8), an expiry event is scheduled
   at duration_scale * amount ticks (0xae repeats, 0x8e removes), and
   the condition text is reported to whoever can see it. */
int apply_definition_effect(qmajik_actor far *actor,
                            qmajik_pool_record far *source)
{
    qmajik_actor far *cursor;
    qmajik_pool_record far *record;
    qmajik_pool_record far *secondary;
    int record_strength;
    int tag_value;
    register unsigned int definition;
    register int amount;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0 || source->flags == QMAJIK_RECORD_FREED)
        return 1;

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    record = 0;

    if ((apply_definitions[definition].flags &
         QMAJIK_DEFINITION_UNIQUE) != 0) {
        record = find_record_by_kind(
            actor->effects, apply_definitions[definition].effect_kind);
        if (record != 0)
            return 0;
    }

    if ((apply_definitions[definition].flags &
         QMAJIK_DEFINITION_INVALIDATES_ACTORS) != 0) {
        cursor = shared_game_state.creature_list;
        while (cursor != 0) {
            shared_game_state.screen_cells[cursor->row][cursor->column]
                .flags |= QMAJIK_TERRAIN_CHANGED;
            cursor = cursor->next;
        }
    }

    if ((apply_definitions[definition].flags &
         QMAJIK_DEFINITION_STACKS_AMOUNT) != 0)
        record = find_record_by_kind(
            actor->effects, apply_definitions[definition].effect_kind);

    amount = source->magnitude;
    amount = (apply_definitions[definition].flags &
              QMAJIK_DEFINITION_REDUCES_AMOUNT) != 0
                 ? amount / QMAJIK_DEFINITION_REDUCTION_DIVISOR +
                       QMAJIK_DEFINITION_REDUCTION_BASE
                 : amount;
    amount = (apply_definitions[definition].flags &
              QMAJIK_DEFINITION_QUADRUPLES_AMOUNT) != 0
                 ? amount * QMAJIK_DEFINITION_QUADRUPLE_MULTIPLIER
                 : amount;
    amount = (apply_definitions[definition].flags &
              QMAJIK_DEFINITION_NEGATES_AMOUNT) != 0
                 ? amount * -1
                 : amount;

    if (record != 0) {
        record->magnitude += amount;
    } else {
        if ((apply_definitions[definition].flags &
             QMAJIK_DEFINITION_MODIFIES_STATE) != 0) {
            actor->state_flags |= apply_definitions[definition].clear_mask;
            tag_value = 0;
        } else if ((apply_definitions[definition].flags & QMAJIK_DEFINITION_MODIFIES_MODES) != 0) {
            actor->modes |= apply_definitions[definition].clear_mask;
            tag_value = 0;
        } else {
            tag_value = apply_definitions[definition].clear_mask;
        }

        record_strength =
            (apply_definitions[definition].flags &
             QMAJIK_DEFINITION_ZEROES_STRENGTH) == 0
                ? apply_definitions[definition].strength
                : 0;

        record = prepend_effect_record(
            actor, apply_definitions[definition].effect_kind,
            record_strength, amount, tag_value,
            QMAJIK_ACTION_CREATED_RECORD_HANDLER(
                &apply_definitions[definition]));
        secondary = make_record(
            QMAJIK_EFFECT_TIMED_HERO_MARKER, 0, definition, 0, 0);
        insert_node_after(record, secondary);
        record->flags |= QMAJIK_RECORD_RUN_CONTINUES;
    }

    if ((source->flags & QMAJIK_RECORD_SUPPRESSES_EVENT) == 0 &&
        (apply_definitions[definition].flags &
         QMAJIK_DEFINITION_SUPPRESSES_EVENT) == 0) {
        if ((apply_definitions[definition].flags &
             QMAJIK_DEFINITION_STACKS_AMOUNT) != 0) {
            create_event_record(
                0, actor, (void far *)0, record,
                QMAJIK_ACTION_DURATION_SCALE(
                    &apply_definitions[definition]) *
                    source->magnitude,
                DEFINITION_COUNTDOWN_EVENT, amount);
        } else {
            create_event_record(
                0, actor, (void far *)0, record,
                QMAJIK_ACTION_DURATION_SCALE(
                    &apply_definitions[definition]) *
                    source->magnitude,
                DEFINITION_REMOVAL_EVENT, 0);
        }
    }

    if (shared_game_state.hero == actor) {
        if (apply_definitions[definition].gone_text != 0) {
            strcpy(apply_message_buffer, apply_player_prefix);
            strcat(apply_message_buffer,
                   apply_definitions[definition].gone_text);
            write_message_line(apply_message_buffer);
        }
    } else if (apply_definitions[definition].gone_text != 0 &&
               find_visible_actor(
                   shared_game_state.hero->row,
                   shared_game_state.hero->column,
                   actor->row, actor->column) != 0) {
        strcpy(apply_message_buffer, apply_observer_prefix);
        strcat(apply_message_buffer, describe_related_owner(actor));
        strcat(apply_message_buffer, apply_observer_suffix);
        strcat(apply_message_buffer,
               apply_definitions[definition].gone_text);
        write_message_line(apply_message_buffer);
    }
    return 0;
}

#undef apply_definitions
