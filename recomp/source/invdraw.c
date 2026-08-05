#include "qapi.h"
#include "actors.h"
#include "menus.h"
/* Actor inventory-slot drawing recovered from MAJIK.EXE. */

extern unsigned char item_definition_data;
#define item_type_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
#ifndef __clang__
extern void draw_inventory_item(qmajik_item far *item,
                                void far *position);
#endif
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define inventory_slot_positions \
    (*(void far * near (*)[QMAJIK_EQUIPMENT_SLOT_COUNT]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_RIGHT_HAND_LABEL_OFFSET))
#define nested_inventory_position ((char near *)&menu_display_data + 6296)
#else
void far *inventory_slot_positions[QMAJIK_EQUIPMENT_SLOT_COUNT];
char nested_inventory_position[] = " pin";
#endif

/* List the sixteen equipment slots, each entry suffixed with its slot
   caption (right hand ... cloak, at menu_display_data+114); a non-zero mask keeps
   only items whose descriptor categories overlap it. Items fastened
   onto a slot's item follow with a " pin" suffix when their descriptor
   carries flag 0x4000. */
int draw_actor_inventory(qmajik_actor far *actor,
                         unsigned int display_mask)
{
    qmajik_item far *item;
    qmajik_item far * far *slot;
    qmajik_item far *nested;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int index;
    register unsigned int mask;

    mask = display_mask;
    if (actor->equipment_slots != 0) {
        slot = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            item = *slot;
            if (item != 0) {
                kind_entry = item_type_groups[item->item_class] + item->kind;
                descriptor = kind_entry->variants + item->variant;
                if ((mask != 0 &&
                     (descriptor->categories & mask) != 0) ||
                    mask == 0)
                    draw_inventory_item(item,
                                        inventory_slot_positions[index]);

                /* This OR is always non-zero, but preserves recovered flow. */
                if ((item->flags | QMAJIK_ITEM_CHAINED) != 0) {
                    nested = item->next;
                    while (nested != 0) {
                        kind_entry = item_type_groups[nested->item_class] +
                               nested->kind;
                        descriptor = kind_entry->variants + nested->variant;
                        if ((descriptor->flags &
                             QMAJIK_DESCRIPTOR_LIST_WHEN_CONTAINED) != 0)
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
