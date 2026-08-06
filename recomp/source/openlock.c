#include "qapi.h"
#include "gstate.h"
/* Open-a-closed-object action (locks want a held key or picklock)
   recovered from MAJIK.EXE. */

enum open_lock_message_offset {
    OPEN_LOCK_MISSING_CLOSED_MESSAGE_OFFSET = 699,
    OPEN_LOCK_CONCEALED_MESSAGE_OFFSET = 703,
    OPEN_LOCK_LOCKED_MESSAGE_OFFSET = 717,
    OPEN_LOCK_KEY_USED_MESSAGE_OFFSET = 730,
    OPEN_LOCK_SUCCESS_MESSAGE_OFFSET = 759,
    OPEN_LOCK_FAILURE_MESSAGE_OFFSET = 774,
    OPEN_LOCK_PICK_USED_MESSAGE_OFFSET = 794,
    OPEN_LOCK_WRONG_PROFESSION_MESSAGE_OFFSET = 828,
    OPEN_LOCK_PLAYER_PREFIX_OFFSET = 864
};

enum lock_tool_variant {
    LOCK_TOOL_KEY_VARIANT = 0,
    LOCK_TOOL_PICK_VARIANT = 4
};

enum lock_picker_variant {
    LOCK_PICKER_ROGUE = 5,
    LOCK_PICKER_THIEF = 11,
    LOCK_PICKER_MASTER_THIEF = 13,
    LOCK_PICKER_ASSASSIN = 19
};

enum lock_open_rule {
    LOCK_OPEN_RECORD_MAGNITUDE = 1
};

/* One screen cell: glyph plus change/seen flag bits. */
extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define open_lock_kind_tables \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* Keys, picks and digging tools share this tool-kind definition. */
#define open_lock_tool_kind \
    (*(qmajik_item_kind far *) \
        (&item_definition_data + QMAJIK_TOOL_KIND_DATA_OFFSET))
#define open_lock_message_buffer shared_message_buffer


#define open_lock_missing_closed \
    QMAJIK_COMMAND_TEXT(OPEN_LOCK_MISSING_CLOSED_MESSAGE_OFFSET)
#define open_lock_concealed \
    QMAJIK_COMMAND_TEXT(OPEN_LOCK_CONCEALED_MESSAGE_OFFSET)
#define open_lock_locked QMAJIK_COMMAND_TEXT(OPEN_LOCK_LOCKED_MESSAGE_OFFSET)
#define open_lock_key_used \
    QMAJIK_COMMAND_TEXT(OPEN_LOCK_KEY_USED_MESSAGE_OFFSET)
#define open_lock_pick_used \
    QMAJIK_COMMAND_TEXT(OPEN_LOCK_PICK_USED_MESSAGE_OFFSET)
#define open_lock_success \
    QMAJIK_COMMAND_TEXT(OPEN_LOCK_SUCCESS_MESSAGE_OFFSET)
#define open_lock_failure \
    QMAJIK_COMMAND_TEXT(OPEN_LOCK_FAILURE_MESSAGE_OFFSET)
#define open_lock_wrong_profession \
    QMAJIK_COMMAND_TEXT(OPEN_LOCK_WRONG_PROFESSION_MESSAGE_OFFSET)
#define open_lock_player_prefix \
    QMAJIK_COMMAND_TEXT(OPEN_LOCK_PLAYER_PREFIX_OFFSET)

/* Open an adjacent closed object. A concealed object only earns
   "operate what?". A lock wants the tool kind in either hand: variant
   zero is the key and variant four the picklock. Picklocks are restricted
   to the four thief-line actor variants. Agility plus tool level must beat
   a percentage roll. Success removes the lock and changes the closed
   marker to an open-container marker. */
