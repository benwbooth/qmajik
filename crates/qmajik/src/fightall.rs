//! Direct translation of `recomp/source/fightall.c`.
//!
//! The recovered combat translation unit owns damage-over-time handlers,
//! collisions and forced movement, field-record upkeep, and the leaf map
//! refresh routines used while combat changes a square. Native records use
//! typed arena identities; presentation that was performed through BGI calls
//! is expressed as an explicit host service.

use crate::actorsys::{destroy_actor, find_random_nearby_object};
use crate::cellrm::{
    add_node_chain_to_cell, detach_object_chain, place_on_map, unlink_cell_link, CellGameServices,
    RenderedGlyph,
};
use crate::itemall::{
    detach_actor_effect, detach_item_effect_run, insert_effect_after, move_actor_along_line,
    prepend_actor_effect, projectile_fly_to_target, set_record_state, unlink_inventory_node,
    ItemGameServices, ItemState,
};
use crate::menuall::{resolve_record_position, MenuGameServices};
use crate::model::{
    Actor, ActorStateFlags, Direction, EffectFlags, EffectRecord, EventCallback, EventRecord,
    GameInt, GameState, GameWord, Id, Item, ItemFlags, ItemKindCapabilities, Position, TerrainKind,
};
use crate::navall::{direction_from_delta, direction_from_roll};
use crate::platform::SoundEffect;
use crate::poolmem::{
    allocate_pool_record, free_record_chain, release_item_chain, take_holder_of_record,
};
use crate::worldsys::{attach_item_effect, format_item_display_name, WorldGameServices};

const MASTER_VARIANT_MARK: GameWord = 32_768;
const MASTER_VARIANT_INDEX_MASK: GameWord = 32_767;
const RECORD_RUN_CONTINUES: GameWord = EffectFlags::CHAINED;
const PERCENT_ROLL_FACES: GameInt = 100;
const RANDOM_RESULT_BASE: GameInt = 1;
const COMPASS_ROLL_FACES: GameInt = 9;
const PACKED_ROW_SHIFT: u32 = 8;
const LOW_BYTE_MASK: GameWord = 255;

const EFFECT_ENCHANTMENT: GameWord = 4;
const EFFECT_FIRE_RESISTANCE: GameWord = 9;
const EFFECT_ITEM_FLIGHT: GameWord = 11;
const EFFECT_GRIP_RESISTANCE: GameWord = 29;
const EFFECT_REMOVED_ON_HIT: GameWord = 26;
const EFFECT_FLIGHT_TARGET: GameWord = 63;
const EFFECT_COLD_RESISTANCE: GameWord = 65;
const EFFECT_GENERATED_FIELD_UPKEEP: GameWord = 70;
const EFFECT_FIELD_POSITION: GameWord = 71;
const EFFECT_FIELD_UPKEEP: GameWord = 72;
const EFFECT_ACID_RESISTANCE: GameWord = 68;
const EFFECT_CONCEALED_ITEM: GameWord = 85;
const EFFECT_HAZARD: GameWord = 86;
const EFFECT_REVIVAL: GameWord = 126;
const EFFECT_CONFUSION: GameWord = 137;
const EFFECT_NAME_SLOT: GameWord = 149;
const EFFECT_MAP_FIELD: GameWord = 1_065;
const EFFECT_BLOCKS_CELL: GameWord = 1_116;

const TAG_ARRIVAL: GameWord = 1_009;
const TAG_FIELD_CREATURE_EFFECT: GameWord = 1_009;
const TAG_PRE_ACTION_PHASE: GameWord = 1_022;
const TAG_ITEM_IMPACT: GameWord = 1_026;
const TAG_TOUCH_PRIMARY: GameWord = 1_029;
const TAG_STRENGTH: GameWord = 1_030;
const TAG_TO_HIT_BONUS: GameWord = 1_032;
const TAG_DAMAGE_BONUS: GameWord = 1_033;
const TAG_ARMOUR_OR_POWER: GameWord = 1_034;
const TAG_FIELD_UPKEEP: GameWord = 1_043;
const TAG_PACE: GameWord = 1_048;
const TAG_DEXTERITY: GameWord = 1_054;
const TAG_MAP_FIELD: GameWord = 1_118;
const TAG_CONSTITUTION: GameWord = 1_121;

const HANDLER_MAP_FIELD: GameInt = 17;
const HANDLER_GUARDED_EFFECT: GameInt = 45;
const HANDLER_FIELD_UPKEEP: GameInt = 151;

const FIRST_INTERIOR_COORDINATE: GameInt = 1;
const LAST_INTERIOR_ROW: GameInt = 98;
const LAST_INTERIOR_COLUMN: GameInt = 48;
const WALL_GLYPH: u8 = 219;

#[derive(Clone, Debug, Default)]
/// Persistent state for fight operations.
pub struct FightState {
    /// Nested item/command state used by projectile and impact handlers.
    pub item: ItemState,
    /// Runtime strength used by the definition-linked persistent field.
    pub map_field_base_strength: GameInt,
}

