#include "qapi.h"
#include "itemgen.h"
/* Item construction recovered from MAJIK.EXE. */

extern qmajik_generation_definition far generation_definitions[];
qmajik_enchantment_definition enchantment_definitions[1];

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
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int roll_dice_total(int dice_base, int dice_count, int dice_faces);
#endif
#ifndef __clang__
extern qmajik_item far *allocate_item_record(void);
#endif
#ifndef __clang__
extern void attach_item_effect(qmajik_item far *item, int kind,
                             int strength, int magnitude, int tag,
                             int handler);
#endif
#ifndef __clang__
extern qmajik_effect_magnitude_view far *find_record_by_kind(
    void far *effects, int kind);
#endif
#ifndef __clang__
extern unsigned long create_generation_record(
    int kind, int first_value, int second_value,
    int third_value, int fourth_value);
#endif
#ifndef __clang__
extern int attach_generation_record(qmajik_generation_record far * far *records,
                                    qmajik_generation_record far *record,
                                    unsigned int mode);
#endif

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
    unsigned int far *enchantment_choice;
    unsigned int far *property_list;
    int rolled_or_master_mark;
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

        if ((descriptor->flags &
                QMAJIK_DESCRIPTOR_HAS_ARMOUR_DICE) != 0) {
            rolled_or_master_mark = roll_dice_total(
                descriptor->primary_dice_base,
                descriptor->primary_dice_count,
                descriptor->primary_dice_faces);
            attach_item_effect(item, QMAJIK_EFFECT_ARMOUR, 0,
                               rolled_or_master_mark,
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
            enchantment_choice = descriptor->enchantments;
            enchantment_choice = enchantment_choice + enchantment_index;
            enchantment = enchantment_definitions + *enchantment_choice;
            item->quality += roll_dice_total(enchantment->dice_base,
                                                enchantment->dice_count,
                                                enchantment->dice_faces);
            attach_item_effect(item, QMAJIK_EFFECT_ENCHANTMENT, 0,
                               enchantment->magnitude, 0, 0);
        }

        if ((descriptor->flags &
                QMAJIK_DESCRIPTOR_HAS_QUANTITY_DICE) != 0) {
            rolled_or_master_mark = roll_dice_total(
                0, descriptor->flags & QMAJIK_FACTORY_QUANTITY_DICE_MASK,
                QMAJIK_FACTORY_QUANTITY_ROLL_FACES);
            attach_item_effect(item, QMAJIK_EFFECT_QUANTITY, 0,
                               rolled_or_master_mark, 0, 0);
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

            property_list = descriptor->properties;
            property_list = property_list + property_group;
            while (*property_list != 0) {
                property = generation_templates + *property_list;
                while (property != 0) {
                    rolled_or_master_mark =
                        property->kind & QMAJIK_MASTER_VARIANT_MARK;
                    effect = (qmajik_effect_magnitude_view far *)
                        create_generation_record(
                            property->kind,
                            rolled_or_master_mark
                                ? generation_definitions[
                                      property->kind &
                                      QMAJIK_MASTER_VARIANT_INDEX_MASK]
                                      .strength
                                : 0,
                            rolled_or_master_mark
                                ? item_level : property->magnitude,
                            property->into_tag,
                            property->into_handler);
                    if (property->chain != 0) {
                        attach_generation_record(
                            (qmajik_generation_record far * far *)&item->effects,
                            (qmajik_generation_record far *)effect, 1);
                        property = generation_templates + property->chain;
                    } else {
                        attach_generation_record(
                            (qmajik_generation_record far * far *)&item->effects,
                            (qmajik_generation_record far *)effect, 0);
                        property = 0;
                    }
                }
                ++property_list;
            }
        }

        descriptor = 0;
    }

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
