/* Inventory-node unlink and status report recovered from MAJIK.EXE. */

/* Item record carried in the pack. */
struct inventory_node {
    struct inventory_node far *next;      /* +0x00 chain link */
    struct inventory_node far *previous;  /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b */
    unsigned char grade;                  /* +0x0c */
    unsigned char row;                    /* +0x0d the square it lies on */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f */
    unsigned int flags;                   /* +0x10 item flags */
    unsigned char type;                   /* +0x12 kind within the class table */
    unsigned char group;                  /* +0x13 which class table */
};

/* Creature record head; only the carried-item list is used. */
struct inventory_owner {
    void far *next;                       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 the 28-byte stats block */
    struct inventory_node far *inventory; /* +0x18 carried-item list */
};

/* Kind entry (11 bytes) inside a class table. */
struct item_definition {
    unsigned char glyph;                  /* +0x00 the kind's ground glyph */
    char far *name;                       /* +0x01 the kind's name */
    void far *variants;                   /* +0x05 the kind's variant table */
    unsigned int rank_flags;              /* +0x09 */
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

/* Unlink an item from its owner's pack, report what happened to it
   ("A <kind> in your pack is <status>"), clear its position, and hand
   it to remove_actor_record. */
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
