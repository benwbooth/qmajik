//! Direct translation of `recomp/source/parley.c`.
//!
//! This unit owns attack rolls, appraisal and exchange, nearby placement,
//! party transit, intrusive actor-list helpers, menu-name lookup, and the
//! shared workspace allocator. The DOS source used far pointers for every
//! relationship; native Rust uses typed arena identities and ordinary owned
//! buffers while preserving the recovered algorithms and ordering.

use crate::cellrm::{
    cell_accepts_object, detach_actor_from_cell, place_cell_payload, CellGameServices,
};
use crate::model::{
    Actor, ActorStateFlags, Arena, EffectRecord, EventRecord, GameInt, GameState, GameWord, Id,
    Item, ItemKindCapabilities, Position,
};
use crate::platform::{SoundEffect, SoundSink};
use crate::poolmem::{
    allocate_item_record, allocate_pool_record, take_holder_of_creature, take_holder_of_item,
    PoolState,
};
use crate::worldsys::{
    format_item_display_name, manufacture_item, ItemManufactureRequest, WorldGameServices,
};

const INITIAL_SHARED_BUFFER_BYTES: usize = 32_000;
const MINIMUM_SHARED_BUFFER_BYTES: usize = 1_000;
const BUFFER_RETRY_DIVISOR: usize = 2;
const BUFFER_FAILURE_CODE: &str = "gb1";

const TAG_TO_HIT_BONUS: GameWord = 1_032;
const TAG_STRENGTH: GameWord = 1_030;
const TAG_SEEING: GameWord = 1_040;
const TAG_TARGET_TO_HIT_MODIFIER: GameWord = 1_041;
const TAG_DEXTERITY: GameWord = 1_054;
const TAG_CHARISMA: GameWord = 1_122;
const TAG_FASTENED_ITEM: GameWord = 1_003;

const EFFECT_QUANTITY: GameWord = 10;
const EFFECT_HELPLESS_SECONDARY: GameWord = 74;
const EFFECT_HELPLESS_PRIMARY: GameWord = 75;
const EFFECT_AIRBORNE_HIT_PENALTY: GameWord = 143;

const DESCRIPTOR_HAS_DAMAGE_DICE: GameWord = 0x0100;
const RECORD_RUN_CONTINUES: GameWord = 0x0001;
const MASTER_VARIANT_MARK: GameWord = 0x8000;

const STAT_STRENGTH: usize = 0;
const STAT_AGILITY: usize = 1;
const STAT_CHARISMA: usize = 5;

const TO_HIT_BONUS_COMPLEMENT: GameInt = 3;
const TO_HIT_BONUS_ROLL_FACES: GameInt = 2;
const HELPLESS_TARGET_HIT_CHANCE: GameInt = 91;
const UNSEEN_ATTACKER_BONUS: GameInt = 20;
const AIRBORNE_TARGET_PENALTY: GameInt = 10;
const ATTACK_CHANCE_FLOOR_TEST: GameInt = 5;
const ATTACK_CHANCE_MINIMUM: GameInt = 6;
const ATTACK_CHANCE_MAXIMUM: GameInt = 95;
const PERCENT_ROLL_FACES: GameInt = 100;
const SLEEP_RECOVERY_PACE_DIVISOR: u16 = 2;

const SPEED_TIER_TWO_THRESHOLD: GameInt = 11;
const SPEED_TIER_THREE_THRESHOLD: GameInt = 18;
const SPEED_TIER_FOUR_THRESHOLD: GameInt = 25;
const SPEED_TIER_FIVE_THRESHOLD: GameInt = 32;
const SPEED_TIER_MINIMUM: GameInt = 1;
const SPEED_TIER_TWO: GameInt = 2;
const SPEED_TIER_THREE: GameInt = 3;
const SPEED_TIER_FOUR: GameInt = 4;
const SPEED_TIER_FIVE: GameInt = 5;
const DEFAULT_HELD_ITEM_GRADE: GameInt = 10;
const LIGHT_ITEM_GRADE_MULTIPLIER: GameInt = 2;

const NEARBY_SEARCH_RADIUS_END: GameInt = 8;
const EQUIPMENT_SLOT_COUNT: usize = 16;
const PROPERTY_VALUE_PER_MAGNITUDE: i32 = 500;
const AVERAGE_CHARISMA: GameInt = 12;
const CHARISMA_PRICE_DIVISOR: u32 = 12;

const COIN_HIGHEST_DENOMINATION: GameInt = 1_000;
const COIN_DENOMINATION_COUNT: usize = 4;
const COIN_HIGHEST_VARIANT: usize = 3;
const COIN_ITEM_CLASS: u8 = 7;
const COIN_ITEM_KIND: usize = 2;
const COIN_ITEM_LEVEL: GameInt = 1;
const COIN_DENOMINATION_DIVISOR: GameInt = 10;

const MAX_PARTY_MEMBERS: usize = 24;
const NAME_TEMPLATE_COUNT: usize = 52;
const TEXT_LINE_COLUMNS: usize = 40;

const ATTACK_MESSAGE_START: &str = "you ";
const ATTACK_HIT_MESSAGE: &str = "hit the ";
const ATTACK_MISS_MESSAGE: &str = "try to hit the ";
const ATTACK_HIDDEN_TARGET: &str = "monster";
const ATTACK_MESSAGE_END: &str = "!";
const EXCHANGE_ABORTED: &str = "exchange aborted";

/// Runtime data formerly stored as globals in `parley.c`'s DOS data group.
/// The unused 400-byte linker-layout spacer has no native representation.
#[derive(Clone, Debug)]
pub struct ParleyState {
    /// Reusable byte storage for generated dialogue and menu text.
    pub shared_buffer: Vec<u8>,
    /// Requested capacity retained across allocation retries.
    pub shared_buffer_size: usize,
    /// Next byte to consume while decoding or assembling shared text.
    pub shared_buffer_cursor: usize,
    /// Whether `shared_buffer` currently contains a complete message.
    pub shared_buffer_ready: bool,
    /// Hero and follower identities in collection/transit order.
    pub party_slots: Vec<Id<Actor>>,
    /// Events temporarily detached while their owning party changes levels.
    pub transit_event_records: Vec<Id<EventRecord>>,
    /// First actor in the party chain being replanted on another level.
    pub transit_creature_head: Option<Id<Actor>>,
}

