#include "qapi.h"
#include "actors.h"
#include "menus.h"
/* Monster wear and take-off actions recovered from MAJIK.EXE. */

/* Item variant descriptor, 33 bytes (catalog section 7). */
/* Item kind entry, 11 bytes (catalog section 7). */
#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
/* Per-class kind-table pointers (item_definition_data+16765; the class-tables region
   the catalog places at 0x4_4C67, section 7). */
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define message_buffer ((char far *)shared_message_buffer)
#else
extern qmajik_item_kind far * far definition_groups[];
extern char far message_buffer[];
#endif
extern int far menu_list_count;
extern unsigned char far menu_display_data;
/* How many entries the last inventory menu drew (menu_display_data+0xEC4). */
#define menu_list_count QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)

#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int draw_actor_inventory(qmajik_actor far *actor,
                                unsigned int display_mask);
#endif
#ifndef __clang__
extern qmajik_item far *select_menu_list_record(
    char far *prompt, int silent);
#endif
#ifndef __clang__
extern int select_pin_anchor_slot(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int find_free_equipment_slot(qmajik_actor far *actor,
                                    qmajik_item far *item);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int place_current_linked_target(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int run_tag_items(void far *item, int wanted_kind);
#endif
#ifndef __clang__
extern int show_cursed_item_message(int item_context,
                                    int removal_mode);
#endif
#ifndef __clang__
extern char far *format_item_display_name(qmajik_item far *item);
#endif
#ifndef __clang__
extern int walk_mutating_effects(qmajik_item far *item,
                                 int wanted_kind);
#endif
#ifndef __clang__
extern int refresh_actor_item(qmajik_actor far *actor,
                              qmajik_item far *item);
#endif

int wear_selected_item(qmajik_actor far *actor,
                       qmajik_item far *selected);
int detach_selected_item(qmajik_actor far *actor,
                         qmajik_item far *selected);
int takeoff_selected_item(qmajik_actor far *actor,
                          qmajik_item far *selected);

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
#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
/* The "the " string inside the game-state block (DGROUP offset 293). */
#define article ((char near *)293)
#else
static char article[] = "the ";
#endif
static char puts_the[] = " puts the";
static char in_pack[] = "in it's pack";
static char puts_on[] = " puts on the";
static char takes_off[] = " takes off the";

/* Monster 'wear' command: refused without an equipment block or while
   flying (mode 0x10); otherwise the chosen item goes to
   wear_selected_item. */
int action_w_for_actor(qmajik_actor far *actor)
{
    qmajik_item far *selected;

    if (actor->equipment_slots == 0) {
        write_message_line(monster_cannot_wear);
        return 0;
    }
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(monster_flying_wear);
        return 0;
    }
    clear_screen_entries();
    selected = notify_matching_items(
        actor, QMAJIK_ITEM_LOCATION_MASK, QMAJIK_CATEGORY_WEARABLE);
    if (selected == 0) {
        write_message_line(nothing_chosen);
        return 0;
    }
    return wear_selected_item(actor, selected);
}

/* Monster 'take off' command: same guards, then the worn-item menu
   picks what takeoff_selected_item removes. */
int action_t_for_actor(qmajik_actor far *actor)
{
    qmajik_item far *selected;

    if (actor->equipment_slots == 0) {
        write_message_line(monster_cannot_wear);
        return 0;
    }
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(monster_flying_takeoff);
        return 0;
    }
    clear_screen_entries();
    draw_actor_inventory(actor, QMAJIK_ITEM_LOCATION_MASK);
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

/* Put the item on.  Fastenable items (descriptor flag 0x4000) chain
   onto the end of a chosen hand slot's item (item flag bit 1 links the
   chain); ordinary items take a free slot, and one whose category bit
   0x100 claims slot 1 first sends the current occupant back to the
   pack.  Kind 0x3eb lets a held item veto its removal; kind 0x3e9
   fires the worn item's on-wear effects. */
int wear_selected_item(qmajik_actor far *actor,
                       qmajik_item far *selected)
{
    qmajik_item far * far *equipment_cursor;
    qmajik_item far *chain_cursor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *definition;
    register int index;

    equipment_cursor = actor->equipment_slots;
    definition = &definition_groups[selected->item_class][selected->kind];
    descriptor = &definition->variants[selected->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_FASTENS_TO_ITEM) == 0)
        goto regular_item;

    if ((index = select_pin_anchor_slot(actor)) < 0) {
        write_message_line(nothing_to_fast);
        goto failed;
    }
    equipment_cursor += index;
    if (detach_selected_item(actor, selected) != 0)
        goto succeeded;
    chain_cursor = *equipment_cursor;
    while (chain_cursor->next != 0 &&
           (chain_cursor->flags | 1) != 0)  /* (sic: |, always true) */
        chain_cursor = chain_cursor->next;
    chain_cursor->next = selected;
    selected->previous = chain_cursor;
    chain_cursor->flags |= 1;
    goto equipped;

regular_item:
    if ((index = find_free_equipment_slot(actor, selected)) < 0) {
        write_message_line(no_place_to_put);
        goto failed;
    }
    goto regular_item_selected;

failed:
    return 0;

regular_item_selected:
    if (detach_selected_item(actor, selected) != 0)
        goto succeeded;

    if ((descriptor->categories & QMAJIK_CATEGORY_SHIELD_ARM) != 0) {
        if (actor->equipment_slots[1] != 0) {
            if (run_tag_items(
                    actor->equipment_slots[1], QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto finished;
            insert_inventory_chain(actor, actor->equipment_slots[1]);
            strcpy(message_buffer, (char far *)article);
            strcat(message_buffer, describe_related_owner(actor));
            strcat(message_buffer, puts_the);
            strcat(message_buffer,
                   format_item_display_name(
                       actor->equipment_slots[1]));
            strcat(message_buffer, in_pack);
            write_message_line(message_buffer);
            if (actor->equipment_slots[1] ==
                actor->equipment_slots[0])
                actor->equipment_slots[0] = 0;
        }
        actor->equipment_slots[1] = selected;
    }
    equipment_cursor += index;
    *equipment_cursor = selected;

equipped:
    strcpy(message_buffer, (char far *)article);
    strcat(message_buffer, describe_related_owner(actor));
    strcat(message_buffer, puts_on);
    strcat(message_buffer, format_item_display_name(selected));
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    write_message_line(message_buffer);
    walk_mutating_effects(selected, QMAJIK_TAG_ON_WEAR);

finished:
    actor->stored_moves += pace_after_effects(actor);
succeeded:
    return 1;
}

/* Free the item from wherever it is held.  Pack items just unlink; an
   item in hand slot 0 or 1 may veto (kind 0x3eb) - a veto still costs
   the turn.  Returns non-zero when the caller must stop. */
int detach_selected_item(qmajik_actor far *actor,
                         qmajik_item far *selected)
{
    if (actor->equipment_slots[0] != selected &&
        actor->equipment_slots[1] != selected) {
        unlink_actor_node(actor, selected);
        goto zero_return;
    }
    if (actor->equipment_slots[0] == selected) {
        if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
            goto finished;
        actor->equipment_slots[0] = 0;
    }
    if (actor->equipment_slots[1] != selected)
        goto zero_return;
    if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) == 0)
        goto clear_secondary;

finished:
    actor->stored_moves += pace_after_effects(actor);
    return 1;

clear_secondary:
    actor->equipment_slots[1] = 0;
zero_return:
    return 0;
}

