/* Layered party-record generation recovered from MAJIK.EXE. */

/* Generated-actor construction recovered from MAJIK.EXE. */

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
    void far *records;
};

struct actor_definition {
    char unused_00[2];
    unsigned char generation_level;
    char unused_03;
    int scale_first;
    int scale_second;
    int scale_third;
    char unused_0a;
    int generated_first_value;
    int generated_second_value;
    char unused_0f[4];
    unsigned char definition_class;
    unsigned char definition_type;
    unsigned int far *equipment_choices;
    unsigned int far *record_lists;
    unsigned int secondary_flags;
    unsigned int primary_flags;
};

struct actor_variant_group {
    char unused_00[5];
    struct actor_definition far *definitions;
    int definition_count;
};

struct item_definition {
    int kind;
    char unused_02[6];
    int scale_second;
    int scale_first;
    int scale_third;
    char unused_0e[2];
};

struct generation_template {
    unsigned int kind;
    unsigned int next_value;
    int fourth_value;
    int third_value;
    unsigned int continuation;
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

struct actor_variant_group far *actor_category_groups[1];
extern struct actor_definition far generation_definitions[];
struct item_definition item_definitions[1];
struct generation_template generation_templates[1];

extern int count_table_entries(int category);
extern int count_entries_within_rank(struct actor_definition far *definitions,
                                   int level, int count);
extern int count_paired_entries(struct actor_definition far *definition,
                                   int level);
extern int count_groups_within_rank(struct actor_definition far *definition,
                              int level);
extern int position_of_group(struct actor_definition far *definition,
                              int choice);
extern int actor_random(int limit);
extern int scaled_actor_value(int third, int first, int second);
extern struct actor_record far *allocate_actor_record(void);
extern void attach_item_effect(struct actor_record far *actor, int kind,
                             int second, int value, int fourth,
                             int fifth);
extern struct actor_effect far *find_actor_record(void far *records,
                                                  int kind);
extern unsigned long create_generation_record(
    int kind, int first_value, int second_value,
    int third_value, int fourth_value);
extern int attach_generation_record(struct generation_record far * far *records,
                                    struct generation_record far *record,
                                    unsigned int mode);

struct actor_record far *manufacture_item(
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
        variant = actor_random(count_table_entries(category)) - 1;

    definitions = group[variant].definitions;
    if (definition_index < 0) {
        parameter = group[variant].definition_count;
        value = count_entries_within_rank(definitions, actor_level,
                                        parameter);
        if (value < 1)
            return 0;
        definition_index = actor_random(value) - 1;
    }

    definition = definitions + definition_index;
    root = 0;

    while (definition != 0) {
        current = allocate_actor_record();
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
            flagged = scaled_actor_value(definition->scale_third,
                                         definition->scale_first,
                                         definition->scale_second);
            attach_item_effect(current, 0x40a, 0, flagged, 0x40a, 0);
        }

        if (equipment_index < 0) {
            value = count_paired_entries(definition, actor_level);
            equipment_index = value != 0
                ? (actor_random(value) - 1) * 2
                : 0;
        }

        if (definition->definition_class != 0)
            current->strength = definition->definition_class / 10 + 2;
        else
            current->strength = 10;
        current->strength += actor_random(current->level);

        if (definition->equipment_choices != 0) {
            choice = definition->equipment_choices;
            choice = choice + equipment_index;
            item = item_definitions + *choice;
            current->strength += scaled_actor_value(item->scale_third,
                                                    item->scale_second,
                                                    item->scale_first);
            attach_item_effect(current, 4, 0, item->kind, 0, 0);
        }

        if ((definition->primary_flags & 0x800) != 0) {
            flagged = scaled_actor_value(0,
                                         definition->primary_flags & 0xff,
                                         4);
            attach_item_effect(current, 10, 0, flagged, 0, 0);
        }

        if ((definition->primary_flags & 0x400) == 0)
            current->flags |= 8;

        if (category < 4 || category > 6) {
            if ((definition->primary_flags & 0x200) != 0 &&
                actor_random(20) < 14) {
                current->flags |= 0x200;
                if (actor_level < 3)
                    value = 0;
                else
                    value = actor_random(actor_level / 4);
                attach_item_effect(current, 0x9b, 0, value, 0x40a, 0);
                if (actor_random(20) < 11)
                    break;
            }

            if ((definition->secondary_flags & 0x400) != 0 &&
                actor_random(20) < 14) {
                current->flags |= 0x100;
                if (actor_level < 3)
                    value = 0;
                else
                    value = (actor_random(3) + actor_level / 3) * 2;
                attach_item_effect(current, 0x99, 0, value, 0x408, 0);

                if (actor_level < 3)
                    value = 0;
                else
                    value = actor_random(actor_level / 3);
                attach_item_effect(current, 0x9a, 0, value, 0x409, 0);
                if (actor_random(20) < 11)
                    break;
            }

            if (list_index < 0) {
                value = count_groups_within_rank(definition, actor_level);
                if (value == 0)
                    break;
                value = actor_random(value);
                list_index = position_of_group(definition, value);
            }

            list = definition->record_lists;
            list = list + list_index;
            while (*list != 0) {
                entry = generation_templates + *list;
                while (entry != 0) {
                    flagged = entry->kind & 0x8000;
                    effect = (struct actor_effect far *)create_generation_record(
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
        if (find_actor_record(current->records, 0x80) == 0)
            goto finished;
        effect = find_actor_record(current->records, 0x9b);
    } else {
        if ((current->flags & 0x100) == 0)
            goto finished;
        if (find_actor_record(current->records, 0x80) == 0)
            goto finished;
        effect = find_actor_record(current->records, 0x99);
        if (effect != 0)
            effect->value *= -1;
        effect = find_actor_record(current->records, 0x9a);
    }
    if (effect != 0)
        effect->value *= -1;

finished:
    return root;
}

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

extern int generation_list_one[];
extern int generation_list_two[];
extern unsigned long create_generation_record(
    int kind, int first_value, int second_value,
    int third_value, int fourth_value);
extern int generation_random(int limit);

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

struct item_variant far *variant_groups[1];
struct item_variant first_chain_variant;
struct item_variant following_chain_variant;

extern void display_message(char far *message);

char chain_complete_message_one[] = "you have collected all the gems!";
char chain_complete_message_two[] = "you are a winner!!!";
char chain_complete_message_three[] = "please retire this character";

int check_gem_win_condition(int unused_1, int unused_2,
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
    display_message(chain_complete_message_one);
    display_message(chain_complete_message_two);
    display_message(chain_complete_message_three);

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

struct generated_actor far *manufacture_spell_library(unsigned int flags,
                                                    int levels)
{
    struct generated_actor far *root;
    struct generated_actor far *current;
    unsigned long record;
    register int index;
    register int level;

    root = manufacture_item(1, 11, 0, 1, -1, -1);
    root->flags |= 1;
    root->flags |= flags << 6;
    record = create_generation_record(0x94, 0,
                                      (flags & 1) != 0 ? 7 : 8,
                                      0, 0);
    attach_generation_record(&root->records, record, 0);

    for (level = 8; level > 0; --level) {
        current = manufacture_item(1, 11, 3, 1, -1, -1);
        record = create_generation_record(0x94, 0, level - 1, 0, 0);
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
                if (generation_random(100) > 50) {
                    record = create_generation_record(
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
                if (generation_random(100) > 50) {
                    record = create_generation_record(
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
