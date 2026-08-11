//! Direct translation of `recomp/source/actorsys.c`.
//!
//! The recovered C unit aggregates actor descriptions, creature construction,
//! population, death, monster AI, and focused-actor spawning. Native Rust uses
//! typed arena identities and structured catalogs; packed bestiary images and
//! pointer tables do not cross this module boundary.

use crate::campaign::population_rules;
use crate::catalog_symbols::{ActionId, EffectKindId, EffectTagId};
use crate::cellrm::{
    add_object_chain_to_cell, cell_accepts_object, detach_object_chain, place_cell_payload,
    place_on_map, remove_creature_at, CellGameServices,
};
use crate::model::{
    action_definition_from_record_kind, Actor, ActorAdjective, ActorAttribute, ActorGrant,
    ActorModes, ActorSpeciesKind, ActorStateFlags, ActorTemperament, ActorTemplate, CatalogEffect,
    CatalogRecordTag, CharacterClass, EffectRecord, EquipmentSlot, GameInt, GameState, GameWord,
    HumanVariant, Id, Item, ItemCategoryFlags, ItemClass, Position, SpellTraditions, WeaponKind,
};
use crate::platform::{GameKey, KeyInput, MessageSink, RandomSource, SoundEffect, SoundSink};
use crate::poolmem::{
    allocate_creature_record, allocate_equipment_slots, allocate_pool_record, free_record_chain,
    PoolState,
};
use crate::worldsys::{
    attach_item_effect, drop_hoard, manufacture_item, manufacture_spell_library,
    ItemManufactureRequest, WorldGameServices,
};

const RANDOM_CHOICE: GameInt = -1;
const FACTORY_MAXIMUM_LEVEL: GameInt = 30;

// Live effect records preserve the recovered high-bit action-reference word.
// Static catalog entries use CatalogEffect instead of exposing this packing.
// Effect identities consumed while manufacturing, describing, following, or
// destroying actors. Numeric identities remain data-protocol values, so names
// carry the semantics without pretending combinable identifiers are an enum.
// Creature-description table limits, special forms, and restored VGA glyphs.
const DESCRIPTION_PREFIX: &str = "";
const DESCRIPTION_SEPARATOR: &str = " ";
const DESCRIPTION_FALLBACK: &str = "townsperson";
const TRUE_SIGHT_ALERT: &str = "you see through the disguise!";
const SECONDARY_DESCRIPTION_SEPARATOR: &str = " ";
const CORPSE_SUFFIX: &str = " corpse";

// Bounded placement searches grow outward from an origin instead of scanning
// the whole dungeon. Separate limits preserve the two recovered algorithms.
const FIRST_SEARCH_RADIUS: GameInt = 2;
const SEARCH_RADIUS_GROWTH: GameInt = 2;
const SEARCH_ATTEMPTS_PER_RADIUS: usize = 32;
const SEARCH_RADIUS_LIMIT: GameInt = 65;
const NEARBY_ATTEMPTS_PER_RADIUS: usize = 16;
const NEARBY_RADIUS_LIMIT: GameInt = 16;

// Creature-factory scaling. Division intentionally truncates like Turbo C and
// all fixed-width results retain the original wrap/saturation behavior.
const LEVEL_VARIATION_ROLL: GameInt = 4;
const NONLEVELLED_LEVEL_ROLL: GameInt = 5;
const LEVEL_SCALING_DIVISOR: u8 = 10;
const DEFENCE_SCALING_DIVISOR: u16 = 4;
const STAT_SCALING_DIVISOR: u8 = 5;
const HERO_EXPERIENCE_PER_LEVEL: u32 = 250;
const HERO_LIGHTNING_RESISTANCE_LEVEL: u8 = 10;
const HERO_SEE_HIDDEN_LEVEL: u8 = 16;
const HERO_SECOND_POWER_LEVEL: u8 = 20;
const HERO_THIRD_POWER_LEVEL: u8 = 25;
const SHALLOW_DEPTH_LIMIT: GameInt = 20;
const MIDDLE_DEPTH_LIMIT: GameInt = 50;
const DEEP_DEPTH_LIMIT: GameInt = 70;
const SHALLOW_PACE_ROLL: GameInt = 3;
const SHALLOW_PACE_BASE: GameInt = 3;
const MIDDLE_PACE_ROLL: GameInt = 2;
const MIDDLE_PACE_BASE: GameInt = 2;
const DEEP_PACE_ROLL: GameInt = 2;
const MORALE_BASE: GameInt = 4;
const MORALE_DIE_FACES: GameInt = 4;
const CREATURE_KIND_ROLL: GameInt = 22;
const GENERATION_LEVEL_DIVISOR: GameInt = 3;
const TIMID_DISCARDED_ROLL: GameInt = 3;
const TIMID_TEST_ROLL: GameInt = 10;
const TIMID_TEST_LIMIT: GameInt = 6;

// Starting equipment and spell-library generation policy for levelled human
// actors. Tradition values are data selectors, not combinable Rust state.
const SPECIAL_WEAPON_ROLL: GameInt = 20;
const SPECIAL_WEAPON_THRESHOLD: GameInt = 11;
const PERCENT_ROLL: GameInt = 100;
const PREFERRED_CLASS_DIVISOR: GameInt = 5;
const PREFERRED_CLASS_BASE: GameInt = 1;
const GENERAL_WEAPON_THRESHOLD: GameInt = 51;
const LIBRARY_LEVEL_DIVISOR: GameInt = 3;
const LIBRARY_MINIMUM_LEVEL: GameInt = 1;
// Status classification and advancement curve. random_below is one-based, so
// rolls below 6 and 3 correspond to 25% and 10% respectively.
const STATUS_BAND_COUNT: usize = 5;
const FILTER_CAPACITY: usize = 20;
const LEVEL_GROWTH_ROLL: GameInt = 20;
const COMMON_GROWTH_LIMIT: GameInt = 6;
const UNCOMMON_GROWTH_LIMIT: GameInt = 3;
const LEVEL_STAT_DIVISOR: GameInt = 5;
const ADVANCEMENT_BASE_GAIN: GameInt = 1;
const EXPERIENCE_REQUIREMENT_INCREMENT: u32 = 262_144;

// Death cleanup, feedback, and retained party/name-record limits.
const DEATH_LOOT_LEVEL_DIVISOR: GameInt = 9;
const DEATH_LOOT_MINIMUM: GameInt = 1;
const CORPSE_ROLL: GameInt = 20;
const CORPSE_THRESHOLD: GameInt = 8;

const POPULATION_BAND_DEPTH_DIVISOR: GameInt = 2;
const POPULATION_MAXIMUM_BAND_SIZE: GameInt = 10;
const POPULATION_BAND_DECAY_ROLL: GameInt = 10;
const POPULATION_BAND_DECAY_THRESHOLD: GameInt = 5;
const POPULATION_BAND_DECAY_DIVISOR: GameInt = 4;
const POPULATION_TURN_DELAY_ROLL: GameInt = 10;
const POPULATION_TURN_DELAY_BASE: GameInt = 1;

const AI_PICKUP_ROLL: GameInt = 20;
const AI_PICKUP_THRESHOLD: GameInt = 11;
const AI_PICKUP_APPEARANCE_LIMIT: u8 = 50;
const AI_LOW_INTELLIGENCE_LIMIT: u8 = 10;
const AI_LOW_INTELLIGENCE_DISTANCE: GameInt = 25;
const AI_MIDDLE_INTELLIGENCE_LIMIT: u8 = 15;
const AI_MIDDLE_INTELLIGENCE_DISTANCE: GameInt = 50;
const AI_FAR_DISTANCE: GameInt = 5;
const AI_ADJACENT_DISTANCE: GameInt = 2;
const AI_REVEAL_THRESHOLD: GameInt = 80;
const AI_PRIMARY_STRATEGY_PERCENT: GameInt = 75;
const AI_FIRST_FLEEING_BAND: usize = 3;
const AI_SITUATION_TARGET_VISIBLE: GameWord = 0x0001;
const AI_SITUATION_TARGET_FAR: GameWord = 0x0004;
const AI_SITUATION_TARGET_ADJACENT: GameWord = 0x0008;
const AI_SITUATION_FLEEING: GameWord = 0x0040;
const AI_SITUATION_TARGET_NOT_VISIBLE: GameWord = 0x0080;
const AI_SITUATION_TARGET_MIDDLE_DISTANCE: GameWord = 0x0800;
const AI_SITUATION_IDLE: GameWord = 0x8000;

const LEVEL_CELL_ENTITY_FORM: usize = 0;
const ENTITY_TURN_DELAY: GameInt = 10;
const FIRST_DUNGEON_LEVEL: GameInt = 1;
const FIRST_DUNGEON_ENTITY_LEVEL: GameInt = 10;
const DUNGEON_ENTITY_LEVEL_BONUS: GameInt = 10;
const SPAWN_POPULATION_LIMIT: usize = 50;
const SPAWN_STRENGTH_DIVISOR: GameInt = 6;
const SPAWN_OPTIONAL_EFFECT_THRESHOLD: GameInt = 51;
const SPAWN_FIRST_TURN_DELAY: GameInt = 2;
const FOCUS_ACTION_ROLL: GameInt = 20;
const RANDOM_FOCUS_SKIP_THRESHOLD: GameInt = 4;
const RANDOM_FOCUS_RELEASE_THRESHOLD: GameInt = 14;
const SOURCE_FOCUS_VARIANT_THRESHOLD: GameInt = 11;
const SOURCE_FOCUS_RELEASE_THRESHOLD: GameInt = 5;

/// Creature families with a recovered replacement glyph after true sight
/// removes their townsperson disguise.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
enum DisguiseRevealFamily {
    /// Family seven reveals the ordinary human-shaped glyph.
    HumanShaped,
    /// Family eight reveals the vampire-shaped glyph.
    VampireShaped,
    /// Family sixteen reveals the spirit-shaped glyph.
    SpiritShaped,
    /// Human-family townspeople retain one of their town glyphs.
    Townsperson,
}

/// Glyph restored after true sight removes a creature disguise.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
enum DisguiseRevealGlyph {
    /// Ordinary human-shaped reveal.
    Human = b'H',
    /// Vampire-shaped reveal.
    Vampire = b'V',
    /// Spirit-shaped CP437 symbol.
    Spirit = 15,
    /// Special human-template reveal.
    SpecialTownsperson = b'I',
    /// Ordinary townsperson reveal.
    Townsperson = b'F',
}

impl DisguiseRevealFamily {
    /// Decode the subset of actor-family indexes with explicit reveal art.
    const fn from_kind_index(kind_index: u8) -> Option<Self> {
        match kind_index {
            7 => Some(Self::HumanShaped),
            8 => Some(Self::VampireShaped),
            16 => Some(Self::SpiritShaped),
            0 => Some(Self::Townsperson),
            _ => None,
        }
    }
}

