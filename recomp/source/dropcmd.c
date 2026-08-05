#include "qapi.h"
#include "items.h"
#include "gstate.h"
/* Item-drop command. Recovered from MAJIK.EXE. */
/* D drop-item action recovered from MAJIK.EXE. */

/* 33-byte variant descriptor (catalog 7): only the flag word at +0x1f
   is read here. */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char item_definition_data;
extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define special_object_lists \
    (*(qmajik_item far * far * near *)&floor_list_table)
#define message_buffer shared_message_buffer

#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern void far *notify_matching_items();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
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
extern int sprintf(char far *destination, char far *format, ...);
#endif
#ifndef __clang__
extern int read_text_input(char far *buffer);
#endif
#ifndef __clang__
extern int atol(char far *buffer);
#endif
#ifndef __clang__
extern int read_key_code();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int place_current_linked_target();
#endif
#ifndef __clang__
extern int unlink_actor_node();
#endif
#ifndef __clang__
extern void far *clone_object_record();
#endif
#ifndef __clang__
extern int detach_and_free_object_run();
#endif
#ifndef __clang__
extern int run_tag_items();
#endif
#ifndef __clang__
extern int place_on_map(int row, int column,
                             qmajik_item far *item);
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define drop_remove_first ((char near *)&menu_display_data + 6097)
#define drop_remove_suffix ((char near *)&menu_display_data + 6119)
#define drop_no_hands ((char near *)&menu_display_data + 6176)
#define drop_nothing ((char near *)&menu_display_data + 6219)
#define drop_amount_prompt ((char near *)&menu_display_data + 6235)
#define drop_container_prefix ((char near *)&menu_display_data + 6255)
#define drop_container_join ((char near *)&menu_display_data + 6261)
#define drop_container_suffix ((char near *)&menu_display_data + 6269)
#define drop_prefix ((char near *)&menu_display_data + 6284)
#define drop_put_prefix ((char near *)&menu_display_data + 4742)
#define drop_twitch ((char near *)&menu_display_data + 5474)
#else
static char drop_remove_first[] = "You must take off the";
static char drop_remove_suffix[] = " first";
static char drop_no_hands[] =
    "You cannot drop anything, having no hands!";
static char drop_nothing[] = "nothing dropped";
static char drop_amount_prompt[] = "How many? [0 - %d] ";
static char drop_container_prefix[] = "put it in the";
static char drop_container_join[] = " in the";
static char drop_container_suffix[] = " (y/n/<ESC>)? ";
static char drop_prefix[] = "you dropped";
static char drop_put_prefix[] = "You put the";
static char drop_twitch[] = "your hands twitch";
#endif

/* d command: pick an item, ask how many when it is a stack, offer any
   container on the square (an item whose descriptor carries flag 0x8000
   and whose chain holds a container effect), then drop the item -- or the
   split-off part of the stack -- into the container or onto the floor. */
int drop_item(qmajik_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far *ground_item;
    qmajik_item far *copy;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    int use_container;
    qmajik_pool_record far *quantity;
    char input[8];
    register int amount;
    register int key;

    if (actor->equipment_slots == 0) {
        write_message_line(drop_no_hands);
        goto failed;
    }
    clear_screen_entries();
    selected = notify_matching_items(actor, 0, 0);
    if (selected == 0)
        goto nothing_dropped;

    /* An item filling both the left hand and the shield arm is strapped
       on and must be taken off first. */
    if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected &&
        actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT] == selected) {
        strcpy(message_buffer, drop_remove_first);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, drop_remove_suffix);
        write_message_line(message_buffer);
        goto failed;
    }

    amount = 1;
    if ((quantity = find_record_by_kind(
             selected->effects, QMAJIK_EFFECT_QUANTITY)) != 0 &&
        quantity->magnitude > 1) {
        write_message_line(format_item_display_name(selected));
        sprintf(message_buffer, drop_amount_prompt,
                       quantity->magnitude);
        write_message_line(message_buffer);
        read_text_input(input);
        amount = atol(input);
        if (amount == 0)
            goto nothing_dropped;
    }

    use_container = 0;
    ground_item = special_object_lists[
        shared_game_state.grid[actor->row][actor->column].floor_list];
    goto scan_condition;

