#!/usr/bin/env python3
"""Generate readable Rust catalog constructors from typed modern-C data.

The checked-in Rust output is ordinary semantic data. This tool exists to
make regeneration repeatable and to keep the C reconstruction as a compiled
oracle; the Rust game never links to C and never reads serialized DOS memory.
"""

from __future__ import annotations

import subprocess
from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "crates/native-game/src/catalogs.rs"
KNOWN_RECORDS = {
    "E", "P", "K", "V", "N", "A", "DIV", "ARC", "CRAFT", "BN", "BT",
    "BS", "BG", "BR", "BX", "BD", "BE", "ML", "MC", "MR",
}


def decoded(encoded: str) -> str:
    return bytes.fromhex(encoded).decode("latin-1") if encoded else ""


def rust_string(value: str) -> str:
    escaped = ['"']
    for character in value:
        code = ord(character)
        if character == "\\":
            escaped.append("\\\\")
        elif character == '"':
            escaped.append('\\"')
        elif character == "\n":
            escaped.append("\\n")
        elif character == "\r":
            escaped.append("\\r")
        elif character == "\t":
            escaped.append("\\t")
        elif 32 <= code < 127:
            escaped.append(character)
        else:
            escaped.append(f"\\u{{{code:x}}}")
    escaped.append('"')
    return "".join(escaped)


def comment_text(value: str, fallback: str) -> str:
    text = " ".join(value.strip().split())
    return text.replace("*/", "* /") if text else fallback


def number_list(value: str) -> list[int]:
    return [int(entry) for entry in value.split(",") if entry]


def property_groups(value: str) -> list[list[int]]:
    if not value:
        return []
    return [number_list(group) for group in value.split(";")]


def vec_numbers(values: list[int]) -> str:
    return "vec![" + ", ".join(str(value) for value in values) + "]"


def vec_groups(groups: list[list[int]]) -> str:
    return "vec![" + ", ".join(vec_numbers(group) for group in groups) + "]"


def capabilities_expression(mask: int) -> str:
    capabilities = [
        (1 << 0, "GEM_CHAIN_ANCHOR"),
        (1 << 1, "GEM_CHAIN_FOLLOWER"),
        (1 << 2, "SCROLL"),
        (1 << 3, "POTION"),
        (1 << 4, "SPELLBOOK"),
        (1 << 5, "COIN"),
        (1 << 6, "THRONE"),
        (1 << 7, "FOUNTAIN"),
        (1 << 8, "DIGGING_TOOL"),
        (1 << 9, "DOOR"),
        (1 << 10, "LOCK_TOOL"),
        (1 << 11, "THROWABLE"),
        (1 << 12, "SPECIAL_ACTIVATOR"),
        (1 << 13, "UNDRAWN_MAP_FEATURE"),
    ]
    names = [name for bit, name in capabilities if mask & bit]
    if not names:
        return "ItemKindCapabilities::NONE"
    expression = f"ItemKindCapabilities::{names[0]}"
    for name in names[1:]:
        expression += f".union(ItemKindCapabilities::{name})"
    return expression


def collect_records() -> dict[str, list[list[str]]]:
    result = subprocess.run(
        [str(ROOT / "tools/dump_native_catalogs.sh")],
        cwd=ROOT,
        check=True,
        text=True,
        stdout=subprocess.PIPE,
    )
    records: dict[str, list[list[str]]] = defaultdict(list)
    for line in result.stdout.splitlines():
        fields = line.split("|")
        if fields[0] in KNOWN_RECORDS:
            records[fields[0]].append(fields)
    return records


