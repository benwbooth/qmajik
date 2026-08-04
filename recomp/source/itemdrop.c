/* Inventory-node unlink and status report recovered from MAJIK.EXE. */

struct inventory_node {
    struct inventory_node far *next;
    struct inventory_node far *previous;
    char unused_08[5];
    unsigned char row;
    unsigned char column;
    char unused_0f[3];
    unsigned char type;
    unsigned char group;
};

struct inventory_owner {
    char unused_00[0x18];
    struct inventory_node far *inventory;
};

struct item_definition {
    unsigned char flags;
    char far *name;
    char unused_05[6];
};

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#define definition_groups \
    ((struct item_definition far * far *)(&nd003a + 16765U))
#else
extern struct item_definition far *definition_groups[];
#endif
#ifndef QMAJIK_MESSAGE_BUFFER_DECLARED
extern char far message_buffer[];
#endif

static char inventory_status_format[] = "A %s in your pack is %s";

int unlink_inventory_node(struct inventory_owner far *owner,
                          struct inventory_node far *node,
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
    sprintf(message_buffer, inventory_status_format,
            definition_groups[node->group][node->type].name,
            status_text);
    write_message_line(message_buffer);
    node->row = 0;
    node->column = 0;
    remove_actor_record(node, 0);
    return 0;
}

#ifdef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#undef definition_groups
#endif
