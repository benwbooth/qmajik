//! Direct translation of `recomp/source/poolmem.c`.
//!
//! DOS stored reusable records in intrusive free lists. The native model keeps
//! the same released-versus-spare lifecycle using typed arena identities and
//! vectors whose end is the recovered list head. No pointer values or byte
//! offsets participate in allocation or holder tracking.

use std::cell::RefCell;
use std::rc::Rc;

use crate::catalog_symbols::{EffectKindId, EffectTagId};
use crate::model::{
    Actor, ActorAttribute, ActorSpeciesKind, ActorStateFlags, Arena, CharacterClass, EffectFlags,
    EffectRecord, EquipmentSlots, EventRecord, GameInt, GameState, Id, Item, ItemDescriptorFlags,
    ItemFlags, Position,
};
use crate::platform::{MessageSink, RandomSource, SoundEffect, SoundSink};

const SAVED_BUNDLE_LIMIT: usize = 99;
const STRENGTH_DAMAGE_THRESHOLD: GameInt = 18;
const STRENGTH_DAMAGE_DIVISOR: GameInt = 2;
const NONHERO_GRIP_RESISTANCE_MULTIPLIER: GameInt = 3;
const MAXIMUM_ARMOUR_PERCENT: GameInt = 90;
const PERCENT_SCALE: GameInt = 100;
const HEALTH_MESSAGE_MINIMUM_TIER: GameInt = 2;
const HEALTH_TIER_MAXIMUM_INDEX: usize = 5;
const PAIN_ROLL_FACES: GameInt = 20;
const PAIN_ROLL_THRESHOLD: GameInt = 3;

const DUAL_WIELDING_CLASSES: [CharacterClass; 8] = [
    CharacterClass::Fighter,
    CharacterClass::Samurai,
    CharacterClass::Knight,
    CharacterClass::Assassin,
    CharacterClass::Ranger,
    CharacterClass::Ninja,
    CharacterClass::Paladin,
    CharacterClass::Monk,
];
const HEALTH_MESSAGES: [&str; 6] = [
    " mortally injured!",
    " slightly hurt!",
    " badly damaged!",
    " wounded!",
    " seriously wounded!",
    " severely injured!",
];

/// State owned by the recovered `poolmem.c` data segment.
#[derive(Clone, Debug, Default, serde::Deserialize, serde::Serialize)]
pub struct PoolState {
    data: Rc<RefCell<PoolData>>,
}

/// Canonical allocator bookkeeping shared by every translated unit.
///
/// The DOS program had one set of allocator globals. `PoolState` is a cheap
/// semantic handle to that one state, allowing independently translated Rust
/// units to retain their original local state structures without accidentally
/// creating independent object pools.
#[derive(Debug, Default, serde::Deserialize, serde::Serialize)]
struct PoolData {
    /// Effect/event records obtained since the last allocator reset.
    common_allocated_count: usize,
    /// Item records obtained since the last allocator reset.
    item_allocated_count: usize,
    /// Actor records obtained since the last allocator reset.
    creature_allocated_count: usize,
    /// Released effect/event handles available for immediate reuse.
    released_effects: Vec<Id<EffectRecord>>,
    /// Released item handles available for immediate reuse.
    released_items: Vec<Id<Item>>,
    /// Released actor handles available for immediate reuse.
    released_creatures: Vec<Id<Actor>>,
    /// Newly grown effect/event handles not yet handed to gameplay.
    spare_effects: Vec<Id<EffectRecord>>,
    /// Newly grown item handles not yet handed to gameplay.
    spare_items: Vec<Id<Item>>,
    /// Newly grown actor handles not yet handed to gameplay.
    spare_creatures: Vec<Id<Actor>>,
    /// Equipment blocks detached from destroyed actors and ready for reuse.
    saved_equipment: Vec<EquipmentSlots>,
}

impl PoolState {
    /// Return the number of allocated effect/event records.
    pub fn common_allocated_count(&self) -> usize {
        self.data.borrow().common_allocated_count
    }

    /// Return the number of allocated item records.
    pub fn item_allocated_count(&self) -> usize {
        self.data.borrow().item_allocated_count
    }

    /// Return the number of allocated actor records.
    pub fn creature_allocated_count(&self) -> usize {
        self.data.borrow().creature_allocated_count
    }

    /// Return the number of effect/event records on the free list.
    pub fn freed_record_count(&self) -> usize {
        self.data.borrow().released_effects.len()
    }

    /// Return the number of item records on the free list.
    pub fn released_item_count(&self) -> usize {
        self.data.borrow().released_items.len()
    }

    /// Return the number of actor records on the free list.
    pub fn released_creature_count(&self) -> usize {
        self.data.borrow().released_creatures.len()
    }

    /// Return the immediately reusable effect/event-record capacity.
    pub fn spare_record_count(&self) -> usize {
        self.data.borrow().spare_effects.len()
    }

    /// Return the immediately reusable item-record capacity.
    pub fn spare_item_count(&self) -> usize {
        self.data.borrow().spare_items.len()
    }

    /// Return the immediately reusable actor-record capacity.
    pub fn spare_creature_count(&self) -> usize {
        self.data.borrow().spare_creatures.len()
    }

    /// Return the number of record bundles held for later reuse.
    pub fn saved_bundle_count(&self) -> usize {
        self.data.borrow().saved_equipment.len()
    }
}