/// Combat-specific dispatch and presentation supplied by the final native
/// game composition. Every method corresponds to real recovered behavior;
/// integer handler selectors never become host function pointers.
pub trait FightGameServices: ItemGameServices {
    /// Dispatch total effect handler.
    fn dispatch_total_effect_handler(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
        running_total: GameInt,
    ) -> GameInt;
    /// Place the actor currently selected through the combat link context.
    fn place_current_linked_target(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Flash an impact marker when its target cell is visible.
    fn flash_visible_impact(
        &mut self,
        game: &GameState,
        position: Position,
        true_glyph: RenderedGlyph,
        restored_character: u8,
    );
    /// Blink an item's glyph when its map position is visible.
    fn blink_map_item(
        &mut self,
        game: &GameState,
        position: Position,
        glyph: u8,
        effect_coloured: bool,
    );
    /// Select the recovered deep-level colour used for a combat border.
    fn deep_border_colour(&self) -> u8;
}

fn effect_is_freed(game: &GameState, effect: Id<EffectRecord>) -> bool {
    game.effects.get(effect).flags.0 == EffectFlags::FREED
}

fn item_is_freed(game: &GameState, item: Id<Item>) -> bool {
    game.items.get(item).flags.0 == ItemFlags::FREED
}

fn actor_is_gone(game: &GameState, actor: Id<Actor>) -> bool {
    game.actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
}

fn hero_can_see_actor(
    game: &GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
) -> bool {
    game.hero.is_some_and(|hero| {
        CellGameServices::actor_is_visible_from(
            services,
            game,
            game.actors.get(hero).position,
            actor,
        )
    })
}

fn hero_can_see_position(
    game: &GameState,
    services: &mut impl FightGameServices,
    position: Position,
) -> bool {
    game.hero
        .is_some_and(|hero| CellGameServices::can_see_coordinate(services, game, hero, position))
}

fn destroy_combat_actor(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
) {
    destroy_actor(&mut state.item.command.pool, game, services, actor);
}

fn make_record(
    state: &mut FightState,
    game: &mut GameState,
    kind: GameWord,
    strength: GameInt,
    magnitude: GameInt,
    tag: GameWord,
    handler: GameInt,
) -> Id<EffectRecord> {
    let record = allocate_pool_record(&mut state.item.command.pool, game);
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

fn schedule_record_event(
    game: &mut GameState,
    repeat_period: GameInt,
    held_item: Option<Id<Item>>,
    held_effect: Id<EffectRecord>,
    delay: GameInt,
    callback: GameInt,
    argument: GameInt,
) {
    let event = game.event_records.insert(EventRecord {
        due_tick: game.game_clock.wrapping_add(delay),
        repeat_period,
        callback: EventCallback::Other(callback),
        integer_argument: argument,
        held_effect: Some(held_effect),
        held_item,
        ..EventRecord::default()
    });
    game.event_queue.insert(0, event);
}

fn add_actor_hit_points(game: &mut GameState, actor: Id<Actor>, amount: GameInt) {
    let hit_points = game.actors.get(actor).stats.hit_points;
    game.actors.get_mut(actor).stats.hit_points = hit_points.wrapping_add(amount);
}

fn subtract_actor_hit_points(game: &mut GameState, actor: Id<Actor>, amount: GameInt) {
    add_actor_hit_points(game, actor, amount.wrapping_neg());
}

fn resistance_adjusted_damage(
    game: &GameState,
    actor: Id<Actor>,
    effect_kind: GameWord,
    damage: GameInt,
) -> GameInt {
    const NONHERO_MULTIPLIER: GameInt = 3;
    const MAXIMUM_RESISTANCE: GameInt = 90;
    let mut resistance = count_effect_amount(game, actor, effect_kind);
    if game.hero != Some(actor) {
        resistance = resistance.wrapping_mul(NONHERO_MULTIPLIER);
    }
    resistance = resistance.min(MAXIMUM_RESISTANCE);
    let damage = damage.wrapping_sub(damage.wrapping_mul(resistance) / PERCENT_ROLL_FACES);
    damage.max(0)
}

fn detach_single_actor_effect(
    state: &mut FightState,
    game: &mut GameState,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) {
    detach_actor_effect(&mut state.item.command.pool, game, actor, effect);
}

/// Destroy a record and everything chained behind it: detach it from its
/// square when it stands on one, announce `"The <name> is destroyed"` when
/// asked to and the hero has line of sight, blank the forty-byte name slot
/// of every chained record that carries a name-slot effect, and hand
/// the whole chain back to the pool.  A freed record (+0x10 flags == 0x80)
/// is left alone.
/// C: `fightall.c::remove_actor_record`.
// @c-function remove_actor_record
pub fn remove_actor_record(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    item: Id<Item>,
    announce: bool,
) {
    if item_is_freed(game, item) {
        return;
    }
    let position = game.items.get(item).position();
    if position.row != 0 && position.column != 0 {
        detach_object_chain(game, services, item);
    }
    if announce && hero_can_see_position(game, services, position) {
        let name = format_item_display_name(game, services, item);
        services.write_message_line(&format!("The{name} is destroyed"));
    }
    let mut cursor = Some(item);
    while let Some(current) = cursor {
        if let Some(effect) = game
            .effects
            .find_by_kind(game.items.get(current).effects, EFFECT_NAME_SLOT)
        {
            let slot = game.effects.get(effect).magnitude as usize;
            if let Some(name) = game.item_catalog.name_slots.get_mut(slot) {
                name.clear();
            }
        }
        cursor = game.items.get(current).next;
    }
    release_item_chain(&mut state.item.command.pool, game, Some(item));
}

/// An impact reaches a lying thing: a third of the force plus one may come
/// off its quality, and when the square is on view with the hero holding
/// line of sight, the square's glyph is flashed (wipe image, true glyph,
/// spin, wipe image, tilde).  At quality zero the thing is destroyed
/// (record destruction in this unit); quality's unsigned int byte wraps past
/// zero rather than going negative (as recovered).  Answers 0 only while
/// the thing still stands.
/// C: `fightall.c::apply_visible_impact`.
// @c-function apply_visible_impact
pub fn apply_visible_impact(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    item: Id<Item>,
    effect: Id<EffectRecord>,
) -> bool {
    const DAMAGE_DIVISOR: GameInt = 3;
    const DAMAGE_BASE: GameInt = 1;
    const FLASH_ROLL_FACES: GameInt = 10;
    const FLASH_ROLL_LIMIT: GameInt = 4;
    const QUALITY_ROLL_FACES: GameInt = 10;
    const QUALITY_ROLL_LIMIT: GameInt = 4;
    if !item_is_freed(game, item) && !effect_is_freed(game, effect) {
        let damage = game.effects.get(effect).magnitude / DAMAGE_DIVISOR + DAMAGE_BASE;
        let position = game.items.get(item).position();
        if services.random_below(FLASH_ROLL_FACES) < FLASH_ROLL_LIMIT
            && CellGameServices::position_is_in_view(services, game, position)
        {
            services.play_sound_effect(SoundEffect::HissContinuous);
            if hero_can_see_position(game, services, position) {
                let true_glyph = CellGameServices::map_cell_glyph(services, game, position);
                services.flash_visible_impact(game, position, true_glyph, b'~');
            }
        }
        if services.random_below(QUALITY_ROLL_FACES) < QUALITY_ROLL_LIMIT {
            let quality = game.items.get(item).quality;
            game.items.get_mut(item).quality = quality.wrapping_sub(damage as u8);
        }
        if game.items.get(item).quality > 0 {
            return false;
        }
        remove_actor_record(state, game, services, item, true);
    }
    true
}

/// Halve an effect on an item-family bearer; spent (half <= 2) it is
/// detached and freed.  Otherwise the bearer's quality sometimes absorbs
/// the half -- the follow-up (record destruction in this unit) would then
/// finish a ruined bearer, though quality's unsigned int type keeps that guard
/// from ever firing (as recovered).  Answers 1 when either record is gone.
/// C: `fightall.c::halve_target_record`.
// @c-function halve_target_record
pub fn halve_target_record(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    item: Id<Item>,
    effect: Id<EffectRecord>,
) -> bool {
    const SPENT_MAXIMUM: GameInt = 2;
    const QUALITY_ROLL_FACES: GameInt = 10;
    const QUALITY_ROLL_LIMIT: GameInt = 4;
    if item_is_freed(game, item) || effect_is_freed(game, effect) {
        return true;
    }
    let half = game.effects.get(effect).magnitude / 2;
    if half <= SPENT_MAXIMUM {
        detach_item_effect_run(&mut state.item.command.pool, game, item, effect);
        return true;
    }
    game.effects.get_mut(effect).magnitude = half;
    if services.random_below(QUALITY_ROLL_FACES) < QUALITY_ROLL_LIMIT {
        let quality = game.items.get(item).quality;
        game.items.get_mut(item).quality = quality.wrapping_sub(half as u8);
    }
    // The recovered comparison is against an unsigned byte and can never be
    // negative; preserve that behavior without an impossible Rust branch.
    false
}

/// Sum the magnitudes of every kind-matched effect on the creature itself
/// and on everything chained in its sixteen equipment slots, capped at 100.
/// The damage handlers read the answer as a resistance percentage.
/// C: `fightall.c::count_effect_amount`.
// @c-function count_effect_amount
pub fn count_effect_amount(game: &GameState, actor: Id<Actor>, kind: GameWord) -> GameInt {
    fn sum_chain(
        game: &GameState,
        mut cursor: Option<Id<EffectRecord>>,
        kind: GameWord,
    ) -> GameInt {
        let mut total: GameInt = 0;
        while let Some(effect) = game.effects.find_by_kind(cursor, kind) {
            total = total.wrapping_add(game.effects.get(effect).magnitude);
            cursor = game.effects.get(effect).next;
        }
        total
    }

    let mut total = sum_chain(game, game.actors.get(actor).effects, kind);
    if let Some(equipment) = &game.actors.get(actor).equipment {
        for first in equipment.items {
            let mut item = first;
            while let Some(current) = item {
                total = total.wrapping_add(sum_chain(game, game.items.get(current).effects, kind));
                item = game.items.get(current).next;
            }
        }
    }
    total.min(PERCENT_ROLL_FACES)
}

/// One tick of burning ("you are on fire"): on a coin flip the effect's
/// magnitude, less the victim's kind-9 fire-resistance total (tripled for
/// anything that is not the hero, capped at 90%), may come out of the
/// victim's hit points.  Answers 1 when the bearer was already gone, the
/// effect freed, or the victim dies of it.
/// C: `fightall.c::apply_probabilistic_actor_damage`.
// @c-function apply_probabilistic_actor_damage
pub fn apply_probabilistic_actor_damage(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const DAMAGE_GATE_ROLL_FACES: GameInt = 2;
    const MESSAGE_ROLL_FACES: GameInt = 10;
    const MESSAGE_ROLL_LIMIT: GameInt = 4;
    const APPLY_DAMAGE_ROLL_LIMIT: GameInt = 6;
    if actor_is_gone(game, actor) || effect_is_freed(game, effect) {
        return true;
    }
    if services.random_below(DAMAGE_GATE_ROLL_FACES) != RANDOM_RESULT_BASE {
        let amount = game.effects.get(effect).magnitude;
        services.play_sound_effect(SoundEffect::HissContinuous);
        if game.hero == Some(actor)
            && services.random_below(MESSAGE_ROLL_FACES) < MESSAGE_ROLL_LIMIT
        {
            services.write_message_line("you are on fire");
        }
        let damage = resistance_adjusted_damage(game, actor, EFFECT_FIRE_RESISTANCE, amount);
        if services.random_below(MESSAGE_ROLL_FACES) < APPLY_DAMAGE_ROLL_LIMIT {
            subtract_actor_hit_points(game, actor, damage);
            if game.hero == Some(actor) {
                services.write_message_line("you are burned");
            }
        }
        if game.actors.get(actor).stats.hit_points < 0 {
            destroy_combat_actor(state, game, services, actor);
            return true;
        }
    }
    false
}

/// One tick of the cold drain: on a random_below(10) >= 6 roll the effect
/// loses a quarter of its magnitude plus one; spent (<= 2) it is removed,
/// otherwise the remainder comes out of the victim's hit points after the
/// cold-resistance total (tripled for anything that is not the hero,
/// capped at 90%).  Answers 1 when the bearer was already gone or dies.
/// C: `fightall.c::apply_actor_resource_drain`.
// @c-function apply_actor_resource_drain
pub fn apply_actor_resource_drain(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const SPENT_MAXIMUM: GameInt = 2;
    const DRAIN_ROLL_FACES: GameInt = 10;
    const DRAIN_ROLL_MINIMUM: GameInt = 6;
    const CONTINUE_MESSAGE_ROLL_LIMIT: GameInt = 4;
    const MAGNITUDE_REDUCTION_DIVISOR: GameInt = 4;
    if actor_is_gone(game, actor) {
        return true;
    }
    if !effect_is_freed(game, effect)
        && services.random_below(DRAIN_ROLL_FACES) >= DRAIN_ROLL_MINIMUM
    {
        if game.hero == Some(actor) {
            services.write_message_line("you are frostbitten!");
        }
        let magnitude = game.effects.get(effect).magnitude;
        let amount = magnitude - magnitude / MAGNITUDE_REDUCTION_DIVISOR - 1;
        if amount <= SPENT_MAXIMUM {
            detach_single_actor_effect(state, game, actor, effect);
        } else {
            game.effects.get_mut(effect).magnitude = amount;
            if game.hero == Some(actor)
                && services.random_below(DRAIN_ROLL_FACES) < CONTINUE_MESSAGE_ROLL_LIMIT
            {
                services.write_message_line("you are freezing");
            }
            let damage = resistance_adjusted_damage(game, actor, EFFECT_COLD_RESISTANCE, amount);
            subtract_actor_hit_points(game, actor, damage);
            if game.actors.get(actor).stats.hit_points < 0 {
                destroy_combat_actor(state, game, services, actor);
                return true;
            }
        }
    }
    false
}

/// One tick inside smoke: usually a quarter of the effect's magnitude
/// comes off the victim's hit points; the hero coughs aloud, and a monster
/// the hero can see (find_visible_actor tests the line of sight) is named
/// "enveloped in smoke".  Answers 1 when the bearer was already gone, the
/// effect freed, or the victim dies of it.
/// C: `fightall.c::update_actor_smoke_damage`.
// @c-function update_actor_smoke_damage
pub fn update_actor_smoke_damage(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const DAMAGE_ROLL_FACES: GameInt = 4;
    const MESSAGE_ROLL_FACES: GameInt = 10;
    const MESSAGE_ROLL_LIMIT: GameInt = 6;
    const DAMAGE_DIVISOR: GameInt = 4;
    if actor_is_gone(game, actor) || effect_is_freed(game, effect) {
        return true;
    }
    if services.random_below(DAMAGE_ROLL_FACES) == RANDOM_RESULT_BASE {
        return false;
    }
    let damage = game.effects.get(effect).magnitude.max(0) / DAMAGE_DIVISOR;
    services.play_sound_effect(SoundEffect::PulsesThree);
    if game.hero == Some(actor) {
        if services.random_below(MESSAGE_ROLL_FACES) < MESSAGE_ROLL_LIMIT {
            services.write_message_line("the smoke makes you cough");
        }
    } else if services.random_below(MESSAGE_ROLL_FACES) < MESSAGE_ROLL_LIMIT
        && hero_can_see_actor(game, services, actor)
    {
        let name = WorldGameServices::describe_actor(services, game, actor);
        services.write_message_line(&format!("the {name} is enveloped in smoke"));
    }
    subtract_actor_hit_points(game, actor, damage);
    if game.actors.get(actor).stats.hit_points < 0 {
        destroy_combat_actor(state, game, services, actor);
        return true;
    }
    false
}

/// One tick in acid: half the effect's magnitude, less the victim's
/// acid-resistance total (tripled for anything that is not the
/// hero, capped at 90%), comes off the hit points.  A splashed hero may
/// also have pack items corrode -- each loses a point of quality, crumbling
/// away at zero -- while a monster the hero can see is named "burned by
/// acid".  Answers 1 when the bearer was already gone, the effect freed,
/// or the victim dies of it.
/// C: `fightall.c::resolve_weapon_impact`.
// @c-function resolve_weapon_impact
pub fn resolve_weapon_impact(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const DAMAGE_ROLL_FACES: GameInt = 4;
    const MESSAGE_ROLL_FACES: GameInt = 10;
    const MESSAGE_ROLL_LIMIT: GameInt = 6;
    const PACK_CORROSION_CHANCE: GameInt = 34;
    const DAMAGE_DIVISOR: GameInt = 2;
    if actor_is_gone(game, actor) || effect_is_freed(game, effect) {
        return true;
    }
    if services.random_below(DAMAGE_ROLL_FACES) == RANDOM_RESULT_BASE {
        return false;
    }
    let magnitude = game.effects.get(effect).magnitude;
    if game.hero == Some(actor) {
        services.play_sound_effect(SoundEffect::PairsRepeated);
        let message = if services.random_below(MESSAGE_ROLL_FACES) < MESSAGE_ROLL_LIMIT {
            "the acid burns you"
        } else {
            "you are surrounded by acid"
        };
        services.write_message_line(message);
        if services.random_below(PERCENT_ROLL_FACES) < magnitude {
            let mut cursor = game.actors.get(actor).inventory;
            while let Some(item) = cursor {
                let next = game.items.get(item).next;
                if services.random_below(PERCENT_ROLL_FACES) < PACK_CORROSION_CHANCE {
                    game.items.get_mut(item).quality = game.items.get(item).quality.wrapping_sub(1);
                    let name = format_item_display_name(game, services, item);
                    services.write_message_line(&format!("the{name} in your pack corrodes!"));
                    if game.items.get(item).quality == 0 {
                        unlink_inventory_node(
                            &mut state.item,
                            game,
                            services,
                            actor,
                            item,
                            "crumbled",
                        );
                        break;
                    }
                }
                cursor = next;
            }
        }
    } else if services.random_below(MESSAGE_ROLL_FACES) < MESSAGE_ROLL_LIMIT
        && hero_can_see_actor(game, services, actor)
    {
        let name = WorldGameServices::describe_actor(services, game, actor);
        services.write_message_line(&format!("the {name} is burned by acid"));
    }
    let damage =
        resistance_adjusted_damage(game, actor, EFFECT_ACID_RESISTANCE, magnitude) / DAMAGE_DIVISOR;
    subtract_actor_hit_points(game, actor, damage);
    if game.actors.get(actor).stats.hit_points < 0 {
        destroy_combat_actor(state, game, services, actor);
        return true;
    }
    false
}

/// One tick inside noxious gas: usually a third of the effect's magnitude
/// comes off the victim's hit points; the hero chokes aloud, and a monster
/// the hero can see (find_visible_actor tests the line of sight) is named
/// "gasping and choking".  Answers 1 when the bearer was already gone, the
/// effect freed, or the victim dies of it.
/// C: `fightall.c::apply_noxious_gas`.
// @c-function apply_noxious_gas
pub fn apply_noxious_gas(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const DAMAGE_ROLL_FACES: GameInt = 4;
    const MESSAGE_ROLL_FACES: GameInt = 10;
    const MESSAGE_ROLL_LIMIT: GameInt = 6;
    const DAMAGE_DIVISOR: GameInt = 3;
    if actor_is_gone(game, actor) || effect_is_freed(game, effect) {
        return true;
    }
    if services.random_below(DAMAGE_ROLL_FACES) == RANDOM_RESULT_BASE {
        return false;
    }
    let damage = game.effects.get(effect).magnitude.max(0) / DAMAGE_DIVISOR;
    let mut played_followup = false;
    if game.hero == Some(actor) {
        services.play_sound_effect(SoundEffect::NoiseLong);
        let message = if services.random_below(MESSAGE_ROLL_FACES) < MESSAGE_ROLL_LIMIT {
            "the stink makes you choke"
        } else {
            "you are surrounded by noxious fumes"
        };
        services.write_message_line(message);
        played_followup = true;
    } else if services.random_below(MESSAGE_ROLL_FACES) < MESSAGE_ROLL_LIMIT
        && hero_can_see_actor(game, services, actor)
    {
        let name = WorldGameServices::describe_actor(services, game, actor);
        services.write_message_line(&format!("the {name} is gasping and choking"));
        played_followup = true;
    }
    if played_followup {
        services.play_sound_effect(SoundEffect::PulsesThree);
    }
    subtract_actor_hit_points(game, actor, damage);
    if game.actors.get(actor).stats.hit_points < 0 {
        destroy_combat_actor(state, game, services, actor);
        return true;
    }
    false
}

/// One melee swing at the creature's quarry.  A creature carrying a
/// confusion effect staggers one random noncentral step instead.  Otherwise:
/// announce the swing when the hero can see it, strip the quarry's running
/// effect, resolve
/// the to-hit (resolve_actor_attack), on a hit announce and apply the
/// melee damage, and charge the swing's turn cost -- the attacker's pace
/// over its link tier, plus one -- to its stored moves.  Answers 1 when a
/// swing happened, 0 with no quarry, or the stagger step's own answer.
/// C: `fightall.c::process_target_interaction`.
// @c-function process_target_interaction
pub fn process_target_interaction(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    _dispatch_record: Option<Id<EffectRecord>>,
) -> bool {
    if game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EFFECT_CONFUSION)
        .is_some()
    {
        let direction = loop {
            if let Some(direction) = direction_from_roll(services.random_below(COMPASS_ROLL_FACES))
            {
                break direction;
            }
        };
        return services.object_attempt_step(game, actor, direction);
    }

    let Some(quarry) = game.actors.get(actor).quarry else {
        return false;
    };
    if hero_can_see_actor(game, services, actor) {
        let attacker_name = WorldGameServices::describe_actor(services, game, actor);
        let target = if game.hero == Some(quarry) {
            " you!".to_owned()
        } else {
            let quarry_name = WorldGameServices::describe_actor(services, game, quarry);
            format!(" the {quarry_name}")
        };
        services.write_message_line(&format!("the {attacker_name} takes a swing at{target}"));
    }

    if let Some(effect) = game
        .effects
        .find_by_kind(game.actors.get(quarry).effects, EFFECT_REMOVED_ON_HIT)
    {
        detach_single_actor_effect(state, game, quarry, effect);
    }

    if MenuGameServices::resolve_actor_attack(services, game, actor, quarry) {
        services.play_sound_effect(SoundEffect::CrashLayered);
        if hero_can_see_actor(game, services, actor) {
            let attacker_name = WorldGameServices::describe_actor(services, game, actor);
            let target = if game.hero == Some(quarry) {
                " you!".to_owned()
            } else {
                let quarry_name = WorldGameServices::describe_actor(services, game, quarry);
                format!(" the {quarry_name}")
            };
            services.write_message_line(&format!("the {attacker_name} hits{target}"));
        }
        MenuGameServices::melee_apply_hit_damage(services, game, actor, quarry);
    }

    let speed = MenuGameServices::attack_speed_tier(services, game, actor).max(1);
    const INTERACTION_MOVE_COST_BONUS: GameWord = 1;
    let cost = pace_after_effects(game, services, actor) / speed + INTERACTION_MOVE_COST_BONUS;
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(cost);
    true
}

/// If the target's enchantment is in the accepted window and resistance
/// fails, attach two copies of master effect 18 carrying the source force.
/// The second handles arrival and continues the record run, then an event
/// is queued for it. Answers one only when either record was already freed.
/// C: `fightall.c::apply_range_gated_effect`.
// @c-function apply_range_gated_effect
pub fn apply_range_gated_effect(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    item: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    const ENCHANTMENT_MINIMUM: GameInt = 30;
    const ENCHANTMENT_MAXIMUM: GameInt = 36;
    const SECONDARY_HANDLER: GameInt = 104;
    const EVENT_PERIOD: GameInt = 10;
    const EVENT_DELAY: GameInt = 1;
    const EVENT_CALLBACK: GameInt = 110;
    const RANGE_EFFECT_INDEX: GameWord = 18;
    if item_is_freed(game, item) || effect_is_freed(game, source) {
        return true;
    }
    let Some(enchantment) = game
        .effects
        .find_by_kind(game.items.get(item).effects, EFFECT_ENCHANTMENT)
    else {
        return false;
    };
    let magnitude = game.effects.get(enchantment).magnitude;
    if !(ENCHANTMENT_MINIMUM..=ENCHANTMENT_MAXIMUM).contains(&magnitude) {
        return false;
    }
    if !apply_visible_impact(state, game, services, item, source) {
        let source_magnitude = game.effects.get(source).magnitude;
        attach_item_effect(
            game,
            item,
            MASTER_VARIANT_MARK | RANGE_EFFECT_INDEX,
            0,
            source_magnitude,
            0,
            0,
        );
        let arrival = attach_item_effect(
            game,
            item,
            MASTER_VARIANT_MARK | RANGE_EFFECT_INDEX,
            0,
            source_magnitude,
            TAG_ARRIVAL,
            SECONDARY_HANDLER,
        );
        game.effects
            .get_mut(arrival)
            .flags
            .replace(RECORD_RUN_CONTINUES);
        schedule_record_event(
            game,
            EVENT_PERIOD,
            Some(item),
            arrival,
            EVENT_DELAY,
            EVENT_CALLBACK,
            0,
        );
    }
    false
}

/// Unless the item is already freed, attach master-variant effect 20 carrying
/// the source magnitude and queue its event. Answers one only for a freed
/// item.
/// C: `fightall.c::attach_scheduled_item_effect`.
// @c-function attach_scheduled_item_effect
pub fn attach_scheduled_item_effect(
    game: &mut GameState,
    item: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    const TRIGGER_EFFECT_INDEX: GameWord = 20;
    const EVENT_KIND: GameInt = 10;
    const EVENT_DELAY: GameInt = 1;
    const EVENT_HANDLER: GameInt = 44;
    if item_is_freed(game, item) {
        return true;
    }
    let attached = attach_item_effect(
        game,
        item,
        MASTER_VARIANT_MARK | TRIGGER_EFFECT_INDEX,
        0,
        game.effects.get(source).magnitude,
        0,
        0,
    );
    schedule_record_event(
        game,
        EVENT_KIND,
        Some(item),
        attached,
        EVENT_DELAY,
        EVENT_HANDLER,
        0,
    );
    false
}

/// Unless the creature is gone, attach master variant 20 with the
/// pre-action tag and guarded-effect handler, carrying the source record's
/// magnitude.
/// C: `fightall.c::apply_guarded_effect`.
// @c-function apply_guarded_effect
pub fn apply_guarded_effect(
    state: &mut FightState,
    game: &mut GameState,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const GUARDED_EFFECT_INDEX: GameWord = 20;
    if actor_is_gone(game, actor) {
        return true;
    }
    let magnitude = game.effects.get(source).magnitude;
    prepend_actor_effect(
        &mut state.item.command.pool,
        game,
        actor,
        EffectRecord {
            kind: MASTER_VARIANT_MARK | GUARDED_EFFECT_INDEX,
            magnitude,
            tag: TAG_PRE_ACTION_PHASE,
            handler: HANDLER_GUARDED_EFFECT,
            ..EffectRecord::default()
        },
    );
    false
}

/// Halve an effect on an item-family bearer; fallen under two, the run is
/// detached and freed.  Answers 1 when the effect is spent or either
/// record was already freed.
/// C: `fightall.c::decay_item_effect_magnitude`.
// @c-function decay_item_effect_magnitude
pub fn decay_item_effect_magnitude(
    state: &mut FightState,
    game: &mut GameState,
    item: Id<Item>,
    effect: Id<EffectRecord>,
) -> bool {
    const DECAY_DIVISOR: GameInt = 2;
    const MINIMUM_MAGNITUDE: GameInt = 2;
    if item_is_freed(game, item) || effect_is_freed(game, effect) {
        return true;
    }
    game.effects.get_mut(effect).magnitude /= DECAY_DIVISOR;
    if game.effects.get(effect).magnitude < MINIMUM_MAGNITUDE {
        detach_item_effect_run(&mut state.item.command.pool, game, item, effect);
        return true;
    }
    false
}

/// Halve an effect on a creature; fallen under five, it is removed from the
/// creature's chain and every holder record still pointing at it is
/// unlinked from the holders list at 0x406A1 (so nothing dangles at the
/// reclaimed effect).  Answers 1 when the effect is spent or gone.
/// C: `fightall.c::decay_creature_effect_magnitude`.
// @c-function decay_creature_effect_magnitude
pub fn decay_creature_effect_magnitude(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const DECAY_DIVISOR: GameInt = 2;
    const MINIMUM_MAGNITUDE: GameInt = 5;
    if actor_is_gone(game, actor) || effect_is_freed(game, effect) {
        return true;
    }
    game.effects.get_mut(effect).magnitude /= DECAY_DIVISOR;
    if game.effects.get(effect).magnitude < MINIMUM_MAGNITUDE {
        detach_single_actor_effect(state, game, actor, effect);
        while let Some(holder) = take_holder_of_record(game, effect) {
            crate::commands::CommandGameServices::recycle_event(services, game, holder);
        }
        return true;
    }
    false
}

fn field_position(game: &GameState, record: Id<EffectRecord>) -> Option<Position> {
    let position = game
        .effects
        .find_by_kind(Some(record), EFFECT_FIELD_POSITION)?;
    let packed = game.effects.get(position).magnitude as GameWord;
    Some(Position::new(
        (packed >> PACKED_ROW_SHIFT) as u8,
        packed as u8,
    ))
}

/// One decay tick for a positioned field record: on most rolls it loses a
/// third of its magnitude; fallen under five, it is unlinked from its
/// square, recycled, and the square's screen cell marked changed.  Answers
/// 1 when the record is gone (or was already freed / mispositioned).
/// C: `fightall.c::decay_position_record`.
// @c-function decay_position_record
pub fn decay_position_record(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    record: Id<EffectRecord>,
) -> bool {
    const DECAY_ROLL_FACES: GameInt = 20;
    const DECAY_ROLL_MINIMUM: GameInt = 3;
    const MAGNITUDE_DIVISOR: GameInt = 3;
    const MINIMUM_MAGNITUDE: GameInt = 5;
    if effect_is_freed(game, record) {
        return true;
    }
    if services.random_below(DECAY_ROLL_FACES) >= DECAY_ROLL_MINIMUM {
        let magnitude = game.effects.get(record).magnitude;
        game.effects.get_mut(record).magnitude = magnitude - magnitude / MAGNITUDE_DIVISOR;
        let Some(position) = field_position(game, record) else {
            services.write_message_line("rda");
            return true;
        };
        if game.effects.get(record).magnitude < MINIMUM_MAGNITUDE {
            unlink_cell_link(game, record, position);
            free_record_chain(
                &mut state.item.command.pool,
                &mut game.effects,
                Some(record),
            );
            game.map.cell_mut(position).screen.display_dirty = true;
            return true;
        }
    }
    false
}

/// One tick of a drifting field (gas cloud style): on most rolls it loses a
/// third of its magnitude plus one -- under two it is unlinked, recycled and
/// its square marked changed -- and it usually also drifts one step in a
/// random direction (numpad die, 5 = stay), refused off-map squares and
/// terrain kinds 3 and 8, repacking its position child when it moves.
/// Answers 1 when the record is gone.
/// C: `fightall.c::update_decaying_record`.
// @c-function update_decaying_record
pub fn update_decaying_record(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    record: Id<EffectRecord>,
) -> bool {
    const DECAY_ROLL_FACES: GameInt = 20;
    const DECAY_ROLL_MINIMUM: GameInt = 2;
    const MAGNITUDE_DIVISOR: GameInt = 3;
    const MINIMUM_MAGNITUDE: GameInt = 2;
    const DRIFT_ROLL_LIMIT: GameInt = 15;
    if effect_is_freed(game, record) {
        return true;
    }
    if services.random_below(DECAY_ROLL_FACES) < DECAY_ROLL_MINIMUM {
        return false;
    }
    let magnitude = game.effects.get(record).magnitude;
    game.effects.get_mut(record).magnitude = magnitude - magnitude / MAGNITUDE_DIVISOR - 1;
    let Some(position) = field_position(game, record) else {
        services.write_message_line("dcl");
        return true;
    };
    if game.effects.get(record).magnitude < MINIMUM_MAGNITUDE {
        unlink_cell_link(game, record, position);
        free_record_chain(
            &mut state.item.command.pool,
            &mut game.effects,
            Some(record),
        );
        game.map.cell_mut(position).screen.display_dirty = true;
        return true;
    }
    if services.random_below(DECAY_ROLL_FACES) < DRIFT_ROLL_LIMIT {
        let direction = loop {
            if let Some(direction) = direction_from_roll(services.random_below(COMPASS_ROLL_FACES))
            {
                break direction;
            }
        };
        let row = GameInt::from(position.row) + direction.row_step();
        let column = GameInt::from(position.column) + direction.column_step();
        if let (Ok(row), Ok(column)) = (u8::try_from(row), u8::try_from(column)) {
            let destination = Position::new(row, column);
            if WorldGameServices::position_in_bounds(services, game, destination) {
                let terrain = game.map.cell(destination).terrain;
                if terrain != TerrainKind::WALLED && terrain != TerrainKind::WALL {
                    unlink_cell_link(game, record, position);
                    game.map.cell_mut(position).screen.display_dirty = true;
                    add_node_chain_to_cell(game, destination, record);
                    game.map.cell_mut(destination).screen.display_dirty = true;
                    let Some(position_record) = game
                        .effects
                        .find_by_kind(Some(record), EFFECT_FIELD_POSITION)
                    else {
                        services.write_message_line("dcl2");
                        return true;
                    };
                    game.effects.get_mut(position_record).magnitude =
                        (GameInt::from(row) << PACKED_ROW_SHIFT) | GameInt::from(column);
                }
            }
        }
    }
    false
}

fn random_noncentral_direction(services: &mut impl FightGameServices) -> Direction {
    loop {
        if let Some(direction) = direction_from_roll(services.random_below(COMPASS_ROLL_FACES)) {
            return direction;
        }
    }
}

fn displacement_for_weight(force: GameInt, weight: u8) -> GameInt {
    const LIGHT_LIMIT: u8 = 20;
    const MEDIUM_LIMIT: u8 = 50;
    const HEAVY_LIMIT: u8 = 100;
    const VERY_HEAVY_LIMIT: u8 = 175;
    const MAXIMUM_WEIGHT: u8 = 250;
    const SCALE: GameInt = 20;
    const HEAVY_PENALTY: GameInt = 20;
    const VERY_HEAVY_PENALTY: GameInt = 40;
    const EXTREME_PENALTY: GameInt = 60;
    if weight < LIGHT_LIMIT {
        force.wrapping_mul(SCALE).wrapping_add(SCALE)
    } else if weight < MEDIUM_LIMIT {
        force.wrapping_mul(SCALE)
    } else if weight < HEAVY_LIMIT {
        force.wrapping_mul(SCALE).wrapping_sub(HEAVY_PENALTY)
    } else if weight < VERY_HEAVY_LIMIT {
        force.wrapping_mul(SCALE).wrapping_sub(VERY_HEAVY_PENALTY)
    } else if weight < MAXIMUM_WEIGHT {
        force.wrapping_mul(SCALE).wrapping_sub(EXTREME_PENALTY)
    } else {
        0
    }
}

/// Result of the recovered misnamed `offset_position` helper. Keeping signed
/// coordinates here preserves its original high-column clamping defect until
/// the result is deliberately packed into a destination record.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct OffsetPosition {
    /// Dungeon-map row.
    pub row: GameInt,
    /// Dungeon-map column.
    pub column: GameInt,
}