impl Default for ParleyState {
    fn default() -> Self {
        Self {
            shared_buffer: Vec::new(),
            shared_buffer_size: INITIAL_SHARED_BUFFER_BYTES,
            shared_buffer_cursor: 0,
            shared_buffer_ready: false,
            party_slots: Vec::new(),
            transit_event_records: Vec::new(),
            transit_creature_head: None,
        }
    }
}

/// Cross-translation-unit and host operations called by `parley.c`.
/// Implementations in the finished game connect these methods to translated
/// modules and the SDL platform rather than silently accepting work.
pub trait ParleyGameServices: CellGameServices + WorldGameServices + SoundSink {
    /// Sum matching active and equipment effects on an actor.
    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: GameWord,
        base: GameInt,
    ) -> GameInt;
    /// Dispatch to hit handler.
    fn dispatch_to_hit_handler(
        &mut self,
        game: &mut GameState,
        target: Id<Actor>,
        effect: Id<EffectRecord>,
        running_to_hit: GameInt,
    ) -> GameInt;
    /// Compute scheduler pace after active and equipment modifiers.
    fn pace_after_effects(&mut self, game: &GameState, actor: Id<Actor>) -> u16;
    /// Describe the actor or item that owns a conversation-related effect.
    fn describe_related_owner(&mut self, game: &mut GameState, actor: Id<Actor>) -> String;
    /// Select applicable object.
    fn select_applicable_object(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
    ) -> Option<Id<Item>>;
    /// Return the mutable effect-chain head associated with an item.
    fn item_effects_handle(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
        target: Id<Actor>,
    ) -> bool;
    /// Return `true` when the pack rejected the item and dropped it.
    fn insert_inventory_chain(
        &mut self,
        pool: &mut PoolState,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> bool;
    /// Detach an item chain from an actor's inventory or equipment.
    fn unlink_inventory_chain(&mut self, game: &mut GameState, actor: Id<Actor>, item: Id<Item>);
    /// Read text input.
    fn read_text_input(&mut self) -> String;
    /// Reserve the temporary shared workspace used by the parley transaction.
    fn try_allocate_shared_buffer(&mut self, size: usize) -> Option<Vec<u8>>;
    /// Abort after detecting an impossible cell-chain ownership invariant.
    fn report_cell_group_failure(&mut self, code: &str) -> !;
}

fn total_actor_effect(
    services: &mut impl ParleyGameServices,
    game: &GameState,
    actor: Id<Actor>,
    effect_or_tag: GameWord,
    base: GameInt,
) -> GameInt {
    services.total_actor_effect(game, actor, effect_or_tag, base)
}

fn actor_effect(game: &GameState, actor: Id<Actor>, kind: GameWord) -> Option<Id<EffectRecord>> {
    game.effects
        .find_by_kind(game.actors.get(actor).effects, kind)
}

fn item_variant(game: &GameState, item: Id<Item>) -> &crate::model::ItemVariant {
    let item = game.items.get(item);
    &game.item_catalog.class_tables[usize::from(item.item_class)][usize::from(item.kind)].variants
        [usize::from(item.variant)]
}

/// Effective "seeing" score: effect 0x410 totalled over the stats byte
/// at +0x1a; sight.c turns 100 minus this into its notice threshold.
/// C: `parley.c::effective_seeing`.
// @c-function effective_seeing
pub fn effective_seeing(
    game: &GameState,
    services: &mut impl ParleyGameServices,
    actor: Id<Actor>,
) -> GameInt {
    total_actor_effect(
        services,
        game,
        actor,
        TAG_SEEING,
        GameInt::from(game.actors.get(actor).stats.stealth),
    )
}

/// Let every kind-0x408 record on the owner's effect chain run its
/// handler over the running value, then add a 1..2 roll (3 minus a d2).
/// C: `parley.c::run_to_hit_handlers`.
// @c-function run_to_hit_handlers
pub fn run_to_hit_handlers(
    game: &mut GameState,
    services: &mut impl ParleyGameServices,
    target: Id<Actor>,
    owner: Id<Item>,
    base_to_hit: GameInt,
) -> GameInt {
    let mut adjusted_to_hit = base_to_hit;
    services.play_sound_effect(SoundEffect::HissHighRandom);
    let mut cursor = game.items.get(owner).effects;
    while let Some(effect) = game.effects.find_by_kind(cursor, TAG_TO_HIT_BONUS) {
        if game.effects.get(effect).handler != 0 {
            adjusted_to_hit =
                services.dispatch_to_hit_handler(game, target, effect, adjusted_to_hit);
        }
        cursor = game.effects.get(effect).next;
    }
    TO_HIT_BONUS_COMPLEMENT - services.random_below(TO_HIT_BONUS_ROLL_FACES) + adjusted_to_hit
}

fn add_weapon_to_hit(
    game: &GameState,
    services: &mut impl ParleyGameServices,
    item: Id<Item>,
    chance: GameInt,
) -> GameInt {
    let descriptor = item_variant(game, item);
    if descriptor.flags & DESCRIPTOR_HAS_DAMAGE_DICE == 0 {
        return chance;
    }
    let dice = descriptor.primary_dice;
    chance.wrapping_add(WorldGameServices::roll_dice_total(
        services, dice.base, dice.count, dice.faces,
    ))
}

