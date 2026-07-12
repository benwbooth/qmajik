//! Item definition table, decoded from MAJIK.EXE (far-ptr table flat 0x44C67).
//! 11-byte records: glyph +0, name +1, stride-33 descriptor +5, value +9. From
//! the descriptor: category +0x1d (0x1000 scroll/0x2000 potion/0x4000 food/0x8000
//! wand; 0xC00 weapon; low 0x3FF worn slot). The connected-melee weapon dice are
//! kept separately as recovered stride-33 rows (`+0x0e` base, `+0x0a` count,
//! `+0x0c` limit). Most entries are generated; the small death-remains subset
//! is named from the descriptor dump in `tools/dump_descriptor_table.py`.

mod descriptor_names;

use descriptor_names::ITEM_DESCRIPTOR_NAMES;

/// How an item is used (from descriptor category word +0x1d).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ItemUse {
    Wear,
    Wield,
    Read,
    Quaff,
    Eat,
    Zap,
    Misc,
}

/// One item definition: glyph, name, value, category, use-kind, and a legacy
/// coarse combat value still used by simplified armor/status bridges.
#[derive(Debug, Clone, Copy)]
pub struct ItemDef {
    pub glyph: u8,
    pub name: &'static str,
    pub value: u16,
    pub category: u16,
    pub use_kind: ItemUse,
    pub combat_value: i16,
}

/// Descriptor dice consumed by the connected-melee helper via `041d:1753`:
/// `base + count * one_to(limit)`, with the original zero-limit shortcut.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DescriptorDamageDice {
    pub base: u16,
    pub count: i16,
    pub limit: u16,
}

impl DescriptorDamageDice {
    pub const fn fixed(value: u16) -> Self {
        Self {
            base: value,
            count: 0,
            limit: 0,
        }
    }
}

/// Death-remains descriptors from item group 0, subcategory 0 in the
/// `40ae:4187` descriptor table. Death cleanup accepts variants 0, 1, 2, 3, 4,
/// and 7; variants 5 and 6 are present in the table but rerolled by the original
/// remains helper.
#[derive(Debug, Clone, Copy)]
pub struct DeathRemainsItemDef {
    pub glyph: u8,
    pub name: &'static str,
}

pub const DEATH_REMAINS_ITEM_DEFS: [DeathRemainsItemDef; 8] = [
    DeathRemainsItemDef {
        glyph: 0x2c,
        name: "corpse",
    },
    DeathRemainsItemDef {
        glyph: 0x2c,
        name: "bloody stump",
    },
    DeathRemainsItemDef {
        glyph: 0x2c,
        name: "rotted corpse",
    },
    DeathRemainsItemDef {
        glyph: 0x2c,
        name: "eyeball",
    },
    DeathRemainsItemDef {
        glyph: 0x2c,
        name: "ripped up arm",
    },
    DeathRemainsItemDef {
        glyph: 0x2c,
        name: "monster leg",
    },
    DeathRemainsItemDef {
        glyph: 0x2c,
        name: "torn up monster part",
    },
    DeathRemainsItemDef {
        glyph: 0x2c,
        name: "burnt monster tail",
    },
];

const NO_DESCRIPTOR_DAMAGE_DICE: &[DescriptorDamageDice] = &[DescriptorDamageDice::fixed(0)];