def generate_items(records: dict[str, list[list[str]]]) -> list[str]:
    enchantments = sorted(records["E"], key=lambda row: int(row[1]))
    properties = sorted(records["P"], key=lambda row: int(row[1]))
    kinds = {(int(row[1]), int(row[2])): row for row in records["K"]}
    variants: dict[tuple[int, int], list[list[str]]] = defaultdict(list)
    for row in records["V"]:
        variants[(int(row[1]), int(row[2]))].append(row)
    names = [""] * 40
    for row in records["N"]:
        names[int(row[1])] = decoded(row[2])

    lines = ["pub fn item_catalog() -> ItemCatalog {", "    let enchantment_definitions = vec!["]
    for row in enchantments:
        _, index, magnitude, count, faces, base = row
        lines.extend([
            f"        // Enchantment {index}.",
            "        EnchantmentDefinition {",
            f"            magnitude: {magnitude},",
            f"            dice: Dice {{ count: {count}, faces: {faces}, base: {base} }},",
            "        },",
        ])
    lines.extend(["    ];", "", "    let property_templates = vec!["])
    for row in properties:
        _, index, kind, handler, tag, magnitude, chain = row
        chained = "None" if int(chain) == 0 else f"Some({chain})"
        lines.extend([
            f"        // Property template {index}.",
            "        GenerationTemplate {",
            f"            kind: {kind},",
            f"            into_handler: {handler},",
            f"            into_tag: {tag},",
            f"            magnitude: {magnitude},",
            f"            chained_template: {chained},",
            "        },",
        ])
    lines.extend(["    ];", "", "    let class_tables = vec!["])

    class_names = [
        "corpses", "general items", "weapons", "armour", "restricted magic",
        "secondary weapons", "secondary armour", "treasure", "traps",
        "terrain and fixtures",
    ]
    for item_class, class_name in enumerate(class_names):
        lines.extend([f"        // Class {item_class}: {class_name}.", "        vec!["])
        class_kinds = sorted(
            (key, row) for key, row in kinds.items() if key[0] == item_class
        )
        for (_, kind_index), row in class_kinds:
            _, _, _, glyph, rank_flags, capability_mask, encoded_name = row
            kind_name = decoded(encoded_name)
            lines.extend([
                f"            // Kind {kind_index}: {comment_text(kind_name, 'unnamed kind')}.",
                "            ItemKind {",
                f"                glyph: {glyph},",
                f"                name: {rust_string(kind_name)}.to_owned(),",
                "                variants: vec![",
            ])
            for variant_row in sorted(variants[(item_class, kind_index)], key=lambda value: int(value[3])):
                (
                    _, _, _, variant_index, encoded_variant_name,
                    primary_count, primary_faces, primary_base,
                    secondary_count, secondary_faces, secondary_base,
                    base_value, rank, grade, appearance, categories, flags,
                    enchantment_list, groups,
                ) = variant_row
                variant_name = decoded(encoded_variant_name)
                lines.extend([
                    f"                    // Variant {variant_index}: {comment_text(variant_name, 'unnamed variant')}.",
                    "                    ItemVariant {",
                    f"                        name: {rust_string(variant_name)}.to_owned(),",
                    "                        primary_dice: Dice {",
                    f"                            count: {primary_count}, faces: {primary_faces}, base: {primary_base},",
                    "                        },",
                    "                        secondary_dice: Dice {",
                    f"                            count: {secondary_count}, faces: {secondary_faces}, base: {secondary_base},",
                    "                        },",
                    f"                        base_value: {base_value},",
                    f"                        rank: {rank},",
                    f"                        grade: {grade},",
                    f"                        appearance: {appearance},",
                    f"                        enchantments: {vec_numbers(number_list(enchantment_list))},",
                    f"                        property_groups: {vec_groups(property_groups(groups))},",
                    f"                        categories: {categories},",
                    f"                        flags: {flags},",
                    "                    },",
                ])
            lines.extend([
                "                ],",
                f"                rank_flags: {rank_flags},",
                f"                capabilities: {capabilities_expression(int(capability_mask))},",
                "            },",
            ])
        lines.extend(["        ],"])
    lines.extend([
        "    ];",
        "    let terrain_and_fixture_kinds = class_tables[9].clone();",
        "    ItemCatalog {",
        "        class_tables,",
        "        property_templates,",
        "        enchantment_definitions,",
        "        terrain_and_fixture_kinds,",
        "        name_slots: vec![",
    ])
    for index, name in enumerate(names):
        lines.append(f"            {rust_string(name)}.to_owned(), // Name slot {index}.")
    lines.extend([
        "        ],",
        "        hero_field_property_group: 24,",
        "        other_field_property_group: 21,",
        "    }",
        "}",
        "",
    ])
    return lines


