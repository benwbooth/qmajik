//! Direct translation of `recomp/source/navall.c`.
//!
//! This is the recovered navigation translation unit: rest, jumping,
//! retreat and fallback movement, shop tracking, parley, pool immersion,
//! theft, noise reactions, equipment changes, target blinking, and flight.
//! Native Rust keeps actor, item, and effect relationships as typed arena
//! identities. Calls owned by later translation units remain explicit on
//! [`NavigationGameServices`].

use crate::actorsys::{
    describe_related_owner, destroy_actor, remove_parley_actor, ActorGameServices,
};
use crate::catalog_symbols::{EffectKindId, EffectTagId};
use crate::cellrm::{
    add_object_chain_to_cell, cell_accepts_object, detach_actor_from_cell, place_cell_payload,
    place_on_map,
};
use crate::model::{
    action_definition_from_record_kind, action_record_kind, ActionDefinitionId, Actor,
    ActorAttribute, ActorModes, ActorSpeciesKind, ActorStateFlags, ActorTemperament,
    CharacterClass, Direction, EffectFlags, EffectHandler, EffectKind, EffectRecord, EffectTag,
    EventCallback, EventRecord, GameInt, GameState, GameWord, HumanVariant, Id, Item,
    ItemCategoryFlags, ItemDescriptorFlags, ItemFlags, ItemKindCapabilities, Position,
    SpellTraditions,
};
use crate::platform::{GameKey, SoundEffect};
use crate::poolmem::{allocate_pool_record, free_record_chain, PoolGameServices, PoolState};
use crate::runtime::dispatch::DefinitionHandler;
use crate::worldsys::{attach_item_effect, format_item_display_name};

const REST_RECOVERY_DIVISOR: i16 = 6;
const REST_RECOVERY_BASE: i16 = 1;
const REST_RECOVERY_ROLL_FACES: i16 = 20;
const REST_RECOVERY_ROLL_BELOW: i16 = 11;
const REST_PACE_MULTIPLIER: u16 = 2;
const RANDOM_ACTION_ROLL: i16 = 10;
const RANDOM_ACTION_IDLE_LIMIT: i16 = 6;
const DIRECTION_ROLL_FACES: i16 = 9;

const JUMP_STRENGTH_DIVISOR: i16 = 3;
const JUMP_TIRING_ROLL: i16 = 20;
const JUMP_TIRING_LIMIT: i16 = 3;
const JUMP_FUMBLE_ROLL: i16 = 100;
const JUMP_DEXTERITY_SCALE: i16 = 2;
const JUMP_MINOR_FUMBLE_LIMIT: i16 = 51;
const JUMP_MAJOR_FUMBLE_PENALTY: i16 = 2;
const JUMP_LIGHT_WEIGHT_LIMIT: u8 = 20;
const JUMP_MEDIUM_WEIGHT_LIMIT: u8 = 50;
const JUMP_HEAVY_WEIGHT_LIMIT: u8 = 100;
const JUMP_VERY_HEAVY_WEIGHT_LIMIT: u8 = 175;
const JUMP_MAXIMUM_WEIGHT: u8 = 250;
const JUMP_DISTANCE_SCALE: i16 = 20;
const JUMP_MAP_DISTANCE_DIVISOR: i16 = 40;

const SHOP_GREETING_DISTANCE_LIMIT: i16 = 5;
const SHOP_WARNING_DISTANCE_LIMIT: i16 = 6;

const POOL_DEPTH_TIER_DIVISOR: i16 = 3;
const POOL_WADING_PACE_DIVISOR: u16 = 2;
const POOL_WADING_PACE_BASE: u16 = 1;
const POOL_SLIP_ROLL_FACES: i16 = 100;
const POOL_SLIP_DEXTERITY_SCALE: i16 = 2;
const POOL_IMMERSION_DAMAGE_BASE: i16 = 1;

const NOISE_ROLL_FACES: i16 = 20;
const NOISE_IGNORED_BELOW: i16 = 11;
const NOISE_PACE_DIVISOR: u16 = 3;
const NOISE_PACE_BASE: u16 = 1;
const THEFT_ROLL_FACES: i16 = 100;

const PARLEY_MAXIMUM_DISTANCE: i16 = 1;
const PARLEY_HERO_LOW_LIMIT: u8 = 3;
const PARLEY_HERO_HIGH_LIMIT: u8 = 5;
const PARLEY_MINIMUM_INTELLIGENCE: i16 = 10;
const PARLEY_DISPOSITION_HOSTILE: i16 = 0;
const PARLEY_DISPOSITION_FREE_ATTACK: i16 = 1;
const PARLEY_DISPOSITION_BREAKS_OFF: i16 = 2;
const PARLEY_DISPOSITION_NEUTRAL: i16 = 5;
const PARLEY_DISPOSITION_MAXIMUM: i16 = 10;
const PARLEY_INFORMATION_ROLL_FACES: i16 = 20;
const PARLEY_INFORMATION_ROLL_UNDER: i16 = 10;
const PARLEY_ATTACK_STAT_LIMIT: u8 = 14;
const PARLEY_ATTACK_STAT_MULTIPLIER: i16 = 2;
const PARLEY_RIPOFF_STAT_MULTIPLIER: i16 = 3;
const PARLEY_STEAL_UNNOTICED_AT: i16 = 16;
const PARLEY_CAUGHT_ROLL_UNDER: i16 = 2;
const PARLEY_SEEN_ROLL_FACES: i16 = 10;
const PARLEY_SEEN_ROLL_UNDER: i16 = 7;
const PARLEY_GIFT_LEVEL_LIMIT: i16 = -7;
const PARLEY_GIFT_LEVEL_VALUE: i16 = 50;
const PARLEY_GIFT_BASE_VALUE: i16 = 10;
const PARLEY_FOLLOWER_BASE_MAGNITUDE: i16 = 400;
const PARLEY_WHEEDLE_ROLL_UNDER: i16 = 3;
const PARLEY_ENCHANTMENT_VALUE: i16 = 500;
const PARLEY_ENCHANTMENT_PRICE_DIVISOR: i16 = 3;
const PARLEY_UNKNOWN_ITEM_LEVEL_MARGIN: i16 = 5;
const PARLEY_SELL_PRICE_DIVISOR: i16 = 2;
const PARLEY_TEACHER_LEVEL_DIVISOR: u8 = 3;
const PARLEY_FIRST_SPELL_LEVEL: u8 = 1;
const PARLEY_MAXIMUM_SPELL_LEVEL: u8 = 7;
const PARLEY_AVERAGE_CHARISMA: i16 = 12;
const PARLEY_CHARISMA_PRICE_DIVISOR: i16 = 12;

const PARLEY_MUCH_WEAKER_LEVEL_LIMIT: i16 = -5;
const PARLEY_WEAKER_LEVEL_LIMIT: i16 = -1;
const PARLEY_STRONGER_LEVEL_LIMIT: i16 = 1;
const PARLEY_MUCH_STRONGER_LEVEL_LIMIT: i16 = 5;
const PARLEY_MUCH_WEAKER_DURATION: i16 = 6_000;
const PARLEY_WEAKER_DURATION: i16 = 5_000;
const PARLEY_PEER_DURATION: i16 = 4_000;
const PARLEY_STRONGER_DURATION: i16 = 3_000;
const PARLEY_MUCH_STRONGER_DURATION: i16 = 1_000;

const FLYING_CHECK_FACES: i16 = 20;
const FLYING_REMAINS_UNDER: i16 = 16;

