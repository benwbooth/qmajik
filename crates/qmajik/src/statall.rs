//! Direct translation of `recomp/source/statall.c`.
//!
//! This translation unit owns persistent actor status, poison and fear,
//! square light/field records, and teleportation. The native model uses
//! typed arena identities and semantic map cells; no segmented pointer or
//! byte-offset representation crosses into gameplay code.

use crate::actorsys::{destroy_actor, ActorGameServices};
use crate::cellrm::{
    add_node_chain_to_cell, cell_accepts_object, detach_actor_from_cell, detach_object_chain,
    place_cell_payload, place_on_map, CellGameServices,
};
use crate::effacts::EffectActionGameServices;
use crate::fightall::{
    count_effect_amount, pace_after_effects, total_actor_effect, FightGameServices, FightState,
};
use crate::itemall::{detach_actor_effect, detach_item_effect_run, prepend_actor_effect};
use crate::itemcmd::pick_map_target;
use crate::menuall::{object_attempt_step, unlink_and_recycle_record};
use crate::model::{
    Actor, ActorModes, ActorStateFlags, Direction, EffectFlags, EffectRecord, EventCallback,
    EventRecord, GameInt, GameState, GameWord, Id, Item, ItemFlags, Position, TerrainKind,
};
use crate::navall::{direction_from_delta, direction_from_roll};
use crate::platform::{SoundEffect, SoundSink};
use crate::poolmem::allocate_pool_record;
use crate::typeall::{apply_effect_at_compact_position, refresh_actor_view_edges};
use crate::worldsys::{
    attach_item_effect, format_item_display_name, manufacture_item, ItemManufactureRequest,
    WorldGameServices,
};

const MASTER_VARIANT_MARK: GameWord = 32_768;
const MASTER_VARIANT_INDEX_MASK: GameWord = 32_767;
const PERCENT_ROLL_FACES: GameInt = 100;
const COMPASS_ROLL_FACES: GameInt = 9;
const COMPASS_CENTER: GameInt = 5;
const RECORD_RUN_CONTINUES: GameWord = EffectFlags::CHAINED;

const EFFECT_ACTOR_BLESSING: GameWord = 127;
const EFFECT_ACTOR_CURSE: GameWord = 128;
const EFFECT_STAT_DRAIN: GameWord = 134;
const EFFECT_PARALYSIS_RECOVERY: GameWord = 94;
const EFFECT_RESISTANCE_STAT: GameWord = 1_051;
const EFFECT_SPIRIT: GameWord = 139;
const EFFECT_WATER_BREATHING: GameWord = 93;
const EFFECT_TIMED_HERO_MARKER: GameWord = 73;
const EFFECT_MAP_FIELD: GameWord = 1_065;
const EFFECT_FIELD_POSITION: GameWord = 71;
const EFFECT_FIELD_UPKEEP: GameWord = 72;
const EFFECT_CELL_LIGHT: GameWord = 37;
const EFFECT_SILENCING_FIELD: GameWord = 152;
const EFFECT_POISON: GameWord = 76;
const EFFECT_POISON_RESISTANCE: GameWord = 50;
const EFFECT_POISON_VARIANT_MARKER: GameWord = 28;
const EFFECT_FEAR: GameWord = 56;
const EFFECT_FEAR_RESISTANCE: GameWord = 42;
const EFFECT_FLEE_ACTION: GameWord = 169;
const EFFECT_GROUP_TELEPORT: GameWord = 138;
const EFFECT_ITEM_USE_ACTION: GameWord = 60;
const EFFECT_POISON_SOURCE: GameWord = MASTER_VARIANT_MARK | 29;
const EFFECT_POISONED_ITEM: GameWord = MASTER_VARIANT_MARK | 50;
const EFFECT_SPOILED_ITEM: GameWord = 60;
const EFFECT_POISON_FINISHER: GameWord = 61;
const EFFECT_POISON_ITEM_COMPANION: GameWord = 62;
const EFFECT_BURNING: GameWord = MASTER_VARIANT_MARK | 18;
const EFFECT_ITEM_LIGHT: GameWord = MASTER_VARIANT_MARK | 16;
const EFFECT_ITEM_DARKNESS: GameWord = MASTER_VARIANT_MARK | 17;
const EFFECT_WARY_DETECTION: GameWord = MASTER_VARIANT_MARK | 58;
const EFFECT_TIMID_DETECTION: GameWord = MASTER_VARIANT_MARK | 59;

const TAG_NONE: GameWord = 0;
const TAG_ENTITY_ARRIVAL: GameWord = 1_008;
const TAG_ARRIVAL: GameWord = 1_009;
const TAG_PRE_ACTION_PHASE: GameWord = 1_022;
const TAG_ITEM_USE: GameWord = 1_023;
const TAG_ITEM_IMPACT: GameWord = 1_026;
const TAG_TO_HIT_BONUS: GameWord = 1_032;
const TAG_TOUCH_SECONDARY: GameWord = 1_035;
const TAG_TOUCH_RESISTANCE: GameWord = 1_038;
const TAG_TARGET_TO_HIT_MODIFIER: GameWord = 1_041;
const TAG_EFFECT_PROTECTION: GameWord = 1_042;
const TAG_FIELD_UPKEEP: GameWord = 1_043;
const TAG_ACTION_PHASE: GameWord = 1_044;
const TAG_INTELLIGENCE: GameWord = 1_051;
const TAG_DEPARTURE: GameWord = 1_006;

const HANDLER_NONE: GameInt = 0;
const HANDLER_MAP_FIELD: GameInt = 17;
const HANDLER_ITEM_USE_ACTION: GameInt = 128;
const HANDLER_TOUCH_EXPIRY: GameInt = 142;
const HANDLER_SENSITIVITY: GameInt = 115;
const HANDLER_FIELD_UPKEEP: GameInt = 0;

const STAT_STRENGTH: usize = 0;
const STAT_AGILITY: usize = 1;
const STAT_INTELLIGENCE: usize = 3;

#[derive(Clone, Debug, Default)]
/// Persistent state for stat operations.
pub struct StatState {
    /// Semantic fight value.
    pub fight: FightState,
}

/// Status-specific calls whose implementations belong to navigation or the
/// final event dispatcher. They remain explicit real operations rather than
/// integer-to-function-pointer conversions.
pub trait StatGameServices: FightGameServices {
    /// Apply pool immersion.
    fn apply_pool_immersion(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        source: Id<EffectRecord>,
    );
    /// Run leaving handlers.
    fn run_leaving_handlers(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        effect: Id<EffectRecord>,
    );
}

fn pool(state: &mut StatState) -> &mut crate::poolmem::PoolState {
    &mut state.fight.item.command.pool
}

fn actor_is_gone(game: &GameState, actor: Id<Actor>) -> bool {
    game.actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
}

fn item_is_freed(game: &GameState, item: Id<Item>) -> bool {
    game.items.get(item).flags.0 == ItemFlags::FREED
}

fn effect_is_freed(game: &GameState, effect: Id<EffectRecord>) -> bool {
    game.effects.get(effect).flags.0 == EffectFlags::FREED
}

fn actor_visible(game: &GameState, services: &mut impl StatGameServices, actor: Id<Actor>) -> bool {
    game.hero.is_some_and(|hero| {
        CellGameServices::actor_is_visible_from(
            services,
            game,
            game.actors.get(hero).position,
            actor,
        )
    })
}

fn coordinate_visible(
    game: &GameState,
    services: &mut impl StatGameServices,
    position: Position,
) -> bool {
    game.hero
        .is_some_and(|hero| CellGameServices::can_see_coordinate(services, game, hero, position))
}

fn describe_actor(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
) -> String {
    crate::parley::ParleyGameServices::describe_related_owner(services, game, actor)
}

fn schedule_actor_effect_expiry(
    game: &mut GameState,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
    delay: GameInt,
    callback: GameInt,
) {
    let event = game.event_records.insert(EventRecord {
        due_tick: game.game_clock.wrapping_add(delay),
        callback: EventCallback::Other(callback),
        held_effect: Some(effect),
        held_actor: Some(actor),
        ..EventRecord::default()
    });
    game.event_queue.insert(0, event);
}

fn schedule_item_effect_expiry(
    game: &mut GameState,
    item: Id<Item>,
    effect: Id<EffectRecord>,
    delay: GameInt,
    callback: GameInt,
) {
    let event = game.event_records.insert(EventRecord {
        due_tick: game.game_clock.wrapping_add(delay),
        callback: EventCallback::Other(callback),
        held_effect: Some(effect),
        held_item: Some(item),
        ..EventRecord::default()
    });
    game.event_queue.insert(0, event);
}

fn link_existing_effect_after(
    game: &mut GameState,
    position: Id<EffectRecord>,
    record: Id<EffectRecord>,
) {
    let next = game.effects.get(position).next;
    game.effects.get_mut(record).previous = Some(position);
    game.effects.get_mut(record).next = next;
    game.effects.get_mut(position).next = Some(record);
    if let Some(next) = next {
        game.effects.get_mut(next).previous = Some(record);
    }
}

fn detach_actor_record(
    state: &mut StatState,
    game: &mut GameState,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) {
    detach_actor_effect(pool(state), game, actor, effect);
}

fn detach_item_record(
    state: &mut StatState,
    game: &mut GameState,
    item: Id<Item>,
    effect: Id<EffectRecord>,
) {
    detach_item_effect_run(pool(state), game, item, effect);
}

