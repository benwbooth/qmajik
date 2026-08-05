#include "qapi.h"
#include "itemgen.h"
#include "gstate.h"
/* Item-factory helpers recovered from MAJIK.EXE (factory block 0x0_D010).
   This module builds item records; their effect
   chains carry the enchantments, properties and bonuses. */

/* Item record under construction (recomp/NAMING.md item family). */
/* 33-byte variant descriptor (catalog 7). */
/* Eleven-byte kind entry from a class table (catalog 7). */
/* Ten-byte property entry (catalog 7, table at 0x4_1156): a template for
   the effect record a property attaches. */
#ifdef QMAJIK_ITEM_DEFINITION_DATA_OWNER
#define factory_class_tables ((qmajik_item_kind far * near *)((unsigned char near *)&item_factory_data_base + QMAJIK_FACTORY_CLASS_TABLE_OFFSET))
#define generation_templates (*(qmajik_generation_template near (*)[1])((unsigned char near *)&item_factory_data_base + QMAJIK_FACTORY_PROPERTY_TABLE_OFFSET))
#endif

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

/* Attach one effect record to the item's chain, filling the header in
   prepare_record order (kind/strength/magnitude/tag/handler). */
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect(
    qmajik_item far *item, qmajik_effect_kind kind, int strength,
    int magnitude, qmajik_effect_tag tag, int handler)
{
    qmajik_factory_effect_record far *record;

    record = allocate_pool_record();
    record->kind = kind;
    record->magnitude = magnitude;
    record->tag = tag;
    record->handler = handler;
    record->strength = strength;
    record->flags = 0;
    record->next = item->effects;
    record->previous = 0;
    if (record->next != 0)
        record->next->previous = record;
    item->effects = record;
#ifdef __clang__
    return record;
#endif
}
/* Kept because the original binary carries it; always returns zero. */
int no_op_item_factory_callback(int callback_context)
{
    return 0;
}

/* Count the leading descriptors whose rank is within the level, bounded
   by the kind entry's own limit. */
int count_entries_within_rank(qmajik_item_variant far *descriptors,
                            int level, int maximum)
{
    int count;

    for (count = 0;
         descriptors->rank <= level && count < maximum;
         ++count)
        ++descriptors;
    return count;
}

/* Count the index pairs in the descriptor's zero-ended enchantment list. */
int count_paired_entries(qmajik_item_variant far *descriptor,
                         int generation_level)
{
    int far *list_cursor;
    int count;

    if (descriptor->enchantments == 0)
        return 0;
    list_cursor = descriptor->enchantments;
    count = 0;
    while (*list_cursor != 0) {
        ++list_cursor;
        ++count;
        if (*list_cursor == 0)
            ++list_cursor;
    }
    return count;
}

/* Count the kind entries in a class table (a zero glyph byte ends it). */
int count_table_entries(int category)
{
    int count;
    qmajik_item_kind far *entry;

    entry = factory_class_tables[category];
    count = 0;
    while (entry->glyph != 0) {
        ++entry;
        ++count;
    }
    return count;
}

/* Count the property groups whose first property's magnitude is within
   the level; each group is a zero-ended run of property indices. */
int count_groups_within_rank(qmajik_item_variant far *descriptor,
                       int maximum_level)
{
    int far *list_cursor;
    qmajik_generation_template far *property;
    int count;

    if (descriptor->properties == 0)
        return 0;
    list_cursor = descriptor->properties;
    if (*list_cursor == 0)
        return 0;
    count = 0;
    while (*list_cursor != 0) {
        property = generation_templates + *list_cursor;
        if (property->magnitude > maximum_level)
            break;
        ++count;
        while (*list_cursor != 0)
            ++list_cursor;
        ++list_cursor;
    }
    return count;
}

/* Return the word offset of the wanted property group within the
   descriptor's property list. */
int position_of_group(qmajik_item_variant far *descriptor,
                       int wanted_group)
{
    int far *list_cursor;
    int offset;
    int group;

    if (descriptor->properties != 0) {
        list_cursor = descriptor->properties;
        if (*list_cursor != 0) {
            offset = 0;
            group = 1;
            while (*list_cursor != 0) {
                if (group == wanted_group)
                    return offset;
                while (*list_cursor != 0) {
                    ++offset;
                    ++list_cursor;
                }
                ++offset;
                ++group;
                ++list_cursor;
            }
        }
    }
    return 0;
}

