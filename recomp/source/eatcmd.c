#include "gstate.h"
#include "menus.h"
/* Food-consumption command. Recovered from MAJIK.EXE. */
/* Uppercase-E eat action recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
#define current_actor_record shared_game_state
extern char far *action_blocked_message;
extern unsigned char far menu_display_data;
#define action_blocked_message QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)
#define message_buffer shared_message_buffer
extern int clear_screen_entries(void);
extern qmajik_item far *notify_matching_items(
    qmajik_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_kind(void far *records, int kind);
#endif
extern int unlink_actor_node(void far *actor, void far *item);
extern int any_effect_handles(void far *records, int kind, void far *owner);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *format_item_display_name(void far *item);
#endif
extern int write_message_line(char far *message);
extern int release_item_chain(qmajik_item far *item);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int pace_after_effects(void far *actor);
#endif

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define eat_prefix ((char near *)&command_message_data + 895)
#define eat_no_hands ((char near *)&command_message_data + 907)
#else
static char eat_prefix[] = "you eat the";
static char eat_no_hands[] = "you have no hands!";
#endif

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
