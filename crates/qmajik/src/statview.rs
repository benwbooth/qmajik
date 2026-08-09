//! Direct translation of `recomp/source/statview.c`.
//!
//! The DOS unit mixed status-panel drawing, line input, rumor-file I/O,
//! creature inspection, new-game construction, the exit panel, and the
//! get-from-pack command. Native Rust keeps those same nineteen entry points
//! in this module while passing semantic screen and host operations through a
//! service boundary.

use crate::actorsys::{apply_all_related_records, create_creature, ActorGameServices};
use crate::model::{
    Actor, ActorModes, ActorStateFlags, CharacterClass, EffectRecord, GameInt, GameState, GameWord,
    Id, Item, ItemFlags,
};
use crate::parley::ParleyState;
use crate::platform::SoundEffect;
use crate::poolmem::{free_record_chain, PoolState};
use crate::worldsys::{format_item_display_name, manufacture_item, ItemManufactureRequest};

const STATUS_PANEL_HIT_POINTS_LINE: u8 = 2;
const STATUS_PANEL_EXPERIENCE_LINE: u8 = 3;
const STATUS_PANEL_LEVEL_LINE: u8 = 4;
const STATUS_PANEL_ARMOR_LINE: u8 = 5;
const STATUS_PANEL_MANA_LINE: u8 = 6;
const STATUS_PANEL_TIME_LINE: u8 = 7;

const KEY_BACKSPACE: u8 = 8;
const KEY_RETURN: u8 = 13;
const KEY_ESCAPE: u8 = 27;
const DECIMAL_RADIX: u16 = 10;
const HEXADECIMAL_RADIX: u16 = 16;
const RUMOR_INTELLIGENCE_MINIMUM: u8 = 14;
const RUMOR_FAILURE_ROLL: GameInt = 20;
const RUMOR_FAILURE_LIMIT: GameInt = 10;
const RUMOR_ROTATION: i16 = 13;
const RUMOR_CHARACTER_BAND: i16 = 58;

const TAG_STRENGTH: GameWord = 1_030;
const TAG_TO_HIT_BONUS: GameWord = 1_032;
const TAG_DAMAGE_BONUS: GameWord = 1_033;
const TAG_ARMOUR_OR_POWER: GameWord = 1_034;
const TAG_SEEING: GameWord = 1_040;
const TAG_DEXTERITY: GameWord = 1_054;
const TAG_INTELLIGENCE: GameWord = 1_051;
const TAG_CONSTITUTION: GameWord = 1_121;
const TAG_CHARISMA: GameWord = 1_122;
const TAG_WISDOM: GameWord = 1_120;
const TAG_FASTENED_ITEM: GameWord = 1_003;
const TAG_ON_PICK_UP: GameWord = 1_004;
const TAG_ENTITY_ARRIVAL: GameWord = 1_008;

const EFFECT_QUANTITY: GameWord = 10;
const EFFECT_TRUE_SIGHT: GameWord = 57;
const EFFECT_HUNGER: GameWord = 89;
const EFFECT_MONSTER_KNOWLEDGE: GameWord = 168;
const EFFECT_CREATURE_DISGUISE: GameWord = 1_085;
const MASTER_VARIANT_MARK: GameWord = 0x8000;

const STAT_NAMES: [&str; 12] = [
    "strength",
    "dexterity",
    "constitution",
    "intelligence",
    "wisdom",
    "charisma",
    "to hit",
    "to damage",
    "hit points",
    "mana",
    "speed",
    "seeing",
];
const ATTRIBUTE_TAGS: [GameWord; 8] = [
    TAG_STRENGTH,
    TAG_DEXTERITY,
    TAG_CONSTITUTION,
    TAG_INTELLIGENCE,
    TAG_WISDOM,
    TAG_CHARISMA,
    TAG_TO_HIT_BONUS,
    TAG_DAMAGE_BONUS,
];
const CONDITION_EFFECT_KINDS: [GameWord; 30] = [
    0,
    48,
    56,
    74,
    75,
    76,
    0,
    0,
    137,
    127,
    128,
    0,
    134,
    0,
    135,
    143,
    0,
    0,
    151,
    MASTER_VARIANT_MARK | 20,
    9,
    29,
    42,
    50,
    65,
    80,
    94,
    126,
    93,
    168,
];
const CONDITION_DESCRIPTOR_INDICES: [usize; 30] = [
    138, 11, 71, 31, 70, 29, 65, 66, 139, 6, 7, 130, 131, 85, 132, 24, 87, 156, 113, 20, 99, 23,
    102, 30, 100, 101, 127, 128, 162, 170,
];

#[derive(Clone, Copy)]
/// Which byte of an actor supplies a condition shown on the status screen.
enum ActorFlagSource {
    /// Persistent or effect-driven [`ActorStateFlags`].
    State,
    /// Movement and physical-condition [`ActorModes`].
    Mode,
}

#[derive(Clone, Copy)]
/// Mapping from one actor bit to its human-readable condition descriptor.
struct FlagCondition {
    /// Actor flag byte against which `mask` is tested.
    source: ActorFlagSource,
    /// Single semantic actor flag to test.
    mask: u8,
    /// Index into the recovered status descriptor string catalog.
    descriptor_index: usize,
}

const FLAG_CONDITIONS: [FlagCondition; 7] = [
    FlagCondition {
        source: ActorFlagSource::State,
        mask: ActorStateFlags::SEES_THROUGH_WALLS,
        descriptor_index: 130,
    },
    FlagCondition {
        source: ActorFlagSource::State,
        mask: ActorStateFlags::CONFUSED,
        descriptor_index: 156,
    },
    FlagCondition {
        source: ActorFlagSource::State,
        mask: ActorStateFlags::HIDDEN,
        descriptor_index: 65,
    },
    FlagCondition {
        source: ActorFlagSource::State,
        mask: ActorStateFlags::SEES_HIDDEN,
        descriptor_index: 66,
    },
    FlagCondition {
        source: ActorFlagSource::Mode,
        mask: ActorModes::FLYING,
        descriptor_index: 85,
    },
    FlagCondition {
        source: ActorFlagSource::Mode,
        mask: ActorModes::LEVITATED,
        descriptor_index: 87,
    },
    FlagCondition {
        source: ActorFlagSource::Mode,
        mask: ActorModes::CANNOT_SEE,
        descriptor_index: 138,
    },
];

const CONDITION_TEXT_COLUMNS: usize = 35;
const FULLNESS_HUNGRY_BELOW: GameInt = 100;
const DISGUISED_KIND_SEVEN: u8 = 7;
const DISGUISED_KIND_EIGHT: u8 = 8;
const KIND_SEVEN_RESTORED_GLYPH: u8 = 168;
const KIND_EIGHT_RESTORED_GLYPH: u8 = 235;

