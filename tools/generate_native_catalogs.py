#!/usr/bin/env python3
"""Generate readable Rust catalog constructors from typed modern-C data.

The checked-in Rust output is ordinary semantic data. This tool exists to
make regeneration repeatable and to keep the C reconstruction as a compiled
oracle; the Rust game never links to C and never reads serialized DOS memory.
"""

from __future__ import annotations

import subprocess
import re
import textwrap
from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "crates/qmajik/src/catalogs.rs"
HANDLER_SOURCE = ROOT / "crates/qmajik/src/runtime/dispatch.rs"
RUST_SOURCE = ROOT / "crates/qmajik/src"
KNOWN_RECORDS = {
    "E", "P", "K", "V", "N", "A", "DIV", "ARC", "CRAFT", "BN", "BT",
    "BS", "BG", "BR", "BX", "BD", "BE", "ML", "MC", "MR",
}

# Action-definition flag bits that have been confirmed by translated callers.
# Unknown bits are deliberately printed as such rather than given a guessed
# meaning: generated documentation must distinguish evidence from inference.
ACTION_FLAG_BITS = [
    (2, "stack repeated magnitudes"),
    (8, "suppress the automatic expiry event"),
    (16, "draw or traverse the effect boundary"),
    (32, "multiply the transferred magnitude by four"),
    (64, "reduce the transferred magnitude"),
    (128, "negate the transferred magnitude"),
    (256, "zero the new record's strength"),
    (512, "invalidate affected actor cells"),
    (1_024, "invalidate affected terrain cells"),
    (4_096, "keep only one effect of this definition"),
    (16_384, "modify actor state flags"),
    (32_768, "modify actor mode flags or clear them on expiry"),
]

# Actor-template bits consumed directly by actorsys. The upper trait bits also
# select entries from grant table seven, so the decoder reports those bits
# even where no narrower recovered name is known.
ACTOR_TRAIT_BITS = [
    (1, "scale the template with dungeon/actor level"),
    (2, "use the special-equipment path"),
    (4, "manufacture starting equipment"),
    (8, "manufacture a divine spell library"),
    (16, "manufacture an arcane spell library"),
]

ITEM_CATEGORY_BITS = [
    (2_048, "two-handed"),
    (4_096, "readable"),
    (16_384, "wearable/edible according to item class"),
    (32_768, "wand-like item"),
]

ITEM_DESCRIPTOR_BITS = [
    (512, "uses armour/quality dice"),
    (1_024, "may be blessed or withholds automatic appraisal"),
    (2_048, "low byte is the quantity-die count"),
    (4_096, "stackable descriptor"),
    (16_384, "fastens to another item or remains visible in a container"),
    (32_768, "anchors a pile or stops descriptor-effect traversal"),
]

ACTOR_MODE_BITS = [
    (1, "never performs ordinary noticing"),
    (2, "cannot be recruited"),
    (4, "restricted shop/player actions"),
    (16, "starts flying"),
    (32, "starts levitated or wall-clinging"),
    (64, "scans floor objects or starts held"),
    (128, "cannot use ordinary sight"),
]

