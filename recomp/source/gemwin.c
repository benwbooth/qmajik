#include "qapi.h"
#include "items.h"
#include "factdata.h"
/* The win condition: thirteen gems chained on the touchstone, recovered
 * from MAJIK.EXE. */

/*
 * Judge whether the worn item wins the game: the item itself must be
 * the first special kind (its kind entry is gem_chain_anchor_kind) at
 * variant seven, and exactly thirteen items of the second special kind
 * (gem_chain_follower_kind, again variant seven) must hang off its
 * flags-linked chain. On success the three victory messages print.
 */
int check_gem_win_condition(qmajik_actor far *unused_actor,
                            qmajik_item far *item)
{
    qmajik_item far *cursor;
    register int follower_count;

    follower_count = 0;
    if (item_factory_class_tables[item->item_class] + item->kind !=
            &gem_anchor_kind ||
        item->variant != QMAJIK_GEM_CHAIN_REQUIRED_VARIANT)
        goto invalid_chain;

    if ((item->flags & QMAJIK_ITEM_CHAINED) != 0)
        cursor = item->next;
    else
        goto clear_cursor;
    goto test_cursor;

scan_cursor:
    if (item_factory_class_tables[cursor->item_class] + cursor->kind !=
            &gem_follower_kind ||
        cursor->variant != QMAJIK_GEM_CHAIN_REQUIRED_VARIANT)
        goto invalid_chain;

    follower_count++;
    if (follower_count != QMAJIK_GEM_CHAIN_REQUIRED_FOLLOWERS)
        goto advance_cursor;
    display_message(gem_victory_message_one);
    display_message(gem_victory_message_two);
    display_message(gem_victory_message_three);

invalid_chain:
    return 0;

advance_cursor:
    if ((cursor->flags & QMAJIK_ITEM_CHAINED) == 0)
        goto clear_cursor;
    cursor = cursor->next;
    goto test_cursor;

clear_cursor:
    cursor = 0;

test_cursor:
    if (cursor != 0)
        goto scan_cursor;
    goto invalid_chain;
}
