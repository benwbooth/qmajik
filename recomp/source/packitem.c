#include "qapi.h"
#include "actors.h"
/* Move a held item into the pack. Recovered from MAJIK.EXE. */

#ifndef __clang__
extern void far *select_held_item_by_category();
#endif
#ifndef __clang__
extern int run_tag_items();
#endif
#ifndef __clang__
extern int insert_inventory_chain();
#endif
#ifndef __clang__
extern char far *format_item_display_name();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer

#ifdef QMAJIK_NATIVE_DATA_MENU
#define pack_article ((char near *)&menu_display_data + 4750)
#define pack_no_hands ((char near *)&menu_display_data + 6049)
#define pack_remove_prefix ((char near *)&menu_display_data + 6097)
#define pack_remove_suffix ((char near *)&menu_display_data + 6119)
#define pack_suffix (*(char far * near *)((unsigned char near *)&menu_display_data + 12))
#define pack_nothing (*(char far * near *)((unsigned char near *)&menu_display_data + 16))
#else
static char pack_article[] = "the";
static char pack_suffix_text[] = " goes in the pack.";
static char pack_nothing_text[] = "Nothing chosen.";
static char pack_no_hands[] =
    "having no hands, you can't put items in a pack!";
static char pack_remove_prefix[] = "You must take off the";
static char pack_remove_suffix[] = " first";
static char far *pack_suffix = pack_suffix_text;
static char far *pack_nothing = pack_nothing_text;
#endif

/* P command: move an item held in a hand into the pack. A strapped item
   filling the left-hand and shield-arm slots must be taken off instead;
   QMAJIK_TAG_FASTENED_ITEM lets its chain veto leaving the hand. */
int stow_held_item(qmajik_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far * far *equipment_slots;

    if (actor->equipment_slots == 0) {
        write_message_line(pack_no_hands);
        return 0;
    }

    selected = select_held_item_by_category(actor, 0);
    if (selected == 0) {
        write_message_line(pack_nothing);
        return 0;
    }

    equipment_slots = actor->equipment_slots;
    if (equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected &&
        equipment_slots[QMAJIK_SHIELD_ARM_SLOT] == selected) {
        strcpy(message_buffer, pack_remove_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, pack_remove_suffix);
        write_message_line(message_buffer);
        return 0;
    }

    if (equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected) {
        if (run_tag_items(equipment_slots[QMAJIK_RIGHT_HAND_SLOT],
                          QMAJIK_TAG_FASTENED_ITEM) != 0)
            return 1;
        insert_inventory_chain(actor, selected);
        equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
        if (equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected)
            equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
    }

    if (equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected) {
        if (run_tag_items(equipment_slots[QMAJIK_LEFT_HAND_SLOT],
                          QMAJIK_TAG_FASTENED_ITEM) != 0)
            return 1;
        insert_inventory_chain(actor, selected);
        equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
    }

    strcpy(message_buffer, pack_article);
    strcat(message_buffer, format_item_display_name(selected));
    strcat(message_buffer, pack_suffix);
    write_message_line(message_buffer);
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef message_buffer
