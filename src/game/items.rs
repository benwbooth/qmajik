//! Item definition table, decoded from MAJIK.EXE's item descriptor records
//! (far-pointer table `40ae:0x4187` / flat `0x44C67`, indexed by item kind
//! 1..=8; each points to an array of 11-byte records terminated by a `0`
//! glyph byte — record `+0` = display glyph, `+1` = far-ptr to the base
//! name, `+9` = value word). Generated, not hand-written.
//!
//! Kinds (from the populator `0xE3BE`): 1 jewelry, 2 weapons, 3 armor,
//! 4/5/6 = common aliases of 1/2/3, 7 special (gems/coins/touchstone),
//! 8 traps. The glyph is what the map renderer draws for a dropped item.

/// One item definition: its display glyph, base name, and value word.
#[derive(Debug, Clone, Copy)]
pub struct ItemDef {
    pub glyph: u8,
    pub name: &'static str,
    pub value: u16,
}

/// Item groups indexed by kind `1..=8` (index 0 is an empty placeholder so
/// the kind number indexes directly).
pub const ITEM_GROUPS: [&[ItemDef]; 9] = [
    &[], // kind 0 unused
    &[
        // kind 1
        ItemDef {
            glyph: 0x3d,
            name: "ring",
            value: 4,
        },
        ItemDef {
            glyph: 0x3d,
            name: "bracelet",
            value: 4,
        },
        ItemDef {
            glyph: 0x3d,
            name: "necklace",
            value: 6,
        },
        ItemDef {
            glyph: 0x22,
            name: "amulet",
            value: 3,
        },
        ItemDef {
            glyph: 0x22,
            name: "brooch",
            value: 4,
        },
        ItemDef {
            glyph: 0x22,
            name: "feather",
            value: 7,
        },
        ItemDef {
            glyph: 0x3d,
            name: "earring",
            value: 3,
        },
        ItemDef {
            glyph: 0x2d,
            name: "rod",
            value: 2,
        },
        ItemDef {
            glyph: 0x2d,
            name: "wand",
            value: 1,
        },
        ItemDef {
            glyph: 0x2f,
            name: "staff",
            value: 1,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
        },
        ItemDef {
            glyph: 0x3f,
            name: "book",
            value: 6,
        },
        ItemDef {
            glyph: 0x3f,
            name: "rune",
            value: 4,
        },
        ItemDef {
            glyph: 0x3f,
            name: "tablet",
            value: 5,
        },
        ItemDef {
            glyph: 0x21,
            name: "potion",
            value: 9,
        },
        ItemDef {
            glyph: 0x21,
            name: "bottle",
            value: 6,
        },
        ItemDef {
            glyph: 0x2c,
            name: "food",
            value: 12,
        },
        ItemDef {
            glyph: 0x7b,
            name: "cover",
            value: 6,
        },
        ItemDef {
            glyph: 0x29,
            name: "lite",
            value: 4,
        },
        ItemDef {
            glyph: 0x26,
            name: "chest",
            value: 6,
        },
        ItemDef {
            glyph: 0x30,
            name: "fountain",
            value: 6,
        },
        ItemDef {
            glyph: 0x31,
            name: "throne",
            value: 4,
        },
        ItemDef {
            glyph: 0x2a,
            name: "orb",
            value: 7,
        },
        ItemDef {
            glyph: 0x5d,
            name: "tool",
            value: 6,
        },
        ItemDef {
            glyph: 0x2c,
            name: "pill",
            value: 5,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
        },
        ItemDef {
            glyph: 0x2c,
            name: "fungus",
            value: 5,
        },
        ItemDef {
            glyph: 0x3b,
            name: "plant",
            value: 6,
        },
    ],
    &[
        // kind 2
        ItemDef {
            glyph: 0x7c,
            name: "sword",
            value: 8,
        },
        ItemDef {
            glyph: 0x7c,
            name: "knife",
            value: 7,
        },
        ItemDef {
            glyph: 0x7c,
            name: "axe",
            value: 5,
        },
        ItemDef {
            glyph: 0x5c,
            name: "poleaxe",
            value: 2,
        },
        ItemDef {
            glyph: 0x5c,
            name: "polearm",
            value: 2,
        },
        ItemDef {
            glyph: 0x25,
            name: "hammer",
            value: 4,
        },
        ItemDef {
            glyph: 0x25,
            name: "mace",
            value: 5,
        },
        ItemDef {
            glyph: 0x25,
            name: "stave",
            value: 1,
        },
        ItemDef {
            glyph: 0x28,
            name: "missle",
            value: 5,
        },
    ],
    &[
        // kind 3
        ItemDef {
            glyph: 0x5b,
            name: "boots",
            value: 7,
        },
        ItemDef {
            glyph: 0x5b,
            name: "pair of gloves",
            value: 6,
        },
        ItemDef {
            glyph: 0x5b,
            name: "helm",
            value: 7,
        },
        ItemDef {
            glyph: 0x5b,
            name: "shield",
            value: 6,
        },
        ItemDef {
            glyph: 0x5b,
            name: "armor",
            value: 7,
        },
        ItemDef {
            glyph: 0x5b,
            name: "overcoat",
            value: 6,
        },
        ItemDef {
            glyph: 0x5b,
            name: "girdle",
            value: 3,
        },
        ItemDef {
            glyph: 0x5b,
            name: "pair of glasses",
            value: 2,
        },
    ],
    &[
        // kind 4
        ItemDef {
            glyph: 0x3d,
            name: "ring",
            value: 4,
        },
        ItemDef {
            glyph: 0x3d,
            name: "bracelet",
            value: 4,
        },
        ItemDef {
            glyph: 0x3d,
            name: "necklace",
            value: 6,
        },
        ItemDef {
            glyph: 0x22,
            name: "amulet",
            value: 3,
        },
        ItemDef {
            glyph: 0x22,
            name: "brooch",
            value: 4,
        },
        ItemDef {
            glyph: 0x22,
            name: "feather",
            value: 7,
        },
        ItemDef {
            glyph: 0x3d,
            name: "earring",
            value: 3,
        },
        ItemDef {
            glyph: 0x3f,
            name: "scroll",
            value: 4,
        },
        ItemDef {
            glyph: 0x3f,
            name: "book",
            value: 6,
        },
        ItemDef {
            glyph: 0x3f,
            name: "rune",
            value: 4,
        },
        ItemDef {
            glyph: 0x3f,
            name: "tablet",
            value: 5,
        },
        ItemDef {
            glyph: 0x21,
            name: "potion",
            value: 9,
        },
        ItemDef {
            glyph: 0x21,
            name: "bottle",
            value: 6,
        },
        ItemDef {
            glyph: 0x7b,
            name: "cover",
            value: 6,
        },
        ItemDef {
            glyph: 0x30,
            name: "fountain",
            value: 6,
        },
        ItemDef {
            glyph: 0x31,
            name: "throne",
            value: 4,
        },
        ItemDef {
            glyph: 0x2c,
            name: "pill",
            value: 5,
        },
    ],
    &[
        // kind 5
        ItemDef {
            glyph: 0x7c,
            name: "sword",
            value: 8,
        },
        ItemDef {
            glyph: 0x7c,
            name: "knife",
            value: 7,
        },
        ItemDef {
            glyph: 0x7c,
            name: "axe",
            value: 5,
        },
        ItemDef {
            glyph: 0x5c,
            name: "poleaxe",
            value: 2,
        },
        ItemDef {
            glyph: 0x5c,
            name: "polearm",
            value: 2,
        },
        ItemDef {
            glyph: 0x25,
            name: "hammer",
            value: 4,
        },
        ItemDef {
            glyph: 0x25,
            name: "mace",
            value: 5,
        },
        ItemDef {
            glyph: 0x25,
            name: "stave",
            value: 1,
        },
        ItemDef {
            glyph: 0x28,
            name: "missle",
            value: 5,
        },
    ],
    &[
        // kind 6
        ItemDef {
            glyph: 0x5b,
            name: "pair of boots",
            value: 7,
        },
        ItemDef {
            glyph: 0x5b,
            name: "pair of gloves",
            value: 6,
        },
        ItemDef {
            glyph: 0x5b,
            name: "helm",
            value: 7,
        },
        ItemDef {
            glyph: 0x5b,
            name: "shield",
            value: 6,
        },
        ItemDef {
            glyph: 0x5b,
            name: "armor",
            value: 7,
        },
        ItemDef {
            glyph: 0x5b,
            name: "overcoat",
            value: 6,
        },
        ItemDef {
            glyph: 0x5b,
            name: "girdle",
            value: 3,
        },
        ItemDef {
            glyph: 0x5b,
            name: "pair of glasses",
            value: 2,
        },
    ],
    &[
        // kind 7
        ItemDef {
            glyph: 0x2a,
            name: "stone",
            value: 9,
        },
        ItemDef {
            glyph: 0x2a,
            name: "gem",
            value: 11,
        },
        ItemDef {
            glyph: 0x24,
            name: "some coins",
            value: 10,
        },
    ],
    &[
        // kind 8
        ItemDef {
            glyph: 0x5e,
            name: "trap",
            value: 2,
        },
    ],
];