/// Roll the attack: a helpless target (kind 0x4b or 0x4a effect) is hit
/// at 91%; otherwise chance = effective to-hit (effect 0x408 over the
/// +0x0c seed) plus each held weapon's to-hit dice (descriptor flag
/// 0x100), plus the attacker's effective dexterity minus the target's,
/// plus the target's kind-0x411 modifier, +20 when the target cannot
/// see the attacker, minus a kind-0x8f penalty and 10 more when the
/// target is airborne, clamped to 6..95.  The shared_game_state.hero's swing prints its
/// message, a sleeping target wakes with banked move credit, and the
/// target fixes on its attacker.  Returns 1 on a hit.
/// C: `parley.c::resolve_actor_attack`.
// @c-function resolve_actor_attack
pub fn resolve_actor_attack(
    game: &mut GameState,
    services: &mut impl ParleyGameServices,
    attacker: Id<Actor>,
    target: Id<Actor>,
) -> bool {
    services.play_sound_effect(SoundEffect::HissHighRandom);

    let helpless = actor_effect(game, target, EFFECT_HELPLESS_PRIMARY).is_some()
        || actor_effect(game, target, EFFECT_HELPLESS_SECONDARY).is_some();
    let chance = if helpless {
        HELPLESS_TARGET_HIT_CHANCE
    } else {
        let attacker_stats = &game.actors.get(attacker).stats;
        let mut chance = total_actor_effect(
            services,
            game,
            attacker,
            TAG_TO_HIT_BONUS,
            GameInt::from(attacker_stats.to_hit),
        );

        let hands = game
            .actors
            .get(attacker)
            .equipment
            .as_ref()
            .map(|slots| (slots.right_hand(), slots.left_hand()));
        if let Some((right, left)) = hands {
            if let Some(item) = right {
                chance = add_weapon_to_hit(game, services, item, chance);
            }
            if let Some(item) = left.filter(|item| Some(*item) != right) {
                chance = add_weapon_to_hit(game, services, item, chance);
            }
        }

        let attacker_agility =
            GameInt::from(game.actors.get(attacker).stats.base_stats[STAT_AGILITY]);
        chance = chance.wrapping_add(total_actor_effect(
            services,
            game,
            attacker,
            TAG_DEXTERITY,
            attacker_agility,
        ));
        let target_agility = GameInt::from(game.actors.get(target).stats.base_stats[STAT_AGILITY]);
        chance = chance.wrapping_sub(total_actor_effect(
            services,
            game,
            target,
            TAG_DEXTERITY,
            target_agility,
        ));
        chance = chance.wrapping_add(total_actor_effect(
            services,
            game,
            target,
            TAG_TARGET_TO_HIT_MODIFIER,
            0,
        ));

        let target_position = game.actors.get(target).position;
        let attacker_visible =
            CellGameServices::actor_is_visible_from(services, game, target_position, attacker);
        if !attacker_visible {
            chance = chance.wrapping_add(UNSEEN_ATTACKER_BONUS);
        }
        if let Some(effect) = actor_effect(game, target, EFFECT_AIRBORNE_HIT_PENALTY) {
            chance = chance.wrapping_sub(game.effects.get(effect).magnitude);
        }
        if game
            .actors
            .get(target)
            .modes
            .contains(crate::model::ActorModes::FLYING)
        {
            chance = chance.wrapping_sub(AIRBORNE_TARGET_PENALTY);
        }
        if chance <= ATTACK_CHANCE_FLOOR_TEST {
            ATTACK_CHANCE_MINIMUM
        } else {
            chance.min(ATTACK_CHANCE_MAXIMUM)
        }
    };

    let attack_hit = services.random_below(PERCENT_ROLL_FACES) < chance;
    if game.hero == Some(attacker) {
        let verb = if attack_hit {
            ATTACK_HIT_MESSAGE
        } else {
            ATTACK_MISS_MESSAGE
        };
        let target_name = if CellGameServices::actor_is_visible_from(
            services,
            game,
            game.actors.get(attacker).position,
            target,
        ) {
            services.describe_related_owner(game, target)
        } else {
            ATTACK_HIDDEN_TARGET.to_owned()
        };
        services.write_message_line(&format!(
            "{ATTACK_MESSAGE_START}{verb}{target_name}{ATTACK_MESSAGE_END}"
        ));

        if game
            .actors
            .get(target)
            .state_flags
            .contains(ActorStateFlags::ASLEEP)
        {
            game.actors
                .get_mut(target)
                .state_flags
                .set_exclusive_mode(ActorStateFlags::HUNTING);
            let recovered_moves =
                services.pace_after_effects(game, target) / SLEEP_RECOVERY_PACE_DIVISOR + 1;
            game.actors.get_mut(target).stored_moves = game
                .actors
                .get(target)
                .stored_moves
                .wrapping_add(recovered_moves);
        }
    }
    game.actors.get_mut(target).quarry = Some(attacker);
    attack_hit
}

/// Tier 1..5 from effective dexterity (breaks at 11/18/25/32), adjusted
/// by the held item's grade against effective strength: one tier up when
/// twice the grade is under the strength, one down when the grade is
/// exactly double it, floored to tier 1 when heavier still.
/// C: `parley.c::attack_speed_tier`.
// @c-function attack_speed_tier
pub fn attack_speed_tier(
    game: &GameState,
    services: &mut impl ParleyGameServices,
    actor: Id<Actor>,
) -> GameInt {
    let agility = GameInt::from(game.actors.get(actor).stats.base_stats[STAT_AGILITY]);
    let score = total_actor_effect(services, game, actor, TAG_DEXTERITY, agility);
    let mut tier = if score < SPEED_TIER_TWO_THRESHOLD {
        SPEED_TIER_MINIMUM
    } else if score < SPEED_TIER_THREE_THRESHOLD {
        SPEED_TIER_TWO
    } else if score < SPEED_TIER_FOUR_THRESHOLD {
        SPEED_TIER_THREE
    } else if score < SPEED_TIER_FIVE_THRESHOLD {
        SPEED_TIER_FOUR
    } else {
        SPEED_TIER_FIVE
    };

    let mut held_grade = 0;
    if let Some(equipment) = &game.actors.get(actor).equipment {
        if let Some(held) = equipment.right_hand() {
            held_grade = GameInt::from(game.items.get(held).grade);
            if held_grade <= 0 {
                held_grade = DEFAULT_HELD_ITEM_GRADE;
            }
        }
        if let Some(held) = equipment
            .left_hand()
            .filter(|held| Some(*held) != equipment.right_hand())
        {
            held_grade = GameInt::from(game.items.get(held).grade);
            if held_grade <= 0 {
                held_grade = DEFAULT_HELD_ITEM_GRADE;
            }
        }
    }

    let strength = GameInt::from(game.actors.get(actor).stats.base_stats[STAT_STRENGTH]);
    let divisor = total_actor_effect(services, game, actor, TAG_STRENGTH, strength);
    if held_grade * LIGHT_ITEM_GRADE_MULTIPLIER / divisor == 0 {
        tier += 1;
    }
    if held_grade / divisor == SPEED_TIER_TWO {
        tier -= 1;
    }
    if held_grade / divisor > SPEED_TIER_TWO {
        tier = SPEED_TIER_MINIMUM;
    }
    tier.max(SPEED_TIER_MINIMUM)
}

