//! Generate the exhaustive player-reference tables and their original VGA art.
//!
//! The readable Rust catalogs are the authority for names and gameplay
//! statistics. `VGAPIC` and `VGATERR` are the authority for map pictures. This
//! program deliberately combines those sources instead of maintaining a
//! second hand-edited database that could silently drift away from the game.

use qmajik::catalogs::{bestiary_catalog, item_catalog, type_catalog};
use qmajik::display::{packed_glyph_kind, DosColour, TerrainTile};
use qmajik::model::{
    ActionDefinition, ActionDefinitionId, ActionExpiry, ActorModes, ActorTemplate, Dice, ItemClass,
    ItemKindCapabilities, ItemVariant, TerrainGlyph,
};
use std::collections::{BTreeMap, BTreeSet};
use std::fmt::Write as _;
use std::fs;
use std::io;
use std::path::{Path, PathBuf};

const CELL_WIDTH: usize = 20;
const CELL_HEIGHT: usize = 23;
const PACKED_GLYPH_KINDS: usize = 70;
const PACKED_GLYPH_PLANES: usize = 3;
const PACKED_PLANE_COLOURS: [u8; PACKED_GLYPH_PLANES] = [
    DosColour::White as u8,
    DosColour::Red as u8,
    DosColour::Blue as u8,
];
const TERRAIN_PLANES: usize = 4;
const TERRAIN_PLANE_BITS: [u8; TERRAIN_PLANES] = [1, 4, 2, 8];

/// Canonical EGA palette used by the native backend and the DOS resources.
const EGA_PALETTE: [&str; 16] = [
    "#000000", "#0000AA", "#00AA00", "#00AAAA", "#AA0000", "#AA00AA", "#AA5500", "#AAAAAA",
    "#555555", "#5555FF", "#55FF55", "#55FFFF", "#FF5555", "#FF55FF", "#FFFF55", "#FFFFFF",
];

/// Human-readable heading for one semantic item class.
fn item_class_name(class: ItemClass) -> &'static str {
    match class {
        ItemClass::Corpses => "Corpses",
        ItemClass::GeneralItems => "General items",
        ItemClass::Weapons => "Weapons",
        ItemClass::Armour => "Armour and shields",
        ItemClass::RestrictedMagic => "Restricted magic",
        ItemClass::SecondaryWeapons => "Secondary weapons",
        ItemClass::SecondaryArmour => "Secondary armour",
        ItemClass::Treasure => "Treasure",
        ItemClass::Traps => "Traps",
        ItemClass::TerrainAndFixtures => "Terrain and fixtures",
    }
}

#[derive(Clone, Debug)]
struct Bitmap {
    width: usize,
    height: usize,
    colours: Vec<u8>,
}

impl Bitmap {
    /// Create one black map cell matching the VGA game's 20 by 23 pixel grid.
    fn blank_cell() -> Self {
        Self {
            width: CELL_WIDTH,
            height: CELL_HEIGHT,
            colours: vec![0; CELL_WIDTH * CELL_HEIGHT],
        }
    }

    /// Paint a nonzero colour without allowing malformed resources to escape
    /// the image bounds used by the original renderer.
    fn set(&mut self, x: usize, y: usize, colour: u8) {
        if x < self.width && y < self.height {
            self.colours[y * self.width + x] = colour;
        }
    }
}

#[derive(Debug)]
struct GameArt {
    packed: Vec<Bitmap>,
    terrain: Vec<Bitmap>,
}

impl GameArt {
    /// Decode both original VGA resources once for all generated tables.
    fn load(resource_directory: &Path) -> io::Result<Self> {
        Ok(Self {
            packed: decode_vgapic(&fs::read(resource_directory.join("VGAPIC"))?)?,
            terrain: decode_vgaterr(&fs::read(resource_directory.join("VGATERR"))?)?,
        })
    }

