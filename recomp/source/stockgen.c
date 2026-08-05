#include "qapi.h"
#include "items.h"
/* Randomized dungeon-item stocking recovered from MAJIK.EXE. */

typedef unsigned long stock_effect_address;

qmajik_item_kind far *stock_class_tables[1];
extern int far current_generation_level;

#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int count_table_entries(int item_class);
#endif
#ifndef __clang__
extern qmajik_item far *manufacture_item(
    int item_class, int kind, int variant_index, int level,
    int enchantment_index, int property_group);
#endif
#ifndef __clang__
extern unsigned long make_record(
    int kind, int strength, int magnitude, int tag, int handler);
#endif
#ifndef __clang__
extern void insert_node_after(qmajik_pool_record far *head,
                              unsigned long record);
#endif
#ifndef __clang__
extern void place_on_map(int row, int column, qmajik_item far *item);
#endif

/* Stock a dungeon level with depth-weighted random items.  A descriptor's
   pile flag may make an item the anchor for less-prominent followers, while
   some first items receive a rubble/wall concealment effect. */
int populate_generated_items(int level)
{
    int attempts;
    int kind;
    int pile_remaining;
    int common_item_threshold;
    qmajik_item far *item;
    qmajik_item far *pile_anchor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    stock_effect_address record;
    register int item_class;
    register int stock_choice;

    pile_anchor = 0;
    pile_remaining = 0;

    if (current_generation_level < QMAJIK_STOCK_FIRST_DEPTH_BAND)
        common_item_threshold = QMAJIK_STOCK_FIRST_COMMON_CHANCE;
    else if (current_generation_level < QMAJIK_STOCK_SECOND_DEPTH_BAND)
        common_item_threshold = QMAJIK_STOCK_SECOND_COMMON_CHANCE;
    else if (current_generation_level < QMAJIK_STOCK_THIRD_DEPTH_BAND)
        common_item_threshold = QMAJIK_STOCK_THIRD_COMMON_CHANCE;
    else
        common_item_threshold = QMAJIK_STOCK_DEEPEST_COMMON_CHANCE;

    for (attempts = 0;
         attempts < level * QMAJIK_STOCK_ITEMS_PER_LEVEL +
                    QMAJIK_STOCK_BASE_ITEMS;
         ++attempts) {
        if (attempts > QMAJIK_STOCK_MAXIMUM_ITEMS)
            return 0;

        if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                common_item_threshold) {
            if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                    QMAJIK_STOCK_PRIMARY_CLASS_CHANCE)
                item_class = QMAJIK_STOCK_PRIMARY_ITEM_CLASS;
            else if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                     QMAJIK_STOCK_SECONDARY_CLASS_CHANCE)
                item_class = QMAJIK_STOCK_SECONDARY_ITEM_CLASS;
            else
                item_class = QMAJIK_STOCK_TERTIARY_ITEM_CLASS;
        } else {
            stock_choice = random_below(QMAJIK_STOCK_ALTERNATE_CLASS_ROLL_FACES) +
                QMAJIK_STOCK_ALTERNATE_CLASS_BASE;
            if (stock_choice == QMAJIK_STOCK_ALTERNATE_PRIMARY_RESULT)
                item_class = QMAJIK_STOCK_PRIMARY_ITEM_CLASS;
            else
                item_class = stock_choice;
        }

        kind = random_below(count_table_entries(item_class)) - 1;
        if (current_generation_level < QMAJIK_STOCK_SPECIAL_LEVEL_LIMIT &&
            random_below(QMAJIK_STOCK_SPECIAL_ROLL_FACES) <
                QMAJIK_STOCK_SPECIAL_ROLL_UNDER) {
            item_class = QMAJIK_STOCK_EARLY_SPECIAL_ITEM_CLASS;
            kind = QMAJIK_STOCK_EARLY_SPECIAL_KIND;
        } else if (current_generation_level <
                       QMAJIK_STOCK_SPECIAL_LEVEL_LIMIT &&
                   random_below(QMAJIK_STOCK_SPECIAL_ROLL_FACES) <
                       QMAJIK_STOCK_SPECIAL_ROLL_UNDER) {
            item_class = QMAJIK_STOCK_PRIMARY_ITEM_CLASS;
            kind = QMAJIK_STOCK_EARLY_PRIMARY_KIND;
        }

        item = manufacture_item(
            item_class, kind, QMAJIK_RANDOM_CHOICE,
            random_below(QMAJIK_STOCK_ITEM_LEVEL_ROLL_FACES) +
                (level * QMAJIK_STOCK_ITEM_LEVEL_MULTIPLIER) /
                    QMAJIK_STOCK_ITEM_LEVEL_DIVISOR -
                QMAJIK_STOCK_ITEM_LEVEL_ADJUSTMENT,
            QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);

        if (item == 0) {
            --attempts;
            goto next_attempt;
        }

        if (pile_anchor == 0)
            goto first_item;

        kind_entry = stock_class_tables[item->item_class] + item->kind;
        descriptor = kind_entry->variants + item->variant;
        if (item->appearance >= pile_anchor->appearance)
            goto place_item;
        if ((descriptor->flags & QMAJIK_DESCRIPTOR_ANCHORS_PILE) != 0)
            goto place_item;
        if (item_class == QMAJIK_STOCK_NEVER_BURY_ITEM_CLASS)
            goto place_item;

        --pile_remaining;
        item->row = pile_anchor->row;
        item->column = pile_anchor->column;
        item->previous = pile_anchor;
        item->next = pile_anchor->next;
        item->flags |= QMAJIK_ITEM_IN_PILE;
        if (item->next != 0)
            item->next->previous = item;
        pile_anchor->next = item;
        if (pile_remaining != 0)
            goto check_pile_anchor;
        pile_anchor = 0;
        goto next_attempt;

first_item:
        if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                current_generation_level) {
            if (random_below(QMAJIK_STOCK_CONCEAL_ROLL_FACES) <
                    QMAJIK_STOCK_CONCEAL_RUBBLE_UNDER)
                stock_choice = QMAJIK_RUBBLE_GLYPH;
            else
                stock_choice = QMAJIK_WALL_GLYPH;
            record = make_record(QMAJIK_EFFECT_CONCEALED_ITEM, 0, stock_choice,
                                 QMAJIK_TAG_CONCEALED_ITEM, 0);
            insert_node_after(item->effects, record);
        }

place_item:
        place_on_map(0, 0, item);

check_pile_anchor:
        if (pile_anchor == 0) {
            kind_entry = stock_class_tables[item->item_class] + item->kind;
            descriptor = kind_entry->variants + item->variant;
            if ((descriptor->flags & QMAJIK_DESCRIPTOR_ANCHORS_PILE) != 0) {
                pile_remaining = random_below(
                    QMAJIK_STOCK_PILE_ROLL_FACES) +
                    level / QMAJIK_STOCK_PILE_LEVEL_DIVISOR - 1;
                if (pile_remaining != 0)
                    pile_anchor = item;
            }
        }

next_attempt:
        ;
    }
    return 0;
}
