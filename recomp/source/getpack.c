#include "items.h"
/* Move a carried item from the pack. Recovered from MAJIK.EXE. */

enum get_pack_layout {
    GET_RECORD_MIDDLE_BYTES = 14,
    GET_ACTOR_HEADER_BYTES = 24,
    GET_ACTOR_VARIANT_TO_SHIELD_BYTES = 5,
    GET_ACTOR_STATE_TO_RANK_BYTES = 3,
    GET_DESCRIPTOR_NAME_TO_CATEGORIES_BYTES = 29,
    GET_DESCRIPTOR_FLAG_BYTES = 2,
    GET_DEFINITION_HEADER_BYTES = 5,
    GET_DEFINITION_TAIL_BYTES = 2,
    GET_AMOUNT_INPUT_BYTES = 8,
    GET_PACK_SUFFIX_POINTER_OFFSET = 12,
    GET_MENU_LIST_COUNT_OFFSET = 3780
};

enum get_hand_state {
    GET_HANDS_EMPTY = 0,
    GET_HANDS_RIGHT_OCCUPIED = 1,
    GET_HANDS_LEFT_OCCUPIED = 2,
    GET_HANDS_BOTH_SEPARATE = 3,
    GET_HANDS_LEFT_EQUALS_SHIELD = 4,
    GET_HANDS_RIGHT_AND_LEFT_SHIELD = 5,
    GET_HANDS_LEFT_OCCUPIED_SHIELD = 6,
    GET_HANDS_BOTH_WITH_LEFT_SHIELD = 7,
    GET_HANDS_LEFT_EQUALS_RIGHT = 8,
    GET_HANDS_RIGHT_AND_SHARED = 9,
    GET_HANDS_LEFT_AND_SHARED = 10,
    GET_HANDS_BOTH_SHARED = 11,
    GET_HANDS_LEFT_SHIELD_AND_SHARED = 12,
    GET_HANDS_RIGHT_SHIELD_SHARED = 13,
    GET_HANDS_LEFT_SHIELD_SHARED = 14,
    GET_HANDS_ALL_RELATIONS = 15
};

#define GET_HAND_RIGHT_OCCUPIED_BIT 0x01
#define GET_HAND_LEFT_OCCUPIED_BIT 0x02
#define GET_HAND_LEFT_IS_SHIELD_BIT 0x04
#define GET_HANDS_SHARE_ITEM_BIT 0x08
#define GET_TWO_HANDED_CATEGORY 0x0800

/* Effect record view; the magnitude holds the quantity. */
struct get_record {
    struct get_record far *next;
    char record_middle[GET_RECORD_MIDDLE_BYTES];
    int magnitude;              /* +0x12 */
};

/* Item record view (recomp/NAMING.md item family). */
/* The first three equipment slots; the captions at menu_display_data+0x12da name
   them right hand, left hand, shield arm. */
struct get_hands {
    qmajik_item far *right_hand;
    qmajik_item far *left_hand;
    qmajik_item far *shield_arm;
};

/* Creature record view (recomp/NAMING.md). */
struct get_actor {
    char record_head[GET_ACTOR_HEADER_BYTES];
    unsigned long pack;         /* +0x18: carried-item chain */
    struct get_hands far *hands;        /* +0x1c: equipment-slot pointers */
    unsigned char allocator_cleared_bytes[QMAJIK_ALLOCATOR_CLEARED_BYTES];
    int action_count;           /* +0x24: turn credit spent by acting */
    char variant_to_shield[GET_ACTOR_VARIANT_TO_SHIELD_BYTES];
    unsigned char row;          /* +0x2b */
    unsigned char column;       /* +0x2c */
    char state_glyph_rank[GET_ACTOR_STATE_TO_RANK_BYTES];
    unsigned char modes;        /* +0x30: 0x10 airborne (flying) */
};

