//! Direct translation of `recomp/source/itemall.c`.
//!
//! This unit owns definition-driven status effects, hazards, traps, item
//! crafting and transcription, projectile/forced movement, and several item
//! effect handlers. Native records are typed arena identities; action-table
//! handler numbers remain typed selectors dispatched by the final game
//! composition.

use crate::actorsys::{create_creature, destroy_actor};
use crate::catalog_symbols::{ActionId, EffectKindId, EffectTagId};
use crate::cellrm::{
    add_actor_to_cell, add_object_chain_to_cell, cell_accepts_object, detach_actor_from_cell,
    place_cell_payload, place_on_map, CellGameServices,
};
use crate::commands::{
    intercept_damage_with_shield, list_pack_spellbooks, list_spellbook_pages, resolve_item_impact,
    CommandState,
};
use crate::effacts::EffectActionGameServices;
use crate::menuall::{
    add_text_list_entry, clear_screen_entries, select_ability_from_menu, select_menu_list_record,
    MenuTarget,
};
use crate::model::{
    action_definition_from_record_kind, ActionDefinitionFlags, Actor, ActorAttribute, ActorModes,
    ActorStateFlags, CraftAttachmentKind, Direction, EffectFlags, EffectRecord, EventCallback,
    GameInt, GameState, GameWord, Id, Item, ItemClass, ItemFlags, ItemKindCapabilities, Position,
    TerrainFixtureKind, TerrainKind, TrapKind, TrapVariant,
};
use crate::parley::{attack_speed_tier, resolve_actor_attack, run_to_hit_handlers};
use crate::platform::SoundEffect;
use crate::poolmem::{allocate_pool_record, free_record_chain, release_item_chain, PoolState};
use crate::runtime::dispatch::DefinitionHandler;
use crate::typeall::{apply_bounded_area, refresh_actor_view_edges, TypeGameServices};
use crate::worldsys::{
    attach_generation_record, format_item_display_name, manufacture_item, map_cell_glyph,
    ItemManufactureRequest, WorldGameServices,
};

const PERCENT_ROLL_FACES: GameInt = 100;

const DEFINITION_REDUCTION_DIVISOR: GameInt = 5;
const DEFINITION_REDUCTION_BASE: GameInt = 1;
const DEFINITION_QUADRUPLE_MULTIPLIER: GameInt = 4;

const AREA_HALF_DIVISOR: GameInt = 2;
const AREA_SMALL_DIVISOR: GameInt = 7;
const AREA_BASE_MAGNITUDE: GameInt = 1;
const SCHEDULE_NEXT_TURN: GameInt = 1;

/// Property-group row selected when an effect creates a field trap.
///
/// These are sparse recovered catalog keys rather than magnitudes. Naming the
/// two legal choices prevents the old list offsets from leaking into logic.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(usize)]
enum CreatedFieldPropertyGroup {
    /// Field created for a non-hero focus actor.
    OtherActor = 21,
    /// Field created while the hero is the focus actor.
    Hero = 24,
}

#[derive(Clone, Debug, Default, serde::Deserialize, serde::Serialize)]
/// Persistent state for item operations.
pub struct ItemState {
    /// Nested command/menu/pool state needed by item callbacks.
    pub command: CommandState,
}

/// Cross-unit operations used by the recovered item/effect system. Handler
/// selectors and host presentation stay explicit so no integer is converted
/// into a native function pointer.
pub trait ItemGameServices: TypeGameServices + EffectActionGameServices {
    /// Schedule an effect callback on the recovered game clock.
    fn schedule_effect_event(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Option<Id<EffectRecord>>,
        delay: GameInt,
        callback: EventCallback,
        argument: GameInt,
    );
    /// Mark terrain grid.
    fn mark_terrain_grid(&mut self, game: &mut GameState);
    /// Draw hit points.
    fn draw_hit_points(&mut self, game: &GameState, actor: Id<Actor>);
    /// Dispatch mutating item handler.
    fn dispatch_mutating_item_handler(
        &mut self,
        game: &mut GameState,
        handler: GameInt,
        owner: Id<Item>,
        effect: Id<EffectRecord>,
    ) -> GameInt;
    /// Run item effects for actor.
    fn run_item_effects_for_actor(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
        actor: Id<Actor>,
    ) -> bool;
    /// Resolve actor collision.
    fn resolve_actor_collision(
        &mut self,
        game: &mut GameState,
        moving: Id<Actor>,
        occupant: Id<Actor>,
    );
    /// Apply position damage.
    fn apply_position_damage(&mut self, game: &mut GameState, actor: Id<Actor>, feature: Id<Item>);
    /// Draw one projectile step and erase its previous glyph.
    fn animate_projectile_step(&mut self, game: &mut GameState, position: Position, glyph: u8);
    /// Test whether an item record's position lies in the viewport.
    fn record_is_in_view(&mut self, game: &GameState, actor: Id<Actor>) -> bool;
    /// Recenter the viewport after an effect forcibly moves the player.
    fn adjust_view_after_forced_move(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        margin: GameInt,
    );
}

fn action_id(effect: &EffectRecord) -> u16 {
    action_definition_from_record_kind(effect.kind)
        .expect("definition-driven item effects store an action identity")
}

fn action_mask(definition: &crate::model::ActionDefinition) -> GameWord {
    definition.applicability.clear_mask()
}

fn transformed_amount(flags: ActionDefinitionFlags, mut amount: GameInt) -> GameInt {
    if flags.contains(ActionDefinitionFlags::REDUCES_AMOUNT) {
        amount = amount / DEFINITION_REDUCTION_DIVISOR + DEFINITION_REDUCTION_BASE;
    }
    if flags.contains(ActionDefinitionFlags::QUADRUPLES_AMOUNT) {
        amount = amount.wrapping_mul(DEFINITION_QUADRUPLE_MULTIPLIER);
    }
    if flags.contains(ActionDefinitionFlags::NEGATES_AMOUNT) {
        amount = amount.wrapping_neg();
    }
    amount
}

fn actor_effect(game: &GameState, actor: Id<Actor>, kind: GameWord) -> Option<Id<EffectRecord>> {
    game.effects
        .find_by_kind(game.actors.get(actor).effects, kind)
}

fn item_effect(game: &GameState, item: Id<Item>, kind: GameWord) -> Option<Id<EffectRecord>> {
    game.effects
        .find_by_kind(game.items.get(item).effects, kind)
}

fn actor_visible_to_hero(
    game: &GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
) -> bool {
    game.hero.is_some_and(|hero| {
        CellGameServices::can_see_coordinate(services, game, hero, game.actors.get(actor).position)
    })
}

pub(crate) fn prepend_actor_effect(
    pool: &mut PoolState,
    game: &mut GameState,
    actor: Id<Actor>,
    mut record: EffectRecord,
) -> Id<EffectRecord> {
    let id = allocate_pool_record(pool, game);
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

pub(crate) fn insert_effect_after(
    pool: &mut PoolState,
    game: &mut GameState,
    previous: Id<EffectRecord>,
    mut record: EffectRecord,
) -> Id<EffectRecord> {
    let id = allocate_pool_record(pool, game);
    let next = game.effects.get(previous).next;
    record.previous = Some(previous);
    record.next = next;
    *game.effects.get_mut(id) = record;
    game.effects.get_mut(previous).next = Some(id);
    if let Some(next) = next {
        game.effects.get_mut(next).previous = Some(id);
    }
    id
}

pub(crate) fn detach_actor_effect(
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

/// Detach exactly one chained effect group. The continuation flag belongs to
/// the record before the link, matching the recovered intrusive-list rule.
pub(crate) fn detach_actor_effect_run(
    pool: &mut PoolState,
    game: &mut GameState,
    actor: Id<Actor>,
    first: Id<EffectRecord>,
) {
    let previous = game.effects.get(first).previous;
    let mut last = first;
    while game.effects.get(last).flags.contains(EffectFlags::CHAINED) {
        let Some(next) = game.effects.get(last).next else {
            break;
        };
        last = next;
    }
    let after = game.effects.get(last).next;
    if let Some(previous) = previous {
        game.effects.get_mut(previous).next = after;
    } else {
        game.actors.get_mut(actor).effects = after;
    }
    if let Some(after) = after {
        game.effects.get_mut(after).previous = previous;
    }
    game.effects.get_mut(last).next = None;
    game.effects.get_mut(first).previous = None;
    free_record_chain(pool, &mut game.effects, Some(first));
}

pub(crate) fn detach_item_effect_run(
    pool: &mut PoolState,
    game: &mut GameState,
    item: Id<Item>,
    first: Id<EffectRecord>,
) {
    let previous = game.effects.get(first).previous;
    let mut last = first;
    while game.effects.get(last).flags.contains(EffectFlags::CHAINED) {
        let Some(next) = game.effects.get(last).next else {
            break;
        };
        last = next;
    }
    let after = game.effects.get(last).next;
    if let Some(previous) = previous {
        game.effects.get_mut(previous).next = after;
    } else {
        game.items.get_mut(item).effects = after;
    }
    if let Some(after) = after {
        game.effects.get_mut(after).previous = previous;
    }
    game.effects.get_mut(last).next = None;
    game.effects.get_mut(first).previous = None;
    free_record_chain(pool, &mut game.effects, Some(first));
}

fn mark_all_actor_squares_dirty(game: &mut GameState) {
    for actor in game.creature_ids() {
        let position = game.actors.get(actor).position;
        game.map.cell_mut(position).screen.display_dirty = true;
    }
}

/// Unlink an item from its owner's pack, report what happened to it
/// (`"A <kind> in your pack is <status>"`), clear its position, and hand
/// it to remove_actor_record.
/// C: `itemall.c::unlink_inventory_node`.
// @c-function unlink_inventory_node
pub fn unlink_inventory_node(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    owner: Id<Actor>,
    node: Id<Item>,
    status_text: &str,
) -> bool {
    let snapshot = game.items.get(node).clone();
    if game.actors.get(owner).inventory == Some(node) {
        game.actors.get_mut(owner).inventory = snapshot.next;
    }
    if let Some(previous) = snapshot.previous {
        game.items.get_mut(previous).next = snapshot.next;
    }
    if let Some(next) = snapshot.next {
        game.items.get_mut(next).previous = snapshot.previous;
    }
    let kind_name = game
        .item_catalog
        .kind(snapshot.item_class, snapshot.kind)
        .name;
    services.write_message_line(&format!("A {kind_name} in your pack is {status_text}"));
    let record = game.items.get_mut(node);
    record.previous = None;
    record.next = None;
    record.row = 0;
    record.column = 0;
    release_item_chain(&mut state.command.pool, game, Some(node));
    false
}

/// Select one of the three mutually exclusive low state bits, clearing
/// the other two (image 0x33709; catalog SET_STATE).
/// C: `itemall.c::set_record_state`.
// @c-function set_record_state
pub fn set_record_state(game: &mut GameState, actor: Id<Actor>, mode: u8) -> bool {
    game.actors
        .get_mut(actor)
        .state_flags
        .set_exclusive_mode(mode);
    false
}

/// Clear mode bits on a creature, unless it is no longer there.
/// C: `itemall.c::clear_other_flags`.
// @c-function clear_other_flags
pub fn clear_other_flags(game: &mut GameState, actor: Id<Actor>, mask: u8) -> bool {
    if !game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        game.actors.get_mut(actor).modes.clear_mask(mask);
    }
    true
}

/// Resolve an elemental strike on a creature: report the hit (sound 15)
/// when the hero is the victim or can see it, turn a struck bystander
/// against an acting hero, then roll damage — d(amount/7+1) plus the
/// definition's bonus plus two — cut by the victim's resistance_kind
/// effects (tripled for non-heroes, capped at 90%).  A struck hero may
/// have a burnable pack item burned (definitions 0x26/0x4f/0x12/0x38/
/// 0x3e) or a burstable one burst (0x51/0x14/0x37/0x3d), each 34% per
/// candidate.  Victims below zero hits die; sleepers wake; any kind-0x1a
/// record is cleared.
/// C: `itemall.c::resolve_strike_damage`.
// @c-function resolve_strike_damage
pub fn resolve_strike_damage(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const NONHERO_RESISTANCE_MULTIPLIER: GameInt = 3;
    const MAXIMUM_RESISTANCE_PERCENT: GameInt = 90;
    const DAMAGE_DIE_DIVISOR: GameInt = 7;
    const BASE_DAMAGE: GameInt = 2;
    const ITEM_DAMAGE_CHANCE: GameInt = 34;
    const BURN_STRIKES: [ActionId; 5] = [
        ActionId::FireBolt,
        ActionId::Fireball,
        ActionId::Burning,
        ActionId::LineOfFire,
        ActionId::SheetOfFire,
    ];
    const BURST_STRIKES: [ActionId; 4] = [
        ActionId::ColdBall,
        ActionId::Freeze,
        ActionId::LineOfCold,
        ActionId::SheetOfCold,
    ];

    let definition_id = action_id(game.effects.get(source));
    let definition = game.type_catalog.required_action(definition_id).clone();
    let source_amount = game.effects.get(source).magnitude;
    let position = game.actors.get(actor).position;
    game.map.cell_mut(position).screen.display_dirty = true;

    if game.hero == Some(actor) {
        services.play_sound_effect(SoundEffect::CrackleRising);
        services.write_message_line(&format!("a{} hits you!", definition.name));
    } else if actor_visible_to_hero(game, services, actor) {
        services.play_sound_effect(SoundEffect::CrackleRising);
        let name = WorldGameServices::describe_actor(services, game, actor);
        services.write_message_line(&format!("a{} hits the {name}!", definition.name));
    }
    if game.focus_actor != Some(actor)
        && game.actors.get(actor).leader.is_none()
        && game.focus_actor == game.hero
    {
        game.actors.get_mut(actor).quarry = game.focus_actor;
    }

    let mut resistance = crate::itemcmd::ItemCommandGameServices::total_actor_effect(
        services,
        game,
        actor,
        definition.effect_kind.record_kind(),
        0,
    );
    if game.hero != Some(actor) {
        resistance = resistance.wrapping_mul(NONHERO_RESISTANCE_MULTIPLIER);
    }
    resistance = resistance.min(MAXIMUM_RESISTANCE_PERCENT);
    let mut damage = WorldGameServices::roll_dice_total(
        services,
        1,
        source_amount / DAMAGE_DIE_DIVISOR + 1,
        definition.expiry.duration_scale(),
    );
    damage = damage.wrapping_add(BASE_DAMAGE);
    damage -= damage * resistance / PERCENT_ROLL_FACES;
    damage = damage.max(0);
    if damage == 0 {
        if game.hero == Some(actor) {
            services.write_message_line("you resist the effect!");
        } else if actor_visible_to_hero(game, services, actor) {
            let name = WorldGameServices::describe_actor(services, game, actor);
            services.write_message_line(&format!("the {name} resists the effect!"));
        }
    }
    game.actors.get_mut(actor).stats.hit_points -= damage;
    if game.hero == Some(actor) {
        services.draw_hit_points(game, actor);
        let damaging_capability = if BURN_STRIKES
            .iter()
            .any(|action| action.id() == definition_id)
        {
            Some((ItemKindCapabilities::SCROLL, "burned"))
        } else if BURST_STRIKES
            .iter()
            .any(|action| action.id() == definition_id)
        {
            Some((ItemKindCapabilities::POTION, "burst"))
        } else {
            None
        };
        if let Some((capability, status)) = damaging_capability {
            if services.random_below(PERCENT_ROLL_FACES) < source_amount {
                let mut item = game.actors.get(actor).inventory;
                while let Some(current) = item {
                    let next = game.items.get(current).next;
                    let record = game.items.get(current);
                    if game
                        .item_catalog
                        .kind(record.item_class, record.kind)
                        .capabilities
                        .contains(capability)
                        && services.random_below(PERCENT_ROLL_FACES) < ITEM_DAMAGE_CHANCE
                    {
                        unlink_inventory_node(state, game, services, actor, current, status);
                        break;
                    }
                    item = next;
                }
            }
        }
    }
    if game.actors.get(actor).stats.hit_points < 0 {
        let _ = destroy_actor(&mut state.command.pool, game, services, actor);
        return true;
    }
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::ASLEEP)
    {
        set_record_state(game, actor, ActorStateFlags::HUNTING);
        if actor_visible_to_hero(game, services, actor) {
            services.write_message_line("it wakes up....");
        }
    }
    crate::typeall::visible_actor_reaction(&mut state.command.pool, game, services, actor);
    if let Some(effect) = actor_effect(game, actor, EffectKindId::Wandering.id()) {
        detach_actor_effect(&mut state.command.pool, game, actor, effect);
    }
    false
}

