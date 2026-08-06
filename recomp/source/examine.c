#include "qapi.h"
#include "items.h"
#include "gstate.h"
#include "menus.h"
/* Map-cell examination command. Recovered from MAJIK.EXE. */

enum examine_rule {
    EXAMINE_CONFUSION_DELAY_ROLL = 15,
    EXAMINE_HUNGER_THRESHOLD = 100,
    EXAMINE_CGA_COLOUR_VIDEO_CLASS = 2,
    EXAMINE_SINGLE_ITEM_COUNT = 1,
    EXAMINE_MENU_PROMPT_SILENT = 1
};

enum examine_floor_glyph {
    EXAMINE_FLOOR_GLYPH_FIRST = 242,
    EXAMINE_FLOOR_GLYPH_SECOND = 243,
    EXAMINE_FLOOR_GLYPH_THIRD = 244,
    EXAMINE_FLOOR_GLYPH_FOURTH = 245
};

enum examine_message_offset {
    EXAMINE_DARKNESS_MESSAGE_OFFSET = 1312,
    EXAMINE_CANNOT_SEE_MESSAGE_OFFSET = 1353,
    EXAMINE_BLIND_MESSAGE_OFFSET = 1387,
    EXAMINE_COLOURS_MESSAGE_OFFSET = 1402,
    EXAMINE_ACTOR_PREFIX_OFFSET = 1445,
    EXAMINE_TAME_PREFIX_OFFSET = 1456,
    EXAMINE_LOOKS_PREFIX_OFFSET = 1462,
    EXAMINE_STUNNED_MESSAGE_OFFSET = 1472,
    EXAMINE_BLINDED_MESSAGE_OFFSET = 1482,
    EXAMINE_PARALYZED_MESSAGE_OFFSET = 1492,
    EXAMINE_CONFUSED_MESSAGE_OFFSET = 1504,
    EXAMINE_LEVITATED_MESSAGE_OFFSET = 1515,
    EXAMINE_ALERT_MESSAGE_OFFSET = 1527,
    EXAMINE_FLYING_MESSAGE_OFFSET = 1534,
    EXAMINE_AFTER_YOU_MESSAGE_OFFSET = 1549,
    EXAMINE_ATTACKING_MESSAGE_OFFSET = 1566,
    EXAMINE_WANDERING_MESSAGE_OFFSET = 1585,
    EXAMINE_TARGET_VISIBLE_MESSAGE_OFFSET = 1601,
    EXAMINE_TARGET_HIDDEN_MESSAGE_OFFSET = 1624,
    EXAMINE_CASTING_MESSAGE_OFFSET = 1649,
    EXAMINE_SLEEPY_MESSAGE_OFFSET = 1663,
    EXAMINE_HOLDING_MESSAGE_OFFSET = 1676,
    EXAMINE_RIGHT_HAND_MESSAGE_OFFSET = 1685,
    EXAMINE_LEFT_HAND_MESSAGE_OFFSET = 1704,
    EXAMINE_HUNGRY_MESSAGE_OFFSET = 1722,
    EXAMINE_ITEMS_KEY_MESSAGE_OFFSET = 1735,
    EXAMINE_ITEMS_PROMPT_OFFSET = 1764,
    EXAMINE_ONE_ITEM_FORMAT_OFFSET = 1787,
    EXAMINE_CLOUD_MESSAGE_OFFSET = 1799,
    EXAMINE_POOL_MESSAGE_OFFSET = 1815,
    EXAMINE_FLOOR_MESSAGE_OFFSET = 1830,
    EXAMINE_WALL_MESSAGE_OFFSET = 1848
};

/* 33-byte variant descriptor (catalog 7): only the flag word at +0x1f
   is read here (0x8000: a closed container ends its listing). */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
extern char far shared_message_buffer[];
#define examine_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define examine_hero shared_game_state.hero
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define special_actor_lists \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + QMAJIK_FAR_POINTER_BYTES))
#define special_field_lists \
    (*(qmajik_item far * far * far *) \
         (&floor_list_table + 2 * QMAJIK_FAR_POINTER_BYTES))
#define definition_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
extern qmajik_menu_entry menu_list_entries[];
extern int menu_list_count;
extern unsigned char far menu_display_data;
#define menu_list_entries \
    ((qmajik_menu_entry far *) \
         (&menu_display_data + QMAJIK_MENU_ENTRY_DATA_OFFSET))
