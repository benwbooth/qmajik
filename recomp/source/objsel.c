#include "qapi.h"
#include "actors.h"
#include "menus.h"
/* Applicable carried-object selector recovered from MAJIK.EXE. */

extern int menu_list_count;
extern char far *right_hand_name;
extern char far *left_hand_name;
extern unsigned char far menu_display_data;
#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
#define right_hand_name \
    (*(char far * far *) \
         (&menu_display_data + QMAJIK_MENU_RIGHT_HAND_LABEL_OFFSET))
#define left_hand_name \
    (*(char far * far *) \
         (&menu_display_data + QMAJIK_MENU_LEFT_HAND_LABEL_OFFSET))
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern void far *pick_menu_object(char far *prompt);
#endif

#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define no_applicable_objects ((char near *)&item_command_data + 42)
#define applicable_object_prompt ((char near *)&item_command_data + 64)
#else
static char no_applicable_objects[] = "no applicable objects";
static char applicable_object_prompt[] = "Which one: ";
#endif

/* List what the actor could apply -- the wielded items first, then
   every pack item not buried in a pile -- and put the choice to the
   menu ("Which one: "). A single candidate is returned without asking;
   none at all reports "no applicable objects". The kind argument is
   never read. */
qmajik_item far *select_applicable_object(
    qmajik_actor far *actor, int selection_kind)
{
    qmajik_item far *item;
    qmajik_item far *choice;

    clear_screen_entries();
    if (actor->equipment_slots != 0) {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != 0) {
            add_text_list_entry(
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT],
                right_hand_name);
            choice = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != 0 &&
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] !=
                actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT] &&
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] !=
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]) {
            add_text_list_entry(
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT],
                left_hand_name);
            choice = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
        }
    }

    if (actor->inventory != 0) {
        item = actor->inventory;
        while (item != 0) {
            if ((item->flags & QMAJIK_ITEM_IN_PILE) == 0)
                add_text_list_entry(item, 0);
            choice = item;
            /* Step past items fastened onto this one. */
            while (item->next != 0 &&
                   (item->flags & QMAJIK_ITEM_CHAINED) != 0)
                item = item->next;
            if (item != 0)
                item = item->next;
        }
    }

    if (menu_list_count == 0) {
        write_message_line(no_applicable_objects);
        return 0;
    }
    if (menu_list_count == 1)
        return choice;
    item = pick_menu_object(applicable_object_prompt);
    return item;
}

#undef menu_list_count
#undef right_hand_name
#undef left_hand_name
