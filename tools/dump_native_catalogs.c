/*
 * Emit the recovered modern-C catalogs as semantic, line-oriented records.
 *
 * This is a development-time oracle for tools/generate_native_catalogs.py.
 * It reads typed fields and follows typed table pointers; it never reads the
 * executable image or reconstructs a DOS byte offset. Strings are hexadecimal
 * so punctuation and historical spelling pass through the record separator
 * without an escaping convention.
 */
#include "itemdata.h"
#include "bestdata.h"
#include "typecat.h"
#include "menudata.h"
#include "crftkind.h"

#include <stdio.h>

extern int divine_spells[];
extern int arcane_spells[];

enum native_catalog_capability {
    CAP_GEM_CHAIN_ANCHOR = 1 << 0,
    CAP_GEM_CHAIN_FOLLOWER = 1 << 1,
    CAP_SCROLL = 1 << 2,
    CAP_POTION = 1 << 3,
    CAP_SPELLBOOK = 1 << 4,
    CAP_COIN = 1 << 5,
    CAP_THRONE = 1 << 6,
    CAP_FOUNTAIN = 1 << 7,
    CAP_DIGGING_TOOL = 1 << 8,
    CAP_DOOR = 1 << 9,
    CAP_LOCK_TOOL = 1 << 10,
    CAP_THROWABLE = 1 << 11,
    CAP_SPECIAL_ACTIVATOR = 1 << 12,
    CAP_UNDRAWN_MAP_FEATURE = 1 << 13
};

static void print_hex_string(char far *text)
{
    unsigned char value;

    if (text == 0)
        return;
    while (*text != 0) {
        value = (unsigned char)*text++;
        printf("%02x", (unsigned int)value);
    }
}

static unsigned int item_capabilities(int item_class, int kind,
                                      qmajik_item_kind far *definition)
{
    unsigned int capabilities;

    capabilities = 0;
    if (definition->variants == item_catalog.scroll_variants)
        capabilities |= CAP_SCROLL;
    if (definition->variants == item_catalog.potion_variants)
        capabilities |= CAP_POTION;
    if (definition->variants == item_catalog.book_variants)
        capabilities |= CAP_SPELLBOOK;
    if (definition->variants == item_catalog.coin_variants)
        capabilities |= CAP_COIN;
    if (definition->variants == item_catalog.throne_variants)
        capabilities |= CAP_THRONE;
    if (definition->variants == item_catalog.fountain_variants)
        capabilities |= CAP_FOUNTAIN;
    if (definition->variants == item_catalog.tool_variants)
        capabilities |= CAP_DIGGING_TOOL | CAP_LOCK_TOOL;
    if (definition->variants == item_catalog.missile_variants)
        capabilities |= CAP_THROWABLE;
    if (item_class == 3 && kind == 3)
        capabilities |= CAP_GEM_CHAIN_ANCHOR;
    if (item_class == 7 && kind == 1)
        capabilities |= CAP_GEM_CHAIN_FOLLOWER;
    if (item_class == 1 && (kind == 20 || kind == 21))
        capabilities |= CAP_SPECIAL_ACTIVATOR;
    if (item_class == 9 && (kind == 4 || kind == 5 || kind == 6))
        capabilities |= CAP_DOOR | CAP_UNDRAWN_MAP_FEATURE;
    if (item_class == 8 && kind == 0)
        capabilities |= CAP_UNDRAWN_MAP_FEATURE;
    return capabilities;
}

static void print_enchantment_choices(unsigned int far *choices)
{
    int cursor;
    int emitted;

    if (choices == 0)
        return;
    cursor = 0;
    emitted = 0;
    while (cursor < 1024) {
        if (choices[cursor] == 0) {
            if (choices[cursor + 1] == 0)
                return;
            ++cursor;
            continue;
        }
        if (emitted != 0)
            putchar(',');
        printf("%u", choices[cursor]);
        emitted = 1;
        ++cursor;
    }
}

static void print_property_groups(unsigned int far *choices)
{
    int cursor;
    int first_in_group;
    int emitted_group;

    if (choices == 0 || choices[0] == 0)
        return;
    cursor = 0;
    first_in_group = 1;
    emitted_group = 0;
    while (cursor < 4096) {
        if (choices[cursor] == 0) {
            if (choices[cursor + 1] == 0)
                return;
            putchar(';');
            first_in_group = 1;
            emitted_group = 1;
            ++cursor;
            continue;
        }
        if (!first_in_group)
            putchar(',');
        printf("%u", choices[cursor]);
        first_in_group = 0;
        emitted_group = 1;
        ++cursor;
    }
    (void)emitted_group;
}

