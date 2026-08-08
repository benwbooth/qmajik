#!/usr/bin/env python3
"""Generate the shared semantic item catalog from the verified i686 oracle.

The generated C is used by both Turbo C and the native host.  Turbo C keeps
the recovered declaration order, sizes, and relocations; native compilers use
the same named fields with naturally sized pointers.  No game code needs to
address a serialized byte offset.
"""
import argparse
import json
import re
from pathlib import Path


CHOICE_LISTS = [
    ("edged_weapon_enchantment_choices", 346),
    ("axe_enchantment_choices", 372),
    ("general_enchantment_choices", 422),
    ("sword_enchantment_choices", 448),
    ("fixture_enchantment_choices", 500),
    ("weapon_property_choices", 570),
    ("thors_hammer_property_choices", 710),
    ("thors_hammer_enchantment_choices", 718),
    ("carpet_property_choices", 724),
    ("orb_property_choices", 730),
    ("key_property_choices", 752),
    ("clock_property_choices", 756),
    ("light_source_property_choices", 766),
    ("magic_focus_property_choices", 772),
    ("divine_artifact_property_choices", 906),
    ("written_magic_property_choices", 920),
    ("inscribed_item_property_choices", 990),
    ("door_and_stair_property_choices", 996),
    ("container_property_choices", 1050),
    ("trap_property_choices", 1090),
    ("food_property_choices", 1150),
    ("consumable_property_choices", 1190),
    ("jewellery_property_choices", 1312),
    ("cloak_property_choices", 1462),
    ("boot_property_choices", 1500),
    ("headwear_property_choices", 1550),
    ("armour_property_choices", 1612),
]


VARIANT_GROUPS = [
    ("sword_variants", 8),
    ("knife_variants", 7),
    ("axe_variants", 5),
    ("poleaxe_variants", 2),
    ("polearm_variants", 2),
    ("hammer_variants", 4),
    ("mace_variants", 5),
    ("stave_variants", 1),
    ("missile_variants", 5),
    ("boot_variants", 7),
    ("glove_variants", 6),
    ("helm_variants", 7),
    ("shield_variants", 6),
    ("armour_variants", 7),
    ("overcoat_variants", 6),
    ("girdle_variants", 3),
    ("eyewear_variants", 2),
    ("ring_variants", 4),
    ("bracelet_variants", 4),
    ("necklace_variants", 6),
    ("amulet_variants", 3),
    ("brooch_variants", 4),
    ("feather_variants", 7),
    ("earring_variants", 3),
    ("scroll_variants", 4),
    ("door_variants", 4),
    ("upstairs_variants", 4),
    ("downstairs_variants", 4),
    ("book_variants", 6),
    ("rune_variants", 4),
    ("tablet_variants", 5),
    ("potion_variants", 9),
    ("bottle_variants", 6),
    ("food_variants", 12),
    ("pill_variants", 5),
    ("corpse_variants", 8),
    ("cover_variants", 6),
    ("light_variants", 4),
    ("stone_variants", 9),
    ("gem_variants", 11),
    ("coin_variants", 10),
    ("chest_variants", 6),
    ("trap_variants", 2),
    ("debris_variants", 10),
    ("rod_variants", 2),
    ("wand_variants", 1),
    ("staff_variants", 1),
    ("fountain_variants", 6),
    ("throne_variants", 4),
    ("fungus_variants", 5),
    ("plant_variants", 6),
    ("orb_variants", 7),
    ("tool_variants", 6),
]


CLASS_FIELDS_IN_STORAGE_ORDER = [
    (5, "secondary_weapon_kinds"),
    (6, "secondary_armour_kinds"),
    (4, "restricted_magic_kinds"),
    (2, "weapon_kinds"),
    (3, "armour_kinds"),
    (1, "general_item_kinds"),
]


FINAL_CLASS_FIELDS = [
    (0, "corpse_kinds"),
    (9, "terrain_and_fixture_kinds"),
    (7, "treasure_kinds"),
    (8, "trap_kinds"),
]


