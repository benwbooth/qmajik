/* W wear-equipment action recovered from MAJIK.EXE. */

struct wear_item {
    struct wear_item far *next;
    struct wear_item far *previous;
    char unused_0008[5];
    unsigned char row;
    unsigned char column;
    unsigned char variant;
    unsigned int flags;
    unsigned char type;
    unsigned char group;
    void far *records;
};

struct wear_equipment {
    struct wear_item far *slots[16];
};

struct wear_stats {
    char unused_0000[7];
    unsigned char resistance;
};

struct wear_actor {
    char unused_0000[0x14];
    struct wear_stats far *stats;
    struct wear_item far *inventory;
    struct wear_equipment far *equipment;
    char unused_0020[4];
    int action_count;
    char unused_0026[5];
    unsigned char row;
    unsigned char column;
    char unused_002d[3];
    unsigned char state_flags;
};

struct wear_shared_state {
    char unused_0000[0x143];
    struct wear_actor far *current_actor;
};

struct wear_descriptor {
    char unused_0000[0x1d];
    unsigned int slot_flags;
    unsigned int chain_flags;
};

struct wear_definition {
    char unused_0000[5];
    struct wear_descriptor far *descriptors;
    char unused_0009[2];
};

extern struct wear_shared_state special_shared;
extern struct wear_definition far * far definition_groups[];
int menu_list_count;
char far *action_blocked_message;
char far *action_nothing_selected_message;
extern char far message_buffer[];