def generate_actions(records: dict[str, list[list[str]]]) -> list[str]:
    actions = sorted(records["A"], key=lambda row: int(row[1]))
    divine = number_list(records["DIV"][0][1])
    arcane = number_list(records["ARC"][0][1])
    craft = number_list(records["CRAFT"][0][1])
    lines = ["pub fn type_catalog() -> TypeCatalog {", "    let actions = vec!["]
    for row in actions:
        (
            _, index, encoded_name, encoded_condition, action_cost, mana_cost,
            spell_level, strength, handler, glyph, on_creature, on_lying,
            always, amount_divisor, effect_kind, flags, applicability, expiry,
            created_handler,
        ) = row
        name = decoded(encoded_name)
        condition = decoded(encoded_condition)
        if int(handler) == 100:
            application_value = f"ActionApplicability::RequiredActorKind({int(applicability)})"
            expiry_value = (
                "ActionExpiry::RequiredActorVariant(None)"
                if int(expiry) < 0
                else f"ActionExpiry::RequiredActorVariant(Some({int(expiry)}))"
            )
        else:
            application_value = (
                "ActionApplicability::None"
                if int(applicability) == 0
                else f"ActionApplicability::ClearMask({int(applicability)})"
            )
            expiry_value = (
                "ActionExpiry::None"
                if int(expiry) == 0
                else f"ActionExpiry::DurationScale({int(expiry)})"
            )
        lines.extend([
            f"        // Action {int(index):03}: {comment_text(name, 'unnamed action')}.",
            "        ActionDefinition {",
            f"            name: {rust_string(name)}.to_owned(),",
            f"            condition_text: {rust_string(condition)}.to_owned(),",
            f"            action_cost: {action_cost},",
            f"            mana_cost: {mana_cost},",
            f"            spell_level: {spell_level},",
            f"            strength: {strength},",
            f"            handler: {handler},",
            f"            glyph: {glyph},",
            f"            on_creature_handler: {on_creature},",
            f"            on_lying_handler: {on_lying},",
            f"            always_handler: {always},",
            f"            amount_divisor: {amount_divisor},",
            f"            effect_kind: {effect_kind},",
            f"            flags: {flags},",
            f"            applicability: {application_value},",
            f"            expiry: {expiry_value},",
            f"            created_record_handler: {created_handler},",
            "        },",
        ])
    lines.extend([
        "    ];",
        "    let mut craft_attachments = vec![",
    ])
    craft_names = {0: "Unsupported", 1: "Paired", 2: "Single"}
    for index, value in enumerate(craft):
        lines.append(f"        CraftAttachmentKind::{craft_names[value]}, // Action {index}.")
    lines.extend([
        "    ];",
        "    craft_attachments.resize(actions.len(), CraftAttachmentKind::Unsupported);",
        "    TypeCatalog {",
        "        actions,",
        f"        divine_spells: {vec_numbers(divine)},",
        f"        arcane_spells: {vec_numbers(arcane)},",
        "        craft_attachments,",
        "        positioned_effect_origin: Position::default(),",
        "    }",
        "}",
        "",
    ])
    return lines