/// Implement the recovered effect resistance succeeds operation.
/// C: `statall.c::effect_resistance_succeeds`.
// @c-function effect_resistance_succeeds
pub fn effect_resistance_succeeds(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
) -> bool {
    let mut resistance = 0i16;
    for selected_tag in [TAG_EFFECT_PROTECTION, TAG_TOUCH_RESISTANCE] {
        let mut cursor = game.actors.get(actor).effects;
        while let Some(effect) = cursor {
            let record = game.effects.get(effect);
            if record.tag == selected_tag {
                resistance = resistance.wrapping_add(record.magnitude);
            }
            cursor = record.next;
        }
    }
    let intelligence = GameInt::from(game.actors.get(actor).stats.base_stats[STAT_INTELLIGENCE]);
    let total = total_actor_effect(game, services, actor, EFFECT_RESISTANCE_STAT, intelligence);
    services.random_below(PERCENT_ROLL_FACES) < total.wrapping_add(resistance)
}

/// Create record using the recovered rules.
/// C: `statall.c::make_record`.
// @c-function make_record
pub fn make_record(
    state: &mut StatState,
    game: &mut GameState,
    kind: GameWord,
    strength: GameInt,
    magnitude: GameInt,
    tag: GameWord,
    handler: GameInt,
) -> Id<EffectRecord> {
    let record = allocate_pool_record(pool(state), game);
    *game.effects.get_mut(record) = EffectRecord {
        kind,
        strength,
        magnitude,
        tag,
        handler,
        ..EffectRecord::default()
    };
    record
}

/// Create record effect using the recovered rules.
/// C: `statall.c::create_record_effect`.
// @c-function create_record_effect
pub fn create_record_effect(
    game: &mut GameState,
    owner: Id<Item>,
    record: Id<EffectRecord>,
) -> bool {
    let magnitude = game.effects.get(record).magnitude;
    attach_item_effect(
        game,
        owner,
        EFFECT_ITEM_USE_ACTION,
        0,
        magnitude,
        TAG_ITEM_USE,
        HANDLER_ITEM_USE_ACTION,
    );
    false
}

/// Dispatch acting item success using the recovered rules.
/// C: `statall.c::dispatch_acting_item_success`.
// @c-function dispatch_acting_item_success
pub fn dispatch_acting_item_success(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    item: Id<EffectRecord>,
) -> bool {
    let actor = game
        .focus_actor
        .expect("item dispatch requires the acting actor");
    EffectActionGameServices::dispatch_item_action(services, game, actor, item);
    true
}

/// Implement the recovered record value plus operation.
/// C: `statall.c::record_value_plus`.
// @c-function record_value_plus
pub fn record_value_plus(
    game: &GameState,
    record: Id<EffectRecord>,
    running_total: GameInt,
) -> GameInt {
    running_total.wrapping_add(game.effects.get(record).magnitude)
}

/// Implement the recovered decay record operation.
/// C: `statall.c::decay_record`.
// @c-function decay_record
pub fn decay_record(
    state: &mut StatState,
    game: &mut GameState,
    owner: Id<Item>,
    record: Id<EffectRecord>,
) -> bool {
    const DECAY_DIVISOR: GameInt = 10;
    let magnitude = game.effects.get(record).magnitude;
    game.effects.get_mut(record).magnitude = magnitude.wrapping_sub(magnitude / DECAY_DIVISOR);
    if game.effects.get(record).magnitude <= 0 {
        unlink_and_recycle_record(pool(state), game, owner);
    }
    true
}

/// Prepend effect node using the recovered rules.
/// C: `statall.c::prepend_effect_node`.
// @c-function prepend_effect_node
pub fn prepend_effect_node(game: &mut GameState, owner: Id<Actor>, effect: Id<EffectRecord>) {
    let head = game.actors.get(owner).effects;
    game.effects.get_mut(effect).next = head;
    game.effects.get_mut(effect).previous = None;
    if let Some(head) = head {
        game.effects.get_mut(head).previous = Some(effect);
    }
    game.actors.get_mut(owner).effects = Some(effect);
}

/// Insert node after using the recovered rules.
/// C: `statall.c::insert_node_after`.
// @c-function insert_node_after
pub fn insert_node_after(
    game: &mut GameState,
    position: Id<EffectRecord>,
    record: Id<EffectRecord>,
) {
    link_existing_effect_after(game, position, record);
}

/// Return the dungeon position for blink map.
/// C: `statall.c::blink_map_position`.
// @c-function blink_map_position
pub fn blink_map_position(
    game: &GameState,
    services: &mut impl StatGameServices,
    character: u8,
    position: Position,
) {
    if coordinate_visible(game, services, position)
        && CellGameServices::position_is_in_view(services, game, position)
    {
        services.blink_map_item(game, position, character, true);
    }
}

/// Apply healing or pain using the recovered rules.
/// C: `statall.c::apply_healing_or_pain`.
// @c-function apply_healing_or_pain
pub fn apply_healing_or_pain(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const PAIN_KINDS: [u8; 4] = [3, 5, 6, 9];
    const AMOUNT_DIVISOR: GameInt = 6;
    const DAMAGE_DIE_FACES: GameInt = 6;
    const RECOVERY_DIVISOR: GameInt = 30;
    let amount = game.effects.get(effect).magnitude;
    if PAIN_KINDS.contains(&game.actors.get(actor).kind_index) {
        services.write_message_line("the monster cringes in pain!");
        let damage = WorldGameServices::roll_dice_total(
            services,
            1,
            amount / AMOUNT_DIVISOR + 1,
            DAMAGE_DIE_FACES,
        );
        let hit_points = game.actors.get(actor).stats.hit_points;
        game.actors.get_mut(actor).stats.hit_points = hit_points.wrapping_sub(damage);
        if game.actors.get(actor).stats.hit_points < 0 {
            destroy_actor(pool(state), game, services, actor);
        }
    } else {
        let stats = &game.actors.get(actor).stats;
        let recovered = stats.maximum_hit_points.wrapping_mul(amount) / RECOVERY_DIVISOR;
        let hit_points = stats
            .hit_points
            .wrapping_add(recovered)
            .min(stats.maximum_hit_points);
        game.actors.get_mut(actor).stats.hit_points = hit_points;
        if game.hero == Some(actor) {
            services.write_message_line("you feel better");
            services.draw_hit_points(game, actor);
        } else {
            services.write_message_line("it feels better");
        }
    }
    true
}

fn apply_scaled_effect(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    const NONHERO_SCALE: GameInt = 10;
    let item = manufacture_item(
        game,
        services,
        ItemManufactureRequest {
            item_class: 9,
            kind: Some(2),
            variant: Some(0),
            level: 1,
            enchantment: None,
            property_group: None,
        },
    );
    let Some(item) = item else {
        return true;
    };
    place_on_map(game, services, Some(position), Some(item));
    let scaled = game.focus_actor != game.hero;
    if scaled {
        game.effects.get_mut(source).magnitude = game
            .effects
            .get(source)
            .magnitude
            .wrapping_mul(NONHERO_SCALE);
    }
    apply_light(state, game, services, item, source);
    if scaled {
        game.effects.get_mut(source).magnitude /= NONHERO_SCALE;
    }
    true
}

/// Apply scaled effect one using the recovered rules.
/// C: `statall.c::apply_scaled_effect_one`.
// @c-function apply_scaled_effect_one
pub fn apply_scaled_effect_one(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    apply_scaled_effect(state, game, services, source, position)
}

