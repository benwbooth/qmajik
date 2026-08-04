#include "gstate.h"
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

extern unsigned char nd003a;
extern char far shared_message_buffer[];
#define special_shared \
    (*(struct wear_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define definition_groups \
    ((struct wear_definition far * far *)(&nd003a + 16765U))
#define message_buffer shared_message_buffer
#ifdef QMAJIK_NATIVE_DATA_MENU
#define menu_list_count (*(int near *)((unsigned char near *)&nd005 + 3780))
#define action_blocked_message \
    (*(char far * near *)((unsigned char near *)&nd005 + 20))
#define action_nothing_selected_message \
    (*(char far * near *)((unsigned char near *)&nd005 + 16))
#else
int menu_list_count;
char far *action_blocked_message;
char far *action_nothing_selected_message;
#endif
extern int clear_screen_entries(void);
extern void far *notify_matching_items();
extern int select_actor_hand_slot();
extern int find_available_hand_slot();
extern int visit_chained_owner_actions();
extern int random_below(int upper);
extern int total_actor_effect();
extern int place_current_linked_target();
extern int unlink_actor_node();
extern int insert_inventory_chain();
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *format_item_display_name();
extern int write_message_line(char far *message);
extern int play_sound_effect();
extern int walk_mutating_effects(struct wear_item far *item,
                              int wanted_kind);
extern int actor_minimum_value();
extern int inspect_thirteen_link_chain(struct wear_actor far *actor,
                              struct wear_item far *item);

#ifdef QMAJIK_NATIVE_DATA_MENU
#define wear_no_pack ((char near *)&nd005 + 5795)
#define wear_while_flying ((char near *)&nd005 + 5817)
#define wear_nothing_to_fast ((char near *)&nd005 + 5850)
#define wear_too_many_pins ((char near *)&nd005 + 5875)
#define wear_remove_first ((char near *)&nd005 + 5898)
#define wear_twitch ((char near *)&nd005 + 5474)
#define wear_article ((char near *)&nd005 + 4750)
#define wear_pack_suffix \
    (*(char far * near *)((unsigned char near *)&nd005 + 12))
#define wear_prefix ((char near *)&nd005 + 5936)
#else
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
#endif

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
                strcpy(message_buffer, wear_article);
                strcat(message_buffer,
                            format_item_display_name(
                                actor->equipment->slots[1]));
                strcat(message_buffer, wear_pack_suffix);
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
    strcpy(message_buffer, wear_prefix);
    strcat(message_buffer, format_item_display_name(selected));
    write_message_line(message_buffer);
    walk_mutating_effects(selected, 0x3e9);
    actor->action_count += actor_minimum_value(actor);
    inspect_thirteen_link_chain(actor, selected);

succeeded:
    return 1;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef wear_prefix
#undef wear_pack_suffix
#undef wear_article
#undef wear_twitch
#undef wear_remove_first
#undef wear_too_many_pins
#undef wear_nothing_to_fast
#undef wear_while_flying
#undef wear_no_pack
#undef action_nothing_selected_message
#undef action_blocked_message
#undef menu_list_count
#endif

#undef message_buffer
#undef definition_groups
#undef special_shared
