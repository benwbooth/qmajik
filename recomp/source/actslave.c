/* Monster wear and take-off actions recovered from MAJIK.EXE. */

struct slave_record {
    struct slave_record far *next;
    char unused_0004[0x10];
};

struct slave_item {
    struct slave_item far *next;
    struct slave_item far *previous;
    int quantity;
    char unused_000a[3];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int flags;
    unsigned char type;
    unsigned char group;
    struct slave_record far *records;
};

struct slave_equipment {
    struct slave_item far *slots[16];
};

struct slave_stats {
    char unused_0000[7];
    unsigned char resistance;
};

struct slave_actor {
    char unused_0000[0x14];
    struct slave_stats far *stats;
    struct slave_item far *inventory;
    struct slave_equipment far *equipment;
    char unused_0020[4];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

struct slave_descriptor {
    char unused_0000[0x1d];
    unsigned int slot_flags;
    unsigned int chain_flags;
};

struct slave_definition {
    char unused_0000[5];
    struct slave_descriptor far *descriptors;
    char unused_0009[2];
};

extern struct slave_definition far * far definition_groups[];
extern char far message_buffer[];
extern int far menu_list_count;

extern int clear_screen_entries(void);
extern int draw_actor_inventory(struct slave_actor far *actor,
                                unsigned int display_mask);
extern struct slave_item far *notify_matching_items(
    struct slave_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
extern struct slave_item far *select_menu_list_record(
    char far *prompt, int silent);
extern int select_actor_hand_slot(struct slave_actor far *actor);
extern int find_available_hand_slot(struct slave_actor far *actor,
                                    struct slave_item far *item);
extern int random_below(int upper);
extern int total_actor_effect(struct slave_actor far *actor,
                              int kind, int value);
extern int place_current_linked_target(struct slave_actor far *actor);
extern int unlink_actor_node(struct slave_actor far *actor,
                             struct slave_item far *item);
extern int insert_inventory_chain(struct slave_actor far *actor,
                                  struct slave_item far *item);
extern int visit_chained_owner_actions(struct slave_item far *item,
                                       int wanted_kind);
extern struct slave_record far *find_record_by_key_8(
    struct slave_record far *records, int kind);
extern int show_generic_fatal_message(int first, int second);
extern int visit_action_nodes(struct slave_record far *records,
                              int wanted_kind, void far *context);
extern int copy_text(char far *destination, char far *source);
extern int append_text(char far *destination, char far *source);
extern char far *format_item_display_name(struct slave_item far *item);
extern int write_message_line(char far *message);
extern int play_sound_effect(int effect);
extern int visit_wear_actions(struct slave_item far *item,
                              int wanted_kind);
extern int actor_minimum_value(struct slave_actor far *actor);
extern int refresh_actor_item(struct slave_actor far *actor,
                              struct slave_item far *item);

int wear_selected_item(struct slave_actor far *actor,
                       struct slave_item far *selected);
int detach_selected_item(struct slave_actor far *actor,
                         struct slave_item far *selected);
int takeoff_selected_item(struct slave_actor far *actor,
                          struct slave_item far *selected);

static char monster_cannot_wear[] =
    "the monster is unable to wear things";
static char monster_flying_wear[] =
    "the monster is flying and cannot wear things";
static char nothing_chosen[] = "nothing chosen";
static char monster_flying_takeoff[] =
    "the monster is flying and cannot takeoff things";
static char nothing_worn[] = "not wearing anything";
static char takeoff_prompt[] = "Take off what?";
static char nothing_to_fast[] = "there is nothing to fasten it to!";
static char no_place_to_put[] = "no place to put it";
static char article[] = "the ";
static char puts_the[] = " puts the";
static char in_pack[] = "in it's pack";
static char puts_on[] = " puts on the";
static char takes_off[] = " takes off the";

int action_w_for_actor(struct slave_actor far *actor)
{
    struct slave_item far *selected;

    if (actor->equipment == 0) {
        write_message_line(monster_cannot_wear);
        return 0;
    }
    if ((actor->state_flags & 0x10) != 0) {
        write_message_line(monster_flying_wear);
        return 0;
    }
    clear_screen_entries();
    selected = notify_matching_items(actor, 0x3ff, 0x4000);
    if (selected == 0) {
        write_message_line(nothing_chosen);
        return 0;
    }
    return wear_selected_item(actor, selected);
}

int action_t_for_actor(struct slave_actor far *actor)
{
    struct slave_item far *selected;

    if (actor->equipment == 0) {
        write_message_line(monster_cannot_wear);
        return 0;
    }
    if ((actor->state_flags & 0x10) != 0) {
        write_message_line(monster_flying_takeoff);
        return 0;
    }
    clear_screen_entries();
    draw_actor_inventory(actor, 0x3ff);
    if (menu_list_count == 0) {
        write_message_line(nothing_worn);
        return 0;
    }
    selected = select_menu_list_record(takeoff_prompt, 1);
    if (selected == 0) {
        write_message_line(nothing_chosen);
        return 0;
    }
    return takeoff_selected_item(actor, selected);
}

int wear_selected_item(struct slave_actor far *actor,
                       struct slave_item far *selected)
{
    struct slave_item far * far *equipment_cursor;
    struct slave_item far *chain_cursor;
    struct slave_descriptor far *descriptor;
    struct slave_definition far *definition;
    register int index;

    equipment_cursor = actor->equipment->slots;
    definition = &definition_groups[selected->group][selected->type];
    descriptor = &definition->descriptors[selected->variant];
    if ((descriptor->chain_flags & 0x4000) == 0)
        goto regular_item;

    if ((index = select_actor_hand_slot(actor)) < 0) {
        write_message_line(nothing_to_fast);
        goto failed;
    }
    equipment_cursor += index;
    if (detach_selected_item(actor, selected) != 0)
        goto succeeded;
    chain_cursor = *equipment_cursor;
    while (chain_cursor->next != 0 &&
           (chain_cursor->flags | 1) != 0)
        chain_cursor = chain_cursor->next;
    chain_cursor->next = selected;
    selected->previous = chain_cursor;
    chain_cursor->flags |= 1;
    goto equipped;

regular_item:
    if ((index = find_available_hand_slot(actor, selected)) < 0) {
        write_message_line(no_place_to_put);
        goto failed;
    }
    goto regular_item_selected;

failed:
    return 0;

regular_item_selected:
    if (detach_selected_item(actor, selected) != 0)
        goto succeeded;

    if ((descriptor->slot_flags & 0x100) != 0) {
        if (actor->equipment->slots[1] != 0) {
            if (visit_chained_owner_actions(
                    actor->equipment->slots[1], 0x3eb) != 0)
                goto finished;
            insert_inventory_chain(actor, actor->equipment->slots[1]);
            copy_text(message_buffer, article);
            append_text(message_buffer, format_item_display_name(actor));
            append_text(message_buffer, puts_the);
            append_text(message_buffer,
                        format_item_display_name(
                            actor->equipment->slots[1]));
            append_text(message_buffer, in_pack);
            write_message_line(message_buffer);
            if (actor->equipment->slots[1] ==
                actor->equipment->slots[0])
                actor->equipment->slots[0] = 0;
        }
        actor->equipment->slots[1] = selected;
    }
    equipment_cursor += index;
    *equipment_cursor = selected;

equipped:
    copy_text(message_buffer, article);
    append_text(message_buffer, format_item_display_name(actor));
    append_text(message_buffer, puts_on);
    append_text(message_buffer, format_item_display_name(selected));
    play_sound_effect(0);
    write_message_line(message_buffer);
    visit_wear_actions(selected, 0x3e9);

finished:
    actor->action_count += actor_minimum_value(actor);
succeeded:
    return 1;
}

int detach_selected_item(struct slave_actor far *actor,
                         struct slave_item far *selected)
{
    if (actor->equipment->slots[0] != selected &&
        actor->equipment->slots[1] != selected) {
        unlink_actor_node(actor, selected);
        goto zero_return;
    }
    if (actor->equipment->slots[0] == selected) {
        if (visit_chained_owner_actions(selected, 0x3eb) != 0)
            goto finished;
        actor->equipment->slots[0] = 0;
    }
    if (actor->equipment->slots[1] != selected)
        goto zero_return;
    if (visit_chained_owner_actions(selected, 0x3eb) == 0)
        goto clear_secondary;

finished:
    actor->action_count += actor_minimum_value(actor);
    return 1;

clear_secondary:
    actor->equipment->slots[1] = 0;
zero_return:
    return 0;
}

int takeoff_selected_item(struct slave_actor far *actor,
                          struct slave_item far *selected)
{
    struct slave_item far * far *equipment_cursor;
    struct slave_item far *chain_cursor;
    struct slave_descriptor far *descriptor;
    struct slave_definition far *definition;
    register int index;

    definition = &definition_groups[selected->group][selected->type];
    descriptor = &definition->descriptors[selected->variant];
    chain_cursor = selected;
    chain_cursor->row = actor->row;
    chain_cursor->column = actor->column;
    if ((descriptor->chain_flags & 0x4000) == 0) {
        while (chain_cursor != 0) {
            chain_cursor->row = actor->row;
            chain_cursor->column = actor->column;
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
    if ((descriptor->chain_flags & 0x4000) != 0) {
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

    insert_inventory_chain(actor, selected);
    copy_text(message_buffer, article);
    append_text(message_buffer, format_item_display_name(actor));
    append_text(message_buffer, takes_off);
    append_text(message_buffer, format_item_display_name(selected));
    play_sound_effect(0);
    write_message_line(message_buffer);

finished:
    actor->action_count += actor_minimum_value(actor);
    return 1;
}