// Exact shareware draw table. Rogue has a catalog entry but is deliberately
// absent; Bishop is the dual-tradition class in its place.
const HERO_VARIANTS: [usize; 16] = [
    CharacterClass::Fighter as usize,
    CharacterClass::Thief as usize,
    CharacterClass::Priest as usize,
    CharacterClass::Mage as usize,
    CharacterClass::Samurai as usize,
    CharacterClass::Ranger as usize,
    CharacterClass::Paladin as usize,
    CharacterClass::Knight as usize,
    CharacterClass::Ninja as usize,
    CharacterClass::Assassin as usize,
    CharacterClass::Bishop as usize,
    CharacterClass::Druid as usize,
    CharacterClass::Monk as usize,
    CharacterClass::Illusionist as usize,
    CharacterClass::Necromancer as usize,
    CharacterClass::Alchemist as usize,
];
const STARTING_ITEM_KINDS: [usize; 10] = [7, 8, 9, 10, 14, 16, 22, 24, 29, 30];
const TITLE_START_KEY: u8 = b's';
const HERO_KIND: usize = 0;
const HERO_FORM: usize = 0;
const HERO_START_LEVEL: GameInt = 20;
const HERO_START_MOVES: u16 = 10;
const HERO_START_EXPERIENCE: u32 = 50;
const HERO_EXPERIENCE_LEVEL_BASE: u8 = 2;
const HERO_EXPERIENCE_STEP: u32 = 524_288;
const START_ITEM_LEVEL_BASE: GameInt = 31;
const START_ITEM_LEVEL_ROLL: GameInt = 8;
const START_FIXED_ITEM_CLASS: u8 = 2;
const START_SECOND_ITEM_CLASS: u8 = 3;
const START_COMMON_ITEM_CLASS: u8 = 1;
const START_SECOND_ITEM_COUNT: usize = 4;
const START_COMMON_ITEM_COUNT: usize = 5;
const START_RANDOM_KIND_COUNT: GameInt = 7;

const TWO_HANDED_CATEGORY: GameWord = 0x0800;

const NEW_GAME_MENU_LINES: [&str; 3] = ["QUICK MAJIK", "(s)tart the game", "<ESC> out of game"];
const FAREWELL_LINES: [&str; 6] = [
    "QUICK MAJIK IS OVER",
    "thanks for playing QUICK MAJIK",
    "by NEUROSPORT",
    "see readme.doc for details on how to",
    "order the advanced player version",
    "any key to exit",
];

#[derive(Clone, Debug, Eq, PartialEq)]
/// Display row for status stat operations.
pub struct StatusStatRow {
    /// Player-facing or catalog name.
    pub name: &'static str,
    /// Actor's effective value after active effects and equipment.
    pub current: GameInt,
    /// Unmodified/base value shown beside the effective value.
    pub maximum: GameInt,
}

#[derive(Clone, Debug, Eq, PartialEq)]
/// Fully formatted, renderer-independent description of one inspected actor.
pub struct MonsterStatusScreen {
    /// Heading identifying whether the subject is the hero or a monster.
    pub title: &'static str,
    /// Six attribute rows in the original screen order.
    pub stat_rows: Vec<StatusStatRow>,
    /// Generated species/form name visible to the observer.
    pub species: String,
    /// Broad bestiary family used by the original status text.
    pub creature_type: String,
    /// Current character or monster level, not dungeon depth.
    pub level: u8,
    /// Human-readable alignment derived from the actor's alignment byte.
    pub alignment: String,
    /// Pre-wrapped lines, including `CONDITION: ` on the first rendered line.
    pub condition_lines: Vec<String>,
    /// Modal prompt printed after the last condition line.
    pub continue_prompt: &'static str,
}

