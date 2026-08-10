//! Direct translation of `recomp/source/effacts.c`.
//!
//! The recovered unit owns targeted effects, follower orders, teleportation,
//! draining, potion mixing, and special-map-object activation.  Native Rust
//! keeps effect chains and event references typed while retaining the exact
//! command and AI decisions of the C translation unit.

use crate::actorsys::{
    create_creature, describe_related_owner, destroy_actor, find_open_position, populate_actors,
    ActorGameServices, ActorPopulationRequest,
};
use crate::catalog_symbols::{ActionId, EffectKindId, EffectTagId};
use crate::cellrm::{
    cell_accepts_object, detach_actor_from_cell, place_cell_payload, place_on_map, CellGameServices,
};
use crate::commands::CommandGameServices;
use crate::itemcmd::{text_different, ItemCommandGameServices};
use crate::menuall::{unlink_actor_node, MenuGameServices};
use crate::model::{
    action_definition_from_record_kind, ActionApplicability, ActionExpiry, Actor, ActorAttribute,
    ActorModes, ActorSpeciesKind, ActorStateFlags, CharacterClass, Direction, EffectFlags,
    EffectRecord, GameInt, GameState, GameWord, GeneralItemKind, Id, Item, ItemCategoryFlags,
    ItemClass, ItemKindCapabilities, Position,
};
use crate::navall::direction_from_delta;
use crate::parley::{
    collect_party, detach_party_for_transit, replant_party, resolve_actor_attack,
    ParleyGameServices, ParleyState,
};
use crate::platform::{GameKey, SoundEffect};
use crate::poolmem::{allocate_pool_record, free_record_chain, PoolState};
use crate::runtime::dispatch::DefinitionHandler;
use crate::worldsys::{format_item_display_name, manufacture_item, ItemManufactureRequest};

#[derive(Clone, Debug, Default, serde::Deserialize, serde::Serialize)]
/// Persistent state for effect action operations.
pub struct EffectActionState {
    /// Allocator state for temporary and persistent effect records.
    pub pool: PoolState,
    /// Dialogue/party state reused by charm, taming, and follower effects.
    pub parley: ParleyState,
}

