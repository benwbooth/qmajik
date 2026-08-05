#include "qapi.h"
#include "items.h"
#include "gstate.h"
#include "menus.h"
/* Equipment-removal command. Recovered from MAJIK.EXE. */
/* Uppercase-T take-off-equipment action recovered from MAJIK.EXE. */

/* 33-byte variant descriptor (catalog 7); flag 0x4000 at +0x1f marks an
   item that fastens onto a worn one instead of filling a slot. */
/* Eleven-byte kind entry from a class table (catalog 7). */

extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define message_buffer shared_message_buffer
#ifndef QMAJIK_NATIVE_DATA_MENU
extern unsigned char menu_display_data;
#endif
#define menu_list_count QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)
#define action_blocked_message \
    QMAJIK_MENU_ACTION_BLOCKED_NEAR(menu_display_data)
#define action_nothing_selected_message \
    QMAJIK_MENU_NOTHING_SELECTED_NEAR(menu_display_data)
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int draw_actor_inventory();
#endif
#ifndef __clang__
extern void far *select_menu_list_record();
#endif
#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int show_cursed_item_message(int item_context,
                                    int removal_mode);
#endif
#ifndef __clang__
extern int run_tag_items();
#endif
#ifndef __clang__
extern int any_effect_handles();
#endif
#ifndef __clang__
extern int insert_inventory_chain();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern char far *format_item_display_name();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define takeoff_prompt ((char near *)&menu_display_data + 5951)
#define takeoff_hands_first ((char near *)&menu_display_data + 5966)
#define takeoff_prefix ((char near *)&menu_display_data + 6004)
#else
static char takeoff_prompt[] = "Take off what?";
static char takeoff_hands_first[] =
    "(P)ut things in your hand in the pack";
static char takeoff_prefix[] = "You take off the";
#endif

/* T command: take a worn item off and put it in the pack. Items merely
   held in a hand are refused (P handles those); a kind-0x80 effect on the
   run is a welded curse; fastened items (descriptor flag 0x4000) unlink
   from their host chain, others clear every slot they fill. Tag 0x3ea
   asks permission, 0x3f0 runs the arrival back in the pack. */
int take_off_item(qmajik_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far * far *equipment_cursor;
    qmajik_item far *chain_cursor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int index;

    if (actor == shared_game_state.hero &&
        (actor->modes & QMAJIK_CREATURE_ACTION_BLOCKED) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }

    clear_screen_entries();
    draw_actor_inventory(actor, QMAJIK_ITEM_LOCATION_MASK);
    selected = select_menu_list_record(takeoff_prompt, 1);
    if (menu_list_count == 0)
        goto failed;
    if (selected == 0) {
        write_message_line(action_nothing_selected_message);
        goto failed;
    }
    /* Held in the right hand, or in the left hand without being strapped
       to the shield arm: not worn, so not for this command. */
    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected ||
        (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected &&
         actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT] != selected)) {
        write_message_line(takeoff_hands_first);
        goto failed;
    }
    goto selected_item;

failed:
    return 0;

selected_item:
    kind_entry = &definition_groups[selected->item_class][selected->kind];
    descriptor = &kind_entry->variants[selected->variant];
    chain_cursor = selected;
    chain_cursor->row = actor->row;
    chain_cursor->column = actor->column;
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_FASTENS_TO_ITEM) == 0) {
        while (chain_cursor != 0) {
            chain_cursor->row = actor->row;
            chain_cursor->column = actor->column;
            if (find_record_by_kind(chain_cursor->effects,
                                    QMAJIK_EFFECT_CURSED_ITEM) != 0) {
                show_cursed_item_message(0, 0);
                goto finished;
            }
            if ((chain_cursor->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                chain_cursor = chain_cursor->next;
            else
                chain_cursor = 0;
        }
        if (run_tag_items(selected, QMAJIK_TAG_ON_TAKE_OFF) != 0)
            goto finished;
    }

    equipment_cursor = actor->equipment_slots;
    kind_entry = &definition_groups[selected->item_class][selected->kind];
    descriptor = &kind_entry->variants[selected->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_FASTENS_TO_ITEM) != 0) {
        if (any_effect_handles(selected->effects, QMAJIK_TAG_ON_TAKE_OFF,
                               selected) != 0)
            goto finished;
        if ((selected->flags & QMAJIK_RECORD_RUN_CONTINUES) == 0)
            selected->previous->flags &= QMAJIK_CLEAR_WORD_BIT_0_MASK;
        selected->flags &= QMAJIK_CLEAR_WORD_BIT_0_MASK;
        selected->previous->next = selected->next;
        if (selected->next != 0)
            selected->next->previous = selected->previous;
        selected->next = 0;
        selected->previous = 0;
    } else {
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            if (*equipment_cursor == selected)
                *equipment_cursor = 0;
            ++equipment_cursor;
        }
    }

    selected->row = actor->row;
    selected->column = actor->column;
    run_tag_items(selected, QMAJIK_TAG_ENTITY_ARRIVAL);
    insert_inventory_chain(actor, selected);
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    strcpy(message_buffer, takeoff_prefix);
    strcat(message_buffer, format_item_display_name(selected));
    write_message_line(message_buffer);

finished:
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef takeoff_prefix
#undef takeoff_hands_first
#undef takeoff_prompt
#undef action_nothing_selected_message
#undef action_blocked_message
#undef menu_list_count
#endif

#undef message_buffer
#undef definition_groups
