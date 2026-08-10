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
from typing import Callable


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "crates/qmajik/src/catalogs.rs"
SYMBOL_OUTPUT = ROOT / "crates/qmajik/src/catalog_symbols.rs"
HANDLER_SOURCE = ROOT / "crates/qmajik/src/runtime/dispatch.rs"
RUST_SOURCE = ROOT / "crates/qmajik/src"
KNOWN_RECORDS = {
    "E", "P", "K", "V", "N", "A", "DIV", "ARC", "CRAFT", "BN", "BT",
    "BS", "BG", "BR", "BX", "BD", "BE", "ML", "MC", "MR",
}

# Action-definition flag bits confirmed by translated callers or catalog
# distribution. Regeneration fails if current data introduces another bit, so
# an anonymous mask can never silently enter the readable Rust catalogs.
ACTION_FLAG_BITS = [
    (1, "catalog marker used only by the wake-area action"),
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

ITEM_CATEGORY_BITS = [
    (1_024, "weapon-category marker"),
    (2_048, "two-handed"),
    (4_096, "readable"),
    (8_192, "quaffable"),
    (16_384, "wearable/edible according to item class"),
    (32_768, "wand-like item"),
]

ITEM_DESCRIPTOR_BITS = [
    (256, "uses weapon-damage dice"),
    (512, "uses armour/quality dice"),
    (1_024, "may be blessed or withholds automatic appraisal"),
    (2_048, "low byte is the quantity-die count"),
    (4_096, "stackable descriptor"),
    (8_192, "special-item catalog marker with no translated runtime reader"),
    (16_384, "fastens to another item or remains visible in a container"),
    (32_768, "anchors a pile or stops descriptor-effect traversal"),
]

CHARACTER_CLASS_NAMES = {
    0: "townsperson",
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
    16: "city guard",
    17: "shopkeeper",
    18: "master fighter",
    19: "master thief",
    20: "bishop",
    21: "samurai",
}

# Authoritative names for the closed live effect-record identity domain. This
# includes runtime-created records that do not occur in immutable catalog rows;
# keeping the names here makes catalog-symbol regeneration self-contained.
RECOVERED_EFFECT_NAMES = {
    0: "EFFECT_NONE",
    4: "EFFECT_ENCHANTMENT",
    9: "EFFECT_FIRE_RESISTANCE",
    10: "EFFECT_QUANTITY",
    11: "EFFECT_ITEM_FLIGHT",
    12: "EFFECT_ITEM_CHARGES",
    13: "EFFECT_MAGIC_MISSLE",
    26: "EFFECT_WANDERING",
    28: "EFFECT_ADJECTIVE",
    29: "EFFECT_GRIP_RESISTANCE",
    37: "EFFECT_CELL_LIGHT",
    38: "EFFECT_BLIND_MONSTER",
    42: "EFFECT_FEAR_RESISTANCE",
    45: "EFFECT_SUFFIX",
    48: "EFFECT_CHARM_MONSTER",
    50: "EFFECT_POISON_RESISTANCE",
    56: "EFFECT_FEAR",
    57: "EFFECT_TRUE_SIGHT",
    60: "EFFECT_SPOILED_ITEM",
    61: "EFFECT_POISON_FINISHER",
    62: "EFFECT_POISON_ITEM_COMPANION",
    63: "EFFECT_FLIGHT_TARGET",
    65: "EFFECT_COLD_RESISTANCE",
    66: "EFFECT_HAZARD_TRIGGER",
    68: "EFFECT_ACID_RESISTANCE",
    70: "EFFECT_GENERATED_FIELD_UPKEEP",
    71: "EFFECT_FIELD_POSITION",
    72: "EFFECT_FIELD_UPKEEP",
    73: "EFFECT_TIMED_HERO_MARKER",
    74: "EFFECT_STUNNED",
    75: "EFFECT_PARALYZED",
    76: "EFFECT_POISON",
    80: "EFFECT_LIGHTNING_RESISTANCE",
    83: "EFFECT_CONTAINER",
    84: "EFFECT_CLOSED_CONTAINER",
    85: "EFFECT_CONCEALED_ITEM",
    86: "EFFECT_HAZARD",
    87: "EFFECT_LOCK",
    88: "EFFECT_FOLLOWER_POSITION",
    89: "EFFECT_FOLLOWER_DURATION",
    91: "EFFECT_INVISIBILITY",
    92: "EFFECT_SEE_INVISIBLE",
    93: "EFFECT_WATER_BREATHING",
    94: "EFFECT_PARALYSIS_RECOVERY",
    98: "EFFECT_RESIST_SLEEP",
    101: "EFFECT_EXALTED_UNDEAD_TRAIT",
    109: "EFFECT_PARLEY_TEMPERAMENT",
    110: "EFFECT_STRENGTH",
    111: "EFFECT_DEXTERITY",
    112: "EFFECT_CONSTITUTION",
    113: "EFFECT_INTELLIGENCE",
    114: "EFFECT_WISDOM",
    115: "EFFECT_CHARISMA",
    120: "EFFECT_SPEED",
    125: "EFFECT_HOLY_AURA",
    126: "EFFECT_REVIVAL",
    127: "EFFECT_ACTOR_BLESSING",
    128: "EFFECT_ACTOR_CURSE",
    129: "EFFECT_FOLLOWER_BOND",
    130: "EFFECT_CELL_VALUE",
    131: "EFFECT_STUCK_TRAP",
    132: "EFFECT_SHOP_CREDIT",
    133: "EFFECT_SEE_THROUGH_WALLS",
    134: "EFFECT_STAT_DRAIN",
    135: "EFFECT_WALL_PASSAGE",
    136: "EFFECT_SHOPKEEPER_WATCH",
    137: "EFFECT_CONFUSION",
    138: "EFFECT_GROUP_TELEPORT",
    139: "EFFECT_SPIRIT",
    140: "EFFECT_FLY",
    141: "EFFECT_CORPSE_IDENTITY",
    142: "EFFECT_BROKEN",
    143: "EFFECT_AIRBORNE_HIT_PENALTY",
    144: "EFFECT_LEVITATE",
    145: "EFFECT_DOOR_GUARD",
    147: "EFFECT_ACTIVE_CELL_VALUE",
    148: "EFFECT_SECOND_NAME_OVERRIDE",
    149: "EFFECT_NAME_SLOT",
    150: "EFFECT_HALLUCINATION",
    151: "EFFECT_TIRED",
    152: "EFFECT_SILENCING_FIELD",
    153: "EFFECT_TO_HIT_BONUS",
    154: "EFFECT_DAMAGE_BONUS",
    155: "EFFECT_POWER_BONUS",
    156: "EFFECT_SILVER_VULNERABILITY",
    157: "EFFECT_PROTECT_FROM_GOOD",
    158: "EFFECT_PROTECT_FROM_EVIL",
    159: "EFFECT_IRON_VULNERABILITY",
    160: "EFFECT_WOOD_VULNERABILITY",
    161: "EFFECT_SHIELD_ENEMY",
    162: "EFFECT_AID_ENEMY",
    163: "EFFECT_VULNERABILITY",
    164: "EFFECT_UNHOLY_AURA",
    165: "EFFECT_CREATURE_TOUCH",
    166: "EFFECT_RUMOR_SOURCE",
    167: "EFFECT_TIME_TELLING_ITEM",
    168: "EFFECT_KNOWLEDGE",
    169: "EFFECT_FLEE_ACTION",
    170: "EFFECT_WEAKNESS",
    171: "EFFECT_CLUMSINESS",
    172: "EFFECT_SUCCUMING",
    173: "EFFECT_STUPIDITY",
    174: "EFFECT_IRRATIONALITY",
    175: "EFFECT_UGLINESS",
    176: "EFFECT_SLOWNESS",
    177: "EFFECT_FOG_CLOUD",
    1_034: "EFFECT_ARMOUR",
    1_051: "EFFECT_RESISTANCE_STAT",
    1_065: "EFFECT_MAP_FIELD",
    1_085: "EFFECT_CREATURE_DISGUISE",
    1_113: "EFFECT_ACTOR_REGENERATION_TICK",
    1_115: "EFFECT_SEE_IN_DARK",
    1_116: "EFFECT_BLOCKS_CELL",
    1_117: "EFFECT_CLOSED_DOOR_COLLISION",
}

RECOVERED_EFFECT_EXPLANATIONS = {
    80: (
        "lightning resistance: action 101 and the status panel both bind this "
        "record to Resist Lightning"
    ),
    101: (
        "catalog trait granted only to Exaulted Wraith and Death; no translated "
        "runtime branch reads it independently"
    ),
}

# These two high tags distinguish how an action-definition reference entered a
# live effect chain. Unlike event tags such as ON_WEAR, they group generated
# item properties and innate actor actions for equality/stacking checks.
RECOVERED_TAG_NAMES = {
    0: "TAG_NONE",
    1: "TAG_ALIGNMENT_AURA_CATALOG_FAMILY",
    1_001: "TAG_ON_WEAR",
    1_002: "TAG_ON_TAKE_OFF",
    1_003: "TAG_FASTENED_ITEM",
    1_004: "TAG_ON_PICK_UP",
    1_005: "TAG_ON_OPERATE",
    1_006: "TAG_DEPARTURE",
    1_008: "TAG_ENTITY_ARRIVAL",
    1_009: "TAG_ARRIVAL",
    1_010: "TAG_ITEM_PROPERTY_ACTION",
    1_011: "TAG_INNATE_ACTOR_ACTION",
    1_016: "TAG_ITEM_OPERATE",
    1_020: "TAG_ON_READ",
    1_021: "TAG_BEFORE_PICK_UP",
    1_022: "TAG_PRE_ACTION_PHASE",
    1_023: "TAG_ITEM_USE",
    1_026: "TAG_ITEM_IMPACT",
    1_029: "TAG_TOUCH_PRIMARY",
    1_030: "TAG_STRENGTH",
    1_032: "TAG_TO_HIT_BONUS",
    1_033: "TAG_DAMAGE_BONUS",
    1_034: "TAG_ARMOUR_OR_POWER",
    1_035: "TAG_TOUCH_SECONDARY",
    1_038: "TAG_TOUCH_RESISTANCE",
    1_040: "TAG_SEEING",
    1_041: "TAG_TARGET_TO_HIT_MODIFIER",
    1_042: "TAG_EFFECT_PROTECTION",
    1_043: "TAG_FIELD_UPKEEP",
    1_044: "TAG_ACTION_PHASE",
    1_047: "TAG_TAUGHT_SPELL",
    1_048: "TAG_PACE",
    1_049: "TAG_ITEM_RELEASE",
    1_051: "TAG_INTELLIGENCE",
    1_052: "TAG_ITEM_SHATTER",
    1_054: "TAG_DEXTERITY",
    1_118: "TAG_MAP_FIELD",
    1_119: "TAG_POST_TRIGGER",
    1_120: "TAG_WISDOM",
    1_121: "TAG_CONSTITUTION",
    1_122: "TAG_CHARISMA",
    1_124: "TAG_SPELL_LIBRARY",
}

RECOVERED_TAG_EXPLANATIONS = {
    0: "no trigger or query family (0)",
    1: (
        "alignment-aura catalog family (1), shared by innate holy-aura and "
        "unholy-aura grants; no translated rule compares it independently"
    ),
    1_010: "generated item-property action family (1010)",
    1_011: "innate actor-action family (1011)",
}

# These kinds overload the live `tag` word with an action-definition key whose
# text becomes an item's adjective or "of ..." suffix.
ACTION_NAME_TAG_EFFECTS = {28, 45}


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
        if path in (OUTPUT, SYMBOL_OUTPUT):
            continue
        for name, family, literal in declaration.findall(path.read_text(encoding="utf-8")):
            names[family][int(literal.replace("_", ""), 0)].add(name)
    return {
        family: {value: sorted(entries) for value, entries in values.items()}
        for family, values in names.items()
    }


SEMANTIC_VALUE_NAMES = semantic_value_names()


def screaming_snake(value: str) -> str:
    """Turn recovered prose or a Rust variant into a stable constant stem."""
    value = re.sub(r"([a-z0-9])([A-Z])", r"\1_\2", value)
    value = re.sub(r"[^A-Za-z0-9]+", "_", value).strip("_").upper()
    if not value:
        raise ValueError("catalog selector is missing a semantic name")
    return value


def rust_variant_name(symbol: str, prefix: str) -> str:
    """Convert one generated SCREAMING_SNAKE identity to a Rust enum variant."""
    stem = symbol.removeprefix(prefix)
    variant = "".join(part.title() for part in stem.lower().split("_") if part)
    if not variant:
        raise ValueError(f"catalog symbol {symbol!r} has no Rust enum name")
    if variant[0].isdigit():
        variant = "Value" + variant
    # Rust reserves these spellings even in type/variant position.
    if variant.lower() in {
        "as", "break", "const", "continue", "crate", "else", "enum", "extern",
        "false", "fn", "for", "if", "impl", "in", "let", "loop", "match", "mod",
        "move", "mut", "pub", "ref", "return", "self", "static", "struct", "super",
        "trait", "true", "type", "unsafe", "use", "where", "while", "async", "await",
        "dyn", "abstract", "become", "box", "do", "final", "macro", "override", "priv",
        "typeof", "unsized", "virtual", "yield", "try",
    }:
        variant += "Value"
    return variant


def unique_symbol_names(values: list[int], candidate: Callable[[int], str]) -> dict[int, str]:
    """Assign deterministic names and disambiguate colliding semantic stems."""
    result: dict[int, str] = {}
    owners: dict[str, int] = {}
    for value in sorted(set(values)):
        base = candidate(value)
        name = base
        if name in owners and owners[name] != value:
            name = f"{base}_ALTERNATE_{value}"
        owners[name] = value
        result[value] = name
    return result


class CatalogSymbols:
    """Named identities for protocol values referenced by generated catalogs."""

    def __init__(self, records: dict[str, list[list[str]]]) -> None:
        actions = sorted(records["A"], key=lambda row: int(row[1]))
        property_by_id = {int(row[1]): row for row in records["P"]}
        used_property_ids = {
            property_id
            for row in records["V"]
            for group in property_groups(row[18])
            for property_id in group
        }
        pending_properties = list(used_property_ids)
        while pending_properties:
            following = int(property_by_id[pending_properties.pop()][6])
            if following and following not in used_property_ids:
                used_property_ids.add(following)
                pending_properties.append(following)
        used_property_rows = [property_by_id[index] for index in sorted(used_property_ids)]

        used_grant_keys = {(6, 1)}
        for template in records["BT"]:
            for table, mask in enumerate(int(value) & 0xFFFF for value in template[24:30]):
                used_grant_keys.update((table, bit) for bit in set_bit_indexes(mask))
            traits = int(template[30]) & 0xFFFF
            flags = int(template[31]) & 0xFFFF
            used_grant_keys.update(
                (6, bit) for bit in (11, 13, 14, 15) if traits & (1 << bit)
            )
            used_grant_keys.update(
                (7, bit) for bit in range(6) if flags & (1 << bit)
            )
        visibility_grants = {(2, 3), (2, 4), (3, 12)}
        used_grant_rows = [
            row
            for row in records["BG"]
            if (int(row[1]), int(row[2])) in used_grant_keys - visibility_grants
        ]
        self.action_names = unique_symbol_names(
            [int(row[1]) for row in actions],
            lambda value: "ACTION_" + screaming_snake(
                decoded(actions[value][2]).strip()
                or decoded(actions[value][3]).strip()
                or HANDLER_NAMES[int(actions[value][8])]
            ),
        )
        self.applicability_names = {
            int(row[1]): f"{self.action_names[int(row[1])]}_CLEAR_MASK"
            for row in actions
            if int(row[8]) != 100 and int(row[16]) != 0
        }
        self.applicability_values = {
            int(row[1]): int(row[16])
            for row in actions
            if int(row[8]) != 100 and int(row[16]) != 0
        }
        self.used_action_values = {
            packed & 32_767
            for row, field in [
                *((row, 2) for row in used_property_rows),
                *((row, 3) for row in used_grant_rows),
                *((row, 2) for row in records["BE"]),
            ]
            for packed in [int(row[field]) & 0xFFFF]
            if packed & 32_768
        }
        self.used_action_values.update(number_list(records["DIV"][0][1]))
        self.used_action_values.update(number_list(records["ARC"][0][1]))
        # Every action definition now carries its named key directly. Emitting
        # the complete set makes declaration order irrelevant to lookups.
        self.used_action_values.update(int(row[1]) for row in actions)

        effect_values: list[int] = []
        tag_values: list[int] = []
        handler_values: list[int] = []
        for row in used_property_rows:
            packed = int(row[2]) & 0xFFFF
            if not packed & 32_768:
                effect_values.append(packed)
            tag = int(row[4]) & 0xFFFF
            if tag != 0 and (packed & 32_768 or packed not in ACTION_NAME_TAG_EFFECTS):
                tag_values.append(tag)
            handler_values.append(int(row[3]))
        for row in records["A"]:
            packed = int(row[14]) & 0xFFFF
            if packed & 32_768:
                self.used_action_values.add(packed & 32_767)
            else:
                effect_values.append(packed)
            handler_values.extend(int(row[index]) for index in (8, 10, 11, 12, 18))
        for row in used_grant_rows:
            packed = int(row[3]) & 0xFFFF
            if not packed & 32_768:
                effect_values.append(packed)
            handler_values.append(int(row[4]))
            tag = int(row[5]) & 0xFFFF
            if tag != 0:
                tag_values.append(tag)
        for row in records["BE"]:
            packed = int(row[2]) & 0xFFFF
            if not packed & 32_768:
                effect_values.append(packed)

        action_effect_names: dict[int, list[str]] = defaultdict(list)
        for row in actions:
            effect = int(row[14]) & 0xFFFF
            name = decoded(row[2]).strip()
            if name:
                action_effect_names[effect].append(name)

        def effect_candidate(value: int) -> str:
            known = SEMANTIC_VALUE_NAMES["EFFECT"].get(value)
            if known:
                return min(known, key=lambda name: (len(name), name))
            if value in RECOVERED_EFFECT_NAMES:
                return RECOVERED_EFFECT_NAMES[value]
            if action_effect_names.get(value):
                return "EFFECT_" + screaming_snake(action_effect_names[value][0])
            raise ValueError(f"effect kind {value} needs a semantic name")

        # Gameplay uses a few live-record identities that do not occur in the
        # immutable catalog rows. Keep them in the same generated enum so the
        # numeric protocol boundary remains centralized and reproducible.
        effect_values.extend(RECOVERED_EFFECT_NAMES)
        self.effect_names = unique_symbol_names(effect_values, effect_candidate)

        tag_contexts: dict[int, set[str]] = defaultdict(set)
        for row in used_property_rows:
            packed = int(row[2]) & 0xFFFF
            tag = int(row[4]) & 0xFFFF
            if tag == 0 or (not packed & 32_768 and packed in ACTION_NAME_TAG_EFFECTS):
                continue
            identity = (
                self.action_names[packed & 32_767]
                if packed & 32_768
                else self.effect_names[packed]
            )
            tag_contexts[tag].add(identity)
        for row in used_grant_rows:
            packed = int(row[3]) & 0xFFFF
            tag = int(row[5]) & 0xFFFF
            if tag == 0:
                continue
            identity = (
                self.action_names[packed & 32_767]
                if packed & 32_768
                else self.effect_names[packed]
            )
            tag_contexts[tag].add(identity)

        def tag_candidate(value: int) -> str:
            known = SEMANTIC_VALUE_NAMES["TAG"].get(value)
            if known:
                return min(known, key=lambda name: (len(name), name))
            if value in RECOVERED_TAG_NAMES:
                return RECOVERED_TAG_NAMES[value]
            contexts = sorted(tag_contexts[value], key=lambda name: (len(name), name))
            if contexts:
                stem = contexts[0].removeprefix("ACTION_").removeprefix("EFFECT_")
                return f"TAG_{stem}_FAMILY"
            return f"TAG_RECOVERED_FAMILY_{value}"

        # Zero and several runtime-only callback families are absent from the
        # catalog inputs but still belong to the same live effect-tag domain.
        tag_values.extend(RECOVERED_TAG_NAMES)
        self.tag_names = unique_symbol_names(tag_values, tag_candidate)
        self.tag_contexts = {
            value: sorted(contexts) for value, contexts in tag_contexts.items()
        }
        missing_handlers = sorted(set(handler_values) - HANDLER_NAMES.keys())
        if missing_handlers:
            raise ValueError(
                "handler selectors need semantic names: "
                + ", ".join(map(str, missing_handlers))
            )
        self.handler_names = {
            value: HANDLER_NAMES[value] for value in sorted(set(handler_values))
        }

    def effect(self, value: int) -> str:
        """Render a packed effect identity without exposing its high bit."""
        value &= 0xFFFF
        if value & 32_768:
            name = rust_variant_name(self.action_names[value & 32_767], "ACTION_")
            return f"CatalogEffect::Action(ActionId::{name}.id())"
        name = rust_variant_name(self.effect_names[value], "EFFECT_")
        return f"CatalogEffect::Kind(EffectKindId::{name}.id())"

    def action(self, value: int) -> str:
        name = rust_variant_name(self.action_names[value], "ACTION_")
        return f"ActionId::{name}.id()"

    def tag(self, value: int) -> str:
        """Render an ordinary family tag used by an immutable catalog row."""
        if value == 0:
            return "CatalogRecordTag::None"
        name = rust_variant_name(self.tag_names[value & 0xFFFF], "TAG_")
        return f"CatalogRecordTag::Family(EffectTagId::{name}.id())"

    def property_tag(self, packed_effect: int, value: int) -> str:
        """Render the tag word, including its item-name-reference overload."""
        packed_effect &= 0xFFFF
        if not packed_effect & 32_768 and packed_effect in ACTION_NAME_TAG_EFFECTS:
            name = rust_variant_name(self.action_names[value], "ACTION_")
            return f"CatalogRecordTag::ActionName(ActionId::{name}.id())"
        return self.tag(value)

    def handler(self, value: int) -> str:
        return f"DefinitionHandler::{self.handler_names[value]}.id()"

    def applicability(self, action_id: int) -> str:
        name = rust_variant_name(self.action_names[action_id], "ACTION_")
        return f"ActionId::{name}.clear_mask()"

    def module_source(self) -> str:
        """Emit the single documented numeric mapping boundary."""
        lines = [
            "//! Stable enum identities shared by catalogs and live gameplay records.",
            "//!",
            "//! Numeric values appear only at this protocol boundary. Most names are",
            "//! confirmed by translated gameplay code or player-facing action text.",
            "//! Every selector used by the current catalogs has a semantic variant.",
            "//! Regeneration fails when a new value lacks an evidence-backed name.",
            "",
            "use crate::model::{ActionDefinitionId, EffectKind, EffectTag, GameWord};",
            "",
            "/// Direct effect-record identities present in immutable catalog data.",
            "#[derive(Clone, Copy, Debug, Eq, PartialEq)]",
            "#[repr(u16)]",
            "pub(crate) enum EffectKindId {",
        ]
        for value, name in self.effect_names.items():
            variant = rust_variant_name(name, "EFFECT_")
            if value in RECOVERED_EFFECT_EXPLANATIONS:
                explanation = RECOVERED_EFFECT_EXPLANATIONS[value]
            elif value in RECOVERED_EFFECT_NAMES:
                explanation = (
                    f"{name.removeprefix('EFFECT_').replace('_', ' ').lower()} "
                    f"record kind ({value}), identified by its consuming handler"
                )
            elif value not in SEMANTIC_VALUE_NAMES["EFFECT"]:
                explanation = (
                    f"{name.removeprefix('EFFECT_').replace('_', ' ').lower()} "
                    f"record kind ({value}), named by the action definition that creates it"
                )
            else:
                explanation = semantic_value_explanation("EFFECT", value)
            lines.append(f"    /// {explanation}.")
            lines.append(f"    {variant} = {value},")
        lines.extend([
            "}",
            "",
            "impl EffectKindId {",
            "    /// Return the exact word stored in a live effect record.",
            "    pub(crate) const fn id(self) -> EffectKind {",
            "        self as EffectKind",
            "    }",
            "}",
            "",
            "/// Stable keys of definitions in the master action catalog.",
            "#[derive(Clone, Copy, Debug, Eq, PartialEq)]",
            "#[repr(u16)]",
            "pub(crate) enum ActionId {",
        ])
        for value in sorted(self.used_action_values):
            name = self.action_names[value]
            variant = rust_variant_name(name, "ACTION_")
            lines.append(f"    /// {name.removeprefix('ACTION_').replace('_', ' ').title()} (definition {value}).")
            lines.append(f"    {variant} = {value},")
        lines.extend([
            "}",
            "",
            "impl ActionId {",
            "    /// Return the exact key stored in a live action reference.",
            "    pub(crate) const fn id(self) -> ActionDefinitionId {",
            "        self as ActionDefinitionId",
            "    }",
            "",
            "    /// Pack this action identity into the high-bit form stored in live effect",
            "    /// records. Catalog data keeps the alternatives separate; this conversion",
            "    /// is only for mutable records that preserve the recovered representation.",
            "    pub(crate) const fn record_kind(self) -> EffectKind {",
            "        (1 << 15) | self.id()",
            "    }",
            "",
            "    /// Return the handler-specific word carried by this action's",
            "    /// applicability union, or zero when it carries no such word.",
            "    pub(crate) const fn clear_mask(self) -> GameWord {",
            "        match self {",
        ])
        for action_id, value in self.applicability_values.items():
            name = rust_variant_name(self.action_names[action_id], "ACTION_")
            lines.append(f"            Self::{name} => {value},")
        lines.extend([
            "            _ => 0,",
            "        }",
            "    }",
            "}",
            "",
            "/// Equality families used to trigger, query, replace, or stack effects.",
            "///",
            "/// A tag has no behavior by itself. Gameplay code compares it while",
            "/// walking effect chains; the selected handler gives the record behavior.",
            "/// Item adjective and suffix action-name references are absent here:",
            "/// `CatalogRecordTag` represents that separate use of the overloaded",
            "/// live-record word.",
            "#[derive(Clone, Copy, Debug, Eq, PartialEq)]",
            "#[repr(u16)]",
            "pub(crate) enum EffectTagId {",
        ])
        for value, name in self.tag_names.items():
            variant = rust_variant_name(name, "TAG_")
            contexts = self.tag_contexts.get(value, [])
            context_text = ", ".join(
                context.removeprefix("ACTION_").removeprefix("EFFECT_").replace("_", " ").lower()
                for context in contexts
            )
            semantic_family = name.removeprefix("TAG_").replace("_", " ").lower()
            explanation = RECOVERED_TAG_EXPLANATIONS.get(
                value,
                f"{semantic_family} trigger/query family ({value})",
            )
            lines.append(f"    /// {explanation}.")
            if context_text:
                lines.append(f"    /// Catalog contexts: {context_text}.")
            lines.append(f"    {variant} = {value},")
        lines.extend([
            "}",
            "",
            "impl EffectTagId {",
            "    /// Return the exact family word stored in a live effect record.",
            "    pub(crate) const fn id(self) -> EffectTag {",
            "        self as EffectTag",
            "    }",
            "}",
            "",
        ])
        return "\n".join(lines)


def selector_explanation(value: int) -> str:
    """Describe a definition-handler selector without hiding its stable ID."""
    return f"handler {value}: {HANDLER_NAMES[value]}"


def semantic_value_explanation(family: str, value: int) -> str:
    """Describe an effect kind or tag using names proven by translated code."""
    names = SEMANTIC_VALUE_NAMES[family].get(value)
    if names:
        return f"{family.lower()} {value}: {' / '.join(names)}"
    if family == "EFFECT" and value >= 0 and value & 32_768:
        return f"action definition {value & 32_767}"
    raise ValueError(f"{family.lower()} {value} needs a semantic explanation")


def bitmask_explanation(value: int, known_bits: list[tuple[int, str]]) -> str:
    """Decode known combinable bits and reject any anonymous remainder."""
    if value == 0:
        return "no flags set"
    meanings = [meaning for bit, meaning in known_bits if value & bit]
    known_mask = 0
    for bit, _ in known_bits:
        known_mask |= bit
    remainder = value & ~known_mask
    if remainder:
        raise ValueError(f"flag mask needs semantic names for bits {remainder:#06x}")
    return "; ".join(meanings)


def item_category_explanation(value: int) -> str:
    """Decode equipment-location bits and the named high item categories."""
    meanings = []
    equipment_names = [
        "ring", "armour", "cloak", "head", "neck", "hands", "feet",
        "wrist", "shield", "belt",
    ]
    equipment_slots = [
        equipment_names[index] for index in set_bit_indexes(value & 0x03FF, 10)
    ]
    if equipment_slots:
        meanings.append(f"wear location(s): {', '.join(equipment_slots)}")
    meanings.extend(meaning for bit, meaning in ITEM_CATEGORY_BITS if value & bit)
    known = 0x03FF | sum(bit for bit, _ in ITEM_CATEGORY_BITS)
    remainder = value & ~known
    if remainder:
        raise ValueError(
            f"item category mask needs semantic names for bits {remainder:#06x}"
        )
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
        raise ValueError(
            f"item descriptor mask needs semantic names for bits {remainder:#06x}"
        )
    return "; ".join(meanings) if meanings else "no item-generation flags"


def chained_union(type_name: str, names: list[str]) -> str:
    """Build a const-friendly union expression for a semantic flag newtype."""
    if not names:
        return f"{type_name}::NONE"
    expression = f"{type_name}::{names[0]}"
    for name in names[1:]:
        expression += f".union({type_name}::{name})"
    return expression


def item_category_expression(value: int) -> str:
    names = [
        name for index, name in enumerate([
            "RING", "ARMOUR", "CLOAK", "HEAD", "NECK", "HANDS", "FEET",
            "WRIST", "SHIELD", "BELT",
        ]) if value & (1 << index)
    ]
    names.extend(
        name for bit, name in [
            (1_024, "WEAPON"),
            (2_048, "TWO_HANDED"),
            (4_096, "READABLE"),
            (8_192, "QUAFFABLE"),
            (16_384, "WEARABLE_OR_EDIBLE"),
            (32_768, "WAND"),
        ] if value & bit
    )
    return chained_union("ItemCategoryFlags", names)


def item_descriptor_expression(value: int) -> str:
    names: list[str] = []
    quantity = value & 255
    expression = (
        f"ItemDescriptorFlags::quantity_dice({quantity})"
        if quantity else "ItemDescriptorFlags::NONE"
    )
    for bit, name in [
        (256, "HAS_DAMAGE_DICE"),
        (512, "HAS_ARMOUR_DICE"),
        (1_024, "MAY_BE_BLESSED_OR_WITHHOLDS_APPRAISAL"),
        (2_048, "HAS_QUANTITY_DICE"),
        (4_096, "STACKABLE"),
        (8_192, "SPECIAL_CATALOG_MARKER"),
        (16_384, "FASTENS_OR_LISTS_WHEN_CONTAINED"),
        (32_768, "ANCHORS_PILE_OR_STOPS_EFFECTS"),
    ]:
        if value & bit:
            names.append(name)
    for name in names:
        expression += f".union(ItemDescriptorFlags::{name})"
    return expression


def action_flags_expression(value: int) -> str:
    names = [
        name for bit, name in [
            (1, "WAKE_AREA_CATALOG_MARKER"),
            (2, "STACKS_AMOUNT"),
            (8, "SUPPRESSES_EVENT"),
            (16, "DRAWS_BOUNDARY"),
            (32, "QUADRUPLES_AMOUNT"),
            (64, "REDUCES_AMOUNT"),
            (128, "NEGATES_AMOUNT"),
            (256, "ZEROES_STRENGTH"),
            (512, "INVALIDATES_ACTORS"),
            (1_024, "INVALIDATES_TERRAIN"),
            (4_096, "UNIQUE"),
            (16_384, "MODIFIES_STATE"),
            (32_768, "MODIFIES_MODES"),
        ] if value & bit
    ]
    return chained_union("ActionDefinitionFlags", names)


def glyph_explanation(value: int) -> str:
    """Explain a VGA/CP437 glyph as both an index and a printable character."""
    if 32 <= value < 127:
        return f"CP437/ASCII glyph {value} ({chr(value)!r})"
    if value == 0:
        return "no travelling glyph"
    return f"CP437/VGA glyph index {value}"


TERRAIN_GLYPH_VARIANTS = {
    219: "Wall",
    242: "RubbleOne",
    243: "RubbleTwo",
    244: "RubbleThree",
    245: "RubbleFour",
    250: "Rubble",
}


def glyph_expression(value: int) -> str:
    """Use semantic names for the recovered terrain-glyph identities."""
    variant = TERRAIN_GLYPH_VARIANTS.get(value)
    return f"TerrainGlyph::{variant} as u8" if variant else str(value)


def property_magnitude_expression(effect_kind: int, magnitude: int) -> str:
    """Name glyph-valued concealed-item magnitudes; preserve other amounts."""
    variant = TERRAIN_GLYPH_VARIANTS.get(magnitude)
    if effect_kind == 85 and variant:
        return f"TerrainGlyph::{variant} as GameInt"
    return str(magnitude)


def rust_comments(indent: str, text: str, width: int = 100) -> list[str]:
    """Wrap an explanatory Rust line comment at a review-friendly width."""
    content_width = max(20, width - len(indent) - len("// "))
    return [f"{indent}// {line}" for line in textwrap.wrap(text, content_width)]


def set_bit_indexes(value: int, width: int = 16) -> list[int]:
    """Return the indexes of all set bits in a recovered mask."""
    return [index for index in range(width) if value & (1 << index)]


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


def generate_items(
    records: dict[str, list[list[str]]], symbols: CatalogSymbols
) -> list[str]:
    enchantments = sorted(records["E"], key=lambda row: int(row[1]))
    properties = sorted(records["P"], key=lambda row: int(row[1]))
    enchantment_by_id = {int(row[1]): row for row in enchantments}
    property_by_id = {int(row[1]): row for row in properties}
    kinds = {(int(row[1]), int(row[2])): row for row in records["K"]}
    variants: dict[tuple[int, int], list[list[str]]] = defaultdict(list)
    for row in records["V"]:
        variants[(int(row[1]), int(row[2]))].append(row)
    names = [""] * 40
    for row in records["N"]:
        names[int(row[1])] = decoded(row[2])

    referenced_enchantments = sorted({
        enchantment
        for row in records["V"]
        for enchantment in number_list(row[17])
    })
    referenced_properties = sorted({
        property_id
        for row in records["V"]
        for group in property_groups(row[18])
        for property_id in group
    })

    enchantment_names = {
        1: "ENCHANTMENT_IRON",
        2: "ENCHANTMENT_TIN",
        3: "ENCHANTMENT_STEEL",
        4: "ENCHANTMENT_MAP_FIELD_ESSENCE",
        7: "ENCHANTMENT_MAGIC_RANGE_ONE",
        8: "ENCHANTMENT_MAGIC_RANGE_TWO",
        9: "ENCHANTMENT_MAGIC_RANGE_THREE",
        10: "ENCHANTMENT_MAGIC_RANGE_FOUR",
        11: "ENCHANTMENT_MAGIC_RANGE_FIVE",
        12: "ENCHANTMENT_MAGIC_RANGE_SIX",
        13: "ENCHANTMENT_WOOD",
        19: "ENCHANTMENT_SILVER",
    }
    enchantment_explanations = {
        4: (
            "Map-field essence: its stored magnitude is the semantic MapField "
            "effect identity, so it is magical rather than a named material"
        ),
    }
    missing_enchantments = sorted(set(referenced_enchantments) - enchantment_names.keys())
    if missing_enchantments:
        raise ValueError(
            "enchantments need semantic names: "
            + ", ".join(map(str, missing_enchantments))
        )

    def property_chain(root: int) -> list[list[str]]:
        chain: list[list[str]] = []
        seen: set[int] = set()
        current = root
        while True:
            if current in seen:
                raise ValueError(f"property chain rooted at {root} contains a cycle")
            seen.add(current)
            row = property_by_id[current]
            chain.append(row)
            following = int(row[6])
            if following == 0:
                return chain
            current = following

    recipe_names: dict[int, str] = {}
    recipe_name_counts: dict[str, int] = defaultdict(int)
    for root in referenced_properties:
        first = property_by_id[root]
        packed_effect = int(first[2]) & 0xFFFF
        if packed_effect & 32_768:
            effect_stem = symbols.action_names[packed_effect & 32_767].removeprefix("ACTION_")
        else:
            effect_stem = symbols.effect_names[packed_effect].removeprefix("EFFECT_")
        handler_stem = screaming_snake(symbols.handler_names[int(first[3])])
        base = f"PROPERTY_{effect_stem}"
        if handler_stem != "NO_OPERATION":
            base += f"_{handler_stem}"
        occurrence = recipe_name_counts[base]
        recipe_name_counts[base] += 1
        if occurrence:
            base += f"_ALTERNATIVE_{chr(ord('A') + occurrence - 1)}"
        recipe_names[root] = base

    lines = [
        "/// Built-in material or magic enchantments available during item manufacture.",
        "#[derive(Clone, Copy, Debug, Eq, PartialEq)]",
        "enum ItemEnchantment {",
    ]
    for enchantment_id in referenced_enchantments:
        name = enchantment_names[enchantment_id]
        variant = rust_variant_name(name, "ENCHANTMENT_")
        description = enchantment_explanations.get(
            enchantment_id,
            name.removeprefix("ENCHANTMENT_").replace("_", " ").title(),
        )
        lines.append(
            f"    /// {description} (recovered enchantment {enchantment_id})."
        )
        lines.append(f"    {variant},")
    lines.extend([
        "}",
        "",
        "impl ItemEnchantment {",
        "    /// Expand this identity into the magnitude and quality roll used by manufacture.",
        "    const fn definition(self) -> EnchantmentDefinition {",
        "        match self {",
    ])
    for enchantment_id in referenced_enchantments:
        _, _, magnitude, count, faces, base = enchantment_by_id[enchantment_id]
        variant = rust_variant_name(enchantment_names[enchantment_id], "ENCHANTMENT_")
        lines.extend([
            f"            Self::{variant} => EnchantmentDefinition {{",
            f"                magnitude: {magnitude},",
            f"                dice: Dice {{ count: {count}, faces: {faces}, base: {base} }},",
            "            },",
        ])
    lines.extend([
        "        }",
        "    }",
        "}",
        "",
        "/// Named generated-property alternatives referenced by item variants.",
        "#[derive(Clone, Copy, Debug, Eq, PartialEq)]",
        "enum ItemProperty {",
    ])
    for root in referenced_properties:
        recipe_name = recipe_names[root]
        variant = rust_variant_name(recipe_name, "PROPERTY_")
        chain = property_chain(root)
        lines.append(
            f"    /// {recipe_name.removeprefix('PROPERTY_').replace('_', ' ').title()}: "
            f"{len(chain)} attached effect record(s)."
        )
        lines.append(f"    {variant},")
    lines.extend([
        "}",
        "",
        "impl ItemProperty {",
        "    /// Expand this semantic property into its complete attached effect chain.",
        "    const fn recipe(self) -> PropertyRecipe {",
        "        match self {",
    ])
    for root in referenced_properties:
        recipe_name = recipe_names[root]
        variant = rust_variant_name(recipe_name, "PROPERTY_")
        chain = property_chain(root)
        # An inline const gives the recipe array static storage. Ordinary
        # temporary promotion deliberately rejects arrays containing const-fn
        # calls, even though every field is compile-time data.
        lines.append(f"            Self::{variant} => const {{ &[")
        for row in chain:
            _, _, kind, handler, tag, magnitude, _ = row
            lines.extend([
                "                GenerationTemplate {",
                f"                    effect: {symbols.effect(int(kind))},",
                f"                    into_handler: {symbols.handler(int(handler))},",
                f"                    into_tag: {symbols.property_tag(int(kind), int(tag))},",
                f"                    magnitude: {property_magnitude_expression(int(kind), int(magnitude))},",
                "                },",
            ])
        lines.append("            ] },")
    lines.extend([
        "        }",
        "    }",
        "}",
        "",
        "/// Build item families, concrete variants, and the property recipes used",
        "/// by `worldsys::manufacture_item`.",
        "///",
        "/// Variants contain their enchantments and property alternatives directly;",
        "/// there are no numeric references into parallel definition tables.",
        "pub fn item_catalog() -> ItemCatalog {",
        "    // Portable items are addressed as class -> kind -> variant. Each class",
        "    // is keyed explicitly, so declaration order cannot retarget a live record. A kind",
        "    // supplies the shared map glyph and semantic capabilities; a variant",
        "    // supplies the concrete name, rolls, value, rank, categories, and behavior.",
        "    const CLASSES: &[ItemClassDefinition] = &[",
    ])

    class_comments = [
        "corpses", "general items", "weapons", "armour", "restricted magic",
        "secondary weapons", "secondary armour", "treasure", "traps",
        "terrain and fixtures",
    ]
    class_names = [
        "Corpses", "GeneralItems", "Weapons", "Armour", "RestrictedMagic",
        "SecondaryWeapons", "SecondaryArmour", "Treasure", "Traps",
        "TerrainAndFixtures",
    ]
    for item_class, class_name in enumerate(class_comments):
        lines.extend([
            f"        // Class {item_class}: {class_name}.",
            "        ItemClassDefinition {",
            f"            class: ItemClass::{class_names[item_class]},",
            "            kinds: &[",
        ])
        class_kinds = sorted(
            (key, row) for key, row in kinds.items() if key[0] == item_class
        )
        for (_, kind_index), row in class_kinds:
            _, _, _, glyph, random_variant_limit, capability_mask, encoded_name = row
            kind_name = decoded(encoded_name)
            if not kind_name.strip():
                raise ValueError(
                    f"item class {item_class} kind {kind_index} needs a semantic name"
                )
            lines.extend([
                f"            // Kind {kind_index}: {comment_text(kind_name, kind_name)}.",
                "            ItemKind {",
                f"                glyph: {glyph_expression(int(glyph))}, // {glyph_explanation(int(glyph))}.",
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
                if not variant_name.strip():
                    raise ValueError(
                        f"item class {item_class} kind {kind_index} variant "
                        f"{variant_index} needs a semantic name"
                    )
                enchantment_ids = number_list(enchantment_list)
                variant_groups = property_groups(groups)
                descriptor_flags = int(flags)
                # The shareware image has the complete sapphire definition and
                # a thirteen-sapphire ending predicate, but never makes the
                # sapphire wearable/fastenable. The Rust full campaign restores
                # that missing connection while leaving the DOS tables intact.
                restored_quest_sapphire = (
                    item_class == 7 and kind_index == 1 and int(variant_index) == 7
                )
                if restored_quest_sapphire:
                    # Each sapphire must remain a separate chain follower. The
                    # recovered generic gem descriptor is stackable, which
                    # would otherwise collapse all thirteen into one item.
                    descriptor_flags = (descriptor_flags & ~4_096) | 16_384
                lines.extend(rust_comments(
                    "                    ",
                    f"Variant {variant_index}: {comment_text(variant_name, variant_name)}; "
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
                    f"                        appearance: {appearance}, // Unidentified picture/appearance selector.",
                    "                        // Material/magic alternatives available to manufacture.",
                ])
                if enchantment_ids:
                    lines.append("                        enchantments: &[")
                    for enchantment in enchantment_ids:
                        variant = rust_variant_name(enchantment_names[enchantment], "ENCHANTMENT_")
                        lines.append(f"                            ItemEnchantment::{variant}.definition(),")
                    lines.append("                        ],")
                else:
                    lines.append("                        enchantments: &[],")
                lines.append("                        // Each group is one random choice among named recipes.")
                if variant_groups:
                    lines.append("                        property_groups: &[")
                    for group in variant_groups:
                        lines.append("                            &[")
                        for property_index in group:
                            variant = rust_variant_name(recipe_names[property_index], "PROPERTY_")
                            lines.append(f"                                ItemProperty::{variant}.recipe(),")
                        lines.append("                            ],")
                    lines.append("                        ],")
                else:
                    lines.append("                        property_groups: &[],")
                lines.extend([
                    f"                        categories: {item_category_expression(int(categories))}, // {item_category_explanation(int(categories))}.",
                    f"                        flags: {item_descriptor_expression(descriptor_flags)}, // {item_descriptor_explanation(descriptor_flags)}.",
                    "                    },",
                ])
            lines.extend([
                "                ],",
                f"                random_variant_limit: {random_variant_limit}, // Leading variants eligible for a random manufacture request.",
                f"                capabilities: {capabilities_expression(int(capability_mask))},",
                "            },",
            ])
        lines.extend(["            ],", "        },"])
    lines.extend([
        "    ];",
        "    ItemCatalog {",
        "        classes: CLASSES,",
        "        // Mutable names assigned by the player and by generated items.",
        "        name_slots: [",
    ])
    for index, name in enumerate(names):
        lines.append(f"            {rust_string(name)}, // Name slot {index}.")
    lines.extend([
        "        ]",
        "        .map(str::to_owned)",
        "        .to_vec(),",
        "    }",
        "}",
        "",
    ])
    return lines


def generate_actions(
    records: dict[str, list[list[str]]], symbols: CatalogSymbols
) -> list[str]:
    actions = sorted(records["A"], key=lambda row: int(row[1]))
    divine = number_list(records["DIV"][0][1])
    arcane = number_list(records["ARC"][0][1])
    craft = number_list(records["CRAFT"][0][1])
    action_names = {
        int(row[1]): decoded(row[2]).strip() or "no-operation sentinel"
        for row in actions
    }
    craft_names = {0: "Unsupported", 1: "Paired", 2: "Single"}
    lines = [
        "/// Build the keyed master action/effect table and the ordered spell lists",
        "/// that refer to it.",
        "///",
        "/// A handler value is a stable selector into `runtime::dispatch`, never a",
        "/// process address. Every selector comment gives both its numeric ABI value",
        "/// and its semantic Rust name.",
        "pub fn type_catalog() -> TypeCatalog {",
        "    // Master definitions cover castable spells, lasting conditions, item",
        "    // actions, projectile behavior, and internal effect transformations.",
        "    const ACTIONS: &[ActionDefinition] = &[",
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
                else f"ActionApplicability::ClearMask({symbols.applicability(int(index))})"
            )
            expiry_value = (
                "ActionExpiry::None"
                if int(expiry) == 0
                else f"ActionExpiry::DurationScale({int(expiry)})"
            )
        lines.extend(rust_comments(
            "        ",
            f"Action {int(index):03}: {comment_text(name, 'no-operation sentinel')}; "
            f"cost {action_cost} scheduler unit(s), {mana_cost} mana, spell tier {spell_level}; "
            f"{selector_explanation(int(handler))}.",
        ))
        lines.extend([
            "        ActionDefinition {",
            f"            id: {symbols.action(int(index))},",
            f"            name: {rust_string(name)},",
            f"            condition_text: {rust_string(condition)},",
            f"            action_cost: {action_cost},",
            f"            mana_cost: {mana_cost},",
            f"            spell_level: {spell_level},",
            f"            strength: {strength},",
            f"            handler: {symbols.handler(int(handler))},",
            f"            glyph: {glyph_expression(int(glyph))}, // {glyph_explanation(int(glyph))}.",
            f"            on_creature_handler: {symbols.handler(int(on_creature))},",
            f"            on_lying_handler: {symbols.handler(int(on_lying))},",
            f"            always_handler: {symbols.handler(int(always))},",
            f"            amount_divisor: {amount_divisor},",
            f"            effect_kind: {symbols.effect(int(effect_kind))},",
            f"            flags: {action_flags_expression(int(flags))}, // {bitmask_explanation(int(flags), ACTION_FLAG_BITS)}.",
            f"            applicability: {application_value},",
            f"            expiry: {expiry_value},",
            f"            created_record_handler: {symbols.handler(int(created_handler))},",
            f"            craft_attachment: CraftAttachmentKind::{craft_names[craft[int(index)] if int(index) < len(craft) else 0]},",
            "        },",
        ])
    lines.extend([
        "    ];",
        "    TypeCatalog {",
        "        actions: ACTIONS,",
        "        // Ordered action keys written into generated divine spellbooks.",
        "        divine_spells: const { &[",
    ])
    for index in divine:
        lines.append(f"            {symbols.action(index)}, // {comment_text(action_names[index], 'no-operation sentinel')}.")
    lines.extend([
        "        ] },",
        "        // Ordered action keys written into generated arcane spellbooks.",
        "        arcane_spells: const { &[",
    ])
    for index in arcane:
        lines.append(f"            {symbols.action(index)}, // {comment_text(action_names[index], 'no-operation sentinel')}.")
    lines.extend([
        "        ] },",
        "        // Runtime scratch coordinate; no recovered pointer alias is retained.",
        "        positioned_effect_origin: Position::default(),",
        "    }",
        "}",
        "",
    ])
    return lines


def generate_bestiary(
    records: dict[str, list[list[str]]], symbols: CatalogSymbols
) -> list[str]:
    """Generate direct species/template data with no mask or index indirection."""
    names = sorted(records["BN"], key=lambda row: int(row[1]))
    templates = sorted(records["BT"], key=lambda row: int(row[1]))
    species = sorted(records["BS"], key=lambda row: int(row[1]))
    grant_lookup = {
        (int(row[1]), int(row[2])): row
        for row in records["BG"]
    }
    form_name_lookup = {int(row[1]): row for row in names}

    advancement_class_names = [
        "Townsperson", "Fighter", "Mage", "Ranger", "Knight",
        "Assassin", "Monk", "Illusionist", "Necromancer", "Alchemist",
        "Rogue", "Thief", "Priest", "Ninja", "Druid", "Paladin",
        "CityGuard", "Shopkeeper", "MasterFighter",
        "MasterThief", "Bishop", "Samurai",
    ]
    temperament_names = {
        1: "NeutralGood",
        2: "ChaoticGood",
        3: "LawfulNeutral",
        4: "TrueNeutral",
        5: "ChaoticNeutral",
        6: "LawfulEvil",
        7: "NeutralEvil",
        8: "ChaoticEvil",
    }
    species_kind_names = [
        "Human", "Mold", "Animal", "Undead", "Lich", "Vampire", "Wraith",
        "Demon", "Devil", "Ghost", "Insect", "Dragon", "Giant", "Orc",
        "Goblin", "Frog", "Fairy", "CarnivorousPlant", "Troll", "Jelly",
        "Elemental", "Angel", "Fish",
    ]
    temperament_choice_names = [
        "LawfulGood", "NeutralGood", "ChaoticGood", "LawfulNeutral",
        "TrueNeutral", "ChaoticNeutral", "LawfulEvil", "NeutralEvil",
        "ChaoticEvil",
    ]

    def actor_modes_expression(value: int) -> str:
        modes = [
            (1, "NEVER_NOTICES"),
            (2, "REJECTS_RECRUITING"),
            (4, "SHOP_RESTRICTED"),
            (16, "FLYING"),
            (32, "LEVITATED"),
            (64, "SCANS_FLOOR"),
            (128, "CANNOT_SEE"),
        ]
        known_mask = sum(bit for bit, _ in modes)
        if value & ~known_mask:
            raise ValueError(
                f"actor mode mask needs semantic names for bits {value & ~known_mask:#06x}"
            )
        selected = [f"ActorModes::{name}" for bit, name in modes if value & bit]
        return "ActorModes::NONE" if not selected else f"ActorModes({' | '.join(selected)})"

    def temperament_expression(flags: int) -> str:
        temperament = (flags >> 12) & 15
        if temperament == 0:
            return "TemperamentProfile::Timid"
        if temperament == 9:
            return "TemperamentProfile::Random"
        if temperament == 10:
            return "TemperamentProfile::MostlyTimid"
        return f"TemperamentProfile::Fixed(ActorTemperament::{temperament_names[temperament]})"

    def grant_expression(table: int, index: int) -> str:
        visibility_grants = {
            (2, 3): "ActorTemplateGrant::SeesHidden",
            (2, 4): "ActorTemplateGrant::Hidden",
            (3, 12): "ActorTemplateGrant::SeesThroughWalls",
        }
        if (table, index) in visibility_grants:
            return visibility_grants[(table, index)]
        _, _, _, effect, handler, tag = grant_lookup[(table, index)]
        return (
            "ActorTemplateGrant::Effect(ActorGrant { "
            f"effect: {symbols.effect(int(effect))}, "
            f"handler: {symbols.handler(int(handler))}, "
            f"tag: {symbols.tag(int(tag))} "
            "})"
        )

    def selected_grants(masks: list[int], traits: int, flags: int) -> list[str]:
        result = [
            grant_expression(table, bit)
            for table, mask in enumerate(masks)
            for bit in set_bit_indexes(mask)
        ]
        result.extend(
            grant_expression(6, bit)
            for bit in (11, 13, 14, 15)
            if traits & (1 << bit)
        )
        result.extend(
            grant_expression(7, bit)
            for bit in range(6)
            if flags & (1 << bit)
        )
        return result

    def emit_template(row: list[str], indent: str) -> list[str]:
        if len(row) != 32:
            raise ValueError(
                f"actor template record has {len(row)} fields, expected 32: {row[:4]}"
            )
        (
            _, template_index, encoded_name, form_names,
            dice_count, dice_faces, dice_base, awarded_experience,
            glyph, armour, shield, base_level, pace, strength, intelligence,
            agility, wisdom, constitution, charisma, to_hit, damage,
            armour_base, stealth_base, modes,
            grant_1, grant_2, grant_3, grant_4, grant_5, grant_6,
            traits, flags,
        ) = row
        name = decoded(encoded_name)
        if not name.strip():
            raise ValueError(f"actor template {template_index} needs a semantic name")
        traits_value = int(traits) & 0xFFFF
        flags_value = int(flags) & 0xFFFF
        masks = [
            int(value) & 0xFFFF
            for value in (grant_1, grant_2, grant_3, grant_4, grant_5, grant_6)
        ]
        form_ids = number_list(form_names)
        grants = selected_grants(masks, traits_value, flags_value)
        result = rust_comments(
            indent,
            f"{comment_text(name, name)}: hit points "
            f"{dice_count}d{dice_faces} + {dice_base}; awards {awarded_experience} EPS; "
            f"{glyph_explanation(int(glyph))}.",
        )
        result.extend([
            f"{indent}ActorTemplate {{",
            f"{indent}    name: {rust_string(name)},",
        ])
        if form_ids:
            result.append(f"{indent}    form_names: &[")
            for form_index in form_ids:
                _, _, rank, encoded_form_name = form_name_lookup[form_index]
                result.append(
                    f"{indent}        BestiaryNameEntry {{ "
                    f"name: {rust_string(decoded(encoded_form_name))}, rank: {rank} "
                    "},"
                )
            result.append(f"{indent}    ],")
        else:
            result.append(f"{indent}    form_names: &[],")
        result.extend([
            f"{indent}    hit_dice: ActorTemplateHitDice {{",
            f"{indent}        dice: Dice {{ count: {dice_count}, faces: {dice_faces}, base: {dice_base} }},",
            f"{indent}        experience: {awarded_experience},",
            f"{indent}    }},",
            f"{indent}    attributes: ActorTemplateAttributes {{",
            f"{indent}        glyph: {glyph_expression(int(glyph))}, // {glyph_explanation(int(glyph))}.",
            f"{indent}        armour: {armour}, shield: {shield},",
            f"{indent}        base_level: {base_level}, pace: {pace}, strength: {strength},",
            f"{indent}        intelligence: {intelligence}, agility: {agility}, wisdom: {wisdom},",
            f"{indent}        constitution: {constitution}, charisma: {charisma},",
            f"{indent}        to_hit: {to_hit}, damage: {damage}, armour_base: {armour_base},",
            f"{indent}        stealth_base: {stealth_base},",
            f"{indent}        modes: {actor_modes_expression(int(modes))},",
            f"{indent}    }},",
            f"{indent}    generation: ActorGeneration {{",
            f"{indent}        level_scaled: {str(bool(traits_value & 1)).lower()},",
            f"{indent}        equipped: {str(bool(traits_value & 4)).lower()},",
            f"{indent}        special_equipment: {str(bool(traits_value & 2)).lower()},",
            f"{indent}        divine_library: {str(bool(traits_value & 8)).lower()},",
            f"{indent}        arcane_library: {str(bool(traits_value & 16)).lower()},",
            f"{indent}        extra_pack_members: {(flags_value & 0x0C00) >> 10},",
            f"{indent}        temperament: {temperament_expression(flags_value)},",
            f"{indent}    }},",
        ])
        if grants:
            result.append(f"{indent}    grants: &[")
            for grant in grants:
                result.append(f"{indent}        {grant},")
            result.append(f"{indent}    ],")
        else:
            result.append(f"{indent}    grants: &[],")
        result.append(f"{indent}}},")
        return result

    lines = [
        "/// Build actor names, concrete templates, species groupings, innate",
        "/// grants, advancement thresholds, and death prose.",
        "///",
        "/// Each species owns direct readable templates. Each template lists its",
        "/// ranked form names, generation policy, and innate grants explicitly; no",
        "/// parallel name indexes, bit masks, or grant-table indexes remain.",
        "pub fn bestiary_catalog() -> BestiaryCatalog {",
        "    // Each named species owns one static variant slice.",
    ]
    species_constants: dict[int, str] = {}
    species_name_counts: dict[str, int] = defaultdict(int)
    for _, species_index, encoded_name, metadata, start, count in species:
        if int(metadata) != 0:
            raise ValueError(f"unmodeled bestiary metadata for {decoded(encoded_name)}: {metadata}")
        base = f"{screaming_snake(decoded(encoded_name))}_VARIANTS"
        occurrence = species_name_counts[base]
        species_name_counts[base] += 1
        constant = base if not occurrence else f"{base}_ALTERNATIVE_{chr(ord('A') + occurrence - 1)}"
        species_constants[int(species_index)] = constant
        lines.append(f"    const {constant}: &[ActorTemplate] = &[")
        for template in templates[int(start):int(start) + int(count)]:
            lines.extend(emit_template(template, "        "))
        lines.append("    ];")
    lines.extend(["", "    const SPECIES: &[ActorSpecies] = &["])
    for _, species_index, encoded_name, _, _, _ in species:
        lines.extend([
            "        ActorSpecies {",
            f"            kind: ActorSpeciesKind::{species_kind_names[int(species_index)]},",
            f"            name: {rust_string(decoded(encoded_name))},",
            f"            variants: {species_constants[int(species_index)]},",
            "        },",
        ])
    special_grant = grant_lookup[(6, 1)]
    lines.extend([
        "    ];",
        "    BestiaryCatalog {",
        f"        global_form_name: {rust_string(decoded(form_name_lookup[27][3]))},",
        "        species: SPECIES,",
        "        // Extra effect applied by the special-equipment outfit branch.",
        "        special_equipment_grant: ActorGrant {",
        f"            effect: {symbols.effect(int(special_grant[3]))},",
        f"            handler: {symbols.handler(int(special_grant[4]))},",
        f"            tag: {symbols.tag(int(special_grant[5]))},",
        "        },",
        "        // Alignment text keyed by temperament rather than an implicit ordinal.",
        "        temperament_descriptions: &[",
    ])
    for _, index, value in sorted(records["BR"], key=lambda row: int(row[1])):
        lines.append(
            "            TemperamentDescription { "
            f"temperament: ActorTemperament::{temperament_choice_names[int(index)]}, "
            f"text: {rust_string(decoded(value))} "
            "},"
        )
    lines.extend([
        "        ],",
        "        // Base EPS thresholds keyed by human class identity.",
        "        experience_requirements: &[",
    ])
    for _, index, value in sorted(records["BX"], key=lambda row: int(row[1])):
        class_name = CHARACTER_CLASS_NAMES[int(index)]
        lines.append(
            "            ClassExperienceRequirement { "
            f"class: AdvancementClass::{advancement_class_names[int(index)]}, base: {value} "
            f"}}, // {class_name}."
        )
    lines.extend(["        ],", "        death_phrases: &["])
    for _, _, value in sorted(records["BD"], key=lambda row: int(row[1])):
        lines.append(f"            {rust_string(decoded(value))},")
    lines.extend(["        ],", "        related_effects: const { &["])
    for _, _, value in sorted(records["BE"], key=lambda row: int(row[1])):
        lines.append(f"            {symbols.effect(int(value))},")
    lines.extend(["        ] },", "    }", "}", ""])
    return lines


def generate_menu(records: dict[str, list[list[str]]]) -> list[str]:
    labels = sorted(records["ML"], key=lambda row: int(row[1]))
    captions = sorted(records["MC"], key=lambda row: int(row[1]))
    routes = sorted(records["MR"], key=lambda row: int(row[1]))
    route_by_id = {int(row[1]): row for row in routes}
    slot_names = [
        "RightHand", "LeftHand", "ShieldArm", "Belt", "Head", "Neck",
        "Hands", "Feet", "RightWrist", "LeftWrist", "RightRingFinger",
        "RightIndexFinger", "LeftRingFinger", "LeftIndexFinger", "Armour",
        "Cloak",
    ]
    category_names = [
        "Ring", "Armour", "Cloak", "Head", "Neck", "Hands", "Feet",
        "Wrist", "Shield", "Belt",
    ]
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
        "        // Player-facing definitions keyed by semantic equipment slot.",
        "        equipment_slots: &[",
    ])
    for _, index, enabled, value in captions:
        lines.extend([
            "            EquipmentSlotDefinition {",
            f"                slot: EquipmentSlot::{slot_names[int(index)]},",
            f"                caption: {rust_string(decoded(value))},",
            f"                accepts_fasteners: {str(bool(int(enabled))).lower()},",
            "            },",
        ])
    lines.extend([
        "        ],",
        "        // Wear categories name their complete preferred/fallback slot sequence.",
        "        equipment_routes: &[",
    ])
    for category, category_name in enumerate(category_names):
        cursor = category
        visited: set[int] = set()
        slots: list[int] = []
        while True:
            if cursor in visited:
                raise ValueError(f"equipment route {category_name} contains a cycle")
            visited.add(cursor)
            _, _, slot, fallback = route_by_id[cursor]
            slots.append(int(slot))
            if int(fallback) == 0:
                break
            cursor = int(fallback)
        slot_expression = ", ".join(
            f"EquipmentSlot::{slot_names[slot]}" for slot in slots
        )
        lines.append(
            "            EquipmentSlotRoute { "
            f"category: WearCategory::{category_name}, slots: &[{slot_expression}] "
            "},"
        )
    lines.extend(["        ],", "    }", "}", ""])
    return lines


def generate(records: dict[str, list[list[str]]], symbols: CatalogSymbols) -> str:
    lines = [
        "//! Complete native game-definition catalogs.",
        "//!",
        "//! This file contains data, not executable dumps: every initializer builds",
        "//! the semantic structures in `model.rs`. The four catalogs cover items and",
        "//! their generated properties, actions/spells/effects, actors and advancement,",
        "//! and menu/equipment metadata. Definitions use semantic keys and direct nested",
        "//! values rather than indexes into unrelated parallel arrays.",
        "//!",
        "//! # Reading compact values",
        "//!",
        "//! * `Dice { count, faces, base }` means `count` rolls with `faces` sides plus",
        "//!   `base`; zero count/faces denotes a fixed value.",
        "//! * Handlers use the `DefinitionHandler` enum variant selected by native",
        "//!   dispatch.",
        "//! * Effect kinds, action definitions, tags, item enchantments, and property",
        "//!   recipes use enums. Their numeric representations appear only at the",
        "//!   recovered data boundary. Every current value has an evidence-backed name;",
        "//!   regeneration fails rather than emitting an anonymous selector.",
        "//! * The live effect `tag` word is overloaded. Ordinary values select an event",
        "//!   or equality family; adjective and suffix records instead hold an action key",
        "//!   whose text is displayed as part of the item's name. `CatalogRecordTag`",
        "//!   makes that distinction explicit here.",
        "//!   `CatalogEffect::Kind(key)` is direct; `CatalogEffect::Action(key)` refers",
        "//!   to an action definition without exposing the DOS high-bit packing.",
        "//! * Flags are combinable masks. Comments decode every current semantic bit;",
        "//!   regeneration rejects anonymous selector, name, handler, or mask values.",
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
        "    ActionApplicability, ActionDefinition, ActionDefinitionFlags, ActionExpiry,",
        "    ActorGeneration, ActorGrant, ActorModes, ActorSpecies, ActorSpeciesKind,",
        "    ActorTemperament, ActorTemplate, ActorTemplateAttributes,",
        "    ActorTemplateGrant, ActorTemplateHitDice, AdvancementClass, BestiaryCatalog,",
        "    BestiaryNameEntry, CatalogEffect, CatalogRecordTag, ClassExperienceRequirement, CraftAttachmentKind, Dice,",
        "    EnchantmentDefinition, EquipmentSlot, EquipmentSlotDefinition, EquipmentSlotRoute,",
        "    GameInt, GameState, GenerationTemplate, ItemCatalog, ItemCategoryFlags, ItemClass,",
        "    ItemClassDefinition, ItemDescriptorFlags, ItemKind, ItemKindCapabilities, ItemVariant,",
        "    MenuCatalog, Position, PropertyRecipe, TemperamentDescription, TemperamentProfile,",
        "    TerrainGlyph, TypeCatalog, WearCategory,",
        "};",
        "use crate::catalog_symbols::*;",
        "use crate::runtime::dispatch::DefinitionHandler;",
        "",
    ]
    lines.extend(generate_items(records, symbols))
    lines.extend(generate_actions(records, symbols))
    lines.extend(generate_bestiary(records, symbols))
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
        "        assert_eq!(items.classes.len(), 10);",
        "        assert_eq!(items.classes.iter().flat_map(|class| class.kinds.iter()).count(), 97);",
        "        assert_eq!(items.classes.iter().flat_map(|class| class.kinds.iter()).map(|kind| kind.variants.len()).sum::<usize>(), 487);",
        "        assert_eq!(items.name_slots.len(), 40);",
        "",
        "        let actions = type_catalog();",
        "        assert_eq!(actions.actions.len(), 177);",
        "        assert!(actions.actions.windows(2).all(|pair| pair[0].id < pair[1].id));",
        "        assert_eq!(actions.required_action(ActionId::MagicMapping.id()).name, \" magic mapping\");",
        "",
        "        let bestiary = bestiary_catalog();",
        "        assert_eq!(bestiary.species.len(), 23);",
        "        assert_eq!(bestiary.species.iter().map(|species| species.variants.len()).sum::<usize>(), 247);",
        "        assert_eq!(bestiary.experience_requirements.len(), 22);",
        "        assert_eq!(bestiary.experience_requirement(AdvancementClass::Fighter.actor_variant()), Some(20));",
        "        assert_eq!(bestiary.required_species(ActorSpeciesKind::Dragon as u8).name, \"Dragon\");",
        "",
        "        let menu = menu_catalog();",
        "        assert_eq!(menu.label_templates.len(), 52);",
        "        assert_eq!(menu.equipment_slots.len(), 16);",
        "        assert_eq!(menu.equipment_routes.len(), 10);",
        "        assert_eq!(menu.equipment_route(WearCategory::Ring).unwrap().slots[0], EquipmentSlot::RightRingFinger);",
        "    }",
        "",
        "    #[test]",
        "    fn overlapping_item_capabilities_are_explicit() {",
        "        let items = item_catalog();",
        "        let tools = &items.kinds(ItemClass::GeneralItems as u8)[23].capabilities;",
        "        assert!(tools.contains(ItemKindCapabilities::LOCK_TOOL));",
        "        assert!(tools.contains(ItemKindCapabilities::DIGGING_TOOL));",
        "        let fountain = &items.kinds(ItemClass::GeneralItems as u8)[20].capabilities;",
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
    symbols = CatalogSymbols(records)
    OUTPUT.write_text(generate(records, symbols), encoding="utf-8")
    SYMBOL_OUTPUT.write_text(symbols.module_source(), encoding="utf-8")
    subprocess.run(
        ["rustfmt", "--edition", "2021", str(OUTPUT), str(SYMBOL_OUTPUT)],
        check=True,
    )
    print(OUTPUT.relative_to(ROOT))
    print(SYMBOL_OUTPUT.relative_to(ROOT))


if __name__ == "__main__":
    main()
