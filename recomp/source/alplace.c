#include "qapi.h"
#include "gstate.h"
/* Current-actor linked-target routines recovered from MAJIK.EXE. */

/* When the actor is the hero, pick the first (else second/third)
   equipment-slot item whose fastened-item check comes back clear,
   empty the slot, stamp the item with the hero's square, run its
   departure action, and drop it onto the square's floor
   chain. */
int place_current_linked_target(qmajik_actor far *actor)
{
    qmajik_item far *target;

    if (shared_game_state.hero == actor) {
        target = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
        if (target != 0) {
            if (run_tag_items(target, QMAJIK_TAG_FASTENED_ITEM) == 0) {
                actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
                if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == target)
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
            } else {
                target = 0;
            }
        }
        if (target == 0) {
            target = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
            if (run_tag_items(target, QMAJIK_TAG_FASTENED_ITEM) != 0)
                return 0;
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] ==
                actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT]) {
                if (run_tag_items(target, QMAJIK_TAG_ON_TAKE_OFF) != 0)
                    return 0;
                actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT] = 0;
            }
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
        if (target != 0) {
            target->row = actor->row;
            target->column = actor->column;
            run_tag_items(target, QMAJIK_TAG_DEPARTURE);
            add_object_chain_to_cell(actor->row, actor->column, target);
        }
    }
    return 0;
}