#endif

/* Randomized item stocking and pile construction from MAJIK.EXE. */

#ifdef QMAJIK_ITEM_DEFINITION_DATA_OWNER
#define population_class_tables ((qmajik_item_kind far * near *)((unsigned char near *)&item_factory_data_base + QMAJIK_FACTORY_CLASS_TABLE_OFFSET))
#else
qmajik_item_kind far *population_class_tables[1];
#endif
#define current_generation_level \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

#ifndef __clang__
extern int count_table_entries(int category);
#endif
#ifndef __clang__
extern qmajik_item far *manufacture_item(
    int item_class, int kind, int variant_index, int level,
    int enchantment_index, int property_group);
#endif

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

/* Stock the level with items: up to level*8+10 spawns (never more than
   forty; catalog 18) of classes weighted by dungeon depth (band odds
   75/51 within 15/30/50/75 rising at depths 5/15/30), item level
   d8 + level*3/5 - 4.  Common items may carry a conceal effect
   (kind 0x55, tag 0x413, glyph 0xfa or rarely 0xdb); pile-anchoring
   descriptors (flag 0x8000) start a pile of d4 + level/5 - 1 buried
   (flag 0x10) followers fastened behind the anchor. */
int populate_generated_items(int level)
{
    int attempts;
    int kind;
    int pile_remaining;
    int threshold;
    qmajik_item far *item;
    qmajik_item far *pile_anchor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    unsigned long record;
    register int item_class;
    register int stock_choice;

    pile_anchor = 0;
    pile_remaining = 0;

    if (current_generation_level < QMAJIK_STOCK_FIRST_DEPTH_BAND)
        threshold = QMAJIK_STOCK_FIRST_COMMON_CHANCE;
    else if (current_generation_level < QMAJIK_STOCK_SECOND_DEPTH_BAND)
        threshold = QMAJIK_STOCK_SECOND_COMMON_CHANCE;
    else if (current_generation_level < QMAJIK_STOCK_THIRD_DEPTH_BAND)
        threshold = QMAJIK_STOCK_THIRD_COMMON_CHANCE;
    else
        threshold = QMAJIK_STOCK_DEEPEST_COMMON_CHANCE;

    for (attempts = 0;
         attempts < level * QMAJIK_STOCK_ITEMS_PER_LEVEL +
                    QMAJIK_STOCK_BASE_ITEMS;
         ++attempts) {
        if (attempts > QMAJIK_STOCK_MAXIMUM_ITEMS)
            return 0;

        if (random_below(QMAJIK_PERCENT_ROLL_FACES) < threshold) {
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

        kind_entry = population_class_tables[item->item_class] + item->kind;
        descriptor = kind_entry->variants + item->variant;
        if (item->appearance >= pile_anchor->appearance)
            goto place_item;
        if ((descriptor->flags & QMAJIK_DESCRIPTOR_ANCHORS_PILE) != 0)
            goto place_item;
        if (item_class == QMAJIK_STOCK_NEVER_BURY_ITEM_CLASS)
            goto place_item;

        /* bury the item in the pile_anchor's pile */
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
            kind_entry = population_class_tables[item->item_class] + item->kind;
            descriptor = kind_entry->variants + item->variant;
            if ((descriptor->flags & QMAJIK_DESCRIPTOR_ANCHORS_PILE) != 0) {
                pile_remaining = random_below(QMAJIK_STOCK_PILE_ROLL_FACES) +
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
/* Random hoard drop recovered from MAJIK.EXE. */

#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int count_table_entries(int kind);
#endif
/* Drop `count` random items (a count above eight collapses to one) of
   classes 0..4 or 7 at the square, all at the given item level. */
int drop_hoard(int level, int count, int row, int column)
{
    int kind;
    void far *item;
    register int item_class;
    register int index;

    if (count > QMAJIK_HOARD_COLLAPSE_OVER)
        count = QMAJIK_HOARD_COLLAPSED_COUNT;

    for (index = 0; index < count; index++) {
        do {
            item_class = random_below(QMAJIK_HOARD_CLASS_ROLL_FACES) - 1;
        } while (item_class > QMAJIK_HOARD_COMMON_CLASS_MAXIMUM &&
                 item_class != QMAJIK_HOARD_COIN_CLASS);

        kind = random_below(count_table_entries(item_class)) - 1;
        item = manufacture_item(item_class, kind, QMAJIK_RANDOM_CHOICE, level,
                                QMAJIK_RANDOM_CHOICE,
                                QMAJIK_RANDOM_CHOICE);
        if (item == 0)
            index--;
        else
            place_on_map(row, column, item);
    }
    return 0;
}

#endif

/* Item manufacture recovered from MAJIK.EXE. */



extern unsigned char master_variant_table_end;
#define generation_definitions \
    ((qmajik_generation_definition far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#ifdef QMAJIK_ITEM_DEFINITION_DATA_OWNER
#define generation_item_definitions (*(qmajik_enchantment_definition near (*)[1])((unsigned char near *)&item_factory_data_base + QMAJIK_FACTORY_ENCHANTMENT_TABLE_OFFSET))
#else
qmajik_enchantment_definition generation_item_definitions[1];
#endif

#ifndef __clang__
extern int count_table_entries(int item_class);
#endif
#ifndef __clang__
extern int count_entries_within_rank(qmajik_item_variant far *descriptors,
                                   int level, int count);
#endif
#ifndef __clang__
extern int count_paired_entries(qmajik_item_variant far *descriptor,
                                   int level);
#endif
#ifndef __clang__
extern int count_groups_within_rank(qmajik_item_variant far *descriptor,
                              int level);
#endif
#ifndef __clang__
extern int position_of_group(qmajik_item_variant far *descriptor,
                              int choice);
#endif
#ifndef __clang__
extern void attach_item_effect(qmajik_item far *item,
                             qmajik_effect_kind kind,
                             int strength, int magnitude,
                             qmajik_effect_tag tag,
                             int handler);
#endif
#ifndef __clang__
extern int attach_generation_record(qmajik_generation_record far * far *records,
                                    qmajik_generation_record far *record,
                                    unsigned int mode);
#endif

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

/* Manufacture one item: clamp the level to 1..30, pick the kind and a
   descriptor within rank, then fill the record from the descriptor -
   quality (grade/10 + 2 plus a level roll), armour dice (flag 0x200)
   as a kind/tag-0x40a effect, an enchantment pair (kind-4 effect plus
   quality dice), quantity dice (flag 0x800) as a kind-10 effect, and
   flag-eight unless withheld (flag 0x400).  Weapon-like classes may
   then gain a power bonus (flag 0x200 again, kind 0x9b, tag 0x40a) or,
   when the categories word allows blessing (0x400), to-hit and damage
   bonuses (kinds 0x99/0x9a, tags 0x408/0x409), and finally a property
   group whose templates attach chained effect records; a kind-0x80
   inversion mark turns the bonuses negative (cursed). */
qmajik_item far *manufacture_item(
    int item_class, int kind, int variant_index, int level,
    int enchantment_index, int property_group)
{
    qmajik_item_variant far *descriptor;
    qmajik_item_variant far *descriptors;
    qmajik_item far *item;
    qmajik_item far *item_chain;
    qmajik_enchantment_definition far *enchantment;
    qmajik_generation_template far *property;
    qmajik_effect_magnitude_view far *effect;
    qmajik_item_kind far *kind_table;
    unsigned int far *choice;
    unsigned int far *list;
    int flagged;
    int descriptor_limit;
    register int factory_amount;
    register int item_level;

    item_level = level;
    item_level = item_level > QMAJIK_FACTORY_MAXIMUM_LEVEL
        ? QMAJIK_FACTORY_MAXIMUM_LEVEL : item_level;
    item_level = item_level < QMAJIK_FACTORY_MINIMUM_LEVEL
        ? QMAJIK_FACTORY_MINIMUM_LEVEL : item_level;

    kind_table = factory_class_tables[item_class];
    if (kind == QMAJIK_RANDOM_CHOICE)
        kind = random_below(count_table_entries(item_class)) - 1;

    descriptors = kind_table[kind].variants;
    if (variant_index < 0) {
        descriptor_limit = kind_table[kind].rank_flags;
        factory_amount = count_entries_within_rank(descriptors, item_level,
                                        descriptor_limit);
        if (factory_amount < 1)
            return 0;
        variant_index = random_below(factory_amount) - 1;
    }

    descriptor = descriptors + variant_index;
    item_chain = 0;

    while (descriptor != 0) {
        item = allocate_item_record();
        if (item_chain == 0) {
            item_chain = item;
        } else {
            item_chain->flags |= QMAJIK_ITEM_CHAINED;
            item->previous = item_chain;
            item->next = item_chain->next;
            if (item->next != 0) {
                item->flags |= QMAJIK_ITEM_CHAINED;
                item->next->previous = item;
            }
            item_chain->next = item;
        }

        item->level = item_level;
        item->appearance = descriptor->appearance;
        item->grade = descriptor->grade;
        item->variant = (unsigned char)variant_index;
        item->item_class = (unsigned char)item_class;
        item->kind = (unsigned char)kind;

        if ((descriptor->flags & QMAJIK_DESCRIPTOR_HAS_ARMOUR_DICE) != 0) {
            flagged = roll_dice_total(descriptor->primary_dice_base,
                                       descriptor->primary_dice_count,
                                       descriptor->primary_dice_faces);
            attach_item_effect(item, QMAJIK_EFFECT_ARMOUR, 0, flagged,
                               QMAJIK_TAG_ARMOUR_OR_POWER, 0);
        }

        if (enchantment_index < 0) {
            factory_amount = count_paired_entries(descriptor, item_level);
            enchantment_index = factory_amount != 0
                ? (random_below(factory_amount) - 1) *
                    QMAJIK_FACTORY_ENCHANTMENT_PAIR_WORDS
                : 0;
        }

        if (descriptor->grade != 0)
            item->quality = descriptor->grade /
                QMAJIK_FACTORY_GRADE_PER_QUALITY +
                QMAJIK_FACTORY_QUALITY_BASE;
        else
            item->quality = QMAJIK_FACTORY_PLAIN_QUALITY;
        item->quality += random_below(item->level);

        if (descriptor->enchantments != 0) {
            choice = descriptor->enchantments;
            choice = choice + enchantment_index;
            enchantment = generation_item_definitions + *choice;
            item->quality += roll_dice_total(enchantment->dice_base,
                                                 enchantment->dice_count,
                                                 enchantment->dice_faces);
            attach_item_effect(item, QMAJIK_EFFECT_ENCHANTMENT, 0,
                               enchantment->magnitude, 0, 0);
        }

        if ((descriptor->flags & QMAJIK_DESCRIPTOR_HAS_QUANTITY_DICE) != 0) {
            flagged = roll_dice_total(0,
                descriptor->flags & QMAJIK_FACTORY_QUANTITY_DICE_MASK,
                QMAJIK_FACTORY_QUANTITY_ROLL_FACES);
            attach_item_effect(item, QMAJIK_EFFECT_QUANTITY, 0, flagged,
                               0, 0);
        }

        if ((descriptor->flags &
                QMAJIK_DESCRIPTOR_WITHHOLDS_APPRAISAL) == 0)
            item->flags |= QMAJIK_ITEM_APPRAISED;

        if (item_class < QMAJIK_FACTORY_EXCLUDED_CLASS_LOW ||
            item_class > QMAJIK_FACTORY_EXCLUDED_CLASS_HIGH) {
            if ((descriptor->flags &
                    QMAJIK_DESCRIPTOR_HAS_ARMOUR_DICE) != 0 &&
                random_below(QMAJIK_FACTORY_BONUS_ROLL_FACES) <
                    QMAJIK_FACTORY_BONUS_ROLL_UNDER) {
                item->flags |= QMAJIK_ITEM_CURSED;
                if (item_level < QMAJIK_FACTORY_BONUS_MINIMUM_LEVEL)
                    factory_amount = 0;
                else
                    factory_amount = random_below(
                        item_level / QMAJIK_FACTORY_POWER_LEVEL_DIVISOR);
                attach_item_effect(item, QMAJIK_EFFECT_POWER_BONUS, 0,
                                   factory_amount, QMAJIK_TAG_ARMOUR_OR_POWER, 0);
                if (random_below(QMAJIK_FACTORY_BONUS_ROLL_FACES) <
                        QMAJIK_FACTORY_CHAIN_STOPS_UNDER)
                    break;
            }

            if ((descriptor->categories &
                    QMAJIK_DESCRIPTOR_MAY_BE_BLESSED) != 0 &&
                random_below(QMAJIK_FACTORY_BONUS_ROLL_FACES) <
                    QMAJIK_FACTORY_BONUS_ROLL_UNDER) {
                item->flags |= QMAJIK_ITEM_BLESSED;
                if (item_level < QMAJIK_FACTORY_BONUS_MINIMUM_LEVEL)
                    factory_amount = 0;
                else
                    factory_amount = (random_below(
                                 QMAJIK_FACTORY_BLESSED_ROLL_FACES) +
                             item_level /
                                 QMAJIK_FACTORY_BLESSED_LEVEL_DIVISOR) *
                        QMAJIK_FACTORY_TO_HIT_MULTIPLIER;
                attach_item_effect(item, QMAJIK_EFFECT_TO_HIT_BONUS, 0,
                                   factory_amount, QMAJIK_TAG_TO_HIT_BONUS, 0);

                if (item_level < QMAJIK_FACTORY_BONUS_MINIMUM_LEVEL)
                    factory_amount = 0;
                else
                    factory_amount = random_below(
                        item_level / QMAJIK_FACTORY_BLESSED_LEVEL_DIVISOR);
                attach_item_effect(item, QMAJIK_EFFECT_DAMAGE_BONUS, 0,
                                   factory_amount, QMAJIK_TAG_DAMAGE_BONUS, 0);
                if (random_below(QMAJIK_FACTORY_BONUS_ROLL_FACES) <
                        QMAJIK_FACTORY_CHAIN_STOPS_UNDER)
                    break;
            }

            if (property_group < 0) {
                factory_amount = count_groups_within_rank(descriptor, item_level);
                if (factory_amount == 0)
                    break;
                factory_amount = random_below(factory_amount);
                property_group = position_of_group(descriptor, factory_amount);
            }

            list = descriptor->properties;
            list = list + property_group;
            while (*list != 0) {
                property = generation_templates + *list;
                while (property != 0) {
                    flagged = property->kind & QMAJIK_MASTER_VARIANT_MARK;
                    effect = (qmajik_effect_magnitude_view far *)make_record(
                        property->kind,
                        flagged ? generation_definitions[
                            property->kind &
                                QMAJIK_MASTER_VARIANT_INDEX_MASK].strength : 0,
                        flagged ? item_level : property->magnitude,
                        property->into_tag,
                        property->into_handler);
                    if (property->chain != 0) {
                        attach_generation_record(
                            (qmajik_generation_record far * far *)&item->effects,
                            (qmajik_generation_record far *)effect,
                            QMAJIK_RECORD_RUN_CONTINUES);
                        property = generation_templates + property->chain;
                    } else {
                        attach_generation_record(
                            (qmajik_generation_record far * far *)&item->effects,
                            (qmajik_generation_record far *)effect, 0);
                        property = 0;
                    }
                }
                ++list;
            }
        }

        descriptor = 0;
    }

    /* a kind-0x80 inversion mark makes the attached bonuses negative */
    if ((item->flags & QMAJIK_ITEM_CURSED) != 0) {
        if (find_record_by_kind(item->effects,
                                QMAJIK_EFFECT_CURSE_INVERSION) == 0)
            goto finished;
        effect = find_record_by_kind(item->effects,
                                     QMAJIK_EFFECT_POWER_BONUS);
    } else {
        if ((item->flags & QMAJIK_ITEM_BLESSED) == 0)
            goto finished;
        if (find_record_by_kind(item->effects,
                                QMAJIK_EFFECT_CURSE_INVERSION) == 0)
            goto finished;
        effect = find_record_by_kind(item->effects,
                                     QMAJIK_EFFECT_TO_HIT_BONUS);
        if (effect != 0)
            effect->magnitude *= -1;
        effect = find_record_by_kind(item->effects,
                                     QMAJIK_EFFECT_DAMAGE_BONUS);
    }
    if (effect != 0)
        effect->magnitude *= -1;

finished:
    return item_chain;
}

#endif

/* Item record view for the spellbook builder. */
extern int divine_spells[];
extern int arcane_spells[];
#define generation_list_one ((int far *)divine_spells)
#define generation_list_two ((int far *)arcane_spells)

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

/* Append a record to the tail of the item's effect chain; mode bit 1
   marks the record as chained to the one that follows. */
int attach_generation_record(qmajik_generation_record far * far *head,
                             qmajik_generation_record far *record,
                             unsigned int flags)
{
    qmajik_generation_record far *cursor;

    cursor = *head;
    record->flags |= flags;
    if (cursor != 0) {
        while (cursor->next != 0)
            cursor = cursor->next;
        record->previous = cursor;
        cursor->next = record;
    } else {
        *head = record;
    }
    return 0;
}

#endif

#ifdef QMAJIK_ITEM_DEFINITION_DATA_OWNER
#define gem_class_tables ((qmajik_item_kind far * near *)((unsigned char near *)&item_factory_data_base + QMAJIK_FACTORY_CLASS_TABLE_OFFSET))
#define gem_chain_anchor_kind (*(qmajik_item_kind near *)((unsigned char near *)&item_factory_data_base + QMAJIK_GEM_CHAIN_ANCHOR_OFFSET))
#define gem_chain_follower_kind (*(qmajik_item_kind near *)((unsigned char near *)&item_factory_data_base + QMAJIK_GEM_CHAIN_FOLLOWER_OFFSET))
#else
extern qmajik_item_kind far *gem_class_tables[];
extern qmajik_item_kind gem_chain_anchor_kind;
extern qmajik_item_kind gem_chain_follower_kind;
#endif

#ifdef QMAJIK_ITEM_DEFINITION_DATA_OWNER
#define chain_complete_message_one ((char far *)((char near *)&item_factory_data_base + QMAJIK_GEM_CHAIN_MESSAGE_ONE_OFFSET))
#define chain_complete_message_two ((char far *)((char near *)&item_factory_data_base + QMAJIK_GEM_CHAIN_MESSAGE_TWO_OFFSET))
#define chain_complete_message_three ((char far *)((char near *)&item_factory_data_base + QMAJIK_GEM_CHAIN_MESSAGE_THREE_OFFSET))
#else
char chain_complete_message_one[] = "you have collected all the gems!";
char chain_complete_message_two[] = "you are a winner!!!";
char chain_complete_message_three[] = "please retire this character";
#endif

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

/* The win condition: the item must be the first special kind at variant
   seven, with exactly thirteen items of the second special kind (again
   variant seven) fastened behind it; success prints the three victory
   messages.  The caller's actor far pointer arrives as two unused words. */
int check_gem_win_condition(int actor_offset,
                            int actor_segment,
                            qmajik_item far *record)
{
    qmajik_item far *cursor;
    register int gems;

    gems = 0;
    if (gem_class_tables[record->item_class] + record->kind !=
            &gem_chain_anchor_kind ||
        record->variant != QMAJIK_GEM_CHAIN_REQUIRED_VARIANT)
        goto invalid_chain;

    if ((record->flags & QMAJIK_ITEM_CHAINED) != 0)
        cursor = record->next;
    else
        goto clear_cursor;
    goto test_cursor;

scan_cursor:
    if (gem_class_tables[cursor->item_class] + cursor->kind !=
            &gem_chain_follower_kind ||
        cursor->variant != QMAJIK_GEM_CHAIN_REQUIRED_VARIANT)
        goto invalid_chain;

    gems++;
    if (gems != QMAJIK_GEM_CHAIN_REQUIRED_FOLLOWERS)
        goto advance_cursor;
    write_message_line(chain_complete_message_one);
    write_message_line(chain_complete_message_two);
    write_message_line(chain_complete_message_three);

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

#endif

#ifndef QMAJIK_PARTYALL_HEAD_ONLY

/* Build the starting spell library: a stack of nine class-1 kind-11
   items chained together, each named through a kind-0x94 override
   (7 or 8 titles the anchor by the flag bits - 1 divine, 2 arcane -
   and 0..7 title the rest), then for each requested level fill the
   books with spells from the divine/arcane lists at even odds, each as
   a master-table property record (kind | 0x8000, strength and handler
   from the master entry, tag 0x464, magnitude = the level count). */
qmajik_item far *manufacture_spell_library(unsigned int flags,
                                                    int levels)
{
    qmajik_item far *item_chain;
    qmajik_item far *item;
    unsigned long record;
    register int index;
    register int level;

    item_chain = manufacture_item(
        QMAJIK_SPELLBOOK_ITEM_CLASS, QMAJIK_SPELLBOOK_ITEM_KIND,
        QMAJIK_SPELLBOOK_ANCHOR_VARIANT, QMAJIK_SPELLBOOK_ITEM_LEVEL,
        QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
    item_chain->flags |= QMAJIK_ITEM_CHAINED;
    item_chain->flags |= flags << QMAJIK_SPELLBOOK_TRADITION_SHIFT;
    record = make_record(QMAJIK_EFFECT_ITEM_NAME_OVERRIDE, 0,
                                (flags & QMAJIK_SPELLBOOK_DIVINE) != 0
                                    ? QMAJIK_SPELLBOOK_DIVINE_TITLE
                                    : QMAJIK_SPELLBOOK_ARCANE_TITLE,
                                0, 0);
    attach_generation_record(&item_chain->effects, record, 0);

    for (level = QMAJIK_SPELLBOOK_TITLE_FOLLOWERS;
         level > 0; --level) {
        item = manufacture_item(
            QMAJIK_SPELLBOOK_ITEM_CLASS, QMAJIK_SPELLBOOK_ITEM_KIND,
            QMAJIK_SPELLBOOK_FOLLOWER_VARIANT,
            QMAJIK_SPELLBOOK_ITEM_LEVEL, QMAJIK_RANDOM_CHOICE,
            QMAJIK_RANDOM_CHOICE);
        record = make_record(QMAJIK_EFFECT_ITEM_NAME_OVERRIDE, 0,
                             level - 1, 0, 0);
        attach_generation_record(&item->effects, record, 0);

        item->next = item_chain->next;
        item_chain->next = item;
        if (item->next != 0) {
            item->flags |= QMAJIK_ITEM_CHAINED;
            item->next->previous = item;
        }
    }

    item = item_chain->next;
    if (levels > QMAJIK_SPELLBOOK_MAXIMUM_LEVELS)
        levels = QMAJIK_SPELLBOOK_MAXIMUM_LEVELS;

    for (level = 0; level < levels; ++level) {
        if ((flags & QMAJIK_SPELLBOOK_DIVINE) != 0) {
            index = 0;
            while ((unsigned int)generation_definitions[
                       generation_list_one[index]].generation_level !=
                   (unsigned int)level + 1)
                ++index;

            goto check_one_definition;
one_definition:
                if (random_below(QMAJIK_PERCENT_ROLL_FACES) >
                        QMAJIK_SPELLBOOK_SELECTION_THRESHOLD) {
                    record = make_record(
                        generation_list_one[index] | QMAJIK_MASTER_VARIANT_MARK,
                        generation_definitions[
                            generation_list_one[index]].strength,
                        levels, QMAJIK_TAG_SPELL_LIBRARY,
                        generation_definitions[
                            generation_list_one[index]].handler);
                    attach_generation_record(
                        (qmajik_generation_record far * far *)&item->effects,
                        (qmajik_generation_record far *)record, 0);
                }
                ++index;
                if (generation_list_one[index] ==
                        QMAJIK_MASTER_VARIANT_LIST_END)
                    goto one_done;
check_one_definition:
            if ((unsigned int)generation_definitions[
                    generation_list_one[index]].generation_level ==
                (unsigned int)level + 1)
                goto one_definition;
one_done:
            ;
        }

        if ((flags & QMAJIK_SPELLBOOK_ARCANE) != 0) {
            index = 0;
            while ((unsigned int)generation_definitions[
                       generation_list_two[index]].generation_level !=
                   (unsigned int)level + 1)
                ++index;

            goto check_two_definition;
two_definition:
                if (random_below(QMAJIK_PERCENT_ROLL_FACES) >
                        QMAJIK_SPELLBOOK_SELECTION_THRESHOLD) {
                    record = make_record(
                        generation_list_two[index] | QMAJIK_MASTER_VARIANT_MARK,
                        generation_definitions[
                            generation_list_two[index]].strength,
                        levels, QMAJIK_TAG_SPELL_LIBRARY,
                        generation_definitions[
                            generation_list_two[index]].handler);
                    attach_generation_record(
                        (qmajik_generation_record far * far *)&item->effects,
                        (qmajik_generation_record far *)record, 0);
                }
                ++index;
                if (generation_list_two[index] ==
                        QMAJIK_MASTER_VARIANT_LIST_END)
                    goto two_done;
check_two_definition:
            if ((unsigned int)generation_definitions[
                    generation_list_two[index]].generation_level ==
                (unsigned int)level + 1)
                goto two_definition;
two_done:
            ;
        }
        item = item->next;
    }
    return item_chain;
}

#endif


#undef generation_list_two
#undef generation_list_one
#undef generation_definitions
#undef current_generation_level
