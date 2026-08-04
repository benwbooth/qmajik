#include "gstate.h"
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

#ifdef QMAJIK_NATIVE_DATA_C0D
#define actor_category_groups ((struct actor_variant_group far * near *)((unsigned char near *)&nd003 + 16775))
#define generation_templates (*(struct generation_template near (*)[1])((unsigned char near *)&nd003 + 1654))
#else
struct actor_variant_group far *actor_category_groups[1];
struct generation_template generation_templates[1];
#endif

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

void add_actor_record(struct actor_record far *actor, int value_8,
                      int value_16, int value_18, int value_14,
                      int value_10)
{
    struct actor_value_node far *record;

    record = allocate_common_node();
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

int count_actor_definitions(struct actor_definition far *definitions,
                            int level, int maximum)
{
    int count;

    for (count = 0;
         definitions->selection_level <= level && count < maximum;
         ++count)
        ++definitions;
    return count;
}

int count_equipment_choices(struct actor_definition far *definition,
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

int actor_variant_count(int category)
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

int count_record_lists(struct actor_definition far *definition,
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

int choose_record_list(struct actor_definition far *definition,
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

#endif

/* Randomized actor population and leader-chain construction from MAJIK.EXE. */

struct population_record;
struct actor_record;

struct population_actor {
    struct population_actor far *next;
    struct population_actor far *previous;
    unsigned int level;
    unsigned char strength;
    unsigned char definition_type;
    unsigned char definition_class;
    unsigned char row;
    unsigned char column;
    unsigned char definition_index;
    unsigned int flags;
    unsigned char variant;
    unsigned char category;
    struct population_record far *records;
};

struct population_definition {
    char unused_00[0x1f];
    unsigned int flags;
};

struct population_group {
    unsigned char marker;
    char unused_01[4];
    struct population_definition far *definitions;
    int definition_count;
};

struct population_record {
    char bytes[1];
};

#ifdef QMAJIK_NATIVE_DATA_C0D
#define population_groups ((struct population_group far * near *)((unsigned char near *)&nd003 + 16775))
#else
struct population_group far *population_groups[1];
#endif
#define current_generation_level \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))

extern int actor_variant_count(int category);
extern struct actor_record far *create_generated_actor(
    int category, int variant, int definition_index, int level,
    int equipment_index, int list_index);

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

int populate_generated_actors(int level)
{
    int attempts;
    int variant;
    int followers_remaining;
    int threshold;
    struct population_actor far *current;
    struct population_actor far *leader;
    struct population_definition far *definition;
    struct population_group far *group;
    unsigned long record;
    register int category;
    register int value;

    leader = 0;
    followers_remaining = 0;

    if (current_generation_level < 5)
        threshold = 15;
    else if (current_generation_level < 15)
        threshold = 30;
    else if (current_generation_level < 30)
        threshold = 50;
    else
        threshold = 75;

    for (attempts = 0; attempts < level * 8 + 10; ++attempts) {
        if (attempts > 40)
            return 0;

        if (random_below(100) < threshold) {
            if (random_below(100) < 75)
                category = 1;
            else if (random_below(100) < 51)
                category = 2;
            else
                category = 3;
        } else {
            value = random_below(6) + 2;
            if (value == 3)
                category = 1;
            else
                category = value;
        }

        variant = random_below(actor_variant_count(category)) - 1;
        if (current_generation_level < 6 &&
            random_below(50) < 3) {
            category = 4;
            variant = 13;
        } else if (current_generation_level < 6 &&
                   random_below(50) < 3) {
            category = 1;
            variant = 18;
        }

        current = create_generated_actor(
            category, variant, -1,
            random_below(8) + (level * 3) / 5 - 4,
            -1, -1);

        if (current == 0) {
            --attempts;
            goto next_attempt;
        }

        if (leader == 0)
            goto first_actor;

        group = population_groups[current->category] + current->variant;
        definition = group->definitions + current->definition_index;
        if (current->definition_type >= leader->definition_type)
            goto place_actor;
        if ((definition->flags & 0x8000) != 0)
            goto place_actor;
        if (category == 8)
            goto place_actor;

        --followers_remaining;
        current->row = leader->row;
        current->column = leader->column;
        current->previous = leader;
        current->next = leader->next;
        current->flags |= 0x10;
        if (current->next != 0)
            current->next->previous = current;
        leader->next = current;
        if (followers_remaining != 0)
            goto check_leader;
        leader = 0;
        goto next_attempt;

first_actor:
        if (random_below(100) < current_generation_level) {
            if (random_below(20) < 11)
                value = 0xfa;
            else
                value = 0xdb;
            record = create_word_record(0x55, 0, value, 0x413, 0);
            insert_node_after(current->records, record);
        }

place_actor:
        place_map_object(0, 0, current);

check_leader:
        if (leader == 0) {
            group = population_groups[current->category] + current->variant;
            definition = group->definitions + current->definition_index;
            if ((definition->flags & 0x8000) != 0) {
                followers_remaining = random_below(4) + level / 5 - 1;
                if (followers_remaining != 0)
                    leader = current;
            }
        }

next_attempt:
        ;
    }
    return 0;
}
/* Random record placement loop recovered from MAJIK.EXE. */

extern int random_below(int limit);
extern int actor_variant_count(int kind);
int create_random_records(int class_value, int count, int row, int column)
{
    int value;
    void far *record;
    register int kind;
    register int index;

    if (count > 8)
        count = 1;

    for (index = 0; index < count; index++) {
        do {
            kind = random_below(8) - 1;
        } while (kind > 4 && kind != 7);

        value = random_below(actor_variant_count(kind)) - 1;
        record = create_generated_actor(kind, value, -1, class_value, -1, -1);
        if (record == 0)
            index--;
        else
            place_map_object(row, column, record);
    }
    return 0;
}

#endif

/* Generated-actor construction recovered from MAJIK.EXE. */



struct generation_definition {
    char unused_00[2];
    unsigned char generation_level;
    char unused_03[8];
    int generated_first_value;
    int generated_second_value;
    char unused_0f[18];
};


struct item_definition {
    int kind;
    char unused_02[6];
    int scale_second;
    int scale_first;
    int scale_third;
    char unused_0e[2];
};


struct actor_effect {
    char unused_00[0x12];
    unsigned int value;
};

struct generation_record {
    struct generation_record far *next;
    struct generation_record far *previous;
    char unused_08[4];
    unsigned int flags;
};

extern unsigned char type_data_tail;
#define generation_definitions \
    ((struct generation_definition far *)(&type_data_tail - 4257U))
#ifdef QMAJIK_NATIVE_DATA_C0D
#define generation_item_definitions (*(struct item_definition near (*)[1])((unsigned char near *)&nd003 + 10))
#else
struct item_definition generation_item_definitions[1];
#endif

extern int actor_variant_count(int category);
extern int count_actor_definitions(struct actor_definition far *definitions,
                                   int level, int count);
extern int count_equipment_choices(struct actor_definition far *definition,
                                   int level);
extern int count_record_lists(struct actor_definition far *definition,
                              int level);
extern int choose_record_list(struct actor_definition far *definition,
                              int choice);
extern void add_actor_record(struct actor_record far *actor, int kind,
                             int second, int value, int fourth,
                             int fifth);
extern int attach_generation_record(struct generation_record far * far *records,
                                    struct generation_record far *record,
                                    unsigned int mode);

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

struct actor_record far *create_generated_actor(
    int category, int variant, int definition_index, int level,
    int equipment_index, int list_index)
{
    struct actor_definition far *definition;
    struct actor_definition far *definitions;
    struct actor_record far *current;
    struct actor_record far *root;
    struct item_definition far *item;
    struct generation_template far *entry;
    struct actor_effect far *effect;
    struct actor_variant_group far *group;
    unsigned int far *choice;
    unsigned int far *list;
    int flagged;
    int parameter;
    register int value;
    register int actor_level;

    actor_level = level;
    actor_level = actor_level > 30 ? 30 : actor_level;
    actor_level = actor_level < 1 ? 1 : actor_level;

    group = actor_category_groups[category];
    if (variant == -1)
        variant = random_below(actor_variant_count(category)) - 1;

    definitions = group[variant].definitions;
    if (definition_index < 0) {
        parameter = group[variant].definition_count;
        value = count_actor_definitions(definitions, actor_level,
                                        parameter);
        if (value < 1)
            return 0;
        definition_index = random_below(value) - 1;
    }

    definition = definitions + definition_index;
    root = 0;

    while (definition != 0) {
        current = allocate_record_24();
        if (root == 0) {
            root = current;
        } else {
            root->flags |= 1;
            current->previous = root;
            current->next = root->next;
            if (current->next != 0) {
                current->flags |= 1;
                current->next->previous = current;
            }
            root->next = current;
        }

        current->level = actor_level;
        current->definition_type = definition->definition_type;
        current->definition_class = definition->definition_class;
        current->definition_index = (unsigned char)definition_index;
        current->category = (unsigned char)category;
        current->variant = (unsigned char)variant;

        if ((definition->primary_flags & 0x200) != 0) {
            flagged = add_random_rolls(definition->scale_third,
                                       definition->scale_first,
                                       definition->scale_second);
            add_actor_record(current, 0x40a, 0, flagged, 0x40a, 0);
        }

        if (equipment_index < 0) {
            value = count_equipment_choices(definition, actor_level);
            equipment_index = value != 0
                ? (random_below(value) - 1) * 2
                : 0;
        }

        if (definition->definition_class != 0)
            current->strength = definition->definition_class / 10 + 2;
        else
            current->strength = 10;
        current->strength += random_below(current->level);

        if (definition->equipment_choices != 0) {
            choice = definition->equipment_choices;
            choice = choice + equipment_index;
            item = generation_item_definitions + *choice;
            current->strength += add_random_rolls(item->scale_third,
                                                  item->scale_second,
                                                  item->scale_first);
            add_actor_record(current, 4, 0, item->kind, 0, 0);
        }

        if ((definition->primary_flags & 0x800) != 0) {
            flagged = add_random_rolls(0,
                                       definition->primary_flags & 0xff,
                                       4);
            add_actor_record(current, 10, 0, flagged, 0, 0);
        }

        if ((definition->primary_flags & 0x400) == 0)
            current->flags |= 8;

        if (category < 4 || category > 6) {
            if ((definition->primary_flags & 0x200) != 0 &&
                random_below(20) < 14) {
                current->flags |= 0x200;
                if (actor_level < 3)
                    value = 0;
                else
                    value = random_below(actor_level / 4);
                add_actor_record(current, 0x9b, 0, value, 0x40a, 0);
                if (random_below(20) < 11)
                    break;
            }

            if ((definition->secondary_flags & 0x400) != 0 &&
                random_below(20) < 14) {
                current->flags |= 0x100;
                if (actor_level < 3)
                    value = 0;
                else
                    value = (random_below(3) + actor_level / 3) * 2;
                add_actor_record(current, 0x99, 0, value, 0x408, 0);

                if (actor_level < 3)
                    value = 0;
                else
                    value = random_below(actor_level / 3);
                add_actor_record(current, 0x9a, 0, value, 0x409, 0);
                if (random_below(20) < 11)
                    break;
            }

            if (list_index < 0) {
                value = count_record_lists(definition, actor_level);
                if (value == 0)
                    break;
                value = random_below(value);
                list_index = choose_record_list(definition, value);
            }

            list = definition->record_lists;
            list = list + list_index;
            while (*list != 0) {
                entry = generation_templates + *list;
                while (entry != 0) {
                    flagged = entry->kind & 0x8000;
                    effect = (struct actor_effect far *)create_word_record(
                        entry->kind,
                        flagged ? generation_definitions[
                            entry->kind & 0x7fff].generated_first_value : 0,
                        flagged ? actor_level : entry->third_value,
                        entry->fourth_value,
                        entry->next_value);
                    if (entry->continuation != 0) {
                        attach_generation_record(
                            (struct generation_record far * far *)&current->records,
                            (struct generation_record far *)effect, 1);
                        entry = generation_templates + entry->continuation;
                    } else {
                        attach_generation_record(
                            (struct generation_record far * far *)&current->records,
                            (struct generation_record far *)effect, 0);
                        entry = 0;
                    }
                }
                ++list;
            }
        }

        definition = 0;
    }

    if ((current->flags & 0x200) != 0) {
        if (find_record_by_key_8(current->records, 0x80) == 0)
            goto finished;
        effect = find_record_by_key_8(current->records, 0x9b);
    } else {
        if ((current->flags & 0x100) == 0)
            goto finished;
        if (find_record_by_key_8(current->records, 0x80) == 0)
            goto finished;
        effect = find_record_by_key_8(current->records, 0x99);
        if (effect != 0)
            effect->value *= -1;
        effect = find_record_by_key_8(current->records, 0x9a);
    }
    if (effect != 0)
        effect->value *= -1;

finished:
    return root;
}

#endif

struct generated_actor {
    struct generated_actor far *next;
    struct generated_actor far *previous;
    char unused_08[3];
    unsigned char level;
    char unused_0c;
    unsigned char row;
    unsigned char column;
    unsigned char class_index;
    unsigned int flags;
    unsigned char subtype;
    unsigned char category;
    void far *records;
};

extern int divine_spells[];
extern int arcane_spells[];
#define generation_list_one ((int far *)divine_spells)
#define generation_list_two ((int far *)arcane_spells)

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

int attach_generation_record(struct generation_record far * far *head,
                             struct generation_record far *record,
                             unsigned int flags)
{
    struct generation_record far *cursor;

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

struct item_variant {
    char bytes[11];
};

struct chained_record {
    struct chained_record far *next;
    char unused_04[11];
    unsigned char category;
    unsigned int flags;
    unsigned char variant;
    unsigned char group;
};

#ifdef QMAJIK_NATIVE_DATA_C0D
#define variant_groups ((struct item_variant far * near *)((unsigned char near *)&nd003 + 16775))
#define first_chain_variant (*(struct item_variant near *)((unsigned char near *)&nd003 + 15917))
#define following_chain_variant (*(struct item_variant near *)((unsigned char near *)&nd003 + 16720))
#else
struct item_variant far *variant_groups[1];
struct item_variant first_chain_variant;
struct item_variant following_chain_variant;
#endif

#ifdef QMAJIK_NATIVE_DATA_C0D
#define chain_complete_message_one ((char far *)((char near *)&nd003 + 20985))
#define chain_complete_message_two ((char far *)((char near *)&nd003 + 21018))
#define chain_complete_message_three ((char far *)((char near *)&nd003 + 21038))
#else
char chain_complete_message_one[] = "you have collected all the gems!";
char chain_complete_message_two[] = "you are a winner!!!";
char chain_complete_message_three[] = "please retire this character";
#endif

#ifndef QMAJIK_PARTYALL_TAIL_ONLY

int inspect_thirteen_link_chain(int unused_1, int unused_2,
                                struct chained_record far *record)
{
    struct chained_record far *cursor;
    register int count;

    count = 0;
    if (variant_groups[record->group] + record->variant !=
            &first_chain_variant ||
        record->category != 7)
        goto invalid_chain;

    if ((record->flags & 1) != 0)
        cursor = record->next;
    else
        goto clear_cursor;
    goto test_cursor;

scan_cursor:
    if (variant_groups[cursor->group] + cursor->variant !=
            &following_chain_variant ||
        cursor->category != 7)
        goto invalid_chain;

    count++;
    if (count != 13)
        goto advance_cursor;
    write_message_line(chain_complete_message_one);
    write_message_line(chain_complete_message_two);
    write_message_line(chain_complete_message_three);

invalid_chain:
    return 0;

advance_cursor:
    if ((cursor->flags & 1) == 0)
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

struct generated_actor far *generate_layered_party(unsigned int flags,
                                                    int levels)
{
    struct generated_actor far *root;
    struct generated_actor far *current;
    unsigned long record;
    register int index;
    register int level;

    root = create_generated_actor(1, 11, 0, 1, -1, -1);
    root->flags |= 1;
    root->flags |= flags << 6;
    record = create_word_record(0x94, 0,
                                (flags & 1) != 0 ? 7 : 8,
                                0, 0);
    attach_generation_record(&root->records, record, 0);

    for (level = 8; level > 0; --level) {
        current = create_generated_actor(1, 11, 3, 1, -1, -1);
        record = create_word_record(0x94, 0, level - 1, 0, 0);
        attach_generation_record(&current->records, record, 0);

        current->next = root->next;
        root->next = current;
        if (current->next != 0) {
            current->flags |= 1;
            current->next->previous = current;
        }
    }

    current = root->next;
    if (levels > 7)
        levels = 7;

    for (level = 0; level < levels; ++level) {
        if ((flags & 1) != 0) {
            index = 0;
            while ((unsigned int)generation_definitions[
                       generation_list_one[index]].generation_level !=
                   (unsigned int)level + 1)
                ++index;

            goto check_one_definition;
one_definition:
                if (random_below(100) > 50) {
                    record = create_word_record(
                        generation_list_one[index] | 0x8000,
                        generation_definitions[
                            generation_list_one[index]].generated_first_value,
                        levels, 0x464,
                        generation_definitions[
                            generation_list_one[index]].generated_second_value);
                    attach_generation_record(
                        (struct generation_record far * far *)&current->records,
                        (struct generation_record far *)record, 0);
                }
                ++index;
                if (generation_list_one[index] == 0xff)
                    goto one_done;
check_one_definition:
            if ((unsigned int)generation_definitions[
                    generation_list_one[index]].generation_level ==
                (unsigned int)level + 1)
                goto one_definition;
one_done:
            ;
        }

        if ((flags & 2) != 0) {
            index = 0;
            while ((unsigned int)generation_definitions[
                       generation_list_two[index]].generation_level !=
                   (unsigned int)level + 1)
                ++index;

            goto check_two_definition;
two_definition:
                if (random_below(100) > 50) {
                    record = create_word_record(
                        generation_list_two[index] | 0x8000,
                        generation_definitions[
                            generation_list_two[index]].generated_first_value,
                        levels, 0x464,
                        generation_definitions[
                            generation_list_two[index]].generated_second_value);
                    attach_generation_record(
                        (struct generation_record far * far *)&current->records,
                        (struct generation_record far *)record, 0);
                }
                ++index;
                if (generation_list_two[index] == 0xff)
                    goto two_done;
check_two_definition:
            if ((unsigned int)generation_definitions[
                    generation_list_two[index]].generation_level ==
                (unsigned int)level + 1)
                goto two_definition;
two_done:
            ;
        }
        current = current->next;
    }
    return root;
}

#endif


#undef generation_list_two
#undef generation_list_one
#undef generation_definitions
#undef current_generation_level
