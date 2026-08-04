#include "gstate.h"
/* Class-object allocation and template-driven statistic setup from MAJIK.EXE. */

struct statistic_record {
    unsigned char maximum[6];
    unsigned char current[8];
    int maximum_health;
    int current_health;
    unsigned char random_maximum;
    unsigned char random_current;
    unsigned long experience;
    unsigned char speed_current;
    unsigned char speed_maximum;
    unsigned char level_value;
    unsigned char base_value;
};

struct class_object {
    struct class_object far *next;
    struct class_object far *previous;
    int first_value;
    int second_value;
    struct class_object far *back_reference;
    void far *target;
    struct statistic_record far *statistics;
    void far *record_list;
    void far *container;
    char unused_20[6];
    unsigned char subtype;
    unsigned char category;
    unsigned char level;
    unsigned char first_derived_value;
    unsigned char second_derived_value;
    char unused_2b[2];
    unsigned char state_flags;
    unsigned char glyph;
    unsigned char condition;
    unsigned char attribute_flags;
};

struct class_definition {
    char unused_00[4];
    void far *forms;
    int dice_count;
    int dice_addition;
    int dice_sides;
    unsigned long experience;
    unsigned char glyph;
    unsigned char first_derived_value;
    unsigned char second_derived_value;
    unsigned char minimum_level;
    unsigned char speed;
    unsigned char first_statistic;
    unsigned char fourth_statistic;
    unsigned char second_statistic;
    unsigned char fifth_statistic;
    unsigned char third_statistic;
    unsigned char sixth_statistic;
    unsigned char seventh_statistic;
    unsigned char eighth_statistic;
    unsigned char base_value;
    unsigned char level_value;
    unsigned char attribute_flags;
    int first_attributes;
    int second_attributes;
    int third_attributes;
    int fourth_attributes;
    int fifth_attributes;
    int sixth_attributes;
    int seventh_attributes;
    int eighth_attributes;
};

struct class_group {
    struct class_definition far *definitions;
    char unused_04[8];
};

struct attribute_definition {
    int values[3];
};

#ifdef QMAJIK_NATIVE_DATA_C0F48
#define class_groups (*(struct class_group near (*)[1])((unsigned char near *)&nd004 + 12612))
#define first_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 12882))
#define second_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 12978))
#define third_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13074))
#define fourth_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13170))
#define fifth_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13266))
#define sixth_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13362))
#define seventh_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13458))
#define eighth_attribute_table (*(struct attribute_definition near (*)[1])((unsigned char near *)&nd004 + 13554))
#else
struct class_group class_groups[1];
struct attribute_definition first_attribute_table[1];
struct attribute_definition second_attribute_table[1];
struct attribute_definition third_attribute_table[1];
struct attribute_definition fourth_attribute_table[1];
struct attribute_definition fifth_attribute_table[1];
struct attribute_definition sixth_attribute_table[1];
struct attribute_definition seventh_attribute_table[1];
struct attribute_definition eighth_attribute_table[1];
#endif

#define current_generation_level \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))

extern int random_below(int limit);
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern int count_class_definitions(int category, int level);
extern int count_class_forms(struct class_definition far *definition,
                             int level);
#endif
extern struct class_object far *allocate_large_record(void);
extern void create_at_head_8(struct class_object far *object, int kind,
                             int first, int second, int third, int fourth);
extern int add_random_rolls(int sides, int count, int addition);
extern void far *allocate_pointer_bundle(void);
extern int initialize_creature_extras();
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void add_class_attribute(struct class_object far *object,
                                struct attribute_definition far *definition,
                                int level);
#endif

