//! Direct translation of `recomp/source/statall.c`.
//!
//! This translation unit owns persistent actor status, poison and fear,
//! square light/field records, and teleportation. The native model uses
//! typed arena identities and semantic map cells; no segmented pointer or
//! byte-offset representation crosses into gameplay code.

use crate::actorsys::{destroy_actor, ActorGameServices};
use crate::catalog_symbols::{ActionId, EffectKindId, EffectTagId};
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
    action_definition_from_record_kind, Actor, ActorAttribute, ActorModes, ActorSpeciesKind,
    ActorStateFlags, Direction, EffectFlags, EffectRecord, EventCallback, EventRecord, GameInt,
    GameState, GameWord, Id, Item, ItemFlags, Position, TerrainKind,
};
use crate::navall::{direction_from_delta, direction_from_roll};
use crate::platform::{SoundEffect, SoundSink};
use crate::poolmem::allocate_pool_record;
use crate::runtime::dispatch::DefinitionHandler;
use crate::typeall::{apply_effect_at_compact_position, refresh_actor_view_edges};
use crate::worldsys::{
    attach_item_effect, format_item_display_name, manufacture_item, ItemManufactureRequest,
    WorldGameServices,
};

const PERCENT_ROLL_FACES: GameInt = 100;
const COMPASS_ROLL_FACES: GameInt = 9;
const COMPASS_CENTER: GameInt = 5;