/// Calls owned by the other recovered translation units. The eventual game
/// composition implements these with real translated modules and SDL I/O.
pub trait ActorGameServices:
    CellGameServices + WorldGameServices + SoundSink + MessageSink + KeyInput
{
    /// Draw level.
    fn draw_level(&mut self, game: &GameState, actor: Id<Actor>);
    /// Draw experience.
    fn draw_experience(&mut self, game: &GameState, actor: Id<Actor>);
    /// Refresh creature panel.
    fn refresh_creature_panel(&mut self, game: &GameState, actor: Id<Actor>);
    /// Draw six line panel.
    fn draw_six_line_panel(&mut self, game: &GameState);
    /// Compute scheduler pace after active and equipment modifiers.
    fn pace_after_effects(&mut self, game: &GameState, actor: Id<Actor>) -> GameWord;
    /// Update actor rest.
    fn update_actor_rest(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Update actor awareness.
    fn update_actor_awareness(&mut self, game: &mut GameState, actor: Id<Actor>) -> bool;
    /// Run ai action.
    fn run_ai_action(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        action: Id<EffectRecord>,
    ) -> bool;
    /// Prompt for and validate a visible map target.
    fn pick_map_target(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Position>;
}

fn prepend_actor_effect(
    game: &mut GameState,
    actor: Id<Actor>,
    effect: EffectRecord,
) -> Id<EffectRecord> {
    let mut head = game.actors.get(actor).effects;
    let id = game.effects.prepend(&mut head, effect);
    game.actors.get_mut(actor).effects = head;
    id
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

fn set_actor_state(game: &mut GameState, actor: Id<Actor>, state: u8) {
    game.actors
        .get_mut(actor)
        .state_flags
        .set_exclusive_mode(state);
}

fn append_inventory_chain(game: &mut GameState, actor: Id<Actor>, chain: Id<Item>) {
    let old_head = game.actors.get(actor).inventory;
    let mut tail = chain;
    while let Some(next) = game.items.get(tail).next {
        tail = next;
    }
    game.items.get_mut(chain).previous = None;
    game.items.get_mut(tail).next = old_head;
    if let Some(old_head) = old_head {
        game.items.get_mut(old_head).previous = Some(tail);
    }
    game.actors.get_mut(actor).inventory = Some(chain);
}

fn actor_variant(game: &GameState, actor: Id<Actor>) -> &ActorTemplate {
    let actor = game.actors.get(actor);
    &game.bestiary.required_species(actor.kind_index).variants[usize::from(actor.variant.0)]
}

/// Picks the phrase appended after the creature's name: a random one of
/// the nine choices while it is disguised (effect kind 0x43d), otherwise
/// the one its temperament selects.
/// C: `actorsys.c::choose_related_record`.
// @c-function choose_related_record
pub fn choose_related_record(
    game: &GameState,
    random: &mut impl RandomSource,
    owner: Id<Actor>,
) -> String {
    let actor = game.actors.get(owner);
    let ordinal = if game
        .effects
        .find_by_kind(actor.effects, EffectKindId::CreatureDisguise.id())
        .is_some()
    {
        (random.random_below(ActorTemperament::ALL.len() as GameInt) - 1) as u8
    } else {
        actor.disposition.temperament()
    };
    let temperament = ActorTemperament::from_ordinal(ordinal)
        .unwrap_or_else(|| panic!("invalid actor temperament {ordinal}"));
    game.bestiary
        .temperament_description(temperament)
        .unwrap_or_else(|| panic!("missing description for {temperament:?}"))
        .to_owned()
}

/// Builds the creature's display name in its dedicated scratch buffer.  A kind-0x95
/// name-slot effect short-circuits to its stored name.  A disguise
/// (kind 0x43d) reads as "townsperson" unless the hero carries true sight
/// (kind 0x39), in which case the disguise is stripped, the square marked
/// changed, and the true glyph restored per kind.  Otherwise the name is
/// the kind-0x1c number effects' adjectives followed by the template
/// name, plus a temperament phrase when the acting creature has effect
/// 0x39; a confused hero (state flag 0x10) reads it garbled.
/// C: `actorsys.c::describe_related_owner`.
// @c-function describe_related_owner
pub fn describe_related_owner(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    owner: Id<Actor>,
) -> String {
    let effects = game.actors.get(owner).effects;
    if let Some(name) = game
        .effects
        .find_by_kind(effects, EffectKindId::NameSlot.id())
        .and_then(|record| {
            usize::try_from(game.effects.get(record).magnitude)
                .ok()
                .and_then(|index| game.item_catalog.name_slots.get(index))
        })
    {
        return name.clone();
    }

    if let Some(disguise) = game
        .effects
        .find_by_kind(effects, EffectKindId::CreatureDisguise.id())
    {
        let hero_has_true_sight = game.hero.is_some_and(|hero| {
            game.effects
                .find_by_kind(game.actors.get(hero).effects, EffectKindId::TrueSight.id())
                .is_some()
        });
        if !hero_has_true_sight {
            return DESCRIPTION_FALLBACK.to_owned();
        }
        services.write_message_line(TRUE_SIGHT_ALERT);
        detach_and_free_actor_effect(pool, game, owner, disguise);
        let position = game.actors.get(owner).position;
        game.map.cell_mut(position).screen.display_dirty = true;
        let actor = game.actors.get_mut(owner);
        actor.glyph = match DisguiseRevealFamily::from_kind_index(actor.kind_index) {
            Some(DisguiseRevealFamily::HumanShaped) => DisguiseRevealGlyph::Human as u8,
            Some(DisguiseRevealFamily::VampireShaped) => DisguiseRevealGlyph::Vampire as u8,
            Some(DisguiseRevealFamily::SpiritShaped) => DisguiseRevealGlyph::Spirit as u8,
            Some(DisguiseRevealFamily::Townsperson)
                if actor.variant.0 == HumanVariant::Illusionist as u8 =>
            {
                DisguiseRevealGlyph::SpecialTownsperson as u8
            }
            Some(DisguiseRevealFamily::Townsperson) => DisguiseRevealGlyph::Townsperson as u8,
            _ => actor.glyph,
        };
    }

    let actor = game.actors.get(owner).clone();
    let template = actor_variant(game, owner).clone();
    let mut text = String::from(DESCRIPTION_PREFIX);
    let mut cursor = game
        .effects
        .find_by_kind(actor.effects, EffectKindId::Adjective.id());
    while let Some(record) = cursor {
        let magnitude = game.effects.get(record).magnitude;
        let form_name = if magnitude == ActorAdjective::Were as GameInt {
            Some(game.bestiary.global_form_name)
        } else {
            usize::try_from(magnitude)
                .ok()
                .and_then(|index| template.form_names.get(index))
                .map(|entry| entry.name)
        };
        // The recovered effect identifier is reused by some non-form data.
        // Only an index actually declared by this creature template is a
        // display adjective; invalid values leave the ordinary species name.
        if let Some(form_name) = form_name {
            text.push_str(form_name);
            text.push_str(DESCRIPTION_SEPARATOR);
        }
        cursor = game
            .effects
            .find_by_kind(game.effects.get(record).next, EffectKindId::Adjective.id());
    }
    text.push_str(template.name);

    let focus_has_true_sight = game.focus_actor.is_some_and(|focus| {
        game.effects
            .find_by_kind(game.actors.get(focus).effects, EffectKindId::TrueSight.id())
            .is_some()
    });
    if focus_has_true_sight {
        text.push_str(SECONDARY_DESCRIPTION_SEPARATOR);
        text.push_str(&choose_related_record(game, services, owner));
    }
    if game.hero.is_some_and(|hero| {
        game.actors
            .get(hero)
            .state_flags
            .contains(ActorStateFlags::CONFUSED)
    }) {
        let mut bytes = text.into_bytes();
        crate::worldsys::randomize_text(services, &mut bytes);
        text = String::from_utf8_lossy(&bytes).into_owned();
    }
    text
}

/// Formats `"<template name> corpse"` from the kind-0x8d record's stored
/// creature coordinates.  The name is built in a stack buffer whose
/// address is returned, as the original binary does.  The item bearing
/// the corpse effect is not otherwise needed here.
/// C: `actorsys.c::format_corpse_name`.
// @c-function format_corpse_name
pub fn format_corpse_name(game: &GameState, record: Id<EffectRecord>) -> String {
    let identity = game.effects.get(record);
    let template = &game
        .bestiary
        .required_species(identity.strength as u8)
        .variants[identity.magnitude as usize];
    format!("{}{}", template.name, CORPSE_SUFFIX)
}

/// Attach one granted effect to a creature from a semantic catalog template.
/// The template distinguishes a direct kind from an action reference; an
/// action supplies the strength and, when the template leaves it zero, the
/// handler. Packing the action marker happens only when the live record is
/// written.
/// C: `actorsys.c::add_described_entry`.
// @c-function add_described_entry
pub fn add_described_entry(
    pool: &mut PoolState,
    game: &mut GameState,
    owner: Id<Actor>,
    descriptor: ActorGrant,
    magnitude: GameInt,
) -> Id<EffectRecord> {
    let entry = allocate_pool_record(pool, game);
    let action = descriptor
        .effect
        .action_definition()
        .and_then(|id| game.type_catalog.action(id));
    *game.effects.get_mut(entry) = EffectRecord {
        kind: descriptor.effect.record_kind(),
        magnitude,
        tag: descriptor.tag.record_tag(),
        handler: if descriptor.handler != 0 {
            descriptor.handler
        } else {
            action.map_or(0, |definition| definition.handler)
        },
        strength: action.map_or(0, |definition| definition.strength as GameInt),
        ..EffectRecord::default()
    };
    game.effects.get_mut(entry).previous = None;
    game.effects.get_mut(entry).next = game.actors.get(owner).effects;
    if let Some(old_head) = game.actors.get(owner).effects {
        game.effects.get_mut(old_head).previous = Some(entry);
    }
    game.actors.get_mut(owner).effects = Some(entry);
    entry
}

/// Attaches the stock effect kind 0x8092 (master variant 0x92, tag 0x3f3)
/// at the creature's own level, then arms the record with mode 1.
/// C: `actorsys.c::add_default_entry`.
// @c-function add_default_entry
pub fn add_default_entry(pool: &mut PoolState, game: &mut GameState, owner: Id<Actor>) {
    let level = GameInt::from(game.actors.get(owner).level);
    let action_id = ActionId::WakeupArea.id();
    let action = game.type_catalog.required_action(action_id);
    let grant = ActorGrant {
        effect: CatalogEffect::Action(action_id),
        handler: action.handler,
        tag: CatalogRecordTag::Family(EffectTagId::InnateActorAction.id()),
    };
    add_described_entry(pool, game, owner, grant, level);
    set_actor_state(game, owner, ActorStateFlags::HUNTING);
}

/// Count a kind's leading templates whose level passes the gate.
/// C: `actorsys.c::count_templates_within_level`.
// @c-function count_templates_within_level
pub fn count_templates_within_level(game: &GameState, group: usize, level: GameInt) -> usize {
    game.bestiary
        .required_species(group as u8)
        .variants
        .iter()
        .take_while(|template| GameInt::from(template.attributes.base_level) <= level)
        .count()
}

/// Count the container's leading descriptor ids whose short-descriptor
/// rank passes the gate.
/// C: `actorsys.c::count_level_ids`.
// @c-function count_level_ids
pub fn count_level_ids(_game: &GameState, template: &ActorTemplate, level: GameInt) -> usize {
    template
        .form_names
        .iter()
        .take_while(|entry| GameInt::from(entry.rank) <= level)
        .count()
}

/// Pick a species that can actually produce a creature at `level` for the
/// small-map "one species for the whole floor" population mode.
///
/// The recovered DOS campaign starts deep enough that every rolled family has
/// an eligible template.  The native full campaign starts at depth one, where
/// several families (for example Vampires) have no rank-one variant.  Keeping
/// such a roll forever made the population retry loop spin without advancing,
/// so the title disappeared but the first map was never completed.  Selecting
/// from the compatible families preserves the intended single-species floor
/// while making the expanded level-one campaign total and deterministic.
fn choose_single_species_kind(
    game: &GameState,
    services: &mut impl RandomSource,
    level: GameInt,
) -> Option<usize> {
    let eligible = || {
        game.bestiary.species.iter().filter_map(|species| {
            let kind = species.kind as usize;
            (kind < CREATURE_KIND_ROLL as usize
                && species.kind != ActorSpeciesKind::Mold
                && species.kind != ActorSpeciesKind::CarnivorousPlant
                && species
                    .variants
                    .first()
                    .is_some_and(|template| GameInt::from(template.attributes.base_level) <= level))
            .then_some(kind)
        })
    };
    let candidate_count = eligible().count();
    if candidate_count == 0 {
        return None;
    }
    let selected = (services.random_below(candidate_count as GameInt) - 1) as usize;
    eligible().nth(selected)
}

/// column, or answers 1 immediately when
/// the given square accepts.  Throws darts inside a square reach that
/// starts at 2 and widens by 2 after every 32 misses (catalog section
/// 10: FIRST_REACH, WIDER_BY, TRIES_PER_REACH, REACH_CAP 0x41).  On
/// success writes the square back and answers 1; past the reach cap it
/// prints "fnc1", zeroes the position, and answers 0.
/// C: `actorsys.c::find_open_position`.
// @c-function find_open_position
pub fn find_open_position(
    game: &GameState,
    services: &mut impl ActorGameServices,
    origin: Position,
) -> Option<Position> {
    if cell_accepts_object(
        game,
        GameInt::from(origin.row),
        GameInt::from(origin.column),
    ) {
        return Some(origin);
    }
    let mut radius = FIRST_SEARCH_RADIUS;
    let mut attempts = 0;
    let mut row = radius - services.random_below(radius * SEARCH_RADIUS_GROWTH - 1)
        + GameInt::from(origin.row);
    let mut column = radius - services.random_below(radius * SEARCH_RADIUS_GROWTH - 1)
        + GameInt::from(origin.column);
    while radius < SEARCH_RADIUS_LIMIT {
        if cell_accepts_object(game, row, column) {
            return Some(Position::new(row as u8, column as u8));
        }
        if attempts < SEARCH_ATTEMPTS_PER_RADIUS {
            row = radius - services.random_below(radius * SEARCH_RADIUS_GROWTH - 1)
                + GameInt::from(origin.row);
            column = radius - services.random_below(radius * SEARCH_RADIUS_GROWTH - 1)
                + GameInt::from(origin.column);
            attempts += 1;
        } else {
            radius += SEARCH_RADIUS_GROWTH;
            attempts = 0;
        }
    }
    services.write_message_line("fnc1");
    None
}

/// Random search for something lying near the given centre: throws darts
/// inside a square reach that expands after each bounded set of in-bounds
/// misses, answering the first square whose floor list is occupied, or null
/// once the maximum reach is exhausted.
/// C: `actorsys.c::find_random_nearby_object`.
// @c-function find_random_nearby_object
pub fn find_random_nearby_object(
    game: &GameState,
    services: &mut impl ActorGameServices,
    center: Position,
) -> Option<Id<Item>> {
    let mut radius = FIRST_SEARCH_RADIUS;
    loop {
        // C checks one initial dart, then permits sixteen retries before the
        // radius grows. Preserve that RNG consumption order.
        for _ in 0..=NEARBY_ATTEMPTS_PER_RADIUS {
            let position = loop {
                let row = radius - services.random_below(radius * SEARCH_RADIUS_GROWTH - 1)
                    + GameInt::from(center.row);
                let column = radius - services.random_below(radius * SEARCH_RADIUS_GROWTH - 1)
                    + GameInt::from(center.column);
                if (0..=u8::MAX as GameInt).contains(&row)
                    && (0..=u8::MAX as GameInt).contains(&column)
                {
                    let position = Position::new(row as u8, column as u8);
                    if services.position_in_bounds(game, position) {
                        break position;
                    }
                }
            };
            if let Some(item) = game.map.cell(position).floor_items {
                return Some(item);
            }
        }
        radius += SEARCH_RADIUS_GROWTH;
        if radius >= NEARBY_RADIUS_LIMIT {
            return None;
        }
    }
}

fn initialize_actor_stats(
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    actor: Id<Actor>,
    template: &ActorTemplate,
    requested_level: GameInt,
) {
    let levelled = template.generation.level_scaled;
    let actor_level = if levelled {
        if game.actors.get(actor).kind_index == 0 {
            requested_level
        } else {
            services.random_below(LEVEL_VARIATION_ROLL) + requested_level - 1
        }
    } else {
        services.random_below(NONLEVELLED_LEVEL_ROLL)
            + GameInt::from(template.attributes.base_level)
            - 1
    }
    .min(FACTORY_MAXIMUM_LEVEL) as u8;
    game.actors.get_mut(actor).level = actor_level;

    let scaled_tenths = actor_level / LEVEL_SCALING_DIVISOR;
    let scaled_fifths = actor_level / STAT_SCALING_DIVISOR;
    let attributes = template.attributes;
    let armour = if levelled {
        u16::from(attributes.armour)
            + u16::from(attributes.armour) * u16::from(scaled_tenths) / DEFENCE_SCALING_DIVISOR
    } else {
        u16::from(attributes.armour)
    };
    let shield = if levelled {
        u16::from(attributes.shield)
            + u16::from(attributes.shield) * u16::from(scaled_tenths) / DEFENCE_SCALING_DIVISOR
    } else {
        u16::from(attributes.shield)
    };
    let dice_count = template.hit_dice.dice.count
        + if levelled {
            GameInt::from(scaled_tenths)
        } else {
            0
        };
    let hit_points = services.roll_dice_total(
        template.hit_dice.dice.base,
        dice_count,
        template.hit_dice.dice.faces,
    );

    let mut pace = attributes.pace;
    let mut experience = template.hit_dice.experience;
    if levelled && game.actors.get(actor).kind_index != 0 {
        pace = attributes.pace.saturating_sub(scaled_tenths).max(1);
    } else if levelled {
        experience = experience.wrapping_add(u32::from(actor_level) * HERO_EXPERIENCE_PER_LEVEL);
        if actor_level > HERO_LIGHTNING_RESISTANCE_LEVEL {
            prepend_actor_effect(
                game,
                actor,
                EffectRecord {
                    kind: EffectKindId::LightningResistance.id(),
                    magnitude: actor_level.into(),
                    ..EffectRecord::default()
                },
            );
        }
        if actor_level > HERO_SEE_HIDDEN_LEVEL {
            game.actors
                .get_mut(actor)
                .state_flags
                .insert(ActorStateFlags::SEES_HIDDEN);
        }
        if actor_level > HERO_SECOND_POWER_LEVEL {
            prepend_actor_effect(
                game,
                actor,
                EffectRecord {
                    kind: EffectKindId::ColdResistance.id(),
                    magnitude: actor_level.into(),
                    ..EffectRecord::default()
                },
            );
        }
        if actor_level > HERO_THIRD_POWER_LEVEL {
            prepend_actor_effect(
                game,
                actor,
                EffectRecord {
                    kind: EffectKindId::FireResistance.id(),
                    magnitude: actor_level.into(),
                    ..EffectRecord::default()
                },
            );
        }
        pace = if game.dungeon_level < SHALLOW_DEPTH_LIMIT {
            attributes.pace
        } else if game.dungeon_level < MIDDLE_DEPTH_LIMIT {
            (services.random_below(SHALLOW_PACE_ROLL) + SHALLOW_PACE_BASE) as u8
        } else if game.dungeon_level < DEEP_DEPTH_LIMIT {
            (services.random_below(MIDDLE_PACE_ROLL) + MIDDLE_PACE_BASE) as u8
        } else {
            services.random_below(DEEP_PACE_ROLL) as u8
        };
    }

    let actor_record = game.actors.get_mut(actor);
    actor_record.armour = armour as u8;
    actor_record.shield = shield as u8;
    actor_record.stats.maximum_hit_points = hit_points;
    actor_record.stats.hit_points = hit_points;
    actor_record.stats.experience = experience;
    actor_record.stats.pace = pace;
    actor_record.stats.working_pace = pace;
    actor_record.stats.stealth = attributes.stealth_base + if levelled { actor_level } else { 0 };
    actor_record.stats.armour_base = attributes.armour_base;
    let scale = if levelled { scaled_fifths } else { 0 };
    actor_record.stats.base_stats = [
        attributes.strength + scale,
        attributes.agility + scale,
        attributes.constitution + scale,
        attributes.intelligence + scale,
        attributes.wisdom + scale,
        attributes.charisma + scale,
    ];
    actor_record.stats.working_stats = actor_record.stats.base_stats;
    actor_record.stats.to_hit = attributes.to_hit + if levelled { actor_level } else { 0 };
    actor_record.stats.damage = attributes.damage + scale;
    let morale = services.roll_dice_total(MORALE_BASE, requested_level, MORALE_DIE_FACES) as u8;
    actor_record.stats.maximum_mana = morale;
    actor_record.stats.mana = morale;
}

fn apply_template_grants(
    pool: &mut PoolState,
    game: &mut GameState,
    actor: Id<Actor>,
    template: &ActorTemplate,
) {
    let level = GameInt::from(game.actors.get(actor).level);
    for grant in template.grants.iter().copied() {
        match grant {
            crate::model::ActorTemplateGrant::Effect(grant) => {
                add_described_entry(pool, game, actor, grant, level);
            }
            crate::model::ActorTemplateGrant::SeesHidden => {
                game.actors
                    .get_mut(actor)
                    .state_flags
                    .insert(ActorStateFlags::SEES_HIDDEN);
            }
            crate::model::ActorTemplateGrant::Hidden => {
                game.actors
                    .get_mut(actor)
                    .state_flags
                    .insert(ActorStateFlags::HIDDEN);
            }
            crate::model::ActorTemplateGrant::SeesThroughWalls => {
                game.actors
                    .get_mut(actor)
                    .state_flags
                    .insert(ActorStateFlags::SEES_THROUGH_WALLS);
            }
        }
    }
}

/// The creature factory.  Negative arguments are rolled: kind d22-1,
/// variant among those the level allows, form among the template's name
/// forms.  Makes one creature plus the extra copies the template flags
/// ask for, links them into a band behind the first, and
/// fills each from the fifty-byte template.  Temperament comes from the
/// flags' rank nibble (rank 9 rolls d9-1; rank 10 is mostly timid, else
/// wary, after a discarded d3).  Levelled kinds (trait bit 1) scale
/// dice, pace, and stats with level; the hero kind instead earns bonus
/// experience, gains three innate powers and see-hidden at named level
/// thresholds, and paces by depth band (catalog section 18).  Morale is
/// 4 + level d4.  Equipped kinds (trait bit 4) get a slot bundle and an
/// outfit, and every set bit in the six grant words (plus the usable
/// bits of traits and flags) attaches its table's effect template.
/// C: `actorsys.c::create_creature`.
// @c-function create_creature
pub fn create_creature(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    kind_index: Option<usize>,
    variant: Option<usize>,
    form: Option<usize>,
    requested_level: GameInt,
) -> Option<Id<Actor>> {
    let level = if requested_level < 1 {
        game.dungeon_level / GENERATION_LEVEL_DIVISOR + 1
    } else {
        requested_level
    }
    .min(FACTORY_MAXIMUM_LEVEL);
    let kind_index =
        kind_index.unwrap_or_else(|| (services.random_below(CREATURE_KIND_ROLL) - 1) as usize);
    let variant = match variant {
        Some(variant) => variant,
        None => {
            let available = count_templates_within_level(game, kind_index, level);
            if available == 0 {
                return None;
            }
            (services.random_below(available as GameInt) - 1) as usize
        }
    };
    let template = game.bestiary.required_species(kind_index as u8).variants[variant].clone();
    let selected_form = match form {
        Some(form) => Some(form),
        None if !template.form_names.is_empty() => {
            let available = count_level_ids(game, &template, level);
            Some(if available == 0 {
                0
            } else {
                (services.random_below(available as GameInt) - 1) as usize
            })
        }
        None => None,
    };

    let copies = usize::from(template.generation.extra_pack_members) + 1;
    let mut pack_leader = None;
    for _ in 0..copies {
        let actor = allocate_creature_record(pool, game);
        if let Some(leader) = pack_leader {
            let after_leader = game.actors.get(leader).next;
            game.actors.get_mut(actor).previous = Some(leader);
            game.actors.get_mut(actor).next = after_leader;
            if let Some(after_leader) = after_leader {
                game.actors.get_mut(after_leader).previous = Some(actor);
            }
            game.actors.get_mut(leader).next = Some(actor);
        } else {
            pack_leader = Some(actor);
        }

        {
            let record = game.actors.get_mut(actor);
            record.modes.0 = template.attributes.modes.0 & !ActorModes::SHOP_RESTRICTED;
            record.kind_index = kind_index as u8;
            record.variant.0 = variant as u8;
            record.glyph = template.attributes.glyph;
            let temperament = match template.generation.temperament {
                crate::model::TemperamentProfile::Timid => ActorTemperament::LawfulGood as u8,
                crate::model::TemperamentProfile::Fixed(temperament) => temperament as u8,
                crate::model::TemperamentProfile::Random => {
                    (services.random_below(ActorTemperament::ALL.len() as GameInt) - 1) as u8
                }
                crate::model::TemperamentProfile::MostlyTimid => {
                    let _discarded = services.random_below(TIMID_DISCARDED_ROLL);
                    if services.random_below(TIMID_TEST_ROLL) < TIMID_TEST_LIMIT {
                        ActorTemperament::LawfulGood as u8
                    } else {
                        ActorTemperament::LawfulEvil as u8
                    }
                }
            };
            record.disposition.set_temperament(temperament);
        }
        if let Some(form) = selected_form {
            prepend_actor_effect(
                game,
                actor,
                EffectRecord {
                    kind: EffectKindId::Adjective.id(),
                    magnitude: form as GameInt,
                    ..EffectRecord::default()
                },
            );
        }
        initialize_actor_stats(game, services, actor, &template, level);
        if template.generation.equipped {
            game.actors.get_mut(actor).equipment = Some(allocate_equipment_slots(pool));
            initialize_creature_extras(pool, game, services, actor, level);
        }
        apply_template_grants(pool, game, actor, &template);
    }
    pack_leader
}

/// Outfits a fresh creature from its template's traits.  Trait bit 2
/// attaches the special grant above and, 11 times in 20, hands it a
/// class-2 (or usually class-5) weapon-slot item.  Otherwise a coin flip
/// arms it the same way, mirroring the item into the off-hand slot when
/// its descriptor's category bit 0x800 says it fills both hands.  Item
/// class 2 is picked over 5 with chance level/5+1 in 100.  Trait bits 8
/// and 0x10 chain a generated party of kind 1 or 2 (level/3+1 strong)
/// onto the creature.
/// C: `actorsys.c::initialize_creature_extras`.
// @c-function initialize_creature_extras
pub fn initialize_creature_extras(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    creature: Id<Actor>,
    level: GameInt,
) {
    let template = actor_variant(game, creature).clone();
    if template.generation.special_equipment {
        let grant = game.bestiary.special_equipment_grant;
        add_described_entry(pool, game, creature, grant, level);
        if services.random_below(SPECIAL_WEAPON_ROLL) < SPECIAL_WEAPON_THRESHOLD {
            let item_class = if services.random_below(PERCENT_ROLL)
                < level / PREFERRED_CLASS_DIVISOR + PREFERRED_CLASS_BASE
            {
                ItemClass::Weapons as u8
            } else {
                ItemClass::SecondaryWeapons as u8
            };
            let item = manufacture_item(
                game,
                services,
                ItemManufactureRequest {
                    item_class,
                    kind: Some(WeaponKind::Missile as usize),
                    variant: None,
                    level,
                    enchantment: None,
                    property_group: None,
                },
            );
            if let Some(item) = item {
                game.actors
                    .get_mut(creature)
                    .equipment
                    .as_mut()
                    .unwrap()
                    .set_right_hand(Some(item));
            }
            return;
        }
    }

    if services.random_below(PERCENT_ROLL) < GENERAL_WEAPON_THRESHOLD {
        let item_class = if services.random_below(PERCENT_ROLL)
            < level / PREFERRED_CLASS_DIVISOR + PREFERRED_CLASS_BASE
        {
            ItemClass::Weapons as u8
        } else {
            ItemClass::SecondaryWeapons as u8
        };
        if let Some(item) = manufacture_item(
            game,
            services,
            ItemManufactureRequest {
                item_class,
                kind: None,
                variant: None,
                level,
                enchantment: None,
                property_group: None,
            },
        ) {
            let record = game.items.get(item);
            let descriptor = &game
                .item_catalog
                .kind(record.item_class, record.kind)
                .variants[usize::from(record.variant)];
            let two_handed = descriptor
                .categories
                .contains(ItemCategoryFlags::TWO_HANDED);
            let equipment = game.actors.get_mut(creature).equipment.as_mut().unwrap();
            equipment.set_right_hand(Some(item));
            if two_handed {
                equipment.set_left_hand(Some(item));
            }
        }
    }

    for (enabled, tradition) in [
        (template.generation.divine_library, SpellTraditions::DIVINE),
        (template.generation.arcane_library, SpellTraditions::ARCANE),
    ] {
        if enabled {
            if let Some(library) = manufacture_spell_library(
                game,
                services,
                tradition,
                (level / LIBRARY_LEVEL_DIVISOR + LIBRARY_MINIMUM_LEVEL) as usize,
            ) {
                append_inventory_chain(game, creature, library);
            }
            game.actors.get_mut(creature).level = level as u8;
        }
    }
}

/// Classify value into a recovered status band.
/// C: `actorsys.c::value_band`.
// @c-function value_band
pub fn value_band(game: &GameState, actor: Id<Actor>) -> usize {
    let stats = &game.actors.get(actor).stats;
    let step = stats.maximum_hit_points / STATUS_BAND_COUNT as GameInt;
    (0..STATUS_BAND_COUNT as GameInt)
        .find(|band| {
            stats.hit_points <= stats.maximum_hit_points - step * *band
                && stats.maximum_hit_points - (*band + 1) * step <= stats.hit_points
        })
        .unwrap_or(0) as usize
}

/// Collect up to twenty eligible records (kind bit 0x8000 set) whose
/// quality bits cover the requested mask, zero-terminating the table.
/// The visit counter is kept but never read -- a recovered artifact.
/// C: `actorsys.c::collect_filter_nodes`.
// @c-function collect_filter_nodes
pub fn collect_filter_nodes(
    game: &GameState,
    actor: Id<Actor>,
    mask: GameWord,
) -> Vec<Id<EffectRecord>> {
    let mut result = Vec::new();
    let mut cursor = game.actors.get(actor).effects;
    while let Some(effect) = cursor {
        let record = game.effects.get(effect);
        if action_definition_from_record_kind(record.kind).is_some()
            && (record.strength as GameWord & mask) == mask
        {
            result.push(effect);
            if result.len() == FILTER_CAPACITY {
                break;
            }
        }
        cursor = record.next;
    }
    result
}

/// Classify intelligence shortfall into a recovered status band.
/// C: `actorsys.c::intelligence_shortfall_band`.
// @c-function intelligence_shortfall_band
pub fn intelligence_shortfall_band(game: &GameState, creature: Id<Actor>) -> usize {
    let Some(quarry) = game.actors.get(creature).quarry else {
        return 0;
    };
    let intelligence =
        game.actors.get(creature).stats.base_stats[ActorAttribute::Intelligence.index()];
    let quarry_intelligence =
        game.actors.get(quarry).stats.base_stats[ActorAttribute::Intelligence.index()];
    if intelligence >= quarry_intelligence {
        return 0;
    }
    let step = quarry_intelligence / STATUS_BAND_COUNT as u8;
    (0..STATUS_BAND_COUNT as u8)
        .find(|band| {
            quarry_intelligence - step * *band >= intelligence
                && quarry_intelligence - step * (*band + 1) <= intelligence
        })
        .unwrap_or(0) as usize
}

const STRENGTH_GROWTH_CLASSES: [CharacterClass; 8] = [
    CharacterClass::Fighter,
    CharacterClass::Samurai,
    CharacterClass::Knight,
    CharacterClass::Assassin,
    CharacterClass::Ranger,
    CharacterClass::Ninja,
    CharacterClass::Paladin,
    CharacterClass::Monk,
];
const INTELLIGENCE_GROWTH_CLASSES: [CharacterClass; 7] = [
    CharacterClass::Mage,
    CharacterClass::Illusionist,
    CharacterClass::Necromancer,
    CharacterClass::Alchemist,
    CharacterClass::Ranger,
    CharacterClass::Samurai,
    CharacterClass::Bishop,
];
const WISDOM_GROWTH_CLASSES: [CharacterClass; 5] = [
    CharacterClass::Priest,
    CharacterClass::Druid,
    CharacterClass::Paladin,
    CharacterClass::Monk,
    CharacterClass::Bishop,
];
const AGILITY_GROWTH_CLASSES: [CharacterClass; 4] = [
    CharacterClass::Monk,
    CharacterClass::Thief,
    CharacterClass::Assassin,
    CharacterClass::Ninja,
];

fn grow_stat(
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    actor: Id<Actor>,
    class: CharacterClass,
    eligible_classes: &[CharacterClass],
    stat: usize,
    message: &str,
) {
    if eligible_classes.contains(&class)
        && services.random_below(LEVEL_GROWTH_ROLL) < COMMON_GROWTH_LIMIT
    {
        services.write_message_line(message);
        let stats = &mut game.actors.get_mut(actor).stats;
        stats.working_stats[stat] = stats.working_stats[stat].wrapping_add(1);
        stats.base_stats[stat] = stats.base_stats[stat].wrapping_add(1);
    }
}

/// Levels the actor up while its experience clears the threshold: the
/// class's base requirement doubles for each level already held (each
/// step saturating at +0x40000), capped at level 30.  Every level grants
/// morale (from wisdom for classes 12/14/15/6/20, else intelligence) and
/// hit points (from constitution), and class-dependent 6-in-20 rolls may
/// raise strength, intelligence, wisdom, or agility; constitution rises
/// on 6-in-20 for the strength classes, else 3-in-20.  Raising a stat
/// bumps both the working copy and the base.  Redraws the level line and
/// reruns the stage machinery after each gain.
/// C: `actorsys.c::advance_actor_level`.
// @c-function advance_actor_level
pub fn advance_actor_level(
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    actor: Id<Actor>,
) {
    let character_class = CharacterClass::from_index(game.actors.get(actor).variant.0)
        .expect("advancing human actors have a playable character class");
    loop {
        // Thresholds are totals, not per-level deltas. The table supplies a
        // tiny class-specific seed: it doubles once per early level, then
        // advances in 262,144-point bands. Recomputing it for every pass is
        // necessary because one XP award can cross several levels at once.
        let mut requirement = game
            .bestiary
            .experience_requirement(crate::model::ActorVariant(character_class as u8))
            .expect("player classes have a keyed experience requirement");
        for _ in 0..game.actors.get(actor).level.saturating_sub(1) {
            requirement = if requirement < EXPERIENCE_REQUIREMENT_INCREMENT {
                requirement.wrapping_add(requirement)
            } else {
                requirement.wrapping_add(EXPERIENCE_REQUIREMENT_INCREMENT)
            };
        }
        if requirement > game.actors.get(actor).stats.experience {
            break;
        }
        if game.actors.get(actor).level >= FACTORY_MAXIMUM_LEVEL as u8 {
            return;
        }
        game.actors.get_mut(actor).level += 1;
        services.play_sound_effect(SoundEffect::SweepDouble);
        services.write_message_line("You are a higher level!");
        services.write_message_line("you get more mana!");

        let mana_stat = if WISDOM_GROWTH_CLASSES.contains(&character_class) {
            ActorAttribute::Wisdom.index()
        } else {
            ActorAttribute::Intelligence.index()
        };
        let mana_roll = GameInt::from(game.actors.get(actor).stats.working_stats[mana_stat]);
        let mana_gain =
            services.random_below(mana_roll) / LEVEL_STAT_DIVISOR + ADVANCEMENT_BASE_GAIN;
        game.actors.get_mut(actor).stats.maximum_mana = game
            .actors
            .get(actor)
            .stats
            .maximum_mana
            .wrapping_add(mana_gain as u8);

        // Favoured attributes each receive an independent 25% roll. Charisma
        // intentionally has no ordinary advancement path in the recovered
        // routine.
        grow_stat(
            game,
            services,
            actor,
            character_class,
            &STRENGTH_GROWTH_CLASSES,
            ActorAttribute::Strength.index(),
            "you feel stronger!",
        );
        grow_stat(
            game,
            services,
            actor,
            character_class,
            &INTELLIGENCE_GROWTH_CLASSES,
            ActorAttribute::Intelligence.index(),
            "you feel smarter!",
        );
        grow_stat(
            game,
            services,
            actor,
            character_class,
            &WISDOM_GROWTH_CLASSES,
            ActorAttribute::Wisdom.index(),
            "you feel wiser!",
        );
        grow_stat(
            game,
            services,
            actor,
            character_class,
            &AGILITY_GROWTH_CLASSES,
            ActorAttribute::Dexterity.index(),
            "you feel nimbler!",
        );

        let constitution = GameInt::from(
            game.actors.get(actor).stats.working_stats[ActorAttribute::Constitution.index()],
        );
        let hit_point_gain =
            services.random_below(constitution) / LEVEL_STAT_DIVISOR + ADVANCEMENT_BASE_GAIN;
        game.actors.get_mut(actor).stats.maximum_hit_points = game
            .actors
            .get(actor)
            .stats
            .maximum_hit_points
            .wrapping_add(hit_point_gain);
        services.write_message_line("you get more hit points!");

        let constitution_limit = if STRENGTH_GROWTH_CLASSES.contains(&character_class) {
            COMMON_GROWTH_LIMIT
        } else {
            UNCOMMON_GROWTH_LIMIT
        };
        if services.random_below(LEVEL_GROWTH_ROLL) < constitution_limit {
            services.write_message_line("you feel sturdier");
            let stats = &mut game.actors.get_mut(actor).stats;
            stats.working_stats[ActorAttribute::Constitution.index()] =
                stats.working_stats[ActorAttribute::Constitution.index()].wrapping_add(1);
            stats.base_stats[ActorAttribute::Constitution.index()] =
                stats.base_stats[ActorAttribute::Constitution.index()].wrapping_add(1);
        }
        services.draw_level(game, actor);
        services.refresh_creature_panel(game, actor);
    }
}

fn clear_name_slot(game: &mut GameState, effect: Id<EffectRecord>) {
    let slot = game.effects.get(effect).magnitude as usize;
    game.item_catalog.name_slots[slot].clear();
}

/// Release every name slot the actor holds: its own name-override effect,
/// then one per item in every equipment slot and in its pack. Each fixed-size
/// slot is cleared before the owning effect is freed.
/// C: `actorsys.c::release_name_slots`.
// @c-function release_name_slots
pub fn release_name_slots(pool: &mut PoolState, game: &mut GameState, actor: Id<Actor>) {
    if let Some(effect) = game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::NameSlot.id())
    {
        clear_name_slot(game, effect);
        detach_and_free_actor_effect(pool, game, actor, effect);
    }

    let mut heads = Vec::new();
    if let Some(equipment) = &game.actors.get(actor).equipment {
        heads.extend(equipment.items);
    }
    heads.push(game.actors.get(actor).inventory);
    for mut cursor in heads.into_iter().flatten().map(Some) {
        while let Some(item) = cursor {
            cursor = game.items.get(item).next;
            if let Some(effect) = game
                .effects
                .find_by_kind(game.items.get(item).effects, EffectKindId::NameSlot.id())
            {
                clear_name_slot(game, effect);
                detach_and_free_item_effect(pool, game, item, effect);
            }
        }
    }
}

fn clear_actor_relationships(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    removed: Id<Actor>,
    missing_message: &str,
) {
    for survivor in game.creature_ids() {
        if game.actors.get(survivor).quarry == Some(removed) {
            game.actors.get_mut(survivor).quarry = None;
        }
        if game.actors.get(survivor).leader != Some(removed) {
            continue;
        }
        game.actors.get_mut(survivor).leader = None;
        if let Some(effect) = game.effects.find_by_kind(
            game.actors.get(survivor).effects,
            EffectKindId::FollowerPosition.id(),
        ) {
            detach_and_free_actor_effect(pool, game, survivor, effect);
        } else {
            services.write_message_line(missing_message);
        }
        for kind in [
            EffectKindId::FollowerDuration.id(),
            EffectKindId::FollowerBond.id(),
        ] {
            if let Some(effect) = game
                .effects
                .find_by_kind(game.actors.get(survivor).effects, kind)
            {
                detach_and_free_actor_effect(pool, game, survivor, effect);
            }
        }
    }
}

/// Releases a creature without a death: release_name_slots (bound to
/// release_name_slots in the umbrella unit) frees its name slots, then
/// every living creature clearing quarry links at it is unlinked, and each
/// follower loses its leader link and the leader-bond effects (kinds 0x58,
/// 0x59, 0x81; a missing 0x58 is reported).  Finally its square is
/// redrawn.
/// C: `actorsys.c::remove_parley_actor`.
// @c-function remove_parley_actor
pub fn remove_parley_actor(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    actor: Id<Actor>,
) {
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return;
    }
    release_name_slots(pool, game, actor);
    clear_actor_relationships(pool, game, services, actor, "dm1");
    remove_creature_at(pool, game, services, game.actors.get(actor).position);
}

/// Kills a creature.  The hero's death loops on escape; a leaderless kill
/// pays its experience to the hero; the death of a pet (a creature with a
/// leader) only draws a scolding.  The victim's pack and equipment drop on
/// its square (an item filling two slots is cleared from its twin), loot
/// may spawn unless the template's modes bit 4 withholds it, and on a
/// corpse roll a corpse item is left carrying a corpse-identity record with the
/// victim's kind and variant (format_corpse_name reads it back).  Every
/// survivor that had the victim as leader or quarry is unlinked, the
/// follower-position, follower-duration, and bond effects are stripped, the
/// victim's creature-name slot is released, and the square is redrawn.
/// Returns the corpse, if one was made.
/// C: `actorsys.c::destroy_actor`.
// @c-function destroy_actor
pub fn destroy_actor(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    actor: Id<Actor>,
) -> Option<Id<Item>> {
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return None;
    }
    if game.hero == Some(actor) {
        services.write_message_line("you are dead, hit <esc> to exit game");
        services.play_sound_effect(SoundEffect::PatternTones);
        while services.read_key_code() != GameKey::Escape.code() {
            services.write_message_line("press escape key!");
        }
        services.draw_six_line_panel(game);
    }

    if game.focus_actor == game.hero && game.actors.get(actor).leader.is_none() {
        let focus = game
            .focus_actor
            .expect("death experience requires a focused hero");
        let reward = game.actors.get(actor).stats.experience;
        game.actors.get_mut(focus).stats.experience =
            game.actors.get(focus).stats.experience.wrapping_add(reward);
        services.draw_experience(game, focus);
        advance_actor_level(game, services, focus);
    } else if game.focus_actor == game.hero && game.actors.get(actor).leader.is_some() {
        services.write_message_line("some way to treat your pets!");
    }

    let description = describe_related_owner(pool, game, services, actor);
    let phrase = (services.random_below(game.bestiary.death_phrases.len() as GameInt) - 1) as usize;
    let message = format!("The {}{}", description, game.bestiary.death_phrases[phrase]);
    let hero = game.hero.expect("death visibility requires the hero");
    if services.actor_is_visible_from(game, game.actors.get(hero).position, actor) {
        services.write_message_line(&message);
    }
    services.draw_experience(game, hero);

    if game.actors.get(actor).kind_index == ActorSpeciesKind::Human as u8
        && game.actors.get(actor).variant.0 == HumanVariant::Shopkeeper as u8
    {
        game.actors
            .get_mut(hero)
            .modes
            .remove(ActorModes::REJECTS_RECRUITING);
    }
    let position = game.actors.get(actor).position;
    if let Some(inventory) = game.actors.get(actor).inventory {
        add_object_chain_to_cell(game, services, position, Some(inventory));
        game.actors.get_mut(actor).inventory = None;
    }

    if game.actors.get(actor).equipment.is_some() {
        for slot in EquipmentSlot::ALL {
            let index = slot.index();
            let dropped = game.actors.get(actor).equipment.as_ref().unwrap().items[index];
            let Some(dropped) = dropped else { continue };
            if slot == EquipmentSlot::RightHand
                && game.actors.get(actor).equipment.as_ref().unwrap().items
                    [EquipmentSlot::LeftHand.index()]
                    == Some(dropped)
            {
                game.actors.get_mut(actor).equipment.as_mut().unwrap().items
                    [EquipmentSlot::LeftHand.index()] = None;
            }
            if slot == EquipmentSlot::LeftHand
                && game.actors.get(actor).equipment.as_ref().unwrap().items
                    [EquipmentSlot::ShieldArm.index()]
                    == Some(dropped)
            {
                game.actors.get_mut(actor).equipment.as_mut().unwrap().items
                    [EquipmentSlot::ShieldArm.index()] = None;
            }
            game.actors.get_mut(actor).equipment.as_mut().unwrap().items[index] = None;
            add_object_chain_to_cell(game, services, position, Some(dropped));
        }
    }

    if !actor_variant(game, actor)
        .attributes
        .modes
        .contains(ActorModes::WITHHOLDS_DEATH_LOOT)
    {
        let level = GameInt::from(game.actors.get(actor).level);
        drop_hoard(
            game,
            services,
            level,
            level / DEATH_LOOT_LEVEL_DIVISOR + DEATH_LOOT_MINIMUM,
            position,
        );
    }
    let corpse = if services.random_below(CORPSE_ROLL) < CORPSE_THRESHOLD {
        let level = GameInt::from(game.actors.get(actor).level);
        manufacture_item(
            game,
            services,
            ItemManufactureRequest {
                item_class: 0,
                kind: Some(0),
                variant: Some(0),
                level,
                enchantment: Some(0),
                property_group: None,
            },
        )
    } else {
        None
    };
    if let Some(corpse) = corpse {
        attach_item_effect(
            game,
            corpse,
            EffectKindId::CorpseIdentity.id(),
            GameInt::from(game.actors.get(actor).kind_index),
            GameInt::from(game.actors.get(actor).variant.0),
            0,
            0,
        );
        place_on_map(game, services, Some(position), Some(corpse));
    }
    clear_actor_relationships(pool, game, services, actor, "km1");
    release_name_slots(pool, game, actor);
    remove_creature_at(pool, game, services, position);
    corpse
}