/// Cross-translation-unit behavior called by `poolmem.c`.
pub trait PoolGameServices: RandomSource + MessageSink + SoundSink {
    /// Collect the effect records associated with one map square.
    fn gather_square_records(
        &mut self,
        game: &mut GameState,
        collected: &mut Vec<Id<EventRecord>>,
        source: Id<Actor>,
    );
    /// Detach a scheduled event and return its record to the pool.
    fn recycle_event(&mut self, game: &mut GameState, event: Id<EventRecord>);
    /// Sum matching active and equipment effects on an actor.
    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: u16,
        base: GameInt,
    ) -> GameInt;
    /// Roll dice total.
    fn roll_dice_total(&mut self, base: GameInt, count: GameInt, faces: GameInt) -> GameInt;
    /// Run item impact effects.
    fn run_item_impact_effects(
        &mut self,
        game: &mut GameState,
        effects: Option<Id<EffectRecord>>,
        tag: u16,
        defender: Id<Actor>,
    );
    /// Apply material reaction.
    fn apply_material_reaction(
        &mut self,
        game: &mut GameState,
        defender: Id<Actor>,
        item: Id<Item>,
        damage: GameInt,
    ) -> GameInt;
    /// Remove actor item.
    fn remove_actor_item(&mut self, game: &mut GameState, item: Id<Item>, announce: bool);
    /// Resolve actor attack.
    fn resolve_actor_attack(
        &mut self,
        game: &mut GameState,
        attacker: Id<Actor>,
        defender: Id<Actor>,
    ) -> bool;
    /// Dispatch damage handler.
    fn dispatch_damage_handler(
        &mut self,
        game: &mut GameState,
        defender: Id<Actor>,
        effect: Id<EffectRecord>,
    );
    /// Give an equipped shield a chance to absorb incoming damage.
    fn intercept_damage_with_shield(
        &mut self,
        game: &mut GameState,
        defender: Id<Actor>,
        damage: GameInt,
    ) -> GameInt;
    /// Test whether an observer can currently perceive an actor.
    fn actor_is_visible_from(
        &mut self,
        game: &GameState,
        viewer_position: Position,
        actor: Id<Actor>,
    ) -> bool;
    /// Produce the observer-facing name of an actor.
    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String;
    /// Display an actor reaction only when the player can perceive it.
    fn visible_actor_reaction(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Create actor position record.
    fn create_actor_position_record(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Remove an actor from the map and release its owned record chains.
    fn destroy_actor(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Unlink an effect from its owner and return it to the record pool.
    fn detach_and_free_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    );
    /// Set actor state.
    fn set_actor_state(&mut self, game: &mut GameState, actor: Id<Actor>, state: u8);
}

/// Hand out a cleared 20-byte pool record: pop the spare list, running
/// the unreferenced-record sweep when it is empty, and only then ask the
/// pool heap for fresh bytes ("get_attrib" on exhaustion).
/// C: `poolmem.c::allocate_pool_record`.
// @c-function allocate_pool_record
pub fn allocate_pool_record(pool: &mut PoolState, game: &mut GameState) -> Id<EffectRecord> {
    if pool.data.borrow().spare_effects.is_empty() {
        reclaim_freed_records(pool, game);
    }
    let reusable = pool.data.borrow_mut().spare_effects.pop();
    if let Some(record) = reusable {
        *game.effects.get_mut(record) = EffectRecord::default();
        record
    } else {
        pool.data.borrow_mut().common_allocated_count += 1;
        game.effects.insert(EffectRecord::default())
    }
}

/// Hand out a cleared creature record with its stats block attached: pop
/// the spare-creature list (0x5_1580, catalog 2), running the
/// unreferenced-creature sweep when it is empty, and only then allocate
/// the record/stats pair from the pool heap ("get_mon1"/"get_mon2" on
/// exhaustion).  A reused record keeps its old stats pointer, kind index
/// and shield byte.
/// C: `poolmem.c::allocate_creature_record`.
// @c-function allocate_creature_record
pub fn allocate_creature_record(pool: &mut PoolState, game: &mut GameState) -> Id<Actor> {
    if pool.data.borrow().spare_creatures.is_empty() {
        reclaim_released_creatures(pool, game);
    }
    let reusable = pool.data.borrow_mut().spare_creatures.pop();
    if let Some(actor) = reusable {
        let preserved_kind = game.actors.get(actor).kind_index;
        let preserved_shield = game.actors.get(actor).shield;
        *game.actors.get_mut(actor) = Actor {
            kind_index: preserved_kind,
            shield: preserved_shield,
            ..Actor::default()
        };
        actor
    } else {
        pool.data.borrow_mut().creature_allocated_count += 1;
        game.actors.insert(Actor::default())
    }
}

/// Hand out a cleared 24-byte item/owner record: pop the spare list
/// (0x5_1572, catalog 2), running the unreferenced-record sweep when it
/// is empty, and only then ask the pool heap for fresh bytes
/// ("get_item1" on exhaustion).
/// C: `poolmem.c::allocate_item_record`.
// @c-function allocate_item_record
pub fn allocate_item_record(pool: &mut PoolState, game: &mut GameState) -> Id<Item> {
    if pool.data.borrow().spare_items.is_empty() {
        reclaim_released_items(pool, game);
    }
    let reusable = pool.data.borrow_mut().spare_items.pop();
    if let Some(item) = reusable {
        *game.items.get_mut(item) = Item::default();
        item
    } else {
        pool.data.borrow_mut().item_allocated_count += 1;
        game.items.insert(Item::default())
    }
}

/// Hand out a cleared sixteen-slot equipment bundle (sixteen far
/// pointers, 64 bytes): reuse the newest entry of the saved-bundle
/// stack when one is parked there, otherwise take fresh pool bytes
/// ("get_equip1" on exhaustion).
/// C: `poolmem.c::allocate_equipment_slots`.
// @c-function allocate_equipment_slots
pub fn allocate_equipment_slots(pool: &mut PoolState) -> EquipmentSlots {
    let reusable = pool.data.borrow_mut().saved_equipment.pop();
    if let Some(mut equipment) = reusable {
        equipment.items.fill(None);
        equipment
    } else {
        EquipmentSlots::default()
    }
}

/// Free a chain of plain pool records: mark each one freed (flags word
/// 0x80) and push it onto the free list at 0x5_1578 (catalog 2).  A
/// chain whose head is already marked is left alone.
/// C: `poolmem.c::free_record_chain`.
// @c-function free_record_chain
pub fn free_record_chain(
    pool: &mut PoolState,
    records: &mut Arena<EffectRecord>,
    mut node: Option<Id<EffectRecord>>,
) {
    if node.is_some_and(|id| records.get(id).flags.0 == EffectFlags::FREED) {
        return;
    }
    while let Some(record) = node {
        node = records.get(record).next;
        let released = records.get_mut(record);
        released.flags.replace(EffectFlags::FREED);
        released.next = None;
        released.previous = None;
        pool.data.borrow_mut().released_effects.push(record);
    }
}

/// Release a chain of 24-byte item/owner records: recycle each one's
/// effect chain, mark it released (flags word 0x80) and push it onto
/// the released-owner list at 0x5_157C (catalog 2).  A chain whose
/// head is already marked is left alone.
/// C: `poolmem.c::release_item_chain`.
// @c-function release_item_chain
pub fn release_item_chain(pool: &mut PoolState, game: &mut GameState, mut node: Option<Id<Item>>) {
    if node.is_some_and(|id| game.items.get(id).flags.0 == ItemFlags::FREED) {
        return;
    }
    while let Some(item) = node {
        node = game.items.get(item).next;
        let effects = game.items.get(item).effects;
        free_record_chain(pool, &mut game.effects, effects);
        let released = game.items.get_mut(item);
        released.effects = None;
        released.flags.replace(ItemFlags::FREED);
        released.next = None;
        released.previous = None;
        pool.data.borrow_mut().released_items.push(item);
    }
}

/// Release a sixteen-slot equipment bundle: hand every equipped item
/// chain back to the pool, then park the bundle on the saved-bundle
/// stack for reuse ("fe1" when all 99 stack slots are taken).
/// C: `poolmem.c::release_pointer_bundle`.
// @c-function release_pointer_bundle
pub fn release_pointer_bundle(
    pool: &mut PoolState,
    game: &mut GameState,
    bundle: Option<EquipmentSlots>,
) {
    let Some(bundle) = bundle else {
        return;
    };
    for item in bundle.items {
        release_item_chain(pool, game, item);
    }
    assert!(
        pool.data.borrow().saved_equipment.len() < SAVED_BUNDLE_LIMIT,
        "released equipment bundle stack overflow"
    );
    pool.data.borrow_mut().saved_equipment.push(bundle);
}

/// Release a creature record that is still live: recycle its effect
/// chain, hand its item chain and slot bundle back to their pools,
/// clear the owner and quarry references, mark it no-longer-there
/// (0x80) and push it onto the released-creature list.  The stats
/// block stays attached for reuse.
/// C: `poolmem.c::release_creature_record`.
// @c-function release_creature_record
pub fn release_creature_record(
    pool: &mut PoolState,
    game: &mut GameState,
    actor: Option<Id<Actor>>,
) {
    let Some(actor) = actor else {
        return;
    };
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return;
    }
    let inventory = game.actors.get(actor).inventory;
    let equipment = game.actors.get_mut(actor).equipment.take();
    let effects = game.actors.get(actor).effects;
    release_item_chain(pool, game, inventory);
    release_pointer_bundle(pool, game, equipment);
    free_record_chain(pool, &mut game.effects, effects);
    let released = game.actors.get_mut(actor);
    released.inventory = None;
    released.effects = None;
    released.quarry = None;
    released.leader = None;
    released.state_flags.replace(ActorStateFlags::GONE);
    released.next = None;
    released.previous = None;
    pool.data.borrow_mut().released_creatures.push(actor);
}

