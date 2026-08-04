#include "gstate.h"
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

extern unsigned char nd003a;
extern unsigned char actor_detach_error;
extern char far shared_message_buffer[];
#define special_shared \
    (*(struct drop_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define definition_groups \
    ((struct drop_definition far * far *)(&nd003a + 16765U))
#define special_object_lists \
    (*(struct drop_item far * far * near *)&actor_detach_error)
#define message_buffer shared_message_buffer

extern int clear_screen_entries(void);
extern void far *notify_matching_items();
extern int write_message_line(char far *message);
extern int strcpy();
extern int strcat();
extern char far *format_item_display_name();
extern int sprintf(char far *destination, char far *format, ...);
extern int read_text_input(char far *buffer);
extern int atol(char far *buffer);
extern int read_key_code();
extern void far *find_record_by_key_8();
extern int random_below(int upper);
extern int total_actor_effect();
extern int place_current_linked_target();
extern int unlink_actor_node();
extern void far *clone_object_record();
extern int detach_and_free_object_run();
extern int visit_chained_owner_actions();
extern int place_map_object(int row, int column,
                             struct drop_item far *item);
extern int play_sound_effect(int effect);
extern int actor_minimum_value();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define drop_remove_first ((char near *)&nd005 + 6097)
#define drop_remove_suffix ((char near *)&nd005 + 6119)
#define drop_no_hands ((char near *)&nd005 + 6176)
#define drop_nothing ((char near *)&nd005 + 6219)
#define drop_amount_prompt ((char near *)&nd005 + 6235)
#define drop_container_prefix ((char near *)&nd005 + 6255)
#define drop_container_join ((char near *)&nd005 + 6261)
#define drop_container_suffix ((char near *)&nd005 + 6269)
#define drop_prefix ((char near *)&nd005 + 6284)
#define drop_put_prefix ((char near *)&nd005 + 4742)
#define drop_twitch ((char near *)&nd005 + 5474)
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
        strcpy(message_buffer, drop_remove_first);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, drop_remove_suffix);
        write_message_line(message_buffer);
        goto failed;
    }

    amount = 1;
    if ((amount_record = find_record_by_key_8(
             selected->records, 10)) != 0 &&
        amount_record->amount > 1) {
        write_message_line(format_item_display_name(selected));
        sprintf(message_buffer, drop_amount_prompt,
                       amount_record->amount);
        write_message_line(message_buffer);
        read_text_input(input);
        amount = atol(input);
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

    strcpy(message_buffer, drop_container_prefix);
    strcat(message_buffer, format_item_display_name(ground_item));
    strcat(message_buffer, drop_container_suffix);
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
                detach_and_free_object_run(copy, amount_record);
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
                detach_and_free_object_run(copy, amount_record);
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
        strcpy(message_buffer, drop_put_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, drop_container_join);
        strcat(message_buffer,
                    format_item_display_name(ground_item));
    } else {
        place_map_object(actor->row, actor->column, selected);
        strcpy(message_buffer, drop_prefix);
        strcat(message_buffer, format_item_display_name(selected));
    }
    play_sound_effect(0);
    write_message_line(message_buffer);

succeeded:
    actor->action_count += actor_minimum_value(actor);
    return 1;
}

#undef message_buffer
#undef special_object_lists
#undef definition_groups
#undef special_shared