/// Apply an effect definition to a creature: stack the amount onto an
/// existing record of the same kind, or create a fresh one (with a
/// kind-0x49 companion carrying the definition index) — flag-style
/// definitions (0x4000/0x8000) set state or mode bits instead of a
/// magnitude.  Unless suppressed (bit 8), an expiry event is scheduled
/// at duration_scale * amount ticks (0xae repeats, 0x8e removes), and
/// the condition text is reported to whoever can see it.
/// C: `itemall.c::apply_definition_effect`.
// @c-function apply_definition_effect
pub fn apply_definition_effect(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
        || game.effects.get(source).flags.0 == EffectFlags::FREED
    {
        return true;
    }
    let source_record = game.effects.get(source).clone();
    let definition_id = action_id(&source_record);
    let definition = game.type_catalog.required_action(definition_id).clone();
    let effect_kind = definition.effect_kind.record_kind();
    let mut existing = None;
    if definition.flags.contains(ActionDefinitionFlags::UNIQUE) {
        existing = actor_effect(game, actor, effect_kind);
        if existing.is_some() {
            return false;
        }
    }
    if definition
        .flags
        .contains(ActionDefinitionFlags::INVALIDATES_ACTORS)
    {
        mark_all_actor_squares_dirty(game);
    }
    if definition
        .flags
        .contains(ActionDefinitionFlags::STACKS_AMOUNT)
    {
        existing = actor_effect(game, actor, effect_kind);
    }
    let amount = transformed_amount(definition.flags, source_record.magnitude);
    let effect = if let Some(existing) = existing {
        game.effects.get_mut(existing).magnitude =
            game.effects.get(existing).magnitude.wrapping_add(amount);
        existing
    } else {
        let mask = action_mask(&definition);
        let tag = if definition
            .flags
            .contains(ActionDefinitionFlags::MODIFIES_STATE)
        {
            game.actors.get_mut(actor).state_flags.insert(mask as u8);
            0
        } else if definition
            .flags
            .contains(ActionDefinitionFlags::MODIFIES_MODES)
        {
            game.actors.get_mut(actor).modes.insert(mask as u8);
            0
        } else {
            mask
        };
        let strength = if !definition
            .flags
            .contains(ActionDefinitionFlags::ZEROES_STRENGTH)
        {
            definition.strength as GameInt
        } else {
            0
        };
        let effect = prepend_actor_effect(
            &mut state.command.pool,
            game,
            actor,
            EffectRecord {
                kind: effect_kind,
                strength,
                magnitude: amount,
                tag,
                handler: definition.created_record_handler,
                ..EffectRecord::default()
            },
        );
        insert_effect_after(
            &mut state.command.pool,
            game,
            effect,
            EffectRecord {
                kind: EffectKindId::TimedHeroMarker.id(),
                magnitude: definition_id as GameInt,
                ..EffectRecord::default()
            },
        );
        game.effects
            .get_mut(effect)
            .flags
            .insert(EffectFlags::CHAINED);
        effect
    };

    if !source_record.flags.contains(EffectFlags::SUPPRESSES_EVENT)
        && !definition
            .flags
            .contains(ActionDefinitionFlags::SUPPRESSES_EVENT)
    {
        let (callback, argument) = if definition
            .flags
            .contains(ActionDefinitionFlags::STACKS_AMOUNT)
        {
            (
                EventCallback::EffectHandler(DefinitionHandler::UpdateTimedEffect.id()),
                amount,
            )
        } else {
            (
                EventCallback::EffectHandler(DefinitionHandler::DetachAndFreeEffect.id()),
                0,
            )
        };
        services.schedule_effect_event(
            game,
            actor,
            Some(effect),
            definition
                .expiry
                .duration_scale()
                .wrapping_mul(source_record.magnitude),
            callback,
            argument,
        );
    }
    if !definition.condition_text.is_empty() {
        if game.hero == Some(actor) {
            services.write_message_line(&format!("you are {}", definition.condition_text));
        } else if actor_visible_to_hero(game, services, actor) {
            let name = WorldGameServices::describe_actor(services, game, actor);
            services.write_message_line(&format!("the {name} is {}", definition.condition_text));
        }
    }
    false
}

/// Count a timed effect down by the given amount.  While it still runs
/// on the hero and its companion record is a hero effect (kind 0x49),
/// reprint the fading condition from the master variant table (+0x1b of
/// the 33-byte entry); at exactly zero remove the effect.  Freed records
/// (flags 0x80) and gone actors are skipped.
/// C: `itemall.c::update_timed_effect`.
// @c-function update_timed_effect
pub fn update_timed_effect(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
    amount: GameInt,
) -> bool {
    if game.effects.get(effect).flags.0 != EffectFlags::FREED
        && !game
            .actors
            .get(actor)
            .state_flags
            .contains(ActorStateFlags::GONE)
    {
        game.effects.get_mut(effect).magnitude -= amount;
        let remaining = game.effects.get(effect).magnitude;
        if remaining != 0 && game.hero == Some(actor) {
            if let Some(companion) = game.effects.get(effect).next {
                if game.effects.get(companion).kind == EffectKindId::TimedHeroMarker.id() {
                    let definition_id = game.effects.get(companion).magnitude as u16;
                    let text = &game
                        .type_catalog
                        .required_action(definition_id)
                        .condition_text;
                    services.write_message_line(&format!("you are no longer as {text}"));
                }
            }
        }
        if remaining == 0 {
            detach_actor_effect_run(&mut state.command.pool, game, actor, effect);
        }
    }
    true
}