#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
#define examine_display \
    (*(qmajik_display_runtime far *) \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define message_buffer shared_message_buffer


#define examine_darkness \
    QMAJIK_COMMAND_TEXT(EXAMINE_DARKNESS_MESSAGE_OFFSET)
#define examine_cannot_see \
    QMAJIK_COMMAND_TEXT(EXAMINE_CANNOT_SEE_MESSAGE_OFFSET)
#define examine_blind \
    QMAJIK_COMMAND_TEXT(EXAMINE_BLIND_MESSAGE_OFFSET)
#define examine_colors \
    QMAJIK_COMMAND_TEXT(EXAMINE_COLOURS_MESSAGE_OFFSET)
#define examine_actor_prefix \
    QMAJIK_COMMAND_TEXT(EXAMINE_ACTOR_PREFIX_OFFSET)
#define examine_tame \
    QMAJIK_COMMAND_TEXT(EXAMINE_TAME_PREFIX_OFFSET)
#define examine_looks \
    QMAJIK_COMMAND_TEXT(EXAMINE_LOOKS_PREFIX_OFFSET)
#define examine_stunned \
    QMAJIK_COMMAND_TEXT(EXAMINE_STUNNED_MESSAGE_OFFSET)
#define examine_blinded \
    QMAJIK_COMMAND_TEXT(EXAMINE_BLINDED_MESSAGE_OFFSET)
#define examine_paralyzed \
    QMAJIK_COMMAND_TEXT(EXAMINE_PARALYZED_MESSAGE_OFFSET)
#define examine_confused \
    QMAJIK_COMMAND_TEXT(EXAMINE_CONFUSED_MESSAGE_OFFSET)
#define examine_levitated \
    QMAJIK_COMMAND_TEXT(EXAMINE_LEVITATED_MESSAGE_OFFSET)
#define examine_alert \
    QMAJIK_COMMAND_TEXT(EXAMINE_ALERT_MESSAGE_OFFSET)
#define examine_flying \
    QMAJIK_COMMAND_TEXT(EXAMINE_FLYING_MESSAGE_OFFSET)
#define examine_after_you \
    QMAJIK_COMMAND_TEXT(EXAMINE_AFTER_YOU_MESSAGE_OFFSET)
#define examine_attacking \
    QMAJIK_COMMAND_TEXT(EXAMINE_ATTACKING_MESSAGE_OFFSET)
#define examine_wandering \
    QMAJIK_COMMAND_TEXT(EXAMINE_WANDERING_MESSAGE_OFFSET)
#define examine_target_visible \
    QMAJIK_COMMAND_TEXT(EXAMINE_TARGET_VISIBLE_MESSAGE_OFFSET)
#define examine_target_hidden \
    QMAJIK_COMMAND_TEXT(EXAMINE_TARGET_HIDDEN_MESSAGE_OFFSET)
#define examine_casting \
    QMAJIK_COMMAND_TEXT(EXAMINE_CASTING_MESSAGE_OFFSET)
#define examine_sleepy \
    QMAJIK_COMMAND_TEXT(EXAMINE_SLEEPY_MESSAGE_OFFSET)
#define examine_holding \
    QMAJIK_COMMAND_TEXT(EXAMINE_HOLDING_MESSAGE_OFFSET)
#define examine_right_hand \
    QMAJIK_COMMAND_TEXT(EXAMINE_RIGHT_HAND_MESSAGE_OFFSET)
#define examine_left_hand \
    QMAJIK_COMMAND_TEXT(EXAMINE_LEFT_HAND_MESSAGE_OFFSET)
#define examine_hungry \
    QMAJIK_COMMAND_TEXT(EXAMINE_HUNGRY_MESSAGE_OFFSET)
#define examine_items_key \
    QMAJIK_COMMAND_TEXT(EXAMINE_ITEMS_KEY_MESSAGE_OFFSET)
#define examine_items_prompt \
    QMAJIK_COMMAND_TEXT(EXAMINE_ITEMS_PROMPT_OFFSET)
#define examine_one_item \
    QMAJIK_COMMAND_TEXT(EXAMINE_ONE_ITEM_FORMAT_OFFSET)
#define examine_cloud \
    QMAJIK_COMMAND_TEXT(EXAMINE_CLOUD_MESSAGE_OFFSET)
#define examine_pool \
    QMAJIK_COMMAND_TEXT(EXAMINE_POOL_MESSAGE_OFFSET)
#define examine_floor \
    QMAJIK_COMMAND_TEXT(EXAMINE_FLOOR_MESSAGE_OFFSET)
#define examine_wall \
    QMAJIK_COMMAND_TEXT(EXAMINE_WALL_MESSAGE_OFFSET)

/* The 'x' command: examine a picked square. Needs light, a clear line
   of sight and eyesight; a confused examiner just gazes at the pretty
   colors. A creature there (if not hidden, or the examiner sees the
   hidden) is described: tameness, conditions (stunned, paralyzed,
   confused, blind, levitated, or flying), what it hunts, what its hands
   hold, and whether its satiation has fallen below the hunger threshold.
   The square's visible items are then listed (a closed container's
   contents stay unlisted), and failing all else a cloud, pool,
   rubble-floor glyph, or wall glyph is reported. */
int examine_map_cell(qmajik_actor far *actor)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    int target_glyph;               /* assigned, never read - recovered as-is */
    qmajik_actor far *target;
    qmajik_pool_record far *hunger_status;
    qmajik_item far *floor_items_head;
    qmajik_item far *item_cursor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *definition;
    register int examination_value; /* hidden bit, item count, then glyph */
    register int found_condition;

    row_pointer = &row;
    column_pointer = &column;
    if (pick_map_target(actor, row_pointer, column_pointer) == 0)
        goto examination_failed;
    if (noticing_roll(*row_pointer, *column_pointer) <=
        QMAJIK_PERCENT_ROLL_FACES - effective_seeing(actor)) {
        write_message_line(examine_darkness);
        goto examination_failed;
    }
    if (can_see_coordinate(actor, *row_pointer,
                                *column_pointer) == 0) {
        write_message_line(examine_cannot_see);
        goto examination_failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0) {
        write_message_line(examine_blind);
examination_failed:
        return 0;
    }
    if ((actor->state_flags & QMAJIK_CREATURE_CONFUSED) != 0) {
        write_message_line(examine_colors);
        actor->stored_moves += random_below(EXAMINE_CONFUSION_DELAY_ROLL);
        goto examination_succeeded;
    }

    ++actor->stored_moves;
    target = special_actor_lists[
        examine_map[*row_pointer][*column_pointer].creature];
    if (target != 0) {
        if ((examination_value =
                 target->state_flags & QMAJIK_CREATURE_HIDDEN) == 0 ||
            (examination_value &&
             (actor->state_flags & QMAJIK_CREATURE_SEES_HIDDEN) != 0)) {
        strcpy(message_buffer, examine_actor_prefix);
        if (target->leader != 0)
            strcat(message_buffer, examine_tame);
        strcat(message_buffer, describe_related_owner(target));
        write_message_line(message_buffer);
        target_glyph = target->glyph;

        if ((target->state_flags & QMAJIK_CREATURE_HUNTING) != 0) {
            found_condition = 0;
            strcpy(message_buffer, examine_looks);
            if (find_record_by_kind(target->effects,
                                    QMAJIK_EFFECT_STUNNED) != 0) {
                strcat(message_buffer, examine_stunned);
                found_condition = 1;
            }
            if ((target->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0) {
                strcat(message_buffer, examine_blinded);
                found_condition = 1;
            }
            if (find_record_by_kind(target->effects,
                                    QMAJIK_EFFECT_PARALYZED) != 0) {
                strcat(message_buffer, examine_paralyzed);
                found_condition = 1;
            }
            if (find_record_by_kind(target->effects,
                                    QMAJIK_EFFECT_CONFUSION) != 0) {
                strcat(message_buffer, examine_confused);
                found_condition = 1;
            }
            if ((target->modes & QMAJIK_CREATURE_LEVITATED) != 0) {
                strcat(message_buffer, examine_levitated);
                found_condition = 1;
            }
            if (found_condition == 0)
                strcat(message_buffer, examine_alert);
            if ((target->modes & QMAJIK_CREATURE_FLYING) != 0)
                strcat(message_buffer, examine_flying);
            write_message_line(message_buffer);

            if (target->quarry == examine_hero) {
                write_message_line(examine_after_you);
            } else if (target->quarry != 0) {
                strcpy(message_buffer, examine_attacking);
                strcat(message_buffer, describe_related_owner(target->quarry));
                write_message_line(message_buffer);
                blink_visible_target(target);
            } else if (target != examine_hero) {
                write_message_line(examine_wandering);
            }
            if (target->quarry != 0) {
                if (find_visible_actor(target->row, target->column,
                                       target->quarry->row,
                                       target->quarry->column) != 0)
                    write_message_line(examine_target_visible);
                else
                    write_message_line(examine_target_hidden);
            }
        } else if ((target->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
            write_message_line(examine_casting);
        } else {
            write_message_line(examine_sleepy);
        }

        if (target->equipment_slots != 0) {
            if (target->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != 0) {
                strcpy(message_buffer, examine_holding);
                strcat(message_buffer,
                            format_item_display_name(
                                target->equipment_slots[
                                    QMAJIK_RIGHT_HAND_SLOT]));
                strcat(message_buffer, examine_right_hand);
                write_message_line(message_buffer);
            }
            if (target->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != 0 &&
                target->equipment_slots[QMAJIK_LEFT_HAND_SLOT] !=
                    target->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]) {
                strcpy(message_buffer, examine_holding);
                strcat(message_buffer,
                            format_item_display_name(
                                target->equipment_slots[
                                    QMAJIK_LEFT_HAND_SLOT]));
                strcat(message_buffer, examine_left_hand);
                write_message_line(message_buffer);
            }
        }
        if ((hunger_status = find_record_by_kind(
                 target->effects, QMAJIK_EFFECT_HUNGER)) != 0 &&
            hunger_status->magnitude < EXAMINE_HUNGER_THRESHOLD)
            write_message_line(examine_hungry);
        }
    }

    floor_items_head = special_object_lists[
        examine_map[*row_pointer][*column_pointer].floor_list];
    clear_screen_entries();
    examination_value = 0;
    item_cursor = floor_items_head;
    goto continue_item_scan;

scan_visible_item:
    definition = &definition_groups[item_cursor->item_class][item_cursor->kind];
    descriptor = &definition->variants[item_cursor->variant];
    if (find_record_by_kind(item_cursor->effects,
                            QMAJIK_EFFECT_CONCEALED_ITEM) != 0) {
        if ((descriptor->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0) {
            while (item_cursor != 0) {
                if (item_cursor->next != 0 &&
                    (item_cursor->next->flags & QMAJIK_ITEM_IN_PILE) == 0)
                    break;
                while (item_cursor != 0 &&
                       (item_cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
                    item_cursor = item_cursor->next;
                if (item_cursor != 0)
                    item_cursor = item_cursor->next;
            }
        }
        while (item_cursor != 0 &&
               (item_cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
            item_cursor = item_cursor->next;
    } else {
        add_text_list_entry(item_cursor, 0);
        ++examination_value;
        definition = &definition_groups[item_cursor->item_class]
                                       [item_cursor->kind];
        descriptor = &definition->variants[item_cursor->variant];
        if ((descriptor->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0 &&
            find_record_by_kind(item_cursor->effects,
                                QMAJIK_EFFECT_CLOSED_CONTAINER) != 0) {
            while (item_cursor != 0) {
                if (item_cursor->next != 0 &&
                    (item_cursor->next->flags & QMAJIK_ITEM_IN_PILE) == 0)
                    break;
                while (item_cursor != 0 &&
                       (item_cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
                    item_cursor = item_cursor->next;
                if (item_cursor != 0)
                    item_cursor = item_cursor->next;
            }
        }
        while (item_cursor != 0 &&
               (item_cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
            item_cursor = item_cursor->next;
    }
    if (item_cursor != 0)
        item_cursor = item_cursor->next;

continue_item_scan:
    if (item_cursor != 0)
        goto scan_visible_item;

    if (target != 0 && menu_list_count != 0 &&
        examine_display.video_class == EXAMINE_CGA_COLOUR_VIDEO_CLASS) {
        write_message_line(examine_items_key);
        read_and_echo_key();
    }
    if (menu_list_count > EXAMINE_SINGLE_ITEM_COUNT) {
        floor_items_head = select_menu_list_record(
            examine_items_prompt, EXAMINE_MENU_PROMPT_SILENT);
        goto examination_succeeded;
    }
    if (menu_list_count == EXAMINE_SINGLE_ITEM_COUNT) {
        sprintf(message_buffer, examine_one_item,
                       format_item_display_name(
                           menu_list_entries[0].target.record));
        write_message_line(message_buffer);
        goto examination_succeeded;
    }
    if (find_record_by_kind(
            special_field_lists[
                examine_map[*row_pointer][*column_pointer].record_list],
            QMAJIK_EFFECT_CLOUD) != 0) {
        write_message_line(examine_cloud);
        goto examination_succeeded;
    }
    if (find_record_by_kind(
            special_field_lists[
                examine_map[*row_pointer][*column_pointer].record_list],
            QMAJIK_EFFECT_MAP_FIELD) != 0) {
        write_message_line(examine_pool);
        goto examination_succeeded;
    }
    examination_value = map_cell_glyph(*row_pointer, *column_pointer);
    if ((examination_value &= QMAJIK_LOW_BYTE_MASK) == QMAJIK_RUBBLE_GLYPH ||
        examination_value == EXAMINE_FLOOR_GLYPH_FIRST ||
        examination_value == EXAMINE_FLOOR_GLYPH_SECOND ||
        examination_value == EXAMINE_FLOOR_GLYPH_THIRD ||
        examination_value == EXAMINE_FLOOR_GLYPH_FOURTH)
        write_message_line(examine_floor);
    else if (examination_value == QMAJIK_WALL_GLYPH)
        write_message_line(examine_wall);

examination_succeeded:
    return 1;
}

#undef menu_list_entries
#undef examine_display
#undef menu_list_count
#undef message_buffer
#undef definition_groups
#undef special_field_lists
#undef special_actor_lists
#undef special_object_lists
#undef examine_hero
#undef examine_map
