/* Inventory-chain insertion and merge recovered from MAJIK.EXE. */

struct inv_record {
    struct inv_record far *next;
    char unused_04[0x0e];
    int amount;
};

struct inv_item {
    struct inv_item far *next;
    struct inv_item far *previous;
    unsigned int definition;
    char unused_0a[3];
    unsigned char row;
    unsigned char column;
    unsigned char type;
    unsigned int flags;
    unsigned char variant;
    unsigned char group;
    struct inv_record far *records;
};

struct inv_actor {
    char unused_00[0x18];
    struct inv_item far *items;
    char unused_1c[0x0f];
    unsigned char row;
    unsigned char column;
};

struct inv_descriptor {
    char unused_00[0x1f];
    unsigned int flags;
};

struct inv_variant {
    char unused_00[5];
    struct inv_descriptor far *descriptors;
    char unused_09[2];
};

extern struct inv_variant far * far inv_variant_groups[];
extern int inventory_items_match(struct inv_item far *incoming,
                                 struct inv_item far *existing);
extern struct inv_record far *find_inventory_record(
    struct inv_record far *records, unsigned int kind);
extern struct inv_record far *create_inventory_record(
    struct inv_item far *owner, int kind, int first, int amount,
    int second, int third);
extern void finish_merged_inventory_item(struct inv_item far *item);
extern void show_inventory_message(char far *message);
extern void remove_inventory_cell_item(struct inv_item far *item, int kind);
extern void show_inventory_overflow(int actor_row, int actor_column,
                                    struct inv_item far *item);
extern void process_inventory_record(struct inv_item far *item,
                                     struct inv_record far *record);

static char inventory_overflow_message[] = "inventory overflow";

int insert_inventory_chain(struct inv_actor far *actor,
                           struct inv_item far *item)
{
    struct inv_item far *tail;
    struct inv_item far *scan;
    struct inv_record far *existing_record;
    struct inv_record far *source_record;
    struct inv_descriptor far *descriptor;
    struct inv_variant far *variant;
    register int count;

    item->row = actor->row;
    item->column = actor->column;
    tail = item;
    while (tail->next != 0)
        tail = tail->next;

    variant = inv_variant_groups[item->group] + item->variant;
    descriptor = variant->descriptors + item->type;
    if ((descriptor->flags & 0x1000) != 0) {
        scan = actor->items;
        while (scan != 0) {
            if (inventory_items_match(item, scan) != 0) {
                while (scan != 0 && (scan->flags & 1) != 0)
                    scan = scan->next;
                if (scan != 0)
                    scan = scan->next;
            }
            else {
                if ((existing_record = find_inventory_record(
                         scan->records, 10)) == 0) {
                    if ((source_record = find_inventory_record(
                             item->records, 10)) == 0)
                        existing_record = create_inventory_record(
                            scan, 10, 0, 2, 0, 0);
                    else
                        existing_record = create_inventory_record(
                            scan, 10, 0, source_record->amount + 1, 0, 0);
                }
                else {
                    if ((source_record = find_inventory_record(
                             item->records, 10)) == 0)
                        existing_record->amount++;
                    else
                        existing_record->amount += source_record->amount;
                }
                finish_merged_inventory_item(item);
                goto inventory_finished;
            }
        }
    }

    count = 0;
    scan = actor->items;
    while (scan != 0) {
        if (count > 49) {
            show_inventory_message(inventory_overflow_message);
            remove_inventory_cell_item(item, 0x3ee);
            show_inventory_overflow(actor->row, actor->column, item);
            return 1;
        }
        while ((scan->flags & 1) != 0 || (scan->flags & 0x10) != 0) {
            scan = scan->next;
            if (scan == 0)
                break;
        }
        count++;
        if (scan != 0)
            scan = scan->next;
    }

    if (actor->items != 0) {
        actor->items->previous = tail;
        tail->next = actor->items;
    }
    remove_inventory_cell_item(item, 0x3ee);
    actor->items = item;
    item->row = 0;
    item->column = 0;
    for (;;) {
        if ((existing_record = find_inventory_record(
                 item->records, 0x8010)) == 0) {
            if ((existing_record = find_inventory_record(
                     item->records, 0x8011)) == 0)
                goto inventory_finished;
        }
        process_inventory_record(item, existing_record);
    }

inventory_finished:
    return 0;
}
