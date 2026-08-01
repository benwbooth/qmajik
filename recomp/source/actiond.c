/* D drop-item action recovered from MAJIK.EXE. */

struct drop_record {
    struct drop_record far *next;
    char unused_0004[0x0e];
    int amount;
};

struct drop_item {
    struct drop_item far *next;
    struct drop_item far *previous;
    char unused_0008[5];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int flags;
    unsigned char type;
    unsigned char group;
    struct drop_record far *records;
};

struct drop_hands {
    struct drop_item far *primary;
    struct drop_item far *secondary;
    struct drop_item far *paired;
};

struct drop_stats {
    char unused_0000[7];
    unsigned char resistance;
};

struct drop_actor {
    char unused_0000[0x14];
    struct drop_stats far *stats;
    char unused_0018[4];
    struct drop_hands far *hands;
    char unused_0020[4];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
};

struct drop_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct drop_cell drop_map_row[50];

struct drop_shared_state {
    char unused_0000[0x108];
    drop_map_row far *map;
};

struct drop_descriptor {
    char unused_0000[0x1f];
    unsigned int flags;
};

struct drop_definition {
    char unused_0000[5];
    struct drop_descriptor far *descriptors;
    char unused_0009[2];
};

extern struct drop_shared_state special_shared;
extern struct drop_item far * far *special_object_lists;
extern struct drop_definition far * far definition_groups[];
extern char far message_buffer[];

extern int clear_screen_entries(void);
extern struct drop_item far *notify_matching_items(
    struct drop_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
extern int write_message_line(char far *message);
extern int copy_text(char far *destination, char far *source);
extern int append_text(char far *destination, char far *source);
extern char far *format_item_display_name(struct drop_item far *item);
extern int format_message(char far *destination, char far *format, ...);
extern int read_text_value(char far *buffer);
extern int parse_text_value(char far *buffer);
extern unsigned int read_key_code(void);
extern struct drop_record far *find_record_by_key_8(
    struct drop_record far *records, int kind);
extern int random_below(int upper);
extern int total_actor_effect(struct drop_actor far *actor,
                              int kind, int value);
extern int place_current_linked_target(struct drop_actor far *actor);
extern int unlink_actor_node(struct drop_actor far *actor,
                             struct drop_item far *item);
extern struct drop_item far *clone_object_record(
    struct drop_item far *item);
extern int remove_amount_record(struct drop_item far *item,
                                struct drop_record far *record);
extern int visit_chained_owner_actions(struct drop_item far *item,
                                       int wanted_kind);
extern int place_item_on_map(int row, int column,
                             struct drop_item far *item);
extern int play_sound_effect(int effect);
extern int actor_minimum_value(struct drop_actor far *actor);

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

int action_d(struct drop_actor far *actor)
{
    struct drop_item far *selected;
    struct drop_item far *ground_item;
    struct drop_item far *copy;
    struct drop_descriptor far *descriptor;
    struct drop_definition far *definition;
    int use_container;
    struct drop_record far *amount_record;
    char input[8];
    register int amount;
    register int key;

    if (actor->hands == 0) {
        write_message_line(drop_no_hands);
        goto failed;
    }
    clear_screen_entries();
    selected = notify_matching_items(actor, 0, 0);
    if (selected == 0)
        goto nothing_dropped;

    if (actor->hands->secondary == selected &&
        actor->hands->paired == selected) {
        copy_text(message_buffer, drop_remove_first);
        append_text(message_buffer, format_item_display_name(selected));
        append_text(message_buffer, drop_remove_suffix);
        write_message_line(message_buffer);
        goto failed;
    }

    amount = 1;
    if ((amount_record = find_record_by_key_8(
             selected->records, 10)) != 0 &&
        amount_record->amount > 1) {
        write_message_line(format_item_display_name(selected));
        format_message(message_buffer, drop_amount_prompt,
                       amount_record->amount);
        write_message_line(message_buffer);
        read_text_value(input);
        amount = parse_text_value(input);
        if (amount == 0)
            goto nothing_dropped;
    }

    use_container = 0;
    ground_item = special_object_lists[
        special_shared.map[actor->row][actor->column].objects];
    goto scan_condition;

scan_body:
    definition = &definition_groups[ground_item->group]
                                   [ground_item->type];
    descriptor = &definition->descriptors[ground_item->variant];
    if ((descriptor->flags & 0x8000) == 0)
        goto advance_noncontainer;
    if (find_record_by_key_8(ground_item->records, 0x53) == 0)
        goto advance_one;

    copy_text(message_buffer, drop_container_prefix);
    append_text(message_buffer, format_item_display_name(ground_item));
    append_text(message_buffer, drop_container_suffix);
    key = 0;
    while (key != 0x1b && key != 'n' && key != 'y') {
        write_message_line(message_buffer);
        key = read_key_code();
    }
    if (key != 0x1b)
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
    if ((ground_item->flags & 0x10) == 0)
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
    if (actor->hands->primary == selected ||
        actor->hands->secondary == selected)
        goto held_item;

    if (random_below(100) >
        total_actor_effect(actor, 0x41e,
                           actor->stats->resistance) * 6) {
        write_message_line(drop_twitch);
        place_current_linked_target(actor);
    }
    if (amount_record != 0 && amount_record->amount > amount) {
        copy = clone_object_record(selected);
        copy->row = actor->row;
        copy->column = actor->column;
        visit_chained_owner_actions(copy, 0x3f0);
        amount_record->amount -= amount;
        if ((amount_record = find_record_by_key_8(
                 copy->records, 10)) != 0) {
            if (amount > 1)
                amount_record->amount = amount;
            else
                remove_amount_record(copy, amount_record);
        }
        selected = copy;
        goto place_result;
    }
    unlink_actor_node(actor, selected);
    goto detach_complete;

held_item:
    if (visit_chained_owner_actions(selected, 0x3eb) != 0)
        goto succeeded;
    if (amount_record != 0 && amount_record->amount > amount) {
        copy = clone_object_record(selected);
        copy->row = actor->row;
        copy->column = actor->column;
        amount_record->amount -= amount;
        if ((amount_record = find_record_by_key_8(
                 copy->records, 10)) != 0) {
            if (amount > 1)
                amount_record->amount = amount;
            else
                remove_amount_record(copy, amount_record);
        }
        selected = copy;
        goto detach_complete;
    }
    if (actor->hands->primary == selected)
        actor->hands->primary = 0;
    if (actor->hands->secondary == selected)
        actor->hands->secondary = 0;

detach_complete:
    visit_chained_owner_actions(selected, 0x3ee);

place_result:
    if (use_container != 0) {
        copy = selected;
        while (copy->next != 0)
            copy = copy->next;
        copy->next = ground_item->next;
        selected->flags |= 0x10;
        if (ground_item->next != 0)
            ground_item->next->previous = selected;
        ground_item->next = selected;
        selected->previous = ground_item;
        copy_text(message_buffer, drop_put_prefix);
        append_text(message_buffer, format_item_display_name(selected));
        append_text(message_buffer, drop_container_join);
        append_text(message_buffer,
                    format_item_display_name(ground_item));
    } else {
        place_item_on_map(actor->row, actor->column, selected);
        copy_text(message_buffer, drop_prefix);
        append_text(message_buffer, format_item_display_name(selected));
    }
    play_sound_effect(0);
    write_message_line(message_buffer);

succeeded:
    actor->action_count += actor_minimum_value(actor);
    return 1;
}
