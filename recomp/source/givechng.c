/* Parley coin-change construction recovered from MAJIK.EXE. */

/* Effect record view; the magnitude holds the coin count. */
struct change_record {
    struct change_record far *next;
    char record_middle[0x0e];   /* +0x04 previous, then kind/handler/flags/tag/strength */
    int magnitude;              /* +0x12 */
};

/* Item record view; only the effect chain is touched. */
struct change_item {
    char record_head[0x14];
    struct change_record far *effects;  /* +0x14 */
};

struct change_actor;

extern struct change_item far *create_generated_actor(
    int item_class, int kind, int variant_index,
    int level, int enchantment_index, int property_group);
extern void far *find_record_by_key_8();
extern int insert_inventory_chain();

/* Pay an amount out in coins: one class-7 kind-2 item per denomination
   (variants 3..0 = 1000/100/10/1), its quantity effect (kind 10) set
   to the coin count, inserted into the actor's pack. */
int give_parley_change(struct change_actor far *actor, int amount)
{
    struct change_item far *item;
    struct change_record far *record;
    int index;
    int denomination_variant;
    register int denomination;
    register int count;

    denomination = 1000;
    denomination_variant = 3;
    index = 0;
    while (index < 4) {
        count = amount / denomination;
        if (count != 0) {
            item = create_generated_actor(
                7, 2, denomination_variant, 1, -1, -1);
            record = find_record_by_key_8(item->effects, 10);
            if (record != 0)
                record->magnitude = count;
            insert_inventory_chain(actor, item);
        }
        amount -= count * denomination;
        denomination /= 10;
        --denomination_variant;
        ++index;
    }
    return 0;
}