/// Walk rings of growing radius (1..7) around the actor's square -
/// right/left columns first, then bottom/top rows - and drop the
/// payload on the first accepting cell; with no taker it lands at 0,0.
/// C: `parley.c::place_near_actor`.
// @c-function place_near_actor
pub fn place_near_actor(
    game: &mut GameState,
    services: &mut impl ParleyGameServices,
    actor: Id<Actor>,
    payload: Id<Actor>,
) -> Position {
    let actor_position = game.actors.get(actor).position;
    let actor_row = GameInt::from(actor_position.row);
    let actor_column = GameInt::from(actor_position.column);
    for radius in 1..NEARBY_SEARCH_RADIUS_END {
        for row in actor_row - radius..=actor_row + radius {
            for column in [actor_column + radius, actor_column - radius] {
                if cell_accepts_object(game, row, column) {
                    return place_cell_payload(
                        game,
                        services,
                        Some(Position::new(row as u8, column as u8)),
                        payload,
                    );
                }
            }
        }
        for column in actor_column - radius..=actor_column + radius {
            for row in [actor_row + radius, actor_row - radius] {
                if cell_accepts_object(game, row, column) {
                    return place_cell_payload(
                        game,
                        services,
                        Some(Position::new(row as u8, column as u8)),
                        payload,
                    );
                }
            }
        }
    }
    place_cell_payload(game, services, None, payload)
}

fn prepend_holder(output: &mut Vec<Id<EventRecord>>, holder: Id<EventRecord>) {
    output.insert(0, holder);
}

fn item_chain_ids(game: &GameState, mut item: Option<Id<Item>>) -> Vec<Id<Item>> {
    let mut records = Vec::new();
    while let Some(id) = item {
        records.push(id);
        item = game.items.get(id).next;
    }
    records
}

/// Drain every matching node for the square from the owner itself, from
/// each of its sixteen equipment slots, and from its pack, appending
/// each taken result to the output chain.
/// C: `parley.c::gather_square_records`.
// @c-function gather_square_records
pub fn gather_square_records(
    game: &mut GameState,
    output: &mut Vec<Id<EventRecord>>,
    owner: Option<Id<Actor>>,
) {
    let Some(owner) = owner else {
        return;
    };
    while let Some(holder) = take_holder_of_creature(game, owner) {
        prepend_holder(output, holder);
    }

    let equipped_chains = game
        .actors
        .get(owner)
        .equipment
        .as_ref()
        .map(|equipment| equipment.items)
        .unwrap_or([None; EQUIPMENT_SLOT_COUNT]);
    for head in equipped_chains {
        for item in item_chain_ids(game, head) {
            while let Some(holder) = take_holder_of_item(game, item) {
                prepend_holder(output, holder);
            }
        }
    }
    let inventory = game.actors.get(owner).inventory;
    for item in item_chain_ids(game, inventory) {
        while let Some(holder) = take_holder_of_item(game, item) {
            prepend_holder(output, holder);
        }
    }
}

/// Appraise an item: start from its descriptor's base value; per-unit
/// kinds multiply it by the quantity effect's magnitude; otherwise each
/// master-table property record (kind bit 0x8000) adds 500 per
/// magnitude point, skipping flag-chained continuation records.  The
/// appraiser's effective charisma (effect 0x462 over base +0x0b) above
/// twelve then adjusts the price by (charisma - 24) twelfths - the
/// second subtraction is in the original.
/// C: `parley.c::appraise_item`.
// @c-function appraise_item
pub fn appraise_item(
    game: &GameState,
    services: &mut impl ParleyGameServices,
    actor: Id<Actor>,
    object: Id<Item>,
) -> u32 {
    let item = game.items.get(object);
    let kind = game.item_catalog.kind(item.item_class, item.kind);
    let descriptor = &kind.variants[usize::from(item.variant)];
    let mut appraised_value = (i32::from(descriptor.base_value)) as u32;

    if kind.capabilities.contains(ItemKindCapabilities::COIN) {
        if let Some(quantity) = game.effects.find_by_kind(item.effects, EFFECT_QUANTITY) {
            appraised_value = appraised_value
                .wrapping_mul(i32::from(game.effects.get(quantity).magnitude) as u32);
        }
        return appraised_value;
    }

    let mut cursor = item.effects;
    while let Some(effect) = cursor {
        let record = game.effects.get(effect);
        if record.kind & MASTER_VARIANT_MARK != 0 {
            let property_value =
                i32::from(record.magnitude).wrapping_mul(PROPERTY_VALUE_PER_MAGNITUDE) as u32;
            appraised_value = appraised_value.wrapping_add(property_value);
        }
        cursor = Some(effect);
        while let Some(current) = cursor {
            let record = game.effects.get(current);
            if !record.flags.contains(RECORD_RUN_CONTINUES) {
                break;
            }
            cursor = record.next;
        }
        cursor = cursor.and_then(|current| game.effects.get(current).next);
    }

    let charisma = GameInt::from(game.actors.get(actor).stats.base_stats[STAT_CHARISMA]);
    let adjustment = total_actor_effect(services, game, actor, TAG_CHARISMA, charisma)
        .wrapping_sub(AVERAGE_CHARISMA);
    if adjustment > 0 {
        let signed_multiplier = adjustment.wrapping_sub(AVERAGE_CHARISMA);
        appraised_value = appraised_value.wrapping_add(
            appraised_value.wrapping_mul(i32::from(signed_multiplier) as u32)
                / CHARISMA_PRICE_DIVISOR,
        );
    }
    appraised_value
}

