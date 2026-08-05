#include "qapi.h"
#include "gstate.h"
#include "menus.h"
/* Item-throw command. Recovered from MAJIK.EXE. */
/* T throw-item action recovered from MAJIK.EXE. */

#ifndef QMAJIK_NATIVE_DATA_MENU
extern unsigned char menu_display_data;
#endif
#define action_blocked_message \
    QMAJIK_MENU_ACTION_BLOCKED_NEAR(menu_display_data)

#ifndef __clang__
extern void far *notify_matching_items();
#endif
#ifndef __clang__
extern int resolve_record_position();
#endif
#ifndef __clang__
extern int run_tag_items();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int place_current_linked_target();
#endif
#ifndef __clang__
extern int unlink_actor_node();
#endif
#ifndef __clang__
extern void far *clone_object_record();
#endif
#ifndef __clang__
extern int unlink_node();
#endif
#ifndef __clang__
extern int free_record_chain();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int run_tag_items();
#endif
#ifndef __clang__
extern int start_item_flight(qmajik_actor far *actor,
                             qmajik_item far *item,
                             int row, int column);
#endif
#ifndef __clang__
extern int refresh_actor_view_edges(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define throw_aborted ((char near *)&menu_display_data + 5460)
#define throw_twitch ((char near *)&menu_display_data + 5474)
#define throw_succeeded ((char near *)&menu_display_data + 5492)
#define throw_nothing ((char near *)&menu_display_data + 5502)
#define throw_no_hands ((char near *)&menu_display_data + 5518)
#else
static char throw_aborted[] = "throw aborted";
static char throw_twitch[] = "your hands twitch";
static char throw_succeeded[] = "nice toss";
static char throw_nothing[] = "Nothing thrown.";
static char throw_no_hands[] = "You have no hands!";
#endif

/* t command: pick an item and a target square, split one off a stack
   when needed, then hand the flight to start_item_flight. Tag 0x3eb lets
   a held item refuse to leave the hand; 0x3ee runs its departure. */
int throw_item(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_item far *thrown;
    qmajik_pool_record far *quantity;
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;

    if (actor == shared_game_state.hero &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }

    row = actor->row;
    column = actor->column;
    row_pointer = &row;
    column_pointer = &column;
    if (actor->equipment_slots == 0)
        goto no_hands;

    item = notify_matching_items(actor, 0, 0);
    if (item == 0)
        goto nothing_thrown;
    if (resolve_record_position(actor, row_pointer,
                                column_pointer) == 0) {
        write_message_line(throw_aborted);
        goto failed;
    }

    if ((actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item &&
         run_tag_items(actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT],
                                     QMAJIK_TAG_FASTENED_ITEM) != 0) ||
        (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item &&
         actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
         run_tag_items(actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT],
                                     QMAJIK_TAG_FASTENED_ITEM) != 0)) {
        actor->stored_moves += pace_after_effects(actor);
        goto succeeded;
    }

    quantity = find_record_by_kind(item->effects, 10);
    if (quantity == 0 || quantity->magnitude == 1) {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item) {
            /* Fumble roll: d100 against six times the effect-0x41e
               total over the second base stat. */
            if (random_below(100) >
                total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                                   actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 6) {
                write_message_line(throw_twitch);
                place_current_linked_target(actor);
            }
            unlink_actor_node(actor, item);
        }
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item) {
            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;

        item->row = actor->row;
        item->column = actor->column;
        thrown = item;
    } else {
        --quantity->magnitude;
        thrown = clone_object_record(item);
        thrown->row = actor->row;
        thrown->column = actor->column;
        quantity = find_record_by_kind(thrown->effects, 10);
        if (thrown->effects == quantity)
            thrown->effects = quantity->next;
        unlink_node(quantity);
        free_record_chain(quantity);
    }

    write_message_line(throw_succeeded);
    run_tag_items(item, QMAJIK_TAG_DEPARTURE);
    start_item_flight(actor, thrown, *row_pointer, *column_pointer);
    refresh_actor_view_edges(actor);
    actor->stored_moves += pace_after_effects(actor) / 2 + 1;

succeeded:
    return 1;

nothing_thrown:
    write_message_line(throw_nothing);
    goto failed;

no_hands:
    write_message_line(throw_no_hands);

failed:
    return 0;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef throw_no_hands
#undef throw_nothing
#undef throw_succeeded
#undef throw_twitch
#undef throw_aborted
#undef action_blocked_message
#endif

#undef special_shared