/// Apply scaled effect two using the recovered rules.
/// C: `statall.c::apply_scaled_effect_two`.
// @c-function apply_scaled_effect_two
pub fn apply_scaled_effect_two(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    apply_scaled_effect(state, game, services, source, position)
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
struct TimedThreeRecordStatus {
    kind: GameWord,
    first_magnitude: GameInt,
    second_magnitude: GameInt,
    marker_magnitude: GameInt,
    delay: GameInt,
}

fn attach_timed_three_record_status(
    state: &mut StatState,
    game: &mut GameState,
    actor: Id<Actor>,
    status: TimedThreeRecordStatus,
) {
    let primary = prepend_actor_effect(
        pool(state),
        game,
        actor,
        EffectRecord {
            kind: status.kind,
            magnitude: status.first_magnitude,
            tag: TAG_TO_HIT_BONUS,
            flags: EffectFlags(RECORD_RUN_CONTINUES),
            ..EffectRecord::default()
        },
    );
    schedule_actor_effect_expiry(game, actor, primary, status.delay, HANDLER_TOUCH_EXPIRY);
    let secondary = make_record(
        state,
        game,
        status.kind,
        0,
        status.second_magnitude,
        TAG_TOUCH_SECONDARY,
        HANDLER_NONE,
    );
    game.effects
        .get_mut(secondary)
        .flags
        .replace(RECORD_RUN_CONTINUES);
    insert_node_after(game, primary, secondary);
    let marker = make_record(
        state,
        game,
        EFFECT_TIMED_HERO_MARKER,
        0,
        status.marker_magnitude,
        TAG_NONE,
        HANDLER_NONE,
    );
    insert_node_after(game, secondary, marker);
}

/// Apply blessing using the recovered rules.
/// C: `statall.c::apply_blessing`.
// @c-function apply_blessing
pub fn apply_blessing(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    recipient: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const AMOUNT_DIVISOR: GameInt = 4;
    const BASE_BONUS: GameInt = 1;
    const TURNS_PER_AMOUNT: GameInt = 30;
    const BASE_TURNS: GameInt = 30;
    const MARKER_MAGNITUDE: GameInt = 6;
    let amount = game.effects.get(source).magnitude;
    attach_timed_three_record_status(
        state,
        game,
        recipient,
        TimedThreeRecordStatus {
            kind: EFFECT_ACTOR_BLESSING,
            first_magnitude: amount / AMOUNT_DIVISOR + BASE_BONUS,
            second_magnitude: amount,
            marker_magnitude: MARKER_MAGNITUDE,
            delay: amount
                .wrapping_mul(TURNS_PER_AMOUNT)
                .wrapping_add(BASE_TURNS),
        },
    );
    blink_map_position(game, services, b'+', game.actors.get(recipient).position);
    if game.hero == Some(recipient) {
        services.write_message_line("you are blessed");
    } else {
        let name = describe_actor(game, services, recipient);
        services.write_message_line(&format!("the {name} is blessed"));
    }
    true
}

/// Apply random intoxication using the recovered rules.
/// C: `statall.c::apply_random_intoxication`.
// @c-function apply_random_intoxication
pub fn apply_random_intoxication(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
) -> bool {
    const ROLL_FACES: GameInt = 20;
    const ROLL_LIMIT: GameInt = 11;
    if services.random_below(ROLL_FACES) < ROLL_LIMIT {
        if game.hero == Some(actor) {
            services.write_message_line("you are stiffening");
        } else if coordinate_visible(game, services, game.actors.get(actor).position) {
            let name = describe_actor(game, services, actor);
            services.write_message_line(&format!("the {name} is stiffening"));
        }
        if services.random_below(ROLL_FACES) < ROLL_LIMIT {
            if game.hero == Some(actor) {
                services.write_message_line("you are slower");
            }
            game.actors.get_mut(actor).stats.pace =
                game.actors.get(actor).stats.pace.wrapping_add(1);
        }
        if services.random_below(ROLL_FACES) < ROLL_LIMIT {
            if game.hero == Some(actor) {
                services.write_message_line("you are weaker");
            }
            game.actors.get_mut(actor).stats.base_stats[STAT_STRENGTH] =
                game.actors.get(actor).stats.base_stats[STAT_STRENGTH].wrapping_sub(1);
        }
        if services.random_below(ROLL_FACES) < ROLL_LIMIT {
            if game.hero == Some(actor) {
                services.write_message_line("you are less agile");
            }
            game.actors.get_mut(actor).stats.base_stats[STAT_AGILITY] =
                game.actors.get(actor).stats.base_stats[STAT_AGILITY].wrapping_sub(1);
        }
        if game.hero == Some(actor) {
            ActorGameServices::refresh_creature_panel(services, game, actor);
        }
    }
    false
}

/// Restore actor resources using the recovered rules.
/// C: `statall.c::restore_actor_resources`.
// @c-function restore_actor_resources
pub fn restore_actor_resources(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    if let Some(effect) = game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EFFECT_STAT_DRAIN)
    {
        detach_actor_record(state, game, actor, effect);
    }
    let mut remaining = game.effects.get(source).magnitude / 10 + 1;
    while remaining != 0
        && game.actors.get(actor).stats.pace > game.actors.get(actor).stats.working_pace
    {
        game.actors.get_mut(actor).stats.pace -= 1;
        remaining -= 1;
        if game.hero == Some(actor) {
            services.write_message_line("you are faster");
        }
    }
    while remaining != 0
        && game.actors.get(actor).stats.base_stats[STAT_STRENGTH]
            < game.actors.get(actor).stats.working_stats[STAT_STRENGTH]
    {
        game.actors.get_mut(actor).stats.base_stats[STAT_STRENGTH] += 1;
        remaining -= 1;
        if game.hero == Some(actor) {
            services.write_message_line("you are stronger");
        }
    }
    while remaining != 0
        && game.actors.get(actor).stats.base_stats[STAT_AGILITY]
            < game.actors.get(actor).stats.working_stats[STAT_AGILITY]
    {
        game.actors.get_mut(actor).stats.base_stats[STAT_AGILITY] += 1;
        remaining -= 1;
        if game.hero == Some(actor) {
            services.write_message_line("you are nimbler");
        }
    }
    false
}

/// Apply actor curse using the recovered rules.
/// C: `statall.c::apply_actor_curse`.
// @c-function apply_actor_curse
pub fn apply_actor_curse(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const AMOUNT_DIVISOR: GameInt = 5;
    const BASE_PENALTY: GameInt = 1;
    const TURNS_PER_AMOUNT: GameInt = 20;
    const BASE_TURNS: GameInt = 30;
    const MARKER_MAGNITUDE: GameInt = 7;
    let amount = game.effects.get(source).magnitude;
    attach_timed_three_record_status(
        state,
        game,
        actor,
        TimedThreeRecordStatus {
            kind: EFFECT_ACTOR_CURSE,
            first_magnitude: (amount / AMOUNT_DIVISOR + BASE_PENALTY).wrapping_neg(),
            second_magnitude: amount.wrapping_neg(),
            marker_magnitude: MARKER_MAGNITUDE,
            delay: amount
                .wrapping_mul(TURNS_PER_AMOUNT)
                .wrapping_add(BASE_TURNS),
        },
    );
    blink_map_position(game, services, b'p', game.actors.get(actor).position);
    if game.hero == Some(actor) {
        services.write_message_line("you are cursed");
    } else {
        let name = describe_actor(game, services, actor);
        services.write_message_line(&format!("the {name} is cursed"));
    }
    true
}

/// Update paralyzed actor using the recovered rules.
/// C: `statall.c::update_paralyzed_actor`.
// @c-function update_paralyzed_actor
pub fn update_paralyzed_actor(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const MONSTER_MESSAGE_ROLL: GameInt = 20;
    const MONSTER_MESSAGE_LIMIT: GameInt = 6;
    const RECOVERY_ROLL: GameInt = 10;
    const RECOVERY_LIMIT: GameInt = 6;
    game.actors
        .get_mut(actor)
        .state_flags
        .set_exclusive_mode(ActorStateFlags::HUNTING);
    if game.hero == Some(actor) {
        services.write_message_line("you are still paralyzed");
    } else if actor_visible(game, services, actor)
        && services.random_below(MONSTER_MESSAGE_ROLL) < MONSTER_MESSAGE_LIMIT
    {
        services.write_message_line("it is still paralyzed");
    }
    if game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EFFECT_PARALYSIS_RECOVERY)
        .is_some()
        && services.random_below(RECOVERY_ROLL) < RECOVERY_LIMIT
    {
        if game.hero == Some(actor) {
            services.write_message_line("you resist paralyzation!");
        } else if actor_visible(game, services, actor) {
            services.write_message_line("it resists paralyzation!");
        }
        detach_actor_record(state, game, actor, source);
    }
    let pace = pace_after_effects(game, services, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(pace);
    if game.hero == Some(actor) {
        if !services.record_is_in_view(game, actor) {
            services.adjust_view_after_forced_move(game, actor, game.effects.get(source).magnitude);
        }
        refresh_actor_view_edges(game, services, actor);
    }
    true
}

/// Handle resistance message using the recovered rules.
/// C: `statall.c::handle_resistance_message`.
// @c-function handle_resistance_message
pub fn handle_resistance_message(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    effect_message: &str,
) -> bool {
    const IGNORE_THRESHOLD: GameInt = 13;
    const ALWAYS_SHUDDERS_KIND: u8 = 3;
    const FIRST_RESISTANCE_LEVEL: u8 = 7;
    let intelligence = GameInt::from(game.actors.get(actor).stats.base_stats[STAT_INTELLIGENCE]);
    if total_actor_effect(game, services, actor, TAG_INTELLIGENCE, intelligence) > IGNORE_THRESHOLD
    {
        if game.hero == Some(actor) {
            services.write_message_line(effect_message);
            services.write_message_line("you ignore it");
        } else {
            let name = describe_actor(game, services, actor);
            services.write_message_line(&format!("the {name} ignores the annoying sound"));
        }
        return true;
    }
    services.write_message_line(effect_message);
    if game.actors.get(actor).kind_index == ALWAYS_SHUDDERS_KIND {
        let name = describe_actor(game, services, actor);
        services.write_message_line(&format!("the {name} shudders and continues on"));
        return true;
    }
    if game.actors.get(actor).level >= FIRST_RESISTANCE_LEVEL
        && effect_resistance_succeeds(game, services, actor)
    {
        if game.hero == Some(actor) {
            services.write_message_line("you resist the spell");
        } else {
            let name = describe_actor(game, services, actor);
            services.write_message_line(&format!("the {name} resists the spell"));
        }
        return true;
    }
    false
}

/// Report lingering status using the recovered rules.
/// C: `statall.c::report_lingering_status`.
// @c-function report_lingering_status
pub fn report_lingering_status(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const MESSAGE_ROLL: GameInt = 10;
    const MESSAGE_LIMIT: GameInt = 6;
    if game.hero == Some(actor) && services.random_below(MESSAGE_ROLL) < MESSAGE_LIMIT {
        let index = usize::from(game.effects.get(effect).kind & MASTER_VARIANT_INDEX_MASK);
        let text = game.type_catalog.actions[index].condition_text.clone();
        services.write_message_line(&format!("you are still {text}"));
    }
    ActorGameServices::update_actor_rest(services, game, actor);
    true
}

