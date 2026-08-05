#include "itemgen.h"
/* Item-factory effect attachment helpers recovered from MAJIK.EXE. */

qmajik_item_kind far *factory_class_tables[1];
qmajik_generation_template generation_templates[1];

extern qmajik_factory_effect_record far *allocate_pool_record(void);

/* Allocate and prepend one effect record in pool-header field order. */
void attach_item_effect(qmajik_item far *item, int kind,
                        int strength, int magnitude, int tag,
                        int handler)
{
    qmajik_factory_effect_record far *effect;

    effect = allocate_pool_record();
    effect->kind = kind;
    effect->magnitude = magnitude;
    effect->tag = tag;
    effect->handler = handler;
    effect->strength = strength;
    effect->flags = 0;
    effect->next = item->effects;
    effect->previous = 0;
    if (effect->next != 0)
        effect->next->previous = effect;
    item->effects = effect;
}

int no_op_item_factory_callback(int callback_context)
{
    return 0;
}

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

int count_table_entries(int item_class)
{
    int count;
    qmajik_item_kind far *entry;

    entry = factory_class_tables[item_class];
    count = 0;
    while (entry->glyph != 0) {
        ++entry;
        ++count;
    }
    return count;
}

/* Count property groups whose first template is within the item level. */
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

/* Return the word offset of one property group in the zero-ended list. */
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
