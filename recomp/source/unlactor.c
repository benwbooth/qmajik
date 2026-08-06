#include "qapi.h"
#include "unlinkdf.h"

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