    /// Resolve a semantic catalog glyph exactly as `draw_game_glyph_at` does.
    fn glyph(&self, character: u8) -> &Bitmap {
        if character == TerrainGlyph::Wall.code() {
            &self.terrain[TerrainTile::Wall as usize]
        } else if TerrainGlyph::is_rubble_code(character) {
            &self.terrain[TerrainTile::Rubble as usize]
        } else {
            &self.packed[packed_glyph_kind(character)]
        }
    }
}

fn read_u16(bytes: &[u8], cursor: &mut usize, resource: &str) -> io::Result<u16> {
    let Some(word) = bytes.get(*cursor..*cursor + 2) else {
        return Err(io::Error::new(
            io::ErrorKind::UnexpectedEof,
            format!("truncated {resource} word at byte {cursor}"),
        ));
    };
    *cursor += 2;
    Ok(u16::from_le_bytes([word[0], word[1]]))
}

/// Decode the seventy three-plane pictures used for creatures, items, and
/// spell effects. Each plane is independently dimensioned and word-padded.
fn decode_vgapic(bytes: &[u8]) -> io::Result<Vec<Bitmap>> {
    let mut cursor = 0;
    let mut glyphs = vec![Bitmap::blank_cell(); PACKED_GLYPH_KINDS];
    for glyph in &mut glyphs {
        for colour in PACKED_PLANE_COLOURS {
            if cursor == bytes.len() {
                return Ok(glyphs);
            }
            let byte_count = usize::from(read_u16(bytes, &mut cursor, "VGAPIC")?);
            if byte_count == 0 {
                continue;
            }
            let width = usize::from(read_u16(bytes, &mut cursor, "VGAPIC")?);
            let height = usize::from(read_u16(bytes, &mut cursor, "VGAPIC")?);
            let Some(bits) = bytes.get(cursor..cursor + byte_count) else {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "truncated VGAPIC bitmap",
                ));
            };
            cursor += byte_count;
            let row_bytes = width.div_ceil(8);
            let padded_row_bytes = row_bytes + (row_bytes & 1);
            for y in 0..height {
                for x in 0..width {
                    let packed = bits.get(y * padded_row_bytes + x / 8).copied().unwrap_or(0);
                    if packed & (128 >> (x & 7)) != 0 {
                        glyph.set(x, y, colour);
                    }
                }
            }
        }
    }
    Ok(glyphs)
}

/// Decode the six four-plane BGI images used for floors, rubble, and walls.
fn decode_vgaterr(bytes: &[u8]) -> io::Result<Vec<Bitmap>> {
    // Borland BGI's `imagesize` reserves fourteen bytes beyond the four-byte
    // header and packed planes for a cell of this size. The resource is six
    // such allocation-sized records plus an unused trailing DOS buffer.
    let record_bytes = 18 + CELL_HEIGHT * CELL_WIDTH.div_ceil(8) * TERRAIN_PLANES;
    let mut images = Vec::new();
    for record in bytes.chunks_exact(record_bytes).take(6) {
        let mut cursor = 0;
        let width = usize::from(read_u16(record, &mut cursor, "VGATERR")?) + 1;
        let height = usize::from(read_u16(record, &mut cursor, "VGATERR")?) + 1;
        let row_bytes = width.div_ceil(8);
        let packed_bytes = height * row_bytes * TERRAIN_PLANES;
        if record.len() < cursor + packed_bytes {
            return Err(io::Error::new(
                io::ErrorKind::UnexpectedEof,
                "truncated VGATERR image",
            ));
        }
        let mut image = Bitmap {
            width,
            height,
            colours: vec![0; width * height],
        };
        for y in 0..height {
            let row_start = cursor + y * row_bytes * TERRAIN_PLANES;
            for (plane, plane_bit) in TERRAIN_PLANE_BITS.into_iter().enumerate() {
                let bits = &record[row_start + plane * row_bytes..][..row_bytes];
                for x in 0..width {
                    if bits[x / 8] & (128 >> (x & 7)) != 0 {
                        image.colours[y * width + x] |= plane_bit;
                    }
                }
            }
        }
        images.push(image);
    }
    Ok(images)
}

