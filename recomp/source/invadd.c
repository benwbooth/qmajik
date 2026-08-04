/* Inventory-chain insertion and merge recovered from MAJIK.EXE. */

/* Pool record view of the kind-10 quantity effect: the count lives in
   the magnitude word at +0x12. */
struct inv_record {
    struct inv_record far *next;
    struct inv_record far *previous;
    unsigned int kind;          /* +0x08: record kind, the find-by-kind key */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int amount;                 /* +0x12: magnitude -- the quantity carried */
};

/* Item record (recomp/NAMING.md item family). */
struct inv_item {
    struct inv_item far *next;
    struct inv_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: 0x1 next item fastened on, 0x10 buried in a pile */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct inv_record far *effects;     /* +0x14: the item's effect chain */
};

/* Partial view of a creature record (recomp/NAMING.md). */
struct inv_actor {
    struct inv_actor far *next;
    struct inv_actor far *previous;
    void far *effects;          /* +0x08 */
    void far *active_state;     /* +0x0c */
    void far *quarry;           /* +0x10 */
    void far *stats;            /* +0x14 */
    struct inv_item far *pack;  /* +0x18: carried-inventory chain */
    void far *slots;            /* +0x1c: equipment-slot pointers */
    unsigned char spare_bytes[4];       /* +0x20 */
    int action_count;           /* +0x24 */
    unsigned char variant;      /* +0x26 */
    unsigned char kind_index;   /* +0x27 */
    unsigned char level;        /* +0x28 */
    unsigned char armour;       /* +0x29 */
    unsigned char shield;       /* +0x2a */
    unsigned char row;
    unsigned char column;
};

/* 33-byte variant descriptor (catalog 7): flag 0x1000 at +0x1f lets
   like items merge into one counted stack. */
struct inv_descriptor {
    unsigned char dice_and_pointer_fields[0x1d];
    unsigned int categories;    /* +0x1d */
    unsigned int flags;         /* +0x1f */
};

/* Eleven-byte kind entry from a class table (catalog 7). */
struct inv_kind_entry {
    unsigned char undecoded[5];
    struct inv_descriptor far *descriptors;     /* +0x05 */
    unsigned int rank_flags;    /* +0x09 */
};

extern unsigned char nd003a;
#define inv_variant_groups \
    ((struct inv_kind_entry far * far *)(&nd003a + 16765U))
#ifndef QMAJIK_MENU_TRANSLATION_UNIT
extern int inventory_items_match(struct inv_item far *incoming,
                                 struct inv_item far *existing);
#endif
extern void far *find_record_by_key_8();
extern struct inv_record far *add_actor_record(
    struct inv_item far *owner, int kind, int strength, int magnitude,
    int tag, int handler);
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

/* Put an item (with everything fastened to it) into the actor's pack.
   A stackable item (descriptor flag 0x1000) merges into a matching
   stack's kind-10 quantity instead; past 49 pack entries the item falls
   to the floor with an overflow message. Once packed, any kind-0x8010
   or 0x8011 effects are stripped. Tag 0x3ee runs the departure. */
int insert_inventory_chain(actor, item)
struct inv_actor far *actor;
struct inv_item far *item;
{
    struct inv_item far *tail;
    struct inv_item far *scan;
    struct inv_record far *existing_quantity;
    struct inv_record far *source_quantity;
    struct inv_descriptor far *descriptor;
    struct inv_kind_entry far *kind_entry;
    register int count;

    item->row = actor->row;
    item->column = actor->column;
    tail = item;
    while (tail->next != 0)
        tail = tail->next;

    kind_entry = inv_variant_groups[item->item_class] + item->kind;
    descriptor = kind_entry->descriptors + item->variant;
    if ((descriptor->flags & 0x1000) != 0) {
        scan = actor->pack;
        while (scan != 0) {
            if (inventory_items_match(item, scan) != 0) {
                while (scan != 0 && (scan->flags & 1) != 0)
                    scan = scan->next;
                if (scan != 0)
                    scan = scan->next;
            }
            else {
                if ((existing_quantity = find_record_by_key_8(
                         scan->effects, 10)) == 0) {
                    if ((source_quantity = find_record_by_key_8(
                             item->effects, 10)) == 0)
                        existing_quantity = add_actor_record(
                            scan, 10, 0, 2, 0, 0);
                    else
                        existing_quantity = add_actor_record(
                            scan, 10, 0, source_quantity->amount + 1, 0, 0);
                }
                else {
                    if ((source_quantity = find_record_by_key_8(
                             item->effects, 10)) == 0)
                        existing_quantity->amount++;
                    else
                        existing_quantity->amount += source_quantity->amount;
                }
                release_pooled_chain(item);
                goto inventory_finished;
            }
        }
    }

    count = 0;
    scan = actor->pack;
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

    if (actor->pack != 0) {
        actor->pack->previous = tail;
        tail->next = actor->pack;
    }
    visit_chained_owner_actions(item, 0x3ee);
    actor->pack = item;
    item->row = 0;
    item->column = 0;
    for (;;) {
        if ((existing_quantity = find_record_by_key_8(
                 item->effects, 0x8010)) == 0) {
            if ((existing_quantity = find_record_by_key_8(
                     item->effects, 0x8011)) == 0)
                goto inventory_finished;
        }
        detach_and_free_object_run(item, existing_quantity);
    }

inventory_finished:
    return 0;
}

#undef inv_variant_groups
