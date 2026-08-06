#include "qapi.h"
#include "actors.h"
#include "itemfar.h"
#include "itemshr.h"
/* Inventory-node unlink and status report recovered from MAJIK.EXE. */

#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + \
                                    QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))

char inventory_status_format[] = "A %s in your pack is %s";

/* Unlink an item from its owner's pack, report what happened to it
   ("A <kind> in your pack is <status>"), clear its position, and hand
   it to remove_actor_record. */
int unlink_inventory_node(qmajik_actor far *owner,
                          qmajik_item far *node,
                          char far *status_text)
{
    if (owner->inventory == node)
        owner->inventory = node->next;
    if (node->previous != 0)
        node->previous->next = node->next;
    if (node->next != 0)
        node->next->previous = node->previous;

    node->previous = 0;
    node->next = 0;
    sprintf(shared_message_buffer, inventory_status_format,
            definition_groups[node->item_class][node->kind].name,
            status_text);
    write_message_line(shared_message_buffer);
    node->row = 0;
    node->column = 0;
    remove_actor_record(node, 0);
    return 0;
}

#undef definition_groups