const WEAPON_DESCRIPTOR_DAMAGE_DICE: &[&[DescriptorDamageDice]] = &[
    &[
        DescriptorDamageDice {
            base: 1,
            count: 1,
            limit: 5,
        },
        DescriptorDamageDice {
            base: 0,
            count: 1,
            limit: 5,
        },
        DescriptorDamageDice {
            base: 0,
            count: 1,
            limit: 6,
        },
        DescriptorDamageDice {
            base: 1,
            count: 1,
            limit: 6,
        },
        DescriptorDamageDice {
            base: 1,
            count: 2,
            limit: 5,
        },
        DescriptorDamageDice {
            base: 1,
            count: 2,
            limit: 6,
        },
        DescriptorDamageDice {
            base: 0,
            count: 3,
            limit: 8,
        },
        DescriptorDamageDice {
            base: 2,
            count: 3,
            limit: 8,
        },
    ],
    &[
        DescriptorDamageDice {
            base: 0,
            count: 1,
            limit: 3,
        },
        DescriptorDamageDice {
            base: 0,
            count: 1,
            limit: 3,
        },
        DescriptorDamageDice {
            base: 0,
            count: 1,
            limit: 4,
        },
        DescriptorDamageDice {
            base: 1,
            count: 1,
            limit: 4,
        },
        DescriptorDamageDice {
            base: 2,
            count: 1,
            limit: 4,
        },
        DescriptorDamageDice {
            base: 2,
            count: 1,
            limit: 4,
        },
        DescriptorDamageDice {
            base: 1,
            count: 1,
            limit: 5,
        },
    ],
    &[
        DescriptorDamageDice {
            base: 0,
            count: 1,
            limit: 5,
        },
        DescriptorDamageDice {
            base: 1,
            count: 1,
            limit: 5,
        },
        DescriptorDamageDice {
            base: 0,
            count: 2,
            limit: 6,
        },
        DescriptorDamageDice {
            base: 1,
            count: 2,
            limit: 8,
        },
        DescriptorDamageDice {
            base: 1,
            count: 2,
            limit: 6,
        },
    ],
    &[
        DescriptorDamageDice {
            base: 1,
            count: 2,
            limit: 6,
        },
        DescriptorDamageDice {
            base: 1,
            count: 2,
            limit: 7,
        },
    ],
    &[
        DescriptorDamageDice {
            base: 2,
            count: 2,
            limit: 7,
        },
        DescriptorDamageDice {
            base: 2,
            count: 2,
            limit: 7,
        },
    ],
    &[
        DescriptorDamageDice {
            base: 0,
            count: 2,
            limit: 6,
        },
        DescriptorDamageDice {
            base: 2,
            count: 2,
            limit: 6,
        },
        DescriptorDamageDice {
            base: 10,
            count: 10,
            limit: 10,
        },
        DescriptorDamageDice {
            base: 5,
            count: 5,
            limit: 10,
        },
    ],
    &[
        DescriptorDamageDice {
            base: 0,
            count: 1,
            limit: 5,
        },
        DescriptorDamageDice {
            base: 1,
            count: 1,
            limit: 6,
        },
        DescriptorDamageDice {
            base: 2,
            count: 1,
            limit: 6,
        },
        DescriptorDamageDice {
            base: 1,
            count: 2,
            limit: 6,
        },
        DescriptorDamageDice {
            base: 5,
            count: 5,
            limit: 5,
        },
    ],
    &[DescriptorDamageDice {
        base: 0,
        count: 0,
        limit: 0,
    }],
    &[
        DescriptorDamageDice {
            base: 1,
            count: 1,
            limit: 5,
        },
        DescriptorDamageDice {
            base: 1,
            count: 2,
            limit: 4,
        },
        DescriptorDamageDice {
            base: 2,
            count: 1,
            limit: 4,
        },
        DescriptorDamageDice {
            base: 2,
            count: 1,
            limit: 5,
        },
        DescriptorDamageDice {
            base: 2,
            count: 2,
            limit: 4,
        },
    ],
];

pub fn item_descriptor_damage_dice(
    kind: u8,
    variant: u8,
    descriptor_index: u8,
) -> Option<DescriptorDamageDice> {
    let variants = match kind {
        2 | 5 => WEAPON_DESCRIPTOR_DAMAGE_DICE.get(variant as usize).copied(),
        _ => None,
    }?;
    variants.get(descriptor_index as usize).copied()
}

pub fn item_descriptor_name(kind: u8, variant: u8, descriptor_index: u8) -> Option<&'static str> {
    ITEM_DESCRIPTOR_NAMES
        .get(kind as usize)?
        .get(variant as usize)?
        .get(descriptor_index as usize)
        .copied()
}

pub fn item_descriptor_variant_count(kind: u8, variant: u8) -> u8 {
    let count = ITEM_DESCRIPTOR_NAMES
        .get(kind as usize)
        .and_then(|group| group.get(variant as usize))
        .map(|descriptors| descriptors.len())
        .unwrap_or(NO_DESCRIPTOR_DAMAGE_DICE.len());
    count.min(u8::MAX as usize) as u8
}