/* 33-byte variant descriptor; the categories word carries the
   two-handed bit (0x800). */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char item_definition_data;
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
extern char far message_buffer[];
extern char far *pack_suffix;
extern int far menu_list_count;
extern unsigned char far menu_display_data;
/* " is put in the pack." caption (menu_display_data+12) and the text-list count. */
#define pack_suffix (*(char far * far *)(&menu_display_data + GET_PACK_SUFFIX_POINTER_OFFSET))
#define menu_list_count (*(int far *)(&menu_display_data + GET_MENU_LIST_COUNT_OFFSET))

extern int write_message_line(char far *message);
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern qmajik_item far *select_menu_list_record(
    char far *prompt, int silent);
extern void far *find_record_by_kind();
extern char far *format_item_display_name(qmajik_item far *item);
extern void sprintf(char far *destination, char far *format, ...);
extern char far *read_text_input(char far *text);
extern int atol(char far *text);
extern qmajik_item far *clone_object_record(
    qmajik_item far *item);
extern int detach_and_free_object_run(qmajik_item far *item,
                                      struct get_record far *record);
extern int unlink_actor_node(struct get_actor far *actor,
                             qmajik_item far *item);
extern int report_cell_group_failure(char far *name);
extern int run_tag_items(qmajik_item far *item,
                                       int wanted_kind);
extern int insert_inventory_chain(struct get_actor far *actor,
                                  qmajik_item far *item);
extern void strcpy(char far *destination, char far *source);
extern void strcat(char far *destination, char far *source);
extern qmajik_item far *select_held_item_by_category(
    struct get_actor far *actor, unsigned int mask);
extern int play_sound_effect(qmajik_sound_effect effect);
extern int walk_mutating_effects(qmajik_item far *item,
                                 int wanted_kind);
extern int pace_after_effects(struct get_actor far *actor);

#ifndef QMAJIK_STATUS_VIEW_DATA_OWNER
static char get_no_hands[] = "monster has no hands or is crippled";
static char get_nothing_in_pack[] = "nothing in pack";
static char get_while_flying[] =
    "too hard to rummage in pack while flying ";
static char get_prompt[] = "Get what from pack?";
static char get_amount_prompt[] = "How many? [0 - %d] ";
static char get_nothing_taken[] = "nothing taken";
static char get_error_one[] = "gt1";
static char get_error_two[] = "gt2";
static char get_article[] = "the";
static char get_two_hands[] = " requires two hands.";
static char get_remove_prefix[] = "You will have to remove the";
static char get_remove_suffix[] = " first";
static char get_error_three[] = "gt3";
static char get_which_hand[] = "Put in which hand? ";
static char get_aborted[] = "aborted";
static char get_taken_suffix[] = " is taken from the pack.";
static char get_nothing_removed[] = "nothing removed";
#endif

/* The G (get from pack) action: list the unburied pack items, let the
   player pick one and possibly split a stacked quantity, then put it in
   a hand.  hand_state sums 1 right hand full, 2 left full, 4 left is
   the shield arm's item, 8 left equals right; two-handed items
   (categories bit 0x800) empty both hands first.  A displaced item's
   kind-0x3eb handlers may veto letting go (the take is undone); the
   clone of a split stack runs its kind-0x3f0 arrival actions and the
   taken item its kind-0x3ec actions.  Taking costs one action's worth
   of turn credit. */