/// Reclaim released creature records (0x5_1584): move each one no
/// holder still points at (+0x16) onto the spare-creature list at
/// 0x5_1580.
/// C: `poolmem.c::reclaim_released_creatures`.
// @c-function reclaim_released_creatures
pub fn reclaim_released_creatures(pool: &mut PoolState, game: &GameState) {
    let released = std::mem::take(&mut pool.data.borrow_mut().released_creatures);
    let mut retained = Vec::new();
    for actor in released.into_iter().rev() {
        let referenced = game
            .event_queue
            .iter()
            .any(|event| game.event_records.get(*event).held_actor == Some(actor));
        if referenced {
            retained.push(actor);
        } else {
            pool.data.borrow_mut().spare_creatures.push(actor);
        }
    }
    retained.reverse();
    pool.data.borrow_mut().released_creatures = retained;
}

/// Reclaim released item/owner records (0x5_157C): move each one no
/// holder still points at (+0x12) onto the spare-owner list at
/// 0x5_1572.
/// C: `poolmem.c::reclaim_released_items`.
// @c-function reclaim_released_items
pub fn reclaim_released_items(pool: &mut PoolState, game: &GameState) {
    let released = std::mem::take(&mut pool.data.borrow_mut().released_items);
    let mut retained = Vec::new();
    for item in released.into_iter().rev() {
        let referenced = game
            .event_queue
            .iter()
            .any(|event| game.event_records.get(*event).held_item == Some(item));
        if referenced {
            retained.push(item);
        } else {
            pool.data.borrow_mut().spare_items.push(item);
        }
    }
    retained.reverse();
    pool.data.borrow_mut().released_items = retained;
}

/// Reclaim freed plain records (the free list at 0x5_1578): move each
/// one no holder still points at (+0x0e) onto the spare-record list at
/// 0x5_156E.
/// C: `poolmem.c::reclaim_freed_records`.
// @c-function reclaim_freed_records
pub fn reclaim_freed_records(pool: &mut PoolState, game: &GameState) {
    let released = std::mem::take(&mut pool.data.borrow_mut().released_effects);
    let mut retained = Vec::new();
    for effect in released.into_iter().rev() {
        let referenced = game
            .event_queue
            .iter()
            .any(|event| game.event_records.get(*event).held_effect == Some(effect));
        if referenced {
            retained.push(effect);
        } else {
            pool.data.borrow_mut().spare_effects.push(effect);
        }
    }
    retained.reverse();
    pool.data.borrow_mut().released_effects = retained;
}

/// Rebuild the holder list from the source-slot table: collect a fresh
/// reference list from every non-null source, unlink and discard the
/// old holder links, install the collected list as the new holder
/// list, then run all three reclaim sweeps against it.
/// C: `poolmem.c::rebuild_related_references`.
// @c-function rebuild_related_references
pub fn rebuild_related_references(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl PoolGameServices,
    related_sources: &[Option<Id<Actor>>],
) {
    let mut collected = Vec::new();
    for source in related_sources.iter().copied().take_while(Option::is_some) {
        services.gather_square_records(game, &mut collected, source.expect("checked above"));
    }
    let old_holders = std::mem::take(&mut game.event_queue);
    for holder in old_holders {
        services.recycle_event(game, holder);
    }
    game.event_queue = collected;
    reclaim_released_creatures(pool, game);
    reclaim_released_items(pool, game);
    reclaim_freed_records(pool, game);
}

