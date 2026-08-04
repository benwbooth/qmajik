/* Actor inventory-slot drawing recovered from MAJIK.EXE. */

struct item_record {
    struct item_record far *next;
    char unused_0004[0x0b];
    unsigned char variant;
    unsigned int flags;
    unsigned char type;
    unsigned char category;
};

struct item_descriptor {
    char unused_0000[0x1d];
    unsigned int display_flags;
    unsigned int nested_display_flags;
};

struct item_type {
    char unused_0000[5];
    struct item_descriptor far *descriptors;
    char unused_0009[2];
};

struct inventory_actor {
    char unused_0000[0x1c];
    struct item_record far * far *slots;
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

int draw_actor_inventory(struct inventory_actor far *actor,
                         unsigned int display_mask)
{
    struct item_record far *item;
    struct item_record far * far *slot;
    struct item_record far *nested;
    struct item_descriptor far *descriptor;
    struct item_type far *type;
    register int index;
    register unsigned int mask;

    mask = display_mask;
    if (actor->slots != 0) {
        slot = actor->slots;
        for (index = 0; index < 16; ++index) {
            item = *slot;
            if (item != 0) {
                type = item_type_groups[item->category] + item->type;
                descriptor = type->descriptors + item->variant;
                if ((mask != 0 &&
                     (descriptor->display_flags & mask) != 0) ||
                    mask == 0)
                    draw_inventory_item(item,
                                        inventory_slot_positions[index]);

                if ((item->flags | 1) != 0) {
                    nested = item->next;
                    while (nested != 0) {
                        type = item_type_groups[nested->category] +
                               nested->type;
                        descriptor = type->descriptors + nested->variant;
                        if ((descriptor->nested_display_flags & 0x4000) != 0)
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