/// Write a compact SVG made entirely of integer-aligned pixel runs. The
/// renderer groups adjacent pixels of one colour to keep hundreds of checked-in
/// reference images small while retaining exact nearest-neighbour artwork.
fn write_svg(path: &Path, bitmap: &Bitmap, accessible_name: &str) -> io::Result<()> {
    let mut svg = String::new();
    writeln!(
        svg,
        r#"<svg xmlns="http://www.w3.org/2000/svg" width="{}" height="{}" viewBox="0 0 {} {}" shape-rendering="crispEdges" role="img" aria-label="{}">"#,
        bitmap.width * 4,
        bitmap.height * 4,
        bitmap.width,
        bitmap.height,
        escape_xml(accessible_name)
    )
    .unwrap();
    writeln!(
        svg,
        r#"<rect width="100%" height="100%" fill="{}"/>"#,
        EGA_PALETTE[0]
    )
    .unwrap();
    for y in 0..bitmap.height {
        let mut x = 0;
        while x < bitmap.width {
            let colour = bitmap.colours[y * bitmap.width + x] as usize;
            if colour == 0 {
                x += 1;
                continue;
            }
            let start = x;
            while x < bitmap.width && usize::from(bitmap.colours[y * bitmap.width + x]) == colour {
                x += 1;
            }
            writeln!(
                svg,
                r#"<rect x="{start}" y="{y}" width="{}" height="1" fill="{}"/>"#,
                x - start,
                EGA_PALETTE[colour]
            )
            .unwrap();
        }
    }
    svg.push_str("</svg>\n");
    fs::write(path, svg)
}

fn escape_xml(text: &str) -> String {
    text.replace('&', "&amp;")
        .replace('<', "&lt;")
        .replace('>', "&gt;")
        .replace('"', "&quot;")
}

fn escape_markdown_cell(text: &str) -> String {
    text.replace('|', "\\|").replace('\n', " ")
}

fn slug(text: &str) -> String {
    let mut output = String::new();
    let mut separator = false;
    for character in text.chars() {
        if character.is_ascii_alphanumeric() {
            output.push(character.to_ascii_lowercase());
            separator = false;
        } else if !separator && !output.is_empty() {
            output.push('-');
            separator = true;
        }
    }
    while output.ends_with('-') {
        output.pop();
    }
    if output.is_empty() {
        "unnamed".to_owned()
    } else {
        output
    }
}

fn dice_text(dice: Dice) -> String {
    match (dice.count, dice.faces, dice.base) {
        (0, 0, 0) => "—".to_owned(),
        (count, 0, 0) => format!("fixed {count}"),
        (0, 0, base) => format!("base {base}"),
        (count, faces, 0) => format!("{count}d{faces}"),
        (count, faces, base) => format!("{count}d{faces}{base:+}"),
    }
}

fn capability_text(capabilities: ItemKindCapabilities) -> String {
    let known = [
        (
            ItemKindCapabilities::GEM_CHAIN_ANCHOR,
            "holds the victory gem chain",
        ),
        (ItemKindCapabilities::GEM_CHAIN_FOLLOWER, "victory gem"),
        (ItemKindCapabilities::SCROLL, "readable scroll"),
        (ItemKindCapabilities::POTION, "quaffable potion"),
        (ItemKindCapabilities::SPELLBOOK, "spellbook"),
        (ItemKindCapabilities::COIN, "currency"),
        (ItemKindCapabilities::THRONE, "throne"),
        (ItemKindCapabilities::FOUNTAIN, "fountain"),
        (ItemKindCapabilities::DIGGING_TOOL, "digging tool"),
        (ItemKindCapabilities::DOOR, "door"),
        (ItemKindCapabilities::LOCK_TOOL, "lock tool"),
        (ItemKindCapabilities::THROWABLE, "designed for throwing"),
        (ItemKindCapabilities::SPECIAL_ACTIVATOR, "special activator"),
        (
            ItemKindCapabilities::UNDRAWN_MAP_FEATURE,
            "not drawn as a loose object",
        ),
    ];
    let labels: Vec<_> = known
        .into_iter()
        .filter_map(|(flag, label)| capabilities.contains(flag).then_some(label))
        .collect();
    if labels.is_empty() {
        "—".to_owned()
    } else {
        labels.join(", ")
    }
}

