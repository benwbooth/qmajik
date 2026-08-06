#include "qapi.h"
#include "gstate.h"
#include "menus.h"
/* Food-consumption command. Recovered from MAJIK.EXE. */
/* Uppercase-E eat action recovered from MAJIK.EXE. */

enum eat_message_offset {
    EAT_MESSAGE_PREFIX_OFFSET = 895,
    EAT_NO_HANDS_MESSAGE_OFFSET = 907
};

extern char far shared_message_buffer[];
#define current_actor_record shared_game_state
extern char far *action_blocked_message;
extern unsigned char far menu_display_data;
#define action_blocked_message QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)
#define message_buffer shared_message_buffer

#define eat_prefix QMAJIK_COMMAND_TEXT(EAT_MESSAGE_PREFIX_OFFSET)
#define eat_no_hands QMAJIK_COMMAND_TEXT(EAT_NO_HANDS_MESSAGE_OFFSET)

/* The 'E' command: eat something edible (descriptor-category mask
   0x4000) from the hands or pack. A stack decrements its quantity
   record (kind 10); a single item leaves the hand or pack and its
   whole chain is released. Either way the item's QMAJIK_TAG_ITEM_USE and 0x41c
   handlers run and one move is charged. */
int eat_item(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_pool_record far *record;

    if (current_actor_record.hero == actor &&
        (actor->modes & QMAJIK_CREATURE_ACTION_BLOCKED) != 0) {
        write_message_line(action_blocked_message);
    } else if (actor->equipment_slots != 0) {
        clear_screen_entries();
        item = notify_matching_items(actor, QMAJIK_CATEGORY_EDIBLE, 0);
        if (item != 0) {
            record = find_record_by_kind(item->effects,
                                         QMAJIK_EFFECT_QUANTITY);
            if (record == 0 || record->magnitude == 1) {
                if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item) {
                    unlink_actor_node(actor, item);
                    item->row = actor->row;
                    item->column = actor->column;
                }
                if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
                    actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
                if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
                any_effect_handles(item->effects, QMAJIK_TAG_ITEM_USE, item);
                any_effect_handles(item->effects, QMAJIK_TAG_ITEM_SHATTER, item);
                strcpy(message_buffer, eat_prefix);
                strcat(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
                release_item_chain(item);
            } else {
                --record->magnitude;
                any_effect_handles(item->effects, QMAJIK_TAG_ITEM_USE, item);
                any_effect_handles(item->effects, QMAJIK_TAG_ITEM_SHATTER, item);
                strcpy(message_buffer, eat_prefix);
                strcat(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
            }
            actor->stored_moves += pace_after_effects(actor);
            return 1;
        }
    } else {
        write_message_line(eat_no_hands);
    }
    return 0;
}

#undef action_blocked_message
#undef message_buffer
#undef current_actor_record