int get_item_from_pack(struct get_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far *copy;
    struct get_hands far *hands;
    struct get_record far *amount_record;
    qmajik_item_variant far *descriptor;
    char input[GET_AMOUNT_INPUT_BYTES];
    register int hand_state;
    register int amount;

#define SELECTED ((qmajik_item far *)selected)

    if (actor->hands == 0) {
        write_message_line(get_no_hands);
        return 0;
    }

    if ((selected = (qmajik_item far *)actor->pack) == 0)
        goto nothing_in_pack;
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(get_while_flying);
        return 0;
    }

    clear_screen_entries();
    while (selected != 0) {
        if ((SELECTED->flags & QMAJIK_ITEM_IN_PILE) == 0)
            add_text_list_entry(SELECTED, 0);
        while (SELECTED->next != 0 &&
               (SELECTED->flags & QMAJIK_ITEM_CHAINED) != 0)
            selected = SELECTED->next;
        if (selected != 0)
            selected = SELECTED->next;
    }
    if (menu_list_count == 0) {
nothing_in_pack:
        write_message_line(get_nothing_in_pack);
        return 0;
    }

    selected = select_menu_list_record(get_prompt, 1);
    if (selected == 0)
        goto nothing_removed;

    amount = 1;
    if ((amount_record = find_record_by_kind(
             SELECTED->effects, QMAJIK_EFFECT_QUANTITY)) != 0 &&
        amount_record->magnitude > 1) {
        write_message_line(format_item_display_name(SELECTED));
        sprintf(message_buffer, get_amount_prompt,
                       amount_record->magnitude);
        write_message_line(message_buffer);
        read_text_input(input);
        amount = atol(input);
        if (amount == 0) {
            write_message_line(get_nothing_taken);
            return 0;
        }
    }

    hands = actor->hands;
    descriptor =
        definition_groups[SELECTED->item_class][SELECTED->kind]
            .variants;
    descriptor = descriptor + SELECTED->variant;

    hand_state = GET_HANDS_EMPTY;
    if (hands->right_hand != 0)
        hand_state += GET_HAND_RIGHT_OCCUPIED_BIT;
    if (hands->left_hand != 0)
        hand_state += GET_HAND_LEFT_OCCUPIED_BIT;
    if (hands->left_hand == hands->shield_arm)
        hand_state += GET_HAND_LEFT_IS_SHIELD_BIT;
    if (hands->left_hand == hands->right_hand)
        hand_state += GET_HANDS_SHARE_ITEM_BIT;

    if (amount_record != 0 && amount_record->magnitude > amount) {
        /* split the stack: the clone leaves the pack with the amount */
        copy = clone_object_record(SELECTED);
        copy->row = actor->row;
        copy->column = actor->column;
        run_tag_items(copy, QMAJIK_TAG_ENTITY_ARRIVAL);
        amount_record->magnitude -= amount;
        if ((amount_record = find_record_by_kind(
                 copy->effects, QMAJIK_EFFECT_QUANTITY)) != 0) {
            if (amount > 1)
                amount_record->magnitude = amount;
            else
                detach_and_free_object_run(copy, amount_record);
        }
        selected = copy;
    } else if (unlink_actor_node(actor, SELECTED) != 0) {
        report_cell_group_failure(get_error_one);
    }

    if ((descriptor->categories & GET_TWO_HANDED_CATEGORY) != 0) {
        if (hand_state == GET_HANDS_RIGHT_AND_SHARED ||
            hand_state == GET_HANDS_LEFT_AND_SHARED ||
            hand_state == GET_HANDS_RIGHT_SHIELD_SHARED ||
            hand_state == GET_HANDS_LEFT_SHIELD_SHARED ||
            hand_state == GET_HANDS_ALL_RELATIONS)
            report_cell_group_failure(get_error_two);

        strcpy(message_buffer, get_article);
        strcat(message_buffer, format_item_display_name(SELECTED));
        strcat(message_buffer, get_two_hands);
        write_message_line(message_buffer);

        if (hand_state == GET_HANDS_RIGHT_OCCUPIED ||
            hand_state == GET_HANDS_BOTH_SEPARATE ||
            hand_state == GET_HANDS_RIGHT_AND_LEFT_SHIELD ||
            hand_state == GET_HANDS_BOTH_SHARED) {
            if (run_tag_items(hands->right_hand,
                                            QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->right_hand);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->right_hand));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
        }
        if (hand_state == GET_HANDS_LEFT_OCCUPIED ||
            hand_state == GET_HANDS_BOTH_SEPARATE) {
            if (run_tag_items(hands->left_hand,
                                            QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->left_hand);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->left_hand));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
        }
        if (hand_state == GET_HANDS_LEFT_OCCUPIED_SHIELD ||
            hand_state == GET_HANDS_BOTH_WITH_LEFT_SHIELD) {
            strcpy(message_buffer, get_remove_prefix);
            strcat(message_buffer,
                        format_item_display_name(hands->shield_arm));
            strcat(message_buffer, get_remove_suffix);
            write_message_line(message_buffer);
            insert_inventory_chain(actor, SELECTED);
            return 0;
        }
        hands->left_hand = SELECTED;
        hands->right_hand = SELECTED;
        goto item_taken;
    }

    if (hand_state == GET_HANDS_RIGHT_AND_SHARED ||
        hand_state == GET_HANDS_LEFT_AND_SHARED ||
        hand_state == GET_HANDS_RIGHT_SHIELD_SHARED ||
        hand_state == GET_HANDS_LEFT_SHIELD_SHARED ||
        hand_state == GET_HANDS_ALL_RELATIONS)
        report_cell_group_failure(get_error_three);

    if (hand_state == GET_HANDS_RIGHT_OCCUPIED ||
        hand_state == GET_HANDS_RIGHT_AND_LEFT_SHIELD)
        hands->left_hand = SELECTED;
    if (hand_state == GET_HANDS_EMPTY ||
        hand_state == GET_HANDS_LEFT_OCCUPIED ||
        hand_state == GET_HANDS_LEFT_EQUALS_SHIELD ||
        hand_state == GET_HANDS_LEFT_OCCUPIED_SHIELD ||
        hand_state == GET_HANDS_LEFT_EQUALS_RIGHT ||
        hand_state == GET_HANDS_LEFT_SHIELD_AND_SHARED)
        hands->right_hand = SELECTED;

    if (hand_state == GET_HANDS_BOTH_WITH_LEFT_SHIELD) {
        if (run_tag_items(hands->right_hand, QMAJIK_TAG_FASTENED_ITEM) != 0)
            goto restore_selected;
        insert_inventory_chain(actor, hands->right_hand);
        strcpy(message_buffer, get_article);
        strcat(message_buffer,
                    format_item_display_name(hands->right_hand));
        strcat(message_buffer, pack_suffix);
        write_message_line(message_buffer);
        hands->right_hand = SELECTED;
    }

    if (hand_state == GET_HANDS_BOTH_SEPARATE) {
        write_message_line(get_which_hand);
        copy = select_held_item_by_category(actor, 0);
        if (hands->right_hand == copy) {
            if (run_tag_items(hands->right_hand,
                                            QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->right_hand);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->right_hand));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
            hands->right_hand = SELECTED;
        } else if (hands->left_hand == copy) {
            if (run_tag_items(hands->left_hand,
                                            QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->left_hand);
            strcpy(message_buffer, get_article);
            strcat(message_buffer,
                        format_item_display_name(hands->left_hand));
            strcat(message_buffer, pack_suffix);
            write_message_line(message_buffer);
            hands->left_hand = SELECTED;
        } else {
            insert_inventory_chain(actor, SELECTED);
            write_message_line(get_aborted);
            return 0;
        }
    }

    if (hand_state == GET_HANDS_BOTH_SHARED) {
        if (run_tag_items(hands->left_hand, QMAJIK_TAG_FASTENED_ITEM) != 0) {
restore_selected:
            insert_inventory_chain(actor, SELECTED);
            goto action_finished;
        }
        insert_inventory_chain(actor, hands->left_hand);
        strcpy(message_buffer, get_article);
        strcat(message_buffer,
                    format_item_display_name(hands->left_hand));
        strcat(message_buffer, pack_suffix);
        write_message_line(message_buffer);
        hands->right_hand = SELECTED;
        hands->left_hand = 0;
    }

item_taken:
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    strcpy(message_buffer, get_article);
    strcat(message_buffer, format_item_display_name(SELECTED));
    strcat(message_buffer, get_taken_suffix);
    write_message_line(message_buffer);
    SELECTED->row = actor->row;
    SELECTED->column = actor->column;
    walk_mutating_effects(SELECTED, QMAJIK_TAG_ON_PICK_UP);

action_finished:
    actor->action_count += pace_after_effects(actor);
    return 1;

nothing_removed:
    write_message_line(get_nothing_removed);
    return 0;

#undef SELECTED
}

#undef pack_suffix
#undef menu_list_count
#undef definition_groups