/// Real cross-unit operations used by `effacts.c`.  The finished game
/// composition connects these to the translated item, command, type, display,
/// and SDL modules.
pub trait EffectActionGameServices: CommandGameServices + ParleyGameServices {
    /// Create effect event.
    fn create_effect_event(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
        delay: GameInt,
        callback: GameInt,
    );
    /// Dispatch item action.
    fn dispatch_item_action(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        action: Id<EffectRecord>,
    );
    /// Choose random action.
    fn choose_random_action(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) -> bool;
    /// Run actor ai turn.
    fn run_actor_ai_turn(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Try a preferred direction and the recovered fallback order for an actor.
    fn try_actor_direction_fallbacks(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool;
    /// Create actor position record.
    fn create_actor_position_record(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Swap an item between its current owner and the active target context.
    fn exchange_object(
        &mut self,
        game: &mut GameState,
        source: Id<Actor>,
        destination: Id<Actor>,
    ) -> Option<Id<Item>>;
    /// Begin or resolve spell casting for a specified actor.
    fn cast_spell_for(&mut self, game: &mut GameState, actor: Id<Actor>) -> bool;
    /// Return item from pack.
    fn get_item_from_pack(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Equip an item on a specified actor after validating its slot.
    fn wear_item_for(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Take off item for.
    fn take_off_item_for(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Draw dungeon level heading.
    fn draw_dungeon_level_heading(&mut self, game: &GameState);
    /// Redraw every cell in the visible map viewport.
    fn redraw_map_viewport(&mut self, game: &mut GameState, force: bool);
    /// Recenter or scroll the map viewport after actor movement.
    fn adjust_scrolling_view(&mut self, game: &mut GameState, actor: Id<Actor>, mode: GameInt);
    /// Dispatch position callbacks for every eligible record in a map cell.
    fn execute_cell_position_callbacks(
        &mut self,
        game: &mut GameState,
        position: Position,
        effect: Id<EffectRecord>,
    );
    /// Reduce or remove poison effects attached to an actor.
    fn cure_poison(&mut self, game: &mut GameState, actor: Id<Actor>, effect: Id<EffectRecord>);
}

fn pace(game: &GameState, services: &mut impl EffectActionGameServices, actor: Id<Actor>) -> u16 {
    ActorGameServices::pace_after_effects(services, game, actor)
}

fn prepend_actor_effect(
    state: &mut EffectActionState,
    game: &mut GameState,
    actor: Id<Actor>,
    mut record: EffectRecord,
) -> Id<EffectRecord> {
    let id = allocate_pool_record(&mut state.pool, game);
    let head = game.actors.get(actor).effects;
    record.previous = None;
    record.next = head;
    *game.effects.get_mut(id) = record;
    if let Some(head) = head {
        game.effects.get_mut(head).previous = Some(id);
    }
    game.actors.get_mut(actor).effects = Some(id);
    id
}

fn prepend_item_effect(
    state: &mut EffectActionState,
    game: &mut GameState,
    item: Id<Item>,
    mut record: EffectRecord,
) -> Id<EffectRecord> {
    let id = allocate_pool_record(&mut state.pool, game);
    let head = game.items.get(item).effects;
    record.previous = None;
    record.next = head;
    *game.effects.get_mut(id) = record;
    if let Some(head) = head {
        game.effects.get_mut(head).previous = Some(id);
    }
    game.items.get_mut(item).effects = Some(id);
    id
}

fn insert_effect_after(
    state: &mut EffectActionState,
    game: &mut GameState,
    after: Id<EffectRecord>,
    mut record: EffectRecord,
) -> Id<EffectRecord> {
    let id = allocate_pool_record(&mut state.pool, game);
    let next = game.effects.get(after).next;
    record.previous = Some(after);
    record.next = next;
    *game.effects.get_mut(id) = record;
    game.effects.get_mut(after).next = Some(id);
    if let Some(next) = next {
        game.effects.get_mut(next).previous = Some(id);
    }
    id
}

fn detach_actor_effect(
    state: &mut EffectActionState,
    game: &mut GameState,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) {
    let mut head = game.actors.get(actor).effects;
    game.effects.detach(&mut head, effect);
    game.actors.get_mut(actor).effects = head;
    free_record_chain(&mut state.pool, &mut game.effects, Some(effect));
}

fn detach_item_effect(
    state: &mut EffectActionState,
    game: &mut GameState,
    item: Id<Item>,
    effect: Id<EffectRecord>,
) {
    let mut head = game.items.get(item).effects;
    game.effects.detach(&mut head, effect);
    game.items.get_mut(item).effects = head;
    free_record_chain(&mut state.pool, &mut game.effects, Some(effect));
}

fn mark_actor_square_dirty(game: &mut GameState, actor: Id<Actor>) {
    let position = game.actors.get(actor).position;
    if game.map.contains(position) {
        game.map.cell_mut(position).screen.display_dirty = true;
    }
}

/// Attach the kind-0xa5 touch-effect chain to a creature: a lead record
/// (tag 0x405, magnitude = level), companions for tags 0x40b, 0x40e,
/// 0x408 (the to-hit trait) and 0x409 (the damage trait, catalog 8), an
/// expiry event through handler 0x8e after level*10 turns, and a '+'
/// blink on the creature's square. Creator arguments run (owner,) kind,
/// strength, magnitude, tag, handler.
/// C: `effacts.c::create_actor_touch_effect`.
// @c-function create_actor_touch_effect
pub fn create_actor_touch_effect(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const TOUCH_SECONDARY_MAGNITUDE: GameInt = 5;
    const TOUCH_RESISTANCE_MAGNITUDE: GameInt = 1;
    const TOUCH_DURATION_PER_LEVEL: GameInt = 10;
    const TOUCH_DAMAGE_DIVISOR: GameInt = 3;
    const TOUCH_BASE_DAMAGE: GameInt = 1;

    let level = game.effects.get(source).magnitude;
    let primary = prepend_actor_effect(
        state,
        game,
        actor,
        EffectRecord {
            kind: EffectKindId::CreatureTouch.id(),
            magnitude: level,
            tag: EffectTagId::TouchPrimary.id(),
            handler: DefinitionHandler::DetachAndFreeEffect.id(),
            flags: EffectFlags(EffectFlags::CHAINED),
            ..EffectRecord::default()
        },
    );
    insert_effect_after(
        state,
        game,
        primary,
        EffectRecord {
            kind: EffectKindId::CreatureTouch.id(),
            magnitude: TOUCH_SECONDARY_MAGNITUDE,
            tag: EffectTagId::TouchSecondary.id(),
            handler: DefinitionHandler::TotalEffectAccumulatorPrimary.id(),
            ..EffectRecord::default()
        },
    );
    services.create_effect_event(
        game,
        actor,
        primary,
        level * TOUCH_DURATION_PER_LEVEL,
        DefinitionHandler::DetachAndFreeEffect.id(),
    );
    insert_effect_after(
        state,
        game,
        primary,
        EffectRecord {
            kind: EffectKindId::CreatureTouch.id(),
            magnitude: TOUCH_RESISTANCE_MAGNITUDE,
            tag: EffectTagId::TouchResistance.id(),
            flags: EffectFlags(EffectFlags::CHAINED),
            ..EffectRecord::default()
        },
    );
    insert_effect_after(
        state,
        game,
        primary,
        EffectRecord {
            kind: EffectKindId::CreatureTouch.id(),
            magnitude: level,
            tag: EffectTagId::ToHitBonus.id(),
            flags: EffectFlags(EffectFlags::CHAINED),
            ..EffectRecord::default()
        },
    );
    insert_effect_after(
        state,
        game,
        primary,
        EffectRecord {
            kind: EffectKindId::CreatureTouch.id(),
            magnitude: level / TOUCH_DAMAGE_DIVISOR + TOUCH_BASE_DAMAGE,
            tag: EffectTagId::DamageBonus.id(),
            ..EffectRecord::default()
        },
    );
    services.blink_map_position(game, b'+', game.actors.get(actor).position);
    false
}

/// Spend an uncurse of the source's magnitude against the curse-inversion
/// records on the item's effect
/// chain, detaching every curse the remaining power covers; the result
/// is reported only when the acting creature is the hero.
/// C: `effacts.c::remove_item_curse`.
// @c-function remove_item_curse
pub fn remove_item_curse(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    item: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    let mut remaining = game.effects.get(source).magnitude;
    let mut curse = game
        .effects
        .find_by_kind(game.items.get(item).effects, EffectKindId::ActorCurse.id());
    while let Some(record) = curse {
        if remaining <= 0 {
            break;
        }
        remaining -= game.effects.get(record).magnitude;
        if remaining >= 0 {
            detach_item_effect(state, game, item, record);
            curse = game
                .effects
                .find_by_kind(game.items.get(item).effects, EffectKindId::ActorCurse.id());
        } else {
            break;
        }
    }
    if game.focus_actor == game.hero {
        services.write_message_line(if curse.is_none() {
            "item is uncursed"
        } else {
            "item is still cursed"
        });
    }
    false
}

/// Build a curse on the owner: a curse mark at the head of its chain,
/// then negative strength and seeing modifiers chained after it, spelled
/// magnitude * -5 / 5 - 1 exactly as recovered. Creator arguments run
/// (owner,) kind, strength, magnitude, tag, handler.
/// C: `effacts.c::create_curse_effects`.
// @c-function create_curse_effects
pub fn create_curse_effects(
    state: &mut EffectActionState,
    game: &mut GameState,
    owner: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    const CURSE_STRENGTH_DIVISOR: GameInt = 5;
    const CURSE_SEEING_MULTIPLIER: GameInt = 5;
    const CURSE_PENALTY_BASE: GameInt = 1;
    let magnitude = game.effects.get(source).magnitude;
    let mark = prepend_item_effect(
        state,
        game,
        owner,
        EffectRecord {
            kind: EffectKindId::ActorCurse.id(),
            magnitude,
            tag: EffectTagId::OnPickUp.id(),
            handler: DefinitionHandler::ShowCursedItemMessage.id(),
            flags: EffectFlags(EffectFlags::CHAINED),
            ..EffectRecord::default()
        },
    );
    let strength = insert_effect_after(
        state,
        game,
        mark,
        EffectRecord {
            kind: EffectKindId::ActorCurse.id(),
            magnitude: -magnitude / CURSE_STRENGTH_DIVISOR - CURSE_PENALTY_BASE,
            tag: EffectTagId::Strength.id(),
            flags: EffectFlags(EffectFlags::CHAINED),
            ..EffectRecord::default()
        },
    );
    insert_effect_after(
        state,
        game,
        strength,
        EffectRecord {
            kind: EffectKindId::ActorCurse.id(),
            magnitude: magnitude * -CURSE_SEEING_MULTIPLIER / CURSE_STRENGTH_DIVISOR
                - CURSE_PENALTY_BASE,
            tag: EffectTagId::Seeing.id(),
            ..EffectRecord::default()
        },
    );
    false
}

/// Cursed-equipment message: play sound 0x13 and, when the acting
/// creature is the hero, announce the weld.
/// C: `effacts.c::show_if_selected_record`.
// @c-function show_if_selected_record
pub fn show_if_selected_record(
    game: &GameState,
    services: &mut impl EffectActionGameServices,
) -> bool {
    services.play_sound_effect(SoundEffect::PairsRepeated);
    if game.focus_actor == game.hero {
        services.write_message_line("it welds itself on, you are cursed!");
    }
    false
}

/// Same success-reporting dispatch, emitted in the item-effect segment.
/// C: `effacts.c::dispatch_acting_item_success_alt`.
// @c-function dispatch_acting_item_success_alt
pub fn dispatch_acting_item_success_alt(
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    item: Id<EffectRecord>,
) -> bool {
    if let Some(actor) = game.focus_actor {
        services.dispatch_item_action(game, actor, item);
    }
    true
}

/// Convert an eligible actor into a follower and attach it to the party.
/// C: `effacts.c::tame_monster`.
// @c-function tame_monster
pub fn tame_monster(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    monster: Option<Id<Actor>>,
    _gate_effect: Option<Id<EffectRecord>>,
) -> bool {
    const STANDOFF_MINIMUM: GameInt = 1;
    const STANDOFF_MAXIMUM: GameInt = 10;
    const FOLLOWER_DURATION: GameInt = 400;
    const POSITIVE_LEVEL_DELAY_SCALE: GameInt = 1_000;
    const POSITIVE_LEVEL_DELAY_BASE: GameInt = 30;
    const NEGATIVE_LEVEL_DELAY_SCALE: GameInt = 30;
    const EVENT_DELAY_BASE: GameInt = 1;

    let Some(monster) = monster else {
        services.write_message_line("no monster");
        return false;
    };
    if game.focus_actor == Some(monster) {
        services.write_message_line("you can't tame yourself");
        return true;
    }
    if game.actors.get(monster).leader.is_some() {
        services.write_message_line("monster already tamed");
        return true;
    }
    if game
        .actors
        .get(monster)
        .modes
        .contains(ActorModes::REJECTS_RECRUITING)
    {
        services.write_message_line("it seems to have no effect!");
        return true;
    }

    let leader = game
        .focus_actor
        .expect("taming requires the acting creature");
    game.actors.get_mut(monster).leader = Some(leader);
    game.actors.get_mut(monster).quarry = None;
    if game.focus_actor == game.hero {
        services.write_message_line("it is tamed");
    }
    services.write_message_line("enter standoff distance  <= 10 steps ");
    let distance = MenuGameServices::read_text_input(services, 80)
        .trim()
        .parse::<GameInt>()
        .unwrap_or_default()
        .clamp(STANDOFF_MINIMUM, STANDOFF_MAXIMUM);
    let order = prepend_actor_effect(
        state,
        game,
        monster,
        EffectRecord {
            kind: EffectKindId::FollowerPosition.id(),
            magnitude: distance,
            tag: EffectTagId::ActionPhase.id(),
            handler: DefinitionHandler::TamedFollowerTurn.id(),
            ..EffectRecord::default()
        },
    );
    insert_effect_after(
        state,
        game,
        order,
        EffectRecord {
            kind: EffectKindId::FollowerDuration.id(),
            magnitude: FOLLOWER_DURATION,
            tag: EffectTagId::PreActionPhase.id(),
            handler: DefinitionHandler::HungerProgressionTurn.id(),
            ..EffectRecord::default()
        },
    );
    let level_delta = GameInt::from(game.actors.get(leader).level)
        - GameInt::from(game.actors.get(monster).level);
    let delay = if level_delta >= 0 {
        level_delta * POSITIVE_LEVEL_DELAY_SCALE + POSITIVE_LEVEL_DELAY_BASE
    } else {
        level_delta * -NEGATIVE_LEVEL_DELAY_SCALE
    };
    services.create_effect_event(
        game,
        monster,
        order,
        delay + EVENT_DELAY_BASE,
        DefinitionHandler::ReleaseBoundActor.id(),
    );
    let record = game.actors.get_mut(monster);
    record.quarry = None;
    record
        .state_flags
        .set_exclusive_mode(ActorStateFlags::HUNTING);
    mark_actor_square_dirty(game, monster);
    true
}

/// Master-table gate: the effect's kind word names a variant entry;
/// when the creature's kind index (and variant, if the entry demands
/// one) matches, clear modes bit 0x02 -- the flag tame_monster reports
/// "no effect" on -- and run the gated action (tame_monster in this
/// translation unit).
/// C: `effacts.c::apply_effect_if_type_matches`.
// @c-function apply_effect_if_type_matches
pub fn apply_effect_if_type_matches(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    let id = action_definition_from_record_kind(game.effects.get(effect).kind)
        .expect("definition-driven effects store an action identity");
    let Some(definition) = game.type_catalog.action(id) else {
        return true;
    };
    let record = game.actors.get(actor);
    let matches_kind = matches!(
        definition.applicability,
        ActionApplicability::RequiredActorKind(kind) if kind == record.kind_index
    );
    let matches_variant = matches!(
        definition.expiry,
        ActionExpiry::RequiredActorVariant(required)
            if required.is_none_or(|variant| variant == record.variant.0)
    );
    let matches = matches_kind && matches_variant;
    if matches {
        game.actors
            .get_mut(actor)
            .modes
            .remove(ActorModes::REJECTS_RECRUITING);
        tame_monster(state, game, services, Some(actor), Some(effect));
    }
    true
}

/// Free a bound (tamed) creature that still exists: clear its owner and
/// quarry, strip its standing order, follower duration, and follower bond,
/// and mark its square changed. Skipped when the triggering record was
/// already released.
/// C: `effacts.c::release_bound_actor`.
// @c-function release_bound_actor
pub fn release_bound_actor(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
    triggering_effect: Option<Id<EffectRecord>>,
) -> bool {
    let actor_record = game.actors.get(actor);
    let already_freed = triggering_effect
        .is_some_and(|effect| game.effects.get(effect).flags.0 == EffectFlags::FREED);
    if actor_record.state_flags.contains(ActorStateFlags::GONE)
        || actor_record.leader.is_none()
        || already_freed
    {
        return true;
    }
    {
        let actor_record = game.actors.get_mut(actor);
        actor_record
            .state_flags
            .set_exclusive_mode(ActorStateFlags::HUNTING);
        actor_record.leader = None;
        actor_record.quarry = None;
    }
    services.write_message_line("it is freed");
    for kind in [
        EffectKindId::FollowerPosition.id(),
        EffectKindId::FollowerDuration.id(),
        EffectKindId::FollowerBond.id(),
    ] {
        if let Some(effect) = game
            .effects
            .find_by_kind(game.actors.get(actor).effects, kind)
        {
            detach_actor_effect(state, game, actor, effect);
        }
    }
    mark_actor_square_dirty(game, actor);
    true
}

fn squared_actor_distance(game: &GameState, first: Id<Actor>, second: Id<Actor>) -> i32 {
    let first = game.actors.get(first).position;
    let second = game.actors.get(second).position;
    let row = i32::from(first.row) - i32::from(second.row);
    let column = i32::from(first.column) - i32::from(second.column);
    row * row + column * column
}

/// One turn of a tamed follower: break the bond with release_bound_actor
/// when it has strayed more than fifteen squares from its owner; a hunting follower
/// fights its quarry, asking the player for a new one when the quarry
/// is gone and its base intelligence reaches ten; otherwise it steps to
/// keep the order's standoff distance from its owner. Confusion (a
/// confusion effect) can replace all of that with a random stumble.
/// C: `effacts.c::tamed_follower_turn`.
// @c-function tamed_follower_turn
pub fn tamed_follower_turn(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
    order: Id<EffectRecord>,
) -> bool {
    const MAXIMUM_DISTANCE_SQUARED: i32 = 225;
    const MINIMUM_TARGETING_INTELLIGENCE: u8 = 10;
    let confused = game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::Confusion.id())
        .is_some();
    if confused && !services.choose_random_action(game, actor, order) {
        ActorGameServices::update_actor_rest(services, game, actor);
        return true;
    }
    let Some(leader) = game.actors.get(actor).leader else {
        ActorGameServices::update_actor_rest(services, game, actor);
        return true;
    };
    if squared_actor_distance(game, actor, leader) > MAXIMUM_DISTANCE_SQUARED {
        release_bound_actor(state, game, services, actor, Some(order));
        ActorGameServices::update_actor_rest(services, game, actor);
        return true;
    }
    if !game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::HUNTING)
    {
        ActorGameServices::update_actor_rest(services, game, actor);
        return true;
    }

    if let Some(selected) = game.actors.get(actor).quarry {
        services.run_actor_ai_turn(game, actor);
        if game
            .actors
            .get(selected)
            .state_flags
            .contains(ActorStateFlags::GONE)
        {
            game.actors.get_mut(actor).quarry = None;
        }
        if game.actors.get(actor).quarry.is_some() {
            return true;
        }
        let Some(hero) = game.hero else {
            return true;
        };
        let hero_position = game.actors.get(hero).position;
        if !CellGameServices::actor_is_visible_from(services, game, hero_position, actor)
            || game.actors.get(actor).stats.base_stats[ActorAttribute::Intelligence.index()]
                < MINIMUM_TARGETING_INTELLIGENCE
        {
            return true;
        }
        let name = describe_related_owner(&mut state.pool, game, services, actor);
        services.write_message_line(&format!("the {name} yells that he needs a target!"));
        MenuGameServices::refresh_actor_view_edges(services, game, hero);
        if let Some(position) = ActorGameServices::pick_map_target(services, game, hero) {
            match game.map.cell(position).actor {
                None => services.write_message_line("can't see 'em boss!"),
                Some(target) if target != hero && target != actor => {
                    game.actors.get_mut(actor).quarry = Some(target);
                }
                Some(_) => game.actors.get_mut(actor).quarry = None,
            }
        } else {
            game.actors.get_mut(actor).quarry = None;
        }
        return true;
    }

    let actor_position = game.actors.get(actor).position;
    let leader_position = game.actors.get(leader).position;
    let row_delta = i16::from(leader_position.row) - i16::from(actor_position.row);
    let column_delta = i16::from(leader_position.column) - i16::from(actor_position.column);
    let standoff = game.effects.get(order).magnitude;
    let direction = if row_delta.abs() > standoff || column_delta.abs() > standoff {
        direction_from_delta(row_delta, column_delta)
    } else if row_delta.abs() >= standoff && column_delta.abs() >= standoff {
        ActorGameServices::update_actor_rest(services, game, actor);
        return true;
    } else {
        direction_from_delta(-row_delta, -column_delta)
    };
    if let Some(direction) = direction {
        services.try_actor_direction_fallbacks(game, actor, direction);
    }
    true
}

/// Turn tick of a follower's seek effect: act randomly while a kind-0x89
/// (scrambled-movement) effect is attached; despawn/reseek when more
/// than fifteen squares (squared distance 225) from the leader; switch
/// the effect to handler 0x94 with magnitude 2 once a quarry is fixed;
/// otherwise walk toward the goal square packed in the magnitude word.
/// C: `effacts.c::npc_seek_wander_tick`.
// @c-function npc_seek_wander_tick
pub fn npc_seek_wander_tick(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
    record: Id<EffectRecord>,
) -> bool {
    const MAXIMUM_DISTANCE_SQUARED: i32 = 225;
    const QUARRY_STANDOFF: GameInt = 2;
    if game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::Confusion.id())
        .is_some()
    {
        return services.choose_random_action(game, actor, record);
    }
    let Some(leader) = game.actors.get(actor).leader else {
        ActorGameServices::update_actor_rest(services, game, actor);
        return true;
    };
    if squared_actor_distance(game, actor, leader) > MAXIMUM_DISTANCE_SQUARED {
        release_bound_actor(state, game, services, actor, Some(record));
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(1);
        return true;
    }
    if game.actors.get(actor).quarry.is_some_and(|quarry| {
        game.actors
            .get(quarry)
            .state_flags
            .contains(ActorStateFlags::GONE)
    }) {
        game.actors.get_mut(actor).quarry = None;
    }
    if game.actors.get(actor).quarry.is_some() {
        let effect = game.effects.get_mut(record);
        effect.handler = DefinitionHandler::TamedFollowerTurn.id();
        effect.magnitude = QUARRY_STANDOFF;
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(1);
        return true;
    }
    let magnitude = game.effects.get(record).magnitude;
    if magnitude != 0
        && game
            .actors
            .get(actor)
            .state_flags
            .contains(ActorStateFlags::HUNTING)
    {
        let target = Position::new(
            (magnitude as u16 & 255) as u8,
            ((magnitude as u16) >> 8) as u8,
        );
        let position = game.actors.get(actor).position;
        if let Some(direction) = direction_from_delta(
            i16::from(target.row) - i16::from(position.row),
            i16::from(target.column) - i16::from(position.column),
        ) {
            services.try_actor_direction_fallbacks(game, actor, direction);
        }
        if game.actors.get(actor).position == target {
            game.effects.get_mut(record).magnitude = 0;
        }
    } else {
        ActorGameServices::update_actor_rest(services, game, actor);
    }
    true
}

/// Redraw the whole play screen: the dungeon heading, every panel stage
/// for the hero (+0x143), and a forced map redraw at the view corner
/// (+0x114/+0x116).
/// C: `effacts.c::redraw_current_game_screen`.
// @c-function redraw_current_game_screen
pub fn redraw_current_game_screen(
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
) {
    services.draw_dungeon_level_heading(game);
    if let Some(hero) = game.hero {
        ActorGameServices::refresh_creature_panel(services, game, hero);
    }
    EffectActionGameServices::redraw_map_viewport(services, game, true);
}

/// Trap-door near miss: play sound 6 and announce the escape.
/// C: `effacts.c::select_mode_six_and_show_text`.
// @c-function select_mode_six_and_show_text
pub fn select_mode_six_and_show_text(services: &mut impl EffectActionGameServices) -> bool {
    services.play_sound_effect(SoundEffect::AlternatingRise);
    services.write_message_line("you almost fall through a trap door!");
    true
}

/// Definition-handler wrapper: replace the unused target with the acting
/// creature and forward the item to the summoning trap.
/// C: `effacts.c::apply_current_action_pair`.
// @c-function apply_current_action_pair
pub fn apply_current_action_pair(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    item: Id<Item>,
) -> bool {
    spawn_timed_context_effect(state, game, services, item);
    true
}

/// Teleport a creature to an open square beside the acting creature:
/// erase and repaint its old square (with a message when the mover is
/// the hero), reattach it at the found position, and rescroll the view
/// when the hero moved out of it. The guard takes signed int differences --
/// the mover must sit at least two rows and two columns before the
/// caster's square, exactly as compiled.
/// C: `effacts.c::teleport_actor`.
// @c-function teleport_actor
pub fn teleport_actor(
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
) -> bool {
    const SCROLL_MARGIN: GameInt = 4;
    let Some(focus) = game.focus_actor else {
        return false;
    };
    let old_position = game.actors.get(actor).position;
    let focus_position = game.actors.get(focus).position;
    if i16::from(focus_position.row) - i16::from(old_position.row) < 2
        || i16::from(focus_position.column) - i16::from(old_position.column) < 2
    {
        return false;
    }
    services.play_sound_effect(SoundEffect::PairsDescending);
    detach_actor_from_cell(game, services, actor);
    if game.hero == Some(actor) {
        let glyph = CellGameServices::map_cell_glyph(services, game, old_position);
        game.map.cell_mut(old_position).screen.glyph = glyph.character;
        CellGameServices::draw_map_cell(services, game, old_position, glyph);
        services.write_message_line("you teleport");
    }
    game.map.cell_mut(old_position).screen.display_dirty = true;
    let destination = find_open_position(game, services, focus_position)
        .expect("teleport search must find an open square");
    place_cell_payload(game, services, Some(destination), actor);
    if game.hero == Some(actor) {
        if !CellGameServices::position_is_in_view(services, game, game.actors.get(actor).position) {
            services.adjust_scrolling_view(game, actor, SCROLL_MARGIN);
        }
        MenuGameServices::refresh_actor_view_edges(services, game, actor);
    }
    true
}

fn change_focus_glyph(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    glyph: u8,
    suffix: &str,
) -> bool {
    const ROLL_FACES: GameInt = 10;
    const CHANGE_AT_OR_ABOVE: GameInt = 6;
    let Some(actor) = game.focus_actor else {
        return false;
    };
    if game.actors.get(actor).glyph == glyph
        || services.random_below(ROLL_FACES) < CHANGE_AT_OR_ABOVE
    {
        return false;
    }
    game.actors.get_mut(actor).glyph = glyph;
    let position = game.actors.get(actor).position;
    let visible = game.hero.is_some_and(|hero| {
        CellGameServices::position_is_in_view(services, game, position)
            && CellGameServices::can_see_coordinate(services, game, hero, position)
    });
    if visible {
        let owner = describe_related_owner(&mut state.pool, game, services, actor);
        services.write_message_line(&format!("the {owner}{suffix}"));
    }
    mark_actor_square_dirty(game, actor);
    let cost = pace(game, services, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(cost);
    true
}

/// Turn the acting creature's glyph to 'b' (a bat) -- 40% chance, never
/// when it already is one -- announcing it when the hero can see the
/// square; marks the square changed and charges one minimum action.
/// C: `effacts.c::change_focus_glyph_b`.
// @c-function change_focus_glyph_b
pub fn change_focus_glyph_b(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
) -> bool {
    change_focus_glyph(state, game, services, b'b', " turns into a bat!")
}

/// Turn the acting creature's glyph back to 'V' (the vampire regains
/// his form) under the same odds, visibility message, and cost.
/// C: `effacts.c::change_focus_glyph_v`.
// @c-function change_focus_glyph_v
pub fn change_focus_glyph_v(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
) -> bool {
    change_focus_glyph(state, game, services, b'V', " regains his form!")
}

/// Turn the acting creature's glyph to 'a' (the message says wolf)
/// under the same odds, visibility message, and cost.
/// C: `effacts.c::change_focus_glyph_a`.
// @c-function change_focus_glyph_a
pub fn change_focus_glyph_a(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
) -> bool {
    change_focus_glyph(state, game, services, b'a', " turns into a wolf!")
}

fn lose_stat_pair(game: &mut GameState, actor: Id<Actor>, stat: usize) {
    let stats = &mut game.actors.get_mut(actor).stats;
    stats.working_stats[stat] = stats.working_stats[stat].wrapping_sub(1);
    stats.base_stats[stat] = stats.base_stats[stat].wrapping_sub(1);
}

/// The acting monster drains experience from its victim (transferring
/// the loss to itself), then walks the victim down through every level
/// its remaining experience no longer covers -- each lost level costing
/// the hero mana (rolled on wisdom for the caster classes, otherwise on
/// intelligence), a slice of maximum health rolled on constitution, and
/// class-dependent 30% chances of losing a stat pair. Per-class
/// thresholds double each level, clamped to +0x40000 a step.
/// C: `effacts.c::drain_experience_level`.
// @c-function drain_experience_level
pub fn drain_experience_level(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    victim: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const THRESHOLD_LEVEL_ADJUSTMENT: u8 = 2;
    const REQUIREMENT_INCREMENT: u32 = 262_144;
    const MAGNITUDE_DIVISOR: GameInt = 10;
    const BASE_LOSS: GameInt = 1;
    const EXPERIENCE_SCALE: u32 = 1_000;
    const STAT_ROLL: GameInt = 20;
    const COMMON_LIMIT: GameInt = 6;
    const UNCOMMON_LIMIT: GameInt = 3;
    const STAT_DIVISOR: GameInt = 3;
    const CASTER_CLASSES: [CharacterClass; 5] = [
        CharacterClass::Priest,
        CharacterClass::Druid,
        CharacterClass::Paladin,
        CharacterClass::Monk,
        CharacterClass::Bishop,
    ];
    const STRENGTH_CLASSES: [CharacterClass; 8] = [
        CharacterClass::Fighter,
        CharacterClass::Samurai,
        CharacterClass::Knight,
        CharacterClass::Assassin,
        CharacterClass::Ranger,
        CharacterClass::Ninja,
        CharacterClass::Paladin,
        CharacterClass::Monk,
    ];
    const INTELLIGENCE_CLASSES: [CharacterClass; 6] = [
        CharacterClass::Mage,
        CharacterClass::Illusionist,
        CharacterClass::Necromancer,
        CharacterClass::Alchemist,
        CharacterClass::Ranger,
        CharacterClass::Samurai,
    ];
    const DEXTERITY_CLASSES: [CharacterClass; 4] = [
        CharacterClass::Monk,
        CharacterClass::Thief,
        CharacterClass::Assassin,
        CharacterClass::Ninja,
    ];

    services.play_sound_effect(SoundEffect::HissContinuous);
    let Some(attacker) = game.focus_actor else {
        return true;
    };
    let attacker_name = describe_related_owner(&mut state.pool, game, services, attacker);
    services.write_message_line(&format!("the {attacker_name} leans closer!"));
    if !resolve_actor_attack(game, services, attacker, victim) {
        return true;
    }
    if game.hero == Some(victim) {
        services.write_message_line("your life force fades!");
    }
    let old_experience = game.actors.get(victim).stats.experience;
    let magnitude = game.effects.get(source).magnitude;
    let loss = (magnitude / MAGNITUDE_DIVISOR + BASE_LOSS) as u32 * EXPERIENCE_SCALE;
    // `threshold` was unsigned long in Turbo C, so underflow wraps and the
    // recovered `threshold < 0L` branch is intentionally unreachable.
    let threshold = old_experience.wrapping_sub(loss);
    let transferred = old_experience.wrapping_sub(threshold);
    game.actors.get_mut(attacker).stats.experience = game
        .actors
        .get(attacker)
        .stats
        .experience
        .wrapping_add(transferred);
    game.actors.get_mut(victim).stats.experience = threshold;

    let character_class = game.actors.get(victim).variant.0;
    loop {
        let level = game.actors.get(victim).level;
        let mut requirement = if level == 1 {
            0
        } else {
            game.bestiary
                .experience_requirement(crate::model::ActorVariant(character_class))
                .unwrap_or_default()
        };
        for _ in 0..level.saturating_sub(THRESHOLD_LEVEL_ADJUSTMENT) {
            requirement = if requirement < REQUIREMENT_INCREMENT {
                requirement.wrapping_add(requirement)
            } else {
                requirement.wrapping_add(REQUIREMENT_INCREMENT)
            };
        }
        if game.actors.get(victim).stats.experience >= requirement {
            break;
        }
        game.actors.get_mut(victim).level = level.wrapping_sub(1);
        if game.hero != Some(victim) {
            continue;
        }
        let player_class = CharacterClass::from_index(character_class)
            .expect("the hero has a playable character class");
        services.write_message_line("You lose an experience level!");
        services.write_message_line("you lose some mana!");
        let mana_stat = if CASTER_CLASSES.contains(&player_class) {
            ActorAttribute::Wisdom.index()
        } else {
            ActorAttribute::Intelligence.index()
        };
        let mana_roll = GameInt::from(game.actors.get(victim).stats.working_stats[mana_stat]);
        let mana_loss = services.random_below(mana_roll) / STAT_DIVISOR + BASE_LOSS;
        game.actors.get_mut(victim).stats.maximum_mana = game
            .actors
            .get(victim)
            .stats
            .maximum_mana
            .wrapping_sub(mana_loss as u8);

        for (classes, stat, message) in [
            (
                &STRENGTH_CLASSES[..],
                ActorAttribute::Strength.index(),
                "you feel weaker!",
            ),
            (
                &INTELLIGENCE_CLASSES[..],
                ActorAttribute::Intelligence.index(),
                "you feel stupider!",
            ),
            (
                &CASTER_CLASSES[..],
                ActorAttribute::Wisdom.index(),
                "you feel foolish!",
            ),
            (
                &DEXTERITY_CLASSES[..],
                ActorAttribute::Dexterity.index(),
                "you feel clumsier!",
            ),
        ] {
            if classes.contains(&player_class) && services.random_below(STAT_ROLL) < COMMON_LIMIT {
                services.write_message_line(message);
                lose_stat_pair(game, victim, stat);
            }
        }
        let constitution = GameInt::from(
            game.actors.get(victim).stats.working_stats[ActorAttribute::Constitution.index()],
        );
        let hit_point_loss = services.random_below(constitution) / STAT_DIVISOR;
        game.actors.get_mut(victim).stats.maximum_hit_points = game
            .actors
            .get(victim)
            .stats
            .maximum_hit_points
            .wrapping_sub(hit_point_loss);
        let constitution_limit = if STRENGTH_CLASSES.contains(&player_class) {
            COMMON_LIMIT
        } else {
            UNCOMMON_LIMIT
        };
        if services.random_below(STAT_ROLL) < constitution_limit {
            services.write_message_line("you feel feeble");
            lose_stat_pair(game, victim, ActorAttribute::Constitution.index());
        }
        ActorGameServices::draw_level(services, game, victim);
        ActorGameServices::refresh_creature_panel(services, game, victim);
    }
    if game.hero == Some(victim) {
        ActorGameServices::draw_experience(services, game, victim);
    }
    true
}

/// Return the player-facing summon monster by name.
/// C: `effacts.c::summon_monster_by_name`.
// @c-function summon_monster_by_name
pub fn summon_monster_by_name(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    _summoning_actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    services.write_message_line("summon monster: which one? ");
    let requested_name = MenuGameServices::read_text_input(services, 80);
    let mut selected = None;
    'species: for species in game.bestiary.species {
        for (variant, template) in species.variants.iter().enumerate() {
            if !text_different(template.name, &requested_name) {
                selected = Some((species.kind as usize, variant));
                break 'species;
            }
        }
    }
    if let Some((kind, variant)) = selected {
        let focus = game
            .focus_actor
            .expect("named summoning requires the acting creature");
        let origin = game.actors.get(focus).position;
        let strength = game.effects.get(effect).magnitude;
        populate_actors(
            &mut state.pool,
            game,
            services,
            ActorPopulationRequest {
                kind,
                variant: Some(variant),
                strength,
                requested: Some(1),
                origin,
            },
        );
    } else {
        services.write_message_line("no such monster");
    }
    true
}

/// Drain a creature bearing the selected holy or unholy aura effect. It loses
/// a sixth of
/// its hit points plus one and is banished below zero; the scream is
/// reported only when the hero is the acting creature.
/// C: `effacts.c::drain_aura_bearer`.
// @c-function drain_aura_bearer
pub fn drain_aura_bearer(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const DRAIN_DIVISOR: GameInt = 6;
    const DRAIN_BONUS: GameInt = 1;
    let aura = if game.effects.get(effect).kind == EffectKindId::PoisonItemCompanion.id() {
        EffectKindId::HolyAura
    } else {
        EffectKindId::UnholyAura
    };
    if game
        .effects
        .find_by_kind(game.actors.get(actor).effects, aura.id())
        .is_none()
    {
        return false;
    }
    if game.focus_actor == game.hero {
        let quality = if aura == EffectKindId::HolyAura {
            "holyness"
        } else {
            "unholyness"
        };
        services.write_message_line(&format!("the monster screams in rage at the {quality}"));
    }
    let hit_points = game.actors.get(actor).stats.hit_points;
    game.actors.get_mut(actor).stats.hit_points =
        hit_points.wrapping_sub(hit_points / DRAIN_DIVISOR + DRAIN_BONUS);
    if game.actors.get(actor).stats.hit_points < 0 {
        services.write_message_line("it is banished!");
        destroy_actor(&mut state.pool, game, services, actor);
        return true;
    }
    false
}

/// Delayed arrival: make a class-7 creature at level 20+d10; announce
/// it when the hero has a path to the acting creature's square; find an
/// open square near there, set the newcomer hunting, schedule its first
/// act one move ahead of the clock (charging the summoner a move too,
/// unless the summoner is the hero), place it, and link it into the
/// creatures-alive chain.
/// C: `effacts.c::spawn_timed_context_effect`.
// @c-function spawn_timed_context_effect
pub fn spawn_timed_context_effect(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    _item: Id<Item>,
) -> bool {
    const LEVEL_ROLL: GameInt = 10;
    const LEVEL_BASE: GameInt = 20;
    let level = services.random_below(LEVEL_ROLL) + LEVEL_BASE;
    let Some(created) = create_creature(
        &mut state.pool,
        game,
        services,
        Some(ActorSpeciesKind::Demon as usize),
        None,
        None,
        level,
    ) else {
        services.write_message_line("nothing arrives, WHEW!");
        return true;
    };
    let focus = game
        .focus_actor
        .expect("timed spawning requires the acting creature");
    let focus_position = game.actors.get(focus).position;
    if game.hero.is_some_and(|hero| {
        CellGameServices::can_see_coordinate(services, game, hero, focus_position)
    }) {
        services.write_message_line("you feel the air displace");
    }
    let destination = find_open_position(game, services, focus_position)
        .expect("timed spawn must find an open square");
    game.actors
        .get_mut(created)
        .state_flags
        .set_exclusive_mode(ActorStateFlags::HUNTING);
    let created_pace = pace(game, services, created);
    game.actors.get_mut(created).stored_moves = (game.game_clock as u16).wrapping_add(created_pace);
    if game.focus_actor != game.hero {
        let cost = pace(game, services, focus);
        game.actors.get_mut(focus).stored_moves =
            game.actors.get(focus).stored_moves.wrapping_add(cost);
    }
    place_cell_payload(game, services, Some(destination), created);
    game.prepend_creature(created);
    true
}

/// Conditional fire damage: the three master effects select high
/// temperaments, low temperaments, or the one vulnerable creature kind.
/// The vulnerable kind drops its quarry and stops noticing below one third
/// health. Whoever qualifies loses d(magnitude) plus the base damage and
/// dies below zero.
/// C: `effacts.c::apply_conditional_damage`.
// @c-function apply_conditional_damage
pub fn apply_conditional_damage(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const HIGH_TEMPERAMENT_MINIMUM: u8 = 6;
    const LOW_TEMPERAMENT_MAXIMUM: u8 = 2;
    const RETREAT_HEALTH_DIVISOR: GameInt = 3;
    const DAMAGE_BASE: GameInt = 5;
    let source = game.effects.get(effect).clone();
    let actor_record = game.actors.get(actor);
    match source.kind {
        kind if kind == ActionId::SlayEvil.record_kind()
            && actor_record.disposition.temperament() < HIGH_TEMPERAMENT_MINIMUM =>
        {
            return false;
        }
        kind if kind == ActionId::SlayGood.record_kind()
            && actor_record.disposition.temperament() > LOW_TEMPERAMENT_MAXIMUM =>
        {
            return false;
        }
        kind if kind == ActionId::SlayDragon.record_kind()
            && actor_record.kind_index != ActorSpeciesKind::Dragon as u8 =>
        {
            return false;
        }
        kind if kind == ActionId::SlayDragon.record_kind()
            && actor_record.stats.hit_points
                < actor_record.stats.maximum_hit_points / RETREAT_HEALTH_DIVISOR =>
        {
            services.write_message_line("it quits fighting you");
            game.actors.get_mut(actor).quarry = None;
            game.actors
                .get_mut(actor)
                .modes
                .insert(ActorModes::NEVER_NOTICES);
        }
        _ => {}
    }
    let damage = services.random_below(source.magnitude) + DAMAGE_BASE;
    game.actors.get_mut(actor).stats.hit_points =
        game.actors.get(actor).stats.hit_points.wrapping_sub(damage);
    services.write_message_line(if game.hero == Some(actor) {
        "it burns like fire!"
    } else {
        "it wails at the pain!"
    });
    if game.actors.get(actor).stats.hit_points < 0 {
        destroy_actor(&mut state.pool, game, services, actor);
    }
    false
}

/// Clear the cannot-see bit (0x80 in the modes byte at +0x30): report
/// the recovery -- or that the creature was never blind -- with wording
/// picked by whether it is the hero.
/// C: `effacts.c::clear_blindness_status`.
// @c-function clear_blindness_status
pub fn clear_blindness_status(
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
) -> bool {
    if game
        .actors
        .get(actor)
        .modes
        .contains(ActorModes::CANNOT_SEE)
    {
        services.write_message_line(if game.hero == Some(actor) {
            "you can see again!"
        } else {
            "the monster can see again"
        });
        game.actors
            .get_mut(actor)
            .modes
            .remove(ActorModes::CANNOT_SEE);
        return true;
    }
    services.write_message_line(if game.hero == Some(actor) {
        "you were not blind!"
    } else {
        "it was not blind!"
    });
    false
}

/// Mix the two potions the hero holds in his first two slots, charging
/// triple time. When either potion's tag-0x41c potency reaches the
/// mixer's level plus a third of it, they explode for d6 damage;
/// otherwise both are put down and destroyed and a fresh potion
/// (category 1, variant 0x0e) one level above the mixer lands in the
/// first slot.
/// C: `effacts.c::mix_carried_potions`.
// @c-function mix_carried_potions
pub fn mix_carried_potions(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
) -> bool {
    const TIME_MULTIPLIER: u16 = 3;
    const LEVEL_DIVISOR: GameInt = 3;
    const EXPLOSION_FACES: GameInt = 6;
    const RESULT_LEVEL_BONUS: GameInt = 1;
    if game.hero != Some(actor) {
        return false;
    }
    if game
        .actors
        .get(actor)
        .modes
        .contains(ActorModes::ACTION_BLOCKED)
    {
        let message = ItemCommandGameServices::action_blocked_message(services).to_owned();
        services.write_message_line(&message);
        return false;
    }
    let Some(equipment) = game.actors.get(actor).equipment.as_ref() else {
        services.write_message_line("you must have two potions!");
        return false;
    };
    let (Some(first), Some(second)) = (equipment.right_hand(), equipment.left_hand()) else {
        services.write_message_line("you must have two potions!");
        return false;
    };
    let Some(first_potency) = game
        .effects
        .find_by_tag(game.items.get(first).effects, EffectTagId::ItemShatter.id())
    else {
        services.write_message_line("you must have two potions!");
        return false;
    };
    let Some(second_potency) = game.effects.find_by_tag(
        game.items.get(second).effects,
        EffectTagId::ItemShatter.id(),
    ) else {
        services.write_message_line("you must have two potions!");
        return false;
    };
    services.write_message_line("you mix the potions together");
    services.write_message_line("you mutter several arcane incantations...");
    services.write_message_line("...XOTLY...ZORAMAFUS...DANEEN!");
    services.play_sound_effect(SoundEffect::RisingComplex);
    let cost = pace(game, services, actor).wrapping_mul(TIME_MULTIPLIER);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(cost);
    let level = GameInt::from(game.actors.get(actor).level);
    let threshold = level / LEVEL_DIVISOR + level;
    if threshold <= game.effects.get(first_potency).magnitude
        || threshold <= game.effects.get(second_potency).magnitude
    {
        services.write_message_line("you hear a rumbling sound...");
        services.play_sound_effect(SoundEffect::CrackleDescending);
        services.write_message_line("the potions explode!");
        let damage = services.random_below(EXPLOSION_FACES);
        game.actors.get_mut(actor).stats.hit_points =
            game.actors.get(actor).stats.hit_points.wrapping_sub(damage);
        if game.actors.get(actor).stats.hit_points < 0 {
            destroy_actor(&mut state.pool, game, services, actor);
            return false;
        }
    } else {
        let position = game.actors.get(actor).position;
        let slots = game
            .actors
            .get_mut(actor)
            .equipment
            .as_mut()
            .expect("potion mixing requires equipment slots");
        slots.set_right_hand(None);
        slots.set_left_hand(None);
        place_on_map(game, services, Some(position), Some(first));
        services.remove_item_record(game, first, true);
        place_on_map(game, services, Some(position), Some(second));
        services.remove_item_record(game, second, true);
        let result = manufacture_item(
            game,
            services,
            ItemManufactureRequest {
                item_class: ItemClass::GeneralItems as u8,
                kind: Some(GeneralItemKind::Potion as usize),
                variant: None,
                level: level + RESULT_LEVEL_BONUS,
                enchantment: None,
                property_group: None,
            },
        );
        game.actors
            .get_mut(actor)
            .equipment
            .as_mut()
            .expect("potion mixing requires equipment slots")
            .set_right_hand(result);
    }
    true
}

/// Fire the special object lying on the actor's square (one of two
/// specific item kind entries, matched by address). Level five and up
/// rolls d10: poison, cure, an attachment, or a master-table effect
/// (kinds with the top bit set, catalog 7) burst on the square; any
/// other roll makes the object vanish. The scratch record carries the
/// object's level as its magnitude -- creator arguments run kind,
/// strength, magnitude, tag, handler.
/// C: `effacts.c::activate_special_object`.
// @c-function activate_special_object
pub fn activate_special_object(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
) -> bool {
    const MINIMUM_LEVEL: GameInt = 5;
    const SELECTION_ROLL: GameInt = 10;
    const RANDOM_SPECIAL_ACTIONS: [ActionId; 13] = [
        ActionId::Speed,
        ActionId::Strength,
        ActionId::Dexterity,
        ActionId::Intelligence,
        ActionId::Wisdom,
        ActionId::Constitution,
        ActionId::Charisma,
        ActionId::Slowness,
        ActionId::Weakness,
        ActionId::Clumsiness,
        ActionId::Stupidity,
        ActionId::Irrationality,
        ActionId::Succuming,
    ];
    let position = game.actors.get(actor).position;
    let mut cursor = game.map.cell(position).floor_items;
    let mut special = None;
    while let Some(item) = cursor {
        let record = game.items.get(item);
        if game
            .item_catalog
            .kind(record.item_class, record.kind)
            .capabilities
            .contains(ItemKindCapabilities::SPECIAL_ACTIVATOR)
        {
            special = Some(item);
            break;
        }
        cursor = record.next;
    }
    let Some(object) = special else {
        return false;
    };
    if game.items.get(object).level < MINIMUM_LEVEL {
        services.write_message_line("Woweee!");
        return false;
    }
    let object_level = game.items.get(object).level;
    let generated = allocate_pool_record(&mut state.pool, game);
    *game.effects.get_mut(generated) = EffectRecord {
        magnitude: object_level,
        ..EffectRecord::default()
    };
    match services.random_below(SELECTION_ROLL) {
        1 => services.create_actor_attachment(game, actor, ActionId::Unholy.id()),
        2 => {
            let poison = game.effects.get(generated).clone();
            crate::worldsys::WorldGameServices::apply_poison(services, game, actor, poison);
        }
        3 => services.cure_poison(game, actor, generated),
        selection @ 4..=7 => {
            game.effects.get_mut(generated).kind = match selection {
                4 => ActionId::Hallucination.record_kind(),
                5 | 6 => RANDOM_SPECIAL_ACTIONS
                    [(services.random_below(RANDOM_SPECIAL_ACTIONS.len() as GameInt) - 1) as usize]
                    .record_kind(),
                _ => ActionId::Invisibility.record_kind(),
            };
            game.map.cell_mut(position).screen.display_dirty = true;
            services.execute_cell_position_callbacks(game, position, generated);
        }
        _ => {
            services.write_message_line("Hmmmmm...");
            let name = format_item_display_name(game, services, object);
            services.write_message_line(&format!("the{name} disappears!"));
            services.remove_item_record(game, object, true);
        }
    }
    free_record_chain(&mut state.pool, &mut game.effects, Some(generated));
    false
}

/// The group-teleport action: when the hero carries its enabling effect,
/// he picks a destination (rejected squares fall back to row/column zero),
/// his related records are collected, his old square is erased and
/// repainted, and the collected records are merged back in at the
/// target; the view rescrolls if he left it.
/// C: `effacts.c::teleport_group_action`.
// @c-function teleport_group_action
pub fn teleport_group_action(
    state: &mut EffectActionState,
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
) -> bool {
    const SCROLL_MARGIN: GameInt = 4;
    let hero = game.hero.expect("group teleport requires the hero");
    let mut destination = Position::default();
    if game
        .effects
        .find_by_kind(
            game.actors.get(hero).effects,
            EffectKindId::GroupTeleport.id(),
        )
        .is_some()
    {
        services.write_message_line("teleport group to where?");
        destination = ActorGameServices::pick_map_target(services, game, hero)
            .unwrap_or(game.actors.get(hero).position);
        if !cell_accepts_object(
            game,
            GameInt::from(destination.row),
            GameInt::from(destination.column),
        ) {
            destination = Position::default();
            services.write_message_line("sorry...");
        }
    }
    services.play_sound_effect(SoundEffect::PairsDescending);
    collect_party(&mut state.parley, game, hero);
    let old_position = game.actors.get(hero).position;
    detach_party_for_transit(&mut state.parley, game, services);
    let glyph = CellGameServices::map_cell_glyph(services, game, old_position);
    game.map.cell_mut(old_position).screen.glyph = glyph.character;
    game.map.cell_mut(old_position).screen.display_dirty = true;
    if CellGameServices::position_is_in_view(services, game, old_position) {
        CellGameServices::draw_map_cell(services, game, old_position, glyph);
    }
    replant_party(
        &mut state.parley,
        game,
        services,
        GameInt::from(destination.row),
        GameInt::from(destination.column),
    );
    if !CellGameServices::position_is_in_view(services, game, game.actors.get(hero).position) {
        services.adjust_scrolling_view(game, hero, SCROLL_MARGIN);
    }
    MenuGameServices::refresh_actor_view_edges(services, game, hero);
    let cost = pace(game, services, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(cost);
    true
}

fn charge_yell_action(
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
) {
    const MOVE_DIVISOR: u16 = 6;
    const MOVE_BONUS: u16 = 1;
    let cost = pace(game, services, actor) / MOVE_DIVISOR + MOVE_BONUS;
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(cost);
}

fn retask_follower_order(
    game: &mut GameState,
    actor: Id<Actor>,
    handler: GameInt,
    magnitude: GameInt,
) {
    if let Some(order) = game.effects.find_by_kind(
        game.actors.get(actor).effects,
        EffectKindId::FollowerPosition.id(),
    ) {
        let record = game.effects.get_mut(order);
        record.handler = handler;
        record.magnitude = magnitude;
    }
}

fn targeted_actor(
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
) -> Option<(Position, Option<Id<Actor>>)> {
    ActorGameServices::pick_map_target(services, game, actor)
        .map(|position| (position, game.map.cell(position).actor))
}

/// The Ctrl-Y yell command: shout at a monster tamed to you to exchange
/// goods, relay a cast/get/wear/takeoff order, retarget it (rewriting
/// its standing order), or set its standoff distance; yelling
/// at yourself retargets every tamed monster at once. Blocked by
/// confusion and by silence fields
/// on either square.
/// C: `effacts.c::yell_at_tamed_monster`.
// @c-function yell_at_tamed_monster
pub fn yell_at_tamed_monster(
    game: &mut GameState,
    services: &mut impl EffectActionGameServices,
    actor: Id<Actor>,
) -> bool {
    const DEFAULT_STANDOFF: GameInt = 2;
    const ADJACENT_DISTANCE: i16 = 1;
    const STANDOFF_MINIMUM: GameInt = 2;
    const STANDOFF_MAXIMUM: GameInt = 10;
    const TARGET_COLUMN_SHIFT: u32 = 8;

    if game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::Confusion.id())
        .is_some()
    {
        services.write_message_line("you are too confused!");
        return false;
    }
    services.write_message_line("yell at who?");
    let Some((_, Some(tamed_monster))) = targeted_actor(game, services, actor) else {
        services.write_message_line("no monster here");
        return false;
    };
    let monster_position = game.actors.get(tamed_monster).position;
    let actor_position = game.actors.get(actor).position;
    let silenced = [monster_position, actor_position]
        .into_iter()
        .any(|position| {
            game.effects
                .find_by_kind(
                    game.map.cell(position).effects,
                    EffectKindId::SilencingField.id(),
                )
                .is_some()
        });
    if silenced {
        services.write_message_line("he can't hear you above the silence!");
        return false;
    }
    if let Some(hero) = game.hero {
        services.create_actor_position_record(game, hero);
    }
    if game.actors.get(tamed_monster).leader != Some(actor) && game.hero != Some(tamed_monster) {
        services.write_message_line("monster not tamed to you!");
        if !game
            .actors
            .get(tamed_monster)
            .state_flags
            .contains(ActorStateFlags::ASLEEP)
        {
            return false;
        }
        services.write_message_line("he wakes up!");
        game.actors
            .get_mut(tamed_monster)
            .state_flags
            .set_exclusive_mode(ActorStateFlags::HUNTING);
        return false;
    }
    if game
        .actors
        .get(tamed_monster)
        .state_flags
        .contains(ActorStateFlags::ASLEEP)
        && game.hero != Some(tamed_monster)
    {
        services.write_message_line("he wakes up");
        game.actors
            .get_mut(tamed_monster)
            .state_flags
            .set_exclusive_mode(ActorStateFlags::HUNTING);
    }
    if game
        .effects
        .find_by_kind(
            game.actors.get(tamed_monster).effects,
            EffectKindId::Confusion.id(),
        )
        .is_some()
    {
        services.write_message_line("he's too confused");
        return false;
    }

    if game.hero == Some(tamed_monster) {
        services.write_message_line("target all tamed to who?");
        let target = targeted_actor(game, services, actor).and_then(|(_, target)| target);
        let target = target.filter(|target| Some(*target) != game.hero);
        let mut confirmed_clear = false;
        if target.is_none() {
            services.write_message_line("clear all tamed monsters' targets? (y/n)");
            confirmed_clear = services.read_key_code() == u16::from(b'y');
            if !confirmed_clear {
                return false;
            }
        }
        for follower in game.creature_ids() {
            if game.actors.get(follower).leader == game.hero && Some(follower) != target {
                game.actors.get_mut(follower).quarry = target;
                retask_follower_order(
                    game,
                    follower,
                    DefinitionHandler::TamedFollowerTurn.id(),
                    DEFAULT_STANDOFF,
                );
            }
        }
        if !confirmed_clear {
            services.write_message_line("they all move to attack");
        }
        charge_yell_action(game, services, actor);
        return true;
    }

    services.write_message_line("select target");
    let selected = targeted_actor(game, services, actor);
    let (target_position, target_actor) =
        selected.unwrap_or((game.actors.get(tamed_monster).position, None));

    if game.actors.get(tamed_monster).leader == target_actor {
        let actor_position = game.actors.get(actor).position;
        let follower_position = game.actors.get(tamed_monster).position;
        if (i16::from(actor_position.row) - i16::from(follower_position.row)).abs()
            > ADJACENT_DISTANCE
            || (i16::from(actor_position.column) - i16::from(follower_position.column)).abs()
                > ADJACENT_DISTANCE
        {
            services.write_message_line("slave too far for exchange of goods");
            return false;
        }

        let mut next_choice = None;
        loop {
            if next_choice.is_none() {
                services.write_message_line("Exchange goods with slave");
                services.write_message_line("(g)ive, (t)ake <esc>");
            }
            let key = next_choice
                .take()
                .unwrap_or_else(|| services.read_key_code());
            let (source, destination) = match key as u8 {
                b'g' => (actor, tamed_monster),
                b't' => (tamed_monster, actor),
                _ => {
                    services.write_message_line("exchange nothing");
                    retask_follower_order(
                        game,
                        tamed_monster,
                        DefinitionHandler::TamedFollowerTurn.id(),
                        DEFAULT_STANDOFF,
                    );
                    redraw_current_game_screen(game, services);
                    return false;
                }
            };
            let transferred = services.exchange_object(game, source, destination);
            if let Some(item) = transferred {
                if destination == tamed_monster {
                    let record = game.items.get(item);
                    let descriptor = &game
                        .item_catalog
                        .kind(record.item_class, record.kind)
                        .variants[usize::from(record.variant)];
                    if descriptor.categories & ItemCategoryFlags::WEARABLE_OR_EDIBLE.bits() != 0 {
                        unlink_actor_node(game, services, destination, item);
                        let position = game.actors.get(tamed_monster).position;
                        game.items.get_mut(item).row = position.row;
                        game.items.get_mut(item).column = position.column;
                        ItemCommandGameServices::run_item_tag_until_handled(
                            services,
                            game,
                            item,
                            EffectTagId::ItemUse.id(),
                        );
                        let name = format_item_display_name(game, services, item);
                        services.write_message_line(&format!("it eats the{name}"));
                        place_on_map(game, services, Some(position), Some(item));
                        CommandGameServices::remove_item_record(services, game, item, true);
                    }
                }
            } else {
                services.write_message_line("Quit (y/n/<esc>)?");
                if services.read_key_code() != u16::from(b'n') {
                    redraw_current_game_screen(game, services);
                    retask_follower_order(
                        game,
                        tamed_monster,
                        DefinitionHandler::TamedFollowerTurn.id(),
                        DEFAULT_STANDOFF,
                    );
                    game.actors.get_mut(actor).stored_moves =
                        game.actors.get(actor).stored_moves.wrapping_add(1);
                    return true;
                }
            }
            charge_yell_action(game, services, actor);
            services.write_message_line("More (y/n/<esc>)?");
            let key = services.read_key_code();
            if key == GameKey::Escape.code() {
                redraw_current_game_screen(game, services);
                retask_follower_order(
                    game,
                    tamed_monster,
                    DefinitionHandler::TamedFollowerTurn.id(),
                    DEFAULT_STANDOFF,
                );
                game.actors.get_mut(actor).stored_moves =
                    game.actors.get(actor).stored_moves.wrapping_add(1);
                return true;
            }
            if key != u16::from(b'n') {
                next_choice = Some(key);
            }
        }
    }

    let Some(standing_order) = game.effects.find_by_kind(
        game.actors.get(tamed_monster).effects,
        EffectKindId::FollowerPosition.id(),
    ) else {
        return false;
    };
    if target_actor == Some(tamed_monster) {
        services.write_message_line("(c)ast (g)et (w)ear (t)akeoff (CR to untarget) <esc> ");
        let key = services.read_key_code();
        services.echo_command_key(key as u8);
        match key as u8 {
            b'c' => {
                services.cast_spell_for(game, tamed_monster);
            }
            command @ (b'g' | b'w' | b't') => loop {
                match command {
                    b'g' => services.get_item_from_pack(game, tamed_monster),
                    b'w' => services.wear_item_for(game, tamed_monster),
                    _ => services.take_off_item_for(game, tamed_monster),
                }
                charge_yell_action(game, services, actor);
                services.write_message_line("more? ");
                let more = services.read_key_code();
                services.echo_command_key(more as u8);
                if more != u16::from(b'y') {
                    return true;
                }
            },
            _ if key == GameKey::Escape.code() => {
                game.actors.get_mut(actor).stored_moves =
                    game.actors.get(actor).stored_moves.wrapping_add(1);
                services.write_message_line("aborted");
                return false;
            }
            _ => {
                services.write_message_line("monster is untargeted");
                game.actors.get_mut(tamed_monster).quarry = None;
                charge_yell_action(game, services, actor);
                services.write_message_line("monster moves to follow");
                game.effects.get_mut(standing_order).handler =
                    DefinitionHandler::TamedFollowerTurn.id();
                services.write_message_line("enter standoff distance  < 10 steps ");
                let distance = MenuGameServices::read_text_input(services, 80)
                    .trim()
                    .parse::<GameInt>()
                    .unwrap_or_default()
                    .clamp(STANDOFF_MINIMUM, STANDOFF_MAXIMUM);
                game.effects.get_mut(standing_order).magnitude = distance;
                return true;
            }
        }
    } else if let Some(target) = target_actor {
        services.write_message_line("it moves to attack");
        let order = game.effects.get_mut(standing_order);
        order.handler = DefinitionHandler::TamedFollowerTurn.id();
        order.magnitude = DEFAULT_STANDOFF;
        let follower_position = game.actors.get(tamed_monster).position;
        if !CellGameServices::actor_is_visible_from(services, game, follower_position, target) {
            services.write_message_line("it can't seem to see the enemy!");
        }
        game.actors.get_mut(tamed_monster).quarry = Some(target);
    } else {
        services.write_message_line("it moves to the location");
        let packed = (GameWord::from(target_position.column) << TARGET_COLUMN_SHIFT)
            | GameWord::from(target_position.row);
        let order = game.effects.get_mut(standing_order);
        order.handler = DefinitionHandler::NpcSeekWanderTick.id();
        order.magnitude = packed as GameInt;
    }
    charge_yell_action(game, services, actor);
    true
}
