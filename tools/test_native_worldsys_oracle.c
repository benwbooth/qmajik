#include "actors.h"
#include "itemdata.h"

extern int clear_bytes(char *where, int count);
extern int randomize_text(char *text);
extern int count_entries_within_rank(qmajik_item_variant *descriptors,
                                     int level, int maximum);
extern int count_paired_entries(qmajik_item_variant *descriptor,
                                int generation_level);
extern int count_table_entries(int item_class);
extern int count_groups_within_rank(qmajik_item_variant *descriptor,
                                    int maximum_level);
extern int position_of_group(qmajik_item_variant *descriptor,
                             int wanted_group);
extern int attach_generation_record(qmajik_pool_record **head,
                                    qmajik_pool_record *record,
                                    unsigned int flags);
extern int check_gem_win_condition(qmajik_actor *unused_actor,
                                   qmajik_item *item);

static int random_values[] = {1, 2, 58};
static int random_index;
static char *written_messages[3];
static int written_message_count;

int random_below(int upper)
{
    int value = random_values[random_index++];
    return value <= upper ? value : upper;
}

int write_message_line(char *text)
{
    if (written_message_count < 3)
        written_messages[written_message_count] = text;
    ++written_message_count;
    return 0;
}

static int same_text(char *left, char *right)
{
    while (*left != 0 && *left == *right) {
        ++left;
        ++right;
    }
    return *left == *right;
}

qmajik_host_int main(void)
{
    char cleared[] = "Majik";
    char randomized[] = "abc";
    qmajik_item_variant variants[4] = {0};
    unsigned int enchantments[] = {4, 0, 8, 0, 12, 0, 0};
    unsigned int properties[] = {1, 0, 2, 3, 0, 4, 0, 0};
    qmajik_item_kind table[4] = {0};
    qmajik_pool_record first = {0};
    qmajik_pool_record second = {0};
    qmajik_pool_record *effect_head = 0;
    qmajik_item anchor = {0};
    qmajik_item followers[13] = {0};
    int index;

    clear_bytes(cleared + 1, 3);
    randomize_text(randomized);
    variants[0].rank = 1;
    variants[1].rank = 3;
    variants[2].rank = 7;
    variants[3].rank = 2;
    variants[0].enchantments = enchantments;
    variants[0].properties = properties;
    item_catalog.property_templates[1].magnitude = 2;
    item_catalog.property_templates[2].magnitude = 5;
    item_catalog.property_templates[4].magnitude = 9;
    table[0].glyph = 'a';
    table[1].glyph = 'b';
    table[2].glyph = 'c';
    item_catalog.class_tables[0] = table;

    if (cleared[0] != 'M' || cleared[1] != 0 || cleared[2] != 0 ||
        cleared[3] != 0 || cleared[4] != 'k')
        return 1;
    if (randomized[0] != 'A' || randomized[1] != 'B' ||
        randomized[2] != 'z' || randomized[3] != 0)
        return 2;
    if (count_entries_within_rank(variants, 4, 4) != 2)
        return 3;
    if (count_paired_entries(variants, 0) != 3)
        return 4;
    if (count_table_entries(0) != 3)
        return 5;
    if (count_groups_within_rank(variants, 6) != 2)
        return 6;
    if (position_of_group(variants, 2) != 2)
        return 7;

    attach_generation_record(&effect_head, &first, 0);
    attach_generation_record(&effect_head, &second, 4);
    if (effect_head != &first || first.next != &second ||
        second.previous != &first || second.flags != 4)
        return 8;

    item_catalog.class_tables[0] = &item_catalog.armour_kinds[3];
    item_catalog.class_tables[1] = &item_catalog.treasure_kinds[1];
    anchor.item_class = 0;
    anchor.kind = 0;
    anchor.variant = 7;
    anchor.flags = QMAJIK_ITEM_CHAINED;
    anchor.next = &followers[0];
    for (index = 0; index < 13; ++index) {
        followers[index].item_class = 1;
        followers[index].kind = 0;
        followers[index].variant = 7;
        if (index < 12) {
            followers[index].flags = QMAJIK_ITEM_CHAINED;
            followers[index].next = &followers[index + 1];
        }
    }
    check_gem_win_condition(0, &anchor);
    if (written_message_count != 3)
        return 9;
    if (!same_text(written_messages[0], "you have collected all the gems!") ||
        !same_text(written_messages[1], "you are a winner!!!") ||
        !same_text(written_messages[2], "please retire this character"))
        return 10;
    return 0;
}