/// Return the dungeon position for offset.
/// C: `fightall.c::offset_position`.
// @c-function offset_position
pub fn offset_position(
    position: Position,
    distance: GameInt,
    direction: Option<Direction>,
) -> OffsetPosition {
    let (row_step, column_step) = direction
        .map(|value| (value.row_step(), value.column_step()))
        .unwrap_or((0, 0));
    let mut answer = OffsetPosition {
        row: row_step
            .wrapping_mul(distance)
            .wrapping_add(GameInt::from(position.row)),
        column: column_step
            .wrapping_mul(distance)
            .wrapping_add(GameInt::from(position.column)),
    };
    if answer.row > LAST_INTERIOR_ROW {
        answer.row = LAST_INTERIOR_ROW;
    }
    if answer.row <= 0 {
        answer.row = FIRST_INTERIOR_COORDINATE;
    }
    if answer.column > LAST_INTERIOR_COLUMN {
        // Recovered defect: the C routine writes the row, not the column.
        answer.row = LAST_INTERIOR_COLUMN;
    }
    if answer.row <= 0 {
        // Recovered defect: the second low-side guard rechecks the row.
        answer.row = FIRST_INTERIOR_COORDINATE;
    }
    answer
}

fn append_flight_target(
    state: &mut FightState,
    game: &mut GameState,
    flight: Id<EffectRecord>,
    target: OffsetPosition,
) -> Id<EffectRecord> {
    let packed = (target.row << PACKED_ROW_SHIFT) | (target.column & LOW_BYTE_MASK as GameInt);
    insert_effect_after(
        &mut state.item.command.pool,
        game,
        flight,
        EffectRecord {
            kind: EFFECT_FLIGHT_TARGET,
            magnitude: packed,
            ..EffectRecord::default()
        },
    )
}

