#include "qapi.h"
#include "actors.h"
/* Intrusive actor-list range unlink recovered from MAJIK.EXE. */

typedef qmajik_item unlink_item;

/* Eleven-byte class-table kind entry (catalog 7, tables at 0x44C67). */
/* 33-byte variant descriptor (catalog 7); only the flag word is read. */
extern unsigned char item_definition_data;
#define unlink_definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#ifndef __clang__
extern int run_tag_items();
#endif

/* Pool-record view: the record a run of chained records hangs under.
   OWNER_RELEASE writes 0x80 into the strength word when it is freed. */
typedef qmajik_pool_record object_run_owner;

/* Pool-record header view: one record of the chained run.  The flags
   word reads 0x80 once freed; its low bit chains it to the next. */
typedef qmajik_effect_record object_run_node;

#ifdef QMAJIK_CHAIN_TRANSLATION_UNIT
#ifndef __clang__
extern void free_record_chain();
#endif
#define free_object_run free_record_chain
#else
#ifndef __clang__
extern void free_object_run(object_run_node far *node);
#endif
#endif

#ifndef QMAJIK_OMIT_OBJECT_RUN
/* Detach a low-bit-chained run of records from its owner's contents
   list and free the run; freed owners and freed runs are left alone. */
int detach_and_free_object_run(object_run_owner far *owner,
                               object_run_node far *node)
{
    object_run_node far *run_head;

    if (owner == 0 || owner->strength == QMAJIK_RECORD_FREED)
        return 1;

    if (node != 0) {
        if (node->flags == QMAJIK_RECORD_FREED)
            return 1;

        run_head = node;
        while (node != 0) {
            if ((node->flags & 1) == 0)
                break;
            node = node->next;
        }

        if (run_head->previous != 0)
            run_head->previous->next = node->next;
        if (node->next != 0)
            node->next->previous = run_head->previous;
        if (owner->contents == (qmajik_pool_record far *)run_head)
            owner->contents = (qmajik_pool_record far *)node->next;

        node->next = 0;
        run_head->previous = 0;
        free_object_run(run_head);
    }
    return 0;
}
#endif

#ifndef QMAJIK_OMIT_ACTOR_UNLINK
/* Unlink an item (and the pile chained under it) from a creature's
   pack: stamp each lifted record with the creature's square, run the
   item's kind-0x3f0 chained action, and follow the pile by the low
   chain bit -- or by the 0x10 in-pile bit when the item's descriptor
   sets flag 0x8000. */
int unlink_actor_node(qmajik_actor far *owner,
                      unlink_item far *node)
{
    unlink_item far *current;
    qmajik_item_variant far *subdefinition;
    qmajik_item_kind far *definition;

    if (node != 0) {
        current = owner->inventory;
        while (current != 0 && current != node)
            current = current->next;

        if (current != 0) {
            current->row = owner->row;
            current->column = owner->column;
            run_tag_items(node, QMAJIK_TAG_ENTITY_ARRIVAL);

            definition =
                &unlink_definition_groups[node->item_class][node->kind];
            subdefinition = &definition->variants[node->variant];
            if ((subdefinition->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0) {
                while (current->next != 0) {
                    if ((current->next->flags & QMAJIK_ITEM_IN_PILE) == 0)
                        break;
                    do {
                        current = current->next;
                        current->row = owner->row;
                        current->column = owner->column;
                    } while ((current->flags & 1) != 0);
                }
            } else {
                while ((current->flags & 1) != 0) {
                    current = current->next;
                    current->row = owner->row;
                    current->column = owner->column;
                }
            }

            if (owner->inventory == node)
                owner->inventory = current->next;
            if (node->previous != 0)
                node->previous->next = current->next;
            if (current->next != 0)
                current->next->previous = node->previous;
            current->next = 0;
            node->previous = 0;
    return 0;
}

#undef unlink_definition_groups
    }
    return 1;
}
#endif