int open_locked_object(qmajik_actor far *actor, qmajik_item far *object)
{
    qmajik_pool_record far *closed_record;
    qmajik_pool_record far *lock_or_companion;
    qmajik_item far *tool;

    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    closed_record = find_record_by_kind(
        object->effects, QMAJIK_EFFECT_CLOSED_CONTAINER);
    if (closed_record == 0) {
        write_message_line(open_lock_missing_closed);
        goto finish;
    }

    lock_or_companion = find_record_by_kind(
        object->effects, QMAJIK_EFFECT_CONCEALED_ITEM);
    if (lock_or_companion != 0) {
        write_message_line(open_lock_concealed);
        goto finish;
    }

    any_effect_handles(object->effects, QMAJIK_TAG_POST_TRIGGER, actor);
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

    lock_or_companion = find_record_by_kind(
        object->effects, QMAJIK_EFFECT_LOCK);
    if (lock_or_companion != 0) {
        write_message_line(open_lock_locked);

        tool = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
        if (tool != 0) {
            if (open_lock_kind_tables[tool->item_class] + tool->kind !=
                    &open_lock_tool_kind ||
                tool->variant != LOCK_TOOL_KEY_VARIANT)
                tool = 0;
        }
        if (tool == 0) {
            tool = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
            if (tool != 0) {
                if (open_lock_kind_tables[tool->item_class] + tool->kind !=
                        &open_lock_tool_kind ||
                    tool->variant != LOCK_TOOL_KEY_VARIANT)
                    tool = 0;
            }
        }
        if (tool != 0) {
            write_message_line(open_lock_key_used);
            goto calculate;
        }

        tool = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
        if (tool != 0) {
            if (open_lock_kind_tables[tool->item_class] + tool->kind !=
                    &open_lock_tool_kind ||
                tool->variant != LOCK_TOOL_PICK_VARIANT)
                tool = 0;
        }
        if (tool == 0) {
            tool = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
            if (tool != 0) {
                if (open_lock_kind_tables[tool->item_class] + tool->kind !=
                        &open_lock_tool_kind ||
                    tool->variant != LOCK_TOOL_PICK_VARIANT)
                    tool = 0;
            }
        }
        if (tool == 0)
            goto finish;

        write_message_line(open_lock_pick_used);

        if (actor->variant == LOCK_PICKER_THIEF ||
            actor->variant == LOCK_PICKER_MASTER_THIEF ||
            actor->variant == LOCK_PICKER_ASSASSIN ||
            actor->variant == LOCK_PICKER_ROGUE) {
calculate:
            if (total_actor_effect(
                    actor, QMAJIK_TAG_DEXTERITY,
                    actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]) +
                    tool->level > random_below(QMAJIK_PERCENT_ROLL_FACES)) {
                play_sound_effect(QMAJIK_SOUND_PULSES_RANDOM);
                write_message_line(open_lock_success);
                detach_and_free_object_run(object, lock_or_companion);
                goto apply;
            }
            play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
            write_message_line(open_lock_failure);
        } else {
            write_message_line(open_lock_wrong_profession);
        }
        goto finish;
    }

apply:
    if (shared_game_state.hero == actor) {
        strcpy(open_lock_message_buffer,
                           open_lock_player_prefix);
        strcat(open_lock_message_buffer,
                             format_item_display_name(object));
        write_message_line(open_lock_message_buffer);
    }
    detach_and_free_object_run(object, closed_record);
    closed_record = prepend_contents_record(
        object, QMAJIK_EFFECT_OPEN_CONTAINER, 0,
        LOCK_OPEN_RECORD_MAGNITUDE, 0, QMAJIK_HANDLER_NONE);
    lock_or_companion = find_record_by_kind(
        object->effects, QMAJIK_EFFECT_DOOR_GUARD);
    if (lock_or_companion != 0)
        detach_and_free_object_run(object, lock_or_companion);
    shared_game_state.screen_cells[object->row][object->column].flags |=
        QMAJIK_TERRAIN_CHANGED;

finish:
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef open_lock_message_buffer
#undef open_lock_tool_kind
#undef open_lock_kind_tables