/* Take the item off.  Ordinary items stamp their fastened chain with
   the actor's square and may be vetoed by kind 0x3ea (on-take-off);
   fastened items (descriptor flag 0x4000) instead unlink from their
   chain, clearing the link bits.  Either way the item returns to the
   pack with a message. */
int takeoff_selected_item(qmajik_actor far *actor,
                          qmajik_item far *selected)
{
    qmajik_item far * far *equipment_cursor;
    qmajik_item far *chain_cursor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *definition;
    register int index;

    definition = &definition_groups[selected->item_class][selected->kind];
    descriptor = &definition->variants[selected->variant];
    chain_cursor = selected;
    chain_cursor->row = actor->row;
    chain_cursor->column = actor->column;
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_FASTENS_TO_ITEM) == 0) {
        while (chain_cursor != 0) {
            chain_cursor->row = actor->row;
            chain_cursor->column = actor->column;
            if ((chain_cursor->flags & 1) != 0)
                chain_cursor = chain_cursor->next;
            else
                chain_cursor = 0;
        }
        if (run_tag_items(selected, QMAJIK_TAG_ON_TAKE_OFF) != 0)
            goto finished;
    }

    equipment_cursor = actor->equipment_slots;
    definition = &definition_groups[selected->item_class][selected->kind];
    descriptor = &definition->variants[selected->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_FASTENS_TO_ITEM) != 0) {
        if (any_effect_handles(selected->effects, QMAJIK_TAG_ON_TAKE_OFF,
                               selected) != 0)
            goto finished;
        if ((selected->flags & 1) == 0)
            selected->previous->flags &= QMAJIK_CLEAR_WORD_BIT_0_MASK;
        selected->flags &= QMAJIK_CLEAR_WORD_BIT_0_MASK;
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
    strcpy(message_buffer, (char far *)article);
    strcat(message_buffer, describe_related_owner(actor));
    strcat(message_buffer, takes_off);
    strcat(message_buffer, format_item_display_name(selected));
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    write_message_line(message_buffer);

finished:
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef menu_list_count
#ifdef QMAJIK_NAVIGATION_TRANSLATION_UNIT
#undef message_buffer
#undef definition_groups
#endif