fn link_actor_chain_into_world(game: &mut GameState, leader: Id<Actor>) {
    let mut tail = leader;
    while let Some(next) = game.actors.get(tail).next {
        tail = next;
    }
    let old_head = game.creature_head;
    game.actors.get_mut(tail).next = old_head;
    if let Some(old_head) = old_head {
        game.actors.get_mut(old_head).previous = Some(tail);
    }
    game.creature_head = Some(leader);
}

/// Stock a level using the selected campaign population preset. `Original`
/// supplies the exact recovered `depth*2+8`, rank, aggression, and band values;
/// the other presets change only those explicit inputs. Kinds roll d22-1 per
/// creature. When the map requests one kind for the whole floor, the native
/// level-one campaign instead rolls uniformly among families that have a
/// template at the generated rank, still refusing kinds 1 and 17.
/// Past the preset's band depth, an outleveling creature becomes a band
/// leader: up to ten more of its kind follow at a level that decays by
/// a quarter half the time, are seeded near the leader, and the band
/// ends with loot dropped at the leader's feet.
/// C: `actorsys.c::populate_level_actors`.
// @c-function populate_level_actors
pub fn populate_level_actors(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    depth: GameInt,
    reuse_one_random_kind: bool,
) {
    let rules = population_rules(game.difficulty);
    let generation_level = depth / rules.generation_level_divisor + 1;
    let scaled_depth =
        depth * rules.level_multiplier_numerator / rules.level_multiplier_denominator;
    let mut population_limit = (scaled_depth + rules.base_actors).min(rules.normal_limit);
    if game.floor_scatter_enabled {
        population_limit = population_limit.min(rules.reduced_limit);
    }
    let mut creature_kind = 0_usize;
    if reuse_one_random_kind {
        let Some(kind) = choose_single_species_kind(game, services, generation_level) else {
            return;
        };
        creature_kind = kind;
    }

    let mut band_remaining = 0;
    let mut band_level = 0;
    let mut band_leader = None;
    let mut population_index = 0;
    while population_index < population_limit {
        let (new_actor, requested_position) = if band_remaining == 0 {
            if !reuse_one_random_kind {
                creature_kind = (services.random_below(CREATURE_KIND_ROLL) - 1) as usize;
            }
            let available = count_templates_within_level(game, creature_kind, generation_level);
            let variant = (available != 0)
                .then(|| (services.random_below(available as GameInt) - 1) as usize);
            let Some(new_actor) = create_creature(
                pool,
                game,
                services,
                Some(creature_kind),
                variant,
                None,
                generation_level,
            ) else {
                continue;
            };
            if services.random_below(rules.hunting_roll_faces) < rules.hunting_threshold {
                set_actor_state(game, new_actor, ActorStateFlags::HUNTING);
            } else {
                set_actor_state(game, new_actor, ActorStateFlags::ASLEEP);
            }
            if depth > rules.band_depth_start
                && GameInt::from(game.actors.get(new_actor).level)
                    > (depth - rules.band_depth_start) / POPULATION_BAND_DEPTH_DIVISOR
            {
                band_remaining = (services.random_below(depth - rules.band_depth_start) + 1)
                    .min(POPULATION_MAXIMUM_BAND_SIZE);
                band_level = GameInt::from(game.actors.get(new_actor).level);
                band_leader = Some(new_actor);
                set_actor_state(game, new_actor, ActorStateFlags::HUNTING);
                add_default_entry(pool, game, new_actor);
            }
            (new_actor, None)
        } else {
            if services.random_below(POPULATION_BAND_DECAY_ROLL) < POPULATION_BAND_DECAY_THRESHOLD {
                band_level = band_level - band_level / POPULATION_BAND_DECAY_DIVISOR + 1;
            }
            let variant =
                count_templates_within_level(game, creature_kind, band_level).checked_sub(1);
            let Some(new_actor) = create_creature(
                pool,
                game,
                services,
                Some(creature_kind),
                variant,
                None,
                band_level,
            ) else {
                band_remaining = 0;
                band_leader = None;
                continue;
            };
            if services.random_below(LEVEL_GROWTH_ROLL) < rules.follower_hunting_threshold {
                set_actor_state(game, new_actor, ActorStateFlags::HUNTING);
            } else {
                set_actor_state(game, new_actor, ActorStateFlags::ASLEEP);
            }
            band_remaining -= 1;
            let leader = band_leader.expect("a generated band follower requires its leader");
            if band_remaining == 0 {
                let leader_record = game.actors.get(leader);
                drop_hoard(
                    game,
                    services,
                    GameInt::from(leader_record.level),
                    GameInt::from(leader_record.level) / GENERATION_LEVEL_DIVISOR + 1,
                    leader_record.position,
                );
            }
            let position = find_open_position(game, services, game.actors.get(leader).position);
            (new_actor, position)
        };

        let delay = services.random_below(POPULATION_TURN_DELAY_ROLL)
            + game.game_clock
            + POPULATION_TURN_DELAY_BASE;
        game.actors.get_mut(new_actor).stored_moves = delay as GameWord;
        place_cell_payload(game, services, requested_position, new_actor);
        link_actor_chain_into_world(game, new_actor);
        population_index += 1;
    }
}