/// A blast ("KA-BLAM!!") strikes a creature: the force, less the victim's
/// grip resistance (count_effect_amount in this unit; tripled for
/// anything that is not the hero, capped at 90%), comes off the hit points
/// -- big hits spurt blood from a random orifice.  A survivor may then be
/// thrown in a random direction (numpad die, 5 = stay): the distance falls
/// off in bands of the shield byte, and travel runs as an item-flight
/// effect with a destination child.  A thrown hero has any
/// spellcast dropped back to hunting mode and hears how far he went.  Answers 1
/// when the victim was already gone or dies.
/// C: `fightall.c::apply_actor_impact`.
// @c-function apply_actor_impact
pub fn apply_actor_impact(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const FORCE_DIVISOR: GameInt = 7;
    const MAP_DISTANCE_DIVISOR: GameInt = 10;
    const BLOOD_ROLL_FACES: GameInt = 50;
    const BLOOD_ROLL_LIMIT: GameInt = 26;
    const BLOOD_MINIMUM_DAMAGE: GameInt = 13;
    const ORIFICES: [&str; 5] = ["ears", "eyes", "nose", "mouth", "orifices"];
    if actor_is_gone(game, actor) || effect_is_freed(game, source) {
        return true;
    }
    let source_magnitude = game.effects.get(source).magnitude;
    let damage = resistance_adjusted_damage(game, actor, EFFECT_GRIP_RESISTANCE, source_magnitude);
    subtract_actor_hit_points(game, actor, damage);

    let mut blood_message = String::from("blood spurts from ");
    if game.hero == Some(actor) {
        services.play_sound_effect(SoundEffect::CrackleDescending);
        services.write_message_line("KA-BLAM!!");
        blood_message.push_str("your ");
    } else {
        let name = WorldGameServices::describe_actor(services, game, actor);
        blood_message.push_str("the ");
        blood_message.push_str(&name);
        blood_message.push_str("'s ");
    }
    if services.random_below(BLOOD_ROLL_FACES) < BLOOD_ROLL_LIMIT && damage >= BLOOD_MINIMUM_DAMAGE
    {
        let index = (services.random_below(ORIFICES.len() as GameInt) - 1) as usize;
        blood_message.push_str(ORIFICES[index]);
        let visible = hero_can_see_actor(game, services, actor);
        services.write_message_line(if visible {
            &blood_message
        } else {
            "you are splashed with blood and gore!"
        });
    }
    if game.actors.get(actor).stats.hit_points < 0 {
        destroy_combat_actor(state, game, services, actor);
        return true;
    }

    let displacement = displacement_for_weight(
        source_magnitude / FORCE_DIVISOR,
        game.actors.get(actor).shield,
    );
    if displacement <= 0 {
        return false;
    }
    let flight = prepend_actor_effect(
        &mut state.item.command.pool,
        game,
        actor,
        EffectRecord {
            kind: EFFECT_ITEM_FLIGHT,
            magnitude: displacement,
            flags: EffectFlags(RECORD_RUN_CONTINUES),
            ..EffectRecord::default()
        },
    );
    let direction = random_noncentral_direction(services);
    let start = game.actors.get(actor).position;
    let target = offset_position(start, displacement / MAP_DISTANCE_DIVISOR, Some(direction));
    append_flight_target(state, game, flight, target);
    let original = game.actors.get(actor).position;
    move_actor_along_line(&mut state.item, game, services, actor, flight);
    if game.hero == Some(actor) {
        if game
            .actors
            .get(actor)
            .state_flags
            .contains(ActorStateFlags::CASTING)
        {
            set_record_state(game, actor, ActorStateFlags::HUNTING);
        }
        let current = game.actors.get(actor).position;
        services.write_message_line(
            if current.row != original.row && current.column != original.column {
                "you are thrown across the room!"
            } else {
                "you are slammed against the ceiling!"
            },
        );
    }
    false
}