SPELL_LABELS = [
    ("level_1_spells", "level 1 spells"),
    ("level_2_spells", "level 2 spells"),
    ("level_3_spells", "level 3 spells"),
    ("level_4_spells", "level 4 spells"),
    ("level_5_spells", "level 5 spells"),
    ("level_6_spells", "level 6 spells"),
    ("level_7_spells", "level 7 spells"),
    ("priest_prayerbook", " Priest Prayerbook"),
    ("mage_grimoire", " Mage Grimoire"),
]


NAME_FIELD_OVERRIDES = {
    3768: "space_text",
    3844: "positive_bonus_text",
    3847: "level_marker_text",
    3850: "decimal_format_text",
    3853: "comma_text",
    3855: "open_parenthesis_text",
}


NAME_SUFFIX_OVERRIDES = {
    611: "plural_suffix",
    3757: "close_parenthesis",
}


def slug(text):
    value = text.lower().replace("'", "")
    value = re.sub(r"[^a-z0-9]+", "_", value).strip("_")
    if not value:
        value = "empty"
    if value[0].isdigit():
        value = "text_" + value
    return value


def c_string(text):
    return '"' + (text.replace("\\", "\\\\")
                       .replace('"', '\\"')
                       .replace("\n", "\\n")
                       .replace("\r", "\\r")
                       .replace("\t", "\\t")) + '"'


def c_char(value):
    if value == 39:
        return "'\\\''"
    if value == 92:
        return "'\\\\'"
    if 32 <= value <= 126:
        return "'%s'" % chr(value)
    return str(value)


def build_name_records(name_bytes, referenced_offsets):
    records = []
    offset = 172
    used_names = {}
    while offset < len(name_bytes) - 1:
        end = name_bytes.index(0, offset)
        text = bytes(name_bytes[offset:end]).decode("latin-1")
        base_name = NAME_FIELD_OVERRIDES.get(offset, slug(text) + "_text")
        count = used_names.get(base_name, 0) + 1
        used_names[base_name] = count
        field_name = base_name if count == 1 else "%s_%d" % (base_name, count)
        interior = sorted(
            value for value in referenced_offsets if offset < value < end
        )
        if len(interior) > 1:
            raise ValueError("more than one referenced suffix in %r" % text)
        record = {
            "offset": offset,
            "end": end,
            "text": text,
            "field": field_name,
            "interior": interior[0] if interior else None,
        }
        if interior:
            suffix_text = bytes(name_bytes[interior[0]:end]).decode("latin-1")
            record["suffix_field"] = NAME_SUFFIX_OVERRIDES.get(
                interior[0], slug(suffix_text)
            )
            record["prefix_length"] = interior[0] - offset
        records.append(record)
        offset = end + 1
    return records


def name_pointer_map(records):
    result = {}
    for record in records:
        if record["interior"] is None:
            result[record["offset"]] = "item_name_data.%s" % record["field"]
        else:
            result[record["offset"]] = (
                "item_name_data.%s.full_text" % record["field"]
            )
            result[record["interior"]] = (
                "item_name_data.%s.parts.%s" %
                (record["field"], record["suffix_field"])
            )
    return result