fn situation_distance(game: &GameState, actor: Id<Actor>) -> GameInt {
    let Some(quarry) = game.actors.get(actor).quarry else {
        return 0;
    };
    let actor_position = game.actors.get(actor).position;
    let quarry_position = game.actors.get(quarry).position;
    (GameInt::from(actor_position.row) - GameInt::from(quarry_position.row))
        .abs()
        .max((GameInt::from(actor_position.column) - GameInt::from(quarry_position.column)).abs())
}

fn distance_mask(distance: GameInt) -> GameWord {
    if distance > AI_FAR_DISTANCE {
        AI_SITUATION_TARGET_FAR
    } else if distance < AI_ADJACENT_DISTANCE {
        AI_SITUATION_TARGET_ADJACENT
    } else {
        AI_SITUATION_TARGET_MIDDLE_DISTANCE
    }
}

fn try_ai_candidates(
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    actor: Id<Actor>,
    candidates: &[Id<EffectRecord>],
    missing_handler_message: &str,
) -> bool {
    let mut used = vec![false; candidates.len()];
    let mut attempts = 0;
    while attempts < candidates.len() {
        if candidates.is_empty() {
            return false;
        }
        let slot = loop {
            let slot = (services.random_below(candidates.len() as GameInt) - 1) as usize;
            if !used[slot] {
                break slot;
            }
        };
        let action = candidates[slot];
        let acted = if game.effects.get(action).handler != 0 {
            services.run_ai_action(game, actor, action)
        } else {
            services.write_message_line(missing_handler_message);
            false
        };
        if acted {
            return true;
        }
        if candidates.len() == 1 {
            return false;
        }
        used[slot] = true;
        attempts += 1;
    }
    false
}