/// Apply definition spell using the recovered rules.
/// C: `statall.c::apply_definition_spell`.
// @c-function apply_definition_spell
pub fn apply_definition_spell(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const COMMAND_DIE: GameWord = MASTER_VARIANT_MARK | 8;
    const COMMAND_HALT: GameWord = MASTER_VARIANT_MARK | 9;
    const COMMAND_GIVE_UP: GameWord = MASTER_VARIANT_MARK | 10;
    const SPELL_HANDLER: GameInt = 139;
    const SPELL_EXPIRY_CALLBACK: GameInt = 142;
    const DURATION_BASE: GameInt = 10;
    let kind = game.effects.get(source).kind;
    let command_message = match kind {
        COMMAND_DIE => Some("a command is spoken: DIE!"),
        COMMAND_GIVE_UP => Some("a command is spoken: GIVE UP!"),
        COMMAND_HALT => Some("a command is spoken: HALT!"),
        _ => None,
    };
    if command_message
        .is_some_and(|message| handle_resistance_message(game, services, actor, message))
    {
        return true;
    }
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::CASTING)
    {
        services.write_message_line("the spellcast is interrupted");
        game.actors
            .get_mut(actor)
            .state_flags
            .set_exclusive_mode(ActorStateFlags::HUNTING);
        let pace = pace_after_effects(game, services, actor);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(pace);
    }
    let definition_index = usize::from(kind & MASTER_VARIANT_INDEX_MASK);
    let definition = game.type_catalog.actions[definition_index].clone();
    let amount = game.effects.get(source).magnitude;
    let spell = prepend_actor_effect(
        pool(state),
        game,
        actor,
        EffectRecord {
            kind: definition_index as GameWord,
            magnitude: amount,
            tag: TAG_ACTION_PHASE,
            handler: SPELL_HANDLER,
            ..EffectRecord::default()
        },
    );
    let delay = amount
        .wrapping_mul(definition.expiry.duration_scale())
        .wrapping_add(DURATION_BASE);
    schedule_actor_effect_expiry(game, actor, spell, delay, SPELL_EXPIRY_CALLBACK);
    if game.hero == Some(actor) {
        services.write_message_line(&format!("you feel {}", definition.condition_text));
    } else {
        let name = describe_actor(game, services, actor);
        services.write_message_line(&format!("the {name} feels {}", definition.condition_text));
    }
    true
}

/// Update actor fleeing using the recovered rules.
/// C: `statall.c::update_actor_fleeing`.
// @c-function update_actor_fleeing
pub fn update_actor_fleeing(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    action: Id<EffectRecord>,
) -> bool {
    const RECOVERY_ROLL: GameInt = 10;
    const RECOVERY_LIMIT: GameInt = 4;
    let direction = direction_from_roll(game.effects.get(action).magnitude)
        .expect("a fleeing action contains a compass direction");
    EffectActionGameServices::try_actor_direction_fallbacks(services, game, actor, direction);
    if services.random_below(RECOVERY_ROLL) < RECOVERY_LIMIT {
        if game.hero == Some(actor) {
            services.write_message_line("you are more in control of your feet");
        } else if actor_visible(game, services, actor) {
            let name = describe_actor(game, services, actor);
            services.write_message_line(&format!("the {name} has regained control over it's feet"));
        }
        detach_actor_record(state, game, actor, action);
    } else if game.hero == Some(actor) {
        if !services.record_is_in_view(game, actor) {
            services.adjust_view_after_forced_move(game, actor, game.effects.get(action).magnitude);
        }
        refresh_actor_view_edges(game, services, actor);
        services.write_message_line("you are still running away");
    }
    true
}

/// Create directional fear action using the recovered rules.
/// C: `statall.c::create_directional_fear_action`.
// @c-function create_directional_fear_action
pub fn create_directional_fear_action(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const FLEE_HANDLER: GameInt = 140;
    let focus = game.focus_actor.expect("fear requires the acting actor");
    let from = game.actors.get(focus).position;
    let to = game.actors.get(actor).position;
    let mut direction = direction_from_delta(
        i16::from(to.row) - i16::from(from.row),
        i16::from(to.column) - i16::from(from.column),
    );
    if direction.is_none() {
        loop {
            let roll = services.random_below(COMPASS_ROLL_FACES);
            if roll != COMPASS_CENTER {
                direction = direction_from_roll(roll);
                break;
            }
        }
    }
    let direction = direction.expect("non-center compass roll has a direction");
    game.actors
        .get_mut(actor)
        .state_flags
        .set_exclusive_mode(ActorStateFlags::HUNTING);
    let amount = game.effects.get(source).magnitude;
    prepend_actor_effect(
        pool(state),
        game,
        actor,
        EffectRecord {
            kind: EFFECT_FLEE_ACTION,
            strength: amount,
            magnitude: direction as u8 as GameInt,
            tag: TAG_ACTION_PHASE,
            handler: FLEE_HANDLER,
            ..EffectRecord::default()
        },
    );
    if game.hero == Some(actor) {
        services.write_message_line("you are running away");
    } else if actor_visible(game, services, actor) {
        let name = describe_actor(game, services, actor);
        services.write_message_line(&format!("the {name} runs away"));
    }
    true
}

/// Apply fleeing if vulnerable using the recovered rules.
/// C: `statall.c::apply_fleeing_if_vulnerable`.
// @c-function apply_fleeing_if_vulnerable
pub fn apply_fleeing_if_vulnerable(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const VULNERABLE_KINDS: [u8; 4] = [3, 5, 6, 9];
    let focus = game.focus_actor.expect("fear requires the acting actor");
    let flees = VULNERABLE_KINDS.contains(&game.actors.get(actor).kind_index)
        && game.actors.get(actor).level <= game.actors.get(focus).level;
    if game.focus_actor == game.hero {
        services.write_message_line(if flees {
            "it turns and runs!"
        } else {
            "it has no effect"
        });
    }
    if flees {
        create_directional_fear_action(state, game, services, actor, source);
    }
    false
}

fn random_noncenter_direction(services: &mut impl StatGameServices) -> Direction {
    loop {
        let roll = services.random_below(COMPASS_ROLL_FACES);
        if roll != COMPASS_CENTER {
            return direction_from_roll(roll).expect("non-center compass roll has a direction");
        }
    }
}

/// Implement the recovered possibly escape charm operation.
/// C: `statall.c::possibly_escape_charm`.
// @c-function possibly_escape_charm
pub fn possibly_escape_charm(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
) -> bool {
    const ESCAPE_ROLL: GameInt = 20;
    const ESCAPE_LIMIT: GameInt = 2;
    if services.random_below(ESCAPE_ROLL) < ESCAPE_LIMIT {
        if game.hero == Some(actor) {
            services.write_message_line("you are still charmed");
            game.actors
                .get_mut(actor)
                .state_flags
                .set_exclusive_mode(ActorStateFlags::HUNTING);
        }
        let direction = random_noncenter_direction(services);
        object_attempt_step(game, services, actor, direction);
        ActorGameServices::update_actor_rest(services, game, actor);
        return true;
    }
    false
}

/// Implement the recovered object confusion effect tick operation.
/// C: `statall.c::object_confusion_effect_tick`.
// @c-function object_confusion_effect_tick
pub fn object_confusion_effect_tick(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
) -> bool {
    const NOTICE_ROLL: GameInt = 20;
    const NOTICE_LIMIT: GameInt = 2;
    if services.random_below(NOTICE_ROLL) >= NOTICE_LIMIT {
        return false;
    }
    let leader = game.actors.get(actor).leader;
    if leader.is_some() && leader != game.actors.get(actor).quarry {
        game.actors.get_mut(actor).quarry = leader;
        return false;
    }
    if game.hero == Some(actor) {
        services.write_message_line("WHA' HUH?");
    }
    let direction = random_noncenter_direction(services);
    object_attempt_step(game, services, actor, direction);
    ActorGameServices::update_actor_rest(services, game, actor);
    true
}

/// Remove spirit using the recovered rules.
/// C: `statall.c::remove_spirit`.
// @c-function remove_spirit
pub fn remove_spirit(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
) -> bool {
    if let Some(effect) = game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EFFECT_SPIRIT)
    {
        detach_actor_record(state, game, actor, effect);
        services.write_message_line("you see a dark cloud dissipate");
    } else {
        services.write_message_line("no spirit is found");
    }
    true
}

/// Implement the recovered regenerate focus actor operation.
/// C: `statall.c::regenerate_focus_actor`.
// @c-function regenerate_focus_actor
pub fn regenerate_focus_actor(game: &mut GameState, services: &mut impl StatGameServices) -> bool {
    const LEVEL_DIVISOR: u8 = 10;
    const REPORT_ROLL: GameInt = 10;
    const REPORT_LIMIT: GameInt = 6;
    let actor = game
        .focus_actor
        .expect("regeneration requires the focus actor");
    let wounded =
        game.actors.get(actor).stats.hit_points < game.actors.get(actor).stats.maximum_hit_points;
    if wounded {
        if game.hero == Some(actor) && services.random_below(REPORT_ROLL) < REPORT_LIMIT {
            services.write_message_line("you regenerate");
        } else if game.hero != Some(actor)
            && actor_visible(game, services, actor)
            && services.random_below(REPORT_ROLL) < REPORT_LIMIT
        {
            let name = describe_actor(game, services, actor);
            services.write_message_line(&format!("the {name} regenerates!"));
        }
    }
    let gain = GameInt::from(game.actors.get(actor).level / LEVEL_DIVISOR) + 1;
    let stats = &game.actors.get(actor).stats;
    let hit_points = stats
        .hit_points
        .wrapping_add(gain)
        .min(stats.maximum_hit_points);
    game.actors.get_mut(actor).stats.hit_points = hit_points;
    false
}