scan_body:
    kind_entry = &definition_groups[ground_item->item_class]
                                   [ground_item->kind];
    descriptor = &kind_entry->variants[ground_item->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) == 0)
        goto advance_noncontainer;
    if (find_record_by_kind(
            ground_item->effects, QMAJIK_EFFECT_CONTAINER) == 0)
        goto advance_one;

    strcpy(message_buffer, drop_container_prefix);
    strcat(message_buffer, format_item_display_name(ground_item));
    strcat(message_buffer, drop_container_suffix);
    key = 0;
    while (key != QMAJIK_KEY_ESCAPE && key != 'n' && key != 'y') {
        write_message_line(message_buffer);
        key = read_key_code();
    }
    if (key != QMAJIK_KEY_ESCAPE)
        goto key_not_escape;

nothing_dropped:
    write_message_line(drop_nothing);

failed:
    return 0;

key_not_escape:
    if (key == 'y') {
        use_container = 1;
        goto scan_done;
    }
    goto advance_one;

check_container_chain:
    if ((ground_item->flags & QMAJIK_ITEM_IN_PILE) == 0)
        goto scan_condition;
    goto advance_attached_condition;

advance_attached_body:
    ground_item = ground_item->next;

advance_attached_condition:
    if ((ground_item->flags & 1) != 0)
        goto advance_attached_body;
    if (ground_item == 0)
        goto after_advance_one;

advance_one:
    ground_item = ground_item->next;

after_advance_one:
    if (ground_item != 0)
        goto check_container_chain;
    goto scan_condition;

advance_noncontainer_body:
    ground_item = ground_item->next;

advance_noncontainer:
    if ((ground_item->flags & 1) != 0)
        goto advance_noncontainer_body;
    if (ground_item != 0)
        ground_item = ground_item->next;

scan_condition:
    if (ground_item != 0)
        goto scan_body;

scan_done:
    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected ||
        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected)
        goto held_item;

    /* Fumble roll for items pulled out of the pack: d100 against six
       times the effect-0x41e total over the second base stat. */
    if (random_below(100) >
        total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                           actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 6) {
        write_message_line(drop_twitch);
        place_current_linked_target(actor);
    }
    if (quantity != 0 && quantity->magnitude > amount) {
        copy = clone_object_record(selected);
        copy->row = actor->row;
        copy->column = actor->column;
        run_tag_items(copy, QMAJIK_TAG_ENTITY_ARRIVAL);
        quantity->magnitude -= amount;
        if ((quantity = find_record_by_kind(
                 copy->effects, QMAJIK_EFFECT_QUANTITY)) != 0) {
            if (amount > 1)
                quantity->magnitude = amount;
            else
                detach_and_free_object_run(copy, quantity);
        }
        selected = copy;
        goto place_result;
    }
    unlink_actor_node(actor, selected);
    goto detach_complete;

held_item:
    /* Tag 0x3eb asks the held item's chain whether it may leave the
       hand; a non-zero answer refuses (the turn is still spent). */
    if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
        goto succeeded;
    if (quantity != 0 && quantity->magnitude > amount) {
        copy = clone_object_record(selected);
        copy->row = actor->row;
        copy->column = actor->column;
        quantity->magnitude -= amount;
        if ((quantity = find_record_by_kind(
                 copy->effects, QMAJIK_EFFECT_QUANTITY)) != 0) {
            if (amount > 1)
                quantity->magnitude = amount;
            else
                detach_and_free_object_run(copy, quantity);
        }
        selected = copy;
        goto detach_complete;
    }
    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == selected)
        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
    if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == selected)
        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;

detach_complete:
    /* Tag 0x3ee runs the departure handlers (counterpart of the 0x3f0
       an arrival runs). */
    run_tag_items(selected, QMAJIK_TAG_DEPARTURE);

place_result:
    if (use_container != 0) {
        copy = selected;
        while (copy->next != 0)
            copy = copy->next;
        copy->next = ground_item->next;
        selected->flags |= QMAJIK_ITEM_IN_PILE;
        if (ground_item->next != 0)
            ground_item->next->previous = selected;
        ground_item->next = selected;
        selected->previous = ground_item;
        strcpy(message_buffer, drop_put_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, drop_container_join);
        strcat(message_buffer,
                    format_item_display_name(ground_item));
    } else {
        place_on_map(actor->row, actor->column, selected);
        strcpy(message_buffer, drop_prefix);
        strcat(message_buffer, format_item_display_name(selected));
    }
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    write_message_line(message_buffer);

succeeded:
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef message_buffer
#undef special_object_lists
#undef definition_groups
#undef special_shared