/// One monster turn.  A sleeping/banked creature (state flag 2) only
/// regenerates.  A creature with equipment slots may pick up (11 in 20)
/// a plain item lying on its square, unless the item bears a kind-0x55
/// or 0x56 effect or the creature's modes 0x10/0x20 forbid it.  Dim
/// creatures give up distant quarries (intelligence <= 10 past 25
/// squares, <= 15 past 50).  The turn then builds a situation mask -
/// quarry visible (1) or not (0x80), farther than 5 (4), adjacent (8),
/// or in between (0x800); band 3..4 of value_band usually (75%) swaps in
/// the fleeing bit 0x40, and no quarry asks for the idle bit 0x8000 -
/// filters the creature's actions by it, and keeps trying randomly
/// chosen candidates until one acts.  A candidate with no handler only
/// prints its mm1/mm2/mm3 marker.  When nothing acts, or the actor is
/// done, its pace cost or rest is banked.
/// C: `actorsys.c::object_ai_turn`.
// @c-function object_ai_turn
pub fn object_ai_turn(
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    actor: Id<Actor>,
) {
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::ASLEEP)
    {
        services.update_actor_rest(game, actor);
        return;
    }
    if game.actors.get(actor).quarry.is_some_and(|quarry| {
        game.actors
            .get(quarry)
            .state_flags
            .contains(ActorStateFlags::GONE)
    }) {
        let _ = services.update_actor_awareness(game, actor);
    }

    if services.random_below(AI_PICKUP_ROLL) < AI_PICKUP_THRESHOLD
        && game.actors.get(actor).equipment.is_some()
    {
        let position = game.actors.get(actor).position;
        if let Some(floor_item) = game.map.cell(position).floor_items {
            let item = game.items.get(floor_item);
            let eligible = item.appearance < AI_PICKUP_APPEARANCE_LIMIT
                && game
                    .effects
                    .find_by_kind(item.effects, EffectKindId::ConcealedItem.id())
                    .is_none()
                && game
                    .effects
                    .find_by_kind(item.effects, EffectKindId::Hazard.id())
                    .is_none()
                && !game.actors.get(actor).modes.contains(ActorModes::LEVITATED)
                && !game.actors.get(actor).modes.contains(ActorModes::FLYING);
            if eligible {
                detach_object_chain(game, services, floor_item);
                append_inventory_chain(game, actor, floor_item);
            }
        }
    }

    let distance = situation_distance(game, actor);
    let health_band = value_band(game, actor);
    let quarry = game.actors.get(actor).quarry;
    if quarry.is_some() {
        let intelligence =
            game.actors.get(actor).stats.working_stats[ActorAttribute::Intelligence.index()];
        if (intelligence <= AI_LOW_INTELLIGENCE_LIMIT && distance > AI_LOW_INTELLIGENCE_DISTANCE)
            || (intelligence <= AI_MIDDLE_INTELLIGENCE_LIMIT
                && distance > AI_MIDDLE_INTELLIGENCE_DISTANCE)
        {
            services.update_actor_rest(game, actor);
            return;
        }
    }

    let (situation, missing_message) = if let Some(quarry) = quarry {
        if health_band >= AI_FIRST_FLEEING_BAND
            && services.random_below(PERCENT_ROLL) < AI_PRIMARY_STRATEGY_PERCENT
        {
            (AI_SITUATION_FLEEING | distance_mask(distance), "mm2")
        } else {
            let actor_position = game.actors.get(actor).position;
            let mut situation = if services.actor_is_visible_from(game, actor_position, quarry) {
                AI_SITUATION_TARGET_VISIBLE
            } else {
                AI_SITUATION_TARGET_NOT_VISIBLE
            } | distance_mask(distance);
            if situation & AI_SITUATION_TARGET_ADJACENT != 0
                && services.random_below(PERCENT_ROLL) > AI_REVEAL_THRESHOLD
                && situation & AI_SITUATION_TARGET_NOT_VISIBLE != 0
            {
                situation |= AI_SITUATION_TARGET_VISIBLE;
                situation &= !AI_SITUATION_TARGET_NOT_VISIBLE;
            }
            (situation, "mm1")
        }
    } else if health_band >= AI_FIRST_FLEEING_BAND {
        (AI_SITUATION_FLEEING | distance_mask(distance), "mm3")
    } else {
        (AI_SITUATION_IDLE, "mm3")
    };

    let candidates = collect_filter_nodes(game, actor, situation);
    if candidates.is_empty() {
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(pace);
        return;
    }
    if !try_ai_candidates(game, services, actor, &candidates, missing_message) {
        services.update_actor_rest(game, actor);
    }
}

