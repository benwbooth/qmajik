/* Actor-generation module helpers recovered from MAJIK.EXE. */

struct actor_value_node {
    struct actor_value_node far *next;
    struct actor_value_node far *previous;
    int value_8;
    int value_10;
    int value_12;
    int value_14;
    int value_16;
    int value_18;
};

struct actor_record {
    struct actor_record far *next;
    struct actor_record far *previous;
    unsigned int level;
    unsigned char strength;
    unsigned char definition_type;
    unsigned char definition_class;
    char unused_0d[2];
    unsigned char definition_index;
    unsigned int flags;
    unsigned char variant;
    unsigned char category;
    struct actor_value_node far *records;
};

struct actor_definition {
    char unused_00[4];
    int scale_first;
    int scale_second;
    int scale_third;
    char unused_0a[8];
    unsigned char selection_level;
    unsigned char definition_class;
    unsigned char definition_type;
    unsigned int far *equipment_choices;
    unsigned int far *record_lists;
    unsigned int secondary_flags;
    unsigned int primary_flags;
};

struct actor_variant_group {
    unsigned char marker;
    char unused_01[4];
    struct actor_definition far *definitions;
    int definition_count;
};

struct generation_template {
    unsigned int kind;
    unsigned int next_value;
    int fourth_value;
    int third_value;
    unsigned int continuation;
};

struct actor_variant_group far *actor_category_groups[1];
struct generation_template generation_templates[1];

extern struct actor_value_node far *allocate_actor_value(void);

void attach_item_effect(struct actor_record far *actor, int value_8,
                      int value_16, int value_18, int value_14,
                      int value_10)
{
    struct actor_value_node far *record;

    record = allocate_actor_value();
    record->value_8 = value_8;
    record->value_18 = value_18;
    record->value_14 = value_14;
    record->value_10 = value_10;
    record->value_16 = value_16;
    record->value_12 = 0;
    record->next = actor->records;
    record->previous = 0;
    if (record->next != 0)
        record->next->previous = record;
    actor->records = record;
}

int unused_actor_generation_helper(int unused)
{
    return 0;
}

int count_entries_within_rank(struct actor_definition far *definitions,
                            int level, int maximum)
{
    int count;

    for (count = 0;
         definitions->selection_level <= level && count < maximum;
         ++count)
        ++definitions;
    return count;
}

int count_paired_entries(struct actor_definition far *definition,
                            int unused_level)
{
    int far *value;
    int count;

    if (definition->equipment_choices == 0)
        return 0;
    value = definition->equipment_choices;
    count = 0;
    while (*value != 0) {
        ++value;
        ++count;
        if (*value == 0)
            ++value;
    }
    return count;
}

int count_table_entries(int category)
{
    int count;
    struct actor_variant_group far *entry;

    entry = actor_category_groups[category];
    count = 0;
    while (entry->marker != 0) {
        ++entry;
        ++count;
    }
    return count;
}

int count_groups_within_rank(struct actor_definition far *definition,
                       int maximum_level)
{
    int far *value;
    struct generation_template far *entry;
    int count;

    if (definition->record_lists == 0)
        return 0;
    value = definition->record_lists;
    if (*value == 0)
        return 0;
    count = 0;
    while (*value != 0) {
        entry = generation_templates + *value;
        if (entry->third_value > maximum_level)
            break;
        ++count;
        while (*value != 0)
            ++value;
        ++value;
    }
    return count;
}

int position_of_group(struct actor_definition far *definition,
                       int wanted_group)
{
    int far *value;
    int offset;
    int group;

    if (definition->record_lists != 0) {
        value = definition->record_lists;
        if (*value != 0) {
            offset = 0;
            group = 1;
            while (*value != 0) {
                if (group == wanted_group)
                    return offset;
                while (*value != 0) {
                    ++offset;
                    ++value;
                }
                ++offset;
                ++group;
                ++value;
            }
        }
    }
    return 0;
}