fn variant_notes(variant: &ItemVariant) -> String {
    let mut notes = Vec::new();
    if variant.enchantments.len() == 1 {
        notes.push("1 possible enchantment".to_owned());
    } else if !variant.enchantments.is_empty() {
        notes.push(format!(
            "{} possible enchantments",
            variant.enchantments.len()
        ));
    }
    if variant.property_groups.len() == 1 {
        notes.push("1 generated property group".to_owned());
    } else if !variant.property_groups.is_empty() {
        notes.push(format!(
            "{} generated property groups",
            variant.property_groups.len()
        ));
    }
    if notes.is_empty() {
        "—".to_owned()
    } else {
        notes.join("; ")
    }
}

fn write_item_reference(root: &Path, art: &GameArt) -> io::Result<usize> {
    let catalog = item_catalog();
    let asset_dir = root.join("docs/assets/player-guide/items");
    fs::create_dir_all(&asset_dir)?;
    let mut markdown = String::from(
        "# Item reference\n\n\
         This is the complete item-definition catalog used by the game. Every row shows the exact original VGA symbol for its item family. Variants in one family deliberately share that symbol because the game distinguishes unidentified items through appearance and description, not separate artwork.\n\n\
         `Rank` controls when an item enters generation; `grade` and `base value` are recovered generation/economy values. The two definition columns are interpreted by item family: they can be dice rolls (for example armour protection or weapon damage), fixed nutrition, weight, or another handler input. A dash means the definition supplies no value. Generated-property counts describe possible effect packages, not effects guaranteed on every copy.\n\n",
    );
    let mut rows = 0;
    for class in catalog.classes {
        let class_index = class.class as usize;
        let kinds = class.kinds;
        let class_name = item_class_name(class.class);
        writeln!(markdown, "## {class_name}\n").unwrap();
        markdown.push_str("| Picture | Family | Variant | Rank | Grade | Value | Primary definition | Secondary definition | Family role | Generated possibilities |\n|---|---|---|---:|---:|---:|---:|---:|---|---|\n");
        for (kind_index, kind) in kinds.iter().enumerate() {
            let asset_name = format!(
                "class-{class_index:02}-kind-{kind_index:02}-{}.svg",
                slug(kind.name)
            );
            write_svg(
                &asset_dir.join(&asset_name),
                art.glyph(kind.glyph),
                kind.name,
            )?;
            let image = format!("<img src=\"../assets/player-guide/items/{asset_name}\" width=\"60\" height=\"69\" alt=\"{}\">", escape_xml(kind.name));
            if kind.variants.is_empty() {
                writeln!(
                    markdown,
                    "| {image} | {} | *(no generated variants)* | — | — | — | — | — | {} | — |",
                    escape_markdown_cell(kind.name),
                    capability_text(kind.capabilities)
                )
                .unwrap();
                rows += 1;
            }
            for variant in kind.variants {
                writeln!(
                    markdown,
                    "| {image} | {} | {} | {} | {} | {} | {} | {} | {} | {} |",
                    escape_markdown_cell(kind.name),
                    escape_markdown_cell(variant.name),
                    variant.rank,
                    variant.grade,
                    variant.base_value,
                    dice_text(variant.primary_dice),
                    dice_text(variant.secondary_dice),
                    capability_text(kind.capabilities),
                    variant_notes(variant),
                )
                .unwrap();
                rows += 1;
            }
        }
        markdown.push('\n');
    }
    fs::create_dir_all(root.join("docs/reference"))?;
    write_markdown(root.join("docs/reference/items.md"), markdown)?;
    Ok(rows)
}

fn full_monster_name(template: &ActorTemplate) -> String {
    let forms = template
        .form_names
        .iter()
        .filter(|entry| !entry.name.is_empty())
        .map(|entry| entry.name)
        .collect::<Vec<_>>();
    if forms.is_empty() {
        template.name.to_owned()
    } else {
        format!("{} ({})", template.name, forms.join(", "))
    }
}