/// Unlink a record from a doubly-linked list, fixing the head when the
/// record led it, and clear both of the record's links.
/// C: `poolmem.c::unlink_node_from_tail_order`.
///
/// The native event queue owns order directly, so unlinking removes the typed
/// identity instead of repairing stored host pointers.
// @c-function unlink_node_from_tail_order
pub fn unlink_node_from_tail_order(
    holders: &mut Vec<Id<EventRecord>>,
    record: Id<EventRecord>,
) -> bool {
    let Some(index) = holders.iter().position(|candidate| *candidate == record) else {
        return false;
    };
    holders.remove(index);
    true
}

/// Take from the list the first holder whose held-creature pointer
/// (+0x16) matches, unlinked but not freed; null when none does.
/// C: `poolmem.c::take_holder_of_creature`.
// @c-function take_holder_of_creature
pub fn take_holder_of_creature(
    game: &mut GameState,
    creature: Id<Actor>,
) -> Option<Id<EventRecord>> {
    let holder = game
        .event_queue
        .iter()
        .copied()
        .find(|event| game.event_records.get(*event).held_actor == Some(creature))?;
    unlink_node_from_tail_order(&mut game.event_queue, holder);
    Some(holder)
}

/// Take from the list the first holder whose held-item pointer (+0x12)
/// matches, unlinked but not freed; null when none does.
/// C: `poolmem.c::take_holder_of_item`.
// @c-function take_holder_of_item
pub fn take_holder_of_item(game: &mut GameState, item: Id<Item>) -> Option<Id<EventRecord>> {
    let holder = game
        .event_queue
        .iter()
        .copied()
        .find(|event| game.event_records.get(*event).held_item == Some(item))?;
    unlink_node_from_tail_order(&mut game.event_queue, holder);
    Some(holder)
}

/// Take from the list the first holder whose held-record pointer
/// (+0x0e) matches, unlinked but not freed; null when none does.
/// C: `poolmem.c::take_holder_of_record`.
// @c-function take_holder_of_record
pub fn take_holder_of_record(
    game: &mut GameState,
    effect: Id<EffectRecord>,
) -> Option<Id<EventRecord>> {
    let holder = game
        .event_queue
        .iter()
        .copied()
        .find(|event| game.event_records.get(*event).held_effect == Some(effect))?;
    unlink_node_from_tail_order(&mut game.event_queue, holder);
    Some(holder)
}

/// Walk a holder list and unlink every holder whose held creature is
/// gone (state 0x80) or whose held item or plain record has been
/// released back to its pool (flags word 0x80).
/// C: `poolmem.c::remove_stale_holders`.
// @c-function remove_stale_holders
pub fn remove_stale_holders(game: &mut GameState, services: &mut impl PoolGameServices) {
    let stale: Vec<_> = game
        .event_queue
        .iter()
        .copied()
        .filter(|event| {
            let holder = game.event_records.get(*event);
            holder.held_actor.is_some_and(|actor| {
                game.actors
                    .get(actor)
                    .state_flags
                    .contains(ActorStateFlags::GONE)
            }) || holder
                .held_item
                .is_some_and(|item| game.items.get(item).flags.0 == ItemFlags::FREED)
                || holder
                    .held_effect
                    .is_some_and(|effect| game.effects.get(effect).flags.0 == EffectFlags::FREED)
        })
        .collect();
    for holder in stale {
        unlink_node_from_tail_order(&mut game.event_queue, holder);
        services.recycle_event(game, holder);
    }
}

fn corrode_weapon(
    game: &mut GameState,
    services: &mut impl PoolGameServices,
    attacker: Id<Actor>,
    item: Id<Item>,
    right_hand: bool,
) {
    if game
        .effects
        .find_by_kind(game.items.get(item).effects, EffectKindId::Poison.id())
        .is_none()
        || game.items.get(item).is_campaign_artifact()
    {
        return;
    }
    services.play_sound_effect(SoundEffect::PairsRepeated);
    if game.hero == Some(attacker) {
        services.write_message_line("the poison corrodes the weapon");
    }
    let quality = game.items.get(item).quality.wrapping_sub(1);
    game.items.get_mut(item).quality = quality;
    if quality != 0 {
        return;
    }

    if let Some(equipment) = game.actors.get_mut(attacker).equipment.as_mut() {
        if right_hand {
            if equipment.left_hand() == equipment.right_hand() {
                equipment.set_left_hand(None);
            }
            equipment.set_right_hand(None);
        } else {
            equipment.set_left_hand(None);
        }
    }
    if game.hero == Some(attacker) {
        services.write_message_line("the weapon crumbles!");
    }
    game.items.get_mut(item).row = 0;
    game.items.get_mut(item).column = 0;
    services.remove_actor_item(game, item, false);
}

fn apply_weapon_damage(
    game: &mut GameState,
    services: &mut impl PoolGameServices,
    defender: Id<Actor>,
    item: Id<Item>,
    damage: &mut GameInt,
) -> bool {
    let item_record = game.items.get(item);
    let descriptor = game
        .item_catalog
        .kind(item_record.item_class, item_record.kind)
        .variants[usize::from(item_record.variant)]
    .clone();
    if descriptor
        .flags
        .contains(ItemDescriptorFlags::HAS_DAMAGE_DICE)
    {
        let dice = descriptor.secondary_dice;
        *damage = damage.wrapping_add(services.roll_dice_total(dice.base, dice.count, dice.faces));
    }
    let effects = game.items.get(item).effects;
    services.run_item_impact_effects(game, effects, EffectTagId::ItemImpact.id(), defender);
    if game
        .actors
        .get(defender)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return true;
    }
    *damage = services.apply_material_reaction(game, defender, item, *damage);
    game.actors
        .get(defender)
        .state_flags
        .contains(ActorStateFlags::GONE)
}

