#include "qapi.h"
#include "gstate.h"
/* Shopkeeper customer tracking recovered from MAJIK.EXE. */

enum shopkeeper_tracking_rule {
    SHOPKEEPER_GREETING_DISTANCE_LIMIT = 5,
    SHOPKEEPER_WARNING_DISTANCE_LIMIT = 6,
    SHOPKEEPER_TOWNSFOLK_KIND = 0,
    SHOPKEEPER_GUARD_VARIANT = 16
};

/* +0x143 is the hero pointer (0x4_06B3, catalog section 11). */
#define current_actor shared_game_state.hero
/* +0x13f is the live-creature chain head (0x4_06AF). */
#define active_actor_head shared_game_state.creature_list
#ifdef QMAJIK_NAV_TRANSLATION_UNIT
#define repair_tracking_actor(actor)                                  \
    clear_node_marks((struct node_groups far *)(actor))
#else
#ifndef __clang__
extern void repair_tracking_actor(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int __abs__(int operand);
#endif
extern char far shared_message_buffer[];
#define tracking_message_buffer shared_message_buffer

#ifdef QMAJIK_NAVIGATION_SHARED_DATA
char tracking_created_message[22];
char tracking_subject_prefix[6];
char tracking_subject_suffix[25];
char tracking_visible_message[38];
char tracking_lost_message[29];
#else
char tracking_created_message[] = "Welcome to my Shoppe!";
char tracking_subject_prefix[] = "Hey! ";
char tracking_subject_suffix[] = ", you have not paid yet!";
char tracking_visible_message[] = "one more step and I call the guards!!";
char tracking_lost_message[] = "You thief!! Guards! Guards!!";
#endif

/* Shopkeeper turn: while the hero is in sight and within four squares,
   greet him once (attaching the kind-0x88 watch record) and mark him
   (mode bit 2).  Once watched, search the hero's inventory and sixteen
   equipment slots for unpaid stock (item flag bit 4): holding some
   within six squares draws a warning; holding some farther away calls
   the guards - every never-noticing townsfolk of variant 0x10 on the
   live chain is roused and fixed on the hero, and the shop marks are
   cleared.  A customer who left empty-handed just loses the watch. */
int shopkeeper_track_customer(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_item far * far *slot;
    void far *record;
    qmajik_actor far *cursor;
    register int found;
    register int index;

    actor->stored_moves += pace_after_effects(actor);

    if (find_visible_actor(actor->row, actor->column,
                           current_actor->row, current_actor->column) != 0 &&
        __abs__(actor->row - current_actor->row) <
            SHOPKEEPER_GREETING_DISTANCE_LIMIT &&
        __abs__(actor->column - current_actor->column) <
            SHOPKEEPER_GREETING_DISTANCE_LIMIT) {
        current_actor->modes |= QMAJIK_CREATURE_SHOP_RESTRICTED;
        record = find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_SHOPKEEPER_WATCH);
        if (record != 0)
            return 1;
        prepend_effect_record(
            actor, QMAJIK_EFFECT_SHOPKEEPER_WATCH, 0, 0, 0, 0);
        write_message_line(tracking_created_message);
        return 1;
    }

    record = find_record_by_kind(
        actor->effects, QMAJIK_EFFECT_SHOPKEEPER_WATCH);
    if (record != 0) {
        found = 0;
        item = current_actor->inventory;
        while (item != 0) {
            if ((item->flags & QMAJIK_ITEM_SHOP_STOCK) != 0) {
                found = 1;
                break;
            }
            item = item->next;
        }

        if (found == 0 && current_actor->equipment_slots != 0) {
            slot = current_actor->equipment_slots;
            for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
                item = *slot;
                while (item != 0) {
                    if ((item->flags & QMAJIK_ITEM_SHOP_STOCK) != 0) {
                        found = 1;
                        break;
                    }
                    item = item->next;
                }
                if (found != 0)
                    break;
                ++slot;
            }
        }

        if (found != 0) {
            if (__abs__(actor->row - current_actor->row) <
                    SHOPKEEPER_WARNING_DISTANCE_LIMIT &&
                __abs__(actor->column - current_actor->column) <
                    SHOPKEEPER_WARNING_DISTANCE_LIMIT) {
                strcpy(tracking_message_buffer, tracking_subject_prefix);
                strcat(tracking_message_buffer,
                       describe_related_owner(current_actor));
                strcat(tracking_message_buffer, tracking_subject_suffix);
                write_message_line(tracking_message_buffer);
                write_message_line(tracking_visible_message);
                return 1;
            }

            current_actor->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
            write_message_line(tracking_lost_message);
            actor->modes &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
            detach_and_free_effect(actor, record);

            cursor = active_actor_head;
            while (cursor != 0) {
                if (cursor->kind_index == SHOPKEEPER_TOWNSFOLK_KIND &&
                    cursor->variant == SHOPKEEPER_GUARD_VARIANT) {
                    set_record_state(cursor, QMAJIK_CREATURE_HUNTING);
                    cursor->quarry = current_actor;
                    cursor->modes &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
                }
                cursor = cursor->next;
            }
            repair_tracking_actor(current_actor);
        } else if (__abs__(actor->row - current_actor->row) >
                       SHOPKEEPER_WARNING_DISTANCE_LIMIT ||
                   __abs__(actor->column - current_actor->column) >
                       SHOPKEEPER_WARNING_DISTANCE_LIMIT) {
            current_actor->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
            if (record != 0)
                detach_and_free_effect(actor, record);
        }
    }
    return 1;
}