extern int clear_screen_entries(void);
extern struct wear_item far *notify_matching_items(
    struct wear_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
extern int select_actor_hand_slot(struct wear_actor far *actor);
extern int find_available_hand_slot(struct wear_actor far *actor,
                                    struct wear_item far *item);
extern int visit_chained_owner_actions(struct wear_item far *item,
                                       int wanted_kind);
extern int random_below(int upper);
extern int total_actor_effect(struct wear_actor far *actor,
                              int kind, int value);
extern int place_current_linked_target(struct wear_actor far *actor);
extern int unlink_actor_node(struct wear_actor far *actor,
                             struct wear_item far *item);
extern int insert_inventory_chain(struct wear_actor far *actor,
                                  struct wear_item far *item);
extern int copy_text(char far *destination, char far *source);
extern int append_text(char far *destination, char far *source);
extern char far *format_item_display_name(struct wear_item far *item);
extern int write_message_line(char far *message);
extern int play_sound_effect(int effect);
extern int visit_wear_actions(struct wear_item far *item,
                              int wanted_kind);
extern int actor_minimum_value(struct wear_actor far *actor);
extern int refresh_actor_item(struct wear_actor far *actor,
                              struct wear_item far *item);

static char wear_no_pack[] = "nothing in your pack!";
static char wear_while_flying[] = "cannot wear things while flying!";
static char wear_nothing_to_fast[] = "nothing to fasten it to!";
static char wear_too_many_pins[] = "no room for more pins!";
static char wear_remove_first[] = "remove the one you are wearing first!";
static char wear_twitch[] = "your hands twitch";
static char wear_article[] = "the";
static char wear_pack_suffix_text[] = " goes in the pack.";
static char wear_prefix[] = "You put on the";
static char far *wear_pack_suffix = wear_pack_suffix_text;

int action_w(struct wear_actor far *actor)
{
    struct wear_item far *selected;
    struct wear_item far * far *equipment_cursor;
    struct wear_item far *chain_cursor;
    struct wear_descriptor far *descriptor;
    struct wear_definition far *definition;
    register int index;

    if (actor == special_shared.current_actor &&
        (actor->state_flags & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }
    if (actor->inventory == 0) {
        write_message_line(wear_no_pack);
        goto failed;
    }
    if ((actor->state_flags & 0x10) != 0) {
        write_message_line(wear_while_flying);
        goto failed;
    }

    clear_screen_entries();
    selected = notify_matching_items(actor, 0x3ff, 0x4000);
    if (menu_list_count == 0)
        goto failed;
    if (selected == 0) {
        write_message_line(action_nothing_selected_message);
        goto failed;
    }

    equipment_cursor = actor->equipment->slots;
    definition = &definition_groups[selected->group][selected->type];
    descriptor = &definition->descriptors[selected->variant];
    if ((descriptor->chain_flags & 0x4000) == 0)
        goto regular_item;

    if ((index = select_actor_hand_slot(actor)) < 0) {
        write_message_line(wear_nothing_to_fast);
        goto failed;
    }
    equipment_cursor += index;
    chain_cursor = *equipment_cursor;
    for (index = 0; chain_cursor != 0; ++index)
        chain_cursor = chain_cursor->next;
    if (index > 7) {
        write_message_line(wear_too_many_pins);
        goto failed;
    }

    if (actor->equipment->slots[0] != selected &&
        actor->equipment->slots[1] != selected) {
        if (random_below(100) >
            total_actor_effect(actor, 0x41e,
                               actor->stats->resistance) * 6) {
            write_message_line(wear_twitch);
            place_current_linked_target(actor);
        }
        unlink_actor_node(actor, selected);
    } else {
        if (actor->equipment->slots[0] == selected) {
            if (visit_chained_owner_actions(selected, 0x3eb) != 0)
                goto finished;
            actor->equipment->slots[0] = 0;
        }
        if (actor->equipment->slots[1] == selected) {
            if (visit_chained_owner_actions(selected, 0x3eb) != 0)
                goto finished;
            actor->equipment->slots[1] = 0;
        }
    }
    visit_chained_owner_actions(selected, 0x3ee);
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
        write_message_line(wear_remove_first);
        goto failed;
    }
    goto regular_item_selected;

failed:
    return 0;

regular_item_selected:
    if (actor->equipment->slots[0] != selected &&
        actor->equipment->slots[1] != selected) {
        if (random_below(100) >
            total_actor_effect(actor, 0x41e,
                               actor->stats->resistance) * 6) {
            write_message_line(wear_twitch);
            place_current_linked_target(actor);
        }
        unlink_actor_node(actor, selected);
    } else {
        if (actor->equipment->slots[0] == selected) {
            if (visit_chained_owner_actions(selected, 0x3eb) != 0)
                goto finished;
            actor->equipment->slots[0] = 0;
        }
        if (actor->equipment->slots[1] == selected) {
            if (visit_chained_owner_actions(selected, 0x3eb) != 0)
                goto finished;
            actor->equipment->slots[1] = 0;
        }
    }
    visit_chained_owner_actions(selected, 0x3ee);

    if ((descriptor->slot_flags & 0x100) != 0) {
        if (actor->equipment->slots[1] != 0) {
            if (visit_chained_owner_actions(
                    actor->equipment->slots[1], 0x3eb) == 0)
                goto replace_secondary;

finished:
            actor->action_count += actor_minimum_value(actor);
            goto succeeded;

replace_secondary:
            if (insert_inventory_chain(
                    actor, actor->equipment->slots[1]) == 0) {
                copy_text(message_buffer, wear_article);
                append_text(message_buffer,
                            format_item_display_name(
                                actor->equipment->slots[1]));
                append_text(message_buffer, wear_pack_suffix);
                write_message_line(message_buffer);
            }
            if (actor->equipment->slots[1] ==
                actor->equipment->slots[0])
                actor->equipment->slots[0] = 0;
        }
        actor->equipment->slots[1] = selected;
    }
    equipment_cursor += index;
    *equipment_cursor = selected;

equipped:
    play_sound_effect(0);
    copy_text(message_buffer, wear_prefix);
    append_text(message_buffer, format_item_display_name(selected));
    write_message_line(message_buffer);
    visit_wear_actions(selected, 0x3e9);
    actor->action_count += actor_minimum_value(actor);
    refresh_actor_item(actor, selected);

succeeded:
    return 1;
}