static void dump_items(void)
{
    int item_class;
    int kind;
    int variant;
    int index;
    qmajik_item_kind far *definition;
    qmajik_item_variant far *descriptor;
    qmajik_enchantment_definition far *enchantment;
    qmajik_generation_template far *property;

    for (index = 0; index < QMAJIK_ENCHANTMENT_DEFINITION_COUNT; ++index) {
        enchantment = &item_catalog.enchantment_definitions[index];
        printf("E|%d|%d|%d|%d|%d\n", index, enchantment->magnitude,
               enchantment->dice_count, enchantment->dice_faces,
               enchantment->dice_base);
    }

    for (index = 0; index < QMAJIK_PROPERTY_TEMPLATE_COUNT; ++index) {
        property = &item_catalog.property_templates[index];
        printf("P|%d|%u|%u|%d|%d|%u\n", index, property->kind,
               property->into_handler, property->into_tag,
               property->magnitude, property->chain);
    }

    for (item_class = 0; item_class < QMAJIK_ITEM_CLASS_COUNT; ++item_class) {
        definition = item_catalog.class_tables[item_class];
        for (kind = 0; definition[kind].glyph != 0; ++kind) {
            printf("K|%d|%d|%u|%u|%u|", item_class, kind,
                   (unsigned int)definition[kind].glyph,
                   definition[kind].rank_flags,
                   item_capabilities(item_class, kind, &definition[kind]));
            print_hex_string(definition[kind].name);
            putchar('\n');

            for (variant = 0;
                 variant < (int)definition[kind].rank_flags;
                 ++variant) {
                descriptor = &definition[kind].variants[variant];
                printf("V|%d|%d|%d|", item_class, kind, variant);
                print_hex_string(descriptor->name);
                printf("|%d|%d|%d|%d|%d|%d|%d|%u|%u|%u|%u|%u|",
                       descriptor->primary_dice_count,
                       descriptor->primary_dice_faces,
                       descriptor->primary_dice_base,
                       descriptor->secondary_dice_count,
                       descriptor->secondary_dice_faces,
                       descriptor->secondary_dice_base,
                       descriptor->base_value,
                       (unsigned int)descriptor->rank,
                       (unsigned int)descriptor->grade,
                       (unsigned int)descriptor->appearance,
                       descriptor->categories, descriptor->flags);
                print_enchantment_choices(descriptor->enchantments);
                putchar('|');
                print_property_groups(descriptor->properties);
                putchar('\n');
            }
        }
    }

    for (index = 0; index < 40; ++index) {
        printf("N|%d|", index);
        print_hex_string(item_catalog.name_slots.by_item_kind[index]);
        putchar('\n');
    }
}

static void print_number_list(char *record_kind, int near *values, int end_value)
{
    int index;

    printf("%s|", record_kind);
    for (index = 0; values[index] != end_value; ++index) {
        if (index != 0)
            putchar(',');
        printf("%d", values[index]);
    }
    putchar('\n');
}

static void dump_actions(void)
{
    int index;
    qmajik_action_definition far *action;

    for (index = 0; index < QMAJIK_ACTION_DEFINITION_COUNT; ++index) {
        action = &type_catalog.action_definitions[index];
        printf("A|%d|", index);
        print_hex_string(action->name);
        putchar('|');
        print_hex_string(action->gone_text);
        printf("|%u|%u|%u|%u|%d|%u|%d|%d|%d|%u|%d|%u|%d|%d|%d\n",
               (unsigned int)action->requirements.action_cost,
               (unsigned int)action->requirements.mana_cost,
               (unsigned int)action->requirements.spell_level,
               action->strength, action->handler,
               (unsigned int)action->glyph, action->on_creature_handler,
               action->on_lying_handler, action->always_handler,
               (unsigned int)action->amount_divisor, action->effect_kind,
               action->flags, action->applicability.clear_mask,
               action->expiry.duration_scale, action->created_record_handler);
    }
    print_number_list("DIV", divine_spells, 255);
    print_number_list("ARC", arcane_spells, 255);
    printf("CRAFT|");
    for (index = 0; index < QMAJIK_CRAFT_KIND_COUNT; ++index) {
        if (index != 0)
            putchar(',');
        printf("%d", craft_kind_types[index]);
    }
    putchar('\n');
}

