#include "qapi.h"
#include "actors.h"
/* Nearby-result collection into an intrusive list recovered from MAJIK.EXE. */

#ifndef __clang__
extern qmajik_link_node far *take_holder_of_creature(
    int row, int column, qmajik_actor far *owner);
#endif
#ifndef __clang__
extern qmajik_link_node far *take_holder_of_item(
    int row, int column, qmajik_item far *item);
#endif

/* Drain every matching node for the square from the owner itself, from
   each of its sixteen equipment slots, and from its pack, appending
   each taken result to the output chain. */
int gather_square_records(row, column, output, owner)
volatile int row;
volatile int column;
qmajik_link_node far * far *output;
qmajik_actor far *owner;
{
    qmajik_link_node far *taken_record;
    qmajik_item far *item;
    qmajik_item far * far *slot;
    register int index;

    if (owner != 0) {
        goto owner_result_check;
owner_result_body:
            if (*output != 0) {
                taken_record->next = *output;
                taken_record->next->previous = taken_record;
            }
            *output = taken_record;
owner_result_check:
        taken_record = take_holder_of_creature(row, column, owner);
        if (taken_record != 0)
            goto owner_result_body;

        if (owner->equipment_slots != 0) {
            slot = owner->equipment_slots;
            for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
                item = *slot;
                while (item != 0) {
                    goto slot_result_check;
slot_result_body:
                        if (*output != 0) {
                            taken_record->next = *output;
                            taken_record->next->previous = taken_record;
                        }
                        *output = taken_record;
slot_result_check:
                    taken_record = take_holder_of_item(row, column, item);
                    if (taken_record != 0)
                        goto slot_result_body;
                    item = item->next;
                }
                ++slot;
            }
        }

        item = owner->inventory;
        while (item != 0) {
            goto loose_result_check;
loose_result_body:
                if (*output != 0) {
                    taken_record->next = *output;
                    taken_record->next->previous = taken_record;
                }
                *output = taken_record;
loose_result_check:
            taken_record = take_holder_of_item(row, column, item);
            if (taken_record != 0)
                goto loose_result_body;
            item = item->next;
        }
    }
    return 0;
}