#[derive(Clone, Debug, Default, serde::Deserialize, serde::Serialize)]
/// Persistent state for stat operations.
pub struct StatState {
    /// Nested combat/item/command state used by status-effect handlers.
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
    callback: EventCallback,
) {
    let event = game.event_records.insert(EventRecord {
        due_tick: game.game_clock.wrapping_add(delay),
        callback,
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
    callback: EventCallback,
) {
    let event = game.event_records.insert(EventRecord {
        due_tick: game.game_clock.wrapping_add(delay),
        callback,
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

/// Roll d100 against the actor's spell resistance: the sum of every
/// effect tagged 0x412 (protection) or 0x40e, plus its 0x41b effect
/// total scaled by the fourth base stat.  find_record_by_tag searches
/// the tag word at +0x0e.  Returns nonzero when the actor resists.
/// C: `statall.c::effect_resistance_succeeds`.
// @c-function effect_resistance_succeeds
pub fn effect_resistance_succeeds(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
) -> bool {
    let mut resistance = 0i16;
    for selected_tag in [
        EffectTagId::EffectProtection.id(),
        EffectTagId::TouchResistance.id(),
    ] {
        let mut cursor = game.actors.get(actor).effects;
        while let Some(effect) = cursor {
            let record = game.effects.get(effect);
            if record.tag == selected_tag {
                resistance = resistance.wrapping_add(record.magnitude);
            }
            cursor = record.next;
        }
    }
    let intelligence = GameInt::from(
        game.actors.get(actor).stats.base_stats[ActorAttribute::Intelligence.index()],
    );
    let total = total_actor_effect(
        game,
        services,
        actor,
        EffectKindId::ResistanceStat.id(),
        intelligence,
    );
    services.random_below(PERCENT_ROLL_FACES) < total.wrapping_add(resistance)
}

/// Allocate and initialize one detached effect record.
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

/// Attach an item-use action effect carrying the
/// source record's magnitude.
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
        EffectKindId::SpoiledItem.id(),
        0,
        magnitude,
        EffectTagId::ItemUse.id(),
        DefinitionHandler::DrainPositionedActor.id(),
    );
    false
}

/// Definition-handler wrapper: dispatch the item action for the acting
/// creature (DGROUP+0x135, 0x406A5); the target words pushed by the
/// dispatch are unread, the item pointer words are forwarded.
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

/// Effect-total callback (image 0x21C84): add the record's magnitude to
/// the running total.  The candidate the total is being computed for
/// arrives as a far-pointer word pair and is not read.
/// C: `statall.c::record_value_plus`.
// @c-function record_value_plus
pub fn record_value_plus(
    game: &GameState,
    record: Id<EffectRecord>,
    running_total: GameInt,
) -> GameInt {
    running_total.wrapping_add(game.effects.get(record).magnitude)
}

/// Decay a record's magnitude by a tenth each tick; unlink and recycle
/// it from its square once the magnitude runs out.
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

/// Prepend the node onto the owner's chain at +0x08, fixing the old
/// head's back link.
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

/// Splice the record into the chain immediately after `position`.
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

/// Healing harms creature kinds 3, 5, 6, and 9 (a d(amount/6+1)+6 roll of
/// damage, dying below zero); everyone else regains max*amount/30 hit
/// points, capped at maximum, and the hero's panel line is redrawn.
/// C: `statall.c::apply_healing_or_pain`.
// @c-function apply_healing_or_pain
pub fn apply_healing_or_pain(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const PAIN_KINDS: [ActorSpeciesKind; 4] = [
        ActorSpeciesKind::Undead,
        ActorSpeciesKind::Vampire,
        ActorSpeciesKind::Wraith,
        ActorSpeciesKind::Ghost,
    ];
    const AMOUNT_DIVISOR: GameInt = 6;
    const DAMAGE_DIE_FACES: GameInt = 6;
    const RECOVERY_DIVISOR: GameInt = 30;
    let amount = game.effects.get(effect).magnitude;
    if ActorSpeciesKind::from_index(game.actors.get(actor).kind_index)
        .is_some_and(|kind| PAIN_KINDS.contains(&kind))
    {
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

/// Drop a factory-made light-bearing object (class 9, kind 2) on the
/// square and run the light applier over it; when the acting record is
/// not the hero the amount is applied tenfold (scaled up, then back
/// down).  The original carries two byte-identical copies of this
/// routine.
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

/// Byte-identical twin of apply_scaled_effect_one.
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
/// Parameters for the three-record chain used by temporary actor statuses.
///
/// The primary record carries the to-hit adjustment and scheduled expiry, the
/// secondary record carries the paired touch effect, and the marker lets the
/// expiry handler distinguish the visible status family.
struct TimedThreeRecordStatus {
    /// Effect kind shared by the primary and secondary records.
    kind: GameWord,
    /// Magnitude tagged as the to-hit component.
    first_magnitude: GameInt,
    /// Magnitude tagged as the secondary touch component.
    second_magnitude: GameInt,
    /// Magnitude stored on the trailing status marker.
    marker_magnitude: GameInt,
    /// Number of recovered timing units before the primary expires.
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
            tag: EffectTagId::ToHitBonus.id(),
            flags: EffectFlags(EffectFlags::CHAINED),
            ..EffectRecord::default()
        },
    );
    schedule_actor_effect_expiry(
        game,
        actor,
        primary,
        status.delay,
        EventCallback::EffectHandler(DefinitionHandler::DetachAndFreeEffect.id()),
    );
    let secondary = make_record(
        state,
        game,
        status.kind,
        0,
        status.second_magnitude,
        EffectTagId::TouchSecondary.id(),
        DefinitionHandler::NoOperation.id(),
    );
    game.effects
        .get_mut(secondary)
        .flags
        .replace(EffectFlags::CHAINED);
    insert_node_after(game, primary, secondary);
    let marker = make_record(
        state,
        game,
        EffectKindId::TimedHeroMarker.id(),
        0,
        status.marker_magnitude,
        EffectTagId::None.id(),
        DefinitionHandler::NoOperation.id(),
    );
    insert_node_after(game, secondary, marker);
}

/// Attach the blessing's to-hit bonus, full-strength secondary bonus, and
/// timed marker; schedule expiry, blink '+' over the creature, and report
/// who was blessed.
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
    let amount = game.effects.get(source).magnitude;
    attach_timed_three_record_status(
        state,
        game,
        recipient,
        TimedThreeRecordStatus {
            kind: EffectKindId::ActorBlessing.id(),
            first_magnitude: amount / AMOUNT_DIVISOR + BASE_BONUS,
            second_magnitude: amount,
            marker_magnitude: ActionId::Bless.id() as GameInt,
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

/// With 11-in-20 odds the actor stiffens (reported when visible); then
/// three further 11-in-20 rolls each degrade one trait - pace up (slower),
/// strength down (weaker), agility down (less agile) - and the hero's
/// derived stats are recomputed.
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
            game.actors.get_mut(actor).stats.base_stats[ActorAttribute::Strength.index()] =
                game.actors.get(actor).stats.base_stats[ActorAttribute::Strength.index()]
                    .wrapping_sub(1);
        }
        if services.random_below(ROLL_FACES) < ROLL_LIMIT {
            if game.hero == Some(actor) {
                services.write_message_line("you are less agile");
            }
            game.actors.get_mut(actor).stats.base_stats[ActorAttribute::Dexterity.index()] =
                game.actors.get(actor).stats.base_stats[ActorAttribute::Dexterity.index()]
                    .wrapping_sub(1);
        }
        if game.hero == Some(actor) {
            ActorGameServices::refresh_creature_panel(services, game, actor);
        }
    }
    false
}

/// Spend amount/10 + 1 points of restoration: first strip any stat-drain
/// effect, then lower the pace byte toward the working pace (faster),
/// raise base strength toward its working copy (stronger), and raise base
/// agility toward its working copy (nimbler), telling the hero each step.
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
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::StatDrain.id())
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
        && game.actors.get(actor).stats.base_stats[ActorAttribute::Strength.index()]
            < game.actors.get(actor).stats.working_stats[ActorAttribute::Strength.index()]
    {
        game.actors.get_mut(actor).stats.base_stats[ActorAttribute::Strength.index()] += 1;
        remaining -= 1;
        if game.hero == Some(actor) {
            services.write_message_line("you are stronger");
        }
    }
    while remaining != 0
        && game.actors.get(actor).stats.base_stats[ActorAttribute::Dexterity.index()]
            < game.actors.get(actor).stats.working_stats[ActorAttribute::Dexterity.index()]
    {
        game.actors.get_mut(actor).stats.base_stats[ActorAttribute::Dexterity.index()] += 1;
        remaining -= 1;
        if game.hero == Some(actor) {
            services.write_message_line("you are nimbler");
        }
    }
    false
}

