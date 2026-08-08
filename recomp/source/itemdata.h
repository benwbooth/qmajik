#ifndef QMAJIK_ITEM_CATALOG_DATA_H
#define QMAJIK_ITEM_CATALOG_DATA_H

#include "itemgen.h"
#include "itmnamed.h"

enum qmajik_item_catalog_size {
    QMAJIK_ENCHANTMENT_DEFINITION_COUNT = 21,
    QMAJIK_PROPERTY_TEMPLATE_COUNT = 444,
    QMAJIK_ITEM_CLASS_COUNT = 10,
    QMAJIK_TERRAIN_VARIANT_COUNT = 7
};

typedef struct qmajik_item_catalog {
    qmajik_enchantment_definition enchantment_definitions[
        QMAJIK_ENCHANTMENT_DEFINITION_COUNT];
    unsigned int edged_weapon_enchantment_choices[13];
    unsigned int axe_enchantment_choices[25];
    unsigned int general_enchantment_choices[13];
    unsigned int sword_enchantment_choices[26];
    unsigned int fixture_enchantment_choices[35];
    unsigned int weapon_property_choices[70];
    unsigned int thors_hammer_property_choices[4];
    unsigned int thors_hammer_enchantment_choices[3];
    unsigned int carpet_property_choices[3];
    unsigned int orb_property_choices[11];
    unsigned int key_property_choices[2];
    unsigned int clock_property_choices[5];
    unsigned int light_source_property_choices[3];
    unsigned int magic_focus_property_choices[67];
    unsigned int divine_artifact_property_choices[7];
    unsigned int written_magic_property_choices[35];
    unsigned int inscribed_item_property_choices[3];
    unsigned int door_and_stair_property_choices[27];
    unsigned int container_property_choices[20];
    unsigned int trap_property_choices[30];
    unsigned int food_property_choices[20];
    unsigned int consumable_property_choices[61];
    unsigned int jewellery_property_choices[75];
    unsigned int cloak_property_choices[19];
    unsigned int boot_property_choices[25];
    unsigned int headwear_property_choices[31];
    unsigned int armour_property_choices[21];
    qmajik_generation_template property_templates[
        QMAJIK_PROPERTY_TEMPLATE_COUNT];
    qmajik_item_variant sword_variants[8];
    qmajik_item_variant knife_variants[7];
    qmajik_item_variant axe_variants[5];
    qmajik_item_variant poleaxe_variants[2];
    qmajik_item_variant polearm_variants[2];
    qmajik_item_variant hammer_variants[4];
    qmajik_item_variant mace_variants[5];
    qmajik_item_variant stave_variants[1];
    qmajik_item_variant missile_variants[5];
    qmajik_item_variant boot_variants[7];
    qmajik_item_variant glove_variants[6];
    qmajik_item_variant helm_variants[7];
    qmajik_item_variant shield_variants[6];
    qmajik_item_variant armour_variants[7];
    qmajik_item_variant overcoat_variants[6];
    qmajik_item_variant girdle_variants[3];
    qmajik_item_variant eyewear_variants[2];
    qmajik_item_variant ring_variants[4];
    qmajik_item_variant bracelet_variants[4];
    qmajik_item_variant necklace_variants[6];
    qmajik_item_variant amulet_variants[3];
    qmajik_item_variant brooch_variants[4];
    qmajik_item_variant feather_variants[7];
    qmajik_item_variant earring_variants[3];
    qmajik_item_variant scroll_variants[4];
    qmajik_item_variant door_variants[4];
    qmajik_item_variant upstairs_variants[4];
    qmajik_item_variant downstairs_variants[4];
    qmajik_item_variant book_variants[6];
    qmajik_item_variant rune_variants[4];
    qmajik_item_variant tablet_variants[5];
    qmajik_item_variant potion_variants[9];
    qmajik_item_variant bottle_variants[6];
    qmajik_item_variant food_variants[12];
    qmajik_item_variant pill_variants[5];
    qmajik_item_variant corpse_variants[8];
    qmajik_item_variant cover_variants[6];
    qmajik_item_variant light_variants[4];
    qmajik_item_variant stone_variants[9];
    qmajik_item_variant gem_variants[11];
    qmajik_item_variant coin_variants[10];
    qmajik_item_variant chest_variants[6];
    qmajik_item_variant trap_variants[2];
    qmajik_item_variant debris_variants[10];
    qmajik_item_variant rod_variants[2];
    qmajik_item_variant wand_variants[1];
    qmajik_item_variant staff_variants[1];
    qmajik_item_variant fountain_variants[6];
    qmajik_item_variant throne_variants[4];
    qmajik_item_variant fungus_variants[5];
    qmajik_item_variant plant_variants[6];
    qmajik_item_variant orb_variants[7];
    qmajik_item_variant tool_variants[6];
    qmajik_item_kind secondary_weapon_kinds[10];
    qmajik_item_kind secondary_armour_kinds[9];
    qmajik_item_kind restricted_magic_kinds[18];
    qmajik_item_kind weapon_kinds[10];
    qmajik_item_kind armour_kinds[9];
    qmajik_item_kind general_item_kinds[32];
    qmajik_item_variant floor_terrain_variants[2];
    qmajik_item_variant wall_terrain_variants[3];
    qmajik_item_variant rubble_terrain_variants[2];
    qmajik_item_kind corpse_kinds[2];
    qmajik_item_kind terrain_and_fixture_kinds[11];
    qmajik_item_kind treasure_kinds[4];
    qmajik_item_kind trap_kinds[2];
    qmajik_item_kind far *class_tables[10];
    char level_1_spells[15];
    char level_2_spells[15];
    char level_3_spells[15];
    char level_4_spells[15];
    char level_5_spells[15];
    char level_6_spells[15];
    char level_7_spells[15];
    char priest_prayerbook[19];
    char mage_grimoire[15];
    union {
        /* The original table is indexed by item kind.  Kinds zero through
           eight are the nine spell-library labels; kinds nine through
           thirty-nine are runtime-allocated item display-name buffers. */
        char far *by_item_kind[40];
        struct {
            char far *spell_page_labels[9];
            char far *item_kind_display_names[31];
        } semantic;
    } name_slots;
} qmajik_item_catalog;

extern qmajik_item_catalog item_catalog;

#endif