static void dump_bestiary(void)
{
    int index;
    int cursor;
    int table;
    qmajik_actor_template far *actor;
    qmajik_actor_grant far *grant_tables[8];
    int grant_counts[8];

    for (index = 0; index < 36; ++index) {
        printf("BN|%d|%u|", index,
               (unsigned int)bestiary_data.name_entries[index].rank);
        print_hex_string(bestiary_data.name_entries[index].name);
        putchar('\n');
    }

    for (index = 0; index < 247; ++index) {
        actor = &bestiary_data.actor_templates[index];
        printf("BT|%d|", index);
        print_hex_string(actor->name);
        putchar('|');
        if (actor->form_name_indices != 0) {
            for (cursor = 0; cursor < 38 && actor->form_name_indices[cursor] != 0;
                 ++cursor) {
                if (cursor != 0)
                    putchar(',');
                printf("%u", actor->form_name_indices[cursor]);
            }
        }
        printf("|%d|%d|%d|%lu|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%d|%d|%d|%d|%d|%d|%u|%u\n",
               actor->hit_dice.count, actor->hit_dice.faces,
               actor->hit_dice.base,
               (unsigned long)(uint32_t)actor->hit_dice.experience,
               (unsigned int)actor->attributes.glyph,
               (unsigned int)actor->attributes.armour,
               (unsigned int)actor->attributes.shield,
               (unsigned int)actor->attributes.base_level,
               (unsigned int)actor->attributes.pace,
               (unsigned int)actor->attributes.strength,
               (unsigned int)actor->attributes.intelligence,
               (unsigned int)actor->attributes.agility,
               (unsigned int)actor->attributes.wisdom,
               (unsigned int)actor->attributes.constitution,
               (unsigned int)actor->attributes.charisma,
               (unsigned int)actor->attributes.to_hit,
               (unsigned int)actor->attributes.damage,
               (unsigned int)actor->attributes.armour_base,
               (unsigned int)actor->attributes.stealth_base,
               (unsigned int)actor->attributes.modes,
               actor->grant_masks.first_table,
               actor->grant_masks.second_table,
               actor->grant_masks.third_table,
               actor->grant_masks.fourth_table,
               actor->grant_masks.fifth_table,
               actor->grant_masks.sixth_table,
               (unsigned int)actor->traits, (unsigned int)actor->flags);
    }

    for (index = 0; index < QMAJIK_CREATURE_KIND_TABLE_ENTRIES; ++index) {
        printf("BS|%d|", index);
        print_hex_string(bestiary_data.species[index].name);
        printf("|%d|%ld|%d\n", bestiary_data.species[index].metadata,
               (long)(bestiary_data.species[index].variants -
                      bestiary_data.actor_templates),
               bestiary_data.species[index].variant_count);
    }

    grant_tables[0] = bestiary_data.class_grant_tables.first_attribute_table;
    grant_tables[1] = bestiary_data.class_grant_tables.second_attribute_table;
    grant_tables[2] = bestiary_data.class_grant_tables.third_attribute_table;
    grant_tables[3] = bestiary_data.class_grant_tables.fourth_attribute_table;
    grant_tables[4] = bestiary_data.class_grant_tables.fifth_attribute_table;
    grant_tables[5] = bestiary_data.class_grant_tables.sixth_attribute_table;
    grant_tables[6] = bestiary_data.class_grant_tables.seventh_attribute_table;
    grant_tables[7] = bestiary_data.class_grant_tables.eighth_flag_table;
    for (table = 0; table < 8; ++table)
        grant_counts[table] = table == 7
            ? QMAJIK_CLASS_FLAG_GRANT_ENTRIES
            : QMAJIK_CLASS_GRANT_TABLE_ENTRIES;
    for (table = 0; table < 8; ++table) {
        for (index = 0; index < grant_counts[table]; ++index) {
            printf("BG|%d|%d|%u|%d|%d\n", table, index,
                   grant_tables[table][index].kind,
                   grant_tables[table][index].handler,
                   grant_tables[table][index].tag);
        }
    }

    for (index = 0; index < 9; ++index) {
        printf("BR|%d|", index);
        print_hex_string(bestiary_data.related_choices[index]);
        putchar('\n');
    }
    for (index = 0; index < 22; ++index)
        printf("BX|%d|%lu\n", index,
               (unsigned long)bestiary_data.experience_requirements[index]);
    for (index = 0; index < 7; ++index) {
        printf("BD|%d|", index);
        print_hex_string(bestiary_data.death_phrases[index]);
        putchar('\n');
    }
    for (index = 0; index < 11; ++index)
        printf("BE|%d|%d\n", index,
               bestiary_data.work_area.related_kinds[index]);
}

static void dump_menu(void)
{
    int index;

    for (index = 0; index < QMAJIK_MENU_BUFFER_CAPACITY; ++index) {
        printf("ML|%d|", index);
        print_hex_string(menu_display_data.label_templates[index]);
        putchar('\n');
    }
    for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
        printf("MC|%d|%d|", index,
               menu_display_data.equipment_slot_enabled[index] != 0);
        print_hex_string(menu_display_data.equipment_slot_captions[index]);
        putchar('\n');
    }
    for (index = 0; index < QMAJIK_HANDSLOT_ROUTE_CAPACITY; ++index)
        printf("MR|%d|%d|%d\n", index,
               menu_display_data.equipment_slot_routes[index].slot,
               menu_display_data.equipment_slot_routes[index].fallback);
}

#undef int
int main(void)
{
    dump_items();
    dump_actions();
    dump_bestiary();
    dump_menu();
    return 0;
}