def generate_bestiary(records: dict[str, list[list[str]]]) -> list[str]:
    names = sorted(records["BN"], key=lambda row: int(row[1]))
    templates = sorted(records["BT"], key=lambda row: int(row[1]))
    species = sorted(records["BS"], key=lambda row: int(row[1]))
    grants: dict[int, list[list[str]]] = defaultdict(list)
    for row in records["BG"]:
        grants[int(row[1])].append(row)
    related = sorted(records["BR"], key=lambda row: int(row[1]))
    experience = sorted(records["BX"], key=lambda row: int(row[1]))
    deaths = sorted(records["BD"], key=lambda row: int(row[1]))
    effects = sorted(records["BE"], key=lambda row: int(row[1]))

    lines = ["pub fn bestiary_catalog() -> BestiaryCatalog {", "    let name_entries = vec!["]
    for _, index, rank, encoded_name in names:
        name = decoded(encoded_name)
        lines.extend([
            f"        // Name {index}: {comment_text(name, 'empty')}.",
            f"        BestiaryNameEntry {{ name: {rust_string(name)}.to_owned(), rank: {rank} }},",
        ])
    lines.extend(["    ];", "", "    let actor_templates = vec!["])
    for row in templates:
        if len(row) != 32:
            raise ValueError(f"actor template record has {len(row)} fields, expected 32: {row[:4]}")
        (
            _, index, encoded_name, form_names,
            dice_count, dice_faces, dice_base, awarded_experience,
            glyph, armour, shield, base_level, pace, strength, intelligence,
            agility, wisdom, constitution, charisma, to_hit, damage,
            armour_base, stealth_base, modes,
            grant_1, grant_2, grant_3, grant_4, grant_5, grant_6,
            traits, flags,
        ) = row
        name = decoded(encoded_name)
        masks = [int(value) & 0xFFFF for value in [grant_1, grant_2, grant_3, grant_4, grant_5, grant_6]]
        lines.extend([
            f"        // Template {int(index):03}: {comment_text(name, 'unnamed creature')}.",
            "        ActorTemplate {",
            f"            name: {rust_string(name)}.to_owned(),",
            f"            form_name_indices: {vec_numbers(number_list(form_names))},",
            "            hit_dice: ActorTemplateHitDice {",
            f"                dice: Dice {{ count: {dice_count}, faces: {dice_faces}, base: {dice_base} }},",
            f"                experience: {awarded_experience},",
            "            },",
            "            attributes: ActorTemplateAttributes {",
            f"                glyph: {glyph}, armour: {armour}, shield: {shield},",
            f"                base_level: {base_level}, pace: {pace}, strength: {strength},",
            f"                intelligence: {intelligence}, agility: {agility}, wisdom: {wisdom},",
            f"                constitution: {constitution}, charisma: {charisma},",
            f"                to_hit: {to_hit}, damage: {damage}, armour_base: {armour_base},",
            f"                stealth_base: {stealth_base}, modes: {modes},",
            "            },",
            f"            grant_masks: ActorGrantMasks {{ tables: {str(masks).replace(' ', '')} }},",
            f"            traits: {int(traits) & 0xFFFF},",
            f"            flags: {int(flags) & 0xFFFF},",
            "        },",
        ])
    lines.extend(["    ];", "", "    let species = vec!["])
    for _, index, encoded_name, metadata, start, count in species:
        name = decoded(encoded_name)
        if int(metadata) != 0:
            raise ValueError(f"unmodeled bestiary metadata for species {index}: {metadata}")
        lines.extend([
            f"        // Species {index}: {comment_text(name, 'unnamed species')}.",
            "        ActorSpecies {",
            f"            name: {rust_string(name)}.to_owned(),",
            f"            variants: actor_templates[{start}..{int(start) + int(count)}].to_vec(),",
            "        },",
        ])
    lines.extend(["    ];", "", "    let grant_tables = vec!["])
    for table in range(8):
        lines.extend([f"        // Grant table {table}.", "        vec!["])
        for _, _, index, kind, handler, tag in sorted(grants[table], key=lambda row: int(row[2])):
            lines.append(
                "            ActorGrant { "
                f"kind: {int(kind) & 0xFFFF}, handler: {handler}, tag: {int(tag) & 0xFFFF} "
                f"}}, // Entry {index}."
            )
        lines.extend(["        ],"])
    lines.extend([
        "    ];",
        "    BestiaryCatalog {",
        "        name_entries,",
        "        species,",
        "        grant_tables,",
        "        related_choices: vec![",
    ])
    for _, index, value in related:
        lines.append(f"            {rust_string(decoded(value))}.to_owned(), // Choice {index}.")
    lines.extend(["        ],", "        experience_requirements: vec!["])
    for _, index, value in experience:
        lines.append(f"            {value}, // Rank {index}.")
    lines.extend(["        ],", "        death_phrases: vec!["])
    for _, index, value in deaths:
        lines.append(f"            {rust_string(decoded(value))}.to_owned(), // Phrase {index}.")
    lines.extend(["        ],", "        related_effect_kinds: vec!["])
    for _, index, value in effects:
        lines.append(f"            {int(value) & 0xFFFF}, // Related effect {index}.")
    lines.extend(["        ],", "    }", "}", ""])
    return lines


def generate_menu(records: dict[str, list[list[str]]]) -> list[str]:
    labels = sorted(records["ML"], key=lambda row: int(row[1]))
    captions = sorted(records["MC"], key=lambda row: int(row[1]))
    routes = sorted(records["MR"], key=lambda row: int(row[1]))
    lines = ["pub fn menu_catalog() -> MenuCatalog {", "    MenuCatalog {", "        label_templates: vec!["]
    for _, index, value in labels:
        lines.append(f"            {rust_string(decoded(value))}.to_owned(), // Label {index}.")
    lines.extend(["        ],", "        equipment_slot_captions: vec!["])
    for _, index, _, value in captions:
        lines.append(f"            {rust_string(decoded(value))}.to_owned(), // Slot {index}.")
    enabled = ["true" if int(row[2]) else "false" for row in captions]
    lines.extend([
        "        ],",
        "        equipment_slot_enabled: [" + ", ".join(enabled) + "],",
        "        equipment_slot_routes: [",
    ])
    for _, index, slot, fallback in routes:
        fallback_value = "None" if int(fallback) == 0 else f"Some({fallback})"
        lines.append(
            f"            EquipmentSlotRoute {{ slot: {slot}, fallback: {fallback_value} }}, // Route {index}."
        )
    lines.extend(["        ],", "    }", "}", ""])
    return lines


