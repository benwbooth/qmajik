#include "qapi.h"
#include "items.h"
#include "gstate.h"
/* Floor-item pickup command. Recovered from MAJIK.EXE. */
/* P pick-up action recovered from MAJIK.EXE. */

enum pickup_message_offset {
    PICKUP_ARTICLE_OFFSET = 617,
    PICKUP_NO_HANDS_MESSAGE_OFFSET = 2191,
    PICKUP_FLYING_MESSAGE_OFFSET = 2220,
    PICKUP_LEVITATED_MESSAGE_OFFSET = 2257,
    PICKUP_GROPE_MESSAGE_OFFSET = 2296,
    PICKUP_NOTHING_HERE_MESSAGE_OFFSET = 2326,
    PICKUP_PROMPT_OFFSET = 2351,
    PICKUP_NOTHING_MESSAGE_OFFSET = 2365,
    PICKUP_TOO_BIG_MESSAGE_OFFSET = 2380,
    PICKUP_OUT_OF_CONTAINER_MESSAGE_OFFSET = 2394,
    PICKUP_TWO_HANDS_SUFFIX_OFFSET = 2423,
    PICKUP_PACK_PREFIX_OFFSET = 2443,
    PICKUP_PACK_SUFFIX_OFFSET = 2455,
    PICKUP_PREFIX_OFFSET = 2469
};

enum pickup_rule {
    PICKUP_HIDDEN_SEARCH_ROLL_FACES = 20,
    PICKUP_HIDDEN_SEARCH_FAILURE_LIMIT = 16,
    PICKUP_MAXIMUM_PORTABLE_BULK = 50
};

#define PICKUP_ITEM_BULK(item) ((item)->appearance)

/* 33-byte variant descriptor (catalog 7): the category word at +0x1d
   (0x800: needs both hands) and the flag word at +0x1f (0x8000: a
   closed container ends its listing) are read here. */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define pickup_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define definition_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
extern int object_selection_state;
#define message_buffer shared_message_buffer
extern unsigned char far menu_display_data;
#define object_selection_state (*(int far *)(&menu_display_data + 24))


#define pickup_no_hands QMAJIK_COMMAND_TEXT(PICKUP_NO_HANDS_MESSAGE_OFFSET)
#define pickup_flying QMAJIK_COMMAND_TEXT(PICKUP_FLYING_MESSAGE_OFFSET)
#define pickup_levitated \
    QMAJIK_COMMAND_TEXT(PICKUP_LEVITATED_MESSAGE_OFFSET)
#define pickup_grope QMAJIK_COMMAND_TEXT(PICKUP_GROPE_MESSAGE_OFFSET)
#define pickup_nothing_here \
    QMAJIK_COMMAND_TEXT(PICKUP_NOTHING_HERE_MESSAGE_OFFSET)
#define pickup_prompt QMAJIK_COMMAND_TEXT(PICKUP_PROMPT_OFFSET)
#define pickup_nothing QMAJIK_COMMAND_TEXT(PICKUP_NOTHING_MESSAGE_OFFSET)
#define pickup_too_big QMAJIK_COMMAND_TEXT(PICKUP_TOO_BIG_MESSAGE_OFFSET)
#define pickup_out_of_container \
    QMAJIK_COMMAND_TEXT(PICKUP_OUT_OF_CONTAINER_MESSAGE_OFFSET)
#define pickup_article QMAJIK_COMMAND_TEXT(PICKUP_ARTICLE_OFFSET)
#define pickup_two_hands QMAJIK_COMMAND_TEXT(PICKUP_TWO_HANDS_SUFFIX_OFFSET)
#define pickup_pack_prefix QMAJIK_COMMAND_TEXT(PICKUP_PACK_PREFIX_OFFSET)
#define pickup_pack_suffix QMAJIK_COMMAND_TEXT(PICKUP_PACK_SUFFIX_OFFSET)
#define pickup_prefix QMAJIK_COMMAND_TEXT(PICKUP_PREFIX_OFFSET)

/* The 'p' command: pick something up off the actor's own square.
   Wants hands, ground contact, and a 4-in-20 fumble roll when the
   square cannot be seen. Hidden items (kind 0x55) and the contents of
   closed containers stay unlisted; bulk 50 or more will not lift. The
   item's 0x3fd handlers run, it leaves its square, and it lands in a
   free hand (a both-hands item -- category 0x800 -- wants both free)
   or otherwise in the pack. Arrival runs the 0x3f0 handlers, plus
   0x3ec when it settled in a hand. Costs one move. */