/// If the square holds no creature, makes the chained-cell creature kind
/// (the umbrella unit binds create_creature to create_creature), starts it
/// hunting, banks it until ten turns from now, and prepends its whole band to
/// the creatures-alive chain before placing it on the square.
/// C: `actorsys.c::create_chained_cell_entity`.
// @c-function create_chained_cell_entity
pub fn create_chained_cell_entity(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    position: Position,
) {
    if game.map.cell(position).actor.is_some() {
        return;
    }
    if let Some(entity) = create_creature(
        pool,
        game,
        services,
        Some(ActorSpeciesKind::Fish as usize),
        None,
        None,
        RANDOM_CHOICE,
    ) {
        set_actor_state(game, entity, ActorStateFlags::HUNTING);
        game.actors.get_mut(entity).stored_moves =
            (game.game_clock + ENTITY_TURN_DELAY) as GameWord;
        link_actor_chain_into_world(game, entity);
        place_cell_payload(game, services, Some(position), entity);
    }
}

/// Makes the special kind-zero, variant-seventeen creature (the one whose
/// death clears the hero's corresponding mode bit in actdeath.c) at the
/// dungeon level plus ten, capped at the factory maximum. It banks ten turns,
/// places the creature on the
/// square, and prepends it to the creatures-alive chain.
/// C: `actorsys.c::create_level_cell_entity`.
// @c-function create_level_cell_entity
pub fn create_level_cell_entity(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    position: Position,
) {
    let level = if game.dungeon_level > FIRST_DUNGEON_LEVEL {
        (game.dungeon_level + DUNGEON_ENTITY_LEVEL_BONUS).min(FACTORY_MAXIMUM_LEVEL)
    } else {
        FIRST_DUNGEON_ENTITY_LEVEL
    };
    if let Some(entity) = create_creature(
        pool,
        game,
        services,
        Some(ActorSpeciesKind::Human as usize),
        Some(HumanVariant::Shopkeeper as usize),
        Some(LEVEL_CELL_ENTITY_FORM),
        level,
    ) {
        set_actor_state(game, entity, ActorStateFlags::HUNTING);
        game.actors.get_mut(entity).stored_moves =
            (game.game_clock + ENTITY_TURN_DELAY) as GameWord;
        place_cell_payload(game, services, Some(position), entity);
        link_actor_chain_into_world(game, entity);
    }
}