/// Unwind an applied definition from the creature standing on the
/// source's square: countdown definitions (flag 2) pay the amount off
/// and report the fading condition; exact-match effects are removed
/// along with their flagged group.  Once no record of the kind remains,
/// flag 0x4000 definitions repair the state byte and flag 0x8000 ones
/// the mode byte through the actor flag mask.
/// C: `itemall.c::apply_actor_effect`.
// @c-function apply_actor_effect
pub fn apply_actor_effect(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    source: Id<Item>,
    action: Id<EffectRecord>,
) -> bool {
    if game.effects.get(action).flags.0 == EffectFlags::FREED {
        return true;
    }
    let Some(actor) = game.map.cell(game.items.get(source).position()).actor else {
        return true;
    };
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return true;
    }
    let action_record = game.effects.get(action).clone();
    let definition_id = action_id(&action_record);
    let definition = game.type_catalog.required_action(definition_id).clone();
    let amount = transformed_amount(definition.flags, action_record.magnitude);
    if definition
        .flags
        .contains(ActionDefinitionFlags::INVALIDATES_ACTORS)
    {
        mark_all_actor_squares_dirty(game);
    }
    if definition
        .flags
        .contains(ActionDefinitionFlags::INVALIDATES_TERRAIN)
    {
        services.mark_terrain_grid(game);
    }
    let effect_kind = definition.effect_kind.record_kind();
    let mut cursor = actor_effect(game, actor, effect_kind);
    let mut changed = false;
    while let Some(mut effect) = cursor {
        if definition
            .flags
            .contains(ActionDefinitionFlags::STACKS_AMOUNT)
        {
            game.effects.get_mut(effect).magnitude -= amount;
            if game.effects.get(effect).magnitude == 0 {
                detach_actor_effect_run(&mut state.command.pool, game, actor, effect);
            } else if game.hero == Some(actor) {
                services.write_message_line(&format!(
                    "you are no longer as {}",
                    definition.condition_text
                ));
            }
            changed = true;
            break;
        }
        if game.effects.get(effect).magnitude == amount {
            while let Some(previous) = game.effects.get(effect).previous {
                if !game
                    .effects
                    .get(previous)
                    .flags
                    .contains(EffectFlags::CHAINED)
                {
                    break;
                }
                effect = previous;
            }
            detach_actor_effect_run(&mut state.command.pool, game, actor, effect);
            changed = true;
            break;
        }
        cursor = game
            .effects
            .find_by_kind(game.effects.get(effect).next, effect_kind);
    }
    if changed && actor_effect(game, actor, effect_kind).is_none() {
        let mask = action_mask(&definition) as u8;
        if definition
            .flags
            .contains(ActionDefinitionFlags::MODIFIES_STATE)
        {
            game.actors.get_mut(actor).state_flags.0 &= !mask;
        }
        if definition
            .flags
            .contains(ActionDefinitionFlags::MODIFIES_MODES)
        {
            game.actors.get_mut(actor).modes.clear_mask(mask);
        }
    }
    false
}

/// Build a bare effect record of the given kind whose magnitude is the
/// creature's level, apply it to the creature (apply_definition_effect is
/// apply_definition_effect in the item TU), then free it again.  Gone
/// creatures (state 0x80) are skipped.
/// C: `itemall.c::create_actor_attachment`.
// @c-function create_actor_attachment
pub fn create_actor_attachment(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
    kind: GameWord,
) -> bool {
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return true;
    }
    let scratch = allocate_pool_record(&mut state.command.pool, game);
    *game.effects.get_mut(scratch) = EffectRecord {
        kind,
        magnitude: GameInt::from(game.actors.get(actor).level),
        ..EffectRecord::default()
    };
    apply_definition_effect(state, game, services, actor, scratch);
    free_record_chain(&mut state.command.pool, &mut game.effects, Some(scratch));
    false
}

/// Reveal a hidden hazard on the square: find the floor record with a
/// kind-0x8085 effect but no kind-0x55 concealment, put its kind's
/// ground glyph on the screen grid, and draw it when the square is in
/// view (otherwise mark the cell changed).  The record far pointer in
/// the first two words is unused.
/// C: `itemall.c::reveal_hidden_hazard`.
// @c-function reveal_hidden_hazard
pub fn reveal_hidden_hazard(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    position: Position,
) -> bool {
    let mut item = game.map.cell(position).floor_items;
    while let Some(current) = item {
        if item_effect(game, current, EffectKindId::ConcealedItem.id()).is_none()
            && item_effect(game, current, ActionId::Food.record_kind()).is_some()
        {
            let record = game.items.get(current);
            let glyph = game.item_catalog.kind(record.item_class, record.kind).glyph;
            game.map.cell_mut(position).screen.glyph = glyph;
            if CellGameServices::position_is_in_view(services, game, position) {
                services.draw_map_cell(
                    game,
                    position,
                    crate::cellrm::RenderedGlyph {
                        character: glyph,
                        colour: 0,
                    },
                );
            } else {
                game.map.cell_mut(position).screen.display_dirty = true;
            }
            return false;
        }
        item = game.items.get(current).next;
    }
    true
}

/// Disarm the hazard on the square: find the floor record whose kind
/// glyph is '^' or that carries a kind-0x56 effect, retarget its
/// kind-0x42 record's handler to 0x79, wipe its kind-0x55 concealment
/// record, then redraw the square (immediately when in view, otherwise
/// just marked changed).  The record far pointer in the first two words
/// is unused.
/// C: `itemall.c::clear_map_hazard`.
// @c-function clear_map_hazard
pub fn clear_map_hazard(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    position: Position,
) -> bool {
    let mut item = game.map.cell(position).floor_items;
    while let Some(current) = item {
        let record = game.items.get(current);
        let is_hazard = game.item_catalog.kind(record.item_class, record.kind).glyph == b'^'
            || item_effect(game, current, EffectKindId::Hazard.id()).is_some();
        if is_hazard {
            if let Some(trigger) = item_effect(game, current, EffectKindId::HazardTrigger.id()) {
                game.effects.get_mut(trigger).handler =
                    DefinitionHandler::ShowClosedDoorMessage.id();
            }
            if let Some(concealment) = item_effect(game, current, EffectKindId::ConcealedItem.id())
            {
                game.effects.get_mut(concealment).kind = EffectKindId::None.id();
                game.effects.get_mut(concealment).tag = EffectTagId::None.id();
            }
            let glyph = map_cell_glyph(game, services, position) as u8;
            game.map.cell_mut(position).screen.glyph = glyph;
            if CellGameServices::position_is_in_view(services, game, position) {
                services.draw_map_cell(
                    game,
                    position,
                    crate::cellrm::RenderedGlyph {
                        character: glyph,
                        colour: 0,
                    },
                );
            }
            game.map.cell_mut(position).screen.display_dirty = true;
            return false;
        }
        item = game.items.get(current).next;
    }
    true
}

/// Burst a source record into several bounded areas at the square: the
/// main burst (kind 0x803e for source 0x804f, 0x803d for 0x8051, else
/// 0x803f) covers amount/divisor squares, then half-sized 0x802a and
/// 0x801f bursts follow, plus a kind-specific extra (0x8020 for 0x804f,
/// 0x8014 for 0x8051).  The scratch record is freed and the view around
/// the hero refreshed.
/// C: `itemall.c::split_source_records`.
// @c-function split_source_records
pub fn split_source_records(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    services.play_sound_effect(SoundEffect::CrackleDescending);
    let source_record = game.effects.get(source).clone();
    let divisor = game
        .type_catalog
        .required_action(action_id(&source_record))
        .amount_divisor;
    let count = source_record.magnitude / GameInt::from(divisor);
    let scratch = allocate_pool_record(&mut state.command.pool, game);
    *game.effects.get_mut(scratch) = EffectRecord {
        kind: match source_record.kind {
            kind if kind == ActionId::Fireball.record_kind() => ActionId::SheetOfFire.record_kind(),
            kind if kind == ActionId::ColdBall.record_kind() => ActionId::SheetOfCold.record_kind(),
            _ => ActionId::SheetOfLightning.record_kind(),
        },
        magnitude: source_record.magnitude,
        ..EffectRecord::default()
    };
    apply_bounded_area(game, services, scratch, count, position);
    game.effects.get_mut(scratch).magnitude =
        source_record.magnitude / AREA_HALF_DIVISOR + AREA_BASE_MAGNITUDE;
    for kind in [
        ActionId::Concussion.record_kind(),
        ActionId::Stun.record_kind(),
    ] {
        game.effects.get_mut(scratch).kind = kind;
        apply_bounded_area(
            game,
            services,
            scratch,
            count / AREA_HALF_DIVISOR + AREA_BASE_MAGNITUDE,
            position,
        );
    }
    if source_record.kind == ActionId::Fireball.record_kind() {
        game.effects.get_mut(scratch).kind = ActionId::SmokeCloud.record_kind();
        apply_bounded_area(
            game,
            services,
            scratch,
            count / AREA_SMALL_DIVISOR + AREA_BASE_MAGNITUDE,
            position,
        );
    } else if source_record.kind == ActionId::ColdBall.record_kind() {
        game.effects.get_mut(scratch).kind = ActionId::Freeze.record_kind();
        apply_bounded_area(
            game,
            services,
            scratch,
            count / AREA_HALF_DIVISOR + AREA_BASE_MAGNITUDE,
            position,
        );
    }
    free_record_chain(&mut state.command.pool, &mut game.effects, Some(scratch));
    if let Some(hero) = game.hero {
        refresh_actor_view_edges(game, services, hero);
    }
    true
}

/// Identify an item when the effect's level reaches one below the
/// item's level: set the identified flag (0x2) and name the item;
/// otherwise report it as too high level.
/// C: `itemall.c::identify_item_by_level`.
// @c-function identify_item_by_level
pub fn identify_item_by_level(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    item: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    if game.effects.get(source).magnitude >= game.items.get(item).level - 1 {
        game.items.get_mut(item).flags.insert(ItemFlags::IDENTIFIED);
        let name = format_item_display_name(game, services, item);
        services.write_message_line(&format!("a{name}"));
    } else {
        services.write_message_line("item is too high level");
    }
    true
}

/// The zero-returning sibling of the wrappers above.
/// C: `itemall.c::dispatch_acting_item_failure`.
// @c-function dispatch_acting_item_failure
pub fn dispatch_acting_item_failure(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    item: Id<EffectRecord>,
) -> bool {
    if let Some(actor) = game.focus_actor {
        services.dispatch_item_action(game, actor, item);
    }
    false
}

