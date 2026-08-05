#include "qapi.h"
#include "actors.h"
#include "menus.h"
/* Equipment-slot selection helpers recovered from MAJIK.EXE. */

/* One row of the location table at menu_display_data+58: the slot a category bit
   claims first, and the route to try next when that slot is taken
   (rings cascade across the four fingers, wrist items to the other
   wrist); fallback 0 gives up. */
struct handslot_route {
    int slot;
    int fallback;
};

enum handslot_rule {
    HANDSLOT_ROUTE_COUNT = 10,
    HANDSLOT_NOT_FOUND = -1
};

#ifdef QMAJIK_NATIVE_DATA_MENU
#define handslot_enabled \
    (*(int near (*)[QMAJIK_EQUIPMENT_SLOT_COUNT])((unsigned char near *)&menu_display_data + 26))
#define handslot_suffixes \
    (*(char far * near (*)[QMAJIK_EQUIPMENT_SLOT_COUNT]) \
         ((unsigned char near *)&menu_display_data + \
          QMAJIK_MENU_RIGHT_HAND_LABEL_OFFSET))
#define handslot_routes \
    (*(struct handslot_route near (*)[HANDSLOT_ROUTE_COUNT])((unsigned char near *)&menu_display_data + 58))
#else
extern unsigned char menu_display_data;
static int handslot_enabled[QMAJIK_EQUIPMENT_SLOT_COUNT];
static char far *handslot_suffixes[QMAJIK_EQUIPMENT_SLOT_COUNT];
static struct handslot_route handslot_routes[HANDSLOT_ROUTE_COUNT];
#endif
#define menu_list_count QMAJIK_MENU_LIST_COUNT_NEAR(menu_display_data)

extern unsigned char item_definition_data;
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern void far *select_menu_list_record();
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define handslot_prompt ((char near *)&menu_display_data + 5775)
#else
static char handslot_prompt[] = "Use which hand? ";
#endif

/* List the worn items in the enabled slots (the table at menu_display_data+26 marks
   belt, head, armor, and cloak -- the places a pin fastens to), each
   suffixed with its slot caption, and answer the picked slot's index,
   or -1 when nothing is chosen. */
int select_pin_anchor_slot(qmajik_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far * far *slot;
    register int index;

    if (actor->equipment_slots != 0) {
        clear_screen_entries();
        slot = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            if (handslot_enabled[index] != 0) {
                selected = *slot;
                if (selected != 0)
                    add_text_list_entry(selected, handslot_suffixes[index]);
            }
            ++slot;
        }
        if (menu_list_count != 0) {
            selected = select_menu_list_record(handslot_prompt, 1);
            if (selected != 0) {
                slot = actor->equipment_slots;
                for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
                    if (*slot == selected)
                        return index;
                    ++slot;
                }
            }
        }
    }
    return HANDSLOT_NOT_FOUND;
}

/* Find a free slot for the item: each of the low ten category bits of
   its descriptor names a wear location, and the route table walks from
   that location's first slot through its fallbacks. Answers the free
   slot, -1 when every candidate is taken, 0 when no bit matched. */
int find_free_equipment_slot(qmajik_actor far *actor,
                             qmajik_item far *item)
{
    qmajik_item far * far *slot;
    qmajik_item_variant far *descriptor;
    unsigned int locations;
    qmajik_item_kind far *kind_entry;
    register int index;
    register unsigned int bit;

    kind_entry = &definition_groups[item->item_class][item->kind];
    descriptor = &kind_entry->variants[item->variant];
    locations = descriptor->categories & QMAJIK_ITEM_LOCATION_MASK;
    bit = 1;
    index = 0;
    for (; index < HANDSLOT_ROUTE_COUNT; ++index) {
        if ((locations & bit) != 0) {
try_slot:
            slot = actor->equipment_slots;
            slot += handslot_routes[index].slot;
            if (*slot == 0)
                return handslot_routes[index].slot;
            if (handslot_routes[index].fallback == 0)
                return HANDSLOT_NOT_FOUND;
            index = handslot_routes[index].fallback;
            goto try_slot;
        }
        bit <<= 1;
    }
    return 0;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef handslot_prompt
#undef handslot_routes
#undef handslot_suffixes
#undef handslot_enabled
#undef menu_list_count
#endif

#undef definition_groups
