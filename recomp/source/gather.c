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
    char record_head[0x18];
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
    struct gathered_result far *result;
    struct gathered_item far *item;
    struct gathered_item far * far *slot;
    register int index;

    if (owner != 0) {
        goto owner_result_check;
owner_result_body:
            if (*output != 0) {
                result->previous = *output;
                result->previous->next = result;
            }
            *output = result;
owner_result_check:
        result = take_holder_of_creature(row, column, owner);
        if (result != 0)
            goto owner_result_body;

        if (owner->slots != 0) {
            slot = owner->slots;
            for (index = 0; index < 16; ++index) {
                item = *slot;
                while (item != 0) {
                    goto slot_result_check;
slot_result_body:
                        if (*output != 0) {
                            result->previous = *output;
                            result->previous->next = result;
                        }
                        *output = result;
slot_result_check:
                    result = take_holder_of_item(row, column, item);
                    if (result != 0)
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
                    result->previous = *output;
                    result->previous->next = result;
                }
                *output = result;
loose_result_check:
            result = take_holder_of_item(row, column, item);
            if (result != 0)
                goto loose_result_body;
            item = item->next;
        }
    }
    return 0;
}