/// Return the recovered accumulate record value.
/// C: `itemall.c::accumulate_record_value`.
// @c-function accumulate_record_value
pub fn accumulate_record_value(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
) -> bool {
    services.write_message_line("you are still stuck in the pit");
    let pace = crate::actorsys::ActorGameServices::pace_after_effects(services, game, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(pace);
    true
}

/// Web handler: announce when the stuck creature is the hero, then
/// charge it a full move's worth of banked turn credit.
/// C: `itemall.c::update_active_record_value`.
// @c-function update_active_record_value
pub fn update_active_record_value(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.hero == Some(actor) {
        services.write_message_line("you are still stuck in the web");
    }
    let pace = crate::actorsys::ActorGameServices::pace_after_effects(services, game, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(pace);
    true
}

/// Scan the items lying on the creature's square: a kind-0x82 effect
/// fires accumulate_record_value, a kind-0x93 effect fires
/// update_active_record_value; with neither present the creature's 0x40
/// mode bit is cleared.
/// C: `itemall.c::scan_actor_cell_objects`.
// @c-function scan_actor_cell_objects
pub fn scan_actor_cell_objects(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
) -> bool {
    let position = game.actors.get(actor).position;
    let mut item = game.map.cell(position).floor_items;
    while let Some(current) = item {
        if item_effect(game, current, EffectKindId::CellValue.id()).is_some() {
            accumulate_record_value(game, services, actor);
            return false;
        }
        if item_effect(game, current, EffectKindId::ActiveCellValue.id()).is_some() {
            update_active_record_value(game, services, actor);
            return false;
        }
        item = game.items.get(current).next;
    }
    game.actors
        .get_mut(actor)
        .modes
        .remove(ActorModes::SCANS_FLOOR);
    true
}

/// Resolve a pit trap: an avoidance roll (percentile plus the source's
/// amount against the dexterity-adjusting effect total) may skip it all;
/// otherwise the trap record's level word deals escalating harm — the
/// fall, then threshold-gated spikes, stun, poison, and boulder damage;
/// past the final threshold a trapkeeper spawns beside the victim,
/// fixed on the hero and linked into the creature list.
/// C: `itemall.c::apply_pit_trap`.
// @c-function apply_pit_trap
pub fn apply_pit_trap(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    victim: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const SPIKE_THRESHOLD: GameInt = 5;
    const STUN_THRESHOLD: GameInt = 10;
    const POISON_THRESHOLD: GameInt = 15;
    const BOULDER_THRESHOLD: GameInt = 20;
    const KEEPER_THRESHOLD: GameInt = 25;
    const HOLD_TURNS_PER_LEVEL: GameInt = 30;
    let source_record = game.effects.get(source).clone();
    let agility = GameInt::from(
        game.actors.get(victim).stats.base_stats[ActorAttribute::Constitution.index()],
    );
    let avoidance = crate::itemcmd::ItemCommandGameServices::total_actor_effect(
        services,
        game,
        victim,
        EffectTagId::Dexterity.id(),
        agility,
    );
    if services.random_below(PERCENT_ROLL_FACES) - 1 + source_record.magnitude < avoidance {
        services.write_message_line("you avoid a pit trap");
        return false;
    }
    let position = game.actors.get(victim).position;
    let trap_level = game
        .map
        .cell(position)
        .floor_items
        .map_or(0, |trap| game.items.get(trap).level);
    services.play_sound_effect(SoundEffect::AlternatingRise);
    services.write_message_line("you fall into a pit!");
    game.actors.get_mut(victim).stats.hit_points -= trap_level;
    if game.actors.get(victim).stats.hit_points < 0 {
        let _ = destroy_actor(&mut state.command.pool, game, services, victim);
        return false;
    }
    game.actors.get_mut(victim).modes.insert(ActorModes::HELD);
    services.schedule_effect_event(
        game,
        victim,
        None,
        trap_level.wrapping_mul(HOLD_TURNS_PER_LEVEL),
        EventCallback::EffectHandler(DefinitionHandler::ClearOtherFlags.id()),
        GameInt::from(ActorModes::HELD),
    );
    if trap_level < SPIKE_THRESHOLD {
        return true;
    }
    if trap_level > SPIKE_THRESHOLD {
        services.write_message_line("you hit spikes at the bottom!");
        game.actors.get_mut(victim).stats.hit_points -= trap_level;
        if game.actors.get(victim).stats.hit_points < 0 {
            let _ = destroy_actor(&mut state.command.pool, game, services, victim);
            return true;
        }
    }
    if trap_level > STUN_THRESHOLD {
        services.write_message_line("you are stunned");
        let stun = allocate_pool_record(&mut state.command.pool, game);
        *game.effects.get_mut(stun) = EffectRecord {
            kind: ActionId::Stun.record_kind(),
            magnitude: trap_level,
            ..EffectRecord::default()
        };
        apply_definition_effect(state, game, services, victim, stun);
        free_record_chain(&mut state.command.pool, &mut game.effects, Some(stun));
    }
    if trap_level > POISON_THRESHOLD {
        services.write_message_line("the spikes were poisoned!");
        WorldGameServices::apply_poison(services, game, victim, source_record.clone());
    }
    if trap_level > BOULDER_THRESHOLD {
        services.write_message_line("a boulder falls on your head!");
        game.actors.get_mut(victim).stats.hit_points -= trap_level;
        if game.actors.get(victim).stats.hit_points < 0 {
            let _ = destroy_actor(&mut state.command.pool, game, services, victim);
            return false;
        }
    }
    if trap_level <= KEEPER_THRESHOLD {
        return false;
    }
    services.write_message_line("the trapkeeper arrives!");
    let trapkeeper = loop {
        if let Some(actor) = create_creature(
            &mut state.command.pool,
            game,
            services,
            None,
            None,
            None,
            trap_level,
        ) {
            break actor;
        }
    };
    game.actors.get_mut(trapkeeper).quarry = game.hero;
    set_record_state(game, trapkeeper, ActorStateFlags::HUNTING);
    game.actors.get_mut(trapkeeper).stored_moves =
        game.game_clock.wrapping_add(SCHEDULE_NEXT_TURN) as u16;
    let placed = crate::actorsys::find_open_position(game, services, position);
    place_cell_payload(game, services, placed, trapkeeper);
    game.prepend_creature(trapkeeper);
    false
}

/// Entangle a creature in a web: the 0x406-boosted first base stat,
/// less amount/6, over 17 rips through; otherwise the creature is held
/// (mode 0x40) for the web record's level times fifty ticks (an event
/// of kind 0x96 releases it).  Messages go to the hero or a watching
/// hero.
/// C: `itemall.c::apply_web_to_actor`.
// @c-function apply_web_to_actor
pub fn apply_web_to_actor(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const STRENGTH_DIVISOR: GameInt = 6;
    const ESCAPE_THRESHOLD: GameInt = 17;
    const HOLD_TICKS_PER_LEVEL: GameInt = 50;
    let strength = GameInt::from(game.actors.get(actor).stats.base_stats[0]);
    let strength = crate::itemcmd::ItemCommandGameServices::total_actor_effect(
        services,
        game,
        actor,
        EffectTagId::Strength.id(),
        strength,
    );
    if strength - game.effects.get(source).magnitude / STRENGTH_DIVISOR > ESCAPE_THRESHOLD {
        if game.hero == Some(actor) {
            services.write_message_line("you rip through the web!");
        } else if actor_visible_to_hero(game, services, actor) {
            services.write_message_line(" it rips through the web!");
        }
        return false;
    }
    let position = game.actors.get(actor).position;
    let web_level = game
        .map
        .cell(position)
        .floor_items
        .map_or(0, |web| game.items.get(web).level);
    if game.hero == Some(actor) {
        services.write_message_line("you stick to the web!");
    } else if actor_visible_to_hero(game, services, actor) {
        let name = WorldGameServices::describe_actor(services, game, actor);
        services.write_message_line(&format!("the {name} is stuck to the web"));
    }
    game.actors.get_mut(actor).modes.insert(ActorModes::HELD);
    services.schedule_effect_event(
        game,
        actor,
        None,
        web_level.wrapping_mul(HOLD_TICKS_PER_LEVEL),
        EventCallback::EffectHandler(DefinitionHandler::ClearOtherFlags.id()),
        GameInt::from(ActorModes::HELD),
    );
    false
}

/// Create a class-8 item at the square unless one carrying a kind-0x93
/// effect already lies there (list index 0x18 when the hero is acting,
/// 0x15 otherwise), then run the new item's 0x45e records for an acting
/// occupant and its 0x3f1 (arrival) records for any occupant.
/// C: `itemall.c::create_item_in_empty_cell`.
// @c-function create_item_in_empty_cell
pub fn create_item_in_empty_cell(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    let mut cursor = game.map.cell(position).floor_items;
    while let Some(item) = cursor {
        if item_effect(game, item, EffectKindId::ActiveCellValue.id()).is_some() {
            return false;
        }
        cursor = game.items.get(item).next;
    }
    let property_group = if game.focus_actor == game.hero {
        CreatedFieldPropertyGroup::Hero
    } else {
        CreatedFieldPropertyGroup::OtherActor
    };
    let Some(item) = manufacture_item(
        game,
        services,
        ItemManufactureRequest {
            item_class: ItemClass::Traps as u8,
            kind: Some(TrapKind::Trap as usize),
            variant: Some(TrapVariant::CreatedField as usize),
            level: game.effects.get(source).magnitude,
            enchantment: None,
            property_group: Some(property_group as usize),
        },
    ) else {
        return false;
    };
    add_object_chain_to_cell(game, services, position, Some(item));
    if let Some(actor) = game.map.cell(position).actor {
        if game.hero == Some(actor) {
            services.run_item_effects_for_actor(game, item, EffectTagId::MapField.id(), actor);
        }
        services.run_item_effects_for_actor(game, item, EffectTagId::Arrival.id(), actor);
    }
    true
}

/// Restore mana: add a maximum-scaled share (magnitude/30) to the current
/// mana, clamped at the ceiling, and tell the hero.
/// C: `itemall.c::add_scaled_charge`.
// @c-function add_scaled_charge
pub fn add_scaled_charge(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const MANA_RESTORE_SCALE: GameInt = 30;
    let maximum = GameInt::from(game.actors.get(actor).stats.maximum_mana);
    let restored = maximum * game.effects.get(effect).magnitude / MANA_RESTORE_SCALE;
    let mana = (GameInt::from(game.actors.get(actor).stats.mana) + restored).min(maximum);
    game.actors.get_mut(actor).stats.mana = mana as u8;
    if game.hero == Some(actor) {
        services.write_message_line("your magical energies swell");
    }
    false
}

/// Mend an item: raise its quality, pay the applied amount off against the
/// item's kind-0x8e (damage) record — removing it once it drops to one or
/// below — and report.  Without a kind-0x80 record, quality past fifty
/// snaps back to one ("too fragile") with a one-in-five warning.
/// C: `itemall.c::apply_actor_boost`.
// @c-function apply_actor_boost
pub fn apply_actor_boost(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    item: Id<Item>,
    effect: Id<EffectRecord>,
) -> bool {
    const QUALITY_RANGE: GameInt = 50;
    const MAXIMUM_QUALITY: u8 = 50;
    const RESET_QUALITY: u8 = 1;
    const WARNING_ROLL: GameInt = 20;
    const WARNING_LIMIT: GameInt = 4;
    let name = format_item_display_name(game, services, item);
    let amount = game.effects.get(effect).magnitude;
    let upper = QUALITY_RANGE - amount;
    let gain = QUALITY_RANGE - services.random_below(upper);
    game.items.get_mut(item).quality = game.items.get(item).quality.wrapping_add(gain as u8);
    let suffix = if let Some(damage) = item_effect(game, item, EffectKindId::Broken.id()) {
        game.effects.get_mut(damage).magnitude -= amount;
        if game.effects.get(damage).magnitude <= 1 {
            detach_item_effect_run(&mut state.command.pool, game, item, damage);
            "mended"
        } else {
            "partially mended"
        }
    } else {
        "strengthened"
    };
    services.write_message_line(&format!("the{name} is {suffix}"));
    if item_effect(game, item, EffectKindId::ActorCurse.id()).is_none()
        && game.items.get(item).quality > MAXIMUM_QUALITY
    {
        game.items.get_mut(item).quality = RESET_QUALITY;
        if services.random_below(WARNING_ROLL) < WARNING_LIMIT {
            services.write_message_line("but it looks too fragile!");
        }
    }
    true
}

/// Collapse a wall square (terrain 3 becomes 2), with a four-in-ten
/// chance of dropping a freshly made class-9 variant-9 object on it,
/// mark the screen cell changed, and announce it when the acting
/// creature is the hero and can see the square.  The transition mode
/// identifies the caller but does not affect the collapse itself.
/// C: `itemall.c::trigger_cell_transition`.
// @c-function trigger_cell_transition
pub fn trigger_cell_transition(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    position: Position,
) -> bool {
    const DROP_ROLL_FACES: GameInt = 10;
    const DROP_ROLL_UNDER: GameInt = 4;
    const DROP_ITEM_LEVEL: GameInt = 1;
    if game.map.cell(position).terrain == TerrainKind::WALLED {
        game.map.cell_mut(position).terrain = TerrainKind::OCCUPIED;
        if services.random_below(DROP_ROLL_FACES) < DROP_ROLL_UNDER {
            if let Some(item) = manufacture_item(
                game,
                services,
                ItemManufactureRequest {
                    item_class: ItemClass::TerrainAndFixtures as u8,
                    kind: Some(TerrainFixtureKind::Rubble as usize),
                    variant: None,
                    level: DROP_ITEM_LEVEL,
                    enchantment: None,
                    property_group: None,
                },
            ) {
                place_on_map(game, services, Some(position), Some(item));
            }
        }
        game.map.cell_mut(position).screen.display_dirty = true;
        if game.focus_actor == game.hero
            && game.focus_actor.is_some_and(|actor| {
                CellGameServices::can_see_coordinate(services, game, actor, position)
            })
        {
            services.write_message_line("the wall collapses!");
        }
    }
    false
}

/// Turn an open square (terrain 2) into a wall (terrain 3), mark its
/// screen cell changed, and announce it when the acting creature is the
/// hero and can see the square.
/// C: `itemall.c::mark_wall_cell`.
// @c-function mark_wall_cell
pub fn mark_wall_cell(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    position: Position,
) -> bool {
    if game.map.cell(position).terrain == TerrainKind::OCCUPIED {
        game.map.cell_mut(position).terrain = TerrainKind::WALLED;
        game.map.cell_mut(position).screen.display_dirty = true;
        if game.focus_actor == game.hero
            && game.focus_actor.is_some_and(|actor| {
                CellGameServices::can_see_coordinate(services, game, actor, position)
            })
        {
            services.write_message_line("a wall appears!");
        }
    }
    false
}

/// Pour a potion over an item: find the item's effect of the potion
/// definition's kind and grow it by the scaled amount.  The item-boost
/// kinds are capped — damage (0x9a, halved, up to 10), to-hit (0x99,
/// times five, up to 50) and power (0x9b, up to 10) — and a capped-out
/// or missing effect just glows and fades.
/// C: `itemall.c::apply_potion_effect`.
// @c-function apply_potion_effect
pub fn apply_potion_effect(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    item: Id<Item>,
    potion: Id<EffectRecord>,
) -> bool {
    const DAMAGE_DIVISOR: GameInt = 2;
    const DAMAGE_MAXIMUM: GameInt = 10;
    const TO_HIT_MULTIPLIER: GameInt = 5;
    const TO_HIT_MAXIMUM: GameInt = 50;
    const POWER_MAXIMUM: GameInt = 10;
    let potion_record = game.effects.get(potion).clone();
    let definition = game
        .type_catalog
        .required_action(action_id(&potion_record))
        .clone();
    let Some(effect) = item_effect(game, item, definition.effect_kind.record_kind()) else {
        services.write_message_line("nothing happens!");
        return false;
    };
    let mut amount = transformed_amount(definition.flags, potion_record.magnitude);
    if definition.effect_kind.record_kind() == EffectKindId::DamageBonus.id() {
        amount /= DAMAGE_DIVISOR;
        if amount == 0 {
            amount = 1;
        }
        if game.effects.get(effect).magnitude + amount > DAMAGE_MAXIMUM {
            amount = 0;
        }
    }
    if definition.effect_kind.record_kind() == EffectKindId::ToHitBonus.id() {
        amount = amount.wrapping_mul(TO_HIT_MULTIPLIER);
        if game.effects.get(effect).magnitude + amount > TO_HIT_MAXIMUM {
            amount = 0;
        }
    }
    if definition.effect_kind.record_kind() == EffectKindId::PowerBonus.id()
        && game.effects.get(effect).magnitude + amount > POWER_MAXIMUM
    {
        amount = 0;
    }
    services.play_sound_effect(SoundEffect::RisingComplex);
    if amount != 0 {
        let name = format_item_display_name(game, services, item);
        services.write_message_line(&format!("the{name} is {}", definition.condition_text));
        game.effects.get_mut(effect).magnitude += amount;
    } else {
        services.write_message_line("it glows and fades!");
    }
    true
}

/// Warn the hero about fog: skipped for gone actors and freed records;
/// three times in four one of two fog messages is printed.
/// C: `itemall.c::warn_about_fog`.
// @c-function warn_about_fog
pub fn warn_about_fog(
    game: &GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
    condition: Id<EffectRecord>,
) -> bool {
    const SKIP_ROLL: GameInt = 4;
    const MESSAGE_ROLL: GameInt = 10;
    const FIRST_MESSAGE_LIMIT: GameInt = 6;
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
        || game.effects.get(condition).flags.0 == EffectFlags::FREED
    {
        return true;
    }
    if services.random_below(SKIP_ROLL) - 1 != 0 && game.hero == Some(actor) {
        if services.random_below(MESSAGE_ROLL) < FIRST_MESSAGE_LIMIT {
            services.write_message_line("the fog obscures your vision!");
        } else {
            services.write_message_line("a deep fog rises up!");
        }
    }
    false
}

/// Run the handler of every effect of the given kind on each record of
/// the owner's flagged chain.  Handlers may mutate the chain: bit 3
/// guards against re-entry, and the walk resumes from the saved next
/// record — or past the effect's flagged group when that record was
/// freed (flags 0x80) meanwhile.
/// C: `itemall.c::walk_mutating_effects`.
// @c-function walk_mutating_effects
pub fn walk_mutating_effects(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    mut owner: Option<Id<Item>>,
    tag: GameWord,
) -> bool {
    while let Some(item) = owner {
        let mut effect = game.effects.find_by_tag(game.items.get(item).effects, tag);
        while let Some(current) = effect {
            let original_next = game.effects.get(current).next;
            let mut scan = original_next;
            while let Some(record) = scan {
                if !game
                    .effects
                    .get(record)
                    .flags
                    .contains(EffectFlags::CHAINED)
                {
                    break;
                }
                scan = game.effects.get(record).next;
            }
            if let Some(record) = scan {
                scan = game.effects.get(record).next;
            }
            let handler = game.effects.get(current).handler;
            if handler != 0 {
                game.effects
                    .get_mut(current)
                    .flags
                    .insert(EffectFlags::HANDLER_RUNNING);
                services.dispatch_mutating_item_handler(game, handler, item, current);
                game.effects.get_mut(current).flags.0 &= !EffectFlags::HANDLER_RUNNING;
            }
            effect = if original_next
                .is_some_and(|next| game.effects.get(next).flags.0 != EffectFlags::FREED)
            {
                original_next
            } else {
                scan
            };
            effect = game.effects.find_by_tag(effect, tag);
        }
        owner = if game.items.get(item).flags.contains(ItemFlags::CHAINED) {
            game.items.get(item).next
        } else {
            None
        };
    }
    false
}

/// Remove the first master-variant effect (kind bit 0x8000) whose
/// magnitude is within the threshold, announcing the fading aura.
/// C: `itemall.c::consume_eligible_effect`.
// @c-function consume_eligible_effect
pub fn consume_eligible_effect(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    owner: Id<Item>,
    threshold: Id<EffectRecord>,
) -> bool {
    let limit = game.effects.get(threshold).magnitude;
    let mut effect = game.items.get(owner).effects;
    while let Some(current) = effect {
        let record = game.effects.get(current);
        if action_definition_from_record_kind(record.kind).is_some() && record.magnitude <= limit {
            detach_item_effect_run(&mut state.command.pool, game, owner, current);
            services.write_message_line("the magical aura fades away");
            break;
        }
        effect = record.next;
    }
    true
}

/// Charge a wand: add amount/6+1 to its kind-0xc charge record; past
/// six charges (or a one-in-ten fumble) it may explode (51%) — cleared
/// out of the acting creature's hand or verified on its square's floor
/// list, dropped there if it was held, and destroyed.  Otherwise it
/// just glows and its flag bit 1 is cleared.
/// C: `itemall.c::process_charged_wand`.
// @c-function process_charged_wand
pub fn process_charged_wand(
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    wand: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    const CHARGE_DIVISOR: GameInt = 6;
    const OVERLOAD_CHARGE: GameInt = 6;
    const FUMBLE_ROLL: GameInt = 20;
    const FUMBLE_LIMIT: GameInt = 2;
    const EXPLOSION_CHANCE: GameInt = 51;
    if let Some(charge) = item_effect(game, wand, EffectKindId::ItemCharges.id()) {
        game.effects.get_mut(charge).magnitude +=
            game.effects.get(source).magnitude / CHARGE_DIVISOR + 1;
        if (game.effects.get(charge).magnitude > OVERLOAD_CHARGE
            || services.random_below(FUMBLE_ROLL) < FUMBLE_LIMIT)
            && services.random_below(PERCENT_ROLL_FACES) < EXPLOSION_CHANCE
        {
            services.play_sound_effect(SoundEffect::CrackleDescending);
            services.write_message_line("it explodes in multi-colored fire!!");
            let position = game.items.get(wand).position();
            let mut floor = game.map.cell(position).floor_items;
            while floor.is_some_and(|item| item != wand) {
                floor = floor.and_then(|item| game.items.get(item).next);
            }
            if floor.is_none() {
                if let Some(actor) = game.focus_actor {
                    if let Some(slots) = game.actors.get_mut(actor).equipment.as_mut() {
                        if slots.right_hand() == Some(wand) {
                            slots.set_right_hand(None);
                        } else if slots.left_hand() == Some(wand) {
                            slots.set_left_hand(None);
                        } else {
                            services.write_message_line("no wand");
                        }
                    }
                    let actor_position = game.actors.get(actor).position;
                    add_object_chain_to_cell(game, services, actor_position, Some(wand));
                }
            }
            services.remove_item_record(game, wand, true);
            return false;
        }
    }
    services.write_message_line("it glows for a while");
    game.items.get_mut(wand).flags.remove(ItemFlags::IDENTIFIED);
    false
}

fn selected_menu_item(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    prompt: &str,
    full_page: bool,
) -> Option<Id<Item>> {
    match select_menu_list_record(&mut state.command.menu, game, services, prompt, full_page) {
        Some(MenuTarget::Item(item)) => Some(item),
        _ => None,
    }
}

/// Offer the items held in the hands, apply the potion effect to the
/// chosen one, and give it an amount-scaled chance of shattering (the
/// slot is cleared and the item's chain released).
/// C: `itemall.c::apply_potion_to_held_item`.
// @c-function apply_potion_to_held_item
pub fn apply_potion_to_held_item(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const SHATTER_CHANCE_SCALE: GameInt = 2;
    clear_screen_entries(&mut state.command.menu);
    let (right, left, shield) = game
        .actors
        .get(actor)
        .equipment
        .as_ref()
        .map(|slots| {
            (
                slots.right_hand(),
                slots.left_hand(),
                slots.items[crate::model::EquipmentSlot::ShieldArm.index()],
            )
        })
        .unwrap_or((None, None, None));
    if let Some(item) = right {
        add_text_list_entry(&mut state.command.menu, game, MenuTarget::Item(item), None);
    }
    if let Some(item) = left.filter(|item| Some(*item) != right && Some(*item) != shield) {
        add_text_list_entry(&mut state.command.menu, game, MenuTarget::Item(item), None);
    }
    let mut item = if state.command.menu.entries.is_empty() {
        services.write_message_line("nothing in hand!");
        None
    } else if state.command.menu.entries.len() > 1 {
        selected_menu_item(state, game, services, "which hand? ", true)
    } else {
        right.or(left)
    };
    if state.command.menu.entries.is_empty() {
        return false;
    }
    let Some(selected) = item.take() else {
        services.write_message_line("must have item in hand!");
        return false;
    };
    if apply_potion_effect(game, services, selected, source)
        && services.random_below(PERCENT_ROLL_FACES)
            < game
                .effects
                .get(source)
                .magnitude
                .wrapping_mul(SHATTER_CHANCE_SCALE)
    {
        if let Some(slots) = game.actors.get_mut(actor).equipment.as_mut() {
            if slots.left_hand() == Some(selected) {
                slots.set_left_hand(None);
            }
            if slots.right_hand() == Some(selected) {
                slots.set_right_hand(None);
            }
        }
        release_item_chain(&mut state.command.pool, game, Some(selected));
        services.play_sound_effect(SoundEffect::CrackleDescending);
        services.write_message_line("it explodes into fine shards");
    }
    false
}

/// Spawn one area record on a random open square of the visible screen:
/// pick kind 0x803e (4 in 10), else 0x803d (6 in 10 of the rest), else
/// 0x803f, with magnitude level/4+1, spread it over an area scaled down
/// by the variant's divisor, then free the template record.
/// C: `itemall.c::spawn_random_single_record`.
// @c-function spawn_random_single_record
pub fn spawn_random_single_record(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
) -> bool {
    const KIND_ROLL: GameInt = 10;
    const PRIMARY_A_LIMIT: GameInt = 4;
    const PRIMARY_B_LIMIT: GameInt = 6;
    const LEVEL_DIVISOR: GameInt = 4;
    services.play_sound_effect(SoundEffect::CrackleDescending);
    let kind = if services.random_below(KIND_ROLL) < PRIMARY_A_LIMIT {
        ActionId::SheetOfFire.record_kind()
    } else if services.random_below(KIND_ROLL) < PRIMARY_B_LIMIT {
        ActionId::SheetOfCold.record_kind()
    } else {
        ActionId::SheetOfLightning.record_kind()
    };
    let magnitude = game.dungeon_level / LEVEL_DIVISOR + AREA_BASE_MAGNITUDE;
    let divisor = game
        .type_catalog
        .required_action(
            action_definition_from_record_kind(kind)
                .expect("random sheet effects store an action identity"),
        )
        .amount_divisor;
    let radius = magnitude / GameInt::from(divisor);
    let record = allocate_pool_record(&mut state.command.pool, game);
    *game.effects.get_mut(record) = EffectRecord {
        kind,
        magnitude,
        ..EffectRecord::default()
    };
    let position = loop {
        let row = GameInt::from(game.viewport.top)
            + services.random_below(GameInt::from(game.viewport.rows))
            - 1;
        let column = GameInt::from(game.viewport.left)
            + services.random_below(GameInt::from(game.viewport.columns))
            - 1;
        let position = Position::new(row as u8, column as u8);
        if game.map.cell(position).terrain == TerrainKind::OCCUPIED {
            break position;
        }
    };
    apply_bounded_area(game, services, record, radius, position);
    free_record_chain(&mut state.command.pool, &mut game.effects, Some(record));
    false
}

fn rolled_direction(roll: GameInt) -> Option<Direction> {
    match roll {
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

/// Resolve one creature casting a spell at its target: confused casters
/// (kind-0x89 record) step randomly instead; on a hit the target wakes,
/// damage rolls off the caster's power plus 0x409 boosts, then shield,
/// kind-0x1d resistance (tripled for non-heroes, capped at 90%) and
/// armour-based 0x40a resistance whittle it down.  Messages are shown
/// only when the hero can see the caster.  The caster pays turn credit
/// scaled by its attack tier; a target below zero hits is destroyed.
/// C: `itemall.c::resolve_actor_cast`.
// @c-function resolve_actor_cast
pub fn resolve_actor_cast(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const NONHERO_RESISTANCE_MULTIPLIER: GameInt = 3;
    const MAXIMUM_RESISTANCE_PERCENT: GameInt = 90;
    const DIRECTION_ROLL_FACES: GameInt = 9;
    if game.actors.get(actor).quarry == Some(actor) {
        services.write_message_line("ph1");
    }
    let Some(target) = game.actors.get(actor).quarry else {
        return true;
    };
    if actor_effect(game, actor, EffectKindId::Confusion.id()).is_some() {
        let direction = loop {
            if let Some(direction) = rolled_direction(services.random_below(DIRECTION_ROLL_FACES)) {
                break direction;
            }
        };
        return crate::itemcmd::ItemCommandGameServices::object_attempt_step(
            services, game, actor, direction,
        );
    }
    if let Some(effect) = actor_effect(game, target, EffectKindId::Wandering.id()) {
        detach_actor_effect(&mut state.command.pool, game, target, effect);
    }
    let caster_visible = !game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::HIDDEN)
        || game
            .actors
            .get(target)
            .state_flags
            .contains(ActorStateFlags::SEES_HIDDEN);
    let actor_name = if caster_visible {
        WorldGameServices::describe_actor(services, game, actor)
    } else {
        String::new()
    };
    if game
        .actors
        .get(target)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return true;
    }
    let hit = resolve_actor_attack(game, services, actor, target);
    let mut interrupted = false;
    let mut damage = 0;
    if hit {
        services.play_sound_effect(SoundEffect::CrashLayered);
        let target_state = game.actors.get(target).state_flags;
        if target_state.contains(ActorStateFlags::CASTING)
            || target_state.contains(ActorStateFlags::ASLEEP)
        {
            set_record_state(game, target, ActorStateFlags::HUNTING);
            game.actors.get_mut(target).stored_moves =
                game.game_clock.wrapping_add(SCHEDULE_NEXT_TURN) as u16;
            interrupted = true;
        }
        damage = crate::itemcmd::ItemCommandGameServices::total_actor_effect(
            services,
            game,
            actor,
            EffectTagId::DamageBonus.id(),
            GameInt::from(game.actors.get(actor).stats.damage),
        );
    }
    let action = game
        .type_catalog
        .required_action(action_id(game.effects.get(source)));
    let prefix = if caster_visible {
        format!("the {actor_name} ")
    } else {
        "it ".to_owned()
    };
    let verb = if hit {
        format!("{}s", action.name)
    } else {
        format!("tries to {}", action.name)
    };
    let target_name = if game.hero == Some(target) {
        " you!".to_owned()
    } else {
        let name = WorldGameServices::describe_actor(services, game, target);
        format!(" the {name}")
    };
    if actor_visible_to_hero(game, services, actor) {
        services.write_message_line(&format!("{prefix}{verb}{target_name}"));
    }
    if damage != 0 {
        damage = intercept_damage_with_shield(&mut state.command, game, services, target, damage);
        let mut resistance = crate::itemcmd::ItemCommandGameServices::total_actor_effect(
            services,
            game,
            target,
            EffectKindId::GripResistance.id(),
            0,
        );
        if game.hero != Some(target) {
            resistance = resistance.wrapping_mul(NONHERO_RESISTANCE_MULTIPLIER);
        }
        resistance = resistance.min(MAXIMUM_RESISTANCE_PERCENT);
        damage -= damage * resistance / PERCENT_ROLL_FACES;
        let armour = crate::itemcmd::ItemCommandGameServices::total_actor_effect(
            services,
            game,
            target,
            EffectTagId::ArmourOrPower.id(),
            GameInt::from(game.actors.get(target).stats.armour_base),
        )
        .min(MAXIMUM_RESISTANCE_PERCENT);
        damage -= damage * armour / PERCENT_ROLL_FACES;
        game.actors.get_mut(target).stats.hit_points -= damage;
        game.actors.get_mut(target).stats.hit_points = game
            .actors
            .get(target)
            .stats
            .hit_points
            .min(game.actors.get(target).stats.maximum_hit_points);
        if (game.actors.get(target).leader.is_some() || game.hero == Some(target)) && interrupted {
            services.write_message_line("the spellcast is interrupted");
        }
    }
    let speed = attack_speed_tier(game, services, actor);
    if speed == 0 {
        services.write_message_line("no hits!");
    } else {
        let pace = crate::actorsys::ActorGameServices::pace_after_effects(services, game, actor);
        game.actors.get_mut(actor).stored_moves = game
            .actors
            .get(actor)
            .stored_moves
            .wrapping_add(pace / speed as u16 + 1);
    }
    if game.actors.get(target).stats.hit_points < 0 {
        let _ = destroy_actor(&mut state.command.pool, game, services, target);
    }
    true
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Dominant axis used to advance a projectile through integer grid cells.
enum LineShape {
    /// Row and column advance together by one cell.
    Diagonal,
    /// Column is fixed, so only the row changes.
    RowOnly,
    /// Row is fixed, so only the column changes.
    ColumnOnly,
    /// Columns advance one at a time while the equation derives rows.
    ColumnMajor,
    /// Rows advance one at a time while the equation derives columns.
    RowMajor,
}

#[derive(Clone, Copy, Debug)]
/// Integer line equation and cursor state for projectile flight.
struct GridLine {
    /// Destination row used to stop the traversal.
    target_row: GameInt,
    /// Destination column used to stop the traversal.
    target_column: GameInt,
    /// Signed row distance from the original start to target.
    original_row_delta: GameInt,
    /// Signed column distance from the original start to target.
    original_column_delta: GameInt,
    /// Unit row movement toward the target.
    row_step: GameInt,
    /// Unit column movement toward the target.
    column_step: GameInt,
    /// Constant term in the recovered two-dimensional line equation.
    determinant: GameInt,
    /// Axis strategy selected from the original row/column distances.
    shape: LineShape,
}

impl GridLine {
    fn new(start: Position, target: Position) -> Self {
        let start_row = GameInt::from(start.row);
        let start_column = GameInt::from(start.column);
        let row_delta = GameInt::from(target.row) - start_row;
        let column_delta = GameInt::from(target.column) - start_column;
        let row_distance = row_delta.abs();
        let column_distance = column_delta.abs();
        let mut shape = if row_distance == column_distance {
            LineShape::Diagonal
        } else if column_distance > row_distance {
            LineShape::ColumnMajor
        } else {
            LineShape::RowMajor
        };
        if row_distance == 0 {
            shape = LineShape::ColumnOnly;
        }
        if column_distance == 0 {
            shape = LineShape::RowOnly;
        }
        Self {
            target_row: GameInt::from(target.row),
            target_column: GameInt::from(target.column),
            original_row_delta: row_delta,
            original_column_delta: column_delta,
            row_step: if row_delta > 0 { 1 } else { -1 },
            column_step: if column_delta > 0 { 1 } else { -1 },
            determinant: -(column_delta * start_row) + row_delta * start_column,
            shape,
        }
    }

    fn reached(self, position: Position) -> bool {
        GameInt::from(position.row) == self.target_row
            && GameInt::from(position.column) == self.target_column
    }

    fn advance(self, position: Position) -> Position {
        let mut row = GameInt::from(position.row);
        let mut column = GameInt::from(position.column);
        match self.shape {
            LineShape::Diagonal => {
                row += self.row_step;
                column += self.column_step;
            }
            LineShape::ColumnOnly => column += self.column_step,
            LineShape::RowOnly => row += self.row_step,
            LineShape::ColumnMajor => {
                column += self.column_step;
                row = (self.determinant - self.original_row_delta * column)
                    / -self.original_column_delta;
            }
            LineShape::RowMajor => {
                row += self.row_step;
                column =
                    (self.original_column_delta * row + self.determinant) / self.original_row_delta;
            }
        }
        Position::new(row as u8, column as u8)
    }
}

fn packed_target(game: &GameState, effect: Id<EffectRecord>) -> Option<Position> {
    const TARGET_ROW_SHIFT: u32 = 8;
    let target = game.effects.get(effect).next?;
    let packed = game.effects.get(target).magnitude as GameWord;
    Some(Position::new(
        (packed >> TARGET_ROW_SHIFT) as u8,
        packed as u8,
    ))
}

/// Fly a projectile along the line to the destination packed in the
/// record after the flight record (row<<8|column), pacing itself to
/// value/10 steps.  A refusing square ends the flight: a creature there
/// takes the dispatched impact, a floor occupant with appearance 50+
/// the mode-four action, anything else drops the projectile short.  In
/// view, each step draws the projectile's kind glyph, dwells for the
/// option_dwell_rate spin loop, then restores the square from the wipe
/// image.  The flight record is freed on the way out.
/// C: `itemall.c::projectile_fly_to_target`.
// @c-function projectile_fly_to_target
pub fn projectile_fly_to_target(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    projectile: Id<Item>,
    flight: Id<EffectRecord>,
) -> bool {
    const RANGE_COST_PER_SQUARE: GameInt = 10;
    const BLOCKING_APPEARANCE: u8 = 50;
    let start = game.items.get(projectile).position();
    if game
        .hero
        .is_some_and(|hero| CellGameServices::can_see_coordinate(services, game, hero, start))
    {
        services.play_sound_effect(SoundEffect::NoiseLong);
    }
    if game.effects.get(flight).magnitude == 0 {
        place_on_map(game, services, Some(start), Some(projectile));
        detach_item_effect_run(&mut state.command.pool, game, projectile, flight);
        return false;
    }
    let Some(target) = packed_target(game, flight) else {
        detach_item_effect_run(&mut state.command.pool, game, projectile, flight);
        return false;
    };
    let mut remaining = game.effects.get(flight).magnitude / RANGE_COST_PER_SQUARE;
    let record = game.items.get(projectile);
    let glyph = game.item_catalog.kind(record.item_class, record.kind).glyph;
    let line = GridLine::new(start, target);
    let mut position = start;
    while !line.reached(position) {
        let previous = position;
        position = line.advance(position);
        if !cell_accepts_object(
            game,
            GameInt::from(position.row),
            GameInt::from(position.column),
        ) {
            if let Some(actor) = game.map.cell(position).actor {
                if run_to_hit_handlers(game, services, actor, projectile, 0) != 0 {
                    resolve_item_impact(&mut state.command, game, services, actor, projectile);
                    break;
                }
            }
            if let Some(feature) = game.map.cell(position).floor_items {
                if game.items.get(feature).appearance >= BLOCKING_APPEARANCE {
                    crate::commands::apply_mode_four_action(game, services, projectile, feature);
                    break;
                }
            }
            place_on_map(game, services, Some(previous), Some(projectile));
            break;
        }
        if game.items.get(projectile).flags.0 == ItemFlags::FREED {
            return false;
        }
        if CellGameServices::position_is_in_view(services, game, position)
            && game.hero.is_some_and(|hero| {
                CellGameServices::can_see_coordinate(services, game, hero, position)
            })
        {
            services.animate_projectile_step(game, position, glyph);
            game.map.cell_mut(position).screen.display_dirty = true;
        }
        if remaining <= 0 {
            break;
        }
        remaining -= 1;
    }
    if game.items.get(projectile).flags.0 != ItemFlags::FREED
        && game.items.get(projectile).row == start.row
        && game.items.get(projectile).column == start.column
    {
        place_on_map(game, services, Some(position), Some(projectile));
    }
    if game.items.get(projectile).flags.0 != ItemFlags::FREED
        && game.effects.get(flight).flags.0 != EffectFlags::FREED
    {
        detach_item_effect_run(&mut state.command.pool, game, projectile, flight);
    }
    false
}

/// Walk a creature along the Bresenham-style line to the destination
/// packed in the record after this one (row<<8|column), one square at a
/// time.  A square that refuses the mover ends the flight: a creature
/// there gets resolve_actor_collision, a floor occupant with appearance
/// 50+ gets apply_position_damage.  Kind-11 records pace the walk to
/// amount/10 steps.  Afterwards the mover is re-seated, the record
/// removed, the view rescrolled for the hero, and mode 0x40 hands off
/// to the cell scan.
/// C: `itemall.c::move_actor_along_line`.
// @c-function move_actor_along_line
pub fn move_actor_along_line(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
    movement: Id<EffectRecord>,
) -> bool {
    const STEP_DIVISOR: GameInt = 10;
    const COLLISION_APPEARANCE: u8 = 50;
    const SCROLL_MARGIN: GameInt = 4;
    let start = game.actors.get(actor).position;
    if game.effects.get(movement).kind == EffectKindId::ItemFlight.id()
        && game.effects.get(movement).magnitude == 0
    {
        return false;
    }
    let mut remaining = game.effects.get(movement).magnitude / STEP_DIVISOR;
    if actor_visible_to_hero(game, services, actor) {
        services.play_sound_effect(SoundEffect::NoiseLong);
    }
    let Some(target) = packed_target(game, movement) else {
        detach_actor_effect(&mut state.command.pool, game, actor, movement);
        return false;
    };
    let line = GridLine::new(start, target);
    let mut position = start;
    let mut last_open = start;
    while !line.reached(position) {
        position = line.advance(position);
        if !cell_accepts_object(
            game,
            GameInt::from(position.row),
            GameInt::from(position.column),
        ) {
            if last_open != start {
                detach_actor_from_cell(game, services, actor);
                add_actor_to_cell(game, services, last_open, actor);
            }
            if let Some(occupant) = game.map.cell(position).actor {
                services.resolve_actor_collision(game, actor, occupant);
            } else if let Some(feature) = game.map.cell(position).floor_items {
                if game.items.get(feature).appearance >= COLLISION_APPEARANCE {
                    services.apply_position_damage(game, actor, feature);
                }
            }
            if !game
                .actors
                .get(actor)
                .state_flags
                .contains(ActorStateFlags::GONE)
            {
                detach_actor_effect(&mut state.command.pool, game, actor, movement);
            }
            return false;
        }
        last_open = position;
        if game
            .actors
            .get(actor)
            .state_flags
            .contains(ActorStateFlags::GONE)
        {
            return false;
        }
        if remaining <= 0 {
            break;
        }
        remaining -= 1;
    }
    if position != start {
        detach_actor_from_cell(game, services, actor);
        add_actor_to_cell(game, services, position, actor);
    }
    detach_actor_effect(&mut state.command.pool, game, actor, movement);
    if game.hero == Some(actor) {
        if !services.record_is_in_view(game, actor) {
            services.adjust_view_after_forced_move(game, actor, SCROLL_MARGIN);
        }
        refresh_actor_view_edges(game, services, actor);
    }
    if game
        .actors
        .get(actor)
        .modes
        .contains(ActorModes::SCANS_FLOOR)
    {
        scan_actor_cell_objects(game, services, actor);
    }
    false
}

fn is_gem(game: &GameState, item: Id<Item>) -> bool {
    let record = game.items.get(item);
    let capabilities = game
        .item_catalog
        .kind(record.item_class, record.kind)
        .capabilities;
    capabilities.contains(ItemKindCapabilities::GEM_CHAIN_ANCHOR)
        || capabilities.contains(ItemKindCapabilities::GEM_CHAIN_FOLLOWER)
}

fn make_effect(
    pool: &mut PoolState,
    game: &mut GameState,
    kind: GameWord,
    strength: GameInt,
    magnitude: GameInt,
    tag: GameWord,
    handler: GameInt,
) -> Id<EffectRecord> {
    let effect = allocate_pool_record(pool, game);
    *game.effects.get_mut(effect) = EffectRecord {
        kind,
        strength,
        magnitude,
        tag,
        handler,
        ..EffectRecord::default()
    };
    effect
}

/// Weave spells onto a gem held in hand: pick the gem (its kind's
/// variant table must be the gem table, and it must not be woven
/// already, flag 0x20), then for attempts/5+1 rounds pick a spellbook,
/// a page, and a master-variant spell whose craft_kind_types class is
/// nonzero.  Class 1 spells attach a tag-0x3ec/handler-0x6e record plus
/// a tag-0x3eb/handler-0x7b one; class 2 a tag-0x417 record with the
/// definition's own handler — magnitude is half the actor's level.
/// Each round risks shattering the gem; the gem's 0x3ec effects run on
/// the way out.
/// C: `itemall.c::craft_item_attachment`.
// @c-function craft_item_attachment
pub fn craft_item_attachment(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
    action: Id<EffectRecord>,
) -> bool {
    const ATTEMPT_DIVISOR: GameInt = 5;
    const SHATTER_ROLL_MULTIPLIER: GameInt = 3;
    const ATTACHMENT_LEVEL_DIVISOR: u8 = 2;
    if game.actors.get(actor).equipment.is_none() {
        return false;
    }
    clear_screen_entries(&mut state.command.menu);
    let (right, left) = game
        .actors
        .get(actor)
        .equipment
        .as_ref()
        .map(|slots| (slots.right_hand(), slots.left_hand()))
        .unwrap_or((None, None));
    let mut tool = None;
    for candidate in [right, left].into_iter().flatten() {
        if is_gem(game, candidate) {
            add_text_list_entry(
                &mut state.command.menu,
                game,
                MenuTarget::Item(candidate),
                None,
            );
            tool = Some(candidate);
        }
    }
    if state.command.menu.entries.is_empty() {
        services.write_message_line("no gem in hand!");
        return false;
    }
    if state.command.menu.entries.len() > 1 {
        tool = selected_menu_item(state, game, services, "which gem? ", true);
    }
    let Some(tool) = tool else {
        services.write_message_line("neither");
        return false;
    };
    if game.items.get(tool).flags.contains(ItemFlags::SPELL_WOVEN) {
        services.write_message_line("gem has spells on it already ");
        return false;
    }
    let attempt_count = game.effects.get(action).magnitude / ATTEMPT_DIVISOR + 1;
    let mut attempt = 0;
    while attempt < attempt_count {
        clear_screen_entries(&mut state.command.menu);
        let mut book = list_pack_spellbooks(&mut state.command, game, actor);
        if state.command.menu.entries.is_empty() {
            services.write_message_line("no spellbook in pack");
            return false;
        }
        if state.command.menu.entries.len() > 1 {
            book = selected_menu_item(state, game, services, "which book?", false);
        }
        let Some(book) = book else {
            services.write_message_line("none");
            walk_mutating_effects(game, services, Some(tool), EffectTagId::OnPickUp.id());
            return false;
        };
        clear_screen_entries(&mut state.command.menu);
        let mut page = list_spellbook_pages(&mut state.command, game, book);
        if state.command.menu.entries.is_empty() {
            services.write_message_line("no pages in spellbook!");
            walk_mutating_effects(game, services, Some(tool), EffectTagId::OnPickUp.id());
            return false;
        }
        if state.command.menu.entries.len() > 1 {
            page = selected_menu_item(state, game, services, "Which page?", false);
        }
        let Some(page) = page else {
            services.write_message_line("none");
            walk_mutating_effects(game, services, Some(tool), EffectTagId::OnPickUp.id());
            return false;
        };

        clear_screen_entries(&mut state.command.menu);
        let mut record = game.items.get(page).effects;
        while let Some(effect) = record {
            let snapshot = game.effects.get(effect);
            let definition = action_definition_from_record_kind(snapshot.kind);
            let craftable = definition.is_some()
                && game
                    .type_catalog
                    .action(definition.expect("checked above"))
                    .map(|action| action.craft_attachment)
                    .unwrap_or_default()
                    != CraftAttachmentKind::Unsupported;
            if craftable {
                add_text_list_entry(
                    &mut state.command.menu,
                    game,
                    MenuTarget::Effect(effect),
                    None,
                );
            }
            let mut end = effect;
            while game.effects.get(end).flags.contains(EffectFlags::CHAINED) {
                let Some(next) = game.effects.get(end).next else {
                    break;
                };
                end = next;
            }
            record = game.effects.get(end).next;
        }
        let Some(selected) = select_ability_from_menu(
            &mut state.command.menu,
            game,
            services,
            "which spell?",
            false,
        ) else {
            services.write_message_line("none");
            continue;
        };
        if services.random_below(attempt_count * SHATTER_ROLL_MULTIPLIER) <= attempt + 1 {
            if let Some(slots) = game.actors.get_mut(actor).equipment.as_mut() {
                if slots.right_hand() == Some(tool) {
                    slots.set_right_hand(None);
                }
                if slots.left_hand() == Some(tool) {
                    slots.set_left_hand(None);
                }
            }
            release_item_chain(&mut state.command.pool, game, Some(tool));
            services.play_sound_effect(SoundEffect::CrackleDescending);
            services.write_message_line("the gem explodes into fine shards!");
            return true;
        }
        let selected_record = game.effects.get(selected).clone();
        let definition_id = action_definition_from_record_kind(selected_record.kind)
            .expect("crafting choices contain action definitions");
        let scale = GameInt::from(game.actors.get(actor).level / ATTACHMENT_LEVEL_DIVISOR);
        match game
            .type_catalog
            .action(definition_id)
            .map(|action| action.craft_attachment)
            .unwrap_or_default()
        {
            CraftAttachmentKind::Paired => {
                let pickup = make_effect(
                    &mut state.command.pool,
                    game,
                    selected_record.kind,
                    selected_record.strength,
                    scale,
                    EffectTagId::OnPickUp.id(),
                    DefinitionHandler::ExecutePositionCallbacks.id(),
                );
                let mut head = game.items.get(tool).effects;
                attach_generation_record(
                    &mut game.effects,
                    &mut head,
                    pickup,
                    EffectFlags::CHAINED,
                );
                game.items.get_mut(tool).effects = head;
                let fastened = make_effect(
                    &mut state.command.pool,
                    game,
                    selected_record.kind,
                    selected_record.strength,
                    scale,
                    EffectTagId::FastenedItem.id(),
                    DefinitionHandler::ApplyActorEffect.id(),
                );
                let mut head = game.items.get(tool).effects;
                attach_generation_record(&mut game.effects, &mut head, fastened, 0);
                game.items.get_mut(tool).effects = head;
            }
            CraftAttachmentKind::Single => {
                let handler = game
                    .type_catalog
                    .action(definition_id)
                    .expect("a selected craftable spell has a valid action definition")
                    .handler;
                let taught = make_effect(
                    &mut state.command.pool,
                    game,
                    selected_record.kind,
                    selected_record.strength,
                    scale,
                    EffectTagId::TaughtSpell.id(),
                    handler,
                );
                let mut head = game.items.get(tool).effects;
                attach_generation_record(&mut game.effects, &mut head, taught, 0);
                game.items.get_mut(tool).effects = head;
            }
            CraftAttachmentKind::Unsupported => {
                services.write_message_line("cannot weave this spell!");
                attempt += 1;
                continue;
            }
        }
        game.items
            .get_mut(tool)
            .flags
            .insert(ItemFlags::SPELL_WOVEN);
        let name = game
            .type_catalog
            .action(definition_id)
            .expect("a selected craftable spell has a valid action definition")
            .name;
        services.write_message_line(&format!("adding{name} to gem"));
        attempt += 1;
    }
    walk_mutating_effects(game, services, Some(tool), EffectTagId::OnPickUp.id());
    true
}

fn actor_uses_first_spell_tradition(game: &GameState, actor: Id<Actor>) -> bool {
    let record = game.actors.get(actor);
    game.bestiary.required_species(record.kind_index).variants[usize::from(record.variant.0)]
        .generation
        .divine_library
}

fn book_is_readable(game: &GameState, item: Id<Item>, first_tradition: bool) -> bool {
    if first_tradition {
        game.items
            .get(item)
            .flags
            .contains(ItemFlags::FIRST_SPELL_TRADITION)
    } else {
        game.items
            .get(item)
            .flags
            .contains(ItemFlags::SECOND_SPELL_TRADITION)
    }
}

/// Transcribe a spell between spellbooks: the actor's kind template
/// (trait bit 8) decides which book class it can read (item flag 0x40
/// or 0x80); pick a source book, a page, and a master-variant spell,
/// then a distinct target book — stepping past the spell's depth worth
/// of books — and splice the spell into the target's pages in ascending
/// kind order, refusing duplicates.
/// C: `itemall.c::transfer_selected_item`.
// @c-function transfer_selected_item
pub fn transfer_selected_item(
    state: &mut ItemState,
    game: &mut GameState,
    services: &mut impl ItemGameServices,
    actor: Id<Actor>,
) -> bool {
    let first_tradition = actor_uses_first_spell_tradition(game, actor);
    clear_screen_entries(&mut state.command.menu);
    let mut chosen = list_pack_spellbooks(&mut state.command, game, actor);
    if state.command.menu.entries.is_empty() {
        services.write_message_line("no spellbook in pack");
        return false;
    }
    if state.command.menu.entries.len() > 1 {
        chosen = selected_menu_item(state, game, services, "copy from which book?", false);
    }
    let Some(chosen) = chosen else {
        services.write_message_line("none");
        return false;
    };
    if !book_is_readable(game, chosen, first_tradition) {
        services.write_message_line("cannot read this spellbook!");
        return false;
    }
    clear_screen_entries(&mut state.command.menu);
    let mut source = list_spellbook_pages(&mut state.command, game, chosen);
    if state.command.menu.entries.is_empty() {
        services.write_message_line("no pages in spellbook!");
        return false;
    }
    if state.command.menu.entries.len() > 1 {
        source = selected_menu_item(state, game, services, "which page?", false);
    }
    let Some(source) = source else {
        services.write_message_line("none");
        return false;
    };
    clear_screen_entries(&mut state.command.menu);
    let mut effect = game.items.get(source).effects;
    while let Some(record) = effect {
        if action_definition_from_record_kind(game.effects.get(record).kind).is_some() {
            add_text_list_entry(
                &mut state.command.menu,
                game,
                MenuTarget::Effect(record),
                None,
            );
        }
        effect = game.effects.get(record).next;
    }
    let Some(selected) = select_ability_from_menu(
        &mut state.command.menu,
        game,
        services,
        "which spell?",
        false,
    ) else {
        services.write_message_line("none");
        return false;
    };
    clear_screen_entries(&mut state.command.menu);
    let _ = list_pack_spellbooks(&mut state.command, game, actor);
    if state.command.menu.entries.is_empty() {
        services.write_message_line("no spellbook in pack");
        return false;
    }
    if state.command.menu.entries.len() == 1 {
        services.write_message_line("no spellbook to copy to");
        return false;
    }
    let target = selected_menu_item(state, game, services, "copy to which book?", false);
    let Some(mut target) = target else {
        services.write_message_line("none");
        return false;
    };
    if !book_is_readable(game, target, first_tradition) {
        services.write_message_line("cannot read this spellbook!");
        return false;
    }
    if target == chosen {
        services.write_message_line("cannot copy a spell onto itself");
        return true;
    }
    let selected_kind = game.effects.get(selected).kind;
    let spell_level = game
        .type_catalog
        .required_action(
            action_definition_from_record_kind(selected_kind)
                .expect("spellbook entries contain action definitions"),
        )
        .spell_level;
    for _ in 0..spell_level {
        target = game
            .items
            .get(target)
            .next
            .expect("spellbook target has one page for every spell level");
    }
    let mut insertion = game.items.get(target).effects;
    while let Some(current) = insertion {
        let current_kind = game.effects.get(current).kind;
        if action_definition_from_record_kind(current_kind).is_some()
            && current_kind as i16 >= selected_kind as i16
        {
            break;
        }
        insertion = game.effects.get(current).next;
    }
    let snapshot = game.effects.get(selected).clone();
    if game.items.get(source).effects == Some(selected) {
        game.items.get_mut(source).effects = snapshot.next;
    }
    if let Some(previous) = snapshot.previous {
        game.effects.get_mut(previous).next = snapshot.next;
    }
    if let Some(next) = snapshot.next {
        game.effects.get_mut(next).previous = snapshot.previous;
    }
    game.effects.get_mut(selected).previous = None;
    game.effects.get_mut(selected).next = None;
    if let Some(insertion) = insertion {
        if game.effects.get(insertion).kind == selected_kind {
            services.write_message_line("cannot copy spell onto itself");
            free_record_chain(&mut state.command.pool, &mut game.effects, Some(selected));
            return true;
        }
        let previous = game.effects.get(insertion).previous;
        if game.items.get(target).effects == Some(insertion) {
            game.items.get_mut(target).effects = Some(selected);
        }
        game.effects.get_mut(selected).previous = previous;
        game.effects.get_mut(selected).next = Some(insertion);
        if let Some(previous) = previous {
            game.effects.get_mut(previous).next = Some(selected);
        }
        game.effects.get_mut(insertion).previous = Some(selected);
    } else {
        let mut head = game.items.get(target).effects;
        attach_generation_record(&mut game.effects, &mut head, selected, 0);
        game.items.get_mut(target).effects = head;
    }
    services.write_message_line("spell transcribed");
    true
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{Actor, MapGrid};

    #[test]
    fn definition_amount_transform_preserves_recovered_order() {
        assert_eq!(transformed_amount(ActionDefinitionFlags::NONE, 19), 19);
        assert_eq!(
            transformed_amount(ActionDefinitionFlags::REDUCES_AMOUNT, 19),
            4
        );
        assert_eq!(
            transformed_amount(
                ActionDefinitionFlags::REDUCES_AMOUNT
                    .union(ActionDefinitionFlags::QUADRUPLES_AMOUNT)
                    .union(ActionDefinitionFlags::NEGATES_AMOUNT),
                19,
            ),
            -16
        );
    }

    #[test]
    fn grid_line_matches_axis_diagonal_and_uneven_steps() {
        fn positions(start: Position, target: Position) -> Vec<Position> {
            let line = GridLine::new(start, target);
            let mut result = Vec::new();
            let mut position = start;
            while !line.reached(position) {
                position = line.advance(position);
                result.push(position);
            }
            result
        }

        assert_eq!(
            positions(Position::new(10, 10), Position::new(13, 13)),
            [
                Position::new(11, 11),
                Position::new(12, 12),
                Position::new(13, 13)
            ]
        );
        assert_eq!(
            positions(Position::new(10, 10), Position::new(10, 7)),
            [
                Position::new(10, 9),
                Position::new(10, 8),
                Position::new(10, 7)
            ]
        );
        assert_eq!(
            positions(Position::new(10, 10), Position::new(12, 15)),
            [
                Position::new(10, 11),
                Position::new(10, 12),
                Position::new(11, 13),
                Position::new(11, 14),
                Position::new(12, 15)
            ]
        );
    }

    #[test]
    fn effect_run_detach_releases_only_the_flagged_group() {
        let mut state = ItemState::default();
        let mut game = GameState {
            map: MapGrid::new(100, 50),
            ..GameState::default()
        };
        let actor = game.actors.insert(Actor::default());
        let first = game.effects.insert(EffectRecord {
            flags: EffectFlags(EffectFlags::CHAINED),
            ..EffectRecord::default()
        });
        let second = game.effects.insert(EffectRecord {
            previous: Some(first),
            ..EffectRecord::default()
        });
        let retained = game.effects.insert(EffectRecord {
            previous: Some(second),
            ..EffectRecord::default()
        });
        game.effects.get_mut(first).next = Some(second);
        game.effects.get_mut(second).next = Some(retained);
        game.actors.get_mut(actor).effects = Some(first);

        detach_actor_effect_run(&mut state.command.pool, &mut game, actor, first);

        assert_eq!(game.actors.get(actor).effects, Some(retained));
        assert_eq!(game.effects.get(retained).previous, None);
        assert_eq!(game.effects.get(first).flags.0, EffectFlags::FREED);
        assert_eq!(game.effects.get(second).flags.0, EffectFlags::FREED);
        assert_ne!(game.effects.get(retained).flags.0, EffectFlags::FREED);
    }

    #[test]
    fn exclusive_actor_states_match_the_three_c_cases() {
        let mut game = GameState::default();
        let actor = game.actors.insert(Actor {
            state_flags: ActorStateFlags(
                ActorStateFlags::HUNTING | ActorStateFlags::ASLEEP | ActorStateFlags::CASTING,
            ),
            ..Actor::default()
        });
        set_record_state(&mut game, actor, ActorStateFlags::ASLEEP);
        assert_eq!(
            game.actors.get(actor).state_flags.0 & 7,
            ActorStateFlags::ASLEEP
        );
        set_record_state(&mut game, actor, ActorStateFlags::CASTING);
        assert_eq!(
            game.actors.get(actor).state_flags.0 & 7,
            ActorStateFlags::CASTING
        );
    }
}