fn monster_modes(flags: ActorModes) -> String {
    let labels = [
        (ActorModes::NEVER_NOTICES, "never notices"),
        (ActorModes::REJECTS_RECRUITING, "cannot be recruited"),
        (ActorModes::SHOP_RESTRICTED, "shop/action restriction"),
        (ActorModes::FLYING, "flies"),
        (ActorModes::LEVITATED, "levitates or clings to walls"),
        (ActorModes::SCANS_FLOOR, "scans floors or can be held"),
        (ActorModes::CANNOT_SEE, "blind"),
    ];
    let selected: Vec<_> = labels
        .into_iter()
        .filter_map(|(flag, label)| flags.contains(flag).then_some(label))
        .collect();
    if selected.is_empty() {
        "—".to_owned()
    } else {
        selected.join(", ")
    }
}

fn write_monster_reference(root: &Path, art: &GameArt) -> io::Result<usize> {
    let catalog = bestiary_catalog();
    let asset_dir = root.join("docs/assets/player-guide/monsters");
    fs::create_dir_all(&asset_dir)?;
    let mut markdown = String::from(
        "# Monster and character reference\n\n\
         This table contains every actor template, including playable hero classes, townspeople, and monsters. Each picture is the template's exact original VGA map symbol. `Hit dice` are rolled with the shown base; `XP` is the template reward. Lower pace values act more frequently. Armour and shield reduce attacks, while to-hit and damage improve offense. The six attributes are strength, intelligence, agility, wisdom, constitution, and charisma.\n\n\
         Form words in parentheses are the catalog's legal generated prefixes, such as colour or age. Some internal mode bits are context-dependent aliases in the original data; those are described together rather than assigned a false single meaning.\n\n",
    );
    let mut rows = 0;
    for (species_index, species) in catalog.species.iter().enumerate() {
        writeln!(markdown, "## {}\n", species.name).unwrap();
        markdown.push_str("| Picture | Template and forms | Level | Hit dice | XP | Pace | STR | INT | AGI | WIS | CON | CHA | Hit | Damage | Armour | Shield | Stealth | Modes |\n|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|\n");
        for (variant_index, template) in species.variants.iter().enumerate() {
            let display_name = full_monster_name(template);
            let asset_name = format!(
                "species-{species_index:02}-variant-{variant_index:02}-{}.svg",
                slug(template.name)
            );
            write_svg(
                &asset_dir.join(&asset_name),
                art.glyph(template.attributes.glyph),
                &display_name,
            )?;
            let image = format!("<img src=\"../assets/player-guide/monsters/{asset_name}\" width=\"60\" height=\"69\" alt=\"{}\">", escape_xml(&display_name));
            let a = template.attributes;
            writeln!(
                markdown,
                "| {image} | {} | {} | {} | {} | {} | {} | {} | {} | {} | {} | {} | {} | {} | {} | {} | {} | {} |",
                escape_markdown_cell(&display_name),
                a.base_level,
                dice_text(template.hit_dice.dice),
                template.hit_dice.experience,
                a.pace,
                a.strength,
                a.intelligence,
                a.agility,
                a.wisdom,
                a.constitution,
                a.charisma,
                a.to_hit,
                a.damage,
                a.armour_base,
                a.shield,
                a.stealth_base,
                monster_modes(a.modes),
            )
            .unwrap();
            rows += 1;
        }
        markdown.push('\n');
    }
    write_markdown(root.join("docs/reference/monsters.md"), markdown)?;
    Ok(rows)
}

fn expiry_text(expiry: ActionExpiry) -> String {
    match expiry {
        ActionExpiry::None => "instant or handler-controlled".to_owned(),
        ActionExpiry::DurationScale(scale) => format!("duration scale {scale}"),
        ActionExpiry::RequiredActorVariant(Some(variant)) => {
            format!("requires actor variant {variant}")
        }
        ActionExpiry::RequiredActorVariant(None) => "any actor variant".to_owned(),
    }
}