/// Calls from `statview.c` into translated units or the native host. Pixel
/// coordinates do not cross this boundary: the SDL backend receives complete
/// panel lines and a semantic status sheet.
pub trait StatViewGameServices: ActorGameServices {
    /// Render status panel line.
    fn render_status_panel_line(&mut self, game: &GameState, line: u8, text: &str);
    /// Echo one typed glyph in the active text-entry field.
    fn echo_input_glyph(&mut self, glyph: u8);
    /// Erase the most recently echoed text-entry glyph.
    fn erase_input_glyph(&mut self);
    /// Load text resource.
    fn load_text_resource(&mut self, name: &str) -> Option<String>;
    /// Sum matching active and equipment effects on an actor.
    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: GameWord,
        base: GameInt,
    ) -> GameInt;
    /// Choose related record.
    fn choose_related_record(&mut self, game: &GameState, actor: Id<Actor>) -> String;
    /// Render monster status screen.
    fn render_monster_status_screen(&mut self, screen: &MonsterStatusScreen);
    /// Restore the border saved before entering an alternate text screen.
    fn restore_alternate_text_border(&mut self);
    /// Switch from the game view to the full-width alternate text layout.
    fn enter_alternate_text_layout(&mut self);
    /// Initialize the normal map, status, and message text regions.
    fn initialize_graphics_text_layout(&mut self);
    /// Redraw every cell in the visible map viewport.
    fn redraw_map_viewport(&mut self, game: &mut GameState);
    /// Render new game menu.
    fn render_new_game_menu(&mut self, lines: &[&str; 3]);
    /// Render farewell panel.
    fn render_farewell_panel(&mut self, lines: &[&str; 6]);
    /// Shut down native resources and terminate after a fatal UI error.
    fn shutdown_and_exit(&mut self, status: i32) -> !;
    /// Return `true` when the pack rejected the item and dropped it.
    fn insert_inventory_chain(
        &mut self,
        pool: &mut PoolState,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> bool;
    /// Choose pack item.
    fn choose_pack_item(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        choices: &[Id<Item>],
    ) -> Option<Id<Item>>;
    /// Allocate a detached copy of an item record and its effects.
    fn clone_item_record(
        &mut self,
        pool: &mut PoolState,
        game: &mut GameState,
        source: Id<Item>,
    ) -> Id<Item>;
    /// Return `true` on the recovered unlink failure condition.
    fn unlink_inventory_chain(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> bool;
    /// Run item tag until handled.
    fn run_item_tag_until_handled(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
    ) -> bool;
    /// Visit an item's effect chain while permitting handlers to detach nodes.
    fn walk_mutating_item_effects(&mut self, game: &mut GameState, item: Id<Item>, tag: GameWord);
    /// Select held item.
    fn select_held_item(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Id<Item>>;
    /// Abort after detecting an impossible cell-chain ownership invariant.
    fn report_cell_group_failure(&mut self, code: &str) -> !;
}

fn actor_effect(game: &GameState, actor: Id<Actor>, kind: GameWord) -> Option<Id<EffectRecord>> {
    game.effects
        .find_by_kind(game.actors.get(actor).effects, kind)
}

fn item_effect(game: &GameState, item: Id<Item>, kind: GameWord) -> Option<Id<EffectRecord>> {
    game.effects
        .find_by_kind(game.items.get(item).effects, kind)
}

fn detach_and_free_actor_effect(
    pool: &mut PoolState,
    game: &mut GameState,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) {
    let mut head = game.actors.get(actor).effects;
    game.effects.detach(&mut head, effect);
    game.actors.get_mut(actor).effects = head;
    free_record_chain(pool, &mut game.effects, Some(effect));
}

fn detach_and_free_item_effect(
    pool: &mut PoolState,
    game: &mut GameState,
    item: Id<Item>,
    effect: Id<EffectRecord>,
) {
    let mut head = game.items.get(item).effects;
    game.effects.detach(&mut head, effect);
    game.items.get_mut(item).effects = head;
    free_record_chain(pool, &mut game.effects, Some(effect));
}

/// Redraw every compact side-panel statistic for the focused actor.
///
/// C: `statview.c::refresh_creature_panel`.
// @c-function refresh_creature_panel
pub fn refresh_creature_panel(
    game: &GameState,
    services: &mut impl StatViewGameServices,
    actor: Id<Actor>,
) {
    draw_hit_points(game, services, actor);
    draw_experience(game, services, actor);
    draw_level(game, services, actor);
    draw_armor_class(game, services, actor);
    draw_mana(game, services, actor);
}

/// Draw `Royal City`, `City Sewers`, or the numeric `DunLev` depth heading.
///
/// C: `statview.c::draw_dungeon_level_heading`.
// @c-function draw_dungeon_level_heading
pub fn draw_dungeon_level_heading(game: &GameState, services: &mut impl StatViewGameServices) {
    let text = match game.dungeon_level {
        1 => "Royal City".to_owned(),
        2 => "City Sewers".to_owned(),
        level => format!("DunLev {level}"),
    };
    services.render_status_panel_line(game, 1, &text);
}

/// Draw the actor's current hit points as the side-panel `HPS` value.
///
/// C: `statview.c::draw_hit_points`.
// @c-function draw_hit_points
pub fn draw_hit_points(
    game: &GameState,
    services: &mut impl StatViewGameServices,
    actor: Id<Actor>,
) {
    services.render_status_panel_line(
        game,
        STATUS_PANEL_HIT_POINTS_LINE,
        &format!("HPS:{}", game.actors.get(actor).stats.hit_points),
    );
}

/// Draw total accumulated experience points as the side-panel `EPS` value.
///
/// EPS is intentionally a 32-bit total and reaches seven digits for the
/// pre-levelled shareware hero.
///
/// C: `statview.c::draw_experience`.
// @c-function draw_experience
pub fn draw_experience(
    game: &GameState,
    services: &mut impl StatViewGameServices,
    actor: Id<Actor>,
) {
    services.render_status_panel_line(
        game,
        STATUS_PANEL_EXPERIENCE_LINE,
        &format!("EPS:{}", game.actors.get(actor).stats.experience),
    );
}

/// Draw character/creature level as `LEV`, distinct from dungeon depth.
///
/// C: `statview.c::draw_level`.
// @c-function draw_level
pub fn draw_level(game: &GameState, services: &mut impl StatViewGameServices, actor: Id<Actor>) {
    services.render_status_panel_line(
        game,
        STATUS_PANEL_LEVEL_LINE,
        &format!("LEV:{}", game.actors.get(actor).level),
    );
}

/// Draw effective armour class as `AC` after active armour/power effects.
///
/// C: `statview.c::draw_armor_class`.
// @c-function draw_armor_class
pub fn draw_armor_class(
    game: &GameState,
    services: &mut impl StatViewGameServices,
    actor: Id<Actor>,
) {
    let armour_base = GameInt::from(game.actors.get(actor).stats.armour_base);
    let armour = services.total_actor_effect(game, actor, TAG_ARMOUR_OR_POWER, armour_base);
    services.render_status_panel_line(game, STATUS_PANEL_ARMOR_LINE, &format!("AC:{armour}"));
}

/// Draw the actor's current spendable spell mana.
///
/// C: `statview.c::draw_mana`.
// @c-function draw_mana
pub fn draw_mana(game: &GameState, services: &mut impl StatViewGameServices, actor: Id<Actor>) {
    services.render_status_panel_line(
        game,
        STATUS_PANEL_MANA_LINE,
        &format!("MANA:{}", game.actors.get(actor).stats.mana),
    );
}

/// Draw the wrapping scheduler tick as `TIME`; this is not the calendar clock.
///
/// C: `statview.c::draw_time`.
// @c-function draw_time
pub fn draw_time(game: &GameState, services: &mut impl StatViewGameServices) {
    services.render_status_panel_line(
        game,
        STATUS_PANEL_TIME_LINE,
        &format!("TIME:{}", game.game_clock),
    );
}

/// Read a line of typed text at the pen position: printable keys echo
/// through the shared one-character string, backspace steps back one
/// character width and repaints the square from the wipe tile, and
/// return or escape ends the line.
/// C: `statview.c::read_text_input`.
// @c-function read_text_input
pub fn read_text_input(services: &mut impl StatViewGameServices) -> String {
    let mut text = Vec::new();
    loop {
        let key = services.read_key_code();
        match key {
            key if key == u16::from(KEY_RETURN) || key == u16::from(KEY_ESCAPE) => break,
            key if key == u16::from(KEY_BACKSPACE) => {
                if text.pop().is_some() {
                    services.erase_input_glyph();
                }
            }
            glyph => {
                let glyph = glyph as u8;
                text.push(glyph);
                services.echo_input_glyph(glyph);
            }
        }
    }
    String::from_utf8_lossy(&text).into_owned()
}

/// Read one key and echo it at the pen position (escape is not echoed).
/// C: `statview.c::read_and_echo_key`.
// @c-function read_and_echo_key
pub fn read_and_echo_key(services: &mut impl StatViewGameServices) -> u8 {
    let key = services.read_key_code() as u8;
    if key != KEY_ESCAPE {
        services.echo_input_glyph(key);
    }
    key
}

/// Parse an unsigned int decimal number, or hexadecimal after "0x"; any
/// other character yields zero.
/// C: `statview.c::parse_number`.
// @c-function parse_number
pub fn parse_number(text: &[u8]) -> u16 {
    let (base, digits) = if text.starts_with(b"0x") {
        (HEXADECIMAL_RADIX, &text[2..])
    } else {
        (DECIMAL_RADIX, text)
    };
    let mut parsed = 0_u16;
    for &character in digits {
        let digit = if character.is_ascii_digit() {
            u16::from(character - b'0')
        } else {
            let folded = character & 0xDF;
            if (b'A'..=b'F').contains(&folded) {
                u16::from(folded - b'A') + 10
            } else {
                return 0;
            }
        };
        parsed = parsed.wrapping_mul(base).wrapping_add(digit);
    }
    parsed
}

/// Undo the rumor cipher: characters at or above 'A' rotate back by
/// thirteen within a fifty-eight-character band.
/// C: `statview.c::decode_rumor`.
// @c-function decode_rumor
pub fn decode_rumor(text: &mut [u8]) {
    for character in text {
        if *character >= b'A' {
            let mut rotated = i16::from(*character - b'A') - RUMOR_ROTATION;
            if rotated < 0 {
                rotated += RUMOR_CHARACTER_BAND;
            }
            *character = b'A' + rotated as u8;
        }
    }
}

/// Pick a random line from rumors.h: the first line holds the rumor
/// count, a d(count) roll picks how many lines to read into the buffer,
/// and the last one read is decoded in place.
/// C: `statview.c::show_random_rumor`.
// @c-function show_random_rumor
pub fn show_random_rumor(services: &mut impl StatViewGameServices) -> String {
    let Some(file) = services.load_text_resource("rumors.h") else {
        return "no rumors today".to_owned();
    };
    let mut lines = file.lines();
    let Some(count_line) = lines.next() else {
        return "no rumors today".to_owned();
    };
    let rumor_count = parse_number(count_line.trim_start_matches(' ').as_bytes()) as GameInt;
    if rumor_count <= 0 {
        return "no rumors today".to_owned();
    }
    let selected = services.random_below(rumor_count) as usize;
    let Some(encoded) = lines.nth(selected - 1) else {
        return "no rumors today".to_owned();
    };
    let mut decoded = encoded.as_bytes().to_vec();
    decode_rumor(&mut decoded);
    String::from_utf8_lossy(&decoded).into_owned()
}

/// Reading a rumor: an acting creature with base intelligence under
/// fourteen fails half the time; otherwise a decoded rumor prints.
/// C: `statview.c::show_rumor_event`. The recovered argument is unused; the
/// intelligence check is against the shared focus actor.
// @c-function show_rumor_event
pub fn show_rumor_event(
    game: &GameState,
    services: &mut impl StatViewGameServices,
    _actor: Id<Actor>,
) {
    let focus = game
        .focus_actor
        .expect("show_rumor_event requires the shared focus actor");
    if game.actors.get(focus).stats.base_stats[3] < RUMOR_INTELLIGENCE_MINIMUM
        && services.random_below(RUMOR_FAILURE_ROLL) < RUMOR_FAILURE_LIMIT
    {
        services.write_message_line("it is unintelligable");
    } else {
        services.write_message_line("you decode it, it says:");
        let rumor = show_random_rumor(services);
        services.write_message_line(&rumor);
    }
}

fn append_condition(lines: &mut Vec<String>, current: &mut String, detail: &str) {
    if current.len() + detail.len() > CONDITION_TEXT_COLUMNS {
        lines.push(std::mem::take(current));
        current.push_str(detail);
        current.push(',');
    } else {
        current.push_str(detail);
        current.push(',');
    }
}

fn condition_text(game: &GameState, descriptor_index: usize) -> &str {
    game.type_catalog
        .required_action(descriptor_index as u16)
        .condition_text
}

fn build_stat_rows(
    game: &GameState,
    services: &mut impl StatViewGameServices,
    subject: Id<Actor>,
) -> Vec<StatusStatRow> {
    let actor = game.actors.get(subject).clone();
    let mut rows = Vec::with_capacity(STAT_NAMES.len());
    for stat_index in 0..actor.stats.working_stats.len() {
        rows.push(StatusStatRow {
            name: STAT_NAMES[stat_index],
            current: services.total_actor_effect(
                game,
                subject,
                ATTRIBUTE_TAGS[stat_index],
                GameInt::from(actor.stats.base_stats[stat_index]),
            ),
            maximum: GameInt::from(actor.stats.working_stats[stat_index]),
        });
    }
    rows.push(StatusStatRow {
        name: STAT_NAMES[6],
        current: services.total_actor_effect(
            game,
            subject,
            ATTRIBUTE_TAGS[6],
            GameInt::from(actor.stats.to_hit),
        ),
        maximum: GameInt::from(actor.stats.to_hit),
    });
    rows.push(StatusStatRow {
        name: STAT_NAMES[7],
        current: services.total_actor_effect(
            game,
            subject,
            ATTRIBUTE_TAGS[7],
            GameInt::from(actor.stats.damage),
        ),
        maximum: GameInt::from(actor.stats.damage),
    });
    rows.push(StatusStatRow {
        name: STAT_NAMES[8],
        current: actor.stats.hit_points,
        maximum: actor.stats.maximum_hit_points,
    });
    rows.push(StatusStatRow {
        name: STAT_NAMES[9],
        current: GameInt::from(actor.stats.mana),
        maximum: GameInt::from(actor.stats.maximum_mana),
    });
    rows.push(StatusStatRow {
        name: STAT_NAMES[10],
        current: services.pace_after_effects(game, subject) as GameInt,
        maximum: GameInt::from(actor.stats.working_pace),
    });
    rows.push(StatusStatRow {
        name: STAT_NAMES[11],
        current: services.total_actor_effect(
            game,
            subject,
            TAG_SEEING,
            GameInt::from(actor.stats.stealth),
        ),
        maximum: GameInt::from(actor.stats.stealth),
    });
    rows
}

fn build_condition_lines(game: &GameState, subject: Id<Actor>, species_known: bool) -> Vec<String> {
    if !species_known {
        return vec!["CONDITION: ".to_owned()];
    }

    let actor = game.actors.get(subject);
    let mut lines = Vec::new();
    let mut current = "CONDITION: ".to_owned();
    let mut wrote_condition = false;

    for condition in FLAG_CONDITIONS {
        let present = match condition.source {
            ActorFlagSource::State => actor.state_flags.contains(condition.mask),
            ActorFlagSource::Mode => actor.modes.contains(condition.mask),
        };
        if present {
            append_condition(
                &mut lines,
                &mut current,
                condition_text(game, condition.descriptor_index),
            );
            wrote_condition = true;
        }
    }

    for (kind, descriptor_index) in CONDITION_EFFECT_KINDS
        .into_iter()
        .zip(CONDITION_DESCRIPTOR_INDICES)
    {
        if kind == 0 {
            continue;
        }
        let Some(effect) = actor_effect(game, subject, kind) else {
            continue;
        };
        if game.effects.get(effect).magnitude == 0 {
            continue;
        }
        append_condition(
            &mut lines,
            &mut current,
            condition_text(game, descriptor_index),
        );
        wrote_condition = true;
    }

    if let Some(hunger) = actor_effect(game, subject, EFFECT_HUNGER) {
        if game.effects.get(hunger).magnitude < FULLNESS_HUNGRY_BELOW {
            if current.len() + "hungry".len() > CONDITION_TEXT_COLUMNS {
                lines.push(current);
                lines.push("hungry".to_owned());
            } else {
                current.push_str("hungry");
                lines.push(current);
            }
            return lines;
        }
    }

    if wrote_condition {
        let _ = current.pop();
        lines.push(current);
    }
    lines
}

/// Draw the full-screen MONSTER STATUS sheet: the twelve stat rows as
/// "cur/max" pairs, the species/type names (masked as Human townsperson
/// while a creature-disguise effect holds and the hero lacks true sight
/// counter, which instead strips the disguise and restores the glyph),
/// level, alignment, and the CONDITION line assembled from the flag
/// masks and effect kinds, wrapping at the panel edge; a hunger effect
/// below the satiated threshold appends "hungry".  Waits for a key and
/// clears the screen again.  maximum_or_condition_written and
/// current_or_condition_row are reused scratch: the stat pair while
/// listing stats, then a wrote-a-condition flag and the wrap row while
/// listing conditions.
/// C: `statview.c::draw_monster_status_screen`.
// @c-function draw_monster_status_screen
pub fn draw_monster_status_screen(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl StatViewGameServices,
    subject: Id<Actor>,
) {
    let stat_rows = build_stat_rows(game, services, subject);
    let hero = game
        .hero
        .expect("draw_monster_status_screen requires the shared hero");

    let mut species_known = true;
    if let Some(disguise) = actor_effect(game, subject, EFFECT_CREATURE_DISGUISE) {
        if actor_effect(game, hero, EFFECT_TRUE_SIGHT).is_some() {
            detach_and_free_actor_effect(pool, game, subject, disguise);
            match game.actors.get(subject).kind_index {
                DISGUISED_KIND_SEVEN => {
                    game.actors.get_mut(subject).glyph = KIND_SEVEN_RESTORED_GLYPH;
                }
                DISGUISED_KIND_EIGHT => {
                    game.actors.get_mut(subject).glyph = KIND_EIGHT_RESTORED_GLYPH;
                }
                _ => {}
            }
        } else {
            species_known = false;
        }
    }

    let actor = game.actors.get(subject);
    let (species, creature_type) = if species_known {
        let species = game.bestiary.required_species(actor.kind_index);
        (
            species.name.to_owned(),
            species.variants[usize::from(actor.variant.0)]
                .name
                .to_owned(),
        )
    } else {
        ("Human".to_owned(), "townsperson".to_owned())
    };
    let screen = MonsterStatusScreen {
        title: "MONSTER STATUS",
        stat_rows,
        species,
        creature_type,
        level: actor.level,
        alignment: services.choose_related_record(game, subject),
        condition_lines: build_condition_lines(game, subject, species_known),
        continue_prompt: "  any key to continue",
    };
    services.render_monster_status_screen(&screen);
    let _ = read_and_echo_key(services);
    services.restore_alternate_text_border();
}

/// The S (monster status) action: pick a target square and require a
/// visible creature there; its status screen shows when it is the hero,
/// one of the hero's own (owner == hero), or the hero holds the
/// Knowledge (a kind-0xa8 effect).  Afterwards the map view, panel
/// lines and level heading are redrawn.
/// C: `statview.c::show_monster_status`.
// @c-function show_monster_status
pub fn show_monster_status(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl StatViewGameServices,
    actor: Id<Actor>,
) {
    let Some(position) = services.pick_map_target(game, actor) else {
        return;
    };
    let target = game
        .map
        .contains(position)
        .then(|| game.map.cell(position).actor)
        .flatten();
    let hero = game
        .hero
        .expect("show_monster_status requires the shared hero");
    let Some(target) = target else {
        services.write_message_line("can't see a monster there!");
        return;
    };
    if !services.actor_is_visible_from(game, game.actors.get(hero).position, target) {
        services.write_message_line("can't see a monster there!");
        return;
    }

    let target_record = game.actors.get(target);
    let knowledge = target == hero
        || target_record.leader == Some(hero)
        || actor_effect(game, hero, EFFECT_MONSTER_KNOWLEDGE).is_some();
    if !knowledge {
        services.write_message_line("you don't have the Knowledge yet!");
        return;
    }

    services.enter_alternate_text_layout();
    draw_monster_status_screen(pool, game, services, target);
    services.initialize_graphics_text_layout();
    services.redraw_map_viewport(game);
    refresh_creature_panel(game, services, hero);
    draw_dungeon_level_heading(game, services);
}

fn create_starting_item(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl StatViewGameServices,
    hero: Id<Actor>,
    item_class: u8,
    kind: Option<usize>,
) {
    let level = START_ITEM_LEVEL_BASE - services.random_below(START_ITEM_LEVEL_ROLL);
    let item = manufacture_item(
        game,
        services,
        ItemManufactureRequest {
            item_class,
            kind,
            variant: None,
            level,
            enchantment: None,
            property_group: None,
        },
    )
    .expect("the recovered starting-item tables must manufacture an item");
    let _ = services.insert_inventory_chain(pool, game, hero, item);
}

/// Show the title menu ((s)tart / escape to the exit panel), then build
/// the shared_game_state.hero: kind zero with one of sixteen starting variants, hunting
/// (state bit 1) with ten turn credits, experience seeded at 50 doubled
/// once per level past two (additions capped at 524288), and a pack of
/// one class-2 item, four class-3 items, five random class-1 items and
/// five class-1 items from the kind table - all marked identified.  The
/// shared_game_state.hero lands in the shared_game_state.hero pointer and the first party slot.
/// C: `statview.c::setup_new_game`.
// @c-function setup_new_game
pub fn setup_new_game(
    pool: &mut PoolState,
    game: &mut GameState,
    parley: &mut ParleyState,
    services: &mut impl StatViewGameServices,
) -> Id<Actor> {
    services.enter_alternate_text_layout();
    services.render_new_game_menu(&NEW_GAME_MENU_LINES);
    loop {
        services.write_message_line("Choose one > ");
        match read_and_echo_key(services) {
            KEY_ESCAPE => draw_six_line_panel(services),
            TITLE_START_KEY => break,
            _ => {}
        }
    }

    let variant =
        HERO_VARIANTS[(services.random_below(HERO_VARIANTS.len() as GameInt) - 1) as usize];
    let hero = create_creature(
        pool,
        game,
        services,
        Some(HERO_KIND),
        Some(variant),
        Some(HERO_FORM),
        HERO_START_LEVEL,
    )
    .expect("the recovered hero template must create a creature");
    apply_all_related_records(pool, game, hero);
    {
        let actor = game.actors.get_mut(hero);
        actor.state_flags.insert(ActorStateFlags::HUNTING);
        actor.stored_moves = HERO_START_MOVES;
        // This shareware scenario supplies a level-20 sample hero rather than
        // a new level-one character. Its seven-digit EPS total is built with
        // the same doubling/large-step curve used by advancement. The first
        // later kill runs the normal level loop and can award several levels.
        let mut experience = HERO_START_EXPERIENCE;
        for _ in 0..actor.level.saturating_sub(HERO_EXPERIENCE_LEVEL_BASE) {
            experience = if experience < HERO_EXPERIENCE_STEP {
                experience + experience
            } else {
                experience + HERO_EXPERIENCE_STEP
            };
        }
        actor.stats.experience = experience;
    }

    create_starting_item(pool, game, services, hero, START_FIXED_ITEM_CLASS, None);
    for _ in 0..START_SECOND_ITEM_COUNT {
        create_starting_item(pool, game, services, hero, START_SECOND_ITEM_CLASS, None);
    }
    for _ in 0..START_COMMON_ITEM_COUNT {
        let kind = (services.random_below(START_RANDOM_KIND_COUNT) - 1) as usize;
        create_starting_item(
            pool,
            game,
            services,
            hero,
            START_COMMON_ITEM_CLASS,
            Some(kind),
        );
    }
    for _ in 0..START_COMMON_ITEM_COUNT {
        let kind = STARTING_ITEM_KINDS
            [(services.random_below(STARTING_ITEM_KINDS.len() as GameInt) - 1) as usize];
        create_starting_item(
            pool,
            game,
            services,
            hero,
            START_COMMON_ITEM_CLASS,
            Some(kind),
        );
    }

    let mut item = game.actors.get(hero).inventory;
    while let Some(item_id) = item {
        game.items
            .get_mut(item_id)
            .flags
            .insert(ItemFlags::IDENTIFIED);
        item = game.items.get(item_id).next;
    }
    game.hero = Some(hero);
    parley.party_slots.clear();
    parley.party_slots.push(hero);
    services.initialize_graphics_text_layout();
    hero
}

/// Draw the six farewell lines, wait for a key, shut the graphics mode
/// down and leave the program with exit code 1.
/// C: `statview.c::draw_six_line_panel`.
// @c-function draw_six_line_panel
pub fn draw_six_line_panel(services: &mut impl StatViewGameServices) -> ! {
    services.enter_alternate_text_layout();
    services.render_farewell_panel(&FAREWELL_LINES);
    let _ = services.read_key_code();
    services.shutdown_and_exit(1)
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
/// Decoded four-bit relationship among right hand, left hand, and shield arm.
///
/// Bits are preserved from the recovered branch table: right occupied, left
/// occupied, left equals shield, and left equals right. Equality is tested on
/// optional record handles, so some nominal states also encode equality among
/// empty slots and must remain distinct for exact behavior.
enum HandState {
    /// Neither hand contains an item and neither equality bit is set.
    Empty = 0,
    /// Only the right hand contains an item.
    RightOccupied = 1,
    /// Only the left hand contains an item.
    LeftOccupied = 2,
    /// Both hands contain distinct items.
    BothSeparate = 3,
    /// Empty left and shield slots compare equal.
    LeftEqualsShield = 4,
    /// Right hand occupied while empty left and shield slots compare equal.
    RightAndLeftShield = 5,
    /// Left hand holds the same item as the shield arm.
    LeftOccupiedShield = 6,
    /// Both hands occupied and the left item is also equipped as the shield.
    BothWithLeftShield = 7,
    /// Left and right slots compare equal, usually because both are empty.
    LeftEqualsRight = 8,
    /// Right occupied with the remaining empty slots sharing a null handle.
    RightAndShared = 9,
    /// Left occupied while its handle relationships form an invalid sharing.
    LeftAndShared = 10,
    /// Both hands refer to one two-handed item.
    BothShared = 11,
    /// Empty hand slots and shield comparisons produce both equality bits.
    LeftShieldAndShared = 12,
    /// Right occupied plus an impossible shared shield relationship.
    RightShieldShared = 13,
    /// Left/shield occupied plus an impossible right-hand relationship.
    LeftShieldShared = 14,
    /// All occupancy and equality bits are set; treated as invalid sharing.
    AllRelations = 15,
}

impl HandState {
    fn from_bits(bits: u8) -> Self {
        match bits {
            0 => Self::Empty,
            1 => Self::RightOccupied,
            2 => Self::LeftOccupied,
            3 => Self::BothSeparate,
            4 => Self::LeftEqualsShield,
            5 => Self::RightAndLeftShield,
            6 => Self::LeftOccupiedShield,
            7 => Self::BothWithLeftShield,
            8 => Self::LeftEqualsRight,
            9 => Self::RightAndShared,
            10 => Self::LeftAndShared,
            11 => Self::BothShared,
            12 => Self::LeftShieldAndShared,
            13 => Self::RightShieldShared,
            14 => Self::LeftShieldShared,
            15 => Self::AllRelations,
            _ => unreachable!("the hand relation mask is four bits"),
        }
    }

    const fn is_invalid_shared_relation(self) -> bool {
        matches!(
            self,
            Self::RightAndShared
                | Self::LeftAndShared
                | Self::RightShieldShared
                | Self::LeftShieldShared
                | Self::AllRelations
        )
    }
}

#[derive(Clone, Copy)]
/// Snapshot of the three equipment slots consulted by pack operations.
struct HandItems {
    /// Item in the actor's right hand.
    right: Option<Id<Item>>,
    /// Item in the actor's left hand.
    left: Option<Id<Item>>,
    /// Item strapped to the shield-arm slot.
    shield: Option<Id<Item>>,
}

fn equipment_hands(game: &GameState, actor: Id<Actor>) -> HandItems {
    let equipment = game.actors.get(actor).equipment.as_ref().expect(
        "get_item_from_pack checks that the actor has equipment slots before reading hands",
    );
    HandItems {
        right: equipment.right_hand(),
        left: equipment.left_hand(),
        shield: equipment.items[crate::model::EquipmentSlots::SHIELD_ARM],
    }
}

fn set_right_hand(game: &mut GameState, actor: Id<Actor>, item: Option<Id<Item>>) {
    game.actors
        .get_mut(actor)
        .equipment
        .as_mut()
        .expect("the actor has equipment slots")
        .set_right_hand(item);
}

fn set_left_hand(game: &mut GameState, actor: Id<Actor>, item: Option<Id<Item>>) {
    game.actors
        .get_mut(actor)
        .equipment
        .as_mut()
        .expect("the actor has equipment slots")
        .set_left_hand(item);
}

fn parse_c_long_to_game_int(text: &str) -> GameInt {
    let bytes = text.as_bytes();
    let mut index = 0;
    while bytes.get(index).is_some_and(u8::is_ascii_whitespace) {
        index += 1;
    }
    let sign = match bytes.get(index) {
        Some(b'-') => {
            index += 1;
            -1_i32
        }
        Some(b'+') => {
            index += 1;
            1_i32
        }
        _ => 1_i32,
    };
    let mut value = 0_i32;
    while let Some(digit) = bytes.get(index).copied().filter(u8::is_ascii_digit) {
        value = value.wrapping_mul(10).wrapping_add(i32::from(digit - b'0'));
        index += 1;
    }
    value.wrapping_mul(sign) as GameInt
}

fn collect_pack_choices(game: &GameState, actor: Id<Actor>) -> Vec<Id<Item>> {
    let mut choices = Vec::new();
    let mut cursor = game.actors.get(actor).inventory;
    while let Some(mut item) = cursor {
        if !game.items.get(item).flags.contains(ItemFlags::IN_PILE) {
            choices.push(item);
        }
        while game.items.get(item).flags.contains(ItemFlags::CHAINED) {
            let Some(next) = game.items.get(item).next else {
                break;
            };
            item = next;
        }
        cursor = game.items.get(item).next;
    }
    choices
}

fn describe_pack_return(
    game: &mut GameState,
    services: &mut impl StatViewGameServices,
    item: Id<Item>,
) {
    let name = format_item_display_name(game, services, item);
    services.write_message_line(&format!("the{name} goes in the pack."));
}

fn restore_item_to_pack(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl StatViewGameServices,
    actor: Id<Actor>,
    item: Id<Item>,
) {
    let _ = services.insert_inventory_chain(pool, game, actor, item);
}

fn return_held_item_to_pack(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl StatViewGameServices,
    actor: Id<Actor>,
    item: Id<Item>,
) -> bool {
    if services.run_item_tag_until_handled(game, item, TAG_FASTENED_ITEM) {
        return false;
    }
    let _ = services.insert_inventory_chain(pool, game, actor, item);
    describe_pack_return(game, services, item);
    true
}

fn finish_pack_action(
    game: &mut GameState,
    services: &mut impl StatViewGameServices,
    actor: Id<Actor>,
) -> bool {
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(pace);
    true
}

/// The G (get from pack) action: list the unburied pack items, let the
/// player pick one and possibly split a stacked quantity, then put it in
/// a hand.  hand_state sums 1 right hand full, 2 left full, 4 left is
/// the shield arm's item, 8 left equals right; two-handed items
/// (categories bit 0x800) empty both hands first.  A displaced item's
/// kind-0x3eb handlers may veto letting go (the take is undone); the
/// clone of a split stack runs its kind-0x3f0 arrival actions and the
/// taken item its kind-0x3ec actions.  Taking costs one action's worth
/// of turn credit.
/// C: `statview.c::get_item_from_pack`.
// @c-function get_item_from_pack
pub fn get_item_from_pack(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl StatViewGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.actors.get(actor).equipment.is_none() {
        services.write_message_line("monster has no hands or is crippled");
        return false;
    }
    if game.actors.get(actor).inventory.is_none() {
        services.write_message_line("nothing in pack");
        return false;
    }
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        services.write_message_line("too hard to rummage in pack while flying ");
        return false;
    }

    let choices = collect_pack_choices(game, actor);
    if choices.is_empty() {
        services.write_message_line("nothing in pack");
        return false;
    }
    let Some(mut selected) = services.choose_pack_item(game, actor, &choices) else {
        services.write_message_line("nothing removed");
        return false;
    };

    let mut amount = 1;
    let mut quantity_effect = item_effect(game, selected, EFFECT_QUANTITY);
    if let Some(effect) = quantity_effect {
        let available = game.effects.get(effect).magnitude;
        if available > 1 {
            let item_name = format_item_display_name(game, services, selected);
            services.write_message_line(&item_name);
            services.write_message_line(&format!("How many? [0 - {available}] "));
            amount = parse_c_long_to_game_int(&read_text_input(services));
            if amount == 0 {
                services.write_message_line("nothing taken");
                return false;
            }
        }
    }

    let categories = {
        let item = game.items.get(selected);
        game.item_catalog.kind(item.item_class, item.kind).variants[usize::from(item.variant)]
            .categories
    };
    let hands = equipment_hands(game, actor);
    let mut hand_bits = 0_u8;
    if hands.right.is_some() {
        hand_bits |= 1;
    }
    if hands.left.is_some() {
        hand_bits |= 2;
    }
    if hands.left == hands.shield {
        hand_bits |= 4;
    }
    if hands.left == hands.right {
        hand_bits |= 8;
    }
    let hand_state = HandState::from_bits(hand_bits);

    if let Some(effect) = quantity_effect {
        if game.effects.get(effect).magnitude > amount {
            let copy = services.clone_item_record(pool, game, selected);
            let actor_position = game.actors.get(actor).position;
            game.items.get_mut(copy).row = actor_position.row;
            game.items.get_mut(copy).column = actor_position.column;
            let _ = services.run_item_tag_until_handled(game, copy, TAG_ENTITY_ARRIVAL);
            game.effects.get_mut(effect).magnitude -= amount;
            quantity_effect = item_effect(game, copy, EFFECT_QUANTITY);
            if let Some(copy_quantity) = quantity_effect {
                if amount > 1 {
                    game.effects.get_mut(copy_quantity).magnitude = amount;
                } else {
                    detach_and_free_item_effect(pool, game, copy, copy_quantity);
                }
            }
            selected = copy;
        } else if services.unlink_inventory_chain(game, actor, selected) {
            services.report_cell_group_failure("gt1");
        }
    } else if services.unlink_inventory_chain(game, actor, selected) {
        services.report_cell_group_failure("gt1");
    }

    if categories & TWO_HANDED_CATEGORY != 0 {
        if hand_state.is_invalid_shared_relation() {
            services.report_cell_group_failure("gt2");
        }

        let selected_name = format_item_display_name(game, services, selected);
        services.write_message_line(&format!("the{selected_name} requires two hands."));

        if matches!(
            hand_state,
            HandState::RightOccupied
                | HandState::BothSeparate
                | HandState::RightAndLeftShield
                | HandState::BothShared
        ) {
            let right = hands
                .right
                .expect("the hand-state mask says the right hand is occupied");
            if !return_held_item_to_pack(pool, game, services, actor, right) {
                restore_item_to_pack(pool, game, services, actor, selected);
                return finish_pack_action(game, services, actor);
            }
        }
        if matches!(
            hand_state,
            HandState::LeftOccupied | HandState::BothSeparate
        ) {
            let left = hands
                .left
                .expect("the hand-state mask says the left hand is occupied");
            if !return_held_item_to_pack(pool, game, services, actor, left) {
                restore_item_to_pack(pool, game, services, actor, selected);
                return finish_pack_action(game, services, actor);
            }
        }
        if matches!(
            hand_state,
            HandState::LeftOccupiedShield | HandState::BothWithLeftShield
        ) {
            let shield = hands
                .shield
                .expect("the hand-state mask says the shield arm is occupied");
            let shield_name = format_item_display_name(game, services, shield);
            services.write_message_line(&format!("You will have to remove the{shield_name} first"));
            restore_item_to_pack(pool, game, services, actor, selected);
            return false;
        }
        set_left_hand(game, actor, Some(selected));
        set_right_hand(game, actor, Some(selected));
    } else {
        if hand_state.is_invalid_shared_relation() {
            services.report_cell_group_failure("gt3");
        }

        if matches!(
            hand_state,
            HandState::RightOccupied | HandState::RightAndLeftShield
        ) {
            set_left_hand(game, actor, Some(selected));
        }
        if matches!(
            hand_state,
            HandState::Empty
                | HandState::LeftOccupied
                | HandState::LeftEqualsShield
                | HandState::LeftOccupiedShield
                | HandState::LeftEqualsRight
                | HandState::LeftShieldAndShared
        ) {
            set_right_hand(game, actor, Some(selected));
        }

        if hand_state == HandState::BothWithLeftShield {
            let right = hands
                .right
                .expect("the hand-state mask says the right hand is occupied");
            if !return_held_item_to_pack(pool, game, services, actor, right) {
                restore_item_to_pack(pool, game, services, actor, selected);
                return finish_pack_action(game, services, actor);
            }
            set_right_hand(game, actor, Some(selected));
        }

        if hand_state == HandState::BothSeparate {
            services.write_message_line("Put in which hand? ");
            let held = services.select_held_item(game, actor);
            if held == hands.right {
                let right = hands
                    .right
                    .expect("the hand-state mask says the right hand is occupied");
                if !return_held_item_to_pack(pool, game, services, actor, right) {
                    restore_item_to_pack(pool, game, services, actor, selected);
                    return finish_pack_action(game, services, actor);
                }
                set_right_hand(game, actor, Some(selected));
            } else if held == hands.left {
                let left = hands
                    .left
                    .expect("the hand-state mask says the left hand is occupied");
                if !return_held_item_to_pack(pool, game, services, actor, left) {
                    restore_item_to_pack(pool, game, services, actor, selected);
                    return finish_pack_action(game, services, actor);
                }
                set_left_hand(game, actor, Some(selected));
            } else {
                restore_item_to_pack(pool, game, services, actor, selected);
                services.write_message_line("aborted");
                return false;
            }
        }

        if hand_state == HandState::BothShared {
            let shared = hands
                .left
                .expect("the hand-state mask says both hands share an item");
            if services.run_item_tag_until_handled(game, shared, TAG_FASTENED_ITEM) {
                restore_item_to_pack(pool, game, services, actor, selected);
                return finish_pack_action(game, services, actor);
            }
            let _ = services.insert_inventory_chain(pool, game, actor, shared);
            describe_pack_return(game, services, shared);
            set_right_hand(game, actor, Some(selected));
            set_left_hand(game, actor, None);
        }
    }

    services.play_sound_effect(SoundEffect::BurstDescending);
    let selected_name = format_item_display_name(game, services, selected);
    services.write_message_line(&format!("the{selected_name} is taken from the pack."));
    let actor_position = game.actors.get(actor).position;
    game.items.get_mut(selected).row = actor_position.row;
    game.items.get_mut(selected).column = actor_position.column;
    services.walk_mutating_item_effects(game, selected, TAG_ON_PICK_UP);
    finish_pack_action(game, services, actor)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{
        test_catalog_slice, test_catalog_text, ActionDefinition, Actor, EffectRecord,
    };

    #[test]
    fn number_parser_preserves_the_recovered_c_rules() {
        assert_eq!(parse_number(b"1234"), 1_234);
        assert_eq!(parse_number(b"0x1f"), 31);
        assert_eq!(parse_number(b"0X1f"), 0);
        assert_eq!(parse_number(b"1A"), 20);
        assert_eq!(parse_number(b"65536"), 0);
        assert_eq!(parse_number(b"12?"), 0);
    }

    #[test]
    fn rumor_decoder_rotates_only_the_recovered_character_band() {
        let mut text = b" ANz!".to_vec();
        decode_rumor(&mut text);
        assert_eq!(text, b" nAm!");
    }

    #[test]
    fn condition_builder_uses_semantic_flags_effects_and_wrapping() {
        let mut game = GameState::default();
        game.type_catalog.actions = test_catalog_slice(
            (0..171)
                .map(|index| ActionDefinition {
                    id: index,
                    condition_text: test_catalog_text(format!("condition-{index}")),
                    ..ActionDefinition::default()
                })
                .collect(),
        );
        let actor = game.actors.insert(Actor {
            state_flags: ActorStateFlags(ActorStateFlags::CONFUSED),
            modes: ActorModes(ActorModes::FLYING),
            ..Actor::default()
        });
        let hunger = game.effects.insert(EffectRecord {
            kind: EFFECT_HUNGER,
            magnitude: 99,
            ..EffectRecord::default()
        });
        game.actors.get_mut(actor).effects = Some(hunger);

        assert_eq!(
            build_condition_lines(&game, actor, true),
            vec![
                "CONDITION: condition-156,".to_owned(),
                "condition-85,hungry".to_owned(),
            ]
        );
        assert_eq!(
            build_condition_lines(&game, actor, false),
            vec!["CONDITION: ".to_owned()]
        );
    }

    #[test]
    fn null_hand_relations_match_c_pointer_equality() {
        assert_eq!(HandState::from_bits(4 | 8), HandState::LeftShieldAndShared);
        assert_eq!(HandState::from_bits(3), HandState::BothSeparate);
        assert!(HandState::from_bits(15).is_invalid_shared_relation());
    }

    #[test]
    fn pack_choices_skip_buried_items_and_chained_followers() {
        let mut game = GameState::default();
        let actor = game.actors.insert(Actor::default());
        let first = game.items.insert(Item {
            flags: ItemFlags(ItemFlags::CHAINED),
            ..Item::default()
        });
        let follower = game.items.insert(Item {
            flags: ItemFlags(ItemFlags::IN_PILE),
            ..Item::default()
        });
        let final_item = game.items.insert(Item::default());
        game.items.get_mut(first).next = Some(follower);
        game.items.get_mut(follower).previous = Some(first);
        game.items.get_mut(follower).next = Some(final_item);
        game.items.get_mut(final_item).previous = Some(follower);
        game.actors.get_mut(actor).inventory = Some(first);

        assert_eq!(collect_pack_choices(&game, actor), vec![first, final_item]);
    }
}