def choice_specs():
    result = []
    for index, (name, offset) in enumerate(CHOICE_LISTS):
        next_offset = (CHOICE_LISTS[index + 1][1]
                       if index + 1 < len(CHOICE_LISTS) else 1654)
        if (next_offset - offset) % 2:
            raise ValueError("unaligned choice-list boundary")
        result.append((name, offset, (next_offset - offset) // 2))
    if sum(spec[2] for spec in result) != 654:
        raise ValueError("choice lists do not cover the recovered table")
    return result


def variant_specs():
    result = []
    first = 0
    for name, count in VARIANT_GROUPS:
        result.append((name, first, count))
        first += count
    if first != 281:
        raise ValueError("variant groups do not cover all ordinary variants")
    return result


def emit_name_header(records):
    lines = [
        "#ifndef QMAJIK_ITEM_NAME_DATA_H",
        "#define QMAJIK_ITEM_NAME_DATA_H",
        "",
        "/* A material vulnerability and the weapon material that triggers it. */",
        "typedef struct qmajik_material_reaction_requirement {",
        "    int vulnerable_effect_kind;",
        "    int weapon_material;",
        "} qmajik_material_reaction_requirement;",
        "",
    ]
    for record in records:
        if record["interior"] is None:
            continue
        type_name = "qmajik_%s_parts" % record["field"]
        full_size = record["end"] - record["offset"] + 1
        suffix_size = record["end"] - record["interior"] + 1
        lines.extend([
            "typedef union %s {" % type_name,
            "    char full_text[%d];" % full_size,
            "    struct {",
            "        char leading_text[%d];" % record["prefix_length"],
            "        char %s[%d];" % (record["suffix_field"], suffix_size),
            "    } parts;",
            "} %s;" % type_name,
            "",
        ])
    lines.extend([
        "typedef struct item_name_data_layout {",
        "    qmajik_material_reaction_requirement material_reactions[3];",
        "    char display_name[160];",
    ])
    for record in records:
        size = record["end"] - record["offset"] + 1
        if record["interior"] is None:
            lines.append("    char %s[%d];" % (record["field"], size))
        else:
            lines.append("    qmajik_%s_parts %s;" %
                         (record["field"], record["field"]))
    lines.extend([
        "    char trailing_terminator;",
        "} item_name_data_layout;",
        "",
        "extern item_name_data_layout item_name_data;",
        "",
        "#endif",
        "",
    ])
    return "\n".join(lines)


def emit_name_storage(records):
    lines = [
        "/* Semantic item-name and item-message storage. */",
        '#include "itmnamed.h"',
        "",
        "item_name_data_layout item_name_data = {",
        "    { { 156, 54 }, { 159, 46 }, { 160, 36 } },",
        "    { 0 },",
    ]
    for record in records:
        if record["interior"] is None:
            lines.append("    %s," % c_string(record["text"]))
        else:
            lines.append("    { %s }," % c_string(record["text"]))
    lines.extend([
        "    0",
        "};",
        "",
    ])
    return "\n".join(lines)


def emit_catalog_header(data):
    class_by_index = {entry["class"]: entry for entry in data["classes"]}
    lines = [
        "#ifndef QMAJIK_ITEM_CATALOG_DATA_H",
        "#define QMAJIK_ITEM_CATALOG_DATA_H",
        "",
        '#include "itemgen.h"',
        '#include "itmnamed.h"',
        "",
        "enum qmajik_item_catalog_size {",
        "    QMAJIK_ENCHANTMENT_DEFINITION_COUNT = 21,",
        "    QMAJIK_PROPERTY_TEMPLATE_COUNT = 444,",
        "    QMAJIK_ITEM_CLASS_COUNT = 10,",
        "    QMAJIK_TERRAIN_VARIANT_COUNT = 7",
        "};",
        "",
        "typedef struct qmajik_item_catalog {",
        "    qmajik_enchantment_definition enchantment_definitions[",
        "        QMAJIK_ENCHANTMENT_DEFINITION_COUNT];",
    ]
    for name, _offset, count in choice_specs():
        lines.append("    unsigned int %s[%d];" % (name, count))
    lines.extend([
        "    qmajik_generation_template property_templates[",
        "        QMAJIK_PROPERTY_TEMPLATE_COUNT];",
    ])
    for name, _first, count in variant_specs():
        lines.append("    qmajik_item_variant %s[%d];" % (name, count))
    for class_index, field in CLASS_FIELDS_IN_STORAGE_ORDER:
        count = len(class_by_index[class_index]["entries"]) + 1
        lines.append("    qmajik_item_kind %s[%d];" % (field, count))
    lines.append("    qmajik_item_variant floor_terrain_variants[2];")
    lines.append("    qmajik_item_variant wall_terrain_variants[3];")
    lines.append("    qmajik_item_variant rubble_terrain_variants[2];")
    for class_index, field in FINAL_CLASS_FIELDS:
        count = len(class_by_index[class_index]["entries"]) + 1
        lines.append("    qmajik_item_kind %s[%d];" % (field, count))
    lines.append("    qmajik_item_kind far *class_tables[10];")
    for field, text_value in SPELL_LABELS:
        lines.append("    char %s[%d];" % (field, len(text_value) + 1))
    lines.extend([
        "    char far *spell_page_labels[9];",
        "    char far *item_kind_display_names[31];",
        "} qmajik_item_catalog;",
        "",
        "extern qmajik_item_catalog item_catalog;",
        "",
        "#endif",
        "",
    ])
    return "\n".join(lines)


def word_from_bytes(values, offset):
    value = values[offset] | (values[offset + 1] << 8)
    return value - 65536 if value >= 32768 else value


def factory_pointer(offset, choice_by_offset):
    if offset is None:
        return "0"
    return "item_catalog.%s" % choice_by_offset[offset]


def emit_variant(entry, names, choice_by_offset, indent="    "):
    name = "0" if entry["name_offset"] is None else names[entry["name_offset"]]
    return [
        "%s/* %s */" % (indent, entry["name"] or "unnamed"),
        ("%s{ %s, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d," % (
            indent, name,
            entry["primary_dice_count"], entry["primary_dice_faces"],
            entry["primary_dice_base"], entry["secondary_dice_count"],
            entry["secondary_dice_faces"], entry["secondary_dice_base"],
            entry["base_value"], entry["rank"], entry["grade"],
            entry["appearance"],
        )),
        ("%s  %s, %s, 0x%04xU, 0x%04xU }," % (
            indent,
            factory_pointer(entry["enchantments_factory_offset"],
                            choice_by_offset),
            factory_pointer(entry["properties_factory_offset"],
                            choice_by_offset),
            entry["categories"], entry["flags"],
        )),
    ]


def variant_target_map():
    result = {}
    for name, first, _count in variant_specs():
        result[6084 + first * 33] = "item_catalog.%s" % name
    result[16325] = "item_catalog.floor_terrain_variants"
    result[16391] = "item_catalog.wall_terrain_variants"
    result[16490] = "item_catalog.rubble_terrain_variants"
    return result


def emit_class(entries, names, targets, indent="    "):
    lines = []
    for entry in entries:
        target = targets.get(entry["variants_offset"])
        if target is None:
            raise ValueError("unnamed variant target %d" % entry["variants_offset"])
        lines.append(
            "%s{ %s, %s, %s, %d }," % (
                indent,
                c_char(entry["glyph"]),
                names[entry["name_offset"]],
                target,
                entry["rank_flags"],
            )
        )
    lines.append("%s{ 0, 0, 0, 0 }," % indent)
    return lines


def emit_catalog_storage(data, names):
    choice_values = data["generation_choices"]
    choice_by_offset = {offset: name for name, offset, _count in choice_specs()}
    class_by_index = {entry["class"]: entry for entry in data["classes"]}
    targets = variant_target_map()
    lines = [
        "/* Shared semantic item catalog generated from the verified i686 image. */",
        '#include "itemdata.h"',
        "",
        "qmajik_item_catalog item_catalog = {",
        "    {",
    ]
    for entry in data["enchantments"]:
        fields = entry["effect_template_fields"]
        tail = entry["entry_tail"]
        lines.extend([
            "        /* enchantment %d */" % entry["index"],
            "        { %d, %d, %d, %d, %d, %d, %d, %d }," % (
                entry["magnitude"],
                word_from_bytes(fields, 0), word_from_bytes(fields, 2),
                word_from_bytes(fields, 4),
                entry["dice_count"], entry["dice_faces"], entry["dice_base"],
                word_from_bytes(tail, 0),
            ),
        ])
    lines.append("    },")
    cursor = 0
    for name, _offset, count in choice_specs():
        lines.append("    { /* %s */" % name.replace("_", " "))
        values = choice_values[cursor:cursor + count]
        for start in range(0, len(values), 12):
            lines.append("        %s," % ", ".join(
                str(value) for value in values[start:start + 12]
            ))
        lines.append("    },")
        cursor += count
    lines.append("    {")
    for entry in data["properties"]:
        kind = entry["kind"]
        kind_text = ("QMAJIK_MASTER_VARIANT_KIND(%d)" % (kind & 32767)
                     if kind & 32768 else str(kind))
        lines.append(
            "        /* property %03d */ { %s, %d, %d, %d, %d }," % (
                entry["index"], kind_text, entry["into_handler"],
                entry["into_tag"], entry["magnitude"], entry["chain"],
            )
        )
    lines.append("    },")
    for name, first, count in variant_specs():
        lines.append("    { /* %s */" % name.replace("_", " "))
        for entry in data["variants"][first:first + count]:
            lines.extend(emit_variant(entry, names, choice_by_offset, "        "))
        lines.append("    },")
    for class_index, field in CLASS_FIELDS_IN_STORAGE_ORDER:
        lines.append("    { /* %s */" % field.replace("_", " "))
        lines.extend(emit_class(class_by_index[class_index]["entries"],
                                names, targets, "        "))
        lines.append("    },")
    terrain_groups = [
        ("floor terrain variants", 0, 2),
        ("wall terrain variants", 2, 3),
        ("rubble terrain variants", 5, 2),
    ]
    for label, first, count in terrain_groups:
        lines.append("    { /* %s */" % label)
        for entry in data["terrain_variants"][first:first + count]:
            lines.extend(emit_variant(entry, names, choice_by_offset,
                                      "        "))
        lines.append("    },")
    for class_index, field in FINAL_CLASS_FIELDS:
        lines.append("    { /* %s */" % field.replace("_", " "))
        lines.extend(emit_class(class_by_index[class_index]["entries"],
                                names, targets, "        "))
        lines.append("    },")
    class_fields = dict(CLASS_FIELDS_IN_STORAGE_ORDER + FINAL_CLASS_FIELDS)
    lines.append("    {")
    for class_index in range(10):
        lines.append("        item_catalog.%s," % class_fields[class_index])
    lines.append("    },")
    for _field, text_value in SPELL_LABELS:
        lines.append("    %s," % c_string(text_value))
    lines.append("    {")
    for field, _text_value in SPELL_LABELS:
        lines.append("        item_catalog.%s," % field)
    lines.extend([
        "    },",
        "    { 0 }",
        "};",
        "",
    ])
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("oracle", type=Path)
    parser.add_argument("source_directory", type=Path)
    arguments = parser.parse_args()
    data = json.loads(arguments.oracle.read_text(encoding="utf-8"))

    referenced_offsets = {
        entry["name_offset"]
        for entry in data["variants"] + data["terrain_variants"]
        if entry["name_offset"] is not None
    }
    # Gameplay deliberately points at these suffixes inside longer literals:
    # the closing parenthesis, plural "s", and material names without their
    # leading separator spaces.
    referenced_offsets.update({611, 3757, 3811, 3819})
    for item_class in data["classes"]:
        referenced_offsets.update(
            entry["name_offset"] for entry in item_class["entries"]
            if entry["name_offset"] is not None
        )
    records = build_name_records(data["name_bytes"], referenced_offsets)
    names = name_pointer_map(records)

    outputs = {
        "itmnamed.h": emit_name_header(records),
        "itemtext.h": emit_name_storage(records),
        "itemdata.h": emit_catalog_header(data),
        "itemdefs.h": emit_catalog_storage(data, names),
    }
    for filename, contents in outputs.items():
        (arguments.source_directory / filename).write_text(contents,
                                                           encoding="utf-8")


if __name__ == "__main__":
    main()
