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

extern struct item_definition far *definition_groups[];
extern char far message_buffer[];
extern void format_message(char far *destination, char far *format, ...);
extern void display_message(char far *message);
extern void release_inventory_node(struct inventory_node far *node,
                                   int zero);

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
    format_message(message_buffer, inventory_status_format,
                   definition_groups[node->group][node->type].name,
                   status_text);
    display_message(message_buffer);
    node->row = 0;
    node->column = 0;
    release_inventory_node(node, 0);
    return 0;
}
