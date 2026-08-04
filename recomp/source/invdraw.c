/* Actor inventory-slot drawing recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family). */
struct item_record {
    struct item_record far *next;
    struct item_record far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: 0x1 next item is fastened on */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
};

/* 33-byte variant descriptor (catalog 7): the category word at +0x1d
   is matched against the display mask; flag 0x4000 at +0x1f lists an
   item even when it hangs fastened to another. */
struct item_descriptor {
    unsigned char dice_and_pointer_fields[0x1d];
    unsigned int categories;    /* +0x1d */
    unsigned int flags;         /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct item_type {
    unsigned char undecoded[5];
    struct item_descriptor far *descriptors;    /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
};

/* Partial view of a creature record: only the slot pointer at +0x1c. */
struct inventory_actor {
    struct inventory_actor far *next;
    struct inventory_actor far *previous;
    void far *effects;          /* +0x08 */
    void far *active_state;     /* +0x0c */
    void far *quarry;           /* +0x10 */
    void far *stats;            /* +0x14 */
    void far *pack;             /* +0x18 */
    struct item_record far * far *slots;        /* +0x1c: the sixteen equipment slots */
};

extern unsigned char nd003a;
#define item_type_groups \
    ((struct item_type far * far *)(&nd003a + 16765U))
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
extern void draw_inventory_item(struct item_record far *item,
                                void far *position);
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define inventory_slot_positions \
    (*(void far * near (*)[16])((unsigned char near *)&nd005 + 114))
#define nested_inventory_position ((char near *)&nd005 + 6296)
#else
void far *inventory_slot_positions[16];
char nested_inventory_position[] = " pin";
#endif

/* List the sixteen equipment slots, each entry suffixed with its slot
   caption (right hand ... cloak, at nd005+114); a non-zero mask keeps
   only items whose descriptor categories overlap it. Items fastened
   onto a slot's item follow with a " pin" suffix when their descriptor
   carries flag 0x4000. */
int draw_actor_inventory(struct inventory_actor far *actor,
                         unsigned int display_mask)
{
    struct item_record far *item;
    struct item_record far * far *slot;
    struct item_record far *nested;
    struct item_descriptor far *descriptor;
    struct item_type far *kind_entry;
    register int index;
    register unsigned int mask;

    mask = display_mask;
    if (actor->slots != 0) {
        slot = actor->slots;
        for (index = 0; index < 16; ++index) {
            item = *slot;
            if (item != 0) {
                kind_entry = item_type_groups[item->item_class] + item->kind;
                descriptor = kind_entry->descriptors + item->variant;
                if ((mask != 0 &&
                     (descriptor->categories & mask) != 0) ||
                    mask == 0)
                    draw_inventory_item(item,
                                        inventory_slot_positions[index]);

                /* (flags | 1) is always non-zero -- kept as recovered. */
                if ((item->flags | 1) != 0) {
                    nested = item->next;
                    while (nested != 0) {
                        kind_entry = item_type_groups[nested->item_class] +
                               nested->kind;
                        descriptor = kind_entry->descriptors + nested->variant;
                        if ((descriptor->flags & 0x4000) != 0)
                            draw_inventory_item(nested,
                                                nested_inventory_position);
                        nested = nested->next;
                    }
                }
            }
            ++slot;
        }
    }
    return 0;
}

#undef item_type_groups