/// Resolve a landed melee hit.  Damage builds from the strength total
/// (the amount over 18, halved) and the damage total, plus each wielding
/// hand's weapon dice; a poison effect on a weapon
/// corrodes it a point per hit until it crumbles.  Only a hero of the
/// listed classes with strength past 18 swings the off-hand weapon too.
/// The defender's armour totals (grip resistance tripled off-hero, then armour,
/// each capped at 90%) shave the damage before it lands; the hit then
/// drives the health-tier message, pain squeal, possible death, waking
/// or spell interruption, and finally puts the defender in hunting mode
/// (hunting).
/// C: `poolmem.c::melee_apply_hit_damage`.
// @c-function melee_apply_hit_damage
pub fn melee_apply_hit_damage(
    game: &mut GameState,
    services: &mut impl PoolGameServices,
    attacker: Id<Actor>,
    defender: Id<Actor>,
) -> bool {
    let base_strength =
        GameInt::from(game.actors.get(attacker).stats.base_stats[ActorAttribute::Strength.index()]);
    let strength =
        services.total_actor_effect(game, attacker, EffectTagId::Strength.id(), base_strength);
    let mut damage = ((strength - STRENGTH_DAMAGE_THRESHOLD) / STRENGTH_DAMAGE_DIVISOR).max(0);
    damage = damage.wrapping_add(services.total_actor_effect(
        game,
        attacker,
        EffectTagId::DamageBonus.id(),
        GameInt::from(game.actors.get(attacker).stats.damage),
    ));

    let mut armour =
        services.total_actor_effect(game, defender, EffectKindId::GripResistance.id(), 0);
    if game.hero != Some(defender) {
        armour = armour.wrapping_mul(NONHERO_GRIP_RESISTANCE_MULTIPLIER);
    }
    armour = armour.min(MAXIMUM_ARMOUR_PERCENT);

    let equipment = game.actors.get(attacker).equipment.as_ref();
    let right_hand = equipment.and_then(EquipmentSlots::right_hand);
    let left_hand = equipment.and_then(EquipmentSlots::left_hand);
    let mut weapon_rolled = false;

    if let Some(item) = right_hand {
        corrode_weapon(game, services, attacker, item, true);
        weapon_rolled = {
            let record = game.items.get(item);
            let descriptor = &game
                .item_catalog
                .kind(record.item_class, record.kind)
                .variants[usize::from(record.variant)];
            descriptor
                .flags
                .contains(ItemDescriptorFlags::HAS_DAMAGE_DICE)
        };
        if apply_weapon_damage(game, services, defender, item, &mut damage) {
            return true;
        }
    }

    let attacker_record = game.actors.get(attacker);
    let dual_wield_gate = !weapon_rolled
        || (attacker_record.kind_index == ActorSpeciesKind::Human as u8
            && strength > STRENGTH_DAMAGE_THRESHOLD
            && CharacterClass::from_index(attacker_record.variant.0)
                .is_some_and(|class| DUAL_WIELDING_CLASSES.contains(&class)));
    if dual_wield_gate {
        if let Some(item) = left_hand.filter(|left| Some(*left) != right_hand) {
            corrode_weapon(game, services, attacker, item, false);
            let has_damage_dice = {
                let record = game.items.get(item);
                game.item_catalog
                    .kind(record.item_class, record.kind)
                    .variants[usize::from(record.variant)]
                .flags
                .contains(ItemDescriptorFlags::HAS_DAMAGE_DICE)
            };
            if has_damage_dice {
                if weapon_rolled {
                    if !services.resolve_actor_attack(game, attacker, defender) {
                        return finish_melee_damage(
                            game, services, attacker, defender, damage, armour,
                        );
                    }
                    services.play_sound_effect(SoundEffect::CrashLayered);
                }
                if apply_weapon_damage(game, services, defender, item, &mut damage) {
                    return true;
                }
            }
        }
    }

    finish_melee_damage(game, services, attacker, defender, damage, armour)
}