/// A blast reaches a lying item: its quality takes the force as durability
/// damage (remove_actor_record -- record destruction in this unit -- would
/// finish it, though the unsigned int byte keeps that guard from firing), then
/// the item is flung away from the blast origin with momentum force*10/grade
/// as a flight effect with a destination child, and
/// projectile_fly_to_target runs the flight.  Answers 1 when nothing flew.
/// C: `fightall.c::process_collision_effect`.
// @c-function process_collision_effect
pub fn process_collision_effect(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    item: Id<Item>,
    source: Id<EffectRecord>,
) -> bool {
    const DEFAULT_GRADE: GameInt = 10;
    const MOMENTUM_SCALE: GameInt = 10;
    if item_is_freed(game, item) || effect_is_freed(game, source) {
        return true;
    }
    let damage = game.effects.get(source).magnitude;
    game.items.get_mut(item).quality = game.items.get(item).quality.wrapping_sub(damage as u8);
    // The C quality field is unsigned, so its negative guard never fires.
    let grade = GameInt::from(game.items.get(item).grade);
    let divisor = if grade <= 0 { DEFAULT_GRADE } else { grade };
    let scaled_amount = damage.wrapping_mul(MOMENTUM_SCALE) / divisor;
    let flight = attach_item_effect(
        game,
        item,
        EFFECT_ITEM_FLIGHT,
        0,
        scaled_amount.max(1),
        0,
        0,
    );
    game.effects
        .get_mut(flight)
        .flags
        .insert(RECORD_RUN_CONTINUES);
    let start = game.items.get(item).position();
    let origin = game.type_catalog.positioned_effect_origin;
    let direction = direction_from_delta(
        GameInt::from(start.row) - GameInt::from(origin.row),
        GameInt::from(start.column) - GameInt::from(origin.column),
    );
    let target = offset_position(start, scaled_amount / MOMENTUM_SCALE, direction);
    append_flight_target(state, game, flight, target);
    let original = game.items.get(item).position();
    detach_object_chain(game, services, item);
    game.items.get_mut(item).row = original.row;
    game.items.get_mut(item).column = original.column;
    projectile_fly_to_target(&mut state.item, game, services, item, flight);
    false
}

/// One tick while stunned: a roll over the third base stat (adjusted by
/// tag-0x461 effects through total_actor_effect) retargets the victim
/// (place_current_linked_target); a bearer of the revival effect then has
/// a chance to revive -- announced to whoever can see it -- removing this
/// effect.  Any spellcast drops back to mode 1, a stunned hero has the
/// view edges refreshed, and the tick's pace lands in the stored moves.
/// Always answers 1: the turn is spent.
/// C: `fightall.c::update_actor_revival`.
// @c-function update_actor_revival
pub fn update_actor_revival(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    const STUN_RECOVERY_STAT: usize = 2;
    const REVIVAL_ROLL_FACES: GameInt = 10;
    const REVIVAL_ROLL_LIMIT: GameInt = 6;
    if game.hero == Some(actor) {
        services.write_message_line("you are still stunned!");
    }
    let constitution = total_actor_effect(
        game,
        services,
        actor,
        TAG_CONSTITUTION,
        GameInt::from(game.actors.get(actor).stats.base_stats[STUN_RECOVERY_STAT]),
    );
    if services.random_below(PERCENT_ROLL_FACES) > constitution {
        services.place_current_linked_target(game, actor);
    }
    if game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EFFECT_REVIVAL)
        .is_some()
        && services.random_below(REVIVAL_ROLL_FACES) < REVIVAL_ROLL_LIMIT
    {
        if game.hero == Some(actor) {
            services.write_message_line("you revive!");
        } else if hero_can_see_actor(game, services, actor) {
            services.write_message_line("it revives!");
        }
        detach_single_actor_effect(state, game, actor, effect);
    }
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::CASTING)
    {
        set_record_state(game, actor, ActorStateFlags::HUNTING);
    }
    if game.hero == Some(actor) {
        crate::typeall::refresh_actor_view_edges(game, services, actor);
    }
    let pace = pace_after_effects(game, services, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(pace);
    true
}

fn prepend_record_chain(
    game: &mut GameState,
    old_head: Option<Id<EffectRecord>>,
    chain: Id<EffectRecord>,
) -> Id<EffectRecord> {
    let mut tail = chain;
    while let Some(next) = game.effects.get(tail).next {
        tail = next;
    }
    game.effects.get_mut(tail).next = old_head;
    if let Some(old_head) = old_head {
        game.effects.get_mut(old_head).previous = Some(tail);
    }
    chain
}

/// Splice a chain in front of an actor's effect list: walk to the
/// chain's tail, hang the old list behind it, and let the chain head the
/// list.
/// C: `fightall.c::prepend_effect_chain`.
// @c-function prepend_effect_chain
pub fn prepend_effect_chain(
    game: &mut GameState,
    actor: Id<Actor>,
    chain: Id<EffectRecord>,
) -> bool {
    let head = prepend_record_chain(game, game.actors.get(actor).effects, chain);
    game.actors.get_mut(actor).effects = Some(head);
    false
}

/// The same splice against an item's contents/effect list.
/// C: `fightall.c::prepend_contents_chain`.
// @c-function prepend_contents_chain
pub fn prepend_contents_chain(
    game: &mut GameState,
    item: Id<Item>,
    chain: Id<EffectRecord>,
) -> bool {
    let head = prepend_record_chain(game, game.items.get(item).effects, chain);
    game.items.get_mut(item).effects = Some(head);
    false
}