fn action_target_text(action: &ActionDefinition) -> &'static str {
    match (
        action.on_creature_handler != 0,
        action.on_lying_handler != 0,
        action.always_handler != 0,
    ) {
        (true, true, true) => "creature, item, and cell",
        (true, true, false) => "creature or item",
        (true, false, true) => "creature and cell",
        (false, true, true) => "item and cell",
        (true, false, false) => "creature",
        (false, true, false) => "item",
        (false, false, true) => "cell or self",
        (false, false, false) => "handler-defined",
    }
}

/// Player-facing descriptions for every action that appears in a spell list.
/// These say only what the translated handlers establish; they avoid exposing
/// opaque selector numbers that are useful to the engine but not to a player.
fn spell_effect_text(index: usize) -> &'static str {
    match index {
        0 => "Reveals dungeon geography on the map.",
        1 => "Reveals item locations.",
        2 => "Reveals edible items.",
        3 => "Reveals creature locations.",
        4 => "Reveals concealed traps.",
        5 => "Fires a magical projectile at one creature.",
        6 => "Applies the blessed condition.",
        7 => "Applies the cursed condition.",
        8 => "Attempts to kill one creature by command.",
        9 => "Attempts to hold one creature in place.",
        10 => "Suppresses one creature's motivation to act.",
        11 => "Temporarily charms one creature.",
        14 => "Creates water at the chosen location.",
        20 => "Freezes a creature or item.",
        21 => "Temporarily improves accuracy.",
        22 => "Temporarily improves damage.",
        23 => "Temporarily improves protection.",
        24 => "Makes a creature harder to hit.",
        25 => "Copies a spell into a spellbook page.",
        26 => "Combines spell effects through the spell-weaving system.",
        27 => "Repairs an item's condition.",
        28 => "Fires a lightning projectile.",
        29 => "Poisons a creature or item.",
        30 => "Grants temporary poison resistance.",
        31 => "Stuns one creature.",
        32 => "Creates an obscuring, harmful smoke field.",
        33 => "Moves the target through intervening terrain.",
        34 => "Spoils edible food.",
        35 => "Repels or harms undead creatures.",
        36 => "Removes poison.",
        37 => "Restores hit points.",
        38 => "Fires a bolt of flame.",
        39 => "Paralyzes one creature.",
        40 => "Turns an item into a light source.",
        41 => "Turns an item into a darkness source.",
        43 => "Purifies an item.",
        44 => "Makes an item impure.",
        45 => "Reveals a creature's disguised form.",
        46 => "Creates a field in which spells and speech fail.",
        49 => "Makes a target holy.",
        50 => "Makes a target unholy.",
        51 => "Invokes a divine prayer effect.",
        52 => "Places a curse on the target.",
        53 => "Removes a curse.",
        54 => "Identifies an item's true properties.",
        55 => "Projects cold through a line of cells.",
        56 => "Projects fire through a line of cells.",
        57 => "Projects lightning through a line of cells.",
        58 => "Reveals evil-aligned creatures or effects.",
        59 => "Reveals good-aligned creatures or effects.",
        60 => "Excavates a path through diggable terrain.",
        64 => "Teleports one target.",
        65 => "Makes a creature invisible.",
        66 => "Allows a creature to see invisible targets.",
        67 => "Protects against evil opponents or effects.",
        68 => "Protects against good opponents or effects.",
        69 => "Dispels active magic.",
        70 => "Paralyzes creatures in an area.",
        72 => "Removes fear.",
        74 => "Creates a persistent pool of water.",
        76 => "Grants sight in darkness.",
        77 => "Moves an item without carrying it.",
        78 => "Attempts to make a creature a follower.",
        79 => "Creates an expanding ball of fire.",
        80 => "Creates an expanding ball of lightning.",
        81 => "Creates an expanding ball of cold.",
        82 => "Summons a monster.",
        83 => "Removes blindness.",
        84 => "Expels hostile spiritual influence.",
        85 => "Grants flight.",
        86 => "Reveals magical items or effects.",
        87 => "Grants levitation.",
        88 => "Teleports the caster's group.",
        _ => "Definition-driven spell effect.",
    }
}

