/* Nearby-result collection into an intrusive list recovered from MAJIK.EXE. */

struct gathered_result {
    struct gathered_result far *previous;
    struct gathered_result far *next;
};

struct gathered_item {
    struct gathered_item far *next;
};

struct gathered_owner {
    char unused_0000[0x18];
    struct gathered_item far *loose_items;
    struct gathered_item far * far *item_slots;
};

extern struct gathered_result far *find_owner_result(
    int row, int column, struct gathered_owner far *owner);
extern struct gathered_result far *find_item_result(
    int row, int column, struct gathered_item far *item);

int gather_nearby_results(volatile int row, volatile int column,
                          struct gathered_result far * far *output,
                          struct gathered_owner far *owner)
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
        result = find_owner_result(row, column, owner);
        if (result != 0)
            goto owner_result_body;

        if (owner->item_slots != 0) {
            slot = owner->item_slots;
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
                    result = find_item_result(row, column, item);
                    if (result != 0)
                        goto slot_result_body;
                    item = item->next;
                }
                ++slot;
            }
        }

        item = owner->loose_items;
        while (item != 0) {
            goto loose_result_check;
loose_result_body:
                if (*output != 0) {
                    result->previous = *output;
                    result->previous->next = result;
                }
                *output = result;
loose_result_check:
            result = find_item_result(row, column, item);
            if (result != 0)
                goto loose_result_body;
            item = item->next;
        }
    }
    return 0;
}