/// Raise a field_record on an in-bounds square whose terrain is not kind 3 or 8:
/// the field_record record takes its kind and strength from the master-variant
/// entry, its magnitude from the trigger, and -- when the entry has an
/// on-creature handler -- tag 0x3f1 pointing at it.  Behind it hang a
/// kind-0x47 position child (row<<8|column packed), a kind-0x46 child
/// tagged 0x413, and a kind-0x45c sight-stopper of the same magnitude.
/// The square's record chain takes the lot, the screen cell is marked
/// changed, and an upkeep event is queued.
/// C: `fightall.c::generate_map_field`.
// @c-function generate_map_field
pub fn generate_map_field(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    const GUARD_MAGNITUDE: GameInt = 35;
    const EVENT_PERIOD: GameInt = 20;
    const EVENT_ARGUMENT: GameInt = 20;
    const EVENT_CALLBACK: GameInt = 152;
    if !WorldGameServices::position_in_bounds(services, game, position) {
        return false;
    }
    let terrain = game.map.cell(position).terrain;
    if terrain == TerrainKind::WALLED || terrain == TerrainKind::WALL {
        return false;
    }
    let source_record = game.effects.get(source).clone();
    let definition_index = usize::from(source_record.kind & MASTER_VARIANT_INDEX_MASK);
    let definition = game.type_catalog.actions[definition_index].clone();
    let field = make_record(
        state,
        game,
        definition.effect_kind as GameWord,
        definition.strength as GameInt,
        source_record.magnitude,
        if definition.on_creature_handler == 0 {
            0
        } else {
            TAG_ARRIVAL
        },
        definition.on_creature_handler,
    );
    game.effects
        .get_mut(field)
        .flags
        .insert(RECORD_RUN_CONTINUES);
    let packed_position =
        (GameInt::from(position.row) << PACKED_ROW_SHIFT) | GameInt::from(position.column);
    let position_record = insert_effect_after(
        &mut state.item.command.pool,
        game,
        field,
        EffectRecord {
            kind: EFFECT_FIELD_POSITION,
            magnitude: packed_position,
            flags: EffectFlags(RECORD_RUN_CONTINUES),
            ..EffectRecord::default()
        },
    );
    let upkeep = insert_effect_after(
        &mut state.item.command.pool,
        game,
        position_record,
        EffectRecord {
            kind: EFFECT_GENERATED_FIELD_UPKEEP,
            magnitude: GUARD_MAGNITUDE,
            tag: TAG_FIELD_UPKEEP,
            flags: EffectFlags(RECORD_RUN_CONTINUES),
            ..EffectRecord::default()
        },
    );
    insert_effect_after(
        &mut state.item.command.pool,
        game,
        upkeep,
        EffectRecord {
            kind: EFFECT_BLOCKS_CELL,
            magnitude: source_record.magnitude,
            ..EffectRecord::default()
        },
    );
    add_node_chain_to_cell(game, position, field);
    game.map.cell_mut(position).screen.display_dirty = true;
    schedule_record_event(
        game,
        EVENT_PERIOD,
        None,
        field,
        EVENT_ARGUMENT,
        EVENT_CALLBACK,
        0,
    );
    false
}

/// Raise a kind-0x429 field_record (tag 0x45e, handler 0x11) on an in-bounds
/// square whose terrain is not kind 3 or 8, with a kind-0x47 position
/// child (row<<8|column packed) and a kind-0x48 child tagged 0x413.  When
/// the master-variant entry names a field_record kind, an extra record of that
/// kind (tag 0x3f1 to its on-creature handler) hangs off the field_record and
/// the field_record's flags gain bit 2.  The square's record chain takes the
/// lot, the screen cell is marked changed, and an upkeep event is queued.
/// C: `fightall.c::create_definition_field`.
// @c-function create_definition_field
pub fn create_definition_field(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    source: Id<EffectRecord>,
    position: Position,
) -> bool {
    const FIELD_HAS_AUXILIARY: GameWord = 2;
    const FIELD_UPKEEP_MAGNITUDE: GameInt = 167;
    const FIELD_EVENT_DELAY: GameInt = 100;
    const FIELD_EVENT_INTERVAL: GameInt = 500;
    if !WorldGameServices::position_in_bounds(services, game, position) {
        return false;
    }
    let terrain = game.map.cell(position).terrain;
    if terrain == TerrainKind::WALLED || terrain == TerrainKind::WALL {
        return false;
    }
    let source_record = game.effects.get(source).clone();
    let definition_index = usize::from(source_record.kind & MASTER_VARIANT_INDEX_MASK);
    let definition = game.type_catalog.actions[definition_index].clone();
    let field = make_record(
        state,
        game,
        EFFECT_MAP_FIELD,
        state.map_field_base_strength,
        source_record.magnitude,
        TAG_MAP_FIELD,
        HANDLER_MAP_FIELD,
    );
    game.effects
        .get_mut(field)
        .flags
        .insert(RECORD_RUN_CONTINUES);
    let packed_position =
        (GameInt::from(position.row) << PACKED_ROW_SHIFT) | GameInt::from(position.column);
    let position_record = insert_effect_after(
        &mut state.item.command.pool,
        game,
        field,
        EffectRecord {
            kind: EFFECT_FIELD_POSITION,
            magnitude: packed_position,
            flags: EffectFlags(RECORD_RUN_CONTINUES),
            ..EffectRecord::default()
        },
    );
    insert_effect_after(
        &mut state.item.command.pool,
        game,
        position_record,
        EffectRecord {
            kind: EFFECT_FIELD_UPKEEP,
            magnitude: FIELD_UPKEEP_MAGNITUDE,
            tag: TAG_FIELD_UPKEEP,
            ..EffectRecord::default()
        },
    );
    if definition.effect_kind != 0 {
        insert_effect_after(
            &mut state.item.command.pool,
            game,
            field,
            EffectRecord {
                kind: definition.effect_kind as GameWord,
                strength: definition.strength as GameInt,
                magnitude: source_record.magnitude,
                tag: TAG_FIELD_CREATURE_EFFECT,
                handler: definition.on_creature_handler,
                flags: EffectFlags(RECORD_RUN_CONTINUES),
                ..EffectRecord::default()
            },
        );
        game.effects
            .get_mut(field)
            .flags
            .insert(FIELD_HAS_AUXILIARY);
    }
    add_node_chain_to_cell(game, position, field);
    game.map.cell_mut(position).screen.display_dirty = true;
    schedule_record_event(
        game,
        FIELD_EVENT_DELAY,
        None,
        field,
        FIELD_EVENT_INTERVAL,
        HANDLER_FIELD_UPKEEP,
        0,
    );
    false
}

/// How far something moves in a turn (lockstep-verified as pace_after_effects,
/// MAJIK+0x2DF97): the kind's pace trait adjusted by every kind-0x418 pace
/// effect, never below 1 -- or below 2 for the hero, who is never slowed to
/// a crawl the way anything else can be.
/// C: `fightall.c::pace_after_effects`.
// @c-function pace_after_effects
pub fn pace_after_effects(
    game: &GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
) -> GameWord {
    let pace = total_actor_effect(
        game,
        services,
        actor,
        TAG_PACE,
        GameInt::from(game.actors.get(actor).stats.pace),
    );
    if game.hero == Some(actor) && pace < 2 {
        2
    } else if pace <= 0 {
        1
    } else {
        pace as GameWord
    }
}

fn apply_tagged_effect_chain(
    game: &GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    mut effect: Option<Id<EffectRecord>>,
    selected_tag: GameWord,
    mut total: GameInt,
) -> GameInt {
    while let Some(current) = effect {
        let record = game.effects.get(current).clone();
        if record.tag == selected_tag {
            total = if record.handler != 0 {
                services.dispatch_total_effect_handler(game, actor, current, total)
            } else {
                total.wrapping_add(record.magnitude)
            };
        }
        effect = record.next;
    }
    total
}

/// Total the effects of one tag on top of a starting value, over the
/// creature's own chain and its sixteen equipment slots (lockstep-verified
/// as total_effects, MAJIK+0x2DFF6).  An effect with a handler REPLACES the
/// running total with the handler's answer; one without adds its magnitude.
/// Armour effects (tag 0x40a) skip the two hand slots; a two-handed weapon
/// (same record in slots 0 and 1) is counted once for to-hit/damage (tags
/// 0x408/0x409).  Every answer but pace (0x418) and damage is floored at 3.
/// C: `fightall.c::total_actor_effect`.
// @c-function total_actor_effect
pub fn total_actor_effect(
    game: &GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    selected_tag: GameWord,
    base_value: GameInt,
) -> GameInt {
    const RIGHT_HAND_SLOT: usize = 0;
    const LEFT_HAND_SLOT: usize = 1;
    const FIRST_NON_HAND_SLOT: usize = 2;
    const MINIMUM_EFFECT_TOTAL: GameInt = 3;
    let mut total = apply_tagged_effect_chain(
        game,
        services,
        actor,
        game.actors.get(actor).effects,
        selected_tag,
        base_value,
    );
    let equipment = game.actors.get(actor).equipment.clone();
    let duplicate_first_slot = equipment.as_ref().is_some_and(|equipment| {
        equipment.items[RIGHT_HAND_SLOT].is_some()
            && equipment.items[RIGHT_HAND_SLOT] == equipment.items[LEFT_HAND_SLOT]
            && (selected_tag == TAG_DAMAGE_BONUS || selected_tag == TAG_TO_HIT_BONUS)
    });
    if let Some(equipment) = equipment {
        for (slot_index, first) in equipment.items.into_iter().enumerate() {
            if (selected_tag == TAG_ARMOUR_OR_POWER && slot_index < FIRST_NON_HAND_SLOT)
                || (duplicate_first_slot && slot_index == LEFT_HAND_SLOT)
            {
                continue;
            }
            let mut item = first;
            while let Some(current) = item {
                total = apply_tagged_effect_chain(
                    game,
                    services,
                    actor,
                    game.items.get(current).effects,
                    selected_tag,
                    total,
                );
                item = game.items.get(current).next;
            }
        }
    }
    if total < MINIMUM_EFFECT_TOTAL && selected_tag != TAG_PACE && selected_tag != TAG_DAMAGE_BONUS
    {
        MINIMUM_EFFECT_TOTAL
    } else {
        total
    }
}

/// Fling an item at a square (the move-object command's effect): momentum
/// is the actor's tag-0x406 total on its first base stat, /6*100, divided
/// by the item's grade when that tops ten.  Too weak, and the item merely
/// drops where it lies.  A failed tag-0x41e aim roll scatters the landing
/// square by up to two each way, clamped inside the 98x48 playfield.  The
/// flight runs as a kind-0x0b effect with a kind-0x3f destination child.
/// C: `fightall.c::start_item_flight`.
// @c-function start_item_flight
pub fn start_item_flight(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    item: Id<Item>,
    mut target: Position,
) -> bool {
    const STRENGTH_STAT: usize = 0;
    const AGILITY_STAT: usize = 1;
    const STRENGTH_DIVISOR: GameInt = 6;
    const MOMENTUM_SCALE: GameInt = 100;
    const DEFAULT_GRADE: GameInt = 10;
    const HEAVY_GRADE_THRESHOLD: GameInt = 10;
    const AIM_ROLL_FACES: GameInt = 100;
    const DEXTERITY_MULTIPLIER: GameInt = 3;
    const AIM_BASE: GameInt = 4;
    const SCATTER_RADIUS: GameInt = 2;
    const SCATTER_ROLL_FACES: GameInt = 3;

    let strength = total_actor_effect(
        game,
        services,
        actor,
        TAG_STRENGTH,
        GameInt::from(game.actors.get(actor).stats.base_stats[STRENGTH_STAT]),
    );
    let mut momentum = strength / STRENGTH_DIVISOR * MOMENTUM_SCALE;
    let mut grade = GameInt::from(game.items.get(item).grade);
    if grade == 0 {
        grade = DEFAULT_GRADE;
    }
    if grade > HEAVY_GRADE_THRESHOLD {
        momentum /= grade;
    }
    if momentum <= 0 {
        place_on_map(
            game,
            services,
            Some(game.items.get(item).position()),
            Some(item),
        );
        return false;
    }

    let dexterity = total_actor_effect(
        game,
        services,
        actor,
        TAG_DEXTERITY,
        GameInt::from(game.actors.get(actor).stats.base_stats[AGILITY_STAT]),
    );
    if services.random_below(AIM_ROLL_FACES)
        > dexterity.wrapping_mul(DEXTERITY_MULTIPLIER) + AIM_BASE
    {
        let row =
            GameInt::from(target.row) + SCATTER_RADIUS - services.random_below(SCATTER_ROLL_FACES);
        let column = GameInt::from(target.column) + SCATTER_RADIUS
            - services.random_below(SCATTER_ROLL_FACES);
        target = Position::new(
            row.clamp(FIRST_INTERIOR_COORDINATE, LAST_INTERIOR_ROW) as u8,
            column.clamp(FIRST_INTERIOR_COORDINATE, LAST_INTERIOR_COLUMN) as u8,
        );
    }
    let flight = attach_item_effect(game, item, EFFECT_ITEM_FLIGHT, 0, momentum, 0, 0);
    game.effects
        .get_mut(flight)
        .flags
        .insert(RECORD_RUN_CONTINUES);
    append_flight_target(
        state,
        game,
        flight,
        OffsetPosition {
            row: GameInt::from(target.row),
            column: GameInt::from(target.column),
        },
    );
    projectile_fly_to_target(&mut state.item, game, services, item, flight);
    false
}

