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

extern unsigned char nd003a;
#define inv_variant_groups \
    ((struct inv_variant far * far *)(&nd003a + 16765U))
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
extern int inventory_items_match(struct inv_item far *incoming,
                                 struct inv_item far *existing);
#endif
extern void far *find_record_by_key_8();
extern struct inv_record far *add_actor_record(
    struct inv_item far *owner, int kind, int first, int amount,
    int second, int third);
extern int release_pooled_chain();
extern int write_message_line(char far *message);
extern int visit_chained_owner_actions();
extern void add_object_chain_to_cell(int actor_row, int actor_column,
                                    struct inv_item far *item);
extern int detach_and_free_object_run();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define inventory_overflow_message ((char near *)&nd005 + 6126)
#else
static char inventory_overflow_message[] = "inventory overflow";
#endif

int insert_inventory_chain(actor, item)
struct inv_actor far *actor;
struct inv_item far *item;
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
                if ((existing_record = find_record_by_key_8(
                         scan->records, 10)) == 0) {
                    if ((source_record = find_record_by_key_8(
                             item->records, 10)) == 0)
                        existing_record = add_actor_record(
                            scan, 10, 0, 2, 0, 0);
                    else
                        existing_record = add_actor_record(
                            scan, 10, 0, source_record->amount + 1, 0, 0);
                }
                else {
                    if ((source_record = find_record_by_key_8(
                             item->records, 10)) == 0)
                        existing_record->amount++;
                    else
                        existing_record->amount += source_record->amount;
                }
                release_pooled_chain(item);
                goto inventory_finished;
            }
        }
    }

    count = 0;
    scan = actor->items;
    while (scan != 0) {
        if (count > 49) {
            write_message_line(inventory_overflow_message);
            visit_chained_owner_actions(item, 0x3ee);
            add_object_chain_to_cell(actor->row, actor->column, item);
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
    visit_chained_owner_actions(item, 0x3ee);
    actor->items = item;
    item->row = 0;
    item->column = 0;
    for (;;) {
        if ((existing_record = find_record_by_key_8(
                 item->records, 0x8010)) == 0) {
            if ((existing_record = find_record_by_key_8(
                     item->records, 0x8011)) == 0)
                goto inventory_finished;
        }
        detach_and_free_object_run(item, existing_record);
    }

inventory_finished:
    return 0;
}

#undef inv_variant_groups