/// Process flinch using the recovered rules.
/// C: `statall.c::process_flinch`.
// @c-function process_flinch
pub fn process_flinch(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    if game.hero == Some(actor) {
        SoundSink::play_sound_effect(services, SoundEffect::HissTimed);
        services.write_message_line("you are splashed!");
    } else {
        let name = describe_actor(game, services, actor);
        services.write_message_line(&format!("the {name} is splashed"));
    }
    if game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EFFECT_WATER_BREATHING)
        .is_some()
    {
        if game.hero == Some(actor) {
            services.write_message_line("fortunately you can breathe water!");
        }
    } else {
        StatGameServices::apply_pool_immersion(services, game, actor, source);
    }
    false
}

/// Create map field using the recovered rules.
/// C: `statall.c::create_map_field`.
// @c-function create_map_field
pub fn create_map_field(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    const EXTINGUISH_SCALE: GameInt = 3;
    const PACKED_ROW_SHIFT: u32 = 8;
    const UPKEEP_MAGNITUDE: GameInt = 167;
    if game.map.cell(position).terrain != TerrainKind::OCCUPIED {
        return false;
    }
    let source_amount = game.effects.get(source).magnitude;
    let mut cursor = game.map.cell(position).floor_items;
    while let Some(item) = cursor {
        cursor = game.items.get(item).next;
        if let Some(burning) = game
            .effects
            .find_by_kind(game.items.get(item).effects, EFFECT_BURNING)
        {
            if services.random_below(PERCENT_ROLL_FACES)
                < source_amount.wrapping_mul(EXTINGUISH_SCALE)
            {
                detach_item_record(state, game, item, burning);
                if coordinate_visible(game, services, position) {
                    services.write_message_line("the fire is extinguished");
                }
            }
        }
    }
    let field = make_record(
        state,
        game,
        EFFECT_MAP_FIELD,
        0,
        source_amount,
        TAG_ARRIVAL,
        HANDLER_MAP_FIELD,
    );
    game.effects
        .get_mut(field)
        .flags
        .insert(RECORD_RUN_CONTINUES);
    let packed_position =
        (GameInt::from(position.row) << PACKED_ROW_SHIFT) | GameInt::from(position.column);
    let position_record = make_record(
        state,
        game,
        EFFECT_FIELD_POSITION,
        0,
        packed_position,
        TAG_NONE,
        HANDLER_NONE,
    );
    game.effects
        .get_mut(position_record)
        .flags
        .insert(RECORD_RUN_CONTINUES);
    insert_node_after(game, field, position_record);
    let upkeep = make_record(
        state,
        game,
        EFFECT_FIELD_UPKEEP,
        0,
        UPKEEP_MAGNITUDE,
        TAG_FIELD_UPKEEP,
        HANDLER_FIELD_UPKEEP,
    );
    insert_node_after(game, position_record, upkeep);
    add_node_chain_to_cell(game, position, field);
    if let Some(actor) = game.map.cell(position).actor {
        StatGameServices::apply_pool_immersion(services, game, actor, field);
    }
    false
}

/// Implement the recovered noticing roll operation.
/// C: `statall.c::noticing_roll`.
// @c-function noticing_roll
pub fn noticing_roll(game: &GameState, position: Position) -> GameInt {
    const FIRST_DEPTH: GameInt = 7;
    const SECOND_DEPTH: GameInt = 12;
    const THIRD_DEPTH: GameInt = 17;
    let light = game
        .effects
        .find_by_kind(game.map.cell(position).effects, EFFECT_CELL_LIGHT)
        .map_or(0, |effect| game.effects.get(effect).magnitude);
    let depth_score = if game.dungeon_level < FIRST_DEPTH {
        100
    } else if game.dungeon_level < SECOND_DEPTH {
        75
    } else if game.dungeon_level < THIRD_DEPTH {
        50
    } else {
        25
    };
    light.wrapping_add(depth_score)
}

/// Apply rank gated focus link using the recovered rules.
/// C: `statall.c::apply_rank_gated_focus_link`.
// @c-function apply_rank_gated_focus_link
pub fn apply_rank_gated_focus_link(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Option<Id<Actor>>,
    effect: Id<EffectRecord>,
) -> bool {
    const WARY_MINIMUM: u8 = 6;
    const TIMID_MAXIMUM: u8 = 3;
    let Some(actor) = actor else {
        return false;
    };
    let focus = game
        .focus_actor
        .expect("detection requires the focus actor");
    if focus == actor {
        return false;
    }
    let effect_kind = game.effects.get(effect).kind;
    let temperament = game.actors.get(actor).disposition.temperament();
    let detected = (effect_kind == EFFECT_WARY_DETECTION && temperament >= WARY_MINIMUM)
        || (effect_kind == EFFECT_TIMID_DETECTION && temperament <= TIMID_MAXIMUM);
    if !detected {
        return false;
    }
    if game.focus_actor == game.hero {
        let variant = usize::from(effect_kind & MASTER_VARIANT_INDEX_MASK);
        let condition = game.type_catalog.actions[variant].condition_text.clone();
        let name = describe_actor(game, services, actor);
        services.write_message_line(&format!("You detect the {condition} {name}"));
        let position = game.actors.get(actor).position;
        if CellGameServices::position_is_in_view(services, game, position) {
            blink_map_position(game, services, b'+', position);
        }
    } else if game.actors.get(focus).quarry.is_none() {
        game.actors.get_mut(focus).quarry = Some(actor);
    }
    false
}

/// Create sensitivity using the recovered rules.
/// C: `statall.c::create_sensitivity`.
// @c-function create_sensitivity
pub fn create_sensitivity(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const DURATION: GameInt = 30;
    const EXPIRY_CALLBACK: GameInt = 142;
    let definition_index = usize::from(game.effects.get(source).kind & MASTER_VARIANT_INDEX_MASK);
    let definition = game.type_catalog.actions[definition_index].clone();
    let effect = prepend_actor_effect(
        pool(state),
        game,
        actor,
        EffectRecord {
            kind: definition.effect_kind as GameWord,
            magnitude: game.effects.get(source).magnitude,
            tag: TAG_ENTITY_ARRIVAL,
            handler: HANDLER_SENSITIVITY,
            ..EffectRecord::default()
        },
    );
    schedule_actor_effect_expiry(game, actor, effect, DURATION, EXPIRY_CALLBACK);
    if game.hero == Some(actor) {
        services.write_message_line(&format!(
            "you are sensitive to {}",
            definition.condition_text
        ));
    }
    true
}

/// Apply two operations using the recovered rules.
/// C: `statall.c::apply_two_operations`.
// @c-function apply_two_operations
pub fn apply_two_operations(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    owner: Id<Item>,
    run: Id<EffectRecord>,
) -> bool {
    apply_light(state, game, services, owner, run);
    detach_item_record(state, game, owner, run);
    false
}

/// Apply light using the recovered rules.
/// C: `statall.c::apply_light`.
// @c-function apply_light
pub fn apply_light(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    item: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    const AMOUNT_DIVISOR: GameInt = 10;
    const AMOUNT_BASE: GameInt = 1;
    const MAGNITUDE_MULTIPLIER: GameInt = 25;
    const DURATION_PER_AMOUNT: GameInt = 200;
    const ARRIVAL_HANDLER: GameInt = 108;
    const DEPARTURE_HANDLER: GameInt = 109;
    const EXPIRY_CALLBACK: GameInt = 146;
    let source_record = game.effects.get(source).clone();
    let definition_index = usize::from(source_record.kind & MASTER_VARIANT_INDEX_MASK);
    let definition = game.type_catalog.actions[definition_index].clone();
    let magnitude =
        (source_record.magnitude / AMOUNT_DIVISOR + AMOUNT_BASE).wrapping_mul(MAGNITUDE_MULTIPLIER);
    let arrival = attach_item_effect(
        game,
        item,
        definition.effect_kind as GameWord,
        0,
        magnitude,
        TAG_ENTITY_ARRIVAL,
        ARRIVAL_HANDLER,
    );
    game.effects
        .get_mut(arrival)
        .flags
        .replace(RECORD_RUN_CONTINUES);
    let leaving = make_record(
        state,
        game,
        definition.effect_kind as GameWord,
        0,
        magnitude,
        TAG_DEPARTURE,
        DEPARTURE_HANDLER,
    );
    insert_node_after(game, arrival, leaving);
    let position = game.items.get(item).position();
    if CellGameServices::position_is_in_view(services, game, position)
        && coordinate_visible(game, services, position)
    {
        services.write_message_line(&format!("you see the light {}", definition.condition_text));
    }
    apply_effect_at_compact_position(game, services, item, arrival);
    let delay = definition
        .expiry
        .duration_scale()
        .wrapping_add(source_record.magnitude.wrapping_mul(DURATION_PER_AMOUNT));
    schedule_item_effect_expiry(game, item, arrival, delay, EXPIRY_CALLBACK);
    false
}

