#include "qapi.h"
#include "qconst.h"
#include "records.h"
/* Parley coin-change construction recovered from MAJIK.EXE. */

/* Contextual name for the canonical coin-count effect. */
typedef qmajik_effect_record change_record;

/* Item record view; only the effect chain is touched. */
struct change_item {
    char record_header[QMAJIK_POOL_RECORD_BYTES];
    change_record far *effects;         /* +0x14 */
};

struct change_actor;

#ifndef __clang__
extern struct change_item far *manufacture_item(
    int item_class, int kind, int variant_index,
    int level, int enchantment_index, int property_group);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int insert_inventory_chain();
#endif

/* Pay an amount out in coins: one class-7 kind-2 item per denomination
   (variants 3..0 = 1000/100/10/1), its quantity effect (kind 10) set
   to the coin count, inserted into the actor's pack. */
int give_parley_change(struct change_actor far *actor, int amount)
{
    struct change_item far *item;
    change_record far *record;
    int index;
    int denomination_variant;
    register int denomination;
    register int count;

    denomination = QMAJIK_COIN_HIGHEST_DENOMINATION;
    denomination_variant = QMAJIK_COIN_HIGHEST_VARIANT;
    index = 0;
    while (index < QMAJIK_COIN_DENOMINATION_COUNT) {
        count = amount / denomination;
        if (count != 0) {
            item = manufacture_item(
                QMAJIK_COIN_ITEM_CLASS, QMAJIK_COIN_ITEM_KIND,
                denomination_variant, QMAJIK_COIN_ITEM_LEVEL,
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
            record = find_record_by_kind(
                item->effects, QMAJIK_EFFECT_QUANTITY);
            if (record != 0)
                record->magnitude = count;
            insert_inventory_chain(actor, item);
        }
        amount -= count * denomination;
        denomination /= QMAJIK_COIN_DENOMINATION_DIVISOR;
        --denomination_variant;
        ++index;
    }
    return 0;
}
