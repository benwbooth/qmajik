#include "gstate.h"
/* Actor-to-actor object exchange recovered from MAJIK.EXE. */

/* Effect record view; the magnitude holds the quantity. */
struct exchange_record {
    struct exchange_record far *next;
    char record_middle[0x0e];   /* +0x04 previous, then kind/handler/flags/tag/strength */
    int magnitude;              /* +0x12 */
};

/* Item record view (recomp/NAMING.md item family). */
struct exchange_item {
    struct exchange_item far *next;
    struct exchange_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct exchange_record far *effects;        /* +0x14 */
};

/* The first three equipment slots; the captions at nd005+0x12da name
   them right hand, left hand, shield arm. */
struct exchange_hands {
    struct exchange_item far *right_hand;
    struct exchange_item far *left_hand;
    struct exchange_item far *shield_arm;
};

/* Creature record view: pack chain and equipment slots. */
struct exchange_actor {
    char record_head[0x18];
    struct exchange_item far *pack;             /* +0x18 */
    struct exchange_hands far *hands;           /* +0x1c */
};

/* Game-state view; only the hero pointer at +0x143 is read. */
struct exchange_current_actor_state {
    char before_hero[0x143];
    struct exchange_actor far *hero;
};

#define current_actor_record \
    (*(struct exchange_current_actor_state *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
extern struct exchange_item far *select_applicable_object(
    struct exchange_actor far *actor, int selection_kind);
extern void far *find_record_by_key_8();
extern int visit_action_nodes(void far *actions, int wanted_kind,
                              void far *context);
extern struct exchange_item far *clone_object_record(
    struct exchange_item far *source);
extern int unlink_actor_node(struct exchange_actor far *actor,
                             struct exchange_item far *item);
extern int insert_inventory_chain();
extern char far *read_text_input(char far *text);
extern char far *format_item_display_name(struct exchange_item far *item);
extern void write_message_line(char far *text);
extern long atol(char far *text);
extern int sprintf(char far *destination, char far *format, ...);

static char exchange_quantity_prompt[] = "How many? [0 - %d] ";
static char exchange_aborted[] = "exchange aborted";
static char exchange_take_format[] = "you take a%s";
static char exchange_give_format[] = "you give a%s";

/* Move one chosen item from the source to the recipient: a stacked item
   (quantity effect, kind 10) may be split by a typed amount, an item in
   a hand first asks its kind-0x3eb handlers (a nonzero return vetoes
   letting go), and the hero's side of the exchange is reported.
   Returns the item handed over, or null. */
struct exchange_item far *exchange_object(
    struct exchange_actor far *source,
    struct exchange_actor far *recipient)
{
    struct exchange_item far *item;
    struct exchange_item far *copy;
    struct exchange_record far *record;
    int not_in_hands;
    char amount_text[8];
    register int amount;
    register int remainder;

    item = select_applicable_object(source, 0);
    if (item == 0)
        return item;

    remainder = 0;
    if ((record = find_record_by_key_8(item->effects, 10)) != 0) {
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
    if (source->hands->right_hand == item &&
        visit_action_nodes(source->hands->right_hand->effects,
                           0x3eb, source) != 0)
        return 0;

    if (source->hands->left_hand == item &&
        source->hands->right_hand != item &&
        visit_action_nodes(source->hands->left_hand->effects,
                           0x3eb, source) != 0)
        return 0;

    if (source->hands->right_hand != item &&
        source->hands->left_hand != item)
        not_in_hands = 1;

    if (remainder != 0) {
        /* split the stack: the clone leaves with the typed amount */
        copy = clone_object_record(item);
        record = find_record_by_key_8(item->effects, 10);
        record->magnitude = remainder;
        record = find_record_by_key_8(copy->effects, 10);
        record->magnitude = amount;
        item = copy;
    } else if (not_in_hands != 0) {
        unlink_actor_node(source, item);
    } else {
        if (source->hands->right_hand == item)
            source->hands->right_hand = 0;
        if (source->hands->left_hand == item)
            source->hands->left_hand = 0;
    }

    if (insert_inventory_chain(recipient, item) != 0) {
        write_message_line(exchange_aborted);
        return 0;
    }

    if (current_actor_record.hero == recipient) {
        sprintf(message_buffer, exchange_take_format,
                format_item_display_name(item));
    } else if (current_actor_record.hero == source) {
        sprintf(message_buffer, exchange_give_format,
                format_item_display_name(item));
    }
    write_message_line(message_buffer);
    return item;
}