/// Report visible effect using the recovered rules.
/// C: `statall.c::report_visible_effect`.
// @c-function report_visible_effect
pub fn report_visible_effect(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    item: Option<Id<Item>>,
    effect: Id<EffectRecord>,
) -> bool {
    let Some(item) = item else {
        return true;
    };
    let position = game.items.get(item).position();
    if item_is_freed(game, item)
        || effect_is_freed(game, effect)
        || position.row == 0
        || position.column == 0
    {
        return true;
    }
    if coordinate_visible(game, services, position) {
        let prefix = match game.effects.get(effect).kind {
            EFFECT_ITEM_LIGHT => "the light from the",
            EFFECT_ITEM_DARKNESS => "the darkness from the",
            _ => "",
        };
        let name = format_item_display_name(game, services, item);
        services.write_message_line(&format!("{prefix}{name} goes out!"));
    }
    StatGameServices::run_leaving_handlers(services, game, item, effect);
    true
}

fn change_cell_light(
    state: &mut StatState,
    game: &mut GameState,
    source: Id<EffectRecord>,
    position: Position,
    polarity: GameInt,
) -> bool {
    game.map.cell_mut(position).screen.display_dirty = true;
    let amount = game.effects.get(source).magnitude.wrapping_mul(polarity);
    if let Some(light) = game
        .effects
        .find_by_kind(game.map.cell(position).effects, EFFECT_CELL_LIGHT)
    {
        game.effects.get_mut(light).magnitude =
            game.effects.get(light).magnitude.wrapping_add(amount);
    } else {
        let light = make_record(
            state,
            game,
            EFFECT_CELL_LIGHT,
            0,
            amount,
            TAG_NONE,
            HANDLER_NONE,
        );
        add_node_chain_to_cell(game, position, light);
    }
    true
}

/// Add cell light using the recovered rules.
/// C: `statall.c::add_cell_light`.
// @c-function add_cell_light
pub fn add_cell_light(
    state: &mut StatState,
    game: &mut GameState,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    change_cell_light(state, game, source, position, 1)
}

/// Implement the recovered subtract cell light operation.
/// C: `statall.c::subtract_cell_light`.
// @c-function subtract_cell_light
pub fn subtract_cell_light(
    state: &mut StatState,
    game: &mut GameState,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    change_cell_light(state, game, source, position, -1)
}

/// Apply cell silence using the recovered rules.
/// C: `statall.c::apply_cell_silence`.
// @c-function apply_cell_silence
pub fn apply_cell_silence(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    if game
        .effects
        .find_by_kind(game.map.cell(position).effects, EFFECT_SILENCING_FIELD)
        .is_some()
    {
        return true;
    }
    let effect = make_record(
        state,
        game,
        EFFECT_SILENCING_FIELD,
        0,
        game.effects.get(source).magnitude,
        TAG_NONE,
        HANDLER_NONE,
    );
    add_node_chain_to_cell(game, position, effect);
    if let Some(actor) = game
        .map
        .cell(position)
        .actor
        .filter(|actor| Some(*actor) == game.hero)
    {
        services.write_message_line("you are silenced!");
        if game
            .actors
            .get(actor)
            .state_flags
            .contains(ActorStateFlags::CASTING)
        {
            game.actors
                .get_mut(actor)
                .state_flags
                .set_exclusive_mode(ActorStateFlags::HUNTING);
            services.write_message_line("the spellcast is muffled!");
        }
    }
    true
}

/// Add high level value using the recovered rules.
/// C: `statall.c::add_high_level_value`.
// @c-function add_high_level_value
pub fn add_high_level_value(
    game: &GameState,
    services: &mut impl StatGameServices,
    candidate: Id<Actor>,
    record: Id<EffectRecord>,
    running_total: GameInt,
) -> GameInt {
    const WARY_MINIMUM: u8 = 6;
    let focus = game
        .focus_actor
        .expect("protection total requires the focus actor");
    if game.actors.get(focus).disposition.temperament() >= WARY_MINIMUM {
        if game.hero == Some(candidate) {
            services.write_message_line("you feel protected");
        }
        running_total.wrapping_add(game.effects.get(record).magnitude)
    } else {
        running_total
    }
}

/// Add low level value using the recovered rules.
/// C: `statall.c::add_low_level_value`.
// @c-function add_low_level_value
pub fn add_low_level_value(
    game: &GameState,
    services: &mut impl StatGameServices,
    candidate: Id<Actor>,
    record: Id<EffectRecord>,
    running_total: GameInt,
) -> GameInt {
    const LOW_MAXIMUM: u8 = 3;
    let focus = game
        .focus_actor
        .expect("protection total requires the focus actor");
    if game.actors.get(focus).disposition.temperament() <= LOW_MAXIMUM {
        if game.hero == Some(candidate) {
            services.write_message_line("you feel protected");
        }
        running_total.wrapping_add(game.effects.get(record).magnitude)
    } else {
        running_total
    }
}

/// Apply protection using the recovered rules.
/// C: `statall.c::apply_protection`.
// @c-function apply_protection
pub fn apply_protection(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const PENALTY_MULTIPLIER: GameInt = -2;
    const DURATION_PER_AMOUNT: GameInt = 6;
    const EXPIRY_CALLBACK: GameInt = 142;
    let source_record = game.effects.get(source).clone();
    let definition_index = usize::from(source_record.kind & MASTER_VARIANT_INDEX_MASK);
    let definition = game.type_catalog.actions[definition_index].clone();
    let kind = definition.effect_kind as GameWord;
    let penalty = prepend_actor_effect(
        pool(state),
        game,
        actor,
        EffectRecord {
            kind,
            magnitude: source_record.magnitude.wrapping_mul(PENALTY_MULTIPLIER),
            tag: TAG_TARGET_TO_HIT_MODIFIER,
            handler: definition.created_record_handler,
            flags: EffectFlags(RECORD_RUN_CONTINUES),
            ..EffectRecord::default()
        },
    );
    schedule_actor_effect_expiry(
        game,
        actor,
        penalty,
        source_record.magnitude.wrapping_mul(DURATION_PER_AMOUNT),
        EXPIRY_CALLBACK,
    );
    let bonus = make_record(
        state,
        game,
        kind,
        0,
        source_record.magnitude.wrapping_shl(1),
        TAG_EFFECT_PROTECTION,
        definition.created_record_handler,
    );
    insert_node_after(game, penalty, bonus);
    blink_map_position(game, services, b'+', game.actors.get(actor).position);
    if game.hero == Some(actor) {
        services.write_message_line("you are protected");
    } else {
        let name = describe_actor(game, services, actor);
        services.write_message_line(&format!("the {name} is protected"));
    }
    true
}

/// Apply actor linked effects using the recovered rules.
/// C: `statall.c::apply_actor_linked_effects`.
// @c-function apply_actor_linked_effects
pub fn apply_actor_linked_effects(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    item: Id<Item>,
) -> bool {
    if let Some(effect) = game
        .effects
        .find_by_kind(game.items.get(item).effects, EFFECT_POISON_SOURCE)
    {
        detach_item_record(state, game, item, effect);
        if game.focus_actor == game.hero {
            services.write_message_line("it is less poisoned");
        }
    }
    if let Some(effect) = game
        .effects
        .find_by_kind(game.items.get(item).effects, EFFECT_SPOILED_ITEM)
    {
        detach_item_record(state, game, item, effect);
        if game.focus_actor == game.hero {
            services.write_message_line("it is less spoiled");
        }
    }
    if let Some(effect) = game
        .effects
        .find_by_kind(game.items.get(item).effects, EFFECT_POISON_FINISHER)
    {
        game.effects.get_mut(effect).kind = EFFECT_POISONED_ITEM;
        finish_item_poisoning(state, game, item, effect);
        detach_item_record(state, game, item, effect);
        let companion = game
            .effects
            .find_by_kind(game.items.get(item).effects, EFFECT_POISON_ITEM_COMPANION)
            .expect("poison finisher has its companion effect");
        detach_item_record(state, game, item, companion);
    }
    if game.focus_actor == game.hero {
        services.write_message_line("item is now pure");
    }
    true
}

/// Implement the recovered drain positioned actor operation.
/// C: `statall.c::drain_positioned_actor`.
// @c-function drain_positioned_actor
pub fn drain_positioned_actor(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    position_item: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    let position = game.items.get(position_item).position();
    let Some(actor) = game.map.cell(position).actor else {
        services.write_message_line("sd1");
        return false;
    };
    services.write_message_line(if game.hero == Some(actor) {
        "you ate the spoiled food!"
    } else {
        "it ate the spoiled food!"
    });
    let damage = WorldGameServices::roll_dice_total(services, 1, 1, 10);
    game.actors.get_mut(actor).stats.hit_points =
        game.actors.get(actor).stats.hit_points.wrapping_sub(damage);
    if game.actors.get(actor).stats.hit_points < 0 {
        destroy_actor(pool(state), game, services, actor);
        return true;
    }
    if game.effects.get(source).magnitude > GameInt::from(game.actors.get(actor).level) {
        apply_poison_damage(state, game, services, actor, source);
    }
    false
}

/// Create poison effects using the recovered rules.
/// C: `statall.c::create_poison_effects`.
// @c-function create_poison_effects
pub fn create_poison_effects(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    owner: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    const PRIMARY_HANDLER: GameInt = 164;
    const LINKED_HANDLER: GameInt = 57;
    let magnitude = game.effects.get(source).magnitude;
    let primary = attach_item_effect(
        game,
        owner,
        EFFECT_POISON,
        0,
        magnitude,
        TAG_ITEM_USE,
        PRIMARY_HANDLER,
    );
    game.effects
        .get_mut(primary)
        .flags
        .replace(RECORD_RUN_CONTINUES);
    let linked = make_record(
        state,
        game,
        EFFECT_POISON,
        0,
        magnitude,
        TAG_ITEM_IMPACT,
        LINKED_HANDLER,
    );
    insert_node_after(game, primary, linked);
    services.write_message_line("it is poisoned");
    false
}