/// Something in flight slams into an obstacle: the obstacle's kind-0x405
/// action list runs, and the flier loses shield*momentum/1000 hit points
/// (the shield byte reading as heft, the momentum from its flight
/// flight effect).  Death destroys it; the hero's hits line is redrawn.
/// C: `fightall.c::apply_position_damage`.
// @c-function apply_position_damage
pub fn apply_position_damage(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    obstacle: Id<Item>,
) -> bool {
    const IMPACT_DIVISOR: i32 = 1_000;
    services.play_sound_effect(SoundEffect::CrackleShort);
    CellGameServices::run_item_tag(services, game, obstacle, TAG_TOUCH_PRIMARY);
    if let Some(flight) = game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EFFECT_ITEM_FLIGHT)
    {
        let damage = i32::from(game.actors.get(actor).shield)
            * i32::from(game.effects.get(flight).magnitude)
            / IMPACT_DIVISOR;
        subtract_actor_hit_points(game, actor, damage as GameInt);
    }
    if game.actors.get(actor).stats.hit_points < 0 {
        destroy_combat_actor(state, game, services, actor);
    }
    if game.hero == Some(actor) {
        services.draw_hit_points(game, actor);
    }
    false
}

/// One creature in flight strikes another: both run their collision action
/// lists (kinds 0x405 and 0x402), an interrupted spellcast drops back to
/// mode 1, and -- when the link gate below allows and the flier still has
/// its flight effect -- each may lose hit points rolled from the
/// other's shield byte (heavier things hit harder).  The hero's hits line
/// is redrawn afterwards.
/// C: `fightall.c::resolve_actor_collision`.
// @c-function resolve_actor_collision
pub fn resolve_actor_collision(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    flying: Id<Actor>,
    struck: Id<Actor>,
) -> bool {
    const COLLISION_ROLL_FACES: GameInt = 50;
    const STRUCK_DAMAGE_ROLL_LIMIT: GameInt = 35;
    const FLYING_DAMAGE_ROLL_LIMIT: GameInt = 19;
    const SHIELD_WEIGHT_DIVISOR: u8 = 50;
    const STRUCK_DAMAGE_SCALE_SHIFT: u32 = 3;
    const FLYING_DAMAGE_SCALE_SHIFT: u32 = 2;
    services.play_sound_effect(SoundEffect::CrackleShort);
    CellGameServices::run_actor_tag(services, game, struck, TAG_TOUCH_PRIMARY);
    CellGameServices::run_actor_tag(services, game, flying, TAG_ITEM_IMPACT);
    if game.hero == Some(struck) {
        services.write_message_line("a monster flys into you");
        if game
            .actors
            .get(struck)
            .state_flags
            .contains(ActorStateFlags::CASTING)
        {
            set_record_state(game, struck, ActorStateFlags::HUNTING);
            services.write_message_line("the spellcast is interrupted");
        }
    }
    if game.hero == Some(flying) {
        services.write_message_line("you fly into a monster");
    }

    let flying_leader = game.actors.get(flying).leader;
    let struck_leader = game.actors.get(struck).leader;
    let collision_gate = (flying_leader.is_none() || struck_leader.is_none())
        && (flying_leader.is_some()
            || struck_leader.is_some()
            || game.hero == Some(struck)
            || game.hero == Some(flying))
        && (flying_leader.is_none() || game.hero != Some(struck));
    if collision_gate {
        let flying_has_momentum = game
            .effects
            .find_by_kind(game.actors.get(flying).effects, EFFECT_ITEM_FLIGHT)
            .is_some();
        if flying_has_momentum {
            if services.random_below(COLLISION_ROLL_FACES) < STRUCK_DAMAGE_ROLL_LIMIT {
                let upper = GameInt::from(game.actors.get(flying).shield / SHIELD_WEIGHT_DIVISOR)
                    << STRUCK_DAMAGE_SCALE_SHIFT;
                let damage = services.random_below(upper);
                subtract_actor_hit_points(game, struck, damage);
                if game.actors.get(struck).stats.hit_points < 0 {
                    destroy_combat_actor(state, game, services, struck);
                }
            }
            if services.random_below(COLLISION_ROLL_FACES) < FLYING_DAMAGE_ROLL_LIMIT {
                let upper = GameInt::from(game.actors.get(struck).shield / SHIELD_WEIGHT_DIVISOR)
                    << FLYING_DAMAGE_SCALE_SHIFT;
                let damage = services.random_below(upper);
                subtract_actor_hit_points(game, flying, damage);
                if game.actors.get(flying).stats.hit_points < 0 {
                    destroy_combat_actor(state, game, services, flying);
                }
            }
        }
        if game.hero == Some(struck) {
            services.draw_hit_points(game, struck);
        }
        if game.hero == Some(flying) {
            services.draw_hit_points(game, flying);
        }
    }
    false
}

/// True when the full three-by-three neighbourhood is walled terrain.
/// C: `fightall.c::map_neighborhood_is_walled`.
// @c-function map_neighborhood_is_walled
pub fn map_neighborhood_is_walled(game: &GameState, position: Position) -> bool {
    const NEIGHBOR_OFFSET_MINIMUM: GameInt = -1;
    const NEIGHBOR_OFFSET_END: GameInt = 2;
    for row_offset in NEIGHBOR_OFFSET_MINIMUM..NEIGHBOR_OFFSET_END {
        for column_offset in NEIGHBOR_OFFSET_MINIMUM..NEIGHBOR_OFFSET_END {
            let row = (GameInt::from(position.row) + row_offset) as u8;
            let column = (GameInt::from(position.column) + column_offset) as u8;
            if game.map.cell(Position::new(row, column)).terrain != TerrainKind::WALLED {
                return false;
            }
        }
    }
    true
}

/// Rebuild a blanked screen cell: when the square's screen glyph is a
/// space, restore it -- a wall glyph drawn in the inner colour is
/// kept, anything else takes its terrain kind's glyph from the glyph-entry
/// table.  Kind-3 squares still showing a wall stay blank while their
/// whole neighbourhood is kind 3 (map_neighborhood_is_walled resolves to
/// map_neighborhood_is_walled in this unit).  On-view squares are redrawn
/// in place; off-view ones only marked changed.
/// C: `fightall.c::refresh_empty_mapchar`.
// @c-function refresh_empty_mapchar
pub fn refresh_empty_mapchar(
    game: &mut GameState,
    services: &mut impl FightGameServices,
    position: Position,
) -> bool {
    if game.map.cell(position).screen.glyph != b' ' {
        return false;
    }
    let terrain = game.map.cell(position).terrain;
    let glyph = CellGameServices::map_cell_glyph(services, game, position);
    if (terrain != TerrainKind::WALLED && glyph.character != WALL_GLYPH)
        || !map_neighborhood_is_walled(game, position)
    {
        let character =
            if glyph.character == WALL_GLYPH && glyph.colour == services.deep_border_colour() {
                glyph.character
            } else {
                game.item_catalog.terrain_or_fixture(terrain).glyph
            };
        game.map.cell_mut(position).screen.glyph = character;
        if CellGameServices::position_is_in_view(services, game, position) {
            CellGameServices::draw_map_cell(
                services,
                game,
                position,
                RenderedGlyph {
                    character,
                    colour: 0,
                },
            );
        } else {
            game.map.cell_mut(position).screen.display_dirty = true;
        }
    }
    false
}

/// Draw the creature standing on a square: look its record up through the
/// grid entry's creature slot; when its glyph (+0x2e) differs from the
/// screen cell, rewrite the cell -- drawn in place when on view, otherwise
/// only marked changed.
/// C: `fightall.c::update_map_display_cell`.
// @c-function update_map_display_cell
pub fn update_map_display_cell(
    game: &mut GameState,
    services: &mut impl FightGameServices,
    position: Position,
) -> bool {
    let Some(actor) = game.map.cell(position).actor else {
        return false;
    };
    let glyph = game.actors.get(actor).glyph;
    if game.map.cell(position).screen.glyph != glyph {
        game.map.cell_mut(position).screen.glyph = glyph;
        if CellGameServices::position_is_in_view(services, game, position) {
            CellGameServices::draw_map_cell(
                services,
                game,
                position,
                RenderedGlyph {
                    character: glyph,
                    colour: 0,
                },
            );
        } else {
            game.map.cell_mut(position).screen.display_dirty = true;
        }
    }
    false
}

fn item_is_drawable_on_map(game: &GameState, item: Id<Item>) -> bool {
    let record = game.items.get(item);
    !game
        .item_catalog
        .kind(record.item_class, record.kind)
        .capabilities
        .contains(ItemKindCapabilities::UNDRAWN_MAP_FEATURE)
}

