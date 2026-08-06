#include "qapi.h"
#include "gstate.h"
/* Monster item-throwing at its quarry, recovered from MAJIK.EXE. */

enum throw_item_message_offset {
    THROW_ITEM_MISSING_MESSAGE_OFFSET = 2483,
    THROW_ITEM_FORMAT_OFFSET = 2487
};

enum actor_throw_rule {
    ACTOR_THROW_MAXIMUM_DISTANCE = 10,
    ACTOR_THROW_SINGLE_ITEM = 1,
    ACTOR_THROW_PACE_DIVISOR = 2,
    ACTOR_THROW_PACE_BASE = 1,
    ACTOR_THROW_KIND_VARIANTS_OFFSET = 7206
};

extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
/* +0x143: the hero far pointer (0x4_06B3). */
#define throwing_hero \
    shared_game_state.hero
#define thrown_definition_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* The throwable kind's variant table (item_definition_data+7206): an item may be
   thrown when its kind entry carries this variants pointer. */
#define throwable_kind_variants \
    (*(char far *) \
         (&item_definition_data + ACTOR_THROW_KIND_VARIANTS_OFFSET))
#define throwing_message_buffer shared_message_buffer


#define missing_throw_item_message \
    QMAJIK_COMMAND_TEXT(THROW_ITEM_MISSING_MESSAGE_OFFSET)
#define throwing_message_format QMAJIK_COMMAND_TEXT(THROW_ITEM_FORMAT_OFFSET)

/* A monster's throw at its quarry, taken when the quarry is within
   ten rows and columns. The first throwable item (its kind entry
   carries the throwable variants pointer) is taken from the right
   hand, the left hand, then the pack; a held item's tag-0x3eb
   handlers may refuse to let go, wasting the turn. A stack clones one
   off and decrements its quantity record (kind 10). The throw is
   announced when the hero can see the thrower, and start_item_flight
   sends the item at the quarry's square. Costs half a move plus one. */
int throw_actor_item(qmajik_actor far *actor)
{
    qmajik_pool_record far *record;
    qmajik_item far *item;
    qmajik_item far *projectile;
    char far *name;

    if (__abs__((int)actor->row - actor->quarry->row) >
            ACTOR_THROW_MAXIMUM_DISTANCE ||
        __abs__((int)actor->column - actor->quarry->column) >
            ACTOR_THROW_MAXIMUM_DISTANCE)
        return 0;

    if (actor->equipment_slots == 0) {
        write_message_line(missing_throw_item_message);
        write_message_line(describe_related_owner(actor));
        return 0;
    }

    item = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
    if (item == 0)
        return 0;
    if (thrown_definition_groups[item->item_class][item->kind].variants !=
        &throwable_kind_variants) {
        item = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
        if (item == 0)
            return 0;
        if (thrown_definition_groups[item->item_class][item->kind].variants !=
            &throwable_kind_variants) {
            item = actor->inventory;
            while (item != 0) {
                if (thrown_definition_groups[item->item_class][item->kind]
                        .variants == &throwable_kind_variants)
                    break;
                item = item->next;
            }
        }
    }
    if (item == 0)
        return 0;

    if ((actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item &&
         run_tag_items(
             actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT],
             QMAJIK_TAG_FASTENED_ITEM) != 0) ||
        (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item &&
         actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
         run_tag_items(
             actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT],
             QMAJIK_TAG_FASTENED_ITEM) != 0)) {
        actor->stored_moves += pace_after_effects(actor);
        return 1;
    }

    record = find_record_by_kind(item->effects, QMAJIK_EFFECT_QUANTITY);
    if (record == 0 || record->magnitude == ACTOR_THROW_SINGLE_ITEM) {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item)
            unlink_actor_node(actor, item);

        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item) {
            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;

        item->row = actor->row;
        item->column = actor->column;
        projectile = item;
    } else {
        --record->magnitude;
        projectile = clone_object_record(item);
        projectile->row = actor->row;
        projectile->column = actor->column;
        record = find_record_by_kind(
            projectile->effects, QMAJIK_EFFECT_QUANTITY);
        if (projectile->effects == record)
            projectile->effects = record->next;
        unlink_node(record);
        free_record_chain(record);
    }

    if (can_see_coordinate(throwing_hero,
                                  actor->row, actor->column) != 0) {
        sprintf(throwing_message_buffer,
                                throwing_message_format,
                                describe_related_owner(actor));
        name = format_item_display_name(projectile);
        strcat(throwing_message_buffer, name);
        write_message_line(throwing_message_buffer);
    }

    start_item_flight(actor, projectile, actor->quarry->row,
                      actor->quarry->column);
    actor->stored_moves +=
        pace_after_effects(actor) / ACTOR_THROW_PACE_DIVISOR +
        ACTOR_THROW_PACE_BASE;
    return 1;
}

#undef throwing_message_buffer
#undef throwable_kind_variants
#undef thrown_definition_groups
#undef throwing_hero