/// Apply action at position using the recovered rules.
/// C: `statall.c::apply_action_at_position`.
// @c-function apply_action_at_position
pub fn apply_action_at_position(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    item: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    let Some(actor) = game.map.cell(game.items.get(item).position()).actor else {
        services.write_message_line("ap1");
        return false;
    };
    apply_poison_damage(state, game, services, actor, source)
}

/// Apply poison using the recovered rules.
/// C: `statall.c::apply_poison`.
// @c-function apply_poison
pub fn apply_poison(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const STRENGTH_DIVISOR: GameInt = 3;
    const DURATION_PER_STRENGTH: GameInt = 10;
    const POISON_HANDLER: GameInt = 38;
    const EXPIRY_CALLBACK: GameInt = 142;
    if game.hero == Some(actor) {
        services.write_message_line("you are poisoned");
        if game
            .effects
            .find_by_kind(game.actors.get(actor).effects, EFFECT_POISON_RESISTANCE)
            .is_some()
        {
            services.write_message_line("you resist the poison");
            return true;
        }
    } else {
        services.write_message_line("it is poisoned");
        if game
            .effects
            .find_by_kind(game.actors.get(actor).effects, EFFECT_POISON_RESISTANCE)
            .is_some()
        {
            services.write_message_line("it resists the poison");
            return true;
        }
    }
    let magnitude = game.effects.get(source).magnitude / STRENGTH_DIVISOR + 1;
    let poison = prepend_actor_effect(
        pool(state),
        game,
        actor,
        EffectRecord {
            kind: EFFECT_POISON,
            magnitude,
            tag: TAG_PRE_ACTION_PHASE,
            handler: POISON_HANDLER,
            ..EffectRecord::default()
        },
    );
    schedule_actor_effect_expiry(
        game,
        actor,
        poison,
        magnitude.wrapping_mul(DURATION_PER_STRENGTH),
        EXPIRY_CALLBACK,
    );
    true
}

/// Implement the recovered cure poison operation.
/// C: `statall.c::cure_poison`.
// @c-function cure_poison
pub fn cure_poison(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    let mut remaining = game.effects.get(source).magnitude;
    while let Some(poison) = game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EFFECT_POISON)
    {
        if remaining <= 0 {
            break;
        }
        let magnitude = game.effects.get(poison).magnitude;
        if magnitude.wrapping_sub(remaining) <= 0 {
            remaining = remaining.wrapping_sub(magnitude);
            detach_actor_record(state, game, actor, poison);
            if game.hero == Some(actor) {
                services.write_message_line("you are cured!");
            } else if actor_visible(game, services, actor) {
                services.write_message_line("it is cured");
            }
        } else {
            services.write_message_line("the poison is reduced");
            game.effects.get_mut(poison).magnitude = magnitude.wrapping_sub(remaining);
            break;
        }
    }
    true
}

/// Apply poison damage using the recovered rules.
/// C: `statall.c::apply_poison_damage`.
// @c-function apply_poison_damage
pub fn apply_poison_damage(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const NONHERO_RESISTANCE_MULTIPLIER: GameInt = 3;
    const MAXIMUM_RESISTANCE: GameInt = 100;
    const STRENGTH_DIVISOR: GameInt = 5;
    const DAMAGE_DIE_FACES: GameInt = 3;
    const REMINDER_ROLL: GameInt = 20;
    const REMINDER_LIMIT: GameInt = 7;
    if actor_is_gone(game, actor) {
        return true;
    }
    let mut resistance = count_effect_amount(game, actor, EFFECT_POISON_RESISTANCE);
    if game.hero != Some(actor) {
        resistance = resistance.wrapping_mul(NONHERO_RESISTANCE_MULTIPLIER);
    }
    resistance = resistance.min(MAXIMUM_RESISTANCE);
    if resistance != 0 && services.random_below(PERCENT_ROLL_FACES) < resistance {
        if game.hero == Some(actor) {
            services.write_message_line("you resist the poison");
        }
        return false;
    }
    let count = game.effects.get(source).magnitude / STRENGTH_DIVISOR + 1;
    let raw_damage = WorldGameServices::roll_dice_total(services, 1, count, DAMAGE_DIE_FACES);
    let damage = raw_damage.wrapping_mul(MAXIMUM_RESISTANCE - resistance) / MAXIMUM_RESISTANCE;
    game.actors.get_mut(actor).stats.hit_points =
        game.actors.get(actor).stats.hit_points.wrapping_sub(damage);
    if game.hero == Some(actor) && services.random_below(REMINDER_ROLL) < REMINDER_LIMIT {
        SoundSink::play_sound_effect(services, SoundEffect::PairsRepeated);
        services.write_message_line("you are still poisoned!");
    }
    if game.actors.get(actor).stats.hit_points < 0 {
        if game.hero == Some(actor) {
            services.write_message_line("you die due to poison");
        } else if actor_visible(game, services, actor) {
            services.write_message_line("it dies due to poison");
        }
        destroy_actor(pool(state), game, services, actor);
        return true;
    }
    false
}

/// Finish item poisoning using the recovered rules.
/// C: `statall.c::finish_item_poisoning`.
// @c-function finish_item_poisoning
pub fn finish_item_poisoning(
    state: &mut StatState,
    game: &mut GameState,
    owner: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    let definition_index = usize::from(game.effects.get(source).kind & MASTER_VARIANT_INDEX_MASK);
    let definition = game.type_catalog.actions[definition_index].clone();
    let effect_kind = definition.effect_kind as GameWord;
    if game
        .effects
        .find_by_kind(game.items.get(owner).effects, effect_kind)
        .is_some()
    {
        return false;
    }
    let poison = attach_item_effect(
        game,
        owner,
        effect_kind,
        0,
        game.effects.get(source).magnitude,
        definition.applicability.clear_mask(),
        definition.on_creature_handler,
    );
    game.effects
        .get_mut(poison)
        .flags
        .replace(RECORD_RUN_CONTINUES);
    let marker = make_record(
        state,
        game,
        EFFECT_POISON_VARIANT_MARKER,
        0,
        1,
        definition_index as GameWord,
        HANDLER_NONE,
    );
    insert_node_after(game, poison, marker);
    true
}

/// Implement the recovered poison item operation.
/// C: `statall.c::poison_item`.
// @c-function poison_item
pub fn poison_item(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    owner: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    create_poison_effects(state, game, services, owner, source);
    create_record_effect(game, owner, source);
    game.effects.get_mut(source).kind = EFFECT_POISONED_ITEM;
    finish_item_poisoning(state, game, owner, source);
    if let Some(companion) = game
        .effects
        .find_by_kind(game.items.get(owner).effects, EFFECT_POISON_ITEM_COMPANION)
    {
        detach_item_record(state, game, owner, companion);
    }
    services.write_message_line("item is now poisoned, spoiled, and unholy ");
    false
}

/// Implement the recovered reduce fear operation.
/// C: `statall.c::reduce_fear`.
// @c-function reduce_fear
pub fn reduce_fear(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    let source_amount = game.effects.get(source).magnitude;
    let mut remaining = source_amount;
    let mut record = game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EFFECT_FEAR);
    while let Some(fear) = record.filter(|_| remaining > 0) {
        remaining = remaining.wrapping_sub(game.effects.get(fear).magnitude);
        if remaining >= 0 {
            detach_actor_record(state, game, actor, fear);
            record = game
                .effects
                .find_by_kind(game.actors.get(actor).effects, EFFECT_FEAR);
        } else {
            // Preserve the recovered partial-consumption rule: it subtracts
            // the original source amount, not the negative remainder.
            game.effects.get_mut(fear).magnitude =
                game.effects.get(fear).magnitude.wrapping_sub(source_amount);
            break;
        }
    }
    services.write_message_line(if record.is_none() {
        "you are not afraid"
    } else {
        "you are less afraid"
    });
    false
}

/// Implement the recovered resist fear operation.
/// C: `statall.c::resist_fear`.
// @c-function resist_fear
pub fn resist_fear(
    game: &GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    modifier: GameInt,
) -> bool {
    let resistance = count_effect_amount(game, actor, EFFECT_FEAR_RESISTANCE)
        .wrapping_add(GameInt::from(game.actors.get(actor).level));
    if services
        .random_below(PERCENT_ROLL_FACES)
        .wrapping_add(modifier)
        >= resistance
    {
        return false;
    }
    if game.hero != Some(actor) && !actor_visible(game, services, actor) {
        return true;
    }
    let subject = if game.hero == Some(actor) {
        "you are"
    } else {
        "it is"
    };
    services.write_message_line(&format!("{subject} really scared, but resist running"));
    true
}

