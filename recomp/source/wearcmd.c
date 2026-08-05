#include "items.h"
#include "gstate.h"
/* Equipment-wearing command. Recovered from MAJIK.EXE. */
/* W wear-equipment action recovered from MAJIK.EXE. */

/* 33-byte variant descriptor (catalog 7): the category word's low ten
   bits name wear locations; flag 0x4000 marks an item that fastens onto
   a worn one (a pin) instead of filling a slot. */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define message_buffer shared_message_buffer
#ifdef QMAJIK_NATIVE_DATA_MENU
#define menu_list_count (*(int near *)((unsigned char near *)&menu_display_data + 3780))
#define action_blocked_message \
    (*(char far * near *)((unsigned char near *)&menu_display_data + 20))
#define action_nothing_selected_message \
    (*(char far * near *)((unsigned char near *)&menu_display_data + 16))
#else
int menu_list_count;
char far *action_blocked_message;
char far *action_nothing_selected_message;
#endif
extern int clear_screen_entries(void);
extern void far *notify_matching_items();
extern int select_pin_anchor_slot();
extern int find_free_equipment_slot();
extern int run_tag_items();
extern int random_below(int upper);
extern int total_actor_effect();
extern int place_current_linked_target();
extern int unlink_actor_node();
extern int insert_inventory_chain();
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *format_item_display_name();
extern int write_message_line(char far *message);
extern int play_sound_effect();
extern int walk_mutating_effects(qmajik_item far *item,
                              int wanted_kind);
extern int pace_after_effects();
extern int check_gem_win_condition(qmajik_actor far *actor,
                              qmajik_item far *item);

#ifdef QMAJIK_NATIVE_DATA_MENU
#define wear_no_pack ((char near *)&menu_display_data + 5795)
#define wear_while_flying ((char near *)&menu_display_data + 5817)
#define wear_nothing_to_fast ((char near *)&menu_display_data + 5850)
#define wear_too_many_pins ((char near *)&menu_display_data + 5875)
#define wear_remove_first ((char near *)&menu_display_data + 5898)
#define wear_twitch ((char near *)&menu_display_data + 5474)
#define wear_article ((char near *)&menu_display_data + 4750)
#define wear_pack_suffix \
    (*(char far * near *)((unsigned char near *)&menu_display_data + 12))
#define wear_prefix ((char near *)&menu_display_data + 5936)
#else
static char wear_no_pack[] = "nothing in your pack!";
static char wear_while_flying[] = "cannot wear things while flying!";
static char wear_nothing_to_fast[] = "nothing to fasten it to!";
static char wear_too_many_pins[] = "no room for more pins!";
static char wear_remove_first[] = "remove the one you are wearing first!";
static char wear_twitch[] = "your hands twitch";
static char wear_article[] = "the";
static char wear_pack_suffix_text[] = " goes in the pack.";
static char wear_prefix[] = "You put on the";
static char far *wear_pack_suffix = wear_pack_suffix_text;
#endif

/* W command: wear an item from the pack or a hand. A pin (descriptor
   flag 0x4000) is appended to the fastened chain of a worn item picked
   through select_pin_anchor_slot (at most eight links); anything else
   goes to the free slot its category bits name, and a shield-arm item
   (category bit 0x100) also displaces the left hand's load into the
   pack. Tag 0x3eb lets a held item refuse to leave the hand; 0x3ee runs
   its departure and kind 0x3e9 its on-wear effects. */