/// Curse the actor: attach a kind-0x80 effect chain to it - a to-hit
/// penalty (tag 0x408, -(amount/5 + 1)), a second -amount piece on tag
/// 0x40b, and a timed hero marker (kind 0x49) - schedule its expiry
/// (amount*20 + 30 turns, event kind 0x8e), blink 'p' over its square,
/// and report who was cursed.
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
    let amount = game.effects.get(source).magnitude;
    attach_timed_three_record_status(
        state,
        game,
        actor,
        TimedThreeRecordStatus {
            kind: EffectKindId::ActorCurse.id(),
            first_magnitude: (amount / AMOUNT_DIVISOR + BASE_PENALTY).wrapping_neg(),
            second_magnitude: amount.wrapping_neg(),
            marker_magnitude: ActionId::Curse.id() as GameInt,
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

/// One held turn: report the paralysis (or, for a visible monster, six
/// times in twenty), let an actor carrying the recovery effect shake it off
/// six times in ten, charge the held actor a move's worth of turn credit,
/// and keep a paralyzed hero's view scrolled and refreshed.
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
        .find_by_kind(
            game.actors.get(actor).effects,
            EffectKindId::ParalysisRecovery.id(),
        )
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

/// Deliver an audible effect's message and decide whether it is shrugged
/// off: a 0x41b effect total past 13 ignores it outright; creature kind 3
/// shudders and continues; an actor past level 6 may pass the full resist
/// roll.  Returns 1 when the effect was resisted.
/// C: `statall.c::handle_resistance_message`.
// @c-function handle_resistance_message
pub fn handle_resistance_message(
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    effect_message: &str,
) -> bool {
    const IGNORE_THRESHOLD: GameInt = 13;
    const FIRST_RESISTANCE_LEVEL: u8 = 7;
    let intelligence = GameInt::from(
        game.actors.get(actor).stats.base_stats[ActorAttribute::Intelligence.index()],
    );
    if total_actor_effect(
        game,
        services,
        actor,
        EffectTagId::Intelligence.id(),
        intelligence,
    ) > IGNORE_THRESHOLD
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
    if game.actors.get(actor).kind_index == ActorSpeciesKind::Undead as u8 {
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

/// When the lingering effect belongs to the hero, say `"you are still <x>"`
/// six times in ten, taking the status name from the 33-byte master
/// variant table (+0x1b, the expiry text slot), then charge the rest.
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
        let id = action_definition_from_record_kind(game.effects.get(effect).kind)
            .expect("lingering statuses store an action identity");
        let text = game.type_catalog.required_action(id).condition_text;
        services.write_message_line(&format!("you are still {text}"));
    }
    ActorGameServices::update_actor_rest(services, game, actor);
    true
}

/// Spoken-command variants may be resisted. Any target caught casting is
/// interrupted and charged a move; the ordinary effect then expires after
/// its amount-scaled definition duration and reports the definition text.
/// C: `statall.c::apply_definition_spell`.
// @c-function apply_definition_spell
pub fn apply_definition_spell(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const DURATION_BASE: GameInt = 10;
    let kind = game.effects.get(source).kind;
    let command_message = match kind {
        kind if kind == ActionId::DieCommand.record_kind() => Some("a command is spoken: DIE!"),
        kind if kind == ActionId::QuitCommand.record_kind() => {
            Some("a command is spoken: GIVE UP!")
        }
        kind if kind == ActionId::HaltCommand.record_kind() => Some("a command is spoken: HALT!"),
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
    let definition_id = action_definition_from_record_kind(kind)
        .expect("definition spells store an action identity");
    let definition = game.type_catalog.required_action(definition_id).clone();
    let amount = game.effects.get(source).magnitude;
    let spell = prepend_actor_effect(
        pool(state),
        game,
        actor,
        EffectRecord {
            kind: definition_id,
            magnitude: amount,
            tag: EffectTagId::ActionPhase.id(),
            handler: DefinitionHandler::ReportLingeringStatus.id(),
            ..EffectRecord::default()
        },
    );
    let delay = amount
        .wrapping_mul(definition.expiry.duration_scale())
        .wrapping_add(DURATION_BASE);
    schedule_actor_effect_expiry(
        game,
        actor,
        spell,
        delay,
        EventCallback::EffectHandler(DefinitionHandler::DetachAndFreeEffect.id()),
    );
    if game.hero == Some(actor) {
        services.write_message_line(&format!("you feel {}", definition.condition_text));
    } else {
        let name = describe_actor(game, services, actor);
        services.write_message_line(&format!("the {name} feels {}", definition.condition_text));
    }
    true
}

/// Run the actor one step along its flee direction; four times in ten it
/// regains control (the action is removed and reported when visible),
/// otherwise a fleeing hero keeps running and the view scrolls after it.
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

/// Start the actor fleeing: take the direction away from the scarer (or
/// a random one—the no-movement direction is rerolled), attach a flee
/// action carrying it, and report who runs when visible.
/// C: `statall.c::create_directional_fear_action`.
// @c-function create_directional_fear_action
pub fn create_directional_fear_action(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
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
            kind: EffectKindId::FleeAction.id(),
            strength: amount,
            magnitude: direction as u8 as GameInt,
            tag: EffectTagId::ActionPhase.id(),
            handler: DefinitionHandler::UpdateActorFleeing.id(),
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

/// Scare the actor into fleeing when it is one of the vulnerable creature
/// kinds (3, 5, 6, 9) and its level does not exceed the acting record's;
/// the message is only written while the hero is the one acting.
/// C: `statall.c::apply_fleeing_if_vulnerable`.
// @c-function apply_fleeing_if_vulnerable
pub fn apply_fleeing_if_vulnerable(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const VULNERABLE_KINDS: [ActorSpeciesKind; 4] = [
        ActorSpeciesKind::Undead,
        ActorSpeciesKind::Vampire,
        ActorSpeciesKind::Wraith,
        ActorSpeciesKind::Ghost,
    ];
    let focus = game.focus_actor.expect("fear requires the acting actor");
    let flees = ActorSpeciesKind::from_index(game.actors.get(actor).kind_index)
        .is_some_and(|kind| VULNERABLE_KINDS.contains(&kind))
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

/// One-in-ten chance the charmed actor breaks free for a step: it walks
/// one square in a random direction (5 is the no-move code and is
/// rerolled) and pays for its move.  Returns 1 when the stumble fired.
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

/// Confusion tick, two chances in twenty (d20 < 2): a leader the
/// creature has not fixed on becomes its quarry instead; otherwise
/// it blurts the message (when it is the hero), steps in a random
/// non-5 direction, and rests.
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

/// Strip the actor's spirit effect when it has one - "you see
/// a dark cloud dissipate" - or report that none is found.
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
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::Spirit.id())
    {
        detach_actor_record(state, game, actor, effect);
        services.write_message_line("you see a dark cloud dissipate");
    } else {
        services.write_message_line("no spirit is found");
    }
    true
}

/// Regenerate the focus actor by level/10 + 1 hit points, capped at its
/// maximum; a wounded regenerator is reported six times in ten as
/// `"the <x> regenerates!"` when visible, or `"you regenerate"` for the hero.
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

/// Report the splash, then wound the actor with the source unless a
/// water-breathing effect protects it.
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
        .find_by_kind(
            game.actors.get(actor).effects,
            EffectKindId::WaterBreathing.id(),
        )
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

/// On an open-floor square, douse burning records according to the source
/// magnitude, then attach a map-field, packed-position and upkeep chain.
/// Any creature occupying the square is immersed in the new field.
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
        if let Some(burning) = game.effects.find_by_kind(
            game.items.get(item).effects,
            ActionId::Burning.record_kind(),
        ) {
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
        EffectKindId::MapField.id(),
        0,
        source_amount,
        EffectTagId::Arrival.id(),
        DefinitionHandler::ApplyPoolImmersion.id(),
    );
    game.effects
        .get_mut(field)
        .flags
        .insert(EffectFlags::CHAINED);
    let packed_position =
        (GameInt::from(position.row) << PACKED_ROW_SHIFT) | GameInt::from(position.column);
    let position_record = make_record(
        state,
        game,
        EffectKindId::FieldPosition.id(),
        0,
        packed_position,
        EffectTagId::None.id(),
        DefinitionHandler::NoOperation.id(),
    );
    game.effects
        .get_mut(position_record)
        .flags
        .insert(EffectFlags::CHAINED);
    insert_node_after(game, field, position_record);
    let upkeep = make_record(
        state,
        game,
        EffectKindId::FieldUpkeep.id(),
        0,
        UPKEEP_MAGNITUDE,
        EffectTagId::FieldUpkeep.id(),
        DefinitionHandler::NoOperation.id(),
    );
    insert_node_after(game, position_record, upkeep);
    add_node_chain_to_cell(game, position, field);
    if let Some(actor) = game.map.cell(position).actor {
        StatGameServices::apply_pool_immersion(services, game, actor, field);
    }
    false
}

/// The noticing roll (image 0x23760, catalog 17 NOTICING_ROLL): the
/// magnitude of a kind-0x25 (light) record on the square's record list,
/// plus a base that falls with depth (100/75/50/25 at levels
/// <7/<12/<17/deeper).
/// C: `statall.c::noticing_roll`.
// @c-function noticing_roll
pub fn noticing_roll(game: &GameState, position: Position) -> GameInt {
    const FIRST_DEPTH: GameInt = 7;
    const SECOND_DEPTH: GameInt = 12;
    const THIRD_DEPTH: GameInt = 17;
    let light = game
        .effects
        .find_by_kind(
            game.map.cell(position).effects,
            EffectKindId::CellLight.id(),
        )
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

/// Detection sweep visitor: the wary and timid master effects accept
/// creatures on opposite sides of their temperament thresholds. A detecting
/// hero gets `"You detect the <variant> <creature>"` and a '+' blink on the
/// square; a detecting monster fixes the creature as its quarry instead.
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
    let detected = (effect_kind == ActionId::DetectEvil.record_kind()
        && temperament >= WARY_MINIMUM)
        || (effect_kind == ActionId::DetectGood.record_kind() && temperament <= TIMID_MAXIMUM);
    if !detected {
        return false;
    }
    if game.focus_actor == game.hero {
        let variant = action_definition_from_record_kind(effect_kind)
            .expect("detection effects store an action identity");
        let condition = game.type_catalog.required_action(variant).condition_text;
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

/// Attach the master variant's effect kind to the actor on the arrival
/// tag, expiring after thirty turns, and tell the hero using the variant's
/// message pointer.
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
    let definition_id = action_definition_from_record_kind(game.effects.get(source).kind)
        .expect("sensitivity effects store an action identity");
    let definition = game.type_catalog.required_action(definition_id).clone();
    let effect = prepend_actor_effect(
        pool(state),
        game,
        actor,
        EffectRecord {
            kind: definition.effect_kind.record_kind(),
            magnitude: game.effects.get(source).magnitude,
            tag: EffectTagId::EntityArrival.id(),
            handler: DefinitionHandler::ApplyEffectAtActorPosition.id(),
            ..EffectRecord::default()
        },
    );
    schedule_actor_effect_expiry(
        game,
        actor,
        effect,
        DURATION,
        EventCallback::EffectHandler(DefinitionHandler::DetachAndFreeEffect.id()),
    );
    if game.hero == Some(actor) {
        services.write_message_line(&format!(
            "you are sensitive to {}",
            definition.condition_text
        ));
    }
    true
}

/// Expiry pair for a light record: apply the light change, then detach
/// and free the record's run (unlink.c signature: owner, run head).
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

/// Attach paired arrival/departure light effects to the placed item,
/// report visible light, spread it at the square, and schedule expiry
/// using the definition's duration plus an amount-scaled lifetime.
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
    let source_record = game.effects.get(source).clone();
    let definition_id = action_definition_from_record_kind(source_record.kind)
        .expect("light effects store an action identity");
    let definition = game.type_catalog.required_action(definition_id).clone();
    let magnitude =
        (source_record.magnitude / AMOUNT_DIVISOR + AMOUNT_BASE).wrapping_mul(MAGNITUDE_MULTIPLIER);
    let arrival = attach_item_effect(
        game,
        item,
        definition.effect_kind.record_kind(),
        0,
        magnitude,
        EffectTagId::EntityArrival.id(),
        DefinitionHandler::ApplyEffectAtCompactPosition.id(),
    );
    game.effects
        .get_mut(arrival)
        .flags
        .replace(EffectFlags::CHAINED);
    let leaving = make_record(
        state,
        game,
        definition.effect_kind.record_kind(),
        0,
        magnitude,
        EffectTagId::Departure.id(),
        DefinitionHandler::ApplyPairAtCompactPosition.id(),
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
    schedule_item_effect_expiry(
        game,
        item,
        arrival,
        delay,
        EventCallback::EffectHandler(DefinitionHandler::ReportVisibleEffect.id()),
    );
    false
}

/// When a placed item's light or darkness effect expires within the hero's
/// sight, report `"the light/darkness from the <item> goes out!"`, then
/// dispatch the effect's action
/// chain. Released records are skipped.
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
            kind if kind == ActionId::LightThisLoc.record_kind() => "the light from the",
            kind if kind == ActionId::DarkenThisLoc.record_kind() => "the darkness from the",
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
    if let Some(light) = game.effects.find_by_kind(
        game.map.cell(position).effects,
        EffectKindId::CellLight.id(),
    ) {
        game.effects.get_mut(light).magnitude =
            game.effects.get(light).magnitude.wrapping_add(amount);
    } else {
        let light = make_record(
            state,
            game,
            EffectKindId::CellLight.id(),
            0,
            amount,
            EffectTagId::None.id(),
            DefinitionHandler::NoOperation.id(),
        );
        add_node_chain_to_cell(game, position, light);
    }
    true
}

/// Raise the square's light record (kind 0x25) by the source's amount,
/// creating the record when the square has none, and mark the square
/// changed so it is redrawn.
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

/// Lower the square's light record (kind 0x25) by the source's amount;
/// a missing record is created holding the negated amount.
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

/// Silence the square: unless it already carries a silencing-field record,
/// drop one holding the strength; a hero standing there is told,
/// and one caught mid-spellcast (state bit 4) has the cast muffled.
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
        .find_by_kind(
            game.map.cell(position).effects,
            EffectKindId::SilencingField.id(),
        )
        .is_some()
    {
        return true;
    }
    let effect = make_record(
        state,
        game,
        EffectKindId::SilencingField.id(),
        0,
        game.effects.get(source).magnitude,
        EffectTagId::None.id(),
        DefinitionHandler::NoOperation.id(),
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

/// Effect-total callback: when the acting creature ranks wary or above
/// (temperament >= 6), add the protection record's magnitude, telling
/// the hero when the protection is its own.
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

/// Effect-total callback: the counterpart for acting creatures ranked
/// 3 or below on the chase ladder (temperament <= 3).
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

/// Protect the actor with paired to-hit penalty and resistance-bonus
/// records. The pair expires after an amount-scaled delay; the actor's
/// square blinks '+' and the action reports who was protected.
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
    let source_record = game.effects.get(source).clone();
    let definition_id = action_definition_from_record_kind(source_record.kind)
        .expect("penalty effects store an action identity");
    let definition = game.type_catalog.required_action(definition_id).clone();
    let kind = definition.effect_kind.record_kind();
    let penalty = prepend_actor_effect(
        pool(state),
        game,
        actor,
        EffectRecord {
            kind,
            magnitude: source_record.magnitude.wrapping_mul(PENALTY_MULTIPLIER),
            tag: EffectTagId::TargetToHitModifier.id(),
            handler: definition.created_record_handler,
            flags: EffectFlags(EffectFlags::CHAINED),
            ..EffectRecord::default()
        },
    );
    schedule_actor_effect_expiry(
        game,
        actor,
        penalty,
        source_record.magnitude.wrapping_mul(DURATION_PER_AMOUNT),
        EventCallback::EffectHandler(DefinitionHandler::DetachAndFreeEffect.id()),
    );
    let bonus = make_record(
        state,
        game,
        kind,
        0,
        source_record.magnitude.wrapping_shl(1),
        EffectTagId::EffectProtection.id(),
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

/// Purify the item: strip its poison-source and spoilage effects, then convert
/// a poison-finisher effect to the poisoned-item status, run the poisoning
/// finisher, and strip it with its companion effect.
/// Messages appear only while the hero is the acting record.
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
        .find_by_kind(game.items.get(item).effects, ActionId::Poison.record_kind())
    {
        detach_item_record(state, game, item, effect);
        if game.focus_actor == game.hero {
            services.write_message_line("it is less poisoned");
        }
    }
    if let Some(effect) = game
        .effects
        .find_by_kind(game.items.get(item).effects, EffectKindId::SpoiledItem.id())
    {
        detach_item_record(state, game, item, effect);
        if game.focus_actor == game.hero {
            services.write_message_line("it is less spoiled");
        }
    }
    if let Some(effect) = game.effects.find_by_kind(
        game.items.get(item).effects,
        EffectKindId::PoisonFinisher.id(),
    ) {
        game.effects.get_mut(effect).kind = ActionId::Unholy.record_kind();
        finish_item_poisoning(state, game, item, effect);
        detach_item_record(state, game, item, effect);
        let companion = game
            .effects
            .find_by_kind(
                game.items.get(item).effects,
                EffectKindId::PoisonItemCompanion.id(),
            )
            .expect("poison finisher has its companion effect");
        detach_item_record(state, game, item, companion);
    }
    if game.focus_actor == game.hero {
        services.write_message_line("item is now pure");
    }
    true
}

/// Make whoever stands on the square eat the spoiled food: report it,
/// drain d10 hit points (dying below zero), and poison the eater when the
/// drain strength beats its level.  "sd1" is the debug marker for an
/// empty square.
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

/// Attach the two-record item poison effect.  The first record runs during item
/// use; its linked record runs during item impact.  Both carry the source's
/// poison strength.
/// C: `statall.c::create_poison_effects`.
// @c-function create_poison_effects
pub fn create_poison_effects(
    state: &mut StatState,
    game: &mut GameState,
    services: &mut impl StatGameServices,
    owner: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    let magnitude = game.effects.get(source).magnitude;
    let primary = attach_item_effect(
        game,
        owner,
        EffectKindId::Poison.id(),
        0,
        magnitude,
        EffectTagId::ItemUse.id(),
        DefinitionHandler::ApplyActionAtPosition.id(),
    );
    game.effects
        .get_mut(primary)
        .flags
        .replace(EffectFlags::CHAINED);
    let linked = make_record(
        state,
        game,
        EffectKindId::Poison.id(),
        0,
        magnitude,
        EffectTagId::ItemImpact.id(),
        DefinitionHandler::ApplyPoison.id(),
    );
    insert_node_after(game, primary, linked);
    services.write_message_line("it is poisoned");
    false
}

/// Run the poison damage against whatever creature stands on the record's
/// square; "ap1" is the debug marker for an empty square.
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

/// Poison the owner unless poison resistance blocks it.  The stored strength is
/// one plus a third of the source strength, and its expiry delay is ten turns
/// per stored point.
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
    if game.hero == Some(actor) {
        services.write_message_line("you are poisoned");
        if game
            .effects
            .find_by_kind(
                game.actors.get(actor).effects,
                EffectKindId::PoisonResistance.id(),
            )
            .is_some()
        {
            services.write_message_line("you resist the poison");
            return true;
        }
    } else {
        services.write_message_line("it is poisoned");
        if game
            .effects
            .find_by_kind(
                game.actors.get(actor).effects,
                EffectKindId::PoisonResistance.id(),
            )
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
            kind: EffectKindId::Poison.id(),
            magnitude,
            tag: EffectTagId::PreActionPhase.id(),
            handler: DefinitionHandler::ApplyPoisonDamage.id(),
            ..EffectRecord::default()
        },
    );
    schedule_actor_effect_expiry(
        game,
        actor,
        poison,
        magnitude.wrapping_mul(DURATION_PER_STRENGTH),
        EventCallback::EffectHandler(DefinitionHandler::DetachAndFreeEffect.id()),
    );
    true
}

/// Consume the source's amount against the owner's poison records.  Exhausted
/// records are removed with a cure message (shown when
/// visible), a partly-drained one is reduced instead.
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
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::Poison.id())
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