fn spell_membership(
    index: ActionDefinitionId,
    arcane: &BTreeSet<ActionDefinitionId>,
    divine: &BTreeSet<ActionDefinitionId>,
) -> &'static str {
    match (arcane.contains(&index), divine.contains(&index)) {
        (true, true) => "Arcane and divine",
        (true, false) => "Arcane",
        (false, true) => "Divine",
        (false, false) => "Not learnable as a spell",
    }
}

fn write_spell_reference(root: &Path, art: &GameArt) -> io::Result<usize> {
    let catalog = type_catalog();
    let asset_dir = root.join("docs/assets/player-guide/spells");
    fs::create_dir_all(&asset_dir)?;
    let arcane: BTreeSet<_> = catalog.arcane_spells.iter().copied().collect();
    let divine: BTreeSet<_> = catalog.divine_spells.iter().copied().collect();
    let mut markdown = String::from(
        "# Spell reference\n\n\
         These are all actions present in either the arcane or divine spell lists. Shared spells appear once and show both traditions. The image is the exact travelling or area-effect symbol from the action definition. A black cell is meaningful: that spell has no persistent map glyph and resolves directly or through its handler.\n\n\
         `Level` is the spell's required spell level, `mana` is paid when casting succeeds, and `action cost` feeds the turn scheduler. `Strength` and `duration scale` are definition inputs whose final effect can be modified by caster level, resistance, and the action handler.\n\n",
    );
    markdown.push_str("| Picture | ID | Spell | Tradition | Level | Mana | Action cost | Effect | Target handling | Duration or gate | Status text |\n|---|---:|---|---|---:|---:|---:|---|---|---|---|\n");
    let spell_ids: BTreeSet<_> = arcane.union(&divine).copied().collect();
    for index in &spell_ids {
        let action = catalog
            .action(*index)
            .expect("spell identities reference valid actions");
        let action_name = action.name.trim();
        let asset_name = format!("action-{index:02}-{}.svg", slug(action_name));
        write_svg(
            &asset_dir.join(&asset_name),
            art.glyph(action.glyph),
            action_name,
        )?;
        let image = format!("<img src=\"../assets/player-guide/spells/{asset_name}\" width=\"60\" height=\"69\" alt=\"{}\">", escape_xml(action_name));
        let condition = if action.condition_text.is_empty() {
            "—"
        } else {
            action.condition_text
        };
        writeln!(
            markdown,
            "| {image} | {index} | {} | {} | {} | {} | {} | {} | {} | {} | {} |",
            escape_markdown_cell(action.name),
            spell_membership(*index, &arcane, &divine),
            action.spell_level,
            action.mana_cost,
            action.action_cost,
            spell_effect_text(usize::from(*index)),
            action_target_text(action),
            expiry_text(action.expiry),
            escape_markdown_cell(condition),
        )
        .unwrap();
    }
    markdown.push_str(
        "\n## Tradition order\n\nThe spellbook menus preserve the following original ordering.\n\n",
    );
    for (name, indices) in [
        ("Arcane", &catalog.arcane_spells),
        ("Divine", &catalog.divine_spells),
    ] {
        writeln!(markdown, "### {name}\n").unwrap();
        for (ordinal, index) in indices.iter().enumerate() {
            writeln!(
                markdown,
                "{}. {} (action {})",
                ordinal + 1,
                catalog
                    .action(*index)
                    .expect("spell identities reference valid actions")
                    .name
                    .trim(),
                index
            )
            .unwrap();
        }
        markdown.push('\n');
    }
    write_markdown(root.join("docs/reference/spells.md"), markdown)?;
    Ok(spell_ids.len())
}