int pick_up_item(qmajik_actor far *actor)
{
    int row;
    int column;
    qmajik_item far *selected;
    qmajik_item far *cursor;
    qmajik_item far * far *hands;
    qmajik_item_variant far *descriptor_base;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *definition;
    register int put_in_inventory;
    register int count;

    if (actor->equipment_slots == 0) {
        write_message_line(pickup_no_hands);
        goto failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(pickup_flying);
        goto failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_LEVITATED) != 0) {
        write_message_line(pickup_levitated);
        goto failed;
    }
    if (can_see_coordinate(actor, actor->row, actor->column) == 0 &&
        random_below(PICKUP_HIDDEN_SEARCH_ROLL_FACES) <
            PICKUP_HIDDEN_SEARCH_FAILURE_LIMIT) {
        write_message_line(pickup_grope);
        goto succeeded;
    }

    clear_screen_entries();
    row = actor->row;
    column = actor->column;
    selected = special_object_lists[
        pickup_map[row][column].floor_list];
    if (selected == 0) {
        write_message_line(pickup_nothing_here);
        goto failed;
    }
    if (selected->next != 0 ||
        find_record_by_kind(selected->effects,
                            QMAJIK_EFFECT_CONCEALED_ITEM) != 0) {
        count = 0;
        cursor = selected;
        goto scan_condition;

scan_body:
        if (find_record_by_kind(cursor->effects,
                                QMAJIK_EFFECT_CONCEALED_ITEM) != 0) {
            while ((cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
                cursor = cursor->next;
        } else {
            add_text_list_entry(cursor, 0);
            selected = cursor;
            ++count;
            definition = &definition_groups[cursor->item_class][cursor->kind];
            descriptor = &definition->variants[cursor->variant];
            if ((descriptor->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0 &&
                find_record_by_kind(cursor->effects,
                                    QMAJIK_EFFECT_CLOSED_CONTAINER) != 0) {
                cursor = cursor->next;
                while (cursor != 0) {
                    if ((cursor->flags & QMAJIK_ITEM_IN_PILE) == 0)
                        break;
                    while ((cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
                        cursor = cursor->next;
                    if (cursor != 0)
                        cursor = cursor->next;
                }
            }
            while ((cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
                cursor = cursor->next;
        }
        if (cursor != 0)
            cursor = cursor->next;

scan_condition:
        if (cursor != 0)
            goto scan_body;

        if (count != 1) {
            selected = select_menu_list_record(pickup_prompt, 1);
            if (selected == 0) {
                write_message_line(pickup_nothing);
                goto failed;
            }
        }
    }

    if (PICKUP_ITEM_BULK(selected) >= PICKUP_MAXIMUM_PORTABLE_BULK) {
        write_message_line(pickup_too_big);
failed:
        return 0;
    }

    any_effect_handles(selected->effects, QMAJIK_TAG_BEFORE_PICK_UP,
                       selected);
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    detach_object_chain(selected);
    put_in_inventory = 0;
    message_buffer[0] = 0;
    if ((selected->flags & QMAJIK_ITEM_IN_PILE) != 0) {
        write_message_line(pickup_out_of_container);
        selected->flags &= QMAJIK_CLEAR_WORD_BIT_4_MASK;
    }

    if (object_selection_state != 0)
        goto use_inventory;

    hands = actor->equipment_slots;
    descriptor_base =
        definition_groups[selected->item_class][selected->kind].variants;
    descriptor_base = &descriptor_base[selected->variant];
    if ((descriptor_base->categories & QMAJIK_CATEGORY_TWO_HANDED) != 0) {
        if (hands[QMAJIK_RIGHT_HAND_SLOT] == 0 &&
            hands[QMAJIK_LEFT_HAND_SLOT] == 0) {
            hands[QMAJIK_LEFT_HAND_SLOT] = selected;
            goto put_in_right_hand;
        }
        put_in_inventory = 1;
        strcpy(message_buffer, pickup_article);
        strcat(message_buffer,
                    format_item_display_name(selected));
        strcat(message_buffer, pickup_two_hands);
        write_message_line(message_buffer);
        goto hands_done;
    }
    if (hands[QMAJIK_RIGHT_HAND_SLOT] == 0)
        goto put_in_right_hand;
    if (hands[QMAJIK_LEFT_HAND_SLOT] == 0)
        goto put_in_left_hand;
use_inventory:
    put_in_inventory = 1;
    goto hands_done;
put_in_left_hand:
    hands[QMAJIK_LEFT_HAND_SLOT] = selected;
    goto hands_done;
put_in_right_hand:
    hands[QMAJIK_RIGHT_HAND_SLOT] = selected;
hands_done:

    if (put_in_inventory != 0) {
        selected->row = actor->row;
        selected->column = actor->column;
        run_tag_items(selected, QMAJIK_TAG_ENTITY_ARRIVAL);
        if (insert_inventory_chain(actor, selected) != 0)
            goto succeeded;
        strcpy(message_buffer, pickup_pack_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, pickup_pack_suffix);
        write_message_line(message_buffer);
    } else {
        selected->row = actor->row;
        selected->column = actor->column;
        strcpy(message_buffer, pickup_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        write_message_line(message_buffer);
        run_tag_items(selected, QMAJIK_TAG_ENTITY_ARRIVAL);
        walk_mutating_effects(selected, QMAJIK_TAG_ON_PICK_UP);
    }

succeeded:
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef message_buffer
#undef definition_groups
#undef special_object_lists
#undef pickup_map
#undef PICKUP_ITEM_BULK

#undef object_selection_state