/// Constraints and placement origin for one depth-scaled population pass.
/// C: `actorsys.c::populate_actors`.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct ActorPopulationRequest {
    /// Semantic kind discriminator used by the recovered rules.
    pub kind: usize,
    /// Catalog variant selecting the concrete form.
    pub variant: Option<usize>,
    /// Population strength/depth parameter used to scale the placement run.
    pub strength: GameInt,
    /// Desired population count, or `None` to derive it from `strength`.
    pub requested: Option<usize>,
    /// Centre cell around which the population pass searches for placements.
    pub origin: Position,
}

// @c-function populate_actors
/// Manufacture and place the requested number of actors near an origin.
pub fn populate_actors(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    request: ActorPopulationRequest,
) -> bool {
    let mut position = request.origin;
    let count = if let Some(requested) = request.requested {
        requested
    } else {
        let available = SPAWN_POPULATION_LIMIT.saturating_sub(game.creature_ids().len());
        let count = (request.strength / SPAWN_STRENGTH_DIVISOR).max(0) as usize;
        let count = count.min(available);
        if count == 0 {
            return false;
        }
        if game.focus_actor == game.hero {
            let hero = game
                .hero
                .expect("hero population targeting requires the hero");
            let Some(target_position) = services.pick_map_target(game, hero) else {
                return false;
            };
            position = target_position;
            if let Some(target) = game.map.cell(position).actor {
                game.actors.get_mut(hero).quarry = Some(target);
            } else {
                services.write_message_line("no monster ");
                return false;
            }
        }
        count
    };

    for _ in 0..count {
        let Some(created) = create_creature(
            pool,
            game,
            services,
            Some(request.kind),
            request.variant,
            None,
            request.strength,
        ) else {
            continue;
        };
        if services.random_below(PERCENT_ROLL) < SPAWN_OPTIONAL_EFFECT_THRESHOLD {
            if let Some(effect) = game.effects.find_by_kind(
                game.actors.get(created).effects,
                ActionId::CloneSelf.record_kind(),
            ) {
                detach_and_free_actor_effect(pool, game, created, effect);
            }
        }
        services.play_sound_effect(SoundEffect::PairsDescending);
        set_actor_state(game, created, ActorStateFlags::HUNTING);
        game.actors.get_mut(created).stored_moves =
            (game.game_clock + SPAWN_FIRST_TURN_DELAY) as GameWord;
        let focus = game
            .focus_actor
            .expect("actor population requires a focused actor");
        game.actors.get_mut(created).quarry = game.actors.get(focus).quarry;
        position = find_open_position(game, services, position).unwrap_or_default();
        link_actor_chain_into_world(game, created);
        place_cell_payload(game, services, Some(position), created);
    }
    true
}

/// Breeder-effect handler: after a one-in-five skip, the acting creature
/// spawns one more of its own kind, variant, and level beside itself. A
/// non-hero spawner usually sheds the effect, then pays its pace
/// cost into its banked moves.  The first two arguments are ignored.
/// C: `actorsys.c::apply_random_focus_action`.
// @c-function apply_random_focus_action
pub fn apply_random_focus_action(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    effect: Id<EffectRecord>,
) -> bool {
    if services.random_below(FOCUS_ACTION_ROLL) < RANDOM_FOCUS_SKIP_THRESHOLD {
        return false;
    }
    let focus = game
        .focus_actor
        .expect("random focus action requires a focused actor");
    let record = game.actors.get(focus);
    populate_actors(
        pool,
        game,
        services,
        ActorPopulationRequest {
            kind: usize::from(record.kind_index),
            variant: Some(usize::from(record.variant.0)),
            strength: GameInt::from(record.level),
            requested: Some(1),
            origin: record.position,
        },
    );
    if game.focus_actor != game.hero
        && services.random_below(FOCUS_ACTION_ROLL) < RANDOM_FOCUS_RELEASE_THRESHOLD
    {
        detach_and_free_actor_effect(pool, game, focus, effect);
    }
    let pace = services.pace_after_effects(game, focus);
    game.actors.get_mut(focus).stored_moves =
        game.actors.get(focus).stored_moves.wrapping_add(pace);
    true
}

/// Spawner-effect handler for kind 3: variant by coin flip, level from
/// the effect's magnitude, count selected by the population factory,
/// and position arguments passed through. A non-hero spawner sheds the
/// effect 4 times in 20 and pays its pace cost.
/// C: `actorsys.c::apply_source_focus_action`.
// @c-function apply_source_focus_action
pub fn apply_source_focus_action(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    let variant = if services.random_below(FOCUS_ACTION_ROLL) < SOURCE_FOCUS_VARIANT_THRESHOLD {
        0
    } else {
        1
    };
    let strength = game.effects.get(source).magnitude;
    populate_actors(
        pool,
        game,
        services,
        ActorPopulationRequest {
            kind: ActorSpeciesKind::Undead as usize,
            variant: Some(variant),
            strength,
            requested: None,
            origin: position,
        },
    );
    let focus = game
        .focus_actor
        .expect("source focus action requires a focused actor");
    if game.focus_actor != game.hero
        && services.random_below(FOCUS_ACTION_ROLL) < SOURCE_FOCUS_RELEASE_THRESHOLD
    {
        detach_and_free_actor_effect(pool, game, focus, source);
    }
    if game.focus_actor != game.hero {
        let pace = services.pace_after_effects(game, focus);
        game.actors.get_mut(focus).stored_moves =
            game.actors.get(focus).stored_moves.wrapping_add(pace);
    }
    true
}

/// Respawn-effect handler: stocks kind-2 creatures at the effect's
/// magnitude level, count taken from the population census.  A non-hero
/// bearer pays its pace cost into its banked moves and sheds the effect
/// 4 times in 20.
/// C: `actorsys.c::update_focused_actor`.
// @c-function update_focused_actor
pub fn update_focused_actor(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ActorGameServices,
    record: Id<EffectRecord>,
    position: Position,
) -> bool {
    let strength = game.effects.get(record).magnitude;
    populate_actors(
        pool,
        game,
        services,
        ActorPopulationRequest {
            kind: ActorSpeciesKind::Animal as usize,
            variant: None,
            strength,
            requested: None,
            origin: position,
        },
    );
    let focus = game
        .focus_actor
        .expect("focused actor update requires a focused actor");
    if game.focus_actor != game.hero {
        let pace = services.pace_after_effects(game, focus);
        game.actors.get_mut(focus).stored_moves =
            game.actors.get(focus).stored_moves.wrapping_add(pace);
        if services.random_below(FOCUS_ACTION_ROLL) < SOURCE_FOCUS_RELEASE_THRESHOLD {
            detach_and_free_actor_effect(pool, game, focus, record);
        }
    }
    true
}

