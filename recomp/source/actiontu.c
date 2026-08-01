/* Uppercase-T take-off-equipment action recovered from MAJIK.EXE. */

struct takeoff_record {
    struct takeoff_record far *next;
    char unused_0004[0x10];
};

struct takeoff_item {
    struct takeoff_item far *next;
    struct takeoff_item far *previous;
    int kind;
    char unused_000a[3];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int flags;
    unsigned char type;
    unsigned char group;
    struct takeoff_record far *records;
};

struct takeoff_equipment {
    struct takeoff_item far *slots[16];
};

struct takeoff_actor {
    char unused_0000[0x1c];
    struct takeoff_equipment far *equipment;
    char unused_0020[4];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

struct takeoff_shared_state {
    char unused_0000[0x143];
    struct takeoff_actor far *current_actor;
};

struct takeoff_descriptor {
    char unused_0000[0x1f];
    unsigned int flags;
};

struct takeoff_type {
    char unused_0000[5];
    struct takeoff_descriptor far *descriptors;
    char unused_0009[2];
};

struct takeoff_definition {
    struct takeoff_type far *types;
};

extern struct takeoff_type far * far definition_groups[];
extern struct takeoff_shared_state special_shared;
int menu_list_count;
char far *action_blocked_message;
char far *action_nothing_selected_message;
extern char far message_buffer[];

extern int clear_screen_entries(void);
extern int draw_actor_inventory(struct takeoff_actor far *actor,
                                unsigned int display_mask);
extern struct takeoff_item far *select_menu_list_record(
    char far *prompt, int silent);
extern int write_message_line(char far *text);
extern struct takeoff_record far *find_record_by_key_8(
    struct takeoff_record far *records, int kind);
extern int show_generic_fatal_message(int first, int second);
extern int visit_chained_owner_actions(struct takeoff_item far *item,
                                       int wanted_kind);
extern int visit_action_nodes(struct takeoff_record far *records,
                              int wanted_kind, void far *context);
extern int insert_inventory_chain(struct takeoff_actor far *actor,
                                  struct takeoff_item far *item);
extern int play_sound_effect(int effect);
extern int copy_text(char far *destination, char far *source);
extern int append_text(char far *destination, char far *source);
extern char far *format_item_display_name(struct takeoff_item far *item);
extern int actor_minimum_value(struct takeoff_actor far *actor);

static char takeoff_prompt[] = "Take off what?";
static char takeoff_hands_first[] =
    "(P)ut things in your hand in the pack";
static char takeoff_prefix[] = "You take off the";

int action_t_upper(struct takeoff_actor far *actor)
{
    struct takeoff_item far *selected;
    struct takeoff_item far * far *equipment_cursor;
    struct takeoff_item far *chain_cursor;
    struct takeoff_descriptor far *descriptor;
    struct takeoff_type far *definition;
    register int index;

    if (actor == special_shared.current_actor &&
        (actor->state_flags & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }

    clear_screen_entries();
    draw_actor_inventory(actor, 0x3ff);
    selected = select_menu_list_record(takeoff_prompt, 1);
    if (menu_list_count == 0)
        goto failed;
    if (selected == 0) {
        write_message_line(action_nothing_selected_message);
        goto failed;
    }
    if (actor->equipment->slots[0] == selected ||
        (actor->equipment->slots[1] == selected &&
         actor->equipment->slots[2] != selected)) {
        write_message_line(takeoff_hands_first);
        goto failed;
    }
    goto selected_item;

failed:
    return 0;

selected_item:
    definition = &definition_groups[selected->group][selected->type];
    descriptor = &definition->descriptors[selected->variant];
    chain_cursor = selected;
    chain_cursor->row = actor->row;
    chain_cursor->column = actor->column;
    if ((descriptor->flags & 0x4000) == 0) {
        while (chain_cursor != 0) {
            chain_cursor->row = actor->row;
            chain_cursor->column = actor->column;
            if (find_record_by_key_8(chain_cursor->records, 0x80) != 0) {
                show_generic_fatal_message(0, 0);
                goto finished;
            }
            if ((chain_cursor->flags & 1) != 0)
                chain_cursor = chain_cursor->next;
            else
                chain_cursor = 0;
        }
        if (visit_chained_owner_actions(selected, 0x3ea) != 0)
            goto finished;
    }

    equipment_cursor = actor->equipment->slots;
    definition = &definition_groups[selected->group][selected->type];
    descriptor = &definition->descriptors[selected->variant];
    if ((descriptor->flags & 0x4000) != 0) {
        if (visit_action_nodes(selected->records, 0x3ea,
                               selected) != 0)
            goto finished;
        if ((selected->flags & 1) == 0)
            selected->previous->flags &= 0xfffe;
        selected->flags &= 0xfffe;
        selected->previous->next = selected->next;
        if (selected->next != 0)
            selected->next->previous = selected->previous;
        selected->next = 0;
        selected->previous = 0;
    } else {
        for (index = 0; index < 16; ++index) {
            if (*equipment_cursor == selected)
                *equipment_cursor = 0;
            ++equipment_cursor;
        }
    }

    selected->row = actor->row;
    selected->column = actor->column;
    visit_chained_owner_actions(selected, 0x3f0);
    insert_inventory_chain(actor, selected);
    play_sound_effect(0);
    copy_text(message_buffer, takeoff_prefix);
    append_text(message_buffer, format_item_display_name(selected));
    write_message_line(message_buffer);

finished:
    actor->action_count += actor_minimum_value(actor);
    return 1;
}
