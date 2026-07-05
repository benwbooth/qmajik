//! Monster family table, decoded from MAJIK.EXE's encounter-definition
//! records (22 group records at `DS:0x3144` / flat `0x48E94`; each points to
//! an array of 50-byte variant definitions — name far-ptr `+0`, display glyph
//! `+0x12`, minimum dungeon depth `+0x15`). Generated, not hand-written.
//!
//! The glyph is the actor `+0x2e` display code the renderer maps through
//! `ACTOR_PIC_MASK` to a pic-sprite. Variants are ordered by ascending
//! minimum depth, exactly as `encounter_actor_variant_count_for_depth` walks.

/// One monster variant: its display glyph, minimum spawn depth, and name.
#[derive(Debug, Clone, Copy)]
pub struct MonsterVariant {
    pub glyph: u8,
    pub min_depth: u8,
    pub name: &'static str,
}

/// One monster family (kind `0..=21`): its name and depth-ordered variants.
#[derive(Debug, Clone, Copy)]
pub struct MonsterFamily {
    pub name: &'static str,
    pub variants: &'static [MonsterVariant],
}

const TOWNSPERSON_0: [MonsterVariant; 26] = [
    MonsterVariant {
        glyph: 0x40,
        min_depth: 1,
        name: "townsperson",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 5,
        name: "fighter",
    },
    MonsterVariant {
        glyph: 0x49,
        min_depth: 5,
        name: "mage",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 5,
        name: "ranger",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 5,
        name: "knight",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 5,
        name: "assassin",
    },
    MonsterVariant {
        glyph: 0x48,
        min_depth: 5,
        name: "monk",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 5,
        name: "illusionist",
    },
    MonsterVariant {
        glyph: 0x49,
        min_depth: 5,
        name: "necromancer",
    },
    MonsterVariant {
        glyph: 0x49,
        min_depth: 5,
        name: "alchemist",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 5,
        name: "rogue",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 5,
        name: "thief",
    },
    MonsterVariant {
        glyph: 0x48,
        min_depth: 5,
        name: "priest",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 5,
        name: "ninja",
    },
    MonsterVariant {
        glyph: 0x48,
        min_depth: 5,
        name: "druid",
    },
    MonsterVariant {
        glyph: 0x48,
        min_depth: 5,
        name: "paladin",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 10,
        name: "city guard",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 10,
        name: "shopkeeper",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 10,
        name: "Master Fighter",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 10,
        name: "Master Thief",
    },
    MonsterVariant {
        glyph: 0x48,
        min_depth: 10,
        name: "Bishop",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 10,
        name: "Samurai",
    },
    MonsterVariant {
        glyph: 0x48,
        min_depth: 10,
        name: "Priestess",
    },
    MonsterVariant {
        glyph: 0x48,
        min_depth: 10,
        name: "Cardinal",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 15,
        name: "old crone",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 20,
        name: "witch",
    },
];
const MOLD_1: [MonsterVariant; 9] = [
    MonsterVariant {
        glyph: 0x6d,
        min_depth: 1,
        name: "mold",
    },
    MonsterVariant {
        glyph: 0x6d,
        min_depth: 1,
        name: "fungus",
    },
    MonsterVariant {
        glyph: 0x6d,
        min_depth: 1,
        name: "slime mold",
    },
    MonsterVariant {
        glyph: 0x6d,
        min_depth: 2,
        name: "mushroom",
    },
    MonsterVariant {
        glyph: 0x6d,
        min_depth: 2,
        name: "red lichen",
    },
    MonsterVariant {
        glyph: 0x6d,
        min_depth: 3,
        name: "moss",
    },
    MonsterVariant {
        glyph: 0x6d,
        min_depth: 5,
        name: "toadstool",
    },
    MonsterVariant {
        glyph: 0x6d,
        min_depth: 7,
        name: "truffle",
    },
    MonsterVariant {
        glyph: 0x6d,
        min_depth: 10,
        name: "spores",
    },
];
const RAT_2: [MonsterVariant; 20] = [
    MonsterVariant {
        glyph: 0x72,
        min_depth: 1,
        name: "rat",
    },
    MonsterVariant {
        glyph: 0x62,
        min_depth: 1,
        name: "bat",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 1,
        name: "lizard",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 1,
        name: "possum",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 2,
        name: "raccoon",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 3,
        name: "dog",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 5,
        name: "hyena",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 5,
        name: "giant bear",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 5,
        name: "water buffalo",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 5,
        name: "giant sloth",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 5,
        name: "large dog",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 7,
        name: "wolf",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 8,
        name: "panther",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 8,
        name: "jaguar",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 8,
        name: "leopard",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 8,
        name: "lion",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 12,
        name: "sabertooth tiger",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 13,
        name: "war dog",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 15,
        name: "centaur",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 19,
        name: "pegasus",
    },
];
const SKELETON_3: [MonsterVariant; 7] = [
    MonsterVariant {
        glyph: 0x55,
        min_depth: 5,
        name: "skeleton",
    },
    MonsterVariant {
        glyph: 0x55,
        min_depth: 5,
        name: "zombie",
    },
    MonsterVariant {
        glyph: 0x55,
        min_depth: 7,
        name: "ghoul",
    },
    MonsterVariant {
        glyph: 0x55,
        min_depth: 7,
        name: "mummy",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 14,
        name: "undead fighter",
    },
    MonsterVariant {
        glyph: 0x48,
        min_depth: 14,
        name: "undead priest",
    },
    MonsterVariant {
        glyph: 0x55,
        min_depth: 15,
        name: "automaton",
    },
];
const LICH_4: [MonsterVariant; 6] = [
    MonsterVariant {
        glyph: 0x4c,
        min_depth: 10,
        name: "lich",
    },
    MonsterVariant {
        glyph: 0x4c,
        min_depth: 13,
        name: "Knight Lich",
    },
    MonsterVariant {
        glyph: 0x4c,
        min_depth: 15,
        name: "Prince Lich",
    },
    MonsterVariant {
        glyph: 0x4c,
        min_depth: 20,
        name: "King Lich",
    },
    MonsterVariant {
        glyph: 0x4c,
        min_depth: 25,
        name: "Emperor Lich",
    },
    MonsterVariant {
        glyph: 0x4c,
        min_depth: 30,
        name: "Ancient Lich",
    },
];
const VAMPIREBAT_5: [MonsterVariant; 8] = [
    MonsterVariant {
        glyph: 0x62,
        min_depth: 4,
        name: "vampire bat",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 5,
        name: "vampire wolf",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 7,
        name: "fledgling vampire",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 10,
        name: "young vampire",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 13,
        name: "vampire",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 18,
        name: "Prince Vampire",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 25,
        name: "Count Vladimir",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 30,
        name: "Nosferatu",
    },
];
const WRAITH_6: [MonsterVariant; 8] = [
    MonsterVariant {
        glyph: 0x57,
        min_depth: 10,
        name: "wraith",
    },
    MonsterVariant {
        glyph: 0x57,
        min_depth: 11,
        name: "spectre",
    },
    MonsterVariant {
        glyph: 0x57,
        min_depth: 12,
        name: "black wraith",
    },
    MonsterVariant {
        glyph: 0x57,
        min_depth: 12,
        name: "white wraith",
    },
    MonsterVariant {
        glyph: 0x57,
        min_depth: 20,
        name: "Slayer Wraith",
    },
    MonsterVariant {
        glyph: 0x57,
        min_depth: 23,
        name: "High Wraith",
    },
    MonsterVariant {
        glyph: 0x57,
        min_depth: 30,
        name: "Exaulted Wraith",
    },
    MonsterVariant {
        glyph: 0x57,
        min_depth: 30,
        name: "Death",
    },
];
const GNOME_7: [MonsterVariant; 13] = [
    MonsterVariant {
        glyph: 0x46,
        min_depth: 7,
        name: "gnome",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 18,
        name: "psychic leech",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 20,
        name: "demon dog",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 25,
        name: "demon child",
    },
    MonsterVariant {
        glyph: 0xa8,
        min_depth: 25,
        name: "imp",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 28,
        name: "Succubus",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 28,
        name: "AZITHOTH",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 29,
        name: "Baalzebub",
    },
    MonsterVariant {
        glyph: 0xa8,
        min_depth: 29,
        name: "SHUB NIGGURATH",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 29,
        name: "Ythoth",
    },
    MonsterVariant {
        glyph: 0xa8,
        min_depth: 29,
        name: "Balrog",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 30,
        name: "High Daemon",
    },
    MonsterVariant {
        glyph: 0xa8,
        min_depth: 30,
        name: "CTHULHU",
    },
];
const LITTLEDEVIL_8: [MonsterVariant; 9] = [
    MonsterVariant {
        glyph: 0xeb,
        min_depth: 8,
        name: "little devil",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 18,
        name: "grubs",
    },
    MonsterVariant {
        glyph: 0xeb,
        min_depth: 20,
        name: "minor devil",
    },
    MonsterVariant {
        glyph: 0xeb,
        min_depth: 22,
        name: "soul eater",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 25,
        name: "lesser devil",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 28,
        name: "Archdevil",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 29,
        name: "High Devil",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 30,
        name: "Tiamat",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 30,
        name: "Azimonious ",
    },
];
const WILLOWISP_9: [MonsterVariant; 8] = [
    MonsterVariant {
        glyph: 0xe8,
        min_depth: 10,
        name: "Will o'wisp",
    },
    MonsterVariant {
        glyph: 0xe8,
        min_depth: 10,
        name: "nightmare",
    },
    MonsterVariant {
        glyph: 0xe8,
        min_depth: 12,
        name: "spirit",
    },
    MonsterVariant {
        glyph: 0xf6,
        min_depth: 12,
        name: "groaning spirit",
    },
    MonsterVariant {
        glyph: 0xf6,
        min_depth: 12,
        name: "poltergeist",
    },
    MonsterVariant {
        glyph: 0xe8,
        min_depth: 15,
        name: "revenge spirit",
    },
    MonsterVariant {
        glyph: 0xe8,
        min_depth: 17,
        name: "Ghost",
    },
    MonsterVariant {
        glyph: 0xe8,
        min_depth: 20,
        name: "Banshee",
    },
];
const GIANTANT_10: [MonsterVariant; 18] = [
    MonsterVariant {
        glyph: 0x69,
        min_depth: 1,
        name: "giant ant",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 1,
        name: "housefly",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 1,
        name: "giant scorpian",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 1,
        name: "giant beetle",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 1,
        name: "giant centipede",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 5,
        name: "giant spider",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 5,
        name: "behemoth earwig",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 5,
        name: "giant wasp",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 5,
        name: "dinosaur tick",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 5,
        name: "silkworm",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 8,
        name: "blue beetle",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 8,
        name: "ice beetle",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 8,
        name: "boring beetle",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 8,
        name: "stag beetle",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 8,
        name: "iridescent beetle",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 12,
        name: "Mantis",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 15,
        name: "Shelob",
    },
    MonsterVariant {
        glyph: 0x69,
        min_depth: 20,
        name: "Mothra",
    },
];
const DRACOLIZARD_11: [MonsterVariant; 23] = [
    MonsterVariant {
        glyph: 0x61,
        min_depth: 3,
        name: "dracolizard",
    },
    MonsterVariant {
        glyph: 0x62,
        min_depth: 5,
        name: "dracobat",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 8,
        name: "dragon lizard",
    },
    MonsterVariant {
        glyph: 0x62,
        min_depth: 8,
        name: "dragon bat",
    },
    MonsterVariant {
        glyph: 0x44,
        min_depth: 10,
        name: "green dragon",
    },
    MonsterVariant {
        glyph: 0x65,
        min_depth: 10,
        name: "green dragon egg",
    },
    MonsterVariant {
        glyph: 0x65,
        min_depth: 12,
        name: "blue dragon egg",
    },
    MonsterVariant {
        glyph: 0x44,
        min_depth: 12,
        name: "blue dragon",
    },
    MonsterVariant {
        glyph: 0x65,
        min_depth: 15,
        name: "red dragon egg",
    },
    MonsterVariant {
        glyph: 0x44,
        min_depth: 15,
        name: "red dragon",
    },
    MonsterVariant {
        glyph: 0x44,
        min_depth: 15,
        name: "Godzilla",
    },
    MonsterVariant {
        glyph: 0x65,
        min_depth: 19,
        name: "black dragon egg",
    },
    MonsterVariant {
        glyph: 0x44,
        min_depth: 19,
        name: "black dragon",
    },
    MonsterVariant {
        glyph: 0x65,
        min_depth: 19,
        name: "white dragon egg",
    },
    MonsterVariant {
        glyph: 0x44,
        min_depth: 19,
        name: "white dragon",
    },
    MonsterVariant {
        glyph: 0x65,
        min_depth: 20,
        name: "silver dragon egg",
    },
    MonsterVariant {
        glyph: 0x44,
        min_depth: 20,
        name: "silver dragon",
    },
    MonsterVariant {
        glyph: 0x44,
        min_depth: 24,
        name: "Nazgul mount",
    },
    MonsterVariant {
        glyph: 0x65,
        min_depth: 25,
        name: "gold dragon egg",
    },
    MonsterVariant {
        glyph: 0x44,
        min_depth: 25,
        name: "gold dragon",
    },
    MonsterVariant {
        glyph: 0x65,
        min_depth: 30,
        name: "platinum dragon egg",
    },
    MonsterVariant {
        glyph: 0x44,
        min_depth: 30,
        name: "platinum dragon",
    },
    MonsterVariant {
        glyph: 0x44,
        min_depth: 30,
        name: "Hydra",
    },
];
const MIDGETGIANT_12: [MonsterVariant; 10] = [
    MonsterVariant {
        glyph: 0x47,
        min_depth: 7,
        name: "midget giant",
    },
    MonsterVariant {
        glyph: 0x47,
        min_depth: 9,
        name: "giant",
    },
    MonsterVariant {
        glyph: 0x47,
        min_depth: 10,
        name: "fire giant",
    },
    MonsterVariant {
        glyph: 0x47,
        min_depth: 10,
        name: "frost giant",
    },
    MonsterVariant {
        glyph: 0x47,
        min_depth: 10,
        name: "stone giant",
    },
    MonsterVariant {
        glyph: 0x47,
        min_depth: 10,
        name: "bronze giant",
    },
    MonsterVariant {
        glyph: 0x47,
        min_depth: 12,
        name: "earth giant",
    },
    MonsterVariant {
        glyph: 0x47,
        min_depth: 12,
        name: "cloud giant",
    },
    MonsterVariant {
        glyph: 0x47,
        min_depth: 12,
        name: "storm giant",
    },
    MonsterVariant {
        glyph: 0x47,
        min_depth: 12,
        name: "Cyclops",
    },
];
const ORC_13: [MonsterVariant; 6] = [
    MonsterVariant {
        glyph: 0x4f,
        min_depth: 3,
        name: "orc",
    },
    MonsterVariant {
        glyph: 0x4f,
        min_depth: 7,
        name: "black orc",
    },
    MonsterVariant {
        glyph: 0x4f,
        min_depth: 9,
        name: "white hand orc",
    },
    MonsterVariant {
        glyph: 0x4f,
        min_depth: 11,
        name: "giant orc",
    },
    MonsterVariant {
        glyph: 0x4f,
        min_depth: 14,
        name: "orc chieften",
    },
    MonsterVariant {
        glyph: 0x4f,
        min_depth: 15,
        name: "orc warlord",
    },
];
const GOLBLIN_14: [MonsterVariant; 7] = [
    MonsterVariant {
        glyph: 0x67,
        min_depth: 4,
        name: "golblin",
    },
    MonsterVariant {
        glyph: 0x67,
        min_depth: 6,
        name: "black goblin",
    },
    MonsterVariant {
        glyph: 0x67,
        min_depth: 8,
        name: "crimson goblin",
    },
    MonsterVariant {
        glyph: 0x67,
        min_depth: 10,
        name: "hobgoblin",
    },
    MonsterVariant {
        glyph: 0x67,
        min_depth: 12,
        name: "goblin chieften",
    },
    MonsterVariant {
        glyph: 0x67,
        min_depth: 15,
        name: "goblin mage",
    },
    MonsterVariant {
        glyph: 0x67,
        min_depth: 15,
        name: "goblin king",
    },
];
const FROG_15: [MonsterVariant; 10] = [
    MonsterVariant {
        glyph: 0x66,
        min_depth: 1,
        name: "frog",
    },
    MonsterVariant {
        glyph: 0x66,
        min_depth: 1,
        name: "salamander",
    },
    MonsterVariant {
        glyph: 0x66,
        min_depth: 1,
        name: "toad",
    },
    MonsterVariant {
        glyph: 0x66,
        min_depth: 3,
        name: "bullfrog",
    },
    MonsterVariant {
        glyph: 0x66,
        min_depth: 3,
        name: "giant toad",
    },
    MonsterVariant {
        glyph: 0x66,
        min_depth: 5,
        name: "killer frog",
    },
    MonsterVariant {
        glyph: 0x66,
        min_depth: 7,
        name: "poison toad",
    },
    MonsterVariant {
        glyph: 0x66,
        min_depth: 10,
        name: "carnivorous frog",
    },
    MonsterVariant {
        glyph: 0x66,
        min_depth: 12,
        name: "red speckled frog",
    },
    MonsterVariant {
        glyph: 0x66,
        min_depth: 20,
        name: "giant flying vampire frog",
    },
];
const FAIRY_16: [MonsterVariant; 13] = [
    MonsterVariant {
        glyph: 0x0f,
        min_depth: 3,
        name: "fairy",
    },
    MonsterVariant {
        glyph: 0x0f,
        min_depth: 3,
        name: "sprite",
    },
    MonsterVariant {
        glyph: 0x0f,
        min_depth: 5,
        name: "brownie",
    },
    MonsterVariant {
        glyph: 0x0f,
        min_depth: 5,
        name: "dryad",
    },
    MonsterVariant {
        glyph: 0x0f,
        min_depth: 8,
        name: "pixie",
    },
    MonsterVariant {
        glyph: 0x0f,
        min_depth: 10,
        name: "nymph",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 10,
        name: "hobbit",
    },
    MonsterVariant {
        glyph: 0x46,
        min_depth: 10,
        name: "Dwarf",
    },
    MonsterVariant {
        glyph: 0x0f,
        min_depth: 12,
        name: "leprachan",
    },
    MonsterVariant {
        glyph: 0x0f,
        min_depth: 15,
        name: "Elf",
    },
    MonsterVariant {
        glyph: 0x0f,
        min_depth: 20,
        name: "Wood Elf",
    },
    MonsterVariant {
        glyph: 0x40,
        min_depth: 20,
        name: "Dark Elf",
    },
    MonsterVariant {
        glyph: 0x0f,
        min_depth: 25,
        name: "High Elf",
    },
];
const VENUSFLYTRAP_17: [MonsterVariant; 7] = [
    MonsterVariant {
        glyph: 0x3b,
        min_depth: 1,
        name: "venus flytrap",
    },
    MonsterVariant {
        glyph: 0x3b,
        min_depth: 1,
        name: "sundew",
    },
    MonsterVariant {
        glyph: 0x3b,
        min_depth: 2,
        name: "pitcher plant",
    },
    MonsterVariant {
        glyph: 0x3b,
        min_depth: 2,
        name: "cactus",
    },
    MonsterVariant {
        glyph: 0x3b,
        min_depth: 3,
        name: "mesquite tree",
    },
    MonsterVariant {
        glyph: 0x3b,
        min_depth: 8,
        name: "Treeant",
    },
    MonsterVariant {
        glyph: 0x3b,
        min_depth: 10,
        name: "triffid",
    },
];
const TROLL_18: [MonsterVariant; 14] = [
    MonsterVariant {
        glyph: 0x54,
        min_depth: 5,
        name: "troll",
    },
    MonsterVariant {
        glyph: 0x54,
        min_depth: 7,
        name: "ogre",
    },
    MonsterVariant {
        glyph: 0x54,
        min_depth: 9,
        name: "wight",
    },
    MonsterVariant {
        glyph: 0x54,
        min_depth: 9,
        name: "homunculas",
    },
    MonsterVariant {
        glyph: 0x54,
        min_depth: 12,
        name: "gargoyle",
    },
    MonsterVariant {
        glyph: 0x54,
        min_depth: 15,
        name: "Juggernaut",
    },
    MonsterVariant {
        glyph: 0x54,
        min_depth: 15,
        name: "Clay Golem",
    },
    MonsterVariant {
        glyph: 0x54,
        min_depth: 15,
        name: "Iron Golem",
    },
    MonsterVariant {
        glyph: 0x54,
        min_depth: 15,
        name: "Stone Golem",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 20,
        name: "basilisk",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 20,
        name: "cockatrice",
    },
    MonsterVariant {
        glyph: 0x61,
        min_depth: 20,
        name: "Salamander",
    },
    MonsterVariant {
        glyph: 0x54,
        min_depth: 20,
        name: "Gorgon",
    },
    MonsterVariant {
        glyph: 0x54,
        min_depth: 25,
        name: "Medusa",
    },
];
const JELLY_19: [MonsterVariant; 8] = [
    MonsterVariant {
        glyph: 0x6a,
        min_depth: 1,
        name: "jelly",
    },
    MonsterVariant {
        glyph: 0x6a,
        min_depth: 5,
        name: "ooze cube",
    },
    MonsterVariant {
        glyph: 0x6a,
        min_depth: 9,
        name: "red jelly",
    },
    MonsterVariant {
        glyph: 0x6a,
        min_depth: 12,
        name: "black ooze",
    },
    MonsterVariant {
        glyph: 0x6a,
        min_depth: 15,
        name: "blob",
    },
    MonsterVariant {
        glyph: 0x6a,
        min_depth: 15,
        name: "giant amoeba",
    },
    MonsterVariant {
        glyph: 0x6a,
        min_depth: 15,
        name: "orange slime",
    },
    MonsterVariant {
        glyph: 0x6a,
        min_depth: 20,
        name: "ochre jelly",
    },
];
const AIRELEMENTAL_20: [MonsterVariant; 4] = [
    MonsterVariant {
        glyph: 0x23,
        min_depth: 20,
        name: "air elemental",
    },
    MonsterVariant {
        glyph: 0xa7,
        min_depth: 20,
        name: "water elemental",
    },
    MonsterVariant {
        glyph: 0xdb,
        min_depth: 20,
        name: "earth elemental",
    },
    MonsterVariant {
        glyph: 0x7e,
        min_depth: 20,
        name: "fire elemental",
    },
];
const CHERUB_21: [MonsterVariant; 4] = [
    MonsterVariant {
        glyph: 0x5a,
        min_depth: 20,
        name: "cherub",
    },
    MonsterVariant {
        glyph: 0x5a,
        min_depth: 22,
        name: "angel",
    },
    MonsterVariant {
        glyph: 0x5a,
        min_depth: 24,
        name: "seraphim",
    },
    MonsterVariant {
        glyph: 0x5a,
        min_depth: 28,
        name: "holy avenger",
    },
];

