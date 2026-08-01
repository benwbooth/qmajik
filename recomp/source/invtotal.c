/* Actor inventory-value accumulation recovered from MAJIK.EXE. */

struct item_node {
    struct item_node far *next;
    char unused_04[8];
    unsigned char count;
    char unused_0d[7];
    int kind;
    int variant;
};

struct item_descriptor {
    char unused_00[0x12];
    int value;
};

struct actor_record {
    char unused_00[0x18];
    struct item_node far *loose_items;
    struct item_node far * far *item_slots;
};

extern int actor_rank_value(struct actor_record far *actor, int property,
                            int rank);
extern struct item_descriptor far *find_item_descriptor(int kind, int variant,
                                                        int group);

int total_actor_inventory_value(struct actor_record far *actor)
{
    struct item_node far *item;
    struct item_node far * far *slot;
    struct item_descriptor far *descriptor;
    int index;
    register int item_value;
    register int total;

    total = 0;
    total = actor_rank_value(actor, 0x407, total);
    if (actor->item_slots != 0) {
        slot = actor->item_slots;
        for (index = 0; index < 16; ++index) {
            item = *slot;
            while (item != 0) {
                if (item != 0 && index == 1 &&
                    actor->item_slots[0] == item)
                    break;
                if (item != 0 && index == 2 &&
                    actor->item_slots[1] == item)
                    break;
                item_value = item->count;
                descriptor = find_item_descriptor(item->kind, item->variant,
                                                  10);
                if (descriptor != 0)
                    item_value = descriptor->value * item_value;
                total += item_value;
                item = item->next;
            }
            ++slot;
        }
    }

    item = actor->loose_items;
    while (item != 0) {
        item_value = item->count;
        descriptor = find_item_descriptor(item->kind, item->variant, 10);
        if (descriptor != 0)
            item_value = descriptor->value * item_value;
        total += item_value;
        item = item->next;
    }
    return total;
}