/// Pay an amount out in coins: one class-7 kind-2 item per denomination
/// (variants 3..0 = 1000/100/10/1), its quantity effect (kind 10) set
/// to the coin count, inserted into the actor's pack.
/// C: `parley.c::give_parley_change`.
// @c-function give_parley_change
pub fn give_parley_change(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ParleyGameServices,
    actor: Id<Actor>,
    mut amount: GameInt,
) {
    let mut denomination = COIN_HIGHEST_DENOMINATION;
    let mut denomination_variant = COIN_HIGHEST_VARIANT;
    for _ in 0..COIN_DENOMINATION_COUNT {
        let count = amount / denomination;
        if count != 0 {
            let item = manufacture_item(
                game,
                services,
                ItemManufactureRequest {
                    item_class: COIN_ITEM_CLASS,
                    kind: Some(COIN_ITEM_KIND),
                    variant: Some(denomination_variant),
                    level: COIN_ITEM_LEVEL,
                    enchantment: None,
                    property_group: None,
                },
            )
            .expect("the coin definition must manufacture every denomination");
            if let Some(quantity) = game
                .effects
                .find_by_kind(game.items.get(item).effects, EFFECT_QUANTITY)
            {
                game.effects.get_mut(quantity).magnitude = count;
            }
            let _ = services.insert_inventory_chain(pool, game, actor, item);
        }
        amount = amount.wrapping_sub(count.wrapping_mul(denomination));
        denomination /= COIN_DENOMINATION_DIVISOR;
        denomination_variant = denomination_variant.wrapping_sub(1);
    }
}

/// Gather a creature and every live creature owned by it (its party)
/// into the shared slot array - at most twenty-four - clearing each
/// one's quarry; the slot after the last is zeroed.  Returns the count.
/// C: `parley.c::collect_party`.
// @c-function collect_party
pub fn collect_party(state: &mut ParleyState, game: &mut GameState, leader: Id<Actor>) -> usize {
    state.party_slots.clear();
    state.party_slots.push(leader);
    game.actors.get_mut(leader).quarry = None;
    let mut cursor = game.creature_head;
    while let Some(actor) = cursor {
        let next = game.actors.get(actor).next;
        if game.actors.get(actor).leader == Some(leader) {
            state.party_slots.push(actor);
            game.actors.get_mut(actor).quarry = None;
            if state.party_slots.len() == MAX_PARTY_MEMBERS {
                break;
            }
        }
        cursor = next;
    }
    state.party_slots.len()
}

/// Push a record onto the front of a doubly-linked list.
/// C: `parley.c::prepend_node`.
// @c-function prepend_node
pub fn prepend_node(actors: &mut Arena<Actor>, head: &mut Option<Id<Actor>>, record: Id<Actor>) {
    let old_head = *head;
    actors.get_mut(record).next = old_head;
    actors.get_mut(record).previous = None;
    if let Some(old_head) = old_head {
        actors.get_mut(old_head).previous = Some(record);
    }
    *head = Some(record);
}

/// Unlink a record from a doubly-linked list and clear its links.
/// C: `parley.c::unlink_node_from`.
// @c-function unlink_node_from
pub fn unlink_node_from(
    actors: &mut Arena<Actor>,
    head: &mut Option<Id<Actor>>,
    record: Id<Actor>,
) {
    let next = actors.get(record).next;
    let previous = actors.get(record).previous;
    if *head == Some(record) {
        *head = next;
    }
    if let Some(next) = next {
        actors.get_mut(next).previous = previous;
    }
    if let Some(previous) = previous {
        actors.get_mut(previous).next = next;
    }
    actors.get_mut(record).previous = None;
    actors.get_mut(record).next = None;
}

/// Empty the collected party slots into the transit lists: each record
/// is unlinked from the live-creature chain, detached from its square,
/// pushed onto second_source_head, and its holder records are drained
/// into first_source_head.
/// C: `parley.c::detach_party_for_transit`.
// @c-function detach_party_for_transit
pub fn detach_party_for_transit(
    state: &mut ParleyState,
    game: &mut GameState,
    services: &mut impl ParleyGameServices,
) {
    state.transit_creature_head = None;
    state.transit_event_records.clear();
    let party = state.party_slots.clone();
    for actor in party {
        unlink_node_from(&mut game.actors, &mut game.creature_head, actor);
        detach_actor_from_cell(game, services, actor);
        prepend_node(&mut game.actors, &mut state.transit_creature_head, actor);
        gather_square_records(game, &mut state.transit_event_records, Some(actor));
    }
}

/// Replant the carried party: the first slot record lands on the given
/// square, the rest ring outward around it via place_near_actor, all
/// rejoin the live-creature chain, and the drained holder records are
/// spliced back onto the front of the holders list.
/// C: `parley.c::replant_party`.
// @c-function replant_party
pub fn replant_party(
    state: &mut ParleyState,
    game: &mut GameState,
    services: &mut impl ParleyGameServices,
    row: GameInt,
    column: GameInt,
) {
    let leader = *state
        .party_slots
        .first()
        .expect("replant_party requires a collected party leader");
    let requested = u8::try_from(row)
        .ok()
        .zip(u8::try_from(column).ok())
        .map(|(row, column)| Position::new(row, column));
    place_cell_payload(game, services, requested, leader);
    prepend_node(&mut game.actors, &mut game.creature_head, leader);

    for actor in state.party_slots.iter().copied().skip(1) {
        place_near_actor(game, services, leader, actor);
        prepend_node(&mut game.actors, &mut game.creature_head, actor);
    }

    if !state.transit_event_records.is_empty() {
        state.transit_event_records.append(&mut game.event_queue);
        game.event_queue = std::mem::take(&mut state.transit_event_records);
    }
}

/// Return the index of the first of the fifty-two template strings whose
/// first character matches; falls off the table (52) with no match.
/// C: `parley.c::find_name_template_by_letter`.
// @c-function find_name_template_by_letter
pub fn find_name_template_by_letter(game: &GameState, command: u8) -> usize {
    game.menu_catalog
        .label_templates
        .iter()
        .take(NAME_TEMPLATE_COUNT)
        .position(|text| text.as_bytes().first().copied() == Some(command))
        .unwrap_or(NAME_TEMPLATE_COUNT)
}