def generate(records: dict[str, list[list[str]]]) -> str:
    lines = [
        "//! Readable native catalogs generated from the typed modern-C initializers.",
        "//!",
        "//! Regenerate with `nix develop path:.#modern64-c -c tools/generate_native_catalogs.py`.",
        "//! The resulting native game owns",
        "//! ordinary Rust values and has no C linkage or serialized-memory view.",
        "",
        "use crate::model::{",
        "    ActionApplicability, ActionDefinition, ActionExpiry, ActorGrant, ActorGrantMasks,",
        "    ActorSpecies, ActorTemplate, ActorTemplateAttributes, ActorTemplateHitDice,",
        "    BestiaryCatalog, BestiaryNameEntry, CraftAttachmentKind, Dice, EnchantmentDefinition,",
        "    EquipmentSlotRoute, GameState, GenerationTemplate, ItemCatalog, ItemKind,",
        "    ItemKindCapabilities, ItemVariant, MenuCatalog, Position, TypeCatalog,",
        "};",
        "",
    ]
    lines.extend(generate_items(records))
    lines.extend(generate_actions(records))
    lines.extend(generate_bestiary(records))
    lines.extend(generate_menu(records))
    lines.extend([
        "/// Install the immutable game-definition catalogs before new-game setup.",
        "pub fn initialize_game_catalogs(game: &mut GameState) {",
        "    game.item_catalog = item_catalog();",
        "    game.type_catalog = type_catalog();",
        "    game.bestiary = bestiary_catalog();",
        "    game.menu_catalog = menu_catalog();",
        "}",
        "",
        "#[cfg(test)]",
        "mod tests {",
        "    use super::*;",
        "",
        "    #[test]",
        "    fn generated_catalogs_have_the_complete_recovered_shape() {",
        "        let items = item_catalog();",
        "        assert_eq!(items.class_tables.len(), 10);",
        "        assert_eq!(items.class_tables.iter().flatten().count(), 97);",
        "        assert_eq!(items.class_tables.iter().flatten().map(|kind| kind.variants.len()).sum::<usize>(), 487);",
        "        assert_eq!(items.property_templates.len(), 444);",
        "        assert_eq!(items.enchantment_definitions.len(), 21);",
        "        assert_eq!(items.name_slots.len(), 40);",
        "",
        "        let actions = type_catalog();",
        "        assert_eq!(actions.actions.len(), 177);",
        "        assert_eq!(actions.craft_attachments.len(), 177);",
        "",
        "        let bestiary = bestiary_catalog();",
        "        assert_eq!(bestiary.name_entries.len(), 36);",
        "        assert_eq!(bestiary.species.len(), 23);",
        "        assert_eq!(bestiary.species.iter().map(|species| species.variants.len()).sum::<usize>(), 247);",
        "        assert_eq!(bestiary.grant_tables.iter().map(Vec::len).sum::<usize>(), 118);",
        "",
        "        let menu = menu_catalog();",
        "        assert_eq!(menu.label_templates.len(), 52);",
        "        assert_eq!(menu.equipment_slot_captions.len(), 16);",
        "        assert_eq!(menu.equipment_slot_routes.len(), 14);",
        "    }",
        "",
        "    #[test]",
        "    fn overlapping_item_capabilities_are_explicit() {",
        "        let items = item_catalog();",
        "        let tools = &items.class_tables[1][23].capabilities;",
        "        assert!(tools.contains(ItemKindCapabilities::LOCK_TOOL));",
        "        assert!(tools.contains(ItemKindCapabilities::DIGGING_TOOL));",
        "        let fountain = &items.class_tables[1][20].capabilities;",
        "        assert!(fountain.contains(ItemKindCapabilities::FOUNTAIN));",
        "        assert!(fountain.contains(ItemKindCapabilities::SPECIAL_ACTIVATOR));",
        "    }",
        "}",
        "",
    ])
    return "\n".join(lines)


def main() -> None:
    records = collect_records()
    missing = sorted(KNOWN_RECORDS - records.keys())
    if missing:
        raise SystemExit(f"catalog dumper omitted records: {', '.join(missing)}")
    OUTPUT.write_text(generate(records), encoding="utf-8")
    subprocess.run(["rustfmt", "--edition", "2021", str(OUTPUT)], check=True)
    print(OUTPUT.relative_to(ROOT))


if __name__ == "__main__":
    main()
