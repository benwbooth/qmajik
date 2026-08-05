#include "qapi.h"
#include "actors.h"
/* Actor inventory-value accumulation recovered from MAJIK.EXE. */

/* Contextual name for the canonical quantity effect. */
typedef qmajik_effect_record quantity_record;

#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif

/* Total the load the actor carries: each item counts its grade byte
   times its kind-10 quantity (1 without one), over every equipment slot
   and the pack, seeded by the inventory-value effect total. An item filling two
   hand slots -- or the left hand and the shield arm -- counts once.
   step.c weighs this against the carry limit. */
int actor_weight(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_item far * far *slot;
    quantity_record far *quantity;
    int index;
    register int item_value;
    register int total;

    total = 0;
    total = total_actor_effect(actor, QMAJIK_TAG_INVENTORY_VALUE, total);
    if (actor->equipment_slots != 0) {
        slot = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            item = *slot;
            while (item != 0) {
                if (item != 0 && index == QMAJIK_LEFT_HAND_SLOT &&
                    actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
                    break;
                if (item != 0 && index == QMAJIK_SHIELD_ARM_SLOT &&
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                    break;
                item_value = item->grade;
                quantity = find_record_by_kind(
                    QMAJIK_FAR_POINTER_WORDS(item->effects).offset,
                    QMAJIK_FAR_POINTER_WORDS(item->effects).segment,
                                                  QMAJIK_EFFECT_QUANTITY);
                if (quantity != 0)
                    item_value = quantity->magnitude * item_value;
                total += item_value;
                item = item->next;
            }
            ++slot;
        }
    }

    item = actor->inventory;
    while (item != 0) {
        item_value = item->grade;
        quantity = find_record_by_kind(
                    QMAJIK_FAR_POINTER_WORDS(item->effects).offset,
                    QMAJIK_FAR_POINTER_WORDS(item->effects).segment,
                                        QMAJIK_EFFECT_QUANTITY);
        if (quantity != 0)
            item_value = quantity->magnitude * item_value;
        total += item_value;
        item = item->next;
    }
    return total;
}