CHARACTER_CLASS_NAMES = {
    1: "fighter",
    2: "mage",
    3: "ranger",
    4: "knight",
    5: "assassin",
    6: "monk",
    7: "illusionist",
    8: "necromancer",
    9: "alchemist",
    10: "rogue",
    11: "thief",
    12: "priest",
    13: "ninja",
    14: "druid",
    15: "paladin",
    18: "master fighter",
    19: "master thief",
    20: "bishop",
    21: "samurai",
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


def handler_names() -> dict[int, str]:
    """Read the single authoritative selector enum used by native dispatch."""
    source = HANDLER_SOURCE.read_text(encoding="utf-8")
    enum_body = source.split("enum DefinitionHandler {", 1)[1].split("\n}", 1)[0]
    return {
        int(identifier): name
        for name, identifier in re.findall(
            r"^\s+([A-Z][A-Za-z0-9]+)\s*=\s*([0-9]+),$",
            enum_body,
            flags=re.MULTILINE,
        )
    }


HANDLER_NAMES = handler_names()


def semantic_value_names() -> dict[str, dict[int, list[str]]]:
    """Collect named effect and tag IDs from the translated gameplay modules.

    The same protocol value can have context aliases. Keeping every recovered
    name in the generated comment makes that overlap visible instead of
    silently choosing one interpretation.
    """
    names: dict[str, dict[int, set[str]]] = {
        "EFFECT": defaultdict(set),
        "TAG": defaultdict(set),
    }
    declaration = re.compile(
        r"^const ((EFFECT|TAG)_[A-Z0-9_]+):\s*"
        r"(?:EffectKind|EffectTag|GameInt|GameWord|u16)\s*=\s*"
        r"(-?(?:0x[0-9a-fA-F_]+|[0-9][0-9_]*));$",
        flags=re.MULTILINE,
    )
    for path in RUST_SOURCE.glob("*.rs"):
        if path == OUTPUT:
            continue
        for name, family, literal in declaration.findall(path.read_text(encoding="utf-8")):
            names[family][int(literal.replace("_", ""), 0)].add(name)
    return {
        family: {value: sorted(entries) for value, entries in values.items()}
        for family, values in names.items()
    }


SEMANTIC_VALUE_NAMES = semantic_value_names()


def selector_explanation(value: int) -> str:
    """Describe a definition-handler selector without hiding its stable ID."""
    return f"handler {value}: {HANDLER_NAMES.get(value, 'unknown recovered selector')}"


def semantic_value_explanation(family: str, value: int) -> str:
    """Describe an effect kind or tag using names proven by translated code."""
    names = SEMANTIC_VALUE_NAMES[family].get(value)
    if names:
        return f"{family.lower()} {value}: {' / '.join(names)}"
    if family == "EFFECT" and value >= 0 and value & 32_768:
        return f"action definition {value & 32_767}"
    if family == "EFFECT":
        return f"effect {value}: unnamed stable record kind compared directly by gameplay rules"
    return f"tag {value}: unnamed stacking/trigger family compared directly by gameplay rules"


def catalog_effect(value: int) -> str:
    """Render a packed C effect word as an explicit semantic Rust variant."""
    value &= 0xFFFF
    if value & 32_768:
        return f"CatalogEffect::Action({value & 32_767})"
    return f"CatalogEffect::Kind({value})"


def bitmask_explanation(value: int, known_bits: list[tuple[int, str]]) -> str:
    """Decode known combinable bits and retain any not-yet-named remainder."""
    if value == 0:
        return "no flags set"
    meanings = [meaning for bit, meaning in known_bits if value & bit]
    known_mask = 0
    for bit, _ in known_bits:
        known_mask |= bit
    remainder = value & ~known_mask
    if remainder:
        # Hex is intentional here: these values are masks and the bit layout is
        # materially clearer than the corresponding decimal value.
        meanings.append(f"other recovered mask bits {remainder:#06x}")
    return "; ".join(meanings)


def item_category_explanation(value: int) -> str:
    """Decode equipment-location bits and the named high item categories."""
    meanings = []
    equipment_slots = set_bit_indexes(value & 0x03FF, 10)
    if equipment_slots:
        meanings.append(f"equipment location bit(s) {equipment_slots}")
    meanings.extend(meaning for bit, meaning in ITEM_CATEGORY_BITS if value & bit)
    known = 0x03FF | sum(bit for bit, _ in ITEM_CATEGORY_BITS)
    remainder = value & ~known
    if remainder:
        meanings.append(f"reserved category mask bits {remainder:#06x}")
    return "; ".join(meanings) if meanings else "no item categories"


def item_descriptor_explanation(value: int) -> str:
    """Decode the quantity byte and named item-generation behavior bits."""
    meanings = []
    quantity = value & 0x00FF
    if quantity:
        meanings.append(f"low-byte quantity/descriptor value {quantity}")
    meanings.extend(meaning for bit, meaning in ITEM_DESCRIPTOR_BITS if value & bit)
    known = 0x00FF | sum(bit for bit, _ in ITEM_DESCRIPTOR_BITS)
    remainder = value & ~known
    if remainder:
        meanings.append(f"reserved descriptor mask bits {remainder:#06x}")
    return "; ".join(meanings) if meanings else "no item-generation flags"


def glyph_explanation(value: int) -> str:
    """Explain a VGA/CP437 glyph as both an index and a printable character."""
    if 32 <= value < 127:
        return f"CP437/ASCII glyph {value} ({chr(value)!r})"
    if value == 0:
        return "no travelling glyph"
    return f"CP437/VGA glyph index {value}"


def rust_comments(indent: str, text: str, width: int = 100) -> list[str]:
    """Wrap an explanatory Rust line comment at a review-friendly width."""
    content_width = max(20, width - len(indent) - len("// "))
    return [f"{indent}// {line}" for line in textwrap.wrap(text, content_width)]


def set_bit_indexes(value: int, width: int = 16) -> list[int]:
    """Return the indexes of all set bits in a recovered mask."""
    return [index for index in range(width) if value & (1 << index)]


def actor_traits_explanation(value: int) -> str:
    """Decode generation traits and the grant-table-seven selectors."""
    meanings = [meaning for bit, meaning in ACTOR_TRAIT_BITS if value & bit]
    grant_bits = [index for index in (11, 13, 14, 15) if value & (1 << index)]
    if grant_bits:
        meanings.append(f"grant-table-seven entries {grant_bits}")
    known = sum(bit for bit, _ in ACTOR_TRAIT_BITS) | sum(1 << bit for bit in (11, 13, 14, 15))
    remainder = value & ~known
    if remainder:
        meanings.append(f"reserved recovered trait bits {remainder:#06x}")
    return "; ".join(meanings) if meanings else "no generation traits"


def actor_flags_explanation(value: int) -> str:
    """Decode grants, pack size, and temperament packed into template flags."""
    meanings = []
    grant_bits = set_bit_indexes(value & 0x003F, 6)
    if grant_bits:
        meanings.append(f"grant-table-eight entries {grant_bits}")
    meanings.append(f"manufacture {(value & 0x0C00) >> 10} extra pack member(s)")
    temperament = (value & 0xF000) >> 12
    meanings.append(f"temperament rank {temperament}")
    remainder = value & ~0xFC3F
    if remainder:
        meanings.append(f"reserved recovered flag bits {remainder:#06x}")
    return "; ".join(meanings)


def number_list(value: str) -> list[int]:
    return [int(entry) for entry in value.split(",") if entry]


def property_groups(value: str) -> list[list[int]]:
    if not value:
        return []
    return [number_list(group) for group in value.split(";")]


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
    enchantment_summaries = {
        int(row[1]): (
            f"magnitude {row[2]}, quality bonus {row[3]}d{row[4]} + {row[5]}"
        )
        for row in enchantments
    }
    property_summaries = {
        int(row[1]): (
            f"{semantic_value_explanation('EFFECT', int(row[2]))}; "
            f"{selector_explanation(int(row[3]))}"
        )
        for row in properties
    }

    lines = [
        "/// Build item families, concrete variants, and the property recipes used",
        "/// by `worldsys::manufacture_item`.",
        "///",
        "/// Index comments are part of the format: effects and generation groups",
        "/// refer back to these static slices by stable zero-based catalog index.",
        "pub fn item_catalog() -> ItemCatalog {",
        "    // Built-in enchantments add the displayed magnitude to an item and",
        "    // roll the accompanying dice as a quality bonus during manufacture.",
        "    let enchantment_definitions: &'static [EnchantmentDefinition] = &[",
    ]
    for row in enchantments:
        _, index, magnitude, count, faces, base = row
        lines.extend([
            f"        // Enchantment {index}: magnitude {magnitude}; quality bonus {count}d{faces} + {base}.",
            "        EnchantmentDefinition {",
            f"            magnitude: {magnitude},",
            f"            dice: Dice {{ count: {count}, faces: {faces}, base: {base} }},",
            "        },",
        ])
    lines.extend([
        "    ];",
        "",
        "    // Property templates become linked EffectRecord values. `effect` names",
        "    // a direct kind or action definition without exposing the packed high bit;",
        "    // `into_handler` is its callback, `into_tag` its stacking/query",
        "    // family, and `chained_template` continues a multi-record property.",
        "    let property_templates: &'static [GenerationTemplate] = &[",
    ])
    for row in properties:
        _, index, kind, handler, tag, magnitude, chain = row
        chained = "None" if int(chain) == 0 else f"Some({chain})"
        lines.extend(rust_comments(
            "        ",
            f"Property template {index}: {semantic_value_explanation('EFFECT', int(kind))}; "
            f"{selector_explanation(int(handler))}; "
            f"{semantic_value_explanation('TAG', int(tag))}.",
        ))
        lines.extend([
            "        GenerationTemplate {",
            f"            effect: {catalog_effect(int(kind))}, // {semantic_value_explanation('EFFECT', int(kind))}.",
            f"            into_handler: {handler}, // {selector_explanation(int(handler))}.",
            f"            into_tag: {tag}, // {semantic_value_explanation('TAG', int(tag))}.",
            f"            magnitude: {magnitude}, // Generated effect magnitude and minimum property level.",
            f"            chained_template: {chained}, // Optional next property-template index.",
            "        },",
        ])
    lines.extend([
        "    ];",
        "",
        "    // Portable items are addressed as class -> kind -> variant. A kind",
        "    // supplies the shared map glyph and semantic capabilities; a variant",
        "    // supplies the concrete name, rolls, value, generation rank, and masks.",
        "    const CLASS_TABLES: &[&[ItemKind]] = &[",
    ])

    class_names = [
        "corpses", "general items", "weapons", "armour", "restricted magic",
        "secondary weapons", "secondary armour", "treasure", "traps",
        "terrain and fixtures",
    ]
    for item_class, class_name in enumerate(class_names):
        lines.extend([f"        // Class {item_class}: {class_name}.", "        &["])
        class_kinds = sorted(
            (key, row) for key, row in kinds.items() if key[0] == item_class
        )
        for (_, kind_index), row in class_kinds:
            _, _, _, glyph, random_variant_limit, capability_mask, encoded_name = row
            kind_name = decoded(encoded_name)
            lines.extend([
                f"            // Kind {kind_index}: {comment_text(kind_name, 'unnamed kind')}.",
                "            ItemKind {",
                f"                glyph: {glyph}, // {glyph_explanation(int(glyph))}.",
                f"                name: {rust_string(kind_name)},",
                "                variants: &[",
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
                lines.extend(rust_comments(
                    "                    ",
                    f"Variant {variant_index}: {comment_text(variant_name, 'unnamed variant')}; "
                    f"primary {primary_count}d{primary_faces} + {primary_base}; "
                    f"secondary {secondary_count}d{secondary_faces} + {secondary_base}; "
                    f"base value {base_value}; minimum rank {rank}.",
                ))
                lines.extend([
                    "                    ItemVariant {",
                    f"                        name: {rust_string(variant_name)},",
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
                    "                        // Always-attached enchantment-definition indexes.",
                    "                        enchantments: &[",
                ])
                for enchantment in number_list(enchantment_list):
                    lines.append(
                        f"                            {enchantment}, // Enchantment {enchantment}: {enchantment_summaries[enchantment]}."
                    )
                lines.extend([
                    "                        ],",
                    "                        // Each group is a random-choice set of property-template indexes.",
                    "                        property_groups: &[",
                ])
                for group_index, group in enumerate(property_groups(groups), start=1):
                    lines.append(f"                            // Property choice group {group_index}.")
                    lines.append("                            &[")
                    for property_index in group:
                        lines.extend(rust_comments(
                            "                                ",
                            f"Property {property_index}: {property_summaries[property_index]}.",
                        ))
                        lines.append(f"                                {property_index},")
                    lines.append("                            ],")
                lines.extend([
                    "                        ],",
                    f"                        categories: {categories}, // {item_category_explanation(int(categories))}.",
                    f"                        flags: {flags}, // {item_descriptor_explanation(int(flags))}.",
                    "                    },",
                ])
            lines.extend([
                "                ],",
                f"                random_variant_limit: {random_variant_limit}, // Leading variants eligible for a random manufacture request.",
                f"                capabilities: {capabilities_expression(int(capability_mask))},",
                "            },",
            ])
        lines.extend(["        ],"])
    lines.extend([
        "    ];",
        "    // Only the ten-entry outer index is owned; every definition below it",
        "    // remains borrowed static data.",
        "    let class_tables = CLASS_TABLES.to_vec();",
        "    ItemCatalog {",
        "        class_tables,",
        "        property_templates,",
        "        enchantment_definitions,",
        "        // Mutable names assigned by the player and by generated items.",
        "        name_slots: [",
    ])
    for index, name in enumerate(names):
        lines.append(f"            {rust_string(name)}, // Name slot {index}.")
    lines.extend([
        "        ]",
        "        .map(str::to_owned)",
        "        .to_vec(),",
        "        // Active fields created for the hero use property group 24.",
        "        hero_field_property_group: 24,",
        "        // Fields created for every other actor use property group 21.",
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
    action_names = {int(row[1]): decoded(row[2]).strip() or "unnamed action" for row in actions}
    lines = [
        "/// Build the master action/effect table and the spell and crafting indexes",
        "/// that refer into it.",
        "///",
        "/// A handler value is a stable selector into `runtime::dispatch`, never a",
        "/// process address. Every selector comment gives both its numeric ABI value",
        "/// and its semantic Rust name.",
        "pub fn type_catalog() -> TypeCatalog {",
        "    // Master definitions cover castable spells, lasting conditions, item",
        "    // actions, projectile behavior, and internal effect transformations.",
        "    let actions: &'static [ActionDefinition] = &[",
    ]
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
        lines.extend(rust_comments(
            "        ",
            f"Action {int(index):03}: {comment_text(name, 'unnamed action')}; "
            f"cost {action_cost} scheduler unit(s), {mana_cost} mana, spell tier {spell_level}; "
            f"{selector_explanation(int(handler))}.",
        ))
        lines.extend([
            "        ActionDefinition {",
            f"            name: {rust_string(name)},",
            f"            condition_text: {rust_string(condition)},",
            f"            action_cost: {action_cost},",
            f"            mana_cost: {mana_cost},",
            f"            spell_level: {spell_level},",
            f"            strength: {strength},",
            f"            handler: {handler}, // {selector_explanation(int(handler))}.",
            f"            glyph: {glyph}, // {glyph_explanation(int(glyph))}.",
            f"            on_creature_handler: {on_creature}, // {selector_explanation(int(on_creature))}.",
            f"            on_lying_handler: {on_lying}, // {selector_explanation(int(on_lying))}.",
            f"            always_handler: {always}, // {selector_explanation(int(always))}.",
            f"            amount_divisor: {amount_divisor},",
            f"            effect_kind: {effect_kind}, // {semantic_value_explanation('EFFECT', int(effect_kind))}.",
            f"            flags: {flags}, // {bitmask_explanation(int(flags), ACTION_FLAG_BITS)}.",
            f"            applicability: {application_value},",
            f"            expiry: {expiry_value},",
            f"            created_record_handler: {created_handler}, // {selector_explanation(int(created_handler))}.",
            "        },",
        ])
    lines.extend([
        "    ];",
        "    // Crafting policy is parallel to the action table: each entry says",
        "    // whether that action accepts no property, one property, or a pair.",
        "    let craft_attachments: &'static [CraftAttachmentKind] = &[",
    ])
    craft_names = {0: "Unsupported", 1: "Paired", 2: "Single"}
    for index in range(len(actions)):
        value = craft[index] if index < len(craft) else 0
        lines.append(
            f"        CraftAttachmentKind::{craft_names[value]}, // Action {index}: {comment_text(action_names.get(index, ''), 'unnamed action')}."
        )
    lines.extend([
        "    ];",
        "    TypeCatalog {",
        "        actions,",
        "        // Ordered action indexes written into generated divine spellbooks.",
        "        divine_spells: &[",
    ])
    for index in divine:
        lines.append(f"            {index}, // {comment_text(action_names[index], 'unnamed action')}.")
    lines.extend([
        "        ],",
        "        // Ordered action indexes written into generated arcane spellbooks.",
        "        arcane_spells: &[",
    ])
    for index in arcane:
        lines.append(f"            {index}, // {comment_text(action_names[index], 'unnamed action')}.")
    lines.extend([
        "        ],",
        "        craft_attachments,",
        "        // Runtime scratch coordinate; no recovered pointer alias is retained.",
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
    form_name_lookup = {int(row[1]): decoded(row[3]) for row in names}

    lines = [
        "/// Build actor names, concrete templates, species groupings, innate",
        "/// grants, advancement thresholds, and death prose.",
        "///",
        "/// Templates are defined once in `actor_templates` and then grouped into",
        "/// species by explicit ranges. Grant masks select stable entries from the",
        "/// eight tables documented below.",
        "pub fn bestiary_catalog() -> BestiaryCatalog {",
        "    // Optional form adjectives are ordered by minimum generation rank.",
        "    let name_entries: &'static [BestiaryNameEntry] = &[",
    ]
    for _, index, rank, encoded_name in names:
        name = decoded(encoded_name)
        lines.extend([
            f"        // Name {index}: {comment_text(name, 'empty')}.",
            f"        BestiaryNameEntry {{ name: {rust_string(name)}, rank: {rank} }},",
        ])
    lines.extend([
        "    ];",
        "",
        "    // Each template is one concrete monster form or human class. Attribute",
        "    // names are literal base values; actorsys applies level scaling later.",
        "    let actor_templates: &'static [ActorTemplate] = &[",
    ])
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
        lines.extend(rust_comments(
            "        ",
            f"Template {int(index):03}: {comment_text(name, 'unnamed creature')}; "
            f"hit points {dice_count}d{dice_faces} + {dice_base}; "
            f"awards {awarded_experience} EPS; {glyph_explanation(int(glyph))}.",
        ))
        lines.extend([
            "        ActorTemplate {",
            f"            name: {rust_string(name)},",
            "            // Eligible ranked prefixes/forms for generated descriptions.",
            "            form_name_indices: &[",
        ])
        for form_index in number_list(form_names):
            lines.append(
                f"                {form_index}, // {comment_text(form_name_lookup[form_index], 'empty form name')}."
            )
        lines.extend([
            "            ],",
            "            hit_dice: ActorTemplateHitDice {",
            f"                dice: Dice {{ count: {dice_count}, faces: {dice_faces}, base: {dice_base} }},",
            f"                experience: {awarded_experience},",
            "            },",
            "            attributes: ActorTemplateAttributes {",
            f"                glyph: {glyph}, // {glyph_explanation(int(glyph))}.",
            f"                armour: {armour}, shield: {shield},",
            f"                base_level: {base_level}, pace: {pace}, strength: {strength},",
            f"                intelligence: {intelligence}, agility: {agility}, wisdom: {wisdom},",
            f"                constitution: {constitution}, charisma: {charisma},",
            f"                to_hit: {to_hit}, damage: {damage}, armour_base: {armour_base},",
            f"                stealth_base: {stealth_base},",
            f"                modes: {modes}, // {bitmask_explanation(int(modes), ACTOR_MODE_BITS)}.",
            "            },",
            "            // Set bits select the same-numbered entry in grant tables one through six.",
            "            grant_masks: ActorGrantMasks {",
            "                tables: [",
        ])
        for table_index, mask in enumerate(masks, start=1):
            lines.append(
                f"                    {mask}, // Grant table {table_index}, entries {set_bit_indexes(mask)}."
            )
        lines.extend([
            "                ],",
            "            },",
            f"            traits: {int(traits) & 0xFFFF}, // {actor_traits_explanation(int(traits) & 0xFFFF)}.",
            f"            flags: {int(flags) & 0xFFFF}, // {actor_flags_explanation(int(flags) & 0xFFFF)}.",
            "        },",
        ])
    lines.extend([
        "    ];",
        "",
        "    // Species provide the first catalog index stored on an Actor; the",
        "    // variant index selects one template within the stated range.",
        "    let species = vec![",
    ])
    for _, index, encoded_name, metadata, start, count in species:
        name = decoded(encoded_name)
        if int(metadata) != 0:
            raise ValueError(f"unmodeled bestiary metadata for species {index}: {metadata}")
        lines.extend([
            f"        // Species {index}: {comment_text(name, 'unnamed species')}; templates {start} through {int(start) + int(count) - 1}.",
            "        ActorSpecies {",
            f"            name: {rust_string(name)},",
            f"            variants: &actor_templates[{start}..{int(start) + int(count)}],",
            "        },",
        ])
    lines.extend([
        "    ];",
        "",
        "    // Grant tables one through six are selected by ActorGrantMasks. Table",
        "    // seven is selected by the upper ActorTemplate::traits bits; table eight",
        "    // is selected by the low ActorTemplate::flags bits. Each selected entry",
        "    // creates the named effect kind/tag using its dispatch handler.",
        "    let grant_tables: &'static [&'static [ActorGrant]] = &[",
    ])
    for table in range(8):
        lines.extend([f"        // Grant table {table + 1} (stored index {table}).", "        &["])
        for _, _, index, kind, handler, tag in sorted(grants[table], key=lambda row: int(row[2])):
            lines.extend(rust_comments(
                "            ",
                f"Entry {index}: {semantic_value_explanation('EFFECT', int(kind) & 0xFFFF)}; "
                f"{selector_explanation(int(handler))}; "
                f"{semantic_value_explanation('TAG', int(tag) & 0xFFFF)}.",
            ))
            lines.append(
                "            ActorGrant { "
                f"effect: {catalog_effect(int(kind))}, handler: {handler}, tag: {int(tag) & 0xFFFF} "
                "},"
            )
        lines.extend(["        ],"])
    lines.extend([
        "    ];",
        "    BestiaryCatalog {",
        "        name_entries,",
        "        species,",
        "        grant_tables,",
        "        // Text fragments selected by relationship/alignment effects.",
        "        related_choices: &[",
    ])
    for _, index, value in related:
        lines.append(f"            {rust_string(decoded(value))}, // Choice {index}.")
    lines.extend([
        "        ],",
        "        // Base EPS thresholds indexed by human ActorVariant/class ID.",
        "        experience_requirements: &[",
    ])
    for _, index, value in experience:
        class_name = CHARACTER_CLASS_NAMES.get(int(index), "non-player/reserved class slot")
        lines.append(f"            {value}, // Class {index}: {class_name}.")
    lines.extend([
        "        ],",
        "        // Random sentence fragments appended to actor death messages.",
        "        death_phrases: &[",
    ])
    for _, index, value in deaths:
        lines.append(f"            {rust_string(decoded(value))}, // Phrase {index}.")
    lines.extend([
        "        ],",
        "        // Effect identities copied or linked while constructing related actors.",
        "        related_effects: &[",
    ])
    for _, index, value in effects:
        effect = int(value) & 0xFFFF
        lines.append(
            f"            {catalog_effect(effect)}, // Related effect {index}: {semantic_value_explanation('EFFECT', effect)}."
        )
    lines.extend(["        ],", "    }", "}", ""])
    return lines


def generate_menu(records: dict[str, list[list[str]]]) -> list[str]:
    labels = sorted(records["ML"], key=lambda row: int(row[1]))
    captions = sorted(records["MC"], key=lambda row: int(row[1]))
    routes = sorted(records["MR"], key=lambda row: int(row[1]))
    lines = [
        "/// Build the stable keyboard labels and equipment-slot routing tables used",
        "/// by inventory, equipment, spellbook, and conversation menus.",
        "pub fn menu_catalog() -> MenuCatalog {",
        "    MenuCatalog {",
        "        // Fifty-two selection keys: lower-case a-z followed by upper-case A-Z.",
        "        label_templates: &[",
    ]
    for _, index, value in labels:
        lines.append(f"            {rust_string(decoded(value))}, // Label {index}.")
    lines.extend([
        "        ],",
        "        // Player-facing captions indexed by the recovered equipment slot.",
        "        equipment_slot_captions: &[",
    ])
    for _, index, _, value in captions:
        lines.append(f"            {rust_string(decoded(value))}, // Slot {index}.")
    enabled = [("true" if int(row[2]) else "false", decoded(row[3])) for row in captions]
    lines.extend([
        "        ],",
        "        // Slots disabled here exist in the record layout but are not selectable.",
        "        equipment_slot_enabled: [",
    ])
    for index, (value, caption) in enumerate(enabled):
        lines.append(f"            {value}, // Slot {index}: {comment_text(caption, 'unnamed slot')}.")
    lines.extend([
        "        ],",
        "        // Wear-category route -> preferred slot and optional occupied-slot fallback.",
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
        "//! Complete native game-definition catalogs.",
        "//!",
        "//! This file contains data, not executable dumps: every initializer builds",
        "//! the semantic structures in `model.rs`. The four catalogs cover items and",
        "//! their generated properties, actions/spells/effects, actors and advancement,",
        "//! and menu/equipment metadata. Gameplay indexes these collections with the stable",
        "//! zero-based IDs printed in each entry comment.",
        "//!",
        "//! # Reading compact values",
        "//!",
        "//! * `Dice { count, faces, base }` means `count` rolls with `faces` sides plus",
        "//!   `base`; zero count/faces denotes a fixed value.",
        "//! * Handler integers are recovered table selectors. Their comments name the",
        "//!   exact typed `DefinitionHandler` variant used by native dispatch.",
        "//! * Effect kinds and tags are protocol IDs shared by saved records and rules.",
        "//!   Comments resolve every ID for which translated code has a confirmed name.",
        "//!   `CatalogEffect::Kind(id)` is direct; `CatalogEffect::Action(id)` refers",
        "//!   to an action definition without exposing the DOS high-bit packing.",
        "//! * Flags are combinable masks. Comments decode confirmed bits and explicitly",
        "//!   mark any remainder whose narrower meaning has not yet been recovered.",
        "//! * Glyphs are indexes in the original CP437/VGA character repertoire.",
        "//!",
        "//! # Provenance and regeneration",
        "//!",
        "//! `tools/dump_native_catalogs.sh` compiles the typed modern-C definitions and",
        "//! emits a delimiter-safe semantic stream. Regenerate this file with",
        "//! `nix develop path:.#modern64-c -c tools/generate_native_catalogs.py`.",
        "//! Edit the generator or the typed C definitions rather than hand-editing rows.",
        "//! The Rust game owns the resulting values and has no C linkage, serialized-memory",
        "//! view, pointer arithmetic, or runtime dependency on the generator.",
        "",
        "use crate::model::{",
        "    ActionApplicability, ActionDefinition, ActionExpiry, ActorGrant, ActorGrantMasks,",
        "    ActorSpecies, ActorTemplate, ActorTemplateAttributes, ActorTemplateHitDice,",
        "    BestiaryCatalog, BestiaryNameEntry, CatalogEffect, CraftAttachmentKind, Dice,",
        "    EnchantmentDefinition,",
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
        "        assert_eq!(items.class_tables.iter().flat_map(|kinds| kinds.iter()).count(), 97);",
        "        assert_eq!(items.class_tables.iter().flat_map(|kinds| kinds.iter()).map(|kind| kind.variants.len()).sum::<usize>(), 487);",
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
        "        assert_eq!(bestiary.grant_tables.iter().map(|table| table.len()).sum::<usize>(), 118);",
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