fn clone_item_record(pool: &mut PoolState, game: &mut GameState, source: Id<Item>) -> Id<Item> {
    let source_item = game.items.get(source).clone();
    let copy = allocate_item_record(pool, game);
    *game.items.get_mut(copy) = Item {
        next: None,
        previous: None,
        effects: None,
        ..source_item.clone()
    };
    let mut source_effect = source_item.effects;
    while let Some(effect) = source_effect {
        let source_record = game.effects.get(effect).clone();
        let copy_effect = allocate_pool_record(pool, game);
        let old_head = game.items.get(copy).effects;
        *game.effects.get_mut(copy_effect) = EffectRecord {
            next: old_head,
            previous: None,
            ..source_record.clone()
        };
        if let Some(old_head) = old_head {
            game.effects.get_mut(old_head).previous = Some(copy_effect);
        }
        game.items.get_mut(copy).effects = Some(copy_effect);
        source_effect = source_record.next;
    }
    copy
}

fn parse_c_integer(text: &str) -> GameInt {
    let bytes = text.as_bytes();
    let mut index = 0;
    while bytes.get(index).is_some_and(u8::is_ascii_whitespace) {
        index += 1;
    }
    let mut sign = 1_i32;
    match bytes.get(index) {
        Some(b'-') => {
            sign = -1;
            index += 1;
        }
        Some(b'+') => index += 1,
        _ => {}
    }
    let mut value = 0_i32;
    while let Some(digit) = bytes.get(index).copied().filter(u8::is_ascii_digit) {
        value = value.wrapping_mul(10).wrapping_add(i32::from(digit - b'0'));
        index += 1;
    }
    sign.wrapping_mul(value) as GameInt
}

/// Move one chosen item from the source to the recipient: a stacked item
/// (quantity effect, kind 10) may be split by a typed amount, an item in
/// a hand first asks its kind-0x3eb handlers (a nonzero return vetoes
/// letting go), and the hero's side of the exchange is reported.
/// Returns the item handed over, or null.
/// C: `parley.c::exchange_object`.
// @c-function exchange_object
pub fn exchange_object(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ParleyGameServices,
    source: Id<Actor>,
    recipient: Id<Actor>,
) -> Option<Id<Item>> {
    let mut item = services.select_applicable_object(game, source)?;
    let mut remainder = 0;
    let mut amount = 1;
    if let Some(quantity) = game
        .effects
        .find_by_kind(game.items.get(item).effects, EFFECT_QUANTITY)
    {
        let maximum = game.effects.get(quantity).magnitude;
        if maximum > 1 {
            services.write_message_line(&format!("How many? [0 - {maximum}] "));
            amount = parse_c_integer(&services.read_text_input());
        }
        if amount == 0 {
            return None;
        }
        if amount < maximum {
            remainder = maximum.wrapping_sub(amount);
        }
    }

    let (right_hand, left_hand) = game
        .actors
        .get(source)
        .equipment
        .as_ref()
        .map(|equipment| (equipment.right_hand(), equipment.left_hand()))
        .unwrap_or((None, None));
    if right_hand == Some(item)
        && services.item_effects_handle(game, item, TAG_FASTENED_ITEM, source)
    {
        return None;
    }
    if left_hand == Some(item)
        && right_hand != Some(item)
        && services.item_effects_handle(game, item, TAG_FASTENED_ITEM, source)
    {
        return None;
    }
    let not_in_hands = right_hand != Some(item) && left_hand != Some(item);

    if remainder != 0 {
        let copy = clone_item_record(pool, game, item);
        let original_quantity = game
            .effects
            .find_by_kind(game.items.get(item).effects, EFFECT_QUANTITY)
            .expect("a split stack retains its quantity effect");
        game.effects.get_mut(original_quantity).magnitude = remainder;
        let copy_quantity = game
            .effects
            .find_by_kind(game.items.get(copy).effects, EFFECT_QUANTITY)
            .expect("a cloned stack retains its quantity effect");
        game.effects.get_mut(copy_quantity).magnitude = amount;
        item = copy;
    } else if not_in_hands {
        services.unlink_inventory_chain(game, source, item);
    } else if let Some(equipment) = game.actors.get_mut(source).equipment.as_mut() {
        if equipment.right_hand() == Some(item) {
            equipment.set_right_hand(None);
        }
        if equipment.left_hand() == Some(item) {
            equipment.set_left_hand(None);
        }
    }

    if services.insert_inventory_chain(pool, game, recipient, item) {
        services.write_message_line(EXCHANGE_ABORTED);
        return None;
    }

    let message = if game.hero == Some(recipient) {
        Some(format!(
            "you take a{}",
            format_item_display_name(game, services, item)
        ))
    } else if game.hero == Some(source) {
        Some(format!(
            "you give a{}",
            format_item_display_name(game, services, item)
        ))
    } else {
        None
    };
    if let Some(message) = message {
        services.write_message_line(&message);
    }
    Some(item)
}

/// Pad the string with spaces through one complete display line.
/// C: `parley.c::pad_line_to_forty`.
// @c-function pad_line_to_forty
pub fn pad_line_to_forty(text: &mut String) {
    while text.len() < TEXT_LINE_COLUMNS {
        text.push(' ');
    }
}