int wear_item(qmajik_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far * far *equipment_cursor;
    qmajik_item far *chain_cursor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int index;

    if (actor == shared_game_state.hero &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }
    if (actor->inventory == 0) {
        write_message_line(wear_no_pack);
        goto failed;
    }
    if ((actor->modes & 0x10) != 0) {
        write_message_line(wear_while_flying);
        goto failed;
    }

    clear_screen_entries();
    selected = notify_matching_items(actor, QMAJIK_ITEM_LOCATION_MASK, 0x4000);
    if (menu_list_count == 0)
        goto failed;
    if (selected == 0) {
        write_message_line(action_nothing_selected_message);
        goto failed;
    }

    equipment_cursor = actor->equipment_slots;
    kind_entry = &definition_groups[selected->item_class][selected->kind];
    descriptor = &kind_entry->variants[selected->variant];
    if ((descriptor->flags & 0x4000) == 0)
        goto regular_item;

    if ((index = select_pin_anchor_slot(actor)) < 0) {
        write_message_line(wear_nothing_to_fast);
        goto failed;
    }
    equipment_cursor += index;
    chain_cursor = *equipment_cursor;
    for (index = 0; chain_cursor != 0; ++index)
        chain_cursor = chain_cursor->next;
    if (index > 7) {
        write_message_line(wear_too_many_pins);
        goto failed;
    }

    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != selected &&
        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != selected) {
        /* Fumble roll: d100 against six times the effect-0x41e total
           over the second base stat. */
        if (random_below(100) >
            total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                               actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 6) {
            write_message_line(wear_twitch);
            place_current_linked_target(actor);
        }
        unlink_actor_node(actor, selected);
    } else {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected) {
            if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto finished;
            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected) {
            if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto finished;
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
    }
    run_tag_items(selected, QMAJIK_TAG_DEPARTURE);
    chain_cursor = *equipment_cursor;
    /* (flags | 1) is always non-zero, so this walks to the chain's last
       link -- kept as recovered. */
    while (chain_cursor->next != 0 &&
           (chain_cursor->flags | 1) != 0)
        chain_cursor = chain_cursor->next;
    chain_cursor->next = selected;
    selected->previous = chain_cursor;
    chain_cursor->flags |= 1;
    goto equipped;

regular_item:
    if ((index = find_free_equipment_slot(actor, selected)) < 0) {
        write_message_line(wear_remove_first);
        goto failed;
    }
    goto regular_item_selected;

failed:
    return 0;

regular_item_selected:
    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != selected &&
        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != selected) {
        if (random_below(100) >
            total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                               actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 6) {
            write_message_line(wear_twitch);
            place_current_linked_target(actor);
        }
        unlink_actor_node(actor, selected);
    } else {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected) {
            if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto finished;
            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected) {
            if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto finished;
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
    }
    run_tag_items(selected, QMAJIK_TAG_DEPARTURE);

    if ((descriptor->categories & 0x100) != 0) {
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != 0) {
            if (run_tag_items(
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT], QMAJIK_TAG_FASTENED_ITEM) == 0)
                goto replace_secondary;

finished:
            actor->stored_moves += pace_after_effects(actor);
            goto succeeded;

replace_secondary:
            if (insert_inventory_chain(
                    actor, actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT]) == 0) {
                strcpy(message_buffer, wear_article);
                strcat(message_buffer,
                            format_item_display_name(
                                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT]));
                strcat(message_buffer, wear_pack_suffix);
                write_message_line(message_buffer);
            }
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] ==
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT])
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
        }
        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = selected;
    }
    equipment_cursor += index;
    *equipment_cursor = selected;

equipped:
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    strcpy(message_buffer, wear_prefix);
    strcat(message_buffer, format_item_display_name(selected));
    write_message_line(message_buffer);
    walk_mutating_effects(selected, QMAJIK_TAG_ON_WEAR);
    actor->stored_moves += pace_after_effects(actor);
    check_gem_win_condition(actor, selected);

succeeded:
    return 1;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef wear_prefix
#undef wear_pack_suffix
#undef wear_article
#undef wear_twitch
#undef wear_remove_first
#undef wear_too_many_pins
#undef wear_nothing_to_fast
#undef wear_while_flying
#undef wear_no_pack
#undef action_nothing_selected_message
#undef action_blocked_message
#undef menu_list_count
#endif

#undef message_buffer
#undef definition_groups
#undef special_shared