struct class_object far *create_class_object(category, subtype, form, level)
int category;
int subtype;
int form;
int level;
{
    struct class_definition far *definitions;
    struct class_definition far *definition;
    struct class_object far *current;
    struct class_object far *root;
    int copies;
    int minimum;
    unsigned char condition;
    register unsigned int index;
    register unsigned int bit;

    level = level < 1 ? current_generation_level / 3 + 1 : level;
    level = level > 30 ? 30 : level;

    if (category < 0)
        category = random_below(22) - 1;

    definitions = class_groups[category].definitions;
    if (subtype < 0) {
        index = count_class_definitions(category, level);
        if (index != 0)
            subtype = random_below(index) - 1;
        else
            return 0;
    }
    definition = definitions + subtype;

    root = current = 0;
    for (copies = (definition->eighth_attributes & 0xc00) >> 10;
         copies >= 0; --copies) {
        current = allocate_large_record();
        if (root == 0) {
            root = current;
            current->back_reference = 0;
            current->next = 0;
            current->previous = 0;
        } else {
            current->next = root->next;
            current->previous = root;
            current->next->previous = current;
            root->next = current;
        }

        current->attribute_flags = definition->attribute_flags & 0xfb;
        current->second_value = 0;
        current->first_value = 0;
        current->category = (unsigned char)category;
        current->subtype = (unsigned char)subtype;
        current->target = 0;
        current->glyph = definition->glyph;

        condition = (definition->eighth_attributes & 0xf000) >> 12;
        if (condition == 10) {
            condition = (unsigned char)(random_below(3) - 1);
            if (random_below(10) < 6)
                current->condition = 0;
            else
                current->condition = 6;
        } else {
            if (condition != 9)
                current->condition = condition;
            else
                current->condition =
                    (unsigned char)(random_below(9) - 1);
        }

        if (definition->forms != 0) {
            if (form < 0) {
                index = count_class_forms(definition, level);
                form = index == 0 ? 0 : random_below(index) - 1;
            }
            create_at_head_8(current, 0x1c, 0, form, 0, 0);
        }

        minimum = 1;
        if ((definition->seventh_attributes & 1) != 0) {
            if (current->category != 0)
                current->level =
                    (unsigned char)(random_below(4) + level - 1);
            else
                current->level = (unsigned char)level;
            current->level = current->level > 30 ? 30 : current->level;

            current->first_derived_value =
                definition->first_derived_value +
                (definition->first_derived_value *
                 (current->level / 10)) / 4;
            current->second_derived_value =
                definition->second_derived_value +
                (definition->second_derived_value *
                 (current->level / 10)) / 4;
            current->statistics->maximum_health =
                add_random_rolls(definition->dice_sides,
                                definition->dice_count +
                                    current->level / 10,
                                definition->dice_addition);
            current->statistics->current_health =
                current->statistics->maximum_health;
            current->statistics->experience = definition->experience;

            if (current->category != 0) {
                minimum = definition->speed - current->level / 10;
                current->statistics->speed_maximum =
                    minimum < 1 ? 1 : (unsigned char)minimum;
            } else {
                current->statistics->experience =
                    definition->experience + current->level * 250;
                if (current->level > 10)
                    create_at_head_8(current, 0x50, 0,
                                     current->level, 0, 0);
                if (current->level > 16)
                    current->state_flags |= 0x40;
                if (current->level > 20)
                    create_at_head_8(current, 0x41, 0,
                                     current->level, 0, 0);
                if (current->level > 25)
                    create_at_head_8(current, 9, 0,
                                     current->level, 0, 0);

                if (current_generation_level < 20)
                    current->statistics->speed_maximum = definition->speed;
                else if (current_generation_level < 50)
                    current->statistics->speed_maximum =
                        (unsigned char)(random_below(3) + 3);
                else if (current_generation_level < 70)
                    current->statistics->speed_maximum =
                        (unsigned char)(random_below(2) + 2);
                else
                    current->statistics->speed_maximum =
                        (unsigned char)random_below(2);
            }

            current->statistics->speed_current =
                current->statistics->speed_maximum;
            current->statistics->level_value =
                definition->level_value + current->level;
            current->statistics->base_value = definition->base_value;
            current->statistics->current[0] =
                definition->first_statistic + current->level / 5;
            current->statistics->current[1] =
                definition->second_statistic + current->level / 5;
            current->statistics->current[2] =
                definition->third_statistic + current->level / 5;
            current->statistics->current[3] =
                definition->fourth_statistic + current->level / 5;
            current->statistics->current[4] =
                definition->fifth_statistic + current->level / 5;
            current->statistics->current[5] =
                definition->sixth_statistic + current->level / 5;
            current->statistics->current[6] =
                definition->seventh_statistic + current->level;
            current->statistics->current[7] =
                definition->eighth_statistic + current->level / 5;
        } else {
            current->level = (unsigned char)(random_below(5) +
                                             definition->minimum_level - 1);
            current->level = current->level > 30 ? 30 : current->level;
            current->first_derived_value = definition->first_derived_value;
            current->second_derived_value = definition->second_derived_value;
            current->statistics->maximum_health =
                add_random_rolls(definition->dice_sides,
                                definition->dice_count,
                                definition->dice_addition);
            current->statistics->current_health =
                current->statistics->maximum_health;
            current->statistics->experience = definition->experience;
            current->statistics->speed_maximum = definition->speed;
            current->statistics->speed_current =
                current->statistics->speed_maximum;
            current->statistics->level_value = definition->level_value;
            current->statistics->base_value = definition->base_value;
            current->statistics->current[0] = definition->first_statistic;
            current->statistics->current[1] = definition->second_statistic;
            current->statistics->current[2] = definition->third_statistic;
            current->statistics->current[3] = definition->fourth_statistic;
            current->statistics->current[4] = definition->fifth_statistic;
            current->statistics->current[5] = definition->sixth_statistic;
            current->statistics->current[6] = definition->seventh_statistic;
            current->statistics->current[7] = definition->eighth_statistic;
        }

        current->statistics->maximum[0] = current->statistics->current[0];
        current->statistics->maximum[1] = current->statistics->current[1];
        current->statistics->maximum[2] = current->statistics->current[2];
        current->statistics->maximum[3] = current->statistics->current[3];
        current->statistics->maximum[4] = current->statistics->current[4];
        current->statistics->maximum[5] = current->statistics->current[5];

        current->statistics->random_maximum =
            (unsigned char)add_random_rolls(4, level, 4);
        current->statistics->random_current =
            current->statistics->random_maximum;

        if ((definition->seventh_attributes & 4) != 0) {
            current->container = allocate_pointer_bundle();
            initialize_creature_extras(current, level);
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->first_attributes & bit) != 0)
                add_class_attribute(current,
                                    first_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->second_attributes & bit) != 0)
                add_class_attribute(current,
                                    second_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->third_attributes & bit) != 0) {
                if (bit == 8)
                    current->state_flags |= 0x40;
                else if (bit == 0x10)
                    current->state_flags |= 0x20;
                else
                    add_class_attribute(current,
                                        third_attribute_table + index,
                                        current->level);
            }
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->fourth_attributes & bit) != 0) {
                if (bit != 0x1000)
                    add_class_attribute(current,
                                        fourth_attribute_table + index,
                                        current->level);
                else
                    current->state_flags |= 8;
            }
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->fifth_attributes & bit) != 0)
                add_class_attribute(current,
                                    fifth_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 16; ++index) {
            if ((definition->sixth_attributes & bit) != 0)
                add_class_attribute(current,
                                    sixth_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }

        bit = 0x800;
        for (index = 11; index < 16; ++index) {
            if (index != 12 &&
                (definition->seventh_attributes & bit) != 0)
                add_class_attribute(current,
                                    seventh_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }

        bit = 1;
        for (index = 0; index < 6; ++index) {
            if ((definition->eighth_attributes & bit) != 0)
                add_class_attribute(current,
                                    eighth_attribute_table + index,
                                    current->level);
            bit <<= 1;
        }
    }
    return root;
}