fn finish_melee_damage(
    game: &mut GameState,
    services: &mut impl PoolGameServices,
    attacker: Id<Actor>,
    defender: Id<Actor>,
    mut damage: GameInt,
    mut armour: GameInt,
) -> bool {
    if let Some(effect) = game.effects.find_by_tag(
        game.actors.get(defender).effects,
        EffectTagId::TouchPrimary.id(),
    ) {
        services.dispatch_damage_handler(game, defender, effect);
    }
    damage = services.intercept_damage_with_shield(game, defender, damage);
    armour = armour.wrapping_add(services.total_actor_effect(
        game,
        defender,
        EffectTagId::ArmourOrPower.id(),
        GameInt::from(game.actors.get(defender).stats.armour_base),
    ));
    armour = armour.min(MAXIMUM_ARMOUR_PERCENT);
    damage = damage
        .wrapping_sub(damage.wrapping_mul(armour) / PERCENT_SCALE)
        .max(0);
    game.actors.get_mut(defender).stats.hit_points = game
        .actors
        .get(defender)
        .stats
        .hit_points
        .wrapping_sub(damage);
    let remaining_health = game.actors.get(defender).stats.hit_points;

    if game.hero == Some(attacker) {
        services.write_message_line(&format!("you do {damage} hit points of damage."));
    }
    let health_tier = if remaining_health > 0 {
        game.actors.get(defender).stats.maximum_hit_points / remaining_health
    } else {
        0
    };
    if health_tier == 0 || health_tier >= HEALTH_MESSAGE_MINIMUM_TIER {
        let mut message = if game.hero == Some(defender) {
            "you are".to_owned()
        } else {
            let hero = game.hero.expect("melee health reporting requires the hero");
            let hero_position = game.actors.get(hero).position;
            let subject = if services.actor_is_visible_from(game, hero_position, defender) {
                services.describe_actor(game, defender)
            } else {
                "monster".to_owned()
            };
            format!("the {subject} is")
        };
        let tier_index = usize::try_from(health_tier)
            .unwrap_or(HEALTH_TIER_MAXIMUM_INDEX)
            .min(HEALTH_TIER_MAXIMUM_INDEX);
        message.push_str(HEALTH_MESSAGES[tier_index]);
        let visible = if game.hero == Some(defender) {
            true
        } else {
            let hero = game.hero.expect("melee health reporting requires the hero");
            services.actor_is_visible_from(game, game.actors.get(hero).position, defender)
        };
        if visible {
            services.write_message_line(&message);
        }
    }

    if game.hero == Some(defender) {
        services.visible_actor_reaction(game, defender);
    } else if game.actors.get(defender).leader.is_none()
        && services.random_below(PAIN_ROLL_FACES) < PAIN_ROLL_THRESHOLD
    {
        services.write_message_line("it screams out in pain!");
        services.create_actor_position_record(game, defender);
    }

    if game.actors.get(defender).stats.hit_points < 0 {
        services.destroy_actor(game, defender);
    }
    if game
        .actors
        .get(defender)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return true;
    }
    if let Some(effect) = game.effects.find_by_kind(
        game.actors.get(defender).effects,
        EffectKindId::Wandering.id(),
    ) {
        services.detach_and_free_effect(game, defender, effect);
    }

    if game.hero == Some(defender) || game.actors.get(defender).leader.is_some() {
        if game
            .actors
            .get(defender)
            .state_flags
            .contains(ActorStateFlags::HUNTING)
        {
            return true;
        }
        let hero = game.hero.expect("melee wake reporting requires the hero");
        if services.actor_is_visible_from(game, game.actors.get(hero).position, defender) {
            if game
                .actors
                .get(defender)
                .state_flags
                .contains(ActorStateFlags::CASTING)
            {
                services.write_message_line("the spellcast is interrupted!");
            } else {
                services.write_message_line("it wakes up!");
            }
        }
    } else {
        game.actors
            .get_mut(defender)
            .modes
            .remove(crate::model::ActorModes::NEVER_NOTICES);
        if game
            .actors
            .get(defender)
            .state_flags
            .contains(ActorStateFlags::ASLEEP)
        {
            let hero = game.hero.expect("melee wake reporting requires the hero");
            if services.actor_is_visible_from(game, game.actors.get(hero).position, defender) {
                services.write_message_line("it wakes up!");
            }
        }
    }
    services.set_actor_state(game, defender, ActorStateFlags::HUNTING);
    true
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{
        test_catalog_slice, test_item_classes, ActorStats, Dice, ItemKind, ItemVariant, MapGrid,
    };
    use std::collections::VecDeque;

    #[derive(Default)]
    struct TestServices {
        random: VecDeque<GameInt>,
        dice: VecDeque<GameInt>,
        messages: Vec<String>,
        sounds: Vec<SoundEffect>,
        recycled: Vec<Id<EventRecord>>,
        gathered: usize,
        impacts: usize,
        material_reactions: usize,
        removed_items: Vec<Id<Item>>,
        attacks: usize,
        damage_handlers: usize,
        visible_reactions: usize,
        position_records: usize,
        destroyed: usize,
        detached: usize,
        state_changes: usize,
        strength: GameInt,
        grip_resistance: GameInt,
        armour: GameInt,
        visible: bool,
    }

    impl RandomSource for TestServices {
        fn random_below(&mut self, upper: GameInt) -> GameInt {
            let value = self.random.pop_front().expect("test random result");
            assert!((1..=upper).contains(&value));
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

    impl PoolGameServices for TestServices {
        fn gather_square_records(
            &mut self,
            game: &mut GameState,
            collected: &mut Vec<Id<EventRecord>>,
            source: Id<Actor>,
        ) {
            self.gathered += 1;
            collected.push(game.event_records.insert(EventRecord {
                held_actor: Some(source),
                ..EventRecord::default()
            }));
        }

        fn recycle_event(&mut self, _game: &mut GameState, event: Id<EventRecord>) {
            self.recycled.push(event);
        }

        fn total_actor_effect(
            &mut self,
            _game: &GameState,
            _actor: Id<Actor>,
            effect_or_tag: u16,
            base: GameInt,
        ) -> GameInt {
            match effect_or_tag {
                value if value == EffectTagId::Strength.id() => self.strength,
                value if value == EffectKindId::GripResistance.id() => self.grip_resistance,
                value if value == EffectTagId::ArmourOrPower.id() => self.armour,
                _ => base,
            }
        }

        fn roll_dice_total(&mut self, _base: GameInt, _count: GameInt, _faces: GameInt) -> GameInt {
            self.dice.pop_front().expect("test dice total")
        }

        fn run_item_impact_effects(
            &mut self,
            _game: &mut GameState,
            _effects: Option<Id<EffectRecord>>,
            tag: u16,
            _defender: Id<Actor>,
        ) {
            assert_eq!(tag, EffectTagId::ItemImpact.id());
            self.impacts += 1;
        }

        fn apply_material_reaction(
            &mut self,
            _game: &mut GameState,
            _defender: Id<Actor>,
            _item: Id<Item>,
            damage: GameInt,
        ) -> GameInt {
            self.material_reactions += 1;
            damage
        }

        fn remove_actor_item(&mut self, _game: &mut GameState, item: Id<Item>, announce: bool) {
            assert!(!announce);
            self.removed_items.push(item);
        }

        fn resolve_actor_attack(
            &mut self,
            _game: &mut GameState,
            _attacker: Id<Actor>,
            _defender: Id<Actor>,
        ) -> bool {
            self.attacks += 1;
            true
        }

        fn dispatch_damage_handler(
            &mut self,
            _game: &mut GameState,
            _defender: Id<Actor>,
            _effect: Id<EffectRecord>,
        ) {
            self.damage_handlers += 1;
        }

        fn intercept_damage_with_shield(
            &mut self,
            _game: &mut GameState,
            _defender: Id<Actor>,
            damage: GameInt,
        ) -> GameInt {
            damage
        }

        fn actor_is_visible_from(
            &mut self,
            _game: &GameState,
            _viewer_position: Position,
            _actor: Id<Actor>,
        ) -> bool {
            self.visible
        }

        fn describe_actor(&mut self, _game: &mut GameState, _actor: Id<Actor>) -> String {
            "goblin".to_owned()
        }

        fn visible_actor_reaction(&mut self, _game: &mut GameState, _actor: Id<Actor>) {
            self.visible_reactions += 1;
        }

        fn create_actor_position_record(&mut self, _game: &mut GameState, _actor: Id<Actor>) {
            self.position_records += 1;
        }

        fn destroy_actor(&mut self, game: &mut GameState, actor: Id<Actor>) {
            self.destroyed += 1;
            game.actors
                .get_mut(actor)
                .state_flags
                .insert(ActorStateFlags::GONE);
        }

        fn detach_and_free_effect(
            &mut self,
            game: &mut GameState,
            actor: Id<Actor>,
            effect: Id<EffectRecord>,
        ) {
            self.detached += 1;
            let mut head = game.actors.get(actor).effects;
            game.effects.detach(&mut head, effect);
            game.actors.get_mut(actor).effects = head;
        }

        fn set_actor_state(&mut self, game: &mut GameState, actor: Id<Actor>, state: u8) {
            self.state_changes += 1;
            game.actors
                .get_mut(actor)
                .state_flags
                .set_exclusive_mode(state);
        }
    }

    #[test]
    fn freed_effects_wait_for_holders_then_reuse_the_same_typed_identity() {
        let mut game = GameState::default();
        let mut pool = PoolState::default();
        let first = allocate_pool_record(&mut pool, &mut game);
        let second = allocate_pool_record(&mut pool, &mut game);
        game.effects.get_mut(first).next = Some(second);
        game.effects.get_mut(second).previous = Some(first);
        free_record_chain(&mut pool, &mut game.effects, Some(first));
        assert_eq!(pool.freed_record_count(), 2);

        let holder = game.event_records.insert(EventRecord {
            held_effect: Some(first),
            ..EventRecord::default()
        });
        game.event_queue.push(holder);
        reclaim_freed_records(&mut pool, &game);
        assert_eq!(pool.freed_record_count(), 1);
        assert_eq!(pool.spare_record_count(), 1);
        let reused_second = allocate_pool_record(&mut pool, &mut game);
        assert_eq!(reused_second, second);
        assert_eq!(game.effects.get(reused_second), &EffectRecord::default());
        assert_eq!(pool.common_allocated_count(), 2);

        game.event_queue.clear();
        reclaim_freed_records(&mut pool, &game);
        assert_eq!(allocate_pool_record(&mut pool, &mut game), first);
    }

    #[test]
    fn creature_release_recycles_owned_items_effects_and_equipment() {
        let mut game = GameState::default();
        let mut pool = PoolState::default();
        let inventory = game.items.insert(Item::default());
        let equipped = game.items.insert(Item::default());
        let actor_effect = game.effects.insert(EffectRecord::default());
        let mut equipment = EquipmentSlots::default();
        equipment.set_right_hand(Some(equipped));
        let actor = game.actors.insert(Actor {
            inventory: Some(inventory),
            equipment: Some(equipment),
            effects: Some(actor_effect),
            kind_index: 9,
            shield: 4,
            ..Actor::default()
        });
        release_creature_record(&mut pool, &mut game, Some(actor));
        assert_eq!(pool.released_creature_count(), 1);
        assert_eq!(pool.released_item_count(), 2);
        assert_eq!(pool.freed_record_count(), 1);
        assert_eq!(pool.saved_bundle_count(), 1);
        assert!(game
            .actors
            .get(actor)
            .state_flags
            .contains(ActorStateFlags::GONE));

        let equipment = allocate_equipment_slots(&mut pool);
        assert!(equipment.items.iter().all(Option::is_none));
        reclaim_released_creatures(&mut pool, &game);
        let reused = allocate_creature_record(&mut pool, &mut game);
        assert_eq!(reused, actor);
        assert_eq!(game.actors.get(reused).kind_index, 9);
        assert_eq!(game.actors.get(reused).shield, 4);
        assert_eq!(game.actors.get(reused).state_flags.0, 0);
    }

    #[test]
    fn keyed_holder_takes_remove_only_the_first_match() {
        let mut game = GameState::default();
        let actor = game.actors.insert(Actor::default());
        let item = game.items.insert(Item::default());
        let effect = game.effects.insert(EffectRecord::default());
        let actor_holder = game.event_records.insert(EventRecord {
            held_actor: Some(actor),
            ..EventRecord::default()
        });
        let item_holder = game.event_records.insert(EventRecord {
            held_item: Some(item),
            ..EventRecord::default()
        });
        let effect_holder = game.event_records.insert(EventRecord {
            held_effect: Some(effect),
            ..EventRecord::default()
        });
        game.event_queue = vec![actor_holder, item_holder, effect_holder];
        assert_eq!(take_holder_of_item(&mut game, item), Some(item_holder));
        assert_eq!(
            take_holder_of_creature(&mut game, actor),
            Some(actor_holder)
        );
        assert_eq!(
            take_holder_of_record(&mut game, effect),
            Some(effect_holder)
        );
        assert!(game.event_queue.is_empty());
        assert!(!unlink_node_from_tail_order(
            &mut game.event_queue,
            effect_holder
        ));
    }

    #[test]
    fn stale_holders_are_unlinked_and_recycled() {
        let mut game = GameState::default();
        let actor = game.actors.insert(Actor {
            state_flags: crate::model::ActorStateFlags(ActorStateFlags::GONE),
            ..Actor::default()
        });
        let item = game.items.insert(Item {
            flags: ItemFlags(ItemFlags::FREED),
            ..Item::default()
        });
        let effect = game.effects.insert(EffectRecord {
            flags: EffectFlags(EffectFlags::FREED),
            ..EffectRecord::default()
        });
        let stale = [
            game.event_records.insert(EventRecord {
                held_actor: Some(actor),
                ..EventRecord::default()
            }),
            game.event_records.insert(EventRecord {
                held_item: Some(item),
                ..EventRecord::default()
            }),
            game.event_records.insert(EventRecord {
                held_effect: Some(effect),
                ..EventRecord::default()
            }),
        ];
        let live = game.event_records.insert(EventRecord::default());
        game.event_queue.extend(stale);
        game.event_queue.push(live);
        let mut services = TestServices::default();
        remove_stale_holders(&mut game, &mut services);
        assert_eq!(game.event_queue, [live]);
        assert_eq!(services.recycled, stale);
    }

    #[test]
    fn reference_rebuild_replaces_old_holders_before_reclaiming() {
        let mut game = GameState::default();
        let mut pool = PoolState::default();
        let source = game.actors.insert(Actor::default());
        let old = game.event_records.insert(EventRecord::default());
        game.event_queue.push(old);
        let item = game.items.insert(Item::default());
        release_item_chain(&mut pool, &mut game, Some(item));
        let mut services = TestServices::default();
        rebuild_related_references(&mut pool, &mut game, &mut services, &[Some(source), None]);
        assert_eq!(services.gathered, 1);
        assert_eq!(services.recycled, [old]);
        assert_eq!(game.event_queue.len(), 1);
        assert_eq!(pool.released_item_count(), 0);
        assert_eq!(pool.spare_item_count(), 1);
    }

    #[test]
    fn melee_applies_strength_weapon_and_health_state_transitions() {
        let mut game = GameState {
            map: MapGrid::new(3, 3),
            ..GameState::default()
        };
        game.item_catalog.classes = test_item_classes(vec![vec![ItemKind {
            variants: test_catalog_slice(vec![ItemVariant {
                secondary_dice: Dice {
                    base: 0,
                    count: 1,
                    faces: 6,
                },
                flags: ItemDescriptorFlags::HAS_DAMAGE_DICE,
                ..ItemVariant::default()
            }]),
            ..ItemKind::default()
        }]]);
        let weapon = game.items.insert(Item {
            quality: 5,
            ..Item::default()
        });
        let mut equipment = EquipmentSlots::default();
        equipment.set_right_hand(Some(weapon));
        let attacker = game.actors.insert(Actor {
            equipment: Some(equipment),
            kind_index: ActorSpeciesKind::Human as u8,
            position: Position::new(1, 1),
            ..Actor::default()
        });
        let defender = game.actors.insert(Actor {
            stats: ActorStats {
                maximum_hit_points: 10,
                hit_points: 10,
                ..ActorStats::default()
            },
            position: Position::new(1, 2),
            ..Actor::default()
        });
        game.hero = Some(attacker);
        let mut services = TestServices {
            random: VecDeque::from([20]),
            dice: VecDeque::from([4]),
            strength: 20,
            visible: true,
            ..TestServices::default()
        };
        assert!(melee_apply_hit_damage(
            &mut game,
            &mut services,
            attacker,
            defender
        ));
        assert_eq!(game.actors.get(defender).stats.hit_points, 5);
        assert_eq!(
            services.messages,
            [
                "you do 5 hit points of damage.",
                "the goblin is badly damaged!"
            ]
        );
        assert_eq!(services.impacts, 1);
        assert_eq!(services.material_reactions, 1);
        assert_eq!(services.state_changes, 1);
        assert!(game
            .actors
            .get(defender)
            .state_flags
            .contains(ActorStateFlags::HUNTING));
    }

    #[test]
    fn right_hand_item_effects_apply_even_without_weapon_damage_dice() {
        let mut game = GameState::default();
        game.item_catalog.classes = test_item_classes(vec![vec![ItemKind {
            variants: test_catalog_slice(vec![ItemVariant::default()]),
            ..ItemKind::default()
        }]]);
        let held_item = game.items.insert(Item::default());
        let mut equipment = EquipmentSlots::default();
        equipment.set_right_hand(Some(held_item));
        let attacker = game.actors.insert(Actor {
            equipment: Some(equipment),
            kind_index: ActorSpeciesKind::Human as u8,
            ..Actor::default()
        });
        let defender = game.actors.insert(Actor {
            stats: ActorStats {
                maximum_hit_points: 10,
                hit_points: 10,
                ..ActorStats::default()
            },
            ..Actor::default()
        });
        game.hero = Some(attacker);
        let mut services = TestServices {
            random: VecDeque::from([20]),
            strength: STRENGTH_DAMAGE_THRESHOLD,
            visible: true,
            ..TestServices::default()
        };

        melee_apply_hit_damage(&mut game, &mut services, attacker, defender);

        assert_eq!(services.impacts, 1);
        assert_eq!(services.material_reactions, 1);
        assert!(services.dice.is_empty());
    }

    #[test]
    fn poisoned_weapon_corrosion_clears_both_shared_hand_slots() {
        let mut game = GameState::default();
        game.item_catalog.classes = test_item_classes(vec![vec![ItemKind {
            variants: test_catalog_slice(vec![ItemVariant {
                secondary_dice: Dice {
                    base: 0,
                    count: 1,
                    faces: 4,
                },
                flags: ItemDescriptorFlags::HAS_DAMAGE_DICE,
                ..ItemVariant::default()
            }]),
            ..ItemKind::default()
        }]]);
        let poison = game.effects.insert(EffectRecord {
            kind: EffectKindId::Poison.id(),
            ..EffectRecord::default()
        });
        let weapon = game.items.insert(Item {
            quality: 1,
            effects: Some(poison),
            ..Item::default()
        });
        let mut equipment = EquipmentSlots::default();
        equipment.set_right_hand(Some(weapon));
        equipment.set_left_hand(Some(weapon));
        let attacker = game.actors.insert(Actor {
            equipment: Some(equipment),
            kind_index: ActorSpeciesKind::Human as u8,
            ..Actor::default()
        });
        let defender = game.actors.insert(Actor {
            stats: ActorStats {
                maximum_hit_points: 10,
                hit_points: 10,
                ..ActorStats::default()
            },
            ..Actor::default()
        });
        game.hero = Some(attacker);
        let mut services = TestServices {
            random: VecDeque::from([20]),
            dice: VecDeque::from([1]),
            strength: STRENGTH_DAMAGE_THRESHOLD,
            visible: true,
            ..TestServices::default()
        };
        melee_apply_hit_damage(&mut game, &mut services, attacker, defender);
        let equipment = game.actors.get(attacker).equipment.as_ref().unwrap();
        assert_eq!(equipment.right_hand(), None);
        assert_eq!(equipment.left_hand(), None);
        assert_eq!(services.removed_items, [weapon]);
        assert_eq!(services.sounds, [SoundEffect::PairsRepeated]);
        assert_eq!(
            &services.messages[..2],
            ["the poison corrodes the weapon", "the weapon crumbles!"]
        );
    }
}
