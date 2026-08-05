#include "qapi.h"
#include "gstate.h"
/* Current-actor linked-target placement recovered from MAJIK.EXE. */

#ifndef __clang__
extern int run_tag_items();
#endif
#ifndef __clang__
extern int add_object_chain_to_cell();
#endif

#ifndef __clang__
extern int move_toward_linked_actor();
#endif

#ifndef QMAJIK_OMIT_CONFUSED_WANDER
/* Turn tick for a creature carrying a confusion effect: while confused it
   acts randomly; otherwise, once it has a
   quarry, it attaches a wandering action with the linked-pursuit handler and
   moves toward the quarry. */
int confused_wander_or_pursue_tick(qmajik_actor far *actor,
                                   void far *record)
{
    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0)
        return choose_random_action(actor, record);

    if (actor->quarry != 0) {
        record = prepend_effect_record(
            actor, QMAJIK_EFFECT_WANDERING, 0, 0,
            QMAJIK_TAG_ACTION_PHASE, QMAJIK_HANDLER_LINKED_PURSUIT);
        move_toward_linked_actor(actor, record);
        return 1;
    }
    return 0;
}
#endif

#ifndef QMAJIK_OMIT_LINKED_TARGET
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
#endif
