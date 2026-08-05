#include "qapi.h"
#include "actors.h"
/* Tag-matched effect total with handler dispatch recovered from MAJIK.EXE. */

typedef int (far *effect_handler)(qmajik_actor far *actor,
                                  qmajik_pool_record far *effect,
                                  int running_total);

extern unsigned char master_variant_table_end;
/* The handler table at flat 0x4E121 (master_variant_table_end sits at 0x4DAF1, the
   end of the 33-byte-stride master variant table), four bytes a slot. */
#define effect_handlers \
    ((effect_handler far *)(&master_variant_table_end + \
                            QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

/* Total the effects of one tag on top of a starting value, over the
   creature's own chain and its sixteen equipment slots (lockstep-verified
   as total_effects, MAJIK+0x2DFF6).  An effect with a handler REPLACES the
   running total with the handler's answer; one without adds its magnitude.
   Armour effects (tag 0x40a) skip the two hand slots; a two-handed weapon
   (same record in slots 0 and 1) is counted once for to-hit/damage (tags
   0x408/0x409).  Every answer but pace (0x418) and damage is floored at 3. */
int total_actor_effect(qmajik_actor far *actor, int requested_tag,
                       int base_value)
{
    int slot_index;
    int duplicate_first_slot;
    qmajik_item far *item;
    qmajik_item far * far *slot;
    qmajik_pool_record far *effect;
    register int effective_total;
    register int selected_tag;

    effective_total = base_value;
    selected_tag = requested_tag;

    effect = actor->effects;
    while (effect != 0) {
        if (effect->tag == selected_tag) {
            if (effect->handler != 0)
                effective_total = effect_handlers[effect->handler](
                    actor, effect, effective_total);
            else
                effective_total += effect->magnitude;
        }
        effect = effect->next;
    }

    if (actor->equipment_slots != 0 &&
        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != 0 &&
        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] ==
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] &&
        (selected_tag == QMAJIK_TAG_DAMAGE_BONUS || selected_tag == QMAJIK_TAG_TO_HIT_BONUS))
        duplicate_first_slot = 1;
    else
        duplicate_first_slot = 0;

    if (actor->equipment_slots != 0) {
        slot = actor->equipment_slots;
        for (slot_index = 0;
             slot_index < QMAJIK_EQUIPMENT_SLOT_COUNT;
             slot_index++) {
            if ((selected_tag != QMAJIK_TAG_ARMOUR_OR_POWER ||
                 slot_index >= QMAJIK_FIRST_NON_HAND_SLOT) &&
                (!duplicate_first_slot ||
                 slot_index != QMAJIK_LEFT_HAND_SLOT)) {
                item = *slot;
                while (item != 0) {
                    effect = item->effects;
                    while (effect != 0) {
                        if (effect->tag == selected_tag) {
                            if (effect->handler != 0)
                                effective_total =
                                    effect_handlers[effect->handler](
                                        actor, effect, effective_total);
                            else
                                effective_total += effect->magnitude;
                        }
                        effect = effect->next;
                    }
                    item = item->next;
                }
            }
            slot++;
        }
    }

    if (effective_total < QMAJIK_MINIMUM_EFFECT_TOTAL &&
        selected_tag != QMAJIK_TAG_PACE &&
        selected_tag != QMAJIK_TAG_DAMAGE_BONUS)
        effective_total = QMAJIK_MINIMUM_EFFECT_TOTAL;
    return effective_total;
}
