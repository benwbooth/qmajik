/* Actor-to-actor object exchange recovered from MAJIK.EXE. */

struct exchange_record {
    struct exchange_record far *next;
    char unused_0004[0x0e];
    int amount;
};

struct exchange_item {
    struct exchange_item far *next;
    struct exchange_item far *previous;
    char unused_0008[8];
    unsigned int flags;
    char unused_0012[2];
    struct exchange_record far *records;
};

struct exchange_hands {
    struct exchange_item far *primary;
    struct exchange_item far *secondary;
    struct exchange_item far *paired;
};

struct exchange_actor {
    char unused_0000[0x18];
    struct exchange_item far *items;
    struct exchange_hands far *hands;
};

struct exchange_current_actor_state {
    char unused_0000[0x143];
    struct exchange_actor far *current_actor;
};

extern struct exchange_current_actor_state current_actor_record;
extern char far message_buffer[];
extern struct exchange_item far *select_applicable_object(
    struct exchange_actor far *actor, int selection_kind);
extern struct exchange_record far *find_record_by_key_8(
    struct exchange_record far *records, int kind);
extern int visit_action_nodes(void far *actions, int wanted_kind,
                              void far *context);
extern struct exchange_item far *clone_object_record(
    struct exchange_item far *source);
extern int unlink_actor_node(struct exchange_actor far *actor,
                             struct exchange_item far *item);
extern int insert_inventory_chain(struct exchange_actor far *actor,
                                  struct exchange_item far *item);
extern char far *read_text_input(char far *text);
extern char far *format_item_display_name(struct exchange_item far *item);
extern int write_message_line(char far *text);
extern long atol(char far *text);
extern int sprintf(char far *destination, char far *format, ...);

static char exchange_quantity_prompt[] = "How many? [0 - %d] ";
static char exchange_aborted[] = "exchange aborted";
static char exchange_take_format[] = "you take a%s";
static char exchange_give_format[] = "you give a%s";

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
    if ((record = find_record_by_key_8(item->records, 10)) != 0) {
        if (record->amount > 1) {
            sprintf(message_buffer, exchange_quantity_prompt,
                    record->amount);
            write_message_line(message_buffer);
            read_text_input(amount_text);
            amount = atol(amount_text);
        } else
            amount = 1;
        if (amount == 0)
            return 0;
        if (amount < record->amount)
            remainder = record->amount - amount;
    }

    not_in_hands = 0;
    if (source->hands->primary == item &&
        visit_action_nodes(source->hands->primary->records,
                           0x3eb, source) != 0)
        return 0;

    if (source->hands->secondary == item &&
        source->hands->primary != item &&
        visit_action_nodes(source->hands->secondary->records,
                           0x3eb, source) != 0)
        return 0;

    if (source->hands->primary != item &&
        source->hands->secondary != item)
        not_in_hands = 1;

    if (remainder != 0) {
        copy = clone_object_record(item);
        record = find_record_by_key_8(item->records, 10);
        record->amount = remainder;
        record = find_record_by_key_8(copy->records, 10);
        record->amount = amount;
        item = copy;
    } else if (not_in_hands != 0) {
        unlink_actor_node(source, item);
    } else {
        if (source->hands->primary == item)
            source->hands->primary = 0;
        if (source->hands->secondary == item)
            source->hands->secondary = 0;
    }

    if (insert_inventory_chain(recipient, item) != 0) {
        write_message_line(exchange_aborted);
        return 0;
    }

    if (current_actor_record.current_actor == recipient) {
        sprintf(message_buffer, exchange_take_format,
                format_item_display_name(item));
    } else if (current_actor_record.current_actor == source) {
        sprintf(message_buffer, exchange_give_format,
                format_item_display_name(item));
    }
    write_message_line(message_buffer);
    return item;
}