/// Apply one poison tick.  Monster resistance is tripled and all resistance is
/// capped at 100 percent.  A failed resistance roll deals damage scaled by the
/// unresisted percentage; the hero periodically receives a reminder.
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
    let mut resistance = count_effect_amount(game, actor, EffectKindId::PoisonResistance.id());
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

/// Finish poisoning an item: unless the item already carries the
/// variant's effect kind, attach it (kind, class, and type words from the
/// 33-byte master variant entry) plus a linked marker naming the variant.
/// C: `statall.c::finish_item_poisoning`.
// @c-function finish_item_poisoning
pub fn finish_item_poisoning(
    state: &mut StatState,
    game: &mut GameState,
    owner: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    let definition_id = action_definition_from_record_kind(game.effects.get(source).kind)
        .expect("item poisoning stores an action identity");
    let definition = game.type_catalog.required_action(definition_id).clone();
    let effect_kind = definition.effect_kind.record_kind();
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
        .replace(EffectFlags::CHAINED);
    let marker = make_record(
        state,
        game,
        EffectKindId::Adjective.id(),
        0,
        1,
        definition_id,
        DefinitionHandler::NoOperation.id(),
    );
    insert_node_after(game, poison, marker);
    true
}

/// Poison the item outright: attach the poison and record effects, turn
/// the treated effect into the poisoned-item status, run the poisoning
/// finisher, and strip the leftover companion effect.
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
    game.effects.get_mut(source).kind = ActionId::Unholy.record_kind();
    finish_item_poisoning(state, game, owner, source);
    if let Some(companion) = game.effects.find_by_kind(
        game.items.get(owner).effects,
        EffectKindId::PoisonItemCompanion.id(),
    ) {
        detach_item_record(state, game, owner, companion);
    }
    services.write_message_line("item is now poisoned, spoiled, and unholy ");
    false
}