fn write_map_reference(root: &Path, art: &GameArt) -> io::Result<usize> {
    let catalog = item_catalog();
    let asset_dir = root.join("docs/assets/player-guide/map");
    fs::create_dir_all(&asset_dir)?;
    let mut markdown = String::from(
        "# Map symbols and fixtures\n\n\
         Map cells are 20 by 23 VGA pixels. A cell can contain terrain, floor items or fixtures, fields, and an actor; the renderer draws the highest-priority visible layer. Walls and rubble come from `VGATERR`; fixtures come from `VGAPIC`. All images below are direct lossless SVG transcriptions of those resources.\n\n\
         The floor has several visually varied rubble/floor tiles selected when a level is generated. Closed doors block movement and sight; `o` opens or closes an adjacent door, and locked doors may require the appropriate held lock tool. Concealed fixtures and traps are revealed with `s`.\n\n",
    );
    markdown
        .push_str("| Picture | Fixture family | Variants | Gameplay role |\n|---|---|---|---|\n");
    let fixtures = catalog.kinds(ItemClass::TerrainAndFixtures as u8);
    for (kind_index, kind) in fixtures.iter().enumerate() {
        let asset_name = format!("fixture-{kind_index:02}-{}.svg", slug(kind.name));
        write_svg(
            &asset_dir.join(&asset_name),
            art.glyph(kind.glyph),
            kind.name,
        )?;
        let variants = kind
            .variants
            .iter()
            .map(|variant| variant.name)
            .collect::<Vec<_>>()
            .join(", ");
        writeln!(
            markdown,
            "| <img src=\"../assets/player-guide/map/{asset_name}\" width=\"60\" height=\"69\" alt=\"{}\"> | {} | {} | {} |",
            escape_xml(kind.name),
            escape_markdown_cell(kind.name),
            escape_markdown_cell(&variants),
            capability_text(kind.capabilities),
        )
        .unwrap();
    }
    markdown.push_str("\n## Terrain tiles\n\n| Picture | Meaning |\n|---|---|\n");
    for (index, (name, tile)) in [
        ("floor variation 1", TerrainTile::VariationOne),
        ("floor variation 2", TerrainTile::VariationTwo),
        ("floor variation 3", TerrainTile::VariationThree),
        ("floor variation 4", TerrainTile::VariationFour),
        ("rubble", TerrainTile::Rubble),
        ("stone wall", TerrainTile::Wall),
    ]
    .into_iter()
    .enumerate()
    {
        let asset_name = format!("terrain-{index:02}-{}.svg", slug(name));
        write_svg(
            &asset_dir.join(&asset_name),
            &art.terrain[tile as usize],
            name,
        )?;
        writeln!(
            markdown,
            "| <img src=\"../assets/player-guide/map/{asset_name}\" width=\"60\" height=\"69\" alt=\"{name}\"> | {name} |"
        )
        .unwrap();
    }
    write_markdown(root.join("docs/reference/map-symbols.md"), markdown)?;
    Ok(fixtures.len() + 6)
}

/// Write generated Markdown with exactly one trailing newline.
fn write_markdown(path: PathBuf, mut markdown: String) -> io::Result<()> {
    while markdown.ends_with('\n') {
        markdown.pop();
    }
    markdown.push('\n');
    fs::write(path, markdown)
}

fn workspace_root() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR"))
        .parent()
        .and_then(Path::parent)
        .expect("qmajik crate must be two directories below the workspace")
        .to_owned()
}

fn main() -> io::Result<()> {
    let root = workspace_root();
    let resource_directory = root.join("original/game/qmajik");
    let art = GameArt::load(&resource_directory)?;
    let item_rows = write_item_reference(&root, &art)?;
    let monster_rows = write_monster_reference(&root, &art)?;
    let spell_rows = write_spell_reference(&root, &art)?;
    let map_rows = write_map_reference(&root, &art)?;
    let mut counts = BTreeMap::new();
    counts.insert("item rows", item_rows);
    counts.insert("monster rows", monster_rows);
    counts.insert("spell rows", spell_rows);
    counts.insert("map rows", map_rows);
    for (label, count) in counts {
        println!("generated {count:4} {label}");
    }
    Ok(())
}
