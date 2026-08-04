#include "gstate.h"
/* W wear-equipment action recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family). */
struct wear_item {
    struct wear_item far *next;
    struct wear_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: 0x1 next item is fastened on */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    void far *effects;          /* +0x14: the item's effect chain */
};

/* The sixteen equipment slots; captions at nd005+0x12da run right hand,
   left hand, shield arm, belt, head, neck, hands, feet, wrists, fingers,
   armor, cloak. */
struct wear_equipment {
    struct wear_item far *slots[16];
};

/* Head of the 28-byte stats block; the fumble check totals effect 0x41e
   over the second base stat (not pinned to a named attribute). */
struct wear_stats {
    unsigned char stat_copy[6];
    unsigned char base_stat_first;
    unsigned char base_stat_second;
};

/* Partial view of a creature record (recomp/NAMING.md). */
struct wear_actor {
    struct wear_actor far *next;
    struct wear_actor far *previous;
    void far *effects;          /* +0x08: the creature's own effect chain */
    void far *active_state;     /* +0x0c: header flags/tag words */
    void far *quarry;           /* +0x10 */
    struct wear_stats far *stats;       /* +0x14 */
    struct wear_item far *pack;         /* +0x18: carried-inventory chain */
    struct wear_equipment far *equipment;       /* +0x1c */
    unsigned char spare_bytes[4];       /* +0x20: cleared on reuse; no recovered reader */
    int action_count;           /* +0x24: turn credit spent by acting */
    unsigned char variant;      /* +0x26 */
    unsigned char kind_index;   /* +0x27 */
    unsigned char level;        /* +0x28 */
    unsigned char armour;       /* +0x29 */
    unsigned char shield;       /* +0x2a */
    unsigned char row;
    unsigned char column;
    unsigned char state_flags;  /* +0x2d */
    unsigned char glyph;        /* +0x2e */
    unsigned char temperament;  /* +0x2f */
    unsigned char modes;        /* +0x30: 0x4 blocked by the shopkeeper, 0x10 flying */
};

/* View of the game-state block: only the hero pointer at +0x143 is read. */
struct wear_shared_state {
    unsigned char state_before_hero[0x143];
    struct wear_actor far *hero;        /* +0x143 (0x4_06B3): the hero pointer */
};

/* 33-byte variant descriptor (catalog 7): the category word's low ten
   bits name wear locations; flag 0x4000 marks an item that fastens onto
   a worn one (a pin) instead of filling a slot. */
struct wear_descriptor {
    unsigned char dice_and_pointer_fields[0x1d];
    unsigned int categories;    /* +0x1d */
    unsigned int flags;         /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct wear_definition {
    unsigned char undecoded[5];
    struct wear_descriptor far *descriptors;    /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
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

/* W command: wear an item from the pack or a hand. A pin (descriptor
   flag 0x4000) is appended to the fastened chain of a worn item picked
   through select_actor_hand_slot (at most eight links); anything else
   goes to the free slot its category bits name, and a shield-arm item
   (category bit 0x100) also displaces the left hand's load into the
   pack. Tag 0x3eb lets a held item refuse to leave the hand; 0x3ee runs
   its departure and kind 0x3e9 its on-wear effects. */
int action_w(struct wear_actor far *actor)
{
    struct wear_item far *selected;
    struct wear_item far * far *equipment_cursor;
    struct wear_item far *chain_cursor;
    struct wear_descriptor far *descriptor;
    struct wear_definition far *kind_entry;
    register int index;

    if (actor == special_shared.hero &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }
    if (actor->pack == 0) {
        write_message_line(wear_no_pack);
        goto failed;
    }
    if ((actor->modes & 0x10) != 0) {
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
    kind_entry = &definition_groups[selected->item_class][selected->kind];
    descriptor = &kind_entry->descriptors[selected->variant];
    if ((descriptor->flags & 0x4000) == 0)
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
        /* Fumble roll: d100 against six times the effect-0x41e total
           over the second base stat. */
        if (random_below(100) >
            total_actor_effect(actor, 0x41e,
                               actor->stats->base_stat_second) * 6) {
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
    /* (flags | 1) is always non-zero, so this walks to the chain's last
       link -- kept as recovered. */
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
                               actor->stats->base_stat_second) * 6) {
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

    if ((descriptor->categories & 0x100) != 0) {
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