/// Screen and cross-unit operations used by the recovered navigation code.
/// Every method represents a real C call; final game composition connects it
/// to the matching translated unit and SDL backend.
pub trait NavigationGameServices: ActorGameServices + PoolGameServices {
    /// Draw hit points.
    fn draw_hit_points(&mut self, game: &GameState, actor: Id<Actor>);
    /// Draw mana.
    fn draw_mana(&mut self, game: &GameState, actor: Id<Actor>);
    /// Refresh actor view edges.
    fn refresh_actor_view_edges(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Move toward linked actor.
    fn move_toward_linked_actor(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        movement: Id<EffectRecord>,
    );
    /// Move actor along line.
    fn move_actor_along_line(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        movement: Id<EffectRecord>,
    );
    /// Resolve one actor step, including blockers, combat, and cell effects.
    fn object_attempt_step(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool;
    /// Run item tag until handled.
    fn run_item_tag_until_handled(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: EffectTag,
    ) -> bool;
    /// Return the mutable effect-chain head associated with an item.
    fn item_effects_handle(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: EffectTag,
        target: NavigationEffectTarget,
    ) -> bool;
    /// Visit an item's effect chain while permitting handlers to detach nodes.
    fn walk_mutating_item_effects(&mut self, game: &mut GameState, item: Id<Item>, tag: EffectTag);
    /// Choose inventory item.
    fn choose_inventory_item(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        wearable_only: bool,
    ) -> Option<Id<Item>>;
    /// Choose worn item.
    fn choose_worn_item(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Id<Item>>;
    /// Choose pin anchor slot.
    fn choose_pin_anchor_slot(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<usize>;
    /// Find free equipment slot.
    fn find_free_equipment_slot(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> Option<usize>;
    /// Blink a cursor or highlight at a visible map coordinate.
    fn blink_map_position(&mut self, game: &GameState, glyph: u8, position: Position);
    /// Replace the game viewport with the parley interface.
    fn enter_parley_screen(&mut self);
    /// Draw parley menu.
    fn draw_parley_menu(&mut self, title: &str, actions: &[&str]);
    /// Restore the map/status layout after a modal interface closes.
    fn restore_game_screen(&mut self);
    /// Show random rumor.
    fn show_random_rumor(&mut self) -> &'static str;
    /// Transfer the selected item or gold offered during parley.
    fn give_parley_change(&mut self, game: &mut GameState, actor: Id<Actor>, amount: GameInt);
    /// Remove item record.
    fn remove_item_record(
        &mut self,
        pool: &mut PoolState,
        game: &mut GameState,
        item: Id<Item>,
        announce: bool,
    );
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Record category whose effects are consulted during navigation.
pub enum NavigationEffectTarget {
    /// Read movement modifiers attached to an actor.
    Actor(Id<Actor>),
    /// Read movement modifiers attached to an item.
    Item(Id<Item>),
}

fn actor_effect(game: &GameState, actor: Id<Actor>, kind: EffectKind) -> Option<Id<EffectRecord>> {
    game.effects
        .find_by_kind(game.actors.get(actor).effects, kind)
}

fn prepend_actor_effect(
    pool: &mut PoolState,
    game: &mut GameState,
    actor: Id<Actor>,
    mut record: EffectRecord,
) -> Id<EffectRecord> {
    let record_id = allocate_pool_record(pool, game);
    let old_head = game.actors.get(actor).effects;
    record.previous = None;
    record.next = old_head;
    *game.effects.get_mut(record_id) = record;
    if let Some(old_head) = old_head {
        game.effects.get_mut(old_head).previous = Some(record_id);
    }
    game.actors.get_mut(actor).effects = Some(record_id);
    record_id
}

fn detach_actor_effect(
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

fn append_effect(game: &mut GameState, after: Id<EffectRecord>, next: Id<EffectRecord>) {
    let old_next = game.effects.get(after).next;
    game.effects.get_mut(after).next = Some(next);
    game.effects.get_mut(next).previous = Some(after);
    game.effects.get_mut(next).next = old_next;
    if let Some(old_next) = old_next {
        game.effects.get_mut(old_next).previous = Some(next);
    }
}

fn make_effect(
    pool: &mut PoolState,
    game: &mut GameState,
    kind: EffectKind,
    strength: GameInt,
    magnitude: GameInt,
    tag: EffectTag,
    handler: EffectHandler,
) -> Id<EffectRecord> {
    let id = allocate_pool_record(pool, game);
    *game.effects.get_mut(id) = EffectRecord {
        kind,
        strength,
        magnitude,
        tag,
        handler,
        ..EffectRecord::default()
    };
    id
}

fn total_actor_effect(
    services: &mut impl NavigationGameServices,
    game: &GameState,
    actor: Id<Actor>,
    tag: EffectTag,
    base: GameInt,
) -> GameInt {
    PoolGameServices::total_actor_effect(services, game, actor, tag, base)
}

fn pace_after_effects(
    services: &mut impl NavigationGameServices,
    game: &GameState,
    actor: Id<Actor>,
) -> u16 {
    ActorGameServices::pace_after_effects(services, game, actor)
}

fn can_see_coordinate(
    services: &mut impl NavigationGameServices,
    game: &GameState,
    actor: Id<Actor>,
    position: Position,
) -> bool {
    crate::cellrm::CellGameServices::can_see_coordinate(services, game, actor, position)
}

fn actor_is_visible(
    services: &mut impl NavigationGameServices,
    game: &GameState,
    viewer: Position,
    actor: Id<Actor>,
) -> bool {
    crate::cellrm::CellGameServices::actor_is_visible_from(services, game, viewer, actor)
}

pub(crate) fn direction_from_delta(row_delta: i16, column_delta: i16) -> Option<Direction> {
    match (row_delta.signum(), column_delta.signum()) {
        (-1, 1) => Some(Direction::SouthWest),
        (0, 1) => Some(Direction::South),
        (1, 1) => Some(Direction::SouthEast),
        (-1, 0) => Some(Direction::West),
        (1, 0) => Some(Direction::East),
        (-1, -1) => Some(Direction::NorthWest),
        (0, -1) => Some(Direction::North),
        (1, -1) => Some(Direction::NorthEast),
        _ => None,
    }
}

pub(crate) fn direction_from_roll(value: i16) -> Option<Direction> {
    match value {
        1 => Some(Direction::SouthWest),
        2 => Some(Direction::South),
        3 => Some(Direction::SouthEast),
        4 => Some(Direction::West),
        6 => Some(Direction::East),
        7 => Some(Direction::NorthWest),
        8 => Some(Direction::North),
        9 => Some(Direction::NorthEast),
        _ => None,
    }
}

pub(crate) fn right_turn(direction: Direction) -> Direction {
    match direction {
        Direction::North => Direction::NorthEast,
        Direction::NorthEast => Direction::East,
        Direction::East => Direction::SouthEast,
        Direction::SouthEast => Direction::South,
        Direction::South => Direction::SouthWest,
        Direction::SouthWest => Direction::West,
        Direction::West => Direction::NorthWest,
        Direction::NorthWest => Direction::North,
    }
}

pub(crate) fn left_turn(direction: Direction) -> Direction {
    match direction {
        Direction::North => Direction::NorthWest,
        Direction::NorthWest => Direction::West,
        Direction::West => Direction::SouthWest,
        Direction::SouthWest => Direction::South,
        Direction::South => Direction::SouthEast,
        Direction::SouthEast => Direction::East,
        Direction::East => Direction::NorthEast,
        Direction::NorthEast => Direction::North,
    }
}

fn stepped_position(position: Position, direction: Direction) -> Option<Position> {
    let row = i16::from(position.row) + direction.row_step();
    let column = i16::from(position.column) + direction.column_step();
    Some(Position::new(
        u8::try_from(row).ok()?,
        u8::try_from(column).ok()?,
    ))
}

fn offset_position(position: Position, distance: i16, direction: Direction) -> Position {
    let row = i16::from(position.row) + direction.row_step() * distance;
    let column = i16::from(position.column) + direction.column_step() * distance;
    Position::new(row as u8, column as u8)
}

fn wrapping_add_moves(game: &mut GameState, actor: Id<Actor>, amount: u16) {
    let moves = game.actors.get(actor).stored_moves;
    game.actors.get_mut(actor).stored_moves = moves.wrapping_add(amount);
}

fn unlink_inventory_item(game: &mut GameState, actor: Id<Actor>, item: Id<Item>) {
    let previous = game.items.get(item).previous;
    let next = game.items.get(item).next;
    if let Some(previous) = previous {
        game.items.get_mut(previous).next = next;
    } else if game.actors.get(actor).inventory == Some(item) {
        game.actors.get_mut(actor).inventory = next;
    }
    if let Some(next) = next {
        game.items.get_mut(next).previous = previous;
    }
    game.items.get_mut(item).next = None;
    game.items.get_mut(item).previous = None;
}

fn prepend_inventory_item(game: &mut GameState, actor: Id<Actor>, item: Id<Item>) {
    let old_head = game.actors.get(actor).inventory;
    let mut tail = item;
    while let Some(next) = game.items.get(tail).next {
        tail = next;
    }
    game.items.get_mut(item).previous = None;
    game.items.get_mut(tail).next = old_head;
    if let Some(old_head) = old_head {
        game.items.get_mut(old_head).previous = Some(tail);
    }
    game.actors.get_mut(actor).inventory = Some(item);
}

fn inventory_contains_flag(game: &GameState, actor: Id<Actor>, flag: GameWord) -> bool {
    let mut heads = vec![game.actors.get(actor).inventory];
    if let Some(equipment) = &game.actors.get(actor).equipment {
        heads.extend(equipment.items);
    }
    heads.into_iter().any(|mut cursor| {
        while let Some(item) = cursor {
            let record = game.items.get(item);
            if record.flags.contains(flag) {
                return true;
            }
            cursor = record.next;
        }
        false
    })
}

/// Per-turn rest tick.  When the actor is the hero an 11-in-20 roll
/// regains hits and energy from the two recovery stats; any tiredness
/// tiredness effect is removed ("you are less tired"); resting banks
/// twice the usual action cost.  Gone creatures skip it.
/// C: `navall.c::update_actor_rest`.
// @c-function update_actor_rest
pub fn update_actor_rest(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
) -> bool {
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return true;
    }

    if game.hero == Some(actor)
        && services.random_below(REST_RECOVERY_ROLL_FACES) < REST_RECOVERY_ROLL_BELOW
    {
        let health_gain = i16::from(
            game.actors.get(actor).stats.base_stats[ActorAttribute::Constitution.index()],
        ) / REST_RECOVERY_DIVISOR
            + REST_RECOVERY_BASE;
        let maximum_health = game.actors.get(actor).stats.maximum_hit_points;
        let health = game.actors.get(actor).stats.hit_points + health_gain;
        game.actors.get_mut(actor).stats.hit_points = health.min(maximum_health);
        services.draw_hit_points(game, actor);

        let mana_gain = i16::from(
            game.actors.get(actor).stats.base_stats[ActorAttribute::Intelligence.index()],
        ) / REST_RECOVERY_DIVISOR
            + REST_RECOVERY_BASE;
        let maximum_mana = i16::from(game.actors.get(actor).stats.maximum_mana);
        let mana = i16::from(game.actors.get(actor).stats.mana) + mana_gain;
        game.actors.get_mut(actor).stats.mana = mana.min(maximum_mana) as u8;
        services.draw_mana(game, actor);
    }

    if let Some(tired) = actor_effect(game, actor, EffectKindId::Tired.id()) {
        detach_actor_effect(pool, game, actor, tired);
        if game.hero == Some(actor) {
            services.write_message_line("you are less tired");
            services.draw_hit_points(game, actor);
        }
    }

    let pace = pace_after_effects(services, game, actor);
    wrapping_add_moves(game, actor, pace.wrapping_mul(REST_PACE_MULTIPLIER));
    if game.hero == Some(actor) {
        services.refresh_actor_view_edges(game, actor);
    }
    true
}

/// Turn tick for a creature carrying a confusion effect: while confused it
/// acts randomly; otherwise, once it has a
/// quarry, it attaches a wandering action with the linked-pursuit handler and
/// moves toward the quarry.
/// C: `navall.c::confused_wander_or_pursue_tick`.
// @c-function confused_wander_or_pursue_tick
pub fn confused_wander_or_pursue_tick(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
    effect: Option<Id<EffectRecord>>,
) -> bool {
    if actor_effect(game, actor, EffectKindId::Confusion.id()).is_some() {
        return choose_random_action(pool, game, services, actor, effect);
    }
    if game.actors.get(actor).quarry.is_none() {
        return false;
    }
    let movement = prepend_actor_effect(
        pool,
        game,
        actor,
        EffectRecord {
            kind: EffectKindId::Wandering.id(),
            tag: EffectTagId::ActionPhase.id(),
            handler: DefinitionHandler::MoveTowardLinkedActor.id(),
            ..EffectRecord::default()
        },
    );
    services.move_toward_linked_actor(game, actor, movement);
    true
}

/// Make an actor jump toward its quarry, or in a random noncentral direction
/// while confused.  Flying actors and actors in the second jump-suppressing
/// mode refuse the action; tired actors rest instead.  An occupied landing
/// direction is allowed only when the occupant is the hero.
///
/// Strength determines the initial jump power.  A failed dexterity check
/// reduces it, carried weight converts it into movement displacement, and a
/// tiring roll can attach the tired effect.  The primary movement record is
/// followed by a destination record containing packed row and column values;
/// move_actor_along_line consumes the pair.
/// C: `navall.c::update_actor_jump`.
// @c-function update_actor_jump
pub fn update_actor_jump(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
) -> bool {
    let modes = game.actors.get(actor).modes;
    if modes.contains(ActorModes::LEVITATED) || modes.contains(ActorModes::FLYING) {
        return false;
    }
    if actor_effect(game, actor, EffectKindId::Tired.id()).is_some() {
        update_actor_rest(pool, game, services, actor);
        return true;
    }

    let direction = if actor_effect(game, actor, EffectKindId::Confusion.id()).is_some() {
        loop {
            if let Some(direction) =
                direction_from_roll(services.random_below(DIRECTION_ROLL_FACES))
            {
                break direction;
            }
        }
    } else {
        let quarry = game
            .actors
            .get(actor)
            .quarry
            .expect("the recovered jump action requires a quarry");
        let from = game.actors.get(actor).position;
        let to = game.actors.get(quarry).position;
        direction_from_delta(
            i16::from(to.row) - i16::from(from.row),
            i16::from(to.column) - i16::from(from.column),
        )
        .expect("a jump quarry cannot occupy the actor's square")
    };

    let position = game.actors.get(actor).position;
    let Some(adjacent) = stepped_position(position, direction) else {
        return false;
    };
    if let Some(occupant) = game.map.cell(adjacent).actor {
        if game.hero != Some(occupant) {
            return false;
        }
    }

    if let Some(hero) = game.hero {
        if actor_is_visible(services, game, game.actors.get(hero).position, actor) {
            let description = describe_related_owner(pool, game, services, actor);
            let suffix = if game.actors.get(actor).quarry == game.hero {
                " jumps towards you"
            } else {
                " jumps"
            };
            services.play_sound_effect(SoundEffect::AlternatingRise);
            services.write_message_line(&format!("the {description}{suffix}"));
        }
    }

    let strength =
        i16::from(game.actors.get(actor).stats.base_stats[ActorAttribute::Strength.index()]);
    let mut jump_power =
        total_actor_effect(services, game, actor, EffectTagId::Strength.id(), strength)
            / JUMP_STRENGTH_DIVISOR;
    if services.random_below(JUMP_TIRING_ROLL) < JUMP_TIRING_LIMIT {
        prepend_actor_effect(
            pool,
            game,
            actor,
            EffectRecord {
                kind: EffectKindId::Tired.id(),
                strength: -1,
                tag: EffectTagId::Strength.id(),
                ..EffectRecord::default()
            },
        );
    }

    let agility =
        i16::from(game.actors.get(actor).stats.base_stats[ActorAttribute::Dexterity.index()]);
    if services.random_below(JUMP_FUMBLE_ROLL)
        > total_actor_effect(services, game, actor, EffectTagId::Dexterity.id(), agility)
            * JUMP_DEXTERITY_SCALE
    {
        if services.random_below(JUMP_FUMBLE_ROLL) < JUMP_MINOR_FUMBLE_LIMIT {
            jump_power -= 1;
        } else {
            jump_power -= JUMP_MAJOR_FUMBLE_PENALTY;
        }
    }

    let shield = game.actors.get(actor).shield;
    let weight_penalty = if shield < JUMP_LIGHT_WEIGHT_LIMIT {
        -JUMP_DISTANCE_SCALE
    } else if shield < JUMP_MEDIUM_WEIGHT_LIMIT {
        0
    } else if shield < JUMP_HEAVY_WEIGHT_LIMIT {
        JUMP_DISTANCE_SCALE
    } else if shield < JUMP_VERY_HEAVY_WEIGHT_LIMIT {
        JUMP_DISTANCE_SCALE * 2
    } else if shield < JUMP_MAXIMUM_WEIGHT {
        JUMP_DISTANCE_SCALE * 3
    } else {
        jump_power * JUMP_DISTANCE_SCALE
    };
    let displacement = jump_power * JUMP_DISTANCE_SCALE - weight_penalty;
    let movement = prepend_actor_effect(
        pool,
        game,
        actor,
        EffectRecord {
            kind: EffectKindId::ItemFlight.id(),
            magnitude: displacement,
            ..EffectRecord::default()
        },
    );
    game.effects
        .get_mut(movement)
        .flags
        .insert(EffectFlags::CHAINED);
    let destination = offset_position(
        position,
        displacement / JUMP_MAP_DISTANCE_DIVISOR,
        direction,
    );
    let packed_destination = (i16::from(destination.row) << 8) | i16::from(destination.column);
    let target = make_effect(
        pool,
        game,
        EffectKindId::FlightTarget.id(),
        0,
        packed_destination,
        0,
        0,
    );
    append_effect(game, movement, target);
    services.move_actor_along_line(game, actor, movement);
    let pace = pace_after_effects(services, game, actor);
    wrapping_add_moves(game, actor, pace);
    true
}

/// Random turn for a scrambled actor: six times in ten do nothing,
/// otherwise walk one step in a random non-5 direction (5 = stand still).
/// The effect record selects this handler but does not affect the choice.
/// C: `navall.c::choose_random_action`.
// @c-function choose_random_action
pub fn choose_random_action(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
    _effect: Option<Id<EffectRecord>>,
) -> bool {
    if services.random_below(RANDOM_ACTION_ROLL) < RANDOM_ACTION_IDLE_LIMIT {
        return false;
    }
    let direction = loop {
        if let Some(direction) = direction_from_roll(services.random_below(DIRECTION_ROLL_FACES)) {
            break direction;
        }
    };
    try_actor_direction_fallbacks(pool, game, services, actor, direction)
}

/// Pick a retreat direction.  With a quarry that can currently see the
/// actor, prefer the first adjacent passable square the quarry cannot
/// reach with a straight path (a hiding step); otherwise step directly
/// away from the quarry, or away from the hero when nothing has been
/// fixed on.  The pick is handed to the fallback ladder, which veers
/// around blocked squares.
/// C: `navall.c::choose_retreat_direction`.
// @c-function choose_retreat_direction
pub fn choose_retreat_direction(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
) {
    let actor_position = game.actors.get(actor).position;
    let quarry = game.actors.get(actor).quarry.or(game.hero);
    let Some(quarry) = quarry else {
        return;
    };
    let quarry_position = game.actors.get(quarry).position;
    let mut chosen = None;
    if game.actors.get(actor).quarry.is_some()
        && actor_is_visible(services, game, quarry_position, actor)
    {
        for candidate in Direction::ALL {
            let Some(position) = stepped_position(actor_position, candidate) else {
                continue;
            };
            if cell_accepts_object(game, i16::from(position.row), i16::from(position.column))
                && !can_see_coordinate(services, game, quarry, position)
            {
                chosen = Some(candidate);
                break;
            }
        }
    }
    let direction = chosen.or_else(|| {
        direction_from_delta(
            i16::from(actor_position.row) - i16::from(quarry_position.row),
            i16::from(actor_position.column) - i16::from(quarry_position.column),
        )
    });
    if let Some(direction) = direction {
        try_actor_direction_fallbacks(pool, game, services, actor, direction);
    }
}

/// Clear bit 0x4 of the flag word on every item the creature carries:
/// the whole pack chain, then each of the sixteen slot chains.
/// C: `navall.c::clear_node_marks`.
// @c-function clear_node_marks
pub fn clear_node_marks(game: &mut GameState, actor: Id<Actor>) {
    let mut heads = vec![game.actors.get(actor).inventory];
    if let Some(equipment) = &game.actors.get(actor).equipment {
        heads.extend(equipment.items);
    }
    for mut cursor in heads {
        while let Some(item) = cursor {
            cursor = game.items.get(item).next;
            game.items.get_mut(item).flags.remove(ItemFlags::SHOP_STOCK);
        }
    }
}

/// Step ladder: try the wanted direction, then veer 45, 90 and 135
/// degrees right and left of it in turn.  An actor boxed in on all
/// seven bearings rests instead.  (direction is volatile so it stays
/// addressable, matching the original code.)
/// C: `navall.c::try_actor_direction_fallbacks`.
// @c-function try_actor_direction_fallbacks
pub fn try_actor_direction_fallbacks(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
    direction: Direction,
) -> bool {
    let right = right_turn(direction);
    let left = left_turn(direction);
    let right_twice = right_turn(right);
    let left_twice = left_turn(left);
    let attempts = [
        direction,
        right,
        left,
        right_twice,
        left_twice,
        right_turn(right_twice),
        left_turn(left_twice),
    ];
    if !attempts
        .into_iter()
        .any(|candidate| services.object_attempt_step(game, actor, candidate))
    {
        update_actor_rest(pool, game, services, actor);
    }
    true
}

/// Compute the compass direction from one record's square to another's;
/// the result is discarded here.
/// C: `navall.c::apply_record_delta`.
// @c-function apply_record_delta
pub fn apply_record_delta(game: &GameState, from: Id<Actor>, to: Id<Actor>) -> Option<Direction> {
    let from = game.actors.get(from).position;
    let to = game.actors.get(to).position;
    direction_from_delta(
        i16::from(to.row).wrapping_sub(i16::from(from.row)),
        i16::from(to.column).wrapping_sub(i16::from(from.column)),
    )
}

/// Shopkeeper turn: while the hero is in sight and within four squares,
/// greet him once (attaching the kind-0x88 watch record) and mark him
/// (mode bit 2).  Once watched, search the hero's inventory and sixteen
/// equipment slots for unpaid stock (item flag bit 4): holding some
/// within six squares draws a warning; holding some farther away calls
/// the guards - every never-noticing townsfolk of variant 0x10 on the
/// live chain is roused and fixed on the hero, and the shop marks are
/// cleared.  A customer who left empty-handed just loses the watch.
/// C: `navall.c::shopkeeper_track_customer`.
// @c-function shopkeeper_track_customer
pub fn shopkeeper_track_customer(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    shopkeeper: Id<Actor>,
) -> bool {
    let pace = pace_after_effects(services, game, shopkeeper);
    wrapping_add_moves(game, shopkeeper, pace);
    let Some(hero) = game.hero else {
        return true;
    };
    let shop_position = game.actors.get(shopkeeper).position;
    let hero_position = game.actors.get(hero).position;
    let nearby = (i16::from(shop_position.row) - i16::from(hero_position.row)).abs()
        < SHOP_GREETING_DISTANCE_LIMIT
        && (i16::from(shop_position.column) - i16::from(hero_position.column)).abs()
            < SHOP_GREETING_DISTANCE_LIMIT;
    if nearby && actor_is_visible(services, game, shop_position, hero) {
        game.actors
            .get_mut(hero)
            .modes
            .insert(ActorModes::SHOP_RESTRICTED);
        if actor_effect(game, shopkeeper, EffectKindId::ShopkeeperWatch.id()).is_some() {
            return true;
        }
        prepend_actor_effect(
            pool,
            game,
            shopkeeper,
            EffectRecord {
                kind: EffectKindId::ShopkeeperWatch.id(),
                ..EffectRecord::default()
            },
        );
        services.write_message_line("Welcome to my Shoppe!");
        return true;
    }

    let Some(watch) = actor_effect(game, shopkeeper, EffectKindId::ShopkeeperWatch.id()) else {
        return true;
    };
    if inventory_contains_flag(game, hero, ItemFlags::SHOP_STOCK) {
        let warning_distance = (i16::from(shop_position.row) - i16::from(hero_position.row)).abs()
            < SHOP_WARNING_DISTANCE_LIMIT
            && (i16::from(shop_position.column) - i16::from(hero_position.column)).abs()
                < SHOP_WARNING_DISTANCE_LIMIT;
        if warning_distance {
            let description = describe_related_owner(pool, game, services, hero);
            services.write_message_line(&format!("Hey! {description}, you have not paid yet!"));
            services.write_message_line("one more step and I call the guards!!");
            return true;
        }

        game.actors
            .get_mut(hero)
            .modes
            .remove(ActorModes::SHOP_RESTRICTED);
        services.write_message_line("You thief!! Guards! Guards!!");
        game.actors
            .get_mut(shopkeeper)
            .modes
            .remove(ActorModes::NEVER_NOTICES);
        detach_actor_effect(pool, game, shopkeeper, watch);
        for actor in game.creature_ids() {
            let record = game.actors.get(actor);
            if record.kind_index == ActorSpeciesKind::Human as u8
                && record.variant.0 == HumanVariant::CityGuard as u8
            {
                let record = game.actors.get_mut(actor);
                record
                    .state_flags
                    .set_exclusive_mode(ActorStateFlags::HUNTING);
                record.quarry = Some(hero);
                record.modes.remove(ActorModes::NEVER_NOTICES);
            }
        }
        clear_node_marks(game, hero);
    } else {
        let beyond_warning = (i16::from(shop_position.row) - i16::from(hero_position.row)).abs()
            > SHOP_WARNING_DISTANCE_LIMIT
            || (i16::from(shop_position.column) - i16::from(hero_position.column)).abs()
                > SHOP_WARNING_DISTANCE_LIMIT;
        if beyond_warning {
            game.actors
                .get_mut(hero)
                .modes
                .remove(ActorModes::SHOP_RESTRICTED);
            detach_actor_effect(pool, game, shopkeeper, watch);
        }
    }
    true
}

/// Standing in a pool: the depth in thirds picks the tier - wet feet,
/// wet knees, wading (with a slip roll against `stats_base[1]`, tag
/// 0x41e, that costs extra time), or full immersion.  Immersion drains
/// hit points unless a kind-0x5d effect lets the actor breathe liquids,
/// and going below zero drowns it.  Observer messages are shown when
/// the hero has a straight path to the victim.
/// C: `navall.c::apply_pool_immersion`.
// @c-function apply_pool_immersion
pub fn apply_pool_immersion(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    if game.hero == Some(actor) {
        services.write_message_line("you are in a pool!");
        services.play_sound_effect(SoundEffect::HissTimed);
    }
    let depth = game.effects.get(source).magnitude;
    match depth / POOL_DEPTH_TIER_DIVISOR {
        0 => {
            if game.hero == Some(actor) {
                services.write_message_line("your feet get wet");
            }
        }
        1 => {
            if game.hero == Some(actor) {
                services.write_message_line("your knees get wet");
            }
        }
        2 => {
            if game.hero == Some(actor) {
                services.write_message_line("you wade through the pool");
            }
            let pace = pace_after_effects(services, game, actor) / POOL_WADING_PACE_DIVISOR
                + POOL_WADING_PACE_BASE;
            wrapping_add_moves(game, actor, pace);
            let agility = i16::from(
                game.actors.get(actor).stats.base_stats[ActorAttribute::Dexterity.index()],
            );
            if services.random_below(POOL_SLIP_ROLL_FACES)
                > total_actor_effect(services, game, actor, EffectTagId::Dexterity.id(), agility)
                    * POOL_SLIP_DEXTERITY_SCALE
            {
                if game.hero == Some(actor) {
                    services.write_message_line("your feet slip out from under you!");
                } else if let Some(hero) = game.hero {
                    let position = game.actors.get(actor).position;
                    if can_see_coordinate(services, game, hero, position) {
                        let description = describe_related_owner(pool, game, services, actor);
                        services.write_message_line(&format!(
                            "the {description} slips from sight in the pool"
                        ));
                    }
                }
            }
        }
        _ => {
            if game.hero == Some(actor) {
                services.write_message_line("you are completely immersed, you try to breathe!");
            } else if let Some(hero) = game.hero {
                let position = game.actors.get(actor).position;
                if can_see_coordinate(services, game, hero, position) {
                    let description = describe_related_owner(pool, game, services, actor);
                    services
                        .write_message_line(&format!("the {description} is completely immersed"));
                }
            }
            let pace = pace_after_effects(services, game, actor);
            wrapping_add_moves(game, actor, pace);
            if actor_effect(game, actor, EffectKindId::WaterBreathing.id()).is_none() {
                game.actors.get_mut(actor).stats.hit_points -=
                    depth / POOL_DEPTH_TIER_DIVISOR + POOL_IMMERSION_DAMAGE_BASE;
                if game.actors.get(actor).stats.hit_points < 0 {
                    if game.hero == Some(actor) {
                        services.write_message_line("you drown!");
                    } else if let Some(hero) = game.hero {
                        let position = game.actors.get(actor).position;
                        if can_see_coordinate(services, game, hero, position) {
                            let description = describe_related_owner(pool, game, services, actor);
                            services.write_message_line(&format!("the {description} drowns!"));
                        }
                    }
                    destroy_actor(pool, game, services, actor);
                    return true;
                }
            } else if game.hero == Some(actor) {
                services.write_message_line("fortunately you can breathe liquids!");
            }
        }
    }
    false
}

/// Resolve the acting thief's pickpocket attempt on the victim.  A roll
/// against the victim's perception (tag 0x41e) lets the victim feel the
/// tug (or announces the hero's own attempt).  A successful attack roll
/// moves the head of the victim's inventory into the thief's pack; a
/// monster thief then vanishes - detached from its square and replaced
/// elsewhere - with a message when the robbed hero can still reach it.
/// The thief pays a full action either way.
/// C: `navall.c::resolve_actor_theft`.
// @c-function resolve_actor_theft
pub fn resolve_actor_theft(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    victim: Id<Actor>,
) -> bool {
    let Some(thief) = game.focus_actor else {
        return true;
    };
    let agility =
        i16::from(game.actors.get(victim).stats.base_stats[ActorAttribute::Dexterity.index()]);
    if services.random_below(THEFT_ROLL_FACES)
        < total_actor_effect(services, game, victim, EffectTagId::Dexterity.id(), agility)
    {
        if game.hero == Some(victim) {
            services.write_message_line("you feel a tug on your pack!");
        } else if game.hero == Some(thief) {
            services.write_message_line("you attempt to steal!");
        }
    }
    if PoolGameServices::resolve_actor_attack(services, game, thief, victim) {
        if let Some(item) = game.actors.get(victim).inventory {
            unlink_inventory_item(game, victim, item);
            prepend_inventory_item(game, thief, item);
            if game.hero == Some(thief) {
                let name = format_item_display_name(game, services, item);
                services.write_message_line(&format!("you steal a{name}"));
            }
            let thief_position = game.actors.get(thief).position;
            if game.hero == Some(victim)
                && can_see_coordinate(services, game, victim, thief_position)
            {
                services.play_sound_effect(SoundEffect::PairsDescending);
                let description = describe_related_owner(pool, game, services, thief);
                services.write_message_line(&format!("the {description} disappears!!!"));
            }
            if game.hero != Some(thief) {
                detach_actor_from_cell(game, services, thief);
                place_cell_payload(game, services, None, thief);
            }
        }
    }
    let pace = pace_after_effects(services, game, thief);
    wrapping_add_moves(game, thief, pace);
    true
}

/// The acting creature's noise reaches this actor.  Only masterless
/// acting creatures carry, 9 times in 20, and a silencing-field
/// field on the actor's square silences it.  The hero hears a bellow
/// when he is the one it happens to; a sleeping actor (state bit 2)
/// wakes, with "wakes up!!" if the hero can see it.  An awake actor
/// that notices things (mode bit 1 clear) and is not already involved
/// picks up the acting creature's quarry - or fixes on the hero when
/// the hero made the noise.  The acting creature banks a third of its
/// action cost for the disturbance.
/// C: `navall.c::wake_on_noise`.
// @c-function wake_on_noise
pub fn wake_on_noise(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
) -> bool {
    let Some(source) = game.focus_actor else {
        return false;
    };
    if game.actors.get(source).leader.is_some()
        || services.random_below(NOISE_ROLL_FACES) < NOISE_IGNORED_BELOW
    {
        return false;
    }
    let actor_position = game.actors.get(actor).position;
    if game
        .effects
        .find_by_kind(
            game.map.cell(actor_position).effects,
            EffectKindId::SilencingField.id(),
        )
        .is_some()
    {
        return false;
    }
    if game.hero == Some(actor) && game.hero != Some(source) {
        services.play_sound_effect(SoundEffect::SweepsThree);
        let description = describe_related_owner(pool, game, services, source);
        services.write_message_line(&format!("you hear a {description} bellow!"));
    }
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::ASLEEP)
    {
        game.actors
            .get_mut(actor)
            .state_flags
            .set_exclusive_mode(ActorStateFlags::HUNTING);
        if let Some(hero) = game.hero {
            let hero_position = game.actors.get(hero).position;
            if actor_is_visible(services, game, hero_position, actor) {
                let description = describe_related_owner(pool, game, services, actor);
                services.write_message_line(&format!("the {description} wakes up!!"));
            }
        }
        if game.hero == Some(source) {
            return true;
        }
    }
    let source_quarry = game.actors.get(source).quarry;
    if !game
        .actors
        .get(actor)
        .modes
        .contains(ActorModes::NEVER_NOTICES)
        && game.hero != Some(actor)
        && game.actors.get(actor).leader != game.hero
        && source_quarry != Some(actor)
    {
        if game.hero != Some(source) {
            game.actors.get_mut(actor).quarry = source_quarry;
        } else {
            game.actors.get_mut(actor).quarry = game.hero;
            return true;
        }
    }
    if game.hero != Some(source) {
        let pace =
            pace_after_effects(services, game, source) / NOISE_PACE_DIVISOR + NOISE_PACE_BASE;
        wrapping_add_moves(game, source, pace);
    }
    true
}

/// Monster 'wear' command: refused without an equipment block or while
/// flying (mode 0x10); otherwise the chosen item goes to
/// wear_selected_item.
/// C: `navall.c::action_w_for_actor`.
// @c-function action_w_for_actor
pub fn action_w_for_actor(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.actors.get(actor).equipment.is_none() {
        services.write_message_line("the monster is unable to wear things");
        return false;
    }
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        services.write_message_line("the monster is flying and cannot wear things");
        return false;
    }
    let Some(selected) = services.choose_inventory_item(game, actor, true) else {
        services.write_message_line("nothing chosen");
        return false;
    };
    wear_selected_item(pool, game, services, actor, selected)
}

/// Monster 'take off' command: same guards, then the worn-item menu
/// picks what takeoff_selected_item removes.
/// C: `navall.c::action_t_for_actor`.
// @c-function action_t_for_actor
pub fn action_t_for_actor(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.actors.get(actor).equipment.is_none() {
        services.write_message_line("the monster is unable to wear things");
        return false;
    }
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        services.write_message_line("the monster is flying and cannot takeoff things");
        return false;
    }
    let Some(selected) = services.choose_worn_item(game, actor) else {
        services.write_message_line("not wearing anything");
        return false;
    };
    takeoff_selected_item(pool, game, services, actor, selected)
}

/// Free the item from wherever it is held.  Pack items just unlink; an
/// item in hand slot 0 or 1 may veto (kind 0x3eb) - a veto still costs
/// the turn.  Returns non-zero when the caller must stop.
/// C: `navall.c::detach_selected_item`.
// @c-function detach_selected_item
pub fn detach_selected_item(
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
    selected: Id<Item>,
) -> bool {
    let (right, left) = game
        .actors
        .get(actor)
        .equipment
        .as_ref()
        .map(|slots| (slots.right_hand(), slots.left_hand()))
        .unwrap_or((None, None));
    if right != Some(selected) && left != Some(selected) {
        unlink_inventory_item(game, actor, selected);
        return false;
    }
    if right == Some(selected) {
        if services.run_item_tag_until_handled(game, selected, EffectTagId::FastenedItem.id()) {
            let pace = pace_after_effects(services, game, actor);
            wrapping_add_moves(game, actor, pace);
            return true;
        }
        game.actors
            .get_mut(actor)
            .equipment
            .as_mut()
            .expect("held item requires equipment")
            .set_right_hand(None);
    }
    if left != Some(selected) {
        return false;
    }
    if services.run_item_tag_until_handled(game, selected, EffectTagId::FastenedItem.id()) {
        let pace = pace_after_effects(services, game, actor);
        wrapping_add_moves(game, actor, pace);
        return true;
    }
    game.actors
        .get_mut(actor)
        .equipment
        .as_mut()
        .expect("held item requires equipment")
        .set_left_hand(None);
    false
}

/// Put the item on.  Fastenable items (descriptor flag 0x4000) chain
/// onto the end of a chosen hand slot's item (item flag bit 1 links the
/// chain); ordinary items take a free slot, and one whose category bit
/// 0x100 claims slot 1 first sends the current occupant back to the
/// pack.  Kind 0x3eb lets a held item veto its removal; kind 0x3e9
/// fires the worn item's on-wear effects.
/// C: `navall.c::wear_selected_item`.
// @c-function wear_selected_item
pub fn wear_selected_item(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
    selected: Id<Item>,
) -> bool {
    let item = game.items.get(selected);
    let descriptor = game.item_catalog.kind(item.item_class, item.kind).variants
        [usize::from(item.variant)]
    .clone();
    if descriptor
        .flags
        .contains(ItemDescriptorFlags::FASTENS_OR_LISTS_WHEN_CONTAINED)
    {
        let Some(slot) = services.choose_pin_anchor_slot(game, actor) else {
            services.write_message_line("there is nothing to fasten it to!");
            return false;
        };
        if detach_selected_item(game, services, actor, selected) {
            return true;
        }
        let mut tail = game
            .actors
            .get(actor)
            .equipment
            .as_ref()
            .and_then(|equipment| equipment.items[slot])
            .expect("chosen fastening slot must have an anchor");
        while let Some(next) = game.items.get(tail).next {
            tail = next;
        }
        game.items.get_mut(tail).next = Some(selected);
        game.items.get_mut(tail).flags.insert(ItemFlags::CHAINED);
        game.items.get_mut(selected).previous = Some(tail);
    } else {
        let Some(slot) = services.find_free_equipment_slot(game, actor, selected) else {
            services.write_message_line("no place to put it");
            return false;
        };
        if detach_selected_item(game, services, actor, selected) {
            return true;
        }
        if descriptor.categories.contains(ItemCategoryFlags::SHIELD) {
            let left = game
                .actors
                .get(actor)
                .equipment
                .as_ref()
                .and_then(|equipment| equipment.left_hand());
            if let Some(left) = left {
                if services.run_item_tag_until_handled(game, left, EffectTagId::FastenedItem.id()) {
                    let pace = pace_after_effects(services, game, actor);
                    wrapping_add_moves(game, actor, pace);
                    return true;
                }
                prepend_inventory_item(game, actor, left);
                let actor_name = describe_related_owner(pool, game, services, actor);
                let item_name = format_item_display_name(game, services, left);
                services.write_message_line(&format!(
                    "the {actor_name} puts the{item_name}in it's pack"
                ));
                let both_hands = game
                    .actors
                    .get(actor)
                    .equipment
                    .as_ref()
                    .is_some_and(|equipment| equipment.right_hand() == Some(left));
                if both_hands {
                    game.actors
                        .get_mut(actor)
                        .equipment
                        .as_mut()
                        .expect("wearing requires equipment")
                        .set_right_hand(None);
                }
            }
            game.actors
                .get_mut(actor)
                .equipment
                .as_mut()
                .expect("wearing requires equipment")
                .set_left_hand(Some(selected));
        }
        game.actors
            .get_mut(actor)
            .equipment
            .as_mut()
            .expect("wearing requires equipment")
            .items[slot] = Some(selected);
    }
    let actor_name = describe_related_owner(pool, game, services, actor);
    let item_name = format_item_display_name(game, services, selected);
    services.write_message_line(&format!("the {actor_name} puts on the{item_name}"));
    services.play_sound_effect(SoundEffect::BurstDescending);
    services.walk_mutating_item_effects(game, selected, EffectTagId::OnWear.id());
    let pace = pace_after_effects(services, game, actor);
    wrapping_add_moves(game, actor, pace);
    true
}

/// Take the item off.  Ordinary items stamp their fastened chain with
/// the actor's square and may be vetoed by kind 0x3ea (on-take-off);
/// fastened items (descriptor flag 0x4000) instead unlink from their
/// chain, clearing the link bits.  Either way the item returns to the
/// pack with a message.
/// C: `navall.c::takeoff_selected_item`.
// @c-function takeoff_selected_item
pub fn takeoff_selected_item(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
    selected: Id<Item>,
) -> bool {
    let item = game.items.get(selected);
    let descriptor = game.item_catalog.kind(item.item_class, item.kind).variants
        [usize::from(item.variant)]
    .clone();
    let position = game.actors.get(actor).position;
    let mut cursor = Some(selected);
    while let Some(item) = cursor {
        game.items.get_mut(item).row = position.row;
        game.items.get_mut(item).column = position.column;
        cursor = if !descriptor
            .flags
            .contains(ItemDescriptorFlags::FASTENS_OR_LISTS_WHEN_CONTAINED)
            && game.items.get(item).flags.contains(ItemFlags::CHAINED)
        {
            game.items.get(item).next
        } else {
            None
        };
    }
    if !descriptor
        .flags
        .contains(ItemDescriptorFlags::FASTENS_OR_LISTS_WHEN_CONTAINED)
        && services.run_item_tag_until_handled(game, selected, EffectTagId::OnTakeOff.id())
    {
        let pace = pace_after_effects(services, game, actor);
        wrapping_add_moves(game, actor, pace);
        return true;
    }
    if descriptor
        .flags
        .contains(ItemDescriptorFlags::FASTENS_OR_LISTS_WHEN_CONTAINED)
    {
        if services.item_effects_handle(
            game,
            selected,
            EffectTagId::OnTakeOff.id(),
            NavigationEffectTarget::Item(selected),
        ) {
            let pace = pace_after_effects(services, game, actor);
            wrapping_add_moves(game, actor, pace);
            return true;
        }
        let previous = game
            .items
            .get(selected)
            .previous
            .expect("fastened item must have an anchor");
        let next = game.items.get(selected).next;
        if !game.items.get(selected).flags.contains(ItemFlags::CHAINED) {
            game.items
                .get_mut(previous)
                .flags
                .remove(ItemFlags::CHAINED);
        }
        game.items
            .get_mut(selected)
            .flags
            .remove(ItemFlags::CHAINED);
        game.items.get_mut(previous).next = next;
        if let Some(next) = next {
            game.items.get_mut(next).previous = Some(previous);
        }
        game.items.get_mut(selected).next = None;
        game.items.get_mut(selected).previous = None;
    } else {
        for slot in &mut game
            .actors
            .get_mut(actor)
            .equipment
            .as_mut()
            .expect("taking off requires equipment")
            .items
        {
            if *slot == Some(selected) {
                *slot = None;
            }
        }
    }
    prepend_inventory_item(game, actor, selected);
    let actor_name = describe_related_owner(pool, game, services, actor);
    let item_name = format_item_display_name(game, services, selected);
    services.write_message_line(&format!("the {actor_name} takes off the{item_name}"));
    services.play_sound_effect(SoundEffect::BurstDescending);
    let pace = pace_after_effects(services, game, actor);
    wrapping_add_moves(game, actor, pace);
    true
}

/// Blink the square of the creature's quarry on the map, unless the
/// quarry is gone (state 0x80) or nothing has been fixed on.
/// C: `navall.c::blink_visible_target`.
// @c-function blink_visible_target
pub fn blink_visible_target(
    game: &GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
) {
    if let Some(target) = game.actors.get(actor).quarry {
        let target = game.actors.get(target);
        if !target.state_flags.contains(ActorStateFlags::GONE) {
            services.blink_map_position(game, target.glyph, target.position);
        }
    }
}

/// Set the flying mode bit (0x10) unless already up; announced when the
/// hero can see the acting creature.  Costs one banked move.
/// C: `navall.c::start_flying`.
// @c-function start_flying
pub fn start_flying(
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        return false;
    }
    game.actors.get_mut(actor).modes.insert(ActorModes::FLYING);
    if let (Some(hero), Some(focus)) = (game.hero, game.focus_actor) {
        let hero_position = game.actors.get(hero).position;
        if actor_is_visible(services, game, hero_position, focus) {
            services.write_message_line("it takes off flying!");
        }
    }
    wrapping_add_moves(game, actor, 1);
    true
}

/// A flyer lands 4 times in 20 per tick, announced the same way.
/// C: `navall.c::possibly_land`.
// @c-function possibly_land
pub fn possibly_land(
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
) -> bool {
    if !game.actors.get(actor).modes.contains(ActorModes::FLYING)
        || services.random_below(FLYING_CHECK_FACES) < FLYING_REMAINS_UNDER
    {
        return false;
    }
    game.actors.get_mut(actor).modes.remove(ActorModes::FLYING);
    if let (Some(hero), Some(focus)) = (game.hero, game.focus_actor) {
        let hero_position = game.actors.get(hero).position;
        if actor_is_visible(services, game, hero_position, focus) {
            services.write_message_line("it lands!");
        }
    }
    wrapping_add_moves(game, actor, 1);
    true
}

fn parley_spell_list(
    game: &GameState,
    teacher: Id<Actor>,
    student: Id<Actor>,
) -> Option<&[ActionDefinitionId]> {
    fn traditions(variant: u8) -> SpellTraditions {
        match CharacterClass::from_index(variant) {
            Some(
                CharacterClass::Monk
                | CharacterClass::Priest
                | CharacterClass::Druid
                | CharacterClass::Paladin,
            ) => SpellTraditions::DIVINE,
            Some(
                CharacterClass::Mage
                | CharacterClass::Ranger
                | CharacterClass::Illusionist
                | CharacterClass::Necromancer
                | CharacterClass::Alchemist
                | CharacterClass::Samurai,
            ) => SpellTraditions::ARCANE,
            Some(CharacterClass::Bishop) => SpellTraditions::DIVINE.union(SpellTraditions::ARCANE),
            // The recovered teaching rule explicitly grants divine access to
            // variants 22 and 23 even though neither is a playable class.
            None if matches!(variant, 22 | 23) => SpellTraditions::DIVINE,
            _ => SpellTraditions::NONE,
        }
    }

    let teacher_traditions = traditions(game.actors.get(teacher).variant.0);
    let student_traditions = traditions(game.actors.get(student).variant.0);
    let shared = SpellTraditions(teacher_traditions.bits() & student_traditions.bits());
    if shared.contains(SpellTraditions::DIVINE) {
        Some(game.type_catalog.divine_spells)
    } else if shared.contains(SpellTraditions::ARCANE) {
        Some(game.type_catalog.arcane_spells)
    } else {
        None
    }
}

fn find_spellbook_variant(
    game: &GameState,
    mut cursor: Option<Id<Item>>,
    variant: u8,
) -> Option<Id<Item>> {
    while let Some(item) = cursor {
        let record = game.items.get(item);
        if record.variant == variant
            && game
                .item_catalog
                .kind(record.item_class, record.kind)
                .capabilities
                .contains(ItemKindCapabilities::SPELLBOOK)
        {
            return Some(item);
        }
        cursor = record.next;
    }
    None
}

fn schedule_follower_expiration(
    game: &mut GameState,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
    delay: GameInt,
) {
    let event = game.event_records.insert(EventRecord {
        due_tick: game.game_clock.wrapping_add(delay),
        repeat_period: 0,
        callback: EventCallback::EffectHandler(DefinitionHandler::ReleaseBoundActor.id()),
        held_actor: Some(actor),
        held_effect: Some(effect),
        ..EventRecord::default()
    });
    game.event_queue.insert(0, event);
}

/// A gift to a townsfolk spell-caster of at least the student's level
/// may teach a spell.  Both professions (the variant byte) must sit in
/// the same list, divine or arcane; the candidates are the listed
/// spells below level/3+1 of the teacher, one picked at random.  The
/// student must carry the spellbook and the page matching the spell's
/// level, and must not already know it (kind = spell | 0x8000 on the
/// page).  On success the spell record is added to the page with the
/// master-table strength and handler words, and the teacher announces
/// the gift and disappears.
/// C: `navall.c::parley_spell_endowment`.
// @c-function parley_spell_endowment
pub fn parley_spell_endowment(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    teacher: Id<Actor>,
    student: Id<Actor>,
    level_difference: GameInt,
) -> bool {
    if level_difference < 0 || game.actors.get(teacher).kind_index != ActorSpeciesKind::Human as u8
    {
        return false;
    }
    let Some(spell_list) = parley_spell_list(game, teacher, student) else {
        return false;
    };
    let maximum_level = game.actors.get(teacher).level / PARLEY_TEACHER_LEVEL_DIVISOR + 1;
    let eligible: Vec<ActionDefinitionId> = spell_list
        .iter()
        .copied()
        .take_while(|spell| {
            game.type_catalog
                .action(*spell)
                .is_some_and(|definition| definition.spell_level < maximum_level)
        })
        .collect();
    if eligible.is_empty() {
        return false;
    }
    let chosen = eligible[(services.random_below(eligible.len() as i16) - 1) as usize];
    let spell = game
        .type_catalog
        .action(chosen)
        .expect("spell lists contain valid action identities")
        .clone();

    let Some(book) = find_spellbook_variant(game, game.actors.get(student).inventory, 0) else {
        services.write_message_line("you have no spellbook, too bad!");
        return false;
    };
    let mut page = find_spellbook_variant(game, game.items.get(book).next, 3);
    let mut page_level = PARLEY_FIRST_SPELL_LEVEL;
    while page.is_some() && page_level != spell.spell_level {
        page = page.and_then(|current| game.items.get(current).next);
        page_level += 1;
    }
    let Some(page) = page.filter(|_| page_level <= PARLEY_MAXIMUM_SPELL_LEVEL) else {
        services.write_message_line("cannot find page");
        return false;
    };
    let spell_kind = action_record_kind(chosen as ActionDefinitionId);
    if game
        .effects
        .find_by_kind(game.items.get(page).effects, spell_kind)
        .is_some()
    {
        services.write_message_line("Sorry, you already have this spell");
        return false;
    }
    services.write_message_line("he states, I endow you with a new spell!");
    services.write_message_line(&format!("I give you {}", spell.name));
    attach_item_effect(
        game,
        page,
        spell_kind,
        spell.strength as i16,
        i16::from(spell.spell_level),
        EffectTagId::TaughtSpell.id(),
        spell.handler,
    );
    services.play_sound_effect(SoundEffect::PairsDescending);
    services.write_message_line("he disappears");
    remove_parley_actor(pool, game, services, teacher);
    true
}

fn root_inventory_items(game: &GameState, actor: Id<Actor>) -> Vec<Id<Item>> {
    let mut roots = Vec::new();
    let mut cursor = game.actors.get(actor).inventory;
    while let Some(item) = cursor {
        roots.push(item);
        let mut tail = item;
        while game.items.get(tail).flags.contains(ItemFlags::CHAINED) {
            let Some(next) = game.items.get(tail).next else {
                break;
            };
            tail = next;
        }
        cursor = game.items.get(tail).next;
    }
    roots
}

fn remove_item_from_actor(game: &mut GameState, actor: Id<Actor>, item: Id<Item>) {
    let (right, left) = game
        .actors
        .get(actor)
        .equipment
        .as_ref()
        .map(|slots| (slots.right_hand(), slots.left_hand()))
        .unwrap_or((None, None));
    if right != Some(item) && left != Some(item) {
        unlink_inventory_item(game, actor, item);
        let position = game.actors.get(actor).position;
        game.items.get_mut(item).row = position.row;
        game.items.get_mut(item).column = position.column;
        return;
    }
    if right == Some(item) {
        let equipment = game
            .actors
            .get_mut(actor)
            .equipment
            .as_mut()
            .expect("held item requires equipment");
        equipment.set_right_hand(None);
        if left == Some(item) {
            equipment.set_left_hand(None);
        }
    } else if left == Some(item) {
        game.actors
            .get_mut(actor)
            .equipment
            .as_mut()
            .expect("held item requires equipment")
            .set_left_hand(None);
    }
}

fn item_variant(game: &GameState, item: Id<Item>) -> crate::model::ItemVariant {
    let item = game.items.get(item);
    game.item_catalog.kind(item.item_class, item.kind).variants[usize::from(item.variant)].clone()
}

fn item_quantity(game: &GameState, item: Id<Item>) -> Option<GameInt> {
    game.effects
        .find_by_kind(game.items.get(item).effects, EffectKindId::Quantity.id())
        .map(|effect| game.effects.get(effect).magnitude)
}

fn effect_chain_has_master_variant(game: &GameState, item: Id<Item>) -> bool {
    let mut cursor = game.items.get(item).effects;
    while let Some(effect) = cursor {
        let record = game.effects.get(effect);
        if action_definition_from_record_kind(record.kind).is_some() {
            return true;
        }
        cursor = record.next;
    }
    false
}

fn buy_price(game: &GameState, item: Id<Item>) -> GameInt {
    let record = game.items.get(item);
    let descriptor = item_variant(game, item);
    if !record.flags.contains(ItemFlags::IDENTIFIED) {
        return descriptor.base_value;
    }
    if descriptor.base_value == 0 {
        return 0;
    }
    let mut value = descriptor.base_value * record.level;
    let mut cursor = record.effects;
    while let Some(effect) = cursor {
        let effect = game.effects.get(effect);
        if action_definition_from_record_kind(effect.kind).is_some() {
            value += (effect.magnitude / PARLEY_ENCHANTMENT_PRICE_DIVISOR) * value;
        }
        cursor = effect.next;
    }
    value
}

fn sell_price_basis(game: &GameState, actor: Id<Actor>, item: Id<Item>) -> GameInt {
    let record = game.items.get(item);
    let descriptor = item_variant(game, item);
    let known = i16::from(game.actors.get(actor).level) - PARLEY_UNKNOWN_ITEM_LEVEL_MARGIN
        > record.level
        || record.flags.contains(ItemFlags::IDENTIFIED);
    if known {
        if descriptor.base_value == 0 {
            return 0;
        }
        let mut value = descriptor.base_value + record.level * PARLEY_GIFT_LEVEL_VALUE;
        if let Some(quantity) = item_quantity(game, item) {
            value *= quantity;
        }
        if effect_chain_has_master_variant(game, item) {
            value *= PARLEY_SELL_PRICE_DIVISOR;
        }
        value
    } else {
        let mut value = descriptor.base_value;
        if let Some(quantity) = item_quantity(game, item) {
            value *= quantity;
        }
        value
    }
}

fn follower_duration(level_difference: GameInt) -> GameInt {
    if level_difference < PARLEY_MUCH_WEAKER_LEVEL_LIMIT {
        PARLEY_MUCH_WEAKER_DURATION
    } else if level_difference < PARLEY_WEAKER_LEVEL_LIMIT {
        PARLEY_WEAKER_DURATION
    } else if level_difference < PARLEY_STRONGER_LEVEL_LIMIT {
        PARLEY_PEER_DURATION
    } else if level_difference < PARLEY_MUCH_STRONGER_LEVEL_LIMIT {
        PARLEY_STRONGER_DURATION
    } else {
        PARLEY_MUCH_STRONGER_DURATION
    }
}

fn parley_mood(disposition: GameInt) -> &'static str {
    const MOODS: [&str; 11] = [
        "prepared to attack",
        "angry",
        "peeved",
        "unhappy",
        "irritated",
        "noncommittal",
        "more pleased",
        "optimistic",
        "friendlier",
        "cooperative",
        "beneficiant",
    ];
    MOODS[disposition as usize]
}

fn first_unhandled_credit(game: &GameState, actor: Id<Actor>) -> Option<Id<EffectRecord>> {
    let mut cursor = game.actors.get(actor).effects;
    while let Some(effect) = game
        .effects
        .find_by_kind(cursor, EffectKindId::ShopCredit.id())
    {
        if game.effects.get(effect).handler == DefinitionHandler::NoOperation.id() {
            return Some(effect);
        }
        cursor = game.effects.get(effect).next;
    }
    None
}

/// The 'h' (parley) command.  Picks an adjacent monster and checks it
/// will talk: not self, within one square, temperaments compatible (a
/// rank-8 target attacks instead), no kind-0x98 muffling field on the
/// actor's square, and effective intelligence (tag 0x41b) at least 10.
/// The target's kind-0x6d temper record carries its disposition (0..10
/// into the mood table); below 2 the parley breaks off, at 0 the
/// monster attacks.  The menu then loops: (a)ttack, (g)ive, (w)heedle,
/// (r)ipoff, (i)nformation, plus (b)uy / (s)ell / (c)redit when the
/// target is a shopkeeper (townsfolk variant 0x11) trading against its
/// kind-0x84 credit record; disposition drifts with each choice.  A
/// generous enough gift can recruit the monster: the kind-0x58/0x59
/// follower records are attached and a kind-0x93 expiry event is
/// scheduled, running longer the stronger the recruit compared to the
/// giver.  Returns 1 when the attempt consumed the turn.
/// C: `navall.c::parley_with_monster`.
// @c-function parley_with_monster
pub fn parley_with_monster(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl NavigationGameServices,
    actor: Id<Actor>,
) -> bool {
    const STANDARD_ACTIONS: [&str; 5] = [
        "a - sneak attack",
        "g - give item or coins",
        "w - wheedle spare change",
        "r - attempt to ripoff",
        "i - ask for information",
    ];
    const SHOP_ACTIONS: [&str; 8] = [
        "a - sneak attack",
        "g - give item or coins",
        "w - wheedle spare change",
        "r - attempt to ripoff",
        "i - ask for information",
        "b - buy",
        "s - sell",
        "c - credit check",
    ];

    services.write_message_line("select monster to parley");
    let Some(target_position) = ActorGameServices::pick_map_target(services, game, actor) else {
        return false;
    };
    let Some(target) = game.map.cell(target_position).actor else {
        services.write_message_line("no monster here");
        return false;
    };
    if target == actor {
        services.write_message_line("you cannot parley yourself!");
        return false;
    }
    let actor_position = game.actors.get(actor).position;
    if i16::from(game.actors.get(target).position.row) - i16::from(actor_position.row)
        > PARLEY_MAXIMUM_DISTANCE
        || i16::from(game.actors.get(target).position.column) - i16::from(actor_position.column)
            > PARLEY_MAXIMUM_DISTANCE
    {
        services.write_message_line("monster too far away to parley");
        return false;
    }
    let Some(hero) = game.hero else {
        return false;
    };
    let actor_temperament = game.actors.get(actor).disposition.temperament();
    let hero_temperament = game.actors.get(hero).disposition.temperament();
    let target_temperament = game.actors.get(target).disposition.temperament();
    if (actor_temperament == ActorTemperament::LawfulGood as u8
        && hero_temperament > PARLEY_HERO_HIGH_LIMIT)
        || (actor_temperament == ActorTemperament::LawfulEvil as u8
            && hero_temperament < PARLEY_HERO_LOW_LIMIT)
        || target_temperament == ActorTemperament::ChaoticEvil as u8
    {
        services.write_message_line("the monster sneers at you and attacks!");
        return false;
    }
    if game
        .effects
        .find_by_kind(
            game.map.cell(actor_position).effects,
            EffectKindId::SilencingField.id(),
        )
        .is_some()
    {
        services.write_message_line("he does not seem to hear you!");
        return false;
    }

    let shopkeeper = game.actors.get(target).kind_index == ActorSpeciesKind::Human as u8
        && game.actors.get(target).variant.0 == HumanVariant::Shopkeeper as u8;
    let disposition_effect = actor_effect(game, target, EffectKindId::ParleyTemperament.id());
    let mut disposition = disposition_effect
        .map(|effect| game.effects.get(effect).magnitude)
        .unwrap_or(PARLEY_DISPOSITION_NEUTRAL);
    if disposition < PARLEY_DISPOSITION_BREAKS_OFF {
        services.write_message_line("this is an angry monster!");
        if disposition == PARLEY_DISPOSITION_HOSTILE {
            game.actors.get_mut(target).quarry = Some(actor);
        }
        let pace = pace_after_effects(services, game, actor);
        wrapping_add_moves(game, actor, pace);
        if let Some(effect) = disposition_effect {
            game.effects.get_mut(effect).magnitude = disposition;
        } else {
            prepend_actor_effect(
                pool,
                game,
                target,
                EffectRecord {
                    kind: EffectKindId::ParleyTemperament.id(),
                    magnitude: disposition,
                    ..EffectRecord::default()
                },
            );
        }
        return true;
    }
    let intelligence =
        i16::from(game.actors.get(target).stats.base_stats[ActorAttribute::Intelligence.index()]);
    if total_actor_effect(
        services,
        game,
        target,
        EffectTagId::Intelligence.id(),
        intelligence,
    ) < PARLEY_MINIMUM_INTELLIGENCE
    {
        services.write_message_line("monster too dumb to parley");
        let pace = pace_after_effects(services, game, actor);
        wrapping_add_moves(game, actor, pace);
        return true;
    }
    services.write_message_line("monster will parley!");
    services.enter_parley_screen();
    let mut rumor_already_given = false;
    let mut accumulated_gift_value: GameInt = 0;

    loop {
        let actions: &[&str] = if shopkeeper {
            &SHOP_ACTIONS
        } else {
            &STANDARD_ACTIONS
        };
        services.draw_parley_menu("PARLEY MONSTER", actions);
        services.play_sound_effect(SoundEffect::SweepsThree);
        if shopkeeper {
            services.write_message_line("ain't I cute?");
        }
        let mood = parley_mood(disposition);
        if disposition < PARLEY_DISPOSITION_BREAKS_OFF {
            let mut message = format!("Monster is {mood}. The monster breaks off parley");
            if disposition < PARLEY_DISPOSITION_FREE_ATTACK {
                game.actors
                    .get_mut(target)
                    .modes
                    .remove(ActorModes::NEVER_NOTICES);
                game.actors
                    .get_mut(target)
                    .state_flags
                    .set_exclusive_mode(ActorStateFlags::HUNTING);
                game.actors.get_mut(target).quarry = Some(actor);
                message.push_str(" and attacks");
            }
            if disposition_effect.is_none() {
                prepend_actor_effect(
                    pool,
                    game,
                    target,
                    EffectRecord {
                        kind: EffectKindId::ParleyTemperament.id(),
                        magnitude: disposition,
                        ..EffectRecord::default()
                    },
                );
            }
            services.write_message_line(&message);
            services.write_message_line("hit any key to continue!");
            services.read_key_code();
            services.restore_game_screen();
            let pace = pace_after_effects(services, game, actor);
            wrapping_add_moves(game, actor, pace);
            return true;
        }
        services.write_message_line(&format!("Monster is {mood}. Select action or <esc> parley"));

        match services.read_key_code() as u8 {
            key if key == GameKey::Escape.code() as u8 => {
                services.restore_game_screen();
                let pace = pace_after_effects(services, game, actor);
                wrapping_add_moves(game, actor, pace);
                if let Some(credit) = actor_effect(game, target, EffectKindId::ShopCredit.id()) {
                    let amount = game.effects.get(credit).magnitude;
                    services.give_parley_change(game, actor, amount);
                    services.write_message_line("here's your change!");
                    detach_actor_effect(pool, game, target, credit);
                }
                return true;
            }
            b'i' => {
                if services.random_below(PARLEY_INFORMATION_ROLL_FACES)
                    < PARLEY_INFORMATION_ROLL_UNDER
                    && !rumor_already_given
                {
                    let rumor = services.show_random_rumor();
                    services.write_message_line(rumor);
                    rumor_already_given = true;
                } else {
                    services.write_message_line("it snarls, hummph..I've told you too much");
                }
            }
            b'a' => {
                let agility =
                    game.actors.get(target).stats.base_stats[ActorAttribute::Dexterity.index()];
                if agility > PARLEY_ATTACK_STAT_LIMIT
                    || services.random_below(THEFT_ROLL_FACES)
                        < i16::from(agility) * PARLEY_ATTACK_STAT_MULTIPLIER
                {
                    services.write_message_line("the attack fails! The monster is angry!");
                    disposition = PARLEY_DISPOSITION_HOSTILE;
                    if let Some(effect) = disposition_effect {
                        game.effects.get_mut(effect).magnitude = disposition;
                    } else {
                        prepend_actor_effect(
                            pool,
                            game,
                            target,
                            EffectRecord {
                                kind: EffectKindId::ParleyTemperament.id(),
                                magnitude: disposition,
                                ..EffectRecord::default()
                            },
                        );
                    }
                    game.actors.get_mut(target).quarry = Some(actor);
                    let pace = pace_after_effects(services, game, actor);
                    wrapping_add_moves(game, actor, pace);
                    services.restore_game_screen();
                    return true;
                }
                services.write_message_line("you get a free attack");
                let target_pace = pace_after_effects(services, game, target);
                wrapping_add_moves(game, target, target_pace);
                disposition = PARLEY_DISPOSITION_FREE_ATTACK;
                if let Some(effect) = disposition_effect {
                    game.effects.get_mut(effect).magnitude = disposition;
                } else {
                    prepend_actor_effect(
                        pool,
                        game,
                        target,
                        EffectRecord {
                            kind: EffectKindId::ParleyTemperament.id(),
                            magnitude: disposition,
                            ..EffectRecord::default()
                        },
                    );
                }
                services.restore_game_screen();
                return false;
            }
            b'r' => {
                services.write_message_line("you attempt to steal");
                let agility = i16::from(
                    game.actors.get(actor).stats.base_stats[ActorAttribute::Dexterity.index()],
                );
                if services.random_below(THEFT_ROLL_FACES)
                    < total_actor_effect(
                        services,
                        game,
                        actor,
                        EffectTagId::Dexterity.id(),
                        agility,
                    ) * PARLEY_RIPOFF_STAT_MULTIPLIER
                {
                    let roots = root_inventory_items(game, target);
                    if !roots.is_empty() {
                        let choice = services.random_below(roots.len() as i16) as usize;
                        let selected = roots[roots.len() - choice];
                        unlink_inventory_item(game, target, selected);
                        game.items.get_mut(selected).row = actor_position.row;
                        game.items.get_mut(selected).column = actor_position.column;
                        prepend_inventory_item(game, actor, selected);
                        services.write_message_line("you steal something!");
                        if services.random_below(PARLEY_INFORMATION_ROLL_FACES)
                            < PARLEY_STEAL_UNNOTICED_AT
                        {
                            disposition -= 1;
                            disposition = disposition.max(PARLEY_DISPOSITION_HOSTILE);
                        }
                        continue;
                    }
                    services.write_message_line("monster has nothing to steal");
                    if services.random_below(PARLEY_INFORMATION_ROLL_FACES)
                        < PARLEY_CAUGHT_ROLL_UNDER
                    {
                        services.write_message_line("but it caught you in the attempt");
                        disposition = PARLEY_DISPOSITION_HOSTILE;
                        if let Some(effect) = disposition_effect {
                            game.effects.get_mut(effect).magnitude = disposition;
                        } else {
                            prepend_actor_effect(
                                pool,
                                game,
                                target,
                                EffectRecord {
                                    kind: EffectKindId::ParleyTemperament.id(),
                                    magnitude: disposition,
                                    ..EffectRecord::default()
                                },
                            );
                        }
                        game.actors.get_mut(target).quarry = Some(actor);
                        let pace = pace_after_effects(services, game, actor);
                        wrapping_add_moves(game, actor, pace);
                        services.restore_game_screen();
                        return true;
                    }
                    if services.random_below(PARLEY_SEEN_ROLL_FACES) < PARLEY_SEEN_ROLL_UNDER {
                        services.write_message_line("it may have seen you try it");
                        disposition -= 2;
                        disposition = disposition.max(PARLEY_DISPOSITION_HOSTILE);
                    }
                } else {
                    services.write_message_line("you fail");
                }
            }
            b'g' => {
                if game.actors.get(actor).equipment.is_none()
                    && game.actors.get(actor).inventory.is_none()
                {
                    services.write_message_line("nothing to give");
                    continue;
                }
                let Some(selected) = services.choose_inventory_item(game, actor, false) else {
                    services.write_message_line("nothing chosen to give");
                    continue;
                };
                let hands = game
                    .actors
                    .get(actor)
                    .equipment
                    .as_ref()
                    .map(|equipment| (equipment.right_hand(), equipment.left_hand()));
                if let Some((right, left)) = hands {
                    if right == Some(selected)
                        && services.item_effects_handle(
                            game,
                            selected,
                            EffectTagId::FastenedItem.id(),
                            NavigationEffectTarget::Actor(actor),
                        )
                    {
                        continue;
                    }
                    if left == Some(selected)
                        && services.item_effects_handle(
                            game,
                            selected,
                            EffectTagId::FastenedItem.id(),
                            NavigationEffectTarget::Actor(actor),
                        )
                    {
                        continue;
                    }
                }
                remove_item_from_actor(game, actor, selected);
                let target_position = game.actors.get(target).position;
                add_object_chain_to_cell(game, services, target_position, Some(selected));
                disposition = (disposition + 1).min(PARLEY_DISPOSITION_MAXIMUM);
                accumulated_gift_value += item_variant(game, selected).base_value;
                if game
                    .effects
                    .find_by_kind(
                        game.items.get(selected).effects,
                        EffectKindId::ActorCurse.id(),
                    )
                    .is_some()
                {
                    services.remove_item_record(pool, game, selected, true);
                    disposition = (disposition - 2).max(PARLEY_DISPOSITION_HOSTILE);
                    continue;
                }
                let mut effect = game.items.get(selected).effects;
                while let Some(current) = effect {
                    let record = game.effects.get(current);
                    if action_definition_from_record_kind(record.kind).is_some() {
                        accumulated_gift_value += PARLEY_ENCHANTMENT_VALUE;
                    }
                    effect = record.next;
                }
                services.remove_item_record(pool, game, selected, true);
                let level_difference = i16::from(game.actors.get(target).level)
                    - i16::from(game.actors.get(actor).level);
                let valuable_enough = level_difference <= PARLEY_GIFT_LEVEL_LIMIT
                    || accumulated_gift_value
                        - (level_difference * PARLEY_GIFT_LEVEL_VALUE + PARLEY_GIFT_BASE_VALUE)
                        > 0;
                services.write_message_line("he mutters thanks...");
                if !valuable_enough {
                    continue;
                }
                if game.actors.get(target).leader.is_some() {
                    services.write_message_line("the monster and his master mutter thanks");
                    continue;
                }
                if parley_spell_endowment(pool, game, services, target, actor, level_difference) {
                    return false;
                }
                if game
                    .actors
                    .get(target)
                    .modes
                    .contains(ActorModes::REJECTS_RECRUITING)
                {
                    services.write_message_line("(pssst...he does not seem too terribly grateful)");
                    continue;
                }
                services.write_message_line("the monster says he will help you");
                services.write_message_line("by joining your party for a while");
                game.actors.get_mut(target).leader = Some(actor);
                game.actors.get_mut(target).quarry = None;
                let position_effect = prepend_actor_effect(
                    pool,
                    game,
                    target,
                    EffectRecord {
                        kind: EffectKindId::FollowerPosition.id(),
                        magnitude: 1,
                        tag: EffectTagId::ActionPhase.id(),
                        handler: DefinitionHandler::TamedFollowerTurn.id(),
                        ..EffectRecord::default()
                    },
                );
                let duration_effect = make_effect(
                    pool,
                    game,
                    EffectKindId::FollowerDuration.id(),
                    0,
                    PARLEY_FOLLOWER_BASE_MAGNITUDE,
                    EffectTagId::PreActionPhase.id(),
                    DefinitionHandler::HungerProgressionTurn.id(),
                );
                append_effect(game, position_effect, duration_effect);
                schedule_follower_expiration(
                    game,
                    target,
                    position_effect,
                    follower_duration(level_difference),
                );
            }
            b'w' => {
                services.write_message_line("the monster ignores you");
                if services.random_below(PARLEY_INFORMATION_ROLL_FACES) < PARLEY_WHEEDLE_ROLL_UNDER
                {
                    services.write_message_line("he tells you to stop bugging him");
                    disposition -= 1;
                    disposition = disposition.max(PARLEY_DISPOSITION_HOSTILE);
                }
            }
            b'b' if shopkeeper => {
                services.write_message_line("buy what?");
                let Some(selected) = services.choose_inventory_item(game, actor, false) else {
                    continue;
                };
                if !game
                    .items
                    .get(selected)
                    .flags
                    .contains(ItemFlags::SHOP_STOCK)
                {
                    services.write_message_line("that item is not in my inventory");
                    continue;
                }
                let mut price = buy_price(game, selected);
                services.write_message_line(&format!("that costs {price}. Pay? (y/n)"));
                let mut answer = services.read_key_code() as u8;
                if answer == b'n' {
                    let charisma = i16::from(
                        game.actors.get(actor).stats.base_stats[ActorAttribute::Charisma.index()],
                    );
                    let effective = total_actor_effect(
                        services,
                        game,
                        actor,
                        EffectTagId::Charisma.id(),
                        charisma,
                    );
                    if effective > PARLEY_AVERAGE_CHARISMA {
                        price -= ((effective - PARLEY_AVERAGE_CHARISMA) * price)
                            / PARLEY_CHARISMA_PRICE_DIVISOR;
                        services.write_message_line(&format!(
                            "Ok Buddy, since you're my friend only {price}. Pay? (y/n)"
                        ));
                        answer = services.read_key_code() as u8;
                    }
                }
                if answer != b'y' {
                    continue;
                }
                if let Some(credit) = actor_effect(game, target, EffectKindId::ShopCredit.id()) {
                    if game.effects.get(credit).magnitude - price < 0 {
                        services.write_message_line("you do not have enough credit for this");
                        continue;
                    }
                    game.effects.get_mut(credit).magnitude -= price;
                    game.items
                        .get_mut(selected)
                        .flags
                        .remove(ItemFlags::SHOP_STOCK);
                } else {
                    services.write_message_line("you have no credit with me yet!");
                }
            }
            b's' if shopkeeper => {
                services.write_message_line("sell what?");
                let Some(selected) = services.choose_inventory_item(game, actor, false) else {
                    continue;
                };
                if game.items.get(selected).is_campaign_artifact() {
                    services.write_message_line("the Touchstone is not for sale");
                    continue;
                }
                let value = sell_price_basis(game, actor, selected);
                let payment = value / PARLEY_SELL_PRICE_DIVISOR + 1;
                services.write_message_line(&format!("I will pay {payment}. Sell? (y/n)"));
                if services.read_key_code() != u16::from(b'y') {
                    continue;
                }
                if game
                    .items
                    .get(selected)
                    .flags
                    .contains(ItemFlags::SHOP_STOCK)
                {
                    services.write_message_line("I do not buy my own stock!");
                    disposition -= 1;
                    disposition = disposition.max(PARLEY_DISPOSITION_HOSTILE);
                    continue;
                }
                let credit = actor_effect(game, target, EffectKindId::ShopCredit.id())
                    .unwrap_or_else(|| {
                        prepend_actor_effect(
                            pool,
                            game,
                            target,
                            EffectRecord {
                                kind: EffectKindId::ShopCredit.id(),
                                ..EffectRecord::default()
                            },
                        )
                    });
                game.effects.get_mut(credit).magnitude += payment;
                let (right, left) = game
                    .actors
                    .get(actor)
                    .equipment
                    .as_ref()
                    .map(|slots| (slots.right_hand(), slots.left_hand()))
                    .unwrap_or((None, None));
                if right == Some(selected) {
                    game.actors
                        .get_mut(actor)
                        .equipment
                        .as_mut()
                        .expect("held item requires equipment")
                        .set_right_hand(None);
                } else if left == Some(selected) {
                    game.actors
                        .get_mut(actor)
                        .equipment
                        .as_mut()
                        .expect("held item requires equipment")
                        .set_left_hand(None);
                } else {
                    unlink_inventory_item(game, actor, selected);
                }
                game.items
                    .get_mut(selected)
                    .flags
                    .insert(ItemFlags::SHOP_STOCK);
                place_on_map(game, services, Some(actor_position), Some(selected));
                services.write_message_line("thanks for your business, fine adventurer!");
            }
            b'c' if shopkeeper => {
                if let Some(credit) = first_unhandled_credit(game, target) {
                    services.write_message_line(&format!(
                        "you have {} gold pieces line of credit",
                        game.effects.get(credit).magnitude
                    ));
                } else {
                    services.write_message_line("you have no credit with me, you bum!");
                }
            }
            b'b' | b's' | b'c' => {}
            _ => services.write_message_line("you must enter the option letter!"),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{
        test_catalog_slice, test_item_classes, EquipmentSlots, ItemCatalog, ItemKind, ItemVariant,
        MapGrid,
    };

    #[test]
    fn record_delta_uses_semantic_positions() {
        let mut game = GameState::default();
        let from = game.actors.insert(Actor {
            position: Position::new(10, 10),
            ..Actor::default()
        });
        let northeast = game.actors.insert(Actor {
            position: Position::new(13, 8),
            ..Actor::default()
        });
        assert_eq!(
            apply_record_delta(&game, from, northeast),
            Some(Direction::NorthEast)
        );
        assert_eq!(apply_record_delta(&game, from, from), None);
    }

    #[test]
    fn clear_marks_visits_pack_and_every_equipment_chain() {
        let mut game = GameState::default();
        let pack_tail = game.items.insert(Item {
            flags: ItemFlags(ItemFlags::SHOP_STOCK | ItemFlags::IDENTIFIED),
            ..Item::default()
        });
        let pack = game.items.insert(Item {
            next: Some(pack_tail),
            flags: ItemFlags(ItemFlags::SHOP_STOCK),
            ..Item::default()
        });
        game.items.get_mut(pack_tail).previous = Some(pack);
        let worn = game.items.insert(Item {
            flags: ItemFlags(ItemFlags::SHOP_STOCK | ItemFlags::CURSED),
            ..Item::default()
        });
        let mut equipment = EquipmentSlots::default();
        equipment.items[7] = Some(worn);
        let actor = game.actors.insert(Actor {
            inventory: Some(pack),
            equipment: Some(equipment),
            ..Actor::default()
        });

        clear_node_marks(&mut game, actor);

        assert_eq!(game.items.get(pack).flags.0, 0);
        assert_eq!(game.items.get(pack_tail).flags.0, ItemFlags::IDENTIFIED);
        assert_eq!(game.items.get(worn).flags.0, ItemFlags::CURSED);
    }

    fn priced_game() -> (GameState, Id<Actor>, Id<Item>) {
        let mut game = GameState {
            map: MapGrid::new(2, 2),
            item_catalog: ItemCatalog {
                classes: test_item_classes(vec![vec![ItemKind {
                    variants: test_catalog_slice(vec![ItemVariant {
                        base_value: 40,
                        ..ItemVariant::default()
                    }]),
                    ..ItemKind::default()
                }]]),
                ..ItemCatalog::default()
            },
            ..GameState::default()
        };
        let actor = game.actors.insert(Actor {
            level: 20,
            ..Actor::default()
        });
        let item = game.items.insert(Item {
            level: 3,
            flags: ItemFlags(ItemFlags::IDENTIFIED),
            ..Item::default()
        });
        (game, actor, item)
    }

    #[test]
    fn shop_prices_follow_identification_quantity_and_enchantment_rules() {
        let (mut game, actor, item) = priced_game();
        let quantity = game.effects.insert(EffectRecord {
            kind: EffectKindId::Quantity.id(),
            magnitude: 3,
            ..EffectRecord::default()
        });
        let enchantment = game.effects.insert(EffectRecord {
            previous: Some(quantity),
            kind: action_record_kind(7),
            magnitude: 6,
            ..EffectRecord::default()
        });
        game.effects.get_mut(quantity).next = Some(enchantment);
        game.items.get_mut(item).effects = Some(quantity);

        assert_eq!(buy_price(&game, item), 360);
        assert_eq!(sell_price_basis(&game, actor, item), 1_140);
    }

    #[test]
    fn follower_duration_uses_all_recovered_strength_bands() {
        assert_eq!(follower_duration(-6), 6_000);
        assert_eq!(follower_duration(-3), 5_000);
        assert_eq!(follower_duration(0), 4_000);
        assert_eq!(follower_duration(3), 3_000);
        assert_eq!(follower_duration(5), 1_000);
    }
}