/// Strip each of the eleven listed effect kinds from the creature's
/// effect chain.
/// C: `actorsys.c::apply_all_related_records`.
// @c-function apply_all_related_records
pub fn apply_all_related_records(pool: &mut PoolState, game: &mut GameState, owner: Id<Actor>) {
    for kind in game.bestiary.related_effects.iter().copied() {
        let kind = kind.record_kind();
        if let Some(effect) = game
            .effects
            .find_by_kind(game.actors.get(owner).effects, kind)
        {
            detach_and_free_actor_effect(pool, game, owner, effect);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::cellrm::{ActorDisplayStyle, RenderedGlyph};
    use crate::model::{
        test_catalog_slice, test_item_classes, ActionDefinition, ActorGeneration, ActorSpecies,
        ActorSpeciesKind, ActorTemplateAttributes, ActorTemplateHitDice, AdvancementClass,
        BestiaryCatalog, BestiaryNameEntry, ClassExperienceRequirement, Dice, ItemCatalog,
        ItemKind, MapGrid, TemperamentDescription, TerrainKind, TypeCatalog,
    };
    use std::collections::VecDeque;

    #[derive(Default)]
    struct TestServices {
        random: VecDeque<GameInt>,
        messages: Vec<String>,
        sounds: Vec<SoundEffect>,
        keys: VecDeque<u8>,
        rests: usize,
        ai_result: bool,
        visible: bool,
        pace: GameWord,
    }

    impl RandomSource for TestServices {
        fn random_below(&mut self, upper: GameInt) -> GameInt {
            let value = self.random.pop_front().unwrap_or(1);
            assert!((1..=upper).contains(&value), "{value} is outside d{upper}");
            value
        }
    }

    impl MessageSink for TestServices {
        fn write_message_line(&mut self, text: &str) {
            self.messages.push(text.to_owned());
        }
    }

    impl SoundSink for TestServices {
        fn play_sound_effect(&mut self, effect: SoundEffect) {
            self.sounds.push(effect);
        }
    }

    impl KeyInput for TestServices {
        fn read_key_code(&mut self) -> u16 {
            u16::from(self.keys.pop_front().unwrap_or(27))
        }
    }

    impl CellGameServices for TestServices {
        fn run_item_tag(&mut self, _game: &mut GameState, _first_item: Id<Item>, _tag: u16) {}
        fn run_actor_tag(&mut self, _game: &mut GameState, _actor: Id<Actor>, _tag: u16) {}
        fn run_effect_tag(
            &mut self,
            _game: &mut GameState,
            _effects: Option<Id<EffectRecord>>,
            _tag: u16,
            _actor: Id<Actor>,
        ) {
        }
        fn actor_is_visible_from(
            &mut self,
            _game: &GameState,
            _viewer_position: Position,
            _actor: Id<Actor>,
        ) -> bool {
            self.visible
        }
        fn can_see_coordinate(
            &mut self,
            _game: &GameState,
            _viewer: Id<Actor>,
            _position: Position,
        ) -> bool {
            self.visible
        }
        fn position_is_in_view(&mut self, _game: &GameState, _position: Position) -> bool {
            self.visible
        }
        fn map_cell_glyph(&mut self, _game: &GameState, _position: Position) -> RenderedGlyph {
            RenderedGlyph::default()
        }
        fn draw_actor(
            &mut self,
            _game: &GameState,
            _position: Position,
            _glyph: u8,
            _style: ActorDisplayStyle,
        ) {
        }
        fn draw_map_cell(&mut self, _game: &GameState, _position: Position, _glyph: RenderedGlyph) {
        }
    }

    impl WorldGameServices for TestServices {
        fn position_in_bounds(&mut self, game: &GameState, position: Position) -> bool {
            game.map.contains(position)
        }
        fn place_item(&mut self, game: &mut GameState, item: Id<Item>, position: Option<Position>) {
            place_on_map(game, self, position, Some(item));
        }
        fn can_see_coordinate(
            &mut self,
            _game: &GameState,
            _actor: Id<Actor>,
            _position: Position,
        ) -> bool {
            self.visible
        }
        fn activate_special_object(&mut self, _game: &mut GameState, _actor: Id<Actor>) {}
        fn format_corpse_name(
            &mut self,
            game: &GameState,
            _item: Id<Item>,
            effect: Id<EffectRecord>,
        ) -> String {
            super::format_corpse_name(game, effect)
        }
        fn describe_actor(&mut self, _game: &mut GameState, _actor: Id<Actor>) -> String {
            "creature".to_owned()
        }
        fn apply_poison(
            &mut self,
            _game: &mut GameState,
            _actor: Id<Actor>,
            _effect: EffectRecord,
        ) {
        }
        fn roll_dice_total(&mut self, base: GameInt, count: GameInt, faces: GameInt) -> GameInt {
            let mut total = base;
            for _ in 0..count {
                total = total.wrapping_add(self.random_below(faces));
            }
            total
        }
    }

    impl ActorGameServices for TestServices {
        fn draw_level(&mut self, _game: &GameState, _actor: Id<Actor>) {}
        fn draw_experience(&mut self, _game: &GameState, _actor: Id<Actor>) {}
        fn refresh_creature_panel(&mut self, _game: &GameState, _actor: Id<Actor>) {}
        fn draw_six_line_panel(&mut self, _game: &GameState) {}
        fn pace_after_effects(&mut self, _game: &GameState, _actor: Id<Actor>) -> GameWord {
            self.pace
        }
        fn update_actor_rest(&mut self, _game: &mut GameState, _actor: Id<Actor>) {
            self.rests += 1;
        }
        fn update_actor_awareness(&mut self, game: &mut GameState, actor: Id<Actor>) -> bool {
            game.actors.get_mut(actor).quarry = None;
            false
        }
        fn run_ai_action(
            &mut self,
            _game: &mut GameState,
            _actor: Id<Actor>,
            _action: Id<EffectRecord>,
        ) -> bool {
            self.ai_result
        }
        fn pick_map_target(
            &mut self,
            _game: &mut GameState,
            _actor: Id<Actor>,
        ) -> Option<Position> {
            Some(Position::new(1, 1))
        }
    }

    fn action_catalog() -> TypeCatalog {
        TypeCatalog {
            actions: test_catalog_slice(vec![ActionDefinition::default(); 160]),
            ..TypeCatalog::default()
        }
    }

    fn template(name: &'static str, base_level: u8) -> ActorTemplate {
        ActorTemplate {
            name,
            hit_dice: ActorTemplateHitDice {
                dice: Dice {
                    count: 1,
                    faces: 4,
                    base: 4,
                },
                experience: 10,
            },
            attributes: ActorTemplateAttributes {
                glyph: b'g',
                base_level,
                pace: 5,
                strength: 10,
                intelligence: 8,
                agility: 9,
                wisdom: 7,
                constitution: 10,
                charisma: 6,
                ..ActorTemplateAttributes::default()
            },
            generation: ActorGeneration {
                level_scaled: true,
                ..ActorGeneration::default()
            },
            ..ActorTemplate::default()
        }
    }

    fn test_game_with_first_template(
        form_names: &'static [BestiaryNameEntry],
        extra_pack_members: u8,
    ) -> GameState {
        let mut first_template = template("goblin", 1);
        first_template.form_names = form_names;
        first_template.generation.extra_pack_members = extra_pack_members;
        let mut game = GameState {
            map: MapGrid::new(100, 50),
            item_catalog: ItemCatalog {
                classes: test_item_classes(vec![vec![ItemKind::default()]; 10]),
                name_slots: vec![String::new(); 32],
            },
            type_catalog: action_catalog(),
            bestiary: BestiaryCatalog {
                global_form_name: "human",
                species: test_catalog_slice(vec![ActorSpecies {
                    kind: ActorSpeciesKind::Human,
                    name: "goblins",
                    variants: test_catalog_slice(vec![first_template, template("hobgoblin", 5)]),
                }]),
                special_equipment_grant: ActorGrant::default(),
                temperament_descriptions: &[
                    TemperamentDescription {
                        temperament: ActorTemperament::LawfulGood,
                        text: "choice 0",
                    },
                    TemperamentDescription {
                        temperament: ActorTemperament::NeutralGood,
                        text: "choice 1",
                    },
                    TemperamentDescription {
                        temperament: ActorTemperament::ChaoticGood,
                        text: "choice 2",
                    },
                    TemperamentDescription {
                        temperament: ActorTemperament::LawfulNeutral,
                        text: "choice 3",
                    },
                    TemperamentDescription {
                        temperament: ActorTemperament::TrueNeutral,
                        text: "choice 4",
                    },
                    TemperamentDescription {
                        temperament: ActorTemperament::ChaoticNeutral,
                        text: "choice 5",
                    },
                    TemperamentDescription {
                        temperament: ActorTemperament::LawfulEvil,
                        text: "choice 6",
                    },
                    TemperamentDescription {
                        temperament: ActorTemperament::NeutralEvil,
                        text: "choice 7",
                    },
                    TemperamentDescription {
                        temperament: ActorTemperament::ChaoticEvil,
                        text: "choice 8",
                    },
                ],
                experience_requirements: &[ClassExperienceRequirement {
                    class: AdvancementClass::Townsperson,
                    base: 100,
                }],
                death_phrases: &[" dies"; 7],
                related_effects: &[CatalogEffect::Kind(26); 11],
            },
            ..GameState::default()
        };
        for row in 0..100 {
            for column in 0..50 {
                game.map.cell_mut(Position::new(row, column)).terrain = TerrainKind::OCCUPIED;
            }
        }
        game
    }

    fn test_game() -> GameState {
        test_game_with_first_template(&[], 0)
    }

    #[test]
    fn template_and_form_rank_counts_use_structured_catalogs() {
        let game = test_game_with_first_template(
            test_catalog_slice(vec![
                BestiaryNameEntry { name: "", rank: 2 },
                BestiaryNameEntry { name: "", rank: 5 },
            ]),
            0,
        );
        assert_eq!(count_templates_within_level(&game, 0, 4), 1);
        assert_eq!(count_templates_within_level(&game, 0, 5), 2);
        assert_eq!(
            count_level_ids(&game, &game.bestiary.required_species(0).variants[0], 4),
            1
        );
    }

    #[test]
    fn single_species_floor_only_rolls_families_available_at_level_one() {
        let game = GameState {
            bestiary: crate::catalogs::bestiary_catalog(),
            ..GameState::default()
        };
        assert_eq!(
            count_templates_within_level(&game, ActorSpeciesKind::Vampire as usize, 1),
            0,
            "the seed-one regression depends on Vampires being unavailable at rank one"
        );
        let candidate_count = game
            .bestiary
            .species
            .iter()
            .filter(|species| {
                let kind = species.kind as usize;
                kind < CREATURE_KIND_ROLL as usize
                    && species.kind != ActorSpeciesKind::Mold
                    && species.kind != ActorSpeciesKind::CarnivorousPlant
                    && count_templates_within_level(&game, kind, 1) != 0
            })
            .count();
        assert!(candidate_count > 0);

        for roll in 1..=candidate_count {
            let mut services = TestServices {
                random: [roll as GameInt].into(),
                ..TestServices::default()
            };
            let kind = choose_single_species_kind(&game, &mut services, 1)
                .expect("the complete catalog has rank-one creature families");
            assert_ne!(kind, ActorSpeciesKind::Mold as usize);
            assert_ne!(kind, ActorSpeciesKind::CarnivorousPlant as usize);
            assert_ne!(kind, ActorSpeciesKind::Vampire as usize);
            assert_ne!(count_templates_within_level(&game, kind, 1), 0);
        }
    }

    #[test]
    fn health_and_intelligence_bands_match_compiled_c_leaf_cases() {
        let mut game = test_game();
        let quarry = game.actors.insert(Actor::default());
        game.actors.get_mut(quarry).stats.base_stats[ActorAttribute::Intelligence.index()] = 20;
        let actor = game.actors.insert(Actor {
            quarry: Some(quarry),
            ..Actor::default()
        });
        game.actors.get_mut(actor).stats.maximum_hit_points = 100;
        game.actors.get_mut(actor).stats.hit_points = 55;
        game.actors.get_mut(actor).stats.base_stats[ActorAttribute::Intelligence.index()] = 12;
        assert_eq!(value_band(&game, actor), 2);
        assert_eq!(intelligence_shortfall_band(&game, actor), 1);
    }

    #[test]
    fn creature_factory_sets_stats_form_and_typed_pack_links() {
        let mut game = test_game_with_first_template(
            test_catalog_slice(vec![BestiaryNameEntry { name: "", rank: 1 }]),
            1,
        );
        let mut pool = PoolState::default();
        let mut services = TestServices {
            random: [1, 2, 1, 1, 1, 1].into(),
            ..TestServices::default()
        };
        let leader = create_creature(
            &mut pool,
            &mut game,
            &mut services,
            Some(0),
            Some(0),
            None,
            3,
        )
        .unwrap();
        let follower = game.actors.get(leader).next.unwrap();
        assert_eq!(game.actors.get(follower).previous, Some(leader));
        assert_eq!(
            game.actors.get(leader).stats.base_stats[ActorAttribute::Strength.index()],
            10
        );
        assert!(game
            .effects
            .find_by_kind(
                game.actors.get(leader).effects,
                EffectKindId::Adjective.id()
            )
            .is_some());
        assert_eq!(pool.creature_allocated_count(), 2);
    }

    #[test]
    fn description_uses_form_name_and_true_sight_relationship() {
        let mut game = test_game_with_first_template(
            test_catalog_slice(vec![BestiaryNameEntry {
                name: "black",
                rank: 0,
            }]),
            0,
        );
        let mut pool = PoolState::default();
        let mut services = TestServices::default();
        let owner = game.actors.insert(Actor::default());
        prepend_actor_effect(
            &mut game,
            owner,
            EffectRecord {
                kind: EffectKindId::Adjective.id(),
                magnitude: 0,
                ..EffectRecord::default()
            },
        );
        let focus = game.actors.insert(Actor::default());
        prepend_actor_effect(
            &mut game,
            focus,
            EffectRecord {
                kind: EffectKindId::TrueSight.id(),
                ..EffectRecord::default()
            },
        );
        game.focus_actor = Some(focus);
        assert_eq!(
            describe_related_owner(&mut pool, &mut game, &mut services, owner),
            "black goblin choice 4"
        );
    }

    #[test]
    fn description_ignores_form_effect_when_species_has_no_forms() {
        let mut game = test_game_with_first_template(&[], 0);
        let mut pool = PoolState::default();
        let mut services = TestServices::default();
        let owner = game.actors.insert(Actor::default());
        prepend_actor_effect(
            &mut game,
            owner,
            EffectRecord {
                kind: EffectKindId::Adjective.id(),
                magnitude: 0,
                ..EffectRecord::default()
            },
        );

        assert_eq!(
            describe_related_owner(&mut pool, &mut game, &mut services, owner),
            "goblin"
        );
    }

    #[test]
    fn filter_collection_preserves_chain_order_and_twenty_record_limit() {
        let mut game = test_game();
        let actor = game.actors.insert(Actor::default());
        for index in 0..22 {
            prepend_actor_effect(
                &mut game,
                actor,
                EffectRecord {
                    kind: crate::model::action_record_kind(index),
                    strength: 0x0005,
                    ..EffectRecord::default()
                },
            );
        }
        let filtered = collect_filter_nodes(&game, actor, 0x0001);
        assert_eq!(filtered.len(), 20);
        assert_eq!(
            game.effects.get(filtered[0]).kind,
            crate::model::action_record_kind(21)
        );
    }

    #[test]
    fn ai_without_matching_action_banks_effective_pace() {
        let mut game = test_game();
        let actor = game.actors.insert(Actor {
            position: Position::new(4, 4),
            ..Actor::default()
        });
        game.actors.get_mut(actor).stats.maximum_hit_points = 20;
        game.actors.get_mut(actor).stats.hit_points = 20;
        let mut services = TestServices {
            pace: 7,
            ..TestServices::default()
        };
        object_ai_turn(&mut game, &mut services, actor);
        assert_eq!(game.actors.get(actor).stored_moves, 7);
        assert_eq!(services.rests, 0);
    }

    #[test]
    fn related_effect_sweep_removes_each_catalogued_kind() {
        let mut game = test_game();
        let mut pool = PoolState::default();
        game.bestiary.related_effects =
            test_catalog_slice((100..111).map(CatalogEffect::Kind).collect());
        let actor = game.actors.insert(Actor::default());
        for kind in 100..111 {
            prepend_actor_effect(
                &mut game,
                actor,
                EffectRecord {
                    kind,
                    ..EffectRecord::default()
                },
            );
        }
        apply_all_related_records(&mut pool, &mut game, actor);
        assert!(game.actors.get(actor).effects.is_none());
        assert_eq!(pool.freed_record_count(), 11);
    }
}