/// Pick the square's topmost drawable lying record and draw its glyph.
/// Skipped: records in a pile (flags & 0x10), records carrying a kind-0x56
/// child, and the four undrawn glyph entries.  A record concealed by a
/// kind-0x55 child (catalog: the concealment kind) needs a reveal roll
/// against five times the perceiver's level; revealed, the concealment is
/// detached and freed.  The chosen glyph lands in the screen cell, blinks
/// in place when on view, and the cell is marked changed.
/// C: `fightall.c::refresh_object_cell`.
// @c-function refresh_object_cell
pub fn refresh_object_cell(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    perception_level: GameInt,
    position: Position,
) -> bool {
    const REVEAL_LEVEL_MULTIPLIER: GameInt = 5;
    let mut object = game.map.cell(position).floor_items;
    while let Some(current) = object {
        let snapshot = game.items.get(current).clone();
        if !snapshot.flags.contains(ItemFlags::IN_PILE)
            && game
                .effects
                .find_by_kind(snapshot.effects, EFFECT_HAZARD)
                .is_none()
        {
            if !item_is_drawable_on_map(game, current) {
                return false;
            }
            if let Some(concealment) = game
                .effects
                .find_by_kind(snapshot.effects, EFFECT_CONCEALED_ITEM)
            {
                if services.random_below(PERCENT_ROLL_FACES)
                    >= perception_level.wrapping_mul(REVEAL_LEVEL_MULTIPLIER)
                {
                    return false;
                }
                detach_item_effect_run(&mut state.item.command.pool, game, current, concealment);
            }
            let glyph = game
                .item_catalog
                .kind(snapshot.item_class, snapshot.kind)
                .glyph;
            let screen = &mut game.map.cell_mut(position).screen;
            screen.glyph = glyph;
            screen.display_dirty = true;
            if CellGameServices::position_is_in_view(services, game, position) {
                services.blink_map_item(game, position, glyph, false);
            }
            return false;
        }

        let mut tail = current;
        while game.items.get(tail).flags.contains(ItemFlags::CHAINED) {
            let Some(next) = game.items.get(tail).next else {
                return false;
            };
            tail = next;
        }
        object = game.items.get(tail).next;
    }
    false
}

/// Draw the first lying record on the square that carries an effect whose
/// kind word has the top bit set (a master-variant effect), skipping the
/// four undrawn glyph entries.  Its kind glyph lands in the screen cell,
/// blinks in place when on view (drawn in the ring colour), and the cell
/// is marked changed.
/// C: `fightall.c::refresh_object_glyph`.
// @c-function refresh_object_glyph
pub fn refresh_object_glyph(
    game: &mut GameState,
    services: &mut impl FightGameServices,
    position: Position,
) -> bool {
    let mut object = game.map.cell(position).floor_items;
    while let Some(current) = object {
        let snapshot = game.items.get(current).clone();
        if item_is_drawable_on_map(game, current) {
            let mut effect = snapshot.effects;
            while let Some(record) = effect {
                let effect_snapshot = game.effects.get(record).clone();
                if effect_snapshot.kind & MASTER_VARIANT_MARK != 0 {
                    let glyph = game
                        .item_catalog
                        .kind(snapshot.item_class, snapshot.kind)
                        .glyph;
                    let screen = &mut game.map.cell_mut(position).screen;
                    screen.glyph = glyph;
                    screen.display_dirty = true;
                    if CellGameServices::position_is_in_view(services, game, position) {
                        services.blink_map_item(game, position, glyph, true);
                    }
                    return false;
                }
                effect = effect_snapshot.next;
            }
        }
        object = snapshot.next;
    }
    false
}

/// An unseen grip seizes the victim: its force, less the victim's grip
/// resistance (tripled for anything that is not the hero, capped at 90%),
/// comes off the hit points and interrupts a spellcast.  A survivor may then
/// be thrown away from the blast origin: the throw distance falls off in
/// bands of the shield byte, and travel runs as an item-flight effect
/// with a flight-destination child.  The position is captured before
/// move_actor_along_line runs, so the "thrown across the room" line can
/// never be chosen (as recovered).  Answers 1 only when the victim dies.
/// C: `fightall.c::apply_age_displacement`.
// @c-function apply_age_displacement
pub fn apply_age_displacement(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    const FORCE_DIVISOR: GameInt = 4;
    const MAP_DISTANCE_DIVISOR: GameInt = 10;
    if game.hero == Some(actor) {
        services.write_message_line("you are seized tightly!");
    }
    let magnitude = game.effects.get(source).magnitude;
    let damage = resistance_adjusted_damage(game, actor, EFFECT_GRIP_RESISTANCE, magnitude);
    subtract_actor_hit_points(game, actor, damage);
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::CASTING)
    {
        set_record_state(game, actor, ActorStateFlags::HUNTING);
        services.write_message_line("the spellcast is interrupted");
    }
    if game.actors.get(actor).stats.hit_points < 0 {
        destroy_combat_actor(state, game, services, actor);
        return true;
    }

    let displacement =
        displacement_for_weight(magnitude / FORCE_DIVISOR, game.actors.get(actor).shield);
    if displacement > 0 {
        let flight = prepend_actor_effect(
            &mut state.item.command.pool,
            game,
            actor,
            EffectRecord {
                kind: EFFECT_ITEM_FLIGHT,
                magnitude: displacement,
                flags: EffectFlags(RECORD_RUN_CONTINUES),
                ..EffectRecord::default()
            },
        );
        let start = game.actors.get(actor).position;
        let origin = game.type_catalog.positioned_effect_origin;
        let direction = direction_from_delta(
            GameInt::from(start.row) - GameInt::from(origin.row),
            GameInt::from(start.column) - GameInt::from(origin.column),
        );
        let target = offset_position(start, displacement / MAP_DISTANCE_DIVISOR, direction);
        append_flight_target(state, game, flight, target);

        // The original captures the current position and tests it before the
        // movement call, so the moved branch is unreachable.
        let captured = game.actors.get(actor).position;
        if game.hero == Some(actor) {
            let current = game.actors.get(actor).position;
            services.write_message_line(
                if current.row != captured.row && current.column != captured.column {
                    "an unseen hand throws you across the room!"
                } else {
                    "an unseen hand shakes you around"
                },
            );
        }
        move_actor_along_line(&mut state.item, game, services, actor, flight);
    }
    false
}

/// The move-object command.  A creature that is not the hero grabs a random
/// object near its quarry and flings it at the quarry's square (the fling
/// is start_item_flight in this unit), paying its pace into its stored
/// moves.  The hero is prompted for an object square and a destination;
/// the first lying record there is detached (position preserved across the
/// detach) and flung likewise.  Answers 1 when a command was spent.
/// C: `fightall.c::move_selected_object`.
// @c-function move_selected_object
pub fn move_selected_object(
    state: &mut FightState,
    game: &mut GameState,
    services: &mut impl FightGameServices,
) -> bool {
    let focus = game
        .focus_actor
        .expect("the move-object command requires a focused actor");
    if game.hero != Some(focus) {
        let Some(quarry) = game.actors.get(focus).quarry else {
            return false;
        };
        let quarry_position = game.actors.get(quarry).position;
        let Some(item) = find_random_nearby_object(game, services, quarry_position) else {
            return false;
        };
        let original = game.items.get(item).position();
        detach_object_chain(game, services, item);
        game.items.get_mut(item).row = original.row;
        game.items.get_mut(item).column = original.column;
        start_item_flight(state, game, services, focus, item, quarry_position);
        let pace = pace_after_effects(game, services, focus);
        game.actors.get_mut(focus).stored_moves =
            game.actors.get(focus).stored_moves.wrapping_add(pace);
        return true;
    }

    services.write_message_line("what object?");
    let (selected, object_position) = resolve_record_position(game, services, focus);
    if !selected {
        services.write_message_line("aborted");
        return false;
    }
    let Some(item) = game.map.cell(object_position).floor_items else {
        services.write_message_line("no object there");
        return true;
    };
    services.write_message_line("move where?");
    let (selected, target) = resolve_record_position(game, services, focus);
    if !selected {
        services.write_message_line("aborted");
        return false;
    }
    detach_object_chain(game, services, item);
    game.items.get_mut(item).row = object_position.row;
    game.items.get_mut(item).column = object_position.column;
    start_item_flight(state, game, services, focus, item, target);
    true
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{EquipmentSlots, MapGrid};

    #[test]
    fn offset_preserves_the_recovered_column_clamp_defects() {
        let high = offset_position(Position::new(10, 48), 1, Some(Direction::South));
        assert_eq!(
            high,
            OffsetPosition {
                row: 48,
                column: 49
            }
        );

        let low = offset_position(Position::new(10, 1), 1, Some(Direction::North));
        assert_eq!(low, OffsetPosition { row: 10, column: 0 });
    }

    #[test]
    fn resistance_total_counts_shared_equipment_slots_and_caps_at_one_hundred() {
        let mut game = GameState::default();
        let innate = game.effects.insert(EffectRecord {
            kind: EFFECT_FIRE_RESISTANCE,
            magnitude: 45,
            ..EffectRecord::default()
        });
        let equipped = game.effects.insert(EffectRecord {
            kind: EFFECT_FIRE_RESISTANCE,
            magnitude: 30,
            ..EffectRecord::default()
        });
        let item = game.items.insert(Item {
            effects: Some(equipped),
            ..Item::default()
        });
        let mut equipment = EquipmentSlots::default();
        equipment.set_right_hand(Some(item));
        equipment.set_left_hand(Some(item));
        let actor = game.actors.insert(Actor {
            effects: Some(innate),
            equipment: Some(equipment),
            ..Actor::default()
        });

        assert_eq!(
            count_effect_amount(&game, actor, EFFECT_FIRE_RESISTANCE),
            100
        );
    }

    #[test]
    fn prepend_effect_chain_splices_its_tail_before_the_old_head() {
        let mut game = GameState::default();
        let first = game.effects.insert(EffectRecord::default());
        let second = game.effects.insert(EffectRecord {
            previous: Some(first),
            ..EffectRecord::default()
        });
        game.effects.get_mut(first).next = Some(second);
        let old = game.effects.insert(EffectRecord::default());
        let actor = game.actors.insert(Actor {
            effects: Some(old),
            ..Actor::default()
        });

        assert!(!prepend_effect_chain(&mut game, actor, first));
        assert_eq!(game.actors.get(actor).effects, Some(first));
        assert_eq!(game.effects.get(second).next, Some(old));
        assert_eq!(game.effects.get(old).previous, Some(second));
    }

    #[test]
    fn neighborhood_requires_all_nine_cells_to_be_walled() {
        let mut game = GameState {
            map: MapGrid::new(100, 50),
            ..GameState::default()
        };
        let center = Position::new(50, 25);
        for row in 49..=51 {
            for column in 24..=26 {
                game.map.cell_mut(Position::new(row, column)).terrain = TerrainKind::WALLED;
            }
        }
        assert!(map_neighborhood_is_walled(&game, center));
        game.map.cell_mut(Position::new(51, 26)).terrain = TerrainKind::WALL;
        assert!(!map_neighborhood_is_walled(&game, center));
    }
}
