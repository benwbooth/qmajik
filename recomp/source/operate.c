#include "qapi.h"
#include "gstate.h"
/* Adjacent-object operation command. Recovered from MAJIK.EXE. */
/* Lowercase-O open/close-adjacent-object action recovered from MAJIK.EXE. */

enum operate_message_offset {
    OPERATE_QUESTION_OFFSET = 204,
    OPERATE_FLYING_MESSAGE_OFFSET = 520,
    OPERATE_MONSTER_MESSAGE_OFFSET = 555,
    OPERATE_BOUNDS_MESSAGE_OFFSET = 582,
    OPERATE_NOTHING_CHOSEN_MESSAGE_OFFSET = 596,
    OPERATE_CLOSE_PREFIX_OFFSET = 611,
    OPERATE_BAD_KEY_MESSAGE_OFFSET = 621,
    OPERATE_OPEN_PREFIX_OFFSET = 641,
    OPERATE_NOTHING_MESSAGE_OFFSET = 650
};

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define operate_column_delta ((int far *)(&movement_and_startup_data - 20))
#define operate_row_delta ((int far *)(&movement_and_startup_data))
#define operate_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define glyph_actor_lists \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + 4U))
#define message_buffer shared_message_buffer


#define operate_flying QMAJIK_COMMAND_TEXT(OPERATE_FLYING_MESSAGE_OFFSET)
#define operate_monster QMAJIK_COMMAND_TEXT(OPERATE_MONSTER_MESSAGE_OFFSET)
#define operate_bounds QMAJIK_COMMAND_TEXT(OPERATE_BOUNDS_MESSAGE_OFFSET)
#define operate_nothing_chosen \
    QMAJIK_COMMAND_TEXT(OPERATE_NOTHING_CHOSEN_MESSAGE_OFFSET)
#define operate_close QMAJIK_COMMAND_TEXT(OPERATE_CLOSE_PREFIX_OFFSET)
#define operate_bad_key QMAJIK_COMMAND_TEXT(OPERATE_BAD_KEY_MESSAGE_OFFSET)
#define operate_question QMAJIK_COMMAND_TEXT(OPERATE_QUESTION_OFFSET)
#define operate_open QMAJIK_COMMAND_TEXT(OPERATE_OPEN_PREFIX_OFFSET)
#define operate_nothing QMAJIK_COMMAND_TEXT(OPERATE_NOTHING_MESSAGE_OFFSET)

/* The 'o' command: pick a direction, then walk the items on the chosen
   square offering to close whatever stands open (kind 0x53) or open
   whatever stands closed (kind 0x54); hidden items (kind 0x55) are
   passed over. With a single candidate no confirmation is asked. */
int operate_adjacent_object(qmajik_actor far *actor)
{
    int target_row;
    int target_column;
    qmajik_item far *item;
    register int key;               /* the direction, then the y/n answer */
    register int single_item;

    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(operate_flying);
        goto failed;
    }

    single_item = 0;
    key = choose_actor_direction(actor);
    if (key == 0)
        goto failed;

    target_row = actor->row + operate_row_delta[key];
    target_column = actor->column +
                    operate_column_delta[key];

    if (glyph_actor_lists[
            operate_map[target_row][target_column].creature] != 0) {
        write_message_line(operate_monster);
        actor->stored_moves += pace_after_effects(actor);
        goto succeeded;
    }
    if (position_in_bounds(target_row, target_column) != 0) {
        item = special_object_lists[
            operate_map[target_row][target_column].floor_list];
        if (item == 0) {
            write_message_line(operate_nothing_chosen);
            goto failed;
        }
    } else {
        write_message_line(operate_bounds);
        goto failed;
    }
    if (item->next == 0)
        single_item = 1;
    goto item_condition;

item_loop:
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_CONCEALED_ITEM) != 0)
        goto next_item;
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_CONTAINER) != 0) {
        if (single_item == 0) {
            strcpy(message_buffer, operate_close);
            strcat(message_buffer, format_item_display_name(item));
            strcat(message_buffer, operate_question);
            write_message_line(message_buffer);
            while ((key = getch()) != 'y' && key != 'n')
                write_message_line(operate_bad_key);
        }
        if (key == 'y' || single_item != 0) {
            close_special_object(actor, item);
            goto succeeded;
        }
        goto next_item;
    }

    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_CLOSED_CONTAINER) == 0)
        goto next_item;
    if (single_item == 0) {
        strcpy(message_buffer, operate_open);
        strcat(message_buffer, format_item_display_name(item));
        strcat(message_buffer, operate_question);
        write_message_line(message_buffer);
        while ((key = getch()) != 'y' && key != 'n')
            write_message_line(operate_bad_key);
    }
    if (key == 'y' || single_item != 0) {
        open_locked_object(actor, item);
        goto succeeded;
    } else
        goto next_item;

succeeded:
    return 1;

next_item:
    item = item->next;
item_condition:
    if (item != 0)
        goto item_loop;
    write_message_line(operate_nothing);
failed:
    return 0;
}

#undef message_buffer
#undef glyph_actor_lists
#undef special_object_lists
#undef operate_map
#undef operate_row_delta
#undef operate_column_delta