/// General carried/placed item groups indexed by kind 0..=9 (the original's
/// `40ae:4187` far-ptr table has TEN groups). Group 0 record 0 is the
/// death-remains row (also exposed as [`DEATH_REMAINS_ITEM_DEFS`]); group 9
/// holds the map fixtures: fungi, plants, floor/wall records, DOORS (r4),
/// down features (r5: downstairs..manhole cover), up features (r6), junk
/// (r7), and rubble (r9) — dumped by `tools/dump_group9.py`.
pub const ITEM_GROUPS: [&[ItemDef]; 10] = [
    &[ItemDef {
        glyph: 0x2c,
        name: "corpse",
        value: 0,
        category: 0x4000,
        use_kind: ItemUse::Eat,
        combat_value: 0,
    }],
    &[
        // kind 1
        ItemDef {
            glyph: 0x3d,
            name: "ring",
            value: 4,
            category: 0x0001,
            use_kind: ItemUse::Wear,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3d,
            name: "bracelet",
            value: 4,
            category: 0x0080,
            use_kind: ItemUse::Wear,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3d,
            name: "necklace",
            value: 6,
            category: 0x0010,
            use_kind: ItemUse::Wear,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x22,
            name: "amulet",
            value: 3,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x22,
            name: "brooch",
            value: 4,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x22,
            name: "feather",
            value: 7,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3d,
            name: "earring",
            value: 3,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x2d,
            name: "rod",
            value: 2,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x2d,
            name: "wand",
            value: 1,
            category: 0x8000,
            use_kind: ItemUse::Zap,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x2f,
            name: "staff",
            value: 1,
            category: 0x8000,
            use_kind: ItemUse::Zap,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
            category: 0x1000,
            use_kind: ItemUse::Read,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "book",
            value: 6,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "rune",
            value: 4,
            category: 0x1000,
            use_kind: ItemUse::Read,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "tablet",
            value: 5,
            category: 0x1000,
            use_kind: ItemUse::Read,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x21,
            name: "potion",
            value: 9,
            category: 0x2000,
            use_kind: ItemUse::Quaff,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x21,
            name: "bottle",
            value: 6,
            category: 0x2000,
            use_kind: ItemUse::Quaff,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x2c,
            name: "food",
            value: 12,
            category: 0x4000,
            use_kind: ItemUse::Eat,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x7b,
            name: "cover",
            value: 6,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x29,
            name: "lite",
            value: 4,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x26,
            name: "chest",
            value: 6,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x30,
            name: "fountain",
            value: 6,
            category: 0x2000,
            use_kind: ItemUse::Quaff,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x31,
            name: "throne",
            value: 4,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x2a,
            name: "orb",
            value: 7,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x5d,
            name: "tool",
            value: 6,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x2c,
            name: "pill",
            value: 5,
            category: 0x4000,
            use_kind: ItemUse::Eat,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
            category: 0x1000,
            use_kind: ItemUse::Read,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
            category: 0x1000,
            use_kind: ItemUse::Read,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
            category: 0x1000,
            use_kind: ItemUse::Read,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
            category: 0x1000,
            use_kind: ItemUse::Read,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x2c,
            name: "fungus",
            value: 5,
            category: 0x4000,
            use_kind: ItemUse::Eat,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3b,
            name: "plant",
            value: 6,
            category: 0x4000,
            use_kind: ItemUse::Eat,
            combat_value: 0,
        },
    ],
    &[
        // kind 2
        ItemDef {
            glyph: 0x7c,
            name: "sword",
            value: 8,
            category: 0x0400,
            use_kind: ItemUse::Wield,
            combat_value: 7,
        },
        ItemDef {
            glyph: 0x7c,
            name: "knife",
            value: 7,
            category: 0x0400,
            use_kind: ItemUse::Wield,
            combat_value: 8,
        },
        ItemDef {
            glyph: 0x7c,
            name: "axe",
            value: 5,
            category: 0x0400,
            use_kind: ItemUse::Wield,
            combat_value: 12,
        },
        ItemDef {
            glyph: 0x5c,
            name: "poleaxe",
            value: 2,
            category: 0x0c00,
            use_kind: ItemUse::Wield,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x5c,
            name: "polearm",
            value: 2,
            category: 0x0c00,
            use_kind: ItemUse::Wield,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x25,
            name: "hammer",
            value: 4,
            category: 0x0c00,
            use_kind: ItemUse::Wield,
            combat_value: 14,
        },
        ItemDef {
            glyph: 0x25,
            name: "mace",
            value: 5,
            category: 0x0400,
            use_kind: ItemUse::Wield,
            combat_value: 12,
        },
        ItemDef {
            glyph: 0x25,
            name: "stave",
            value: 1,
            category: 0x0c00,
            use_kind: ItemUse::Wield,
            combat_value: 8,
        },
        ItemDef {
            glyph: 0x28,
            name: "missle",
            value: 5,
            category: 0x0400,
            use_kind: ItemUse::Wield,
            combat_value: 8,
        },
    ],
    &[
        // kind 3
        ItemDef {
            glyph: 0x5b,
            name: "boots",
            value: 7,
            category: 0x0040,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
        ItemDef {
            glyph: 0x5b,
            name: "pair of gloves",
            value: 6,
            category: 0x0020,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
        ItemDef {
            glyph: 0x5b,
            name: "helm",
            value: 7,
            category: 0x0008,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
        ItemDef {
            glyph: 0x5b,
            name: "shield",
            value: 6,
            category: 0x0100,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
        ItemDef {
            glyph: 0x5b,
            name: "armor",
            value: 7,
            category: 0x0002,
            use_kind: ItemUse::Wear,
            combat_value: 3,
        },
        ItemDef {
            glyph: 0x5b,
            name: "overcoat",
            value: 6,
            category: 0x0004,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
        ItemDef {
            glyph: 0x5b,
            name: "girdle",
            value: 3,
            category: 0x0200,
            use_kind: ItemUse::Wear,
            combat_value: 2,
        },
        ItemDef {
            glyph: 0x5b,
            name: "pair of glasses",
            value: 2,
            category: 0x0008,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
    ],
    &[
        // kind 4
        ItemDef {
            glyph: 0x3d,
            name: "ring",
            value: 4,
            category: 0x0001,
            use_kind: ItemUse::Wear,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3d,
            name: "bracelet",
            value: 4,
            category: 0x0080,
            use_kind: ItemUse::Wear,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3d,
            name: "necklace",
            value: 6,
            category: 0x0010,
            use_kind: ItemUse::Wear,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x22,
            name: "amulet",
            value: 3,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x22,
            name: "brooch",
            value: 4,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x22,
            name: "feather",
            value: 7,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3d,
            name: "earring",
            value: 3,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
            category: 0x1000,
            use_kind: ItemUse::Read,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "book",
            value: 6,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "rune",
            value: 4,
            category: 0x1000,
            use_kind: ItemUse::Read,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x3f,
            name: "tablet",
            value: 5,
            category: 0x1000,
            use_kind: ItemUse::Read,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x21,
            name: "potion",
            value: 9,
            category: 0x2000,
            use_kind: ItemUse::Quaff,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x21,
            name: "bottle",
            value: 6,
            category: 0x2000,
            use_kind: ItemUse::Quaff,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x7b,
            name: "cover",
            value: 6,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x30,
            name: "fountain",
            value: 6,
            category: 0x2000,
            use_kind: ItemUse::Quaff,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x31,
            name: "throne",
            value: 4,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x2c,
            name: "pill",
            value: 5,
            category: 0x4000,
            use_kind: ItemUse::Eat,
            combat_value: 0,
        },
    ],
    &[
        // kind 5
        ItemDef {
            glyph: 0x7c,
            name: "sword",
            value: 8,
            category: 0x0400,
            use_kind: ItemUse::Wield,
            combat_value: 7,
        },
        ItemDef {
            glyph: 0x7c,
            name: "knife",
            value: 7,
            category: 0x0400,
            use_kind: ItemUse::Wield,
            combat_value: 8,
        },
        ItemDef {
            glyph: 0x7c,
            name: "axe",
            value: 5,
            category: 0x0400,
            use_kind: ItemUse::Wield,
            combat_value: 12,
        },
        ItemDef {
            glyph: 0x5c,
            name: "poleaxe",
            value: 2,
            category: 0x0c00,
            use_kind: ItemUse::Wield,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x5c,
            name: "polearm",
            value: 2,
            category: 0x0c00,
            use_kind: ItemUse::Wield,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x25,
            name: "hammer",
            value: 4,
            category: 0x0c00,
            use_kind: ItemUse::Wield,
            combat_value: 14,
        },
        ItemDef {
            glyph: 0x25,
            name: "mace",
            value: 5,
            category: 0x0400,
            use_kind: ItemUse::Wield,
            combat_value: 12,
        },
        ItemDef {
            glyph: 0x25,
            name: "stave",
            value: 1,
            category: 0x0c00,
            use_kind: ItemUse::Wield,
            combat_value: 8,
        },
        ItemDef {
            glyph: 0x28,
            name: "missle",
            value: 5,
            category: 0x0400,
            use_kind: ItemUse::Wield,
            combat_value: 8,
        },
    ],
    &[
        // kind 6
        ItemDef {
            glyph: 0x5b,
            name: "pair of boots",
            value: 7,
            category: 0x0040,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
        ItemDef {
            glyph: 0x5b,
            name: "pair of gloves",
            value: 6,
            category: 0x0020,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
        ItemDef {
            glyph: 0x5b,
            name: "helm",
            value: 7,
            category: 0x0008,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
        ItemDef {
            glyph: 0x5b,
            name: "shield",
            value: 6,
            category: 0x0100,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
        ItemDef {
            glyph: 0x5b,
            name: "armor",
            value: 7,
            category: 0x0002,
            use_kind: ItemUse::Wear,
            combat_value: 3,
        },
        ItemDef {
            glyph: 0x5b,
            name: "overcoat",
            value: 6,
            category: 0x0004,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
        ItemDef {
            glyph: 0x5b,
            name: "girdle",
            value: 3,
            category: 0x0200,
            use_kind: ItemUse::Wear,
            combat_value: 2,
        },
        ItemDef {
            glyph: 0x5b,
            name: "pair of glasses",
            value: 2,
            category: 0x0008,
            use_kind: ItemUse::Wear,
            combat_value: 1,
        },
    ],
    &[
        // kind 7
        ItemDef {
            glyph: 0x2a,
            name: "stone",
            value: 9,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x2a,
            name: "gem",
            value: 11,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
        ItemDef {
            glyph: 0x24,
            name: "some coins",
            value: 10,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
    ],
    &[
        // kind 8
        ItemDef {
            glyph: 0x5e,
            name: "trap",
            value: 2,
            category: 0x0000,
            use_kind: ItemUse::Misc,
            combat_value: 0,
        },
    ],
    &[
        ItemDef { glyph: 0x2c, name: "ickey fungus", value: 0, category: 0x4000, use_kind: ItemUse::Eat, combat_value: 0 },
        ItemDef { glyph: 0x3b, name: "cactus", value: 0, category: 0x4000, use_kind: ItemUse::Eat, combat_value: 0 },
        ItemDef { glyph: 0xfa, name: "floor", value: 0, category: 0, use_kind: ItemUse::Misc, combat_value: 0 },
        ItemDef { glyph: 0xdb, name: "wall", value: 0, category: 0, use_kind: ItemUse::Misc, combat_value: 0 },
        ItemDef { glyph: 0xcd, name: "paneled door", value: 0, category: 0, use_kind: ItemUse::Misc, combat_value: 0 },
        ItemDef { glyph: 0x3e, name: "downstairs", value: 0, category: 0, use_kind: ItemUse::Misc, combat_value: 0 },
        ItemDef { glyph: 0x3c, name: "upstairs", value: 0, category: 0, use_kind: ItemUse::Misc, combat_value: 0 },
        ItemDef { glyph: 0x3a, name: "broken stick", value: 0, category: 0, use_kind: ItemUse::Misc, combat_value: 0 },
        ItemDef { glyph: 0xdb, name: "wall", value: 0, category: 0, use_kind: ItemUse::Misc, combat_value: 0 },
        ItemDef { glyph: 0x82, name: "pile of rubble", value: 0, category: 0, use_kind: ItemUse::Misc, combat_value: 0 },
    ],
];

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn weapon_descriptor_variant_counts_match_recovered_subtables() {
        assert_eq!(item_descriptor_variant_count(2, 0), 8);
        assert_eq!(item_descriptor_variant_count(2, 1), 7);
        assert_eq!(item_descriptor_variant_count(2, 5), 4);
        assert_eq!(item_descriptor_variant_count(5, 6), 5);
        assert_eq!(item_descriptor_variant_count(3, 0), 7);
    }

    #[test]
    fn descriptor_names_match_recovered_rows() {
        assert_eq!(item_descriptor_name(1, 0, 0), Some("jeweled ring"));
        assert_eq!(item_descriptor_name(1, 2, 5), Some("garlic necklace"));
        assert_eq!(item_descriptor_name(2, 5, 2), Some("Thor's hammer"));
        assert_eq!(item_descriptor_name(3, 4, 4), Some("plate mail"));
        assert_eq!(item_descriptor_name(7, 1, 10), Some("GOD'S JEWEL"));
        assert_eq!(item_descriptor_name(8, 0, 2), None);
    }

    #[test]
    fn weapon_descriptor_damage_dice_match_recovered_rows() {
        assert_eq!(
            item_descriptor_damage_dice(2, 0, 0),
            Some(DescriptorDamageDice {
                base: 1,
                count: 1,
                limit: 5,
            })
        );
        assert_eq!(
            item_descriptor_damage_dice(2, 5, 2),
            Some(DescriptorDamageDice {
                base: 10,
                count: 10,
                limit: 10,
            })
        );
        assert_eq!(
            item_descriptor_damage_dice(2, 3, 1),
            Some(DescriptorDamageDice {
                base: 1,
                count: 2,
                limit: 7,
            })
        );
        assert_eq!(item_descriptor_damage_dice(2, 3, 2), None);
    }
}
