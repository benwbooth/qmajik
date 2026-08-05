#include "qconst.h"
/* Nearby-result collection into an intrusive list recovered from MAJIK.EXE. */

struct gathered_result {
    struct gathered_result far *previous;
    struct gathered_result far *next;
};

struct gathered_item {
    struct gathered_item far *next;
};

/* Creature record view: the carried pack at +0x18 and the sixteen
   equipment-slot pointers at +0x1c. */
struct gathered_owner {
    char record_header[QMAJIK_OWNER_RECORD_BYTES];
    struct gathered_item far *pack;             /* +0x18 */
    struct gathered_item far * far *slots;      /* +0x1c */
};

extern struct gathered_result far *take_holder_of_creature(
    int row, int column, struct gathered_owner far *owner);
extern struct gathered_result far *take_holder_of_item(
    int row, int column, struct gathered_item far *item);

/* Drain every matching node for the square from the owner itself, from
   each of its sixteen equipment slots, and from its pack, appending
   each taken result to the output chain. */
int gather_square_records(row, column, output, owner)
volatile int row;
volatile int column;
struct gathered_result far * far *output;
struct gathered_owner far *owner;
{
    struct gathered_result far *taken_record;
    struct gathered_item far *item;
    struct gathered_item far * far *slot;
    register int index;

    if (owner != 0) {
        goto owner_result_check;
owner_result_body:
            if (*output != 0) {
                taken_record->previous = *output;
                taken_record->previous->next = taken_record;
            }
            *output = taken_record;
owner_result_check:
        taken_record = take_holder_of_creature(row, column, owner);
        if (taken_record != 0)
            goto owner_result_body;

        if (owner->slots != 0) {
            slot = owner->slots;
            for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
                item = *slot;
                while (item != 0) {
                    goto slot_result_check;
slot_result_body:
                        if (*output != 0) {
                            taken_record->previous = *output;
                            taken_record->previous->next = taken_record;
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

        item = owner->pack;
        while (item != 0) {
            goto loose_result_check;
loose_result_body:
                if (*output != 0) {
                    taken_record->previous = *output;
                    taken_record->previous->next = taken_record;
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
