#include "qapi.h"
#include "gstate.h"
/* Actor-to-actor object exchange recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
#ifndef __clang__
extern qmajik_item far *select_applicable_object(
    qmajik_actor far *actor, int selection_kind);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int any_effect_handles(void far *actions, int wanted_kind,
                              void far *context);
#endif
#ifndef __clang__
extern qmajik_item far *clone_object_record(qmajik_item far *source);
#endif
#ifndef __clang__
extern int unlink_actor_node(qmajik_actor far *actor,
                             qmajik_item far *item);
#endif
#ifndef __clang__
extern int insert_inventory_chain();
#endif
#ifndef __clang__
extern char far *read_text_input(char far *text);
#endif
#ifndef __clang__
extern char far *format_item_display_name(qmajik_item far *item);
#endif
#ifndef __clang__
extern void write_message_line(char far *text);
#endif
#ifndef __clang__
extern long atol(char far *text);
#endif
#ifndef __clang__
extern int sprintf(char far *destination, char far *format, ...);
#endif

static char exchange_quantity_prompt[] = "How many? [0 - %d] ";
static char exchange_aborted[] = "exchange aborted";
static char exchange_take_format[] = "you take a%s";
static char exchange_give_format[] = "you give a%s";

/* Move one chosen item from the source to the recipient: a stacked item
   (quantity effect, kind 10) may be split by a typed amount, an item in
   a hand first asks its kind-0x3eb handlers (a nonzero return vetoes
   letting go), and the hero's side of the exchange is reported.
   Returns the item handed over, or null. */
qmajik_item far *exchange_object(qmajik_actor far *source,
                                 qmajik_actor far *recipient)
{
    qmajik_item far *item;
    qmajik_item far *copy;
    qmajik_pool_record far *record;
    int not_in_hands;
    char amount_text[QMAJIK_EXCHANGE_AMOUNT_TEXT_BYTES];
    register int amount;
    register int remainder;

    item = select_applicable_object(source, 0);
    if (item == 0)
        return item;

    remainder = 0;
    if ((record = find_record_by_kind(
             item->effects, QMAJIK_EFFECT_QUANTITY)) != 0) {
        if (record->magnitude > 1) {
            sprintf(message_buffer, exchange_quantity_prompt,
                    record->magnitude);
            write_message_line(message_buffer);
            read_text_input(amount_text);
            amount = atol(amount_text);
        } else
            amount = 1;
        if (amount == 0)
            return 0;
        if (amount < record->magnitude)
            remainder = record->magnitude - amount;
    }

    not_in_hands = 0;
    if (source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item &&
        any_effect_handles(
            source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]->effects,
                           QMAJIK_TAG_FASTENED_ITEM, source) != 0)
        return 0;

    if (source->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item &&
        source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
        any_effect_handles(
            source->equipment_slots[QMAJIK_LEFT_HAND_SLOT]->effects,
                           QMAJIK_TAG_FASTENED_ITEM, source) != 0)
        return 0;

    if (source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
        source->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item)
        not_in_hands = 1;

    if (remainder != 0) {
        /* split the stack: the clone leaves with the typed amount */
        copy = clone_object_record(item);
        record = find_record_by_kind(
            item->effects, QMAJIK_EFFECT_QUANTITY);
        record->magnitude = remainder;
        record = find_record_by_kind(
            copy->effects, QMAJIK_EFFECT_QUANTITY);
        record->magnitude = amount;
        item = copy;
    } else if (not_in_hands != 0) {
        unlink_actor_node(source, item);
    } else {
        if (source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
            source->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
        if (source->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
            source->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
    }

    if (insert_inventory_chain(recipient, item) != 0) {
        write_message_line(exchange_aborted);
        return 0;
    }

    if (shared_game_state.hero == recipient) {
        sprintf(message_buffer, exchange_take_format,
                format_item_display_name(item));
    } else if (shared_game_state.hero == source) {
        sprintf(message_buffer, exchange_give_format,
                format_item_display_name(item));
    }
    write_message_line(message_buffer);
    return item;
}