/// Consume the item's amount against the owner's fear records,
/// removing exhausted ones, and report whether any fear remains.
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
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::Fear.id());
    while let Some(fear) = record.filter(|_| remaining > 0) {
        remaining = remaining.wrapping_sub(game.effects.get(fear).magnitude);
        if remaining >= 0 {
            detach_actor_record(state, game, actor, fear);
            record = game
                .effects
                .find_by_kind(game.actors.get(actor).effects, EffectKindId::Fear.id());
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

/// Roll d100 + modifier against the actor's fear resistance (its resistance
/// effect total plus its level); on success report the shrug when visible
/// and return 1.
/// C: `statall.c::resist_fear`.
// @c-function resist_fear
pub fn resist_fear(
    game: &GameState,
    services: &mut impl StatGameServices,
    actor: Id<Actor>,
    modifier: GameInt,
) -> bool {
    let resistance = count_effect_amount(game, actor, EffectKindId::FearResistance.id())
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

/// Unless resisted, attach a fear record that expires after
/// amount*3 turns, report it when visible, and once the
/// fear total passes 75 start the actor fleeing unless it already runs
/// flee action).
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
    if !resist_fear(game, services, actor, 0) {
        let amount = game.effects.get(source).magnitude;
        let fear = prepend_actor_effect(
            pool(state),
            game,
            actor,
            EffectRecord {
                kind: EffectKindId::Fear.id(),
                magnitude: amount,
                ..EffectRecord::default()
            },
        );
        schedule_actor_effect_expiry(
            game,
            actor,
            fear,
            amount.wrapping_mul(DURATION_PER_POINT),
            EventCallback::EffectHandler(DefinitionHandler::DetachAndFreeEffect.id()),
        );
        if game.hero == Some(actor) || actor_visible(game, services, actor) {
            let subject = if game.hero == Some(actor) {
                "you are"
            } else {
                "it is"
            };
            services.write_message_line(&format!("{subject} more afraid"));
        }
        if count_effect_amount(game, actor, EffectKindId::Fear.id()) > FLEE_THRESHOLD
            && game
                .effects
                .find_by_kind(
                    game.actors.get(actor).effects,
                    EffectKindId::FleeAction.id(),
                )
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

/// Teleport a map feature to a random accepting square at least ten rows
/// and columns away, marking its old square for redraw.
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

/// Teleport the actor.  A hero who both acts and carries a kind-0x8a
/// effect (controlled teleport) may pick the square; otherwise - or when
/// the pick is refused with "sorry..." - a random accepting square at
/// least ten rows and columns away is used.  A teleporting hero's old
/// square is repainted from the saved image and the view re-centered.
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
            .find_by_kind(
                game.actors.get(actor).effects,
                EffectKindId::GroupTeleport.id(),
            )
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

/// Teleport the actor to a random accepting square within ten rows and
/// columns: detach it (repainting a phasing hero's old square from the
/// saved image), clear mode bit 4, place it, and re-center a phasing
/// hero's view.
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
    use crate::model::{
        test_catalog_slice, ActionApplicability, ActionDefinition, CatalogEffect, MapGrid,
    };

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
        assert_eq!(game.effects.get(light).kind, EffectKindId::CellLight.id());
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
        let light = make_record(
            &mut state,
            &mut game,
            EffectKindId::CellLight.id(),
            0,
            -15,
            0,
            0,
        );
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
        game.type_catalog.actions = test_catalog_slice(vec![ActionDefinition {
            effect_kind: CatalogEffect::Kind(222),
            applicability: ActionApplicability::ClearMask(1_026),
            on_creature_handler: 57,
            ..ActionDefinition::default()
        }]);
        let item = game.items.insert(Item::default());
        let source = make_record(
            &mut state,
            &mut game,
            crate::model::action_record_kind(0),
            0,
            19,
            0,
            0,
        );

        assert!(finish_item_poisoning(&mut state, &mut game, item, source));
        let poison = game.items.get(item).effects.unwrap();
        let marker = game.effects.get(poison).next.unwrap();
        assert_eq!(game.effects.get(poison).kind, 222);
        assert_eq!(game.effects.get(poison).magnitude, 19);
        assert_eq!(game.effects.get(poison).tag, 1_026);
        assert_eq!(game.effects.get(poison).handler, 57);
        assert_eq!(game.effects.get(marker).kind, EffectKindId::Adjective.id());
        assert_eq!(game.effects.get(marker).tag, 0);
    }
}
