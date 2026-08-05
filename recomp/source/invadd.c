#include "qapi.h"
#include "actors.h"
/* Inventory-chain insertion and merge recovered from MAJIK.EXE. */

enum inventory_insert_rule {
    INVENTORY_INITIAL_STACK_QUANTITY = 2,
    INVENTORY_IMPLICIT_ITEM_QUANTITY = 1,
    INVENTORY_MAXIMUM_CHAIN_INDEX = 49
};

/* QMAJIK_DESCRIPTOR_STACKS lets matching items merge into one stack. */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char item_definition_data;
#define inv_variant_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
#ifndef __clang__
extern int inventory_items_match(qmajik_item far *incoming,
                                 qmajik_item far *existing);
#endif
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern qmajik_pool_record far *attach_item_effect(
    qmajik_item far *owner, int kind, int strength, int magnitude,
    int tag, int handler);
#endif
#ifndef __clang__
extern int release_item_chain();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int run_tag_items();
#endif
#ifndef __clang__
extern void add_object_chain_to_cell(int actor_row, int actor_column,
                                     qmajik_item far *item);
#endif
#ifndef __clang__
extern int detach_and_free_object_run();
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define inventory_overflow_message ((char near *)&menu_display_data + 6126)
#else
static char inventory_overflow_message[] = "inventory overflow";
#endif

/* Put an item (with everything fastened to it) into the actor's pack.
   A stackable item merges into a matching stack's quantity effect;
   past the maximum pack index the item falls to the floor with an
   overflow message. Once packed, light and darkness effects are
   stripped. The departure tag runs when ownership changes. */
int insert_inventory_chain(actor, item)
qmajik_actor far *actor;
qmajik_item far *item;
{
    qmajik_item far *tail;
    qmajik_item far *scan;
    qmajik_pool_record far *existing_quantity;
    qmajik_pool_record far *source_quantity;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int count;

    item->row = actor->row;
    item->column = actor->column;
    tail = item;
    while (tail->next != 0)
        tail = tail->next;

    kind_entry = inv_variant_groups[item->item_class] + item->kind;
    descriptor = kind_entry->variants + item->variant;
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_STACKS) != 0) {
        scan = actor->inventory;
        while (scan != 0) {
            if (inventory_items_match(item, scan) != 0) {
                while (scan != 0 &&
                       (scan->flags & QMAJIK_ITEM_CHAINED) != 0)
                    scan = scan->next;
                if (scan != 0)
                    scan = scan->next;
            }
            else {
                if ((existing_quantity = find_record_by_kind(
                         scan->effects, QMAJIK_EFFECT_QUANTITY)) == 0) {
                    if ((source_quantity = find_record_by_kind(
                             item->effects, QMAJIK_EFFECT_QUANTITY)) == 0)
                        existing_quantity = attach_item_effect(
                            scan, QMAJIK_EFFECT_QUANTITY, 0,
                            INVENTORY_INITIAL_STACK_QUANTITY, 0, 0);
                    else
                        existing_quantity = attach_item_effect(
                            scan, QMAJIK_EFFECT_QUANTITY, 0,
                            source_quantity->magnitude +
                                INVENTORY_IMPLICIT_ITEM_QUANTITY,
                            0, 0);
                }
                else {
                    if ((source_quantity = find_record_by_kind(
                             item->effects, QMAJIK_EFFECT_QUANTITY)) == 0)
                        existing_quantity->magnitude++;
                    else
                        existing_quantity->magnitude +=
                            source_quantity->magnitude;
                }
                release_item_chain(item);
                goto inventory_finished;
            }
        }
    }

    count = 0;
    scan = actor->inventory;
    while (scan != 0) {
        if (count > INVENTORY_MAXIMUM_CHAIN_INDEX) {
            write_message_line(inventory_overflow_message);
            run_tag_items(item, QMAJIK_TAG_DEPARTURE);
            add_object_chain_to_cell(actor->row, actor->column, item);
            return 1;
        }
        while ((scan->flags & QMAJIK_ITEM_CHAINED) != 0 ||
               (scan->flags & QMAJIK_ITEM_IN_PILE) != 0) {
            scan = scan->next;
            if (scan == 0)
                break;
        }
        count++;
        if (scan != 0)
            scan = scan->next;
    }

    if (actor->inventory != 0) {
        actor->inventory->previous = tail;
        tail->next = actor->inventory;
    }
    run_tag_items(item, QMAJIK_TAG_DEPARTURE);
    actor->inventory = item;
    item->row = 0;
    item->column = 0;
    for (;;) {
        if ((existing_quantity = find_record_by_kind(
                 item->effects, QMAJIK_ITEM_LIGHT_EFFECT)) == 0) {
            if ((existing_quantity = find_record_by_kind(
                     item->effects, QMAJIK_ITEM_DARKNESS_EFFECT)) == 0)
                goto inventory_finished;
        }
        detach_and_free_object_run(item, existing_quantity);
    }

inventory_finished:
    return 0;
}

#undef inv_variant_groups
