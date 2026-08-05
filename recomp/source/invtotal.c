#include "actors.h"
/* Actor inventory-value accumulation recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family). The effect chain pointer
   at +0x14 is viewed as two words so the unprototyped find call can take
   it as a far pointer argument. */
struct item_node {
    struct item_node far *next;
    struct item_node far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c: the per-piece weight the total multiplies */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    int effects_offset;         /* +0x14: low word of the effect-chain pointer */
    int effects_segment;        /* +0x16: high word of the effect-chain pointer */
};

/* Pool record view of the kind-10 quantity effect: the count lives in
   the magnitude word at +0x12. */
struct quantity_record {
    struct quantity_record far *next;
    struct quantity_record far *previous;
    unsigned int kind;          /* +0x08 */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int amount;                 /* +0x12: magnitude -- the quantity carried */
};

extern int total_actor_effect();
extern void far *find_record_by_kind();

/* Total the load the actor carries: each item counts its grade byte
   times its kind-10 quantity (1 without one), over every equipment slot
   and the pack, seeded by the inventory-value effect total. An item filling two
   hand slots -- or the left hand and the shield arm -- counts once.
   step.c weighs this against the carry limit. */
int actor_weight(qmajik_actor far *actor)
{
    struct item_node far *item;
    struct item_node far * far *slot;
    struct quantity_record far *quantity;
    int index;
    register int item_value;
    register int total;

    total = 0;
    total = total_actor_effect(actor, QMAJIK_TAG_INVENTORY_VALUE, total);
    if (actor->equipment_slots != 0) {
        slot = (struct item_node far * far *)actor->equipment_slots;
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
                quantity = find_record_by_kind(item->effects_offset,
                                                  item->effects_segment,
                                                  QMAJIK_EFFECT_QUANTITY);
                if (quantity != 0)
                    item_value = quantity->amount * item_value;
                total += item_value;
                item = item->next;
            }
            ++slot;
        }
    }

    item = (struct item_node far *)actor->inventory;
    while (item != 0) {
        item_value = item->grade;
        quantity = find_record_by_kind(item->effects_offset,
                                        item->effects_segment,
                                        QMAJIK_EFFECT_QUANTITY);
        if (quantity != 0)
            item_value = quantity->amount * item_value;
        total += item_value;
        item = item->next;
    }
    return total;
}
