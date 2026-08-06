#include "qapi.h"
#include "items.h"
#include "itemshr.h"
/* Item mending (quality boost) and wear-effect update recovered from MAJIK.EXE. */

enum item_mending_rule {
    ITEM_MENDING_QUALITY_RANGE = 50,
    ITEM_MENDING_MAXIMUM_QUALITY = 50,
    ITEM_MENDING_RESET_QUALITY = 1,
    ITEM_MENDING_WARNING_ROLL = 20,
    ITEM_MENDING_WARNING_LIMIT = 4,
    ITEM_DAMAGE_REMOVAL_THRESHOLD = 1
};


char boost_prefix[] = "the";
char boost_reduced_message[] = "partially ";
char boost_end_message[] = "mended";
char boost_missing_message[] = "strengthened";
char boost_reset_message[] = "but it looks too fragile!";

/* Mend an item: raise its quality, pay the applied amount off against the
   item's kind-0x8e (damage) record — removing it once it drops to one or
   below — and report.  Without a kind-0x80 record, quality past fifty
   snaps back to one ("too fragile") with a one-in-five warning. */
int apply_actor_boost(qmajik_item far *item,
                      qmajik_pool_record far *effect)
{
    qmajik_pool_record far *record;

    strcpy(shared_message_buffer, boost_prefix);
    strcat(shared_message_buffer, format_item_display_name(item));
    strcat(shared_message_buffer, apply_observer_suffix);

    item->quality += ITEM_MENDING_QUALITY_RANGE -
                     random_below(ITEM_MENDING_QUALITY_RANGE -
                                  effect->magnitude);
    if ((record = find_record_by_kind(
             item->effects, QMAJIK_EFFECT_BROKEN_SHIELD)) != 0) {
        record->magnitude -= effect->magnitude;
        if (record->magnitude <= ITEM_DAMAGE_REMOVAL_THRESHOLD)
            detach_and_free_object_run(item, record);
        else
            strcat(shared_message_buffer, boost_reduced_message);
        strcat(shared_message_buffer, boost_end_message);
    } else {
        strcat(shared_message_buffer, boost_missing_message);
    }
    write_message_line(shared_message_buffer);

    if (find_record_by_kind(
            item->effects, QMAJIK_EFFECT_CURSE_INVERSION) == 0 &&
        item->quality > ITEM_MENDING_MAXIMUM_QUALITY) {
        item->quality = ITEM_MENDING_RESET_QUALITY;
        if (random_below(ITEM_MENDING_WARNING_ROLL) <
            ITEM_MENDING_WARNING_LIMIT)
            write_message_line(boost_reset_message);
    }
    return 1;
}