/// Apply fear using the recovered rules.
/// C: `statall.c::apply_fear`.
// @c-function apply_fear
pub fn apply_fear(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const DURATION_PER_POINT: GameInt = 3;
    const FLEE_THRESHOLD: GameInt = 75;
    const EXPIRY_CALLBACK: GameInt = 142;
    if !resist_fear(game, services, actor, 0) {
        let amount = game.effects.get(source).magnitude;
        let fear = prepend_actor_effect(
            pool(state),
            game,
            actor,
            EffectRecord {
                kind: EFFECT_FEAR,
                magnitude: amount,
                ..EffectRecord::default()
            },
        );
        schedule_actor_effect_expiry(
            game,
            actor,
            fear,
            amount.wrapping_mul(DURATION_PER_POINT),
            EXPIRY_CALLBACK,
        );
        if game.hero == Some(actor) || actor_visible(game, services, actor) {
            let subject = if game.hero == Some(actor) {
                "you are"
            } else {
                "it is"
            };
            services.write_message_line(&format!("{subject} more afraid"));
        }
        if count_effect_amount(game, actor, EFFECT_FEAR) > FLEE_THRESHOLD
            && game
                .effects
                .find_by_kind(game.actors.get(actor).effects, EFFECT_FLEE_ACTION)
                .is_none()
        {
            create_directional_fear_action(state, game, services, actor, source);
        }
    } else if game.hero == Some(actor) {
        services.write_message_line("you feel courageous");
    }
    true
}

fn position_in_bounds(row: GameInt, column: GameInt) -> bool {
    (1..=98).contains(&row) && (1..=48).contains(&column)
}

fn distant_position(
    game: &GameState,
    services: &mut impl StatGameServices,
    old: Position,
    row_roll_faces: GameInt,
    column_roll_faces: GameInt,
) -> Position {
    const MINIMUM_AXIS_DISTANCE: GameInt = 10;
    loop {
        let row = services.random_below(row_roll_faces) + 1;
        let column = services.random_below(column_roll_faces) + 1;
        if (row - GameInt::from(old.row)).abs() >= MINIMUM_AXIS_DISTANCE
            && (column - GameInt::from(old.column)).abs() >= MINIMUM_AXIS_DISTANCE
            && position_in_bounds(row, column)
            && cell_accepts_object(game, row, column)
        {
            return Position::new(row as u8, column as u8);
        }
    }
}

/// Implement the recovered relocate feature distant operation.
/// C: `statall.c::relocate_feature_distant`.
// @c-function relocate_feature_distant
pub fn relocate_feature_distant(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    feature: Id<Item>,
) -> bool {
    let old = game.items.get(feature).position();
    SoundSink::play_sound_effect(services, SoundEffect::PairsDescending);
    detach_object_chain(game, services, feature);
    game.map.cell_mut(old).screen.display_dirty = true;
    let destination = distant_position(game, services, old, 98, 48);
    place_on_map(game, services, Some(destination), Some(feature));
    false
}

/// Implement the recovered relocate actor operation.
/// C: `statall.c::relocate_actor`.
// @c-function relocate_actor
pub fn relocate_actor(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
) -> bool {
    const VIEW_MARGIN: GameInt = 0;
    let controlled = game.focus_actor == Some(actor)
        && game.hero == Some(actor)
        && game
            .effects
            .find_by_kind(game.actors.get(actor).effects, EFFECT_GROUP_TELEPORT)
            .is_some();
    let mut destination = None;
    if controlled {
        services.write_message_line("teleport to where? (hit any key)");
        services.read_key_code();
        let selected = pick_map_target(game, services, actor)
            .unwrap_or_else(|| game.actors.get(actor).position);
        if cell_accepts_object(
            game,
            GameInt::from(selected.row),
            GameInt::from(selected.column),
        ) {
            SoundSink::play_sound_effect(services, SoundEffect::PairsDescending);
            detach_actor_from_cell(game, services, actor);
            destination = Some(selected);
        } else {
            services.write_message_line("sorry...");
        }
    }
    if destination.is_none() {
        let old = game.actors.get(actor).position;
        SoundSink::play_sound_effect(services, SoundEffect::PairsDescending);
        detach_actor_from_cell(game, services, actor);
        if game.hero == Some(actor) {
            services.write_message_line("you teleport away");
        }
        game.map.cell_mut(old).screen.display_dirty = true;
        destination = Some(distant_position(game, services, old, 97, 47));
    }
    game.actors
        .get_mut(actor)
        .modes
        .remove(ActorModes::SHOP_RESTRICTED);
    place_cell_payload(game, services, destination, actor);
    if game.hero == Some(actor) {
        if !services.record_is_in_view(game, actor) {
            services.adjust_view_after_forced_move(game, actor, VIEW_MARGIN);
        }
        refresh_actor_view_edges(game, services, actor);
    }
    true
}

/// Implement the recovered phase actor away operation.
/// C: `statall.c::phase_actor_away`.
// @c-function phase_actor_away
pub fn phase_actor_away(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
) -> bool {
    const MAXIMUM_AXIS_DISTANCE: GameInt = 10;
    const ROW_ROLL_FACES: GameInt = 100;
    const COLUMN_ROLL_FACES: GameInt = 50;
    let old = game.actors.get(actor).position;
    SoundSink::play_sound_effect(services, SoundEffect::PairsDescending);
    detach_actor_from_cell(game, services, actor);
    if game.hero == Some(actor) {
        services.write_message_line("you phase away");
    }
    game.map.cell_mut(old).screen.display_dirty = true;
    let destination = loop {
        let row = services.random_below(ROW_ROLL_FACES);
        let column = services.random_below(COLUMN_ROLL_FACES);
        if (row - GameInt::from(old.row)).abs() <= MAXIMUM_AXIS_DISTANCE
            && (column - GameInt::from(old.column)).abs() <= MAXIMUM_AXIS_DISTANCE
            && position_in_bounds(row, column)
            && cell_accepts_object(game, row, column)
        {
            break Position::new(row as u8, column as u8);
        }
    };
    game.actors
        .get_mut(actor)
        .modes
        .remove(ActorModes::SHOP_RESTRICTED);
    place_cell_payload(game, services, Some(destination), actor);
    if game.hero == Some(actor) {
        if !services.record_is_in_view(game, actor) {
            services.adjust_view_after_forced_move(game, actor, 0);
        }
        refresh_actor_view_edges(game, services, actor);
    }
    true
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{ActionApplicability, ActionDefinition, MapGrid};

    fn mapped_game() -> GameState {
        GameState {
            map: MapGrid::new(100, 50),
            ..GameState::default()
        }
    }

    #[test]
    fn make_prepend_and_insert_preserve_the_intrusive_effect_chain() {
        let mut state = StatState::default();
        let mut game = mapped_game();
        let actor = game.actors.insert(Actor::default());
        let old_head = make_record(&mut state, &mut game, 90, 0, 4, 8, 0);
        prepend_effect_node(&mut game, actor, old_head);
        let first = make_record(&mut state, &mut game, 91, 2, 6, 9, 3);
        prepend_effect_node(&mut game, actor, first);
        let second = make_record(&mut state, &mut game, 92, 0, 7, 10, 0);
        insert_node_after(&mut game, first, second);

        assert_eq!(game.actors.get(actor).effects, Some(first));
        assert_eq!(game.effects.get(first).next, Some(second));
        assert_eq!(game.effects.get(second).previous, Some(first));
        assert_eq!(game.effects.get(second).next, Some(old_head));
        assert_eq!(game.effects.get(old_head).previous, Some(second));
        assert_eq!(record_value_plus(&game, second, 5), 12);
    }

    #[test]
    fn cell_light_uses_a_semantic_cell_record_and_signed_updates() {
        let mut state = StatState::default();
        let mut game = mapped_game();
        let position = Position::new(20, 10);
        let source = make_record(&mut state, &mut game, 1, 0, 30, 0, 0);

        assert!(add_cell_light(&mut state, &mut game, source, position));
        let light = game.map.cell(position).effects.unwrap();
        assert_eq!(game.effects.get(light).kind, EFFECT_CELL_LIGHT);
        assert_eq!(game.effects.get(light).magnitude, 30);
        assert!(subtract_cell_light(&mut state, &mut game, source, position));
        assert_eq!(game.effects.get(light).magnitude, 0);
        assert!(game.map.cell(position).screen.display_dirty);
    }

    #[test]
    fn noticing_roll_combines_the_first_light_record_with_depth_band() {
        let mut state = StatState::default();
        let mut game = mapped_game();
        let position = Position::new(12, 8);
        let light = make_record(&mut state, &mut game, EFFECT_CELL_LIGHT, 0, -15, 0, 0);
        add_node_chain_to_cell(&mut game, position, light);

        game.dungeon_level = 6;
        assert_eq!(noticing_roll(&game, position), 85);
        game.dungeon_level = 12;
        assert_eq!(noticing_roll(&game, position), 35);
        game.dungeon_level = 20;
        assert_eq!(noticing_roll(&game, position), 10);
    }

    #[test]
    fn item_poison_finisher_uses_structured_action_definition_fields() {
        let mut state = StatState::default();
        let mut game = mapped_game();
        game.type_catalog.actions.push(ActionDefinition {
            effect_kind: 222,
            applicability: ActionApplicability::ClearMask(1_026),
            on_creature_handler: 57,
            ..ActionDefinition::default()
        });
        let item = game.items.insert(Item::default());
        let source = make_record(&mut state, &mut game, MASTER_VARIANT_MARK, 0, 19, 0, 0);

        assert!(finish_item_poisoning(&mut state, &mut game, item, source));
        let poison = game.items.get(item).effects.unwrap();
        let marker = game.effects.get(poison).next.unwrap();
        assert_eq!(game.effects.get(poison).kind, 222);
        assert_eq!(game.effects.get(poison).magnitude, 19);
        assert_eq!(game.effects.get(poison).tag, 1_026);
        assert_eq!(game.effects.get(poison).handler, 57);
        assert_eq!(game.effects.get(marker).kind, EFFECT_POISON_VARIANT_MARKER);
        assert_eq!(game.effects.get(marker).tag, 0);
    }
}