/// The 22 monster families, indexed by encounter kind (`one_to(22) - 1`).
pub const MONSTER_FAMILIES: [MonsterFamily; 22] = [
    MonsterFamily {
        name: "townsperson",
        variants: &TOWNSPERSON_0,
    },
    MonsterFamily {
        name: "mold",
        variants: &MOLD_1,
    },
    MonsterFamily {
        name: "rat",
        variants: &RAT_2,
    },
    MonsterFamily {
        name: "skeleton",
        variants: &SKELETON_3,
    },
    MonsterFamily {
        name: "lich",
        variants: &LICH_4,
    },
    MonsterFamily {
        name: "vampire bat",
        variants: &VAMPIREBAT_5,
    },
    MonsterFamily {
        name: "wraith",
        variants: &WRAITH_6,
    },
    MonsterFamily {
        name: "gnome",
        variants: &GNOME_7,
    },
    MonsterFamily {
        name: "little devil",
        variants: &LITTLEDEVIL_8,
    },
    MonsterFamily {
        name: "Will o'wisp",
        variants: &WILLOWISP_9,
    },
    MonsterFamily {
        name: "giant ant",
        variants: &GIANTANT_10,
    },
    MonsterFamily {
        name: "dracolizard",
        variants: &DRACOLIZARD_11,
    },
    MonsterFamily {
        name: "midget giant",
        variants: &MIDGETGIANT_12,
    },
    MonsterFamily {
        name: "orc",
        variants: &ORC_13,
    },
    MonsterFamily {
        name: "golblin",
        variants: &GOLBLIN_14,
    },
    MonsterFamily {
        name: "frog",
        variants: &FROG_15,
    },
    MonsterFamily {
        name: "fairy",
        variants: &FAIRY_16,
    },
    MonsterFamily {
        name: "venus flytrap",
        variants: &VENUSFLYTRAP_17,
    },
    MonsterFamily {
        name: "troll",
        variants: &TROLL_18,
    },
    MonsterFamily {
        name: "jelly",
        variants: &JELLY_19,
    },
    MonsterFamily {
        name: "air elemental",
        variants: &AIRELEMENTAL_20,
    },
    MonsterFamily {
        name: "cherub",
        variants: &CHERUB_21,
    },
];