/// Claim the shared far buffer: try 32000 bytes and halve on failure;
/// under a thousand bytes the "gb1" failure is reported.  The cursor
/// starts at the base and the ready flag is cleared.
/// C: `parley.c::allocate_shared_far_buffer`.
// @c-function allocate_shared_far_buffer
pub fn allocate_shared_far_buffer(state: &mut ParleyState, services: &mut impl ParleyGameServices) {
    loop {
        if let Some(buffer) = services.try_allocate_shared_buffer(state.shared_buffer_size) {
            state.shared_buffer = buffer;
            state.shared_buffer_cursor = 0;
            state.shared_buffer_ready = false;
            return;
        }
        state.shared_buffer_size /= BUFFER_RETRY_DIVISOR;
        if state.shared_buffer_size < MINIMUM_SHARED_BUFFER_BYTES {
            services.report_cell_group_failure(BUFFER_FAILURE_CODE);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::cellrm::{ActorDisplayStyle, RenderedGlyph};
    use crate::model::{
        test_catalog_slice, test_catalog_text, test_item_classes, ActorStats, Dice, EffectFlags,
        EquipmentSlots, ItemCatalog, ItemKind, ItemVariant, MapGrid,
    };
    use crate::platform::{KeyInput, MessageSink, RandomSource};
    use std::collections::VecDeque;

    #[derive(Default)]
    struct TestServices {
        random: VecDeque<GameInt>,
        messages: Vec<String>,
        sounds: Vec<SoundEffect>,
        visible: bool,
        pace: u16,
        allocations_to_fail: usize,
    }

    impl RandomSource for TestServices {
        fn random_below(&mut self, _upper: GameInt) -> GameInt {
            self.random.pop_front().unwrap_or(1)
        }
    }

    impl MessageSink for TestServices {
        fn write_message_line(&mut self, text: &str) {
            self.messages.push(text.to_owned());
        }
    }

    impl KeyInput for TestServices {
        fn read_key_code(&mut self) -> u16 {
            u16::from(b'\r')
        }
    }

    impl SoundSink for TestServices {
        fn play_sound_effect(&mut self, effect: SoundEffect) {
            self.sounds.push(effect);
        }
    }

    impl CellGameServices for TestServices {
        fn run_item_tag(&mut self, _game: &mut GameState, _item: Id<Item>, _tag: GameWord) {}

        fn run_actor_tag(&mut self, _game: &mut GameState, _actor: Id<Actor>, _tag: GameWord) {}

        fn run_effect_tag(
            &mut self,
            _game: &mut GameState,
            _effects: Option<Id<EffectRecord>>,
            _tag: GameWord,
            _actor: Id<Actor>,
        ) {
        }

        fn actor_is_visible_from(
            &mut self,
            _game: &GameState,
            _viewer: Position,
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
            let position = position.unwrap_or_default();
            game.items.get_mut(item).row = position.row;
            game.items.get_mut(item).column = position.column;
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
            _game: &GameState,
            _item: Id<Item>,
            _effect: Id<EffectRecord>,
        ) -> String {
            "corpse".to_owned()
        }

        fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
            game.actors.get(actor).name.clone()
        }

        fn apply_poison(
            &mut self,
            _game: &mut GameState,
            _actor: Id<Actor>,
            _effect: EffectRecord,
        ) {
        }

        fn roll_dice_total(&mut self, base: GameInt, _count: GameInt, _faces: GameInt) -> GameInt {
            base
        }
    }

    impl ParleyGameServices for TestServices {
        fn total_actor_effect(
            &mut self,
            _game: &GameState,
            _actor: Id<Actor>,
            _effect_or_tag: GameWord,
            base: GameInt,
        ) -> GameInt {
            base
        }

        fn dispatch_to_hit_handler(
            &mut self,
            _game: &mut GameState,
            _target: Id<Actor>,
            _effect: Id<EffectRecord>,
            running_to_hit: GameInt,
        ) -> GameInt {
            running_to_hit + 1
        }

        fn pace_after_effects(&mut self, _game: &GameState, _actor: Id<Actor>) -> u16 {
            self.pace
        }

        fn describe_related_owner(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
            game.actors.get(actor).name.clone()
        }

        fn select_applicable_object(
            &mut self,
            _game: &mut GameState,
            _actor: Id<Actor>,
        ) -> Option<Id<Item>> {
            None
        }

        fn item_effects_handle(
            &mut self,
            _game: &mut GameState,
            _item: Id<Item>,
            _tag: GameWord,
            _target: Id<Actor>,
        ) -> bool {
            false
        }

        fn insert_inventory_chain(
            &mut self,
            _pool: &mut PoolState,
            game: &mut GameState,
            actor: Id<Actor>,
            item: Id<Item>,
        ) -> bool {
            game.actors.get_mut(actor).inventory = Some(item);
            false
        }

        fn unlink_inventory_chain(
            &mut self,
            game: &mut GameState,
            actor: Id<Actor>,
            item: Id<Item>,
        ) {
            if game.actors.get(actor).inventory == Some(item) {
                game.actors.get_mut(actor).inventory = game.items.get(item).next;
            }
            game.items.get_mut(item).next = None;
            game.items.get_mut(item).previous = None;
        }

        fn read_text_input(&mut self) -> String {
            String::new()
        }

        fn try_allocate_shared_buffer(&mut self, size: usize) -> Option<Vec<u8>> {
            if self.allocations_to_fail > 0 {
                self.allocations_to_fail -= 1;
                None
            } else {
                Some(vec![0; size])
            }
        }

        fn report_cell_group_failure(&mut self, code: &str) -> ! {
            panic!("fatal cell-group failure: {code}")
        }
    }

    fn game_with_item_kind(capabilities: ItemKindCapabilities, base_value: GameInt) -> GameState {
        GameState {
            map: MapGrid::new(66, 66),
            item_catalog: ItemCatalog {
                class_tables: test_item_classes(vec![vec![ItemKind {
                    name: "test item",
                    capabilities,
                    variants: test_catalog_slice(vec![ItemVariant {
                        name: "test item",
                        base_value,
                        primary_dice: Dice {
                            base: 2,
                            count: 1,
                            faces: 6,
                        },
                        ..ItemVariant::default()
                    }]),
                    ..ItemKind::default()
                }]]),
                ..ItemCatalog::default()
            },
            ..GameState::default()
        }
    }

    #[test]
    fn attack_roll_wakes_target_and_reports_visible_hit() {
        let mut game = game_with_item_kind(ItemKindCapabilities::NONE, 10);
        let attacker = game.actors.insert(Actor {
            name: "hero".to_owned(),
            position: Position::new(10, 10),
            ..Actor::default()
        });
        let helpless = game.effects.insert(EffectRecord {
            kind: EFFECT_HELPLESS_PRIMARY,
            ..EffectRecord::default()
        });
        let target = game.actors.insert(Actor {
            name: "ogre".to_owned(),
            effects: Some(helpless),
            position: Position::new(11, 10),
            state_flags: crate::model::ActorStateFlags(ActorStateFlags::ASLEEP),
            stored_moves: 3,
            ..Actor::default()
        });
        game.hero = Some(attacker);
        let mut services = TestServices {
            random: [50].into(),
            visible: true,
            pace: 10,
            ..TestServices::default()
        };

        assert!(resolve_actor_attack(
            &mut game,
            &mut services,
            attacker,
            target
        ));
        assert_eq!(services.sounds, [SoundEffect::HissHighRandom]);
        assert_eq!(services.messages, ["you hit the ogre!"]);
        assert_eq!(game.actors.get(target).quarry, Some(attacker));
        assert_eq!(game.actors.get(target).stored_moves, 9);
        assert!(game
            .actors
            .get(target)
            .state_flags
            .contains(ActorStateFlags::HUNTING));
    }

    #[test]
    fn speed_tier_uses_last_distinct_hand() {
        let mut game = game_with_item_kind(ItemKindCapabilities::NONE, 10);
        let right = game.items.insert(Item {
            grade: 4,
            ..Item::default()
        });
        let left = game.items.insert(Item {
            grade: 20,
            ..Item::default()
        });
        let mut equipment = EquipmentSlots::default();
        equipment.set_right_hand(Some(right));
        equipment.set_left_hand(Some(left));
        let actor = game.actors.insert(Actor {
            stats: ActorStats {
                base_stats: [10, 25, 0, 0, 0, 0],
                ..ActorStats::default()
            },
            equipment: Some(equipment),
            ..Actor::default()
        });
        assert_eq!(
            attack_speed_tier(&game, &mut TestServices::default(), actor),
            3
        );
    }

    #[test]
    fn appraisal_uses_semantic_coin_role_and_property_records() {
        let mut game = game_with_item_kind(ItemKindCapabilities::NONE, 100);
        let actor = game.actors.insert(Actor {
            stats: ActorStats {
                base_stats: [0, 0, 0, 0, 0, 12],
                ..ActorStats::default()
            },
            ..Actor::default()
        });
        let property = game.effects.insert(EffectRecord {
            kind: MASTER_VARIANT_MARK | 7,
            magnitude: 2,
            ..EffectRecord::default()
        });
        let item = game.items.insert(Item {
            effects: Some(property),
            ..Item::default()
        });
        let mut services = TestServices::default();
        assert_eq!(appraise_item(&game, &mut services, actor, item), 1_100);

        game.item_catalog = game_with_item_kind(ItemKindCapabilities::COIN, 10).item_catalog;
        let quantity = game.effects.insert(EffectRecord {
            kind: EFFECT_QUANTITY,
            magnitude: 23,
            ..EffectRecord::default()
        });
        game.items.get_mut(item).effects = Some(quantity);
        assert_eq!(appraise_item(&game, &mut services, actor, item), 230);
    }

    #[test]
    fn gather_and_list_helpers_preserve_head_order() {
        let mut game = GameState::default();
        let leader = game.actors.insert(Actor::default());
        let follower = game.actors.insert(Actor {
            leader: Some(leader),
            ..Actor::default()
        });
        prepend_node(&mut game.actors, &mut game.creature_head, leader);
        prepend_node(&mut game.actors, &mut game.creature_head, follower);
        let item = game.items.insert(Item::default());
        game.actors.get_mut(leader).inventory = Some(item);
        let actor_event = game.event_records.insert(EventRecord {
            held_actor: Some(leader),
            ..EventRecord::default()
        });
        let item_event = game.event_records.insert(EventRecord {
            held_item: Some(item),
            ..EventRecord::default()
        });
        game.event_queue = vec![actor_event, item_event];
        let mut output = Vec::new();
        gather_square_records(&mut game, &mut output, Some(leader));
        assert_eq!(output, [item_event, actor_event]);
        assert!(game.event_queue.is_empty());

        let mut state = ParleyState::default();
        assert_eq!(collect_party(&mut state, &mut game, leader), 2);
        assert_eq!(state.party_slots, [leader, follower]);
        unlink_node_from(&mut game.actors, &mut game.creature_head, follower);
        assert_eq!(game.creature_head, Some(leader));
    }

    #[test]
    fn text_and_buffer_helpers_preserve_limits() {
        let mut game = GameState::default();
        game.menu_catalog.label_templates = test_catalog_slice(
            (b'A'..=b'Z')
                .chain(b'a'..=b'z')
                .map(|letter| test_catalog_text(char::from(letter).to_string()))
                .collect(),
        );
        assert_eq!(find_name_template_by_letter(&game, b'c'), 28);
        assert_eq!(find_name_template_by_letter(&game, b'?'), 52);

        let mut line = "status".to_owned();
        pad_line_to_forty(&mut line);
        assert_eq!(line.len(), 40);

        let mut state = ParleyState::default();
        let mut services = TestServices {
            allocations_to_fail: 2,
            ..TestServices::default()
        };
        allocate_shared_far_buffer(&mut state, &mut services);
        assert_eq!(state.shared_buffer_size, 8_000);
        assert_eq!(state.shared_buffer.len(), 8_000);
        assert!(!state.shared_buffer_ready);
    }

    #[test]
    fn to_hit_handler_walk_uses_each_matching_record() {
        let mut game = GameState::default();
        let target = game.actors.insert(Actor::default());
        let second = game.effects.insert(EffectRecord {
            kind: TAG_TO_HIT_BONUS,
            handler: 2,
            ..EffectRecord::default()
        });
        let first = game.effects.insert(EffectRecord {
            next: Some(second),
            kind: TAG_TO_HIT_BONUS,
            handler: 1,
            ..EffectRecord::default()
        });
        game.effects.get_mut(second).previous = Some(first);
        let owner = game.items.insert(Item {
            effects: Some(first),
            ..Item::default()
        });
        let mut services = TestServices {
            random: [1].into(),
            ..TestServices::default()
        };
        assert_eq!(
            run_to_hit_handlers(&mut game, &mut services, target, owner, 5),
            9
        );
        assert_eq!(services.sounds, [SoundEffect::HissHighRandom]);
        assert!(EffectFlags(RECORD_RUN_CONTINUES).contains(RECORD_RUN_CONTINUES));
    }
}
