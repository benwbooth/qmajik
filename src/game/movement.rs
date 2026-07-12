use crate::game::combat::{
    resolve_attack_turn_delay_divisor, AttackTurnDelayDivisorOutcome, AttackTurnDelayLoadout,
};
use crate::game::direction::Direction;
use crate::game::sound::{
    OriginalSoundEffect, CURRENT_ACTOR_OCCUPIED_ACTOR_HIT_SOUND_SELECTOR,
    CURRENT_ACTOR_SUCCESSFUL_STEP_SOUND_SELECTOR, CURRENT_ACTOR_WALL_DIGGING_SOUND_SELECTOR,
    SPECIAL_TERRAIN_SLIDE_SOUND_SELECTOR,
};

pub const DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN: i16 = 1;
pub const DIRECTIONAL_ACTOR_MOVEMENT_ATTEMPT_COUNT: usize = 7;
pub const DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN: i16 = 0;
pub const DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN: i16 = 1;
/// Actor status byte `+0x30` bit checked at direct-movement entry `127b:0c00`.
pub const ACTOR_STATUS_SPECIAL_TERRAIN_MOVEMENT: u8 = 0x10;
/// Actor status byte `+0x30` bit checked by the airborne push-off branch.
pub const ACTOR_STATUS_AIRBORNE_NEEDS_PUSH_OFF: u8 = 0x20;
/// Actor status byte `+0x30` bit checked by the standing tile-trap branch.
pub const ACTOR_STATUS_STUCK_IN_TILE_TRAP: u8 = 0x40;
/// Actor state byte `+2d` bit used by target selection and spellcast wakeups.
pub const ACTOR_FLAG_PENDING_TARGET_PROMPT: u8 = 0x04;
pub const ACTOR_FLAG_SPELLCAST_INTERRUPTIBLE_WHEN_BUMPED: u8 = ACTOR_FLAG_PENDING_TARGET_PROMPT;
pub const WALL_TERRAIN_WORD6: u16 = 3;
pub const HARD_WALL_TERRAIN_WORD6: u16 = 8;
pub const WALL_ENTRY_EFFECT_CODE: u16 = 0x87;
pub const ACTOR_TILE_ENTRY_BLOCKING_OBJECT_EFFECT_CODE: u16 = 0x045c;
pub const ACTOR_TILE_ENTRY_X_MIN: i16 = 1;
pub const ACTOR_TILE_ENTRY_X_MAX: i16 = 0x63;
pub const ACTOR_TILE_ENTRY_Y_MIN: i16 = 1;
pub const ACTOR_TILE_ENTRY_Y_MAX: i16 = 0x31;
pub const PIT_TRAP_EFFECT_CODE: u16 = 0x0082;
pub const WEB_TRAP_EFFECT_CODE: u16 = 0x0093;
pub const WEB_TRAP_ESCAPE_STRENGTH_DIVISOR: i16 = 6;
pub const WEB_TRAP_ESCAPE_MARGIN_THRESHOLD: i16 = 17;
pub const WEB_TRAP_STUCK_TURN_CALLBACK_SELECTOR: u16 = 0x0096;
pub const WEB_TRAP_STUCK_TURN_MODE: u16 = 0x0040;
pub const WEB_TRAP_STUCK_TURN_DELAY_MULTIPLIER: u16 = 0x0032;
pub const PHYSICAL_CAPACITY_EFFECT_SCORE_CODE: u16 = 0x0406;
pub const WALL_DIGGING_EFFECT_SCORE_CODE: u16 = PHYSICAL_CAPACITY_EFFECT_SCORE_CODE;
pub const CARRIED_LOAD_EFFECT_SCORE_CODE: u16 = 0x0407;
pub const ITEM_WEIGHT_EFFECT_CODE: u16 = 0x000a;
pub const EQUIPMENT_LOAD_SLOT_COUNT: usize = 16;
/// Cap applied to rolled actor attributes at creation (`cmp al,0x1e; ja -> 30`).
pub const ATTRIBUTE_MAX: u8 = 0x1e;

/// Byte offsets within the runtime actor record (player and creatures share this
/// layout; distinct from the descriptor template and the item record). Profiled
/// from code against the current-player anchor `4057:0143/0145`; see the actor
/// field map in docs/decompilation-map.md. Names are evidence-based — stats whose
/// exact attribute is not yet proven keep a role-descriptive name, not a guess.
pub mod actor_offsets {
    /// Far pointer: actor effect list head (active effects + granted properties).
    pub const EFFECT_LIST_HEAD: usize = 0x08;
    /// Far pointer: carried-inventory list head (`2f514` head-holder unlink).
    pub const CARRIED_INVENTORY_HEAD: usize = 0x18;
    /// Far pointer: equipped loadout list head.
    pub const LOADOUT_HEAD: usize = 0x1c;
    /// Actor type / species id. Branched on (`==0x07`, `==0x11`, ...) to choose the
    /// [`SPRITE_INDEX`] and type-specific behavior; not a numeric stat.
    pub const ACTOR_TYPE: usize = 0x26;
    /// Type sub-flag/variant (checked `== 0` alongside [`ACTOR_TYPE`]).
    pub const ACTOR_TYPE_VARIANT: usize = 0x27;
    /// Rolled actor attribute, added to an effect score as the save/resistance
    /// term (`24b5d`). Generated at creation as `one_to_inclusive(4) + base - 1`
    /// (`1d4 + template base`) clamped to max [`ATTRIBUTE_MAX`] (30); a fixed
    /// `base` is used for non-random actors (`+0x27 == 0`).
    pub const SAVE_STAT: usize = 0x28;
    /// Rolled actor attribute (same `1d4 + base`, max-30 generation as
    /// [`SAVE_STAT`]); scales periodic-drain damage (`2e355`,
    /// `damage = potency * magnitude / 1000`).
    pub const POTENCY_STAT: usize = 0x2a;
    /// Map position X (drives tile indexing `x * 0x190`).
    pub const POSITION_X: usize = 0x2b;
    /// Map position Y.
    pub const POSITION_Y: usize = 0x2c;
    /// State/flag byte (`+0x2d`; see the `ACTOR_FLAG_*` constants above).
    pub const STATE_FLAGS_2D: usize = 0x2d;
    /// Sprite/glyph index for map rendering; set from [`ACTOR_TYPE`]
    /// (e.g. type 7 → `0x49`, else `0x46`).
    pub const SPRITE_INDEX: usize = 0x2e;
    /// Status flags byte (`+0x30`): `& 0x04` current-actor notice, `& 0x10`
    /// hand-item command block / direct-movement special-terrain branch, `& 0x20`
    /// airborne push-off, `& 0x40` stuck in tile trap.
    pub const STATUS_FLAGS_30: usize = 0x30;
}
pub const ENCUMBRANCE_CAPACITY_MULTIPLIER: u16 = 10;
pub const ENCUMBRANCE_CAPACITY_BASE: u16 = 50;
pub const WALL_DIGGING_CHANCE_ROLL_LIMIT: u16 = 100;
pub const WALL_DIGGING_TOOL_READY_STATE: u8 = 3;
pub const BLOCKED_DESTINATION_OBJECT_EFFECT_CODE: u16 = 0x03ed;
pub const SUCCESSFUL_MOVEMENT_DESTINATION_OBJECT_MODE: u16 = 1;
pub const OCCUPIED_ACTOR_REACTION_ROLL_LIMIT: u16 = 10;
pub const OCCUPIED_ACTOR_CONTROL_RESET_ROLL_MAX_EXCLUSIVE: u16 = 7;
pub const SPECIAL_TERRAIN_SLIDE_MAX_TRACE_ADVANCES: usize = 4;
pub const SPECIAL_TERRAIN_SLIDE_RANDOM_EVENT_ROLL_LIMIT: u16 = 20;
pub const SPECIAL_TERRAIN_SLIDE_LOW_ROLL_MAX_EXCLUSIVE: u16 = 11;
pub const SPECIAL_TERRAIN_SLIDE_OBJECT_INTERACTION_MODE: u16 =
    SUCCESSFUL_MOVEMENT_DESTINATION_OBJECT_MODE;
pub const ACTOR_TURN_UPKEEP_DISABLED_FLAG_2D: u8 = 0x80;
pub const ACTOR_TURN_UPKEEP_RECOVERY_ROLL_LIMIT: u16 = 20;
pub const ACTOR_TURN_UPKEEP_RECOVERY_MAX_EXCLUSIVE: u16 = 11;
pub const ACTOR_TURN_UPKEEP_RECOVERY_DIVISOR: i16 = 6;
pub const ACTOR_TURN_UPKEEP_TIREDNESS_EFFECT_CODE: u16 = 0x0097;
pub const ACTOR_MOVEMENT_TURN_DELAY_EFFECT_CODE: u16 = 0x0418;
pub const ACTOR_MOVEMENT_TURN_DELAY_MINIMUM: u16 = 1;
pub const CURRENT_ACTOR_MOVEMENT_TURN_DELAY_MINIMUM: u16 = 2;
pub const ACTOR_EFFECTIVE_POSITION_ACTIVE_TARGET_DOS_RETURN: i16 = 1;
pub const ACTOR_EFFECTIVE_POSITION_ACTOR_TILE_DOS_RETURN: i16 = 0;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorMapPosition {
    pub x: i16,
    pub y: i16,
}

impl ActorMapPosition {
    pub const fn new(x: i16, y: i16) -> Self {
        Self { x, y }
    }
}

/// Keypad center direction rerolled by the random-step helper `05dc8`.
pub const RANDOM_STEP_CENTER_DIRECTION: u16 = 5;
pub const RANDOM_STEP_NO_MOVE_DOS_RETURN: i16 = 0;
pub const RANDOM_STEP_MOVEMENT_DOS_RETURN: i16 = 1;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RandomStepDirectMovementCall {
    pub keypad_direction: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RandomStepMovementPlan {
    pub direct_movement_call: Option<RandomStepDirectMovementCall>,
    pub dos_return: i16,
}

/// Actor status flag `+0x2d & 0x02` selecting the branch of `055f9`.
pub const ACTOR_FLAGGED_UPDATE_FLAG: u16 = 0x0002;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorFlaggedUpdateDecision {
    /// Flag `+0x2d & 0x02` set: run the flag-set action (`0x4c8b`), charge the
    /// movement turn-delay cost into the actor turn-delay accumulator `+0x24`,
    /// and return `0`.
    ChargeTurnDelay {
        turn_delay_cost: i16,
        accumulated_turn_delay: u16,
    },
    /// Flag clear: prepare (`0x4c8b`) only when the actor has no linked entity
    /// (`+0x10/+0x12` null), then run the linked-entity action (`0f48:23af`) and
    /// return its result.
    LinkedEntityAction { needs_prep: bool },
}

/// Translation of the flag-gated actor update `055f9`. When the actor status flag
/// byte `+0x2d` has bit `0x02` set it charges the movement turn-delay cost
/// (`2bd6:2237`, supplied here) into the accumulator `+0x24` with wrapping and
/// returns the charge branch. Otherwise it selects the linked-entity branch,
/// preparing first only when the actor lacks a linked entity (`+0x10/+0x12`
/// null). The `0x4c8b` and `0f48:23af` actions are boundaries named by the plan.
pub fn plan_actor_flagged_update(
    flags_2d: u16,
    turn_delay_before: u16,
    turn_delay_cost: i16,
    has_linked_entity: bool,
) -> ActorFlaggedUpdateDecision {
    if flags_2d & ACTOR_FLAGGED_UPDATE_FLAG != 0 {
        ActorFlaggedUpdateDecision::ChargeTurnDelay {
            turn_delay_cost,
            accumulated_turn_delay: turn_delay_before.wrapping_add(turn_delay_cost as u16),
        }
    } else {
        ActorFlaggedUpdateDecision::LinkedEntityAction {
            needs_prep: !has_linked_entity,
        }
    }
}

/// Translation of the random-step helper `05dc8`. When `should_move` is false it
/// returns DOS `0` without moving. Otherwise it rolls a keypad direction
/// `one_to_inclusive(9)` (`07a53`), rerolling while the result is the center
/// direction `5`, calls direct actor movement `127b:0c00` with that direction,
/// and then forces DOS return `1` regardless of the movement call's return.
/// `roll_1_to_9` supplies successive `1..=9` rolls.
pub fn plan_random_step_movement(
    should_move: bool,
    mut roll_1_to_9: impl FnMut() -> u16,
) -> RandomStepMovementPlan {
    if !should_move {
        return RandomStepMovementPlan {
            direct_movement_call: None,
            dos_return: RANDOM_STEP_NO_MOVE_DOS_RETURN,
        };
    }

    loop {
        let direction = roll_1_to_9();
        if direction != RANDOM_STEP_CENTER_DIRECTION {
            return RandomStepMovementPlan {
                direct_movement_call: Some(RandomStepDirectMovementCall {
                    keypad_direction: direction,
                }),
                dos_return: RANDOM_STEP_MOVEMENT_DOS_RETURN,
            };
        }
    }
}

/// Burst length base added to `one_to_inclusive(5)` in the directional burst
/// helper `08b1e` (`6..=10` steps of length).
pub const DIRECTIONAL_BURST_COUNT_BASE: u16 = 5;
/// Number of remapped direction applications in `08b1e` (`di < 4`).
pub const DIRECTIONAL_BURST_STEP_COUNT: usize = 4;

/// Segment `4057:+0x38` keypad remapping table used by `08b1e`: each entry is a
/// word at `+0x38 + dir*4`. Two successive lookups rotate the keypad direction
/// between burst steps.
pub const DIRECTIONAL_BURST_REMAP: [u16; 10] = [0, 2, 3, 6, 1, 5, 9, 4, 7, 8];

/// One double-lookup through [`DIRECTIONAL_BURST_REMAP`] as in `08b1e`.
pub fn remap_directional_burst_keypad(direction: u16) -> u16 {
    let mid = DIRECTIONAL_BURST_REMAP
        .get(direction as usize)
        .copied()
        .unwrap_or(0);
    DIRECTIONAL_BURST_REMAP
        .get(mid as usize)
        .copied()
        .unwrap_or(0)
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct RandomDirectionalBurstPlan {
    /// `one_to(5) + 5` length argument passed to each step helper.
    pub burst_length: u16,
    /// The four keypad directions applied in order (initial + three remaps).
    pub step_directions: [u16; DIRECTIONAL_BURST_STEP_COUNT],
}

/// Translation of the random directional burst planner `08b1e`. Rolls a burst
/// length `one_to_inclusive(5) + 5`, picks a non-center keypad direction
/// `one_to_inclusive(9)` (rerolling `5`), then plans four step applications
/// remapping the direction through [`DIRECTIONAL_BURST_REMAP`] between steps.
/// The per-step action (`074e:16ea`) and the trailing spawn (`0d01:172c`) are
/// boundaries named by the plan.
pub fn plan_random_directional_burst(
    mut roll_1_to_5: impl FnMut() -> u16,
    mut roll_1_to_9: impl FnMut() -> u16,
) -> RandomDirectionalBurstPlan {
    let burst_length = roll_1_to_5().wrapping_add(DIRECTIONAL_BURST_COUNT_BASE);
    let mut direction = loop {
        let d = roll_1_to_9();
        if d != RANDOM_STEP_CENTER_DIRECTION {
            break d;
        }
    };
    let mut step_directions = [0u16; DIRECTIONAL_BURST_STEP_COUNT];
    for slot in &mut step_directions {
        *slot = direction;
        direction = remap_directional_burst_keypad(direction);
    }
    RandomDirectionalBurstPlan {
        burst_length,
        step_directions,
    }
}

/// Actor / paired-record sentinel bits used by the early gate of `06bf2`.
pub const PAIRED_RECORD_ACTOR_HIDDEN_FLAG: u16 = 0x0080;
pub const PAIRED_RECORD_ARG_SENTINEL: u16 = 0x0080;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PairedRecordSentinelGate {
    /// Actor `+0x2d & 0x80`, null arg, or arg `+0xc == 0x80` → DOS return `1`.
    EarlyReturn,
    /// Continue into the `06bf2` body.
    Continue,
}

/// Translation of the early sentinel gate of `06bf2`: returns
/// [`PairedRecordSentinelGate::EarlyReturn`] when the actor is hidden
/// (`+0x2d & 0x80`), the paired record far pointer is null, or the paired
/// record's `+0xc` word equals the `0x80` sentinel.
pub fn plan_paired_record_sentinel_gate(
    actor_flags_2d: u16,
    has_paired_record: bool,
    paired_word_0c: u16,
) -> PairedRecordSentinelGate {
    if actor_flags_2d & PAIRED_RECORD_ACTOR_HIDDEN_FLAG != 0 {
        return PairedRecordSentinelGate::EarlyReturn;
    }
    if !has_paired_record {
        return PairedRecordSentinelGate::EarlyReturn;
    }
    if paired_word_0c == PAIRED_RECORD_ARG_SENTINEL {
        return PairedRecordSentinelGate::EarlyReturn;
    }
    PairedRecordSentinelGate::Continue
}

/// Proximity radius used by the early gate of `04c8b`:
/// `radius = actor.byte_28 / 2 + 10`, then require
/// `dx² + dy² < radius²` (unsigned 16-bit muls, signed compare of products).
pub fn actor_proximity_radius(byte_28: u8) -> u16 {
    (u16::from(byte_28) / 2).wrapping_add(10)
}

/// Translation of the early proximity gate of `04c8b`: skip when flag
/// `actor[+0x30] & 1` is set, or when squared distance from the player
/// (`4057:0x143` object `+0x2b/+0x2c`) to the actor is `>= radius²`.
/// Returns `true` when the routine should continue past the gate.
pub fn actor_proximity_gate(
    actor_flag_30: u8,
    actor_byte_28: u8,
    actor_x: u8,
    actor_y: u8,
    player_x: u8,
    player_y: u8,
) -> bool {
    if actor_flag_30 & 1 != 0 {
        return false;
    }
    let radius = actor_proximity_radius(actor_byte_28);
    let dx = i16::from(player_x).wrapping_sub(i16::from(actor_x));
    let dy = i16::from(player_y).wrapping_sub(i16::from(actor_y));
    // DOS uses unsigned `mul` and keeps only AX (low 16) of each square, then
    // `add si,ax` (wrapping) and signed `cmp ax,si; jg`.
    let dx_u = dx as u16;
    let dy_u = dy as u16;
    let dist_sq = dx_u
        .wrapping_mul(dx_u)
        .wrapping_add(dy_u.wrapping_mul(dy_u));
    let rad_sq = radius.wrapping_mul(radius);
    (rad_sq as i16) > (dist_sq as i16)
}

/// Wake attempt chosen by the body of asleep perception `04c8b` after the
/// proximity gate. Feature-object / LOS probes (`0x98` lookups) are deferred
/// to the caller; this returns which wake branch DOS would take from the
/// distance and RNG rolls alone.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AsleepWakeAttempt {
    /// `one_to(0x28) < 2` and `dist_sq <= 0x64` while asleep — near random wake.
    RandomNear,
    /// Else `dist_sq <= 9` while asleep — close LOS wake path.
    CloseLos,
    /// No wake this tick.
    None,
}

/// Translation of the wake-branch picker of `04c8b` (after
/// [`actor_proximity_gate`]). `dist_sq` is the unsigned low-16 squared distance
/// already computed for the proximity compare; `roll_one_to_40` is
/// `one_to(0x28)`. Requires the actor asleep bit (`+0x2d & 2`).
pub fn plan_asleep_wake_attempt(
    actor_asleep: bool,
    dist_sq: u16,
    roll_one_to_40: u16,
) -> AsleepWakeAttempt {
    if !actor_asleep {
        return AsleepWakeAttempt::None;
    }
    if roll_one_to_40 < 2 && (dist_sq as i16) <= 0x64 {
        return AsleepWakeAttempt::RandomNear;
    }
    if (dist_sq as i16) <= 9 {
        return AsleepWakeAttempt::CloseLos;
    }
    AsleepWakeAttempt::None
}

/// Outcome of the target-position resolve helper `13f5a`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ResolveTargetPosition {
    /// Forwarded to the player-path helper (`1bbc:048e`).
    ForwardToPlayerPath,
    /// Wrote linked-object `+0x2b/+0x2c` into the out slots; DOS return `1`.
    FromLinkedObject { x: u16, y: u16 },
    /// Wrote the actor's own `+0x2b/+0x2c`; DOS return `0`.
    FromActor { x: u16, y: u16 },
}

/// Translation of the target-position resolve helper `13f5a`.
///
/// When the actor far pointer equals the player (`4057:0x143/0x145`), or the
/// actor has a non-null `+0xc/+0xe` pair with `+0x2d & 4`, the body forwards to
/// the player-path helper. Else if `+0x10/+0x12` is non-null, copy that linked
/// object's map bytes; otherwise copy the actor's own map bytes.
pub fn resolve_target_position(
    is_player: bool,
    has_path_pair: bool,
    flag_2d: u8,
    linked_object: Option<(u8, u8)>,
    actor_x: u8,
    actor_y: u8,
) -> ResolveTargetPosition {
    if is_player || (has_path_pair && flag_2d & 4 != 0) {
        return ResolveTargetPosition::ForwardToPlayerPath;
    }
    if let Some((x, y)) = linked_object {
        return ResolveTargetPosition::FromLinkedObject {
            x: u16::from(x),
            y: u16::from(y),
        };
    }
    ResolveTargetPosition::FromActor {
        x: u16::from(actor_x),
        y: u16::from(actor_y),
    }
}

/// Player-match message gate of `22b22`: when the actor is the player and
/// `one_to(0xa) < 6`, the routine emits the item message before the shared
/// cleanup. Returns whether that message path should run.
pub fn player_match_message_gate(is_player: bool, roll_1_to_a: u16) -> bool {
    is_player && roll_1_to_a < 6
}

/// Early abort / continue gate of `230af`: `one_to(0x14) < 2` → continue into
/// the body (return `1` at the end); otherwise abort with DOS return `0`.
pub fn actor_action_roll_continues(roll_1_to_14: u16) -> bool {
    roll_1_to_14 < 2
}

/// Item type words checked by the early gate of `27af1`.
pub const ITEM_EFFECT_TYPE_8087: u16 = 0x8087;
pub const ITEM_EFFECT_TYPE_8088: u16 = 0x8088;
pub const ITEM_EFFECT_TYPE_8089: u16 = 0x8089;

/// Translation of the early apply/skip gate of `27af1`. Returns `true` when the
/// routine should continue into the damage/message body (not the bare `return 0`
/// at `27be0`).
///
/// - type `0x8087`: apply only when `actor[+0x2f] >= 6`
/// - type `0x8088`: apply only when `actor[+0x2f] <= 2`
/// - type `0x8089`: apply only when `actor[+0x27] == 0xb`
/// - any other type: apply
pub fn item_effect_applies(item_type: u16, actor_byte_2f: u8, actor_byte_27: u8) -> bool {
    match item_type {
        ITEM_EFFECT_TYPE_8087 => actor_byte_2f >= 6,
        ITEM_EFFECT_TYPE_8088 => actor_byte_2f <= 2,
        ITEM_EFFECT_TYPE_8089 => actor_byte_27 == 0xb,
        _ => true,
    }
}

/// Non-player turn-cost / message plan from `126c8` after the spawn callee.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct NonPlayerTurnCostPlan {
    /// When the focused actor is not the player, add the turn-cost callee result
    /// into `actor[+0x24]`.
    pub apply_turn_cost: bool,
    /// When cost was applied and `one_to(0x14) < 5`, emit the follow-up message.
    pub emit_message: bool,
}

/// Translation of the post-spawn non-player branch of `126c8`.
pub fn plan_non_player_turn_cost_message(
    is_player: bool,
    roll_1_to_14: u16,
) -> NonPlayerTurnCostPlan {
    if is_player {
        return NonPlayerTurnCostPlan {
            apply_turn_cost: false,
            emit_message: false,
        };
    }
    NonPlayerTurnCostPlan {
        apply_turn_cost: true,
        emit_message: roll_1_to_14 < 5,
    }
}

/// Score-word scale used by `22063` / `22123` when the focused actor is not the
/// player: multiply `actor[+0x12]` by 10 around the place/link body, then divide
/// it back by 10.
pub fn scale_actor_score_word_x10_if_not_player(is_player: bool, word_12: u16) -> u16 {
    if is_player {
        word_12
    } else {
        word_12.wrapping_mul(10)
    }
}

/// Inverse of [`scale_actor_score_word_x10_if_not_player`] (signed `idiv` by 10).
pub fn unscale_actor_score_word_x10_if_not_player(is_player: bool, word_12: u16) -> u16 {
    if is_player {
        word_12
    } else {
        ((word_12 as i16) / 10) as u16
    }
}

/// Actor class bytes that take the damage path in `21f41`.
pub const ACTOR_CLASS_DAMAGE_BYTES: [u8; 4] = [3, 5, 6, 9];

/// Translation of the class gate at the head of `21f41`: classes `3/5/6/9`
/// take the damage/message path; all others take the heal/cap path.
pub fn actor_class_takes_damage_path(actor_byte_27: u8) -> bool {
    ACTOR_CLASS_DAMAGE_BYTES.contains(&actor_byte_27)
}

/// Translation of the early sentinel gate of `30101`: skip when the paired
/// record's `+0xc` word equals `0x80`, or the actor's `+0x2d` has the `0x80`
/// hidden bit. Returns `true` when the body should continue.
pub fn paired_charge_sentinel_continues(paired_word_0c: u16, actor_flags_2d: u8) -> bool {
    paired_word_0c != 0x80 && actor_flags_2d & 0x80 == 0
}

/// Item type words chosen by the random picker prologue of `335ee`.
pub const RANDOM_ITEM_TYPE_803E: u16 = 0x803e;
pub const RANDOM_ITEM_TYPE_803D: u16 = 0x803d;
pub const RANDOM_ITEM_TYPE_803F: u16 = 0x803f;

/// Translation of the two-roll item-type picker at the head of `335ee`:
/// `one_to(0xa) < 4` → `0x803e`; else `one_to(0xa) < 6` → `0x803d`; else `0x803f`.
pub fn plan_random_item_type(roll_a: u16, roll_b: u16) -> u16 {
    if roll_a < 4 {
        RANDOM_ITEM_TYPE_803E
    } else if roll_b < 6 {
        RANDOM_ITEM_TYPE_803D
    } else {
        RANDOM_ITEM_TYPE_803F
    }
}

/// Translation of the linked-item damage formula in `2e355`: when a linked
/// record is present, subtract `(actor[+0x2a] * linked[+0x12]) / 1000` from
/// the actor's HP word (`[+0x14]+0x10`). Returns the signed damage amount
/// (0 when there is no linked record).
pub fn linked_item_damage(actor_byte_2a: u8, linked_word_12: u16) -> i16 {
    let product = i32::from(actor_byte_2a) * i32::from(linked_word_12 as i16);
    (product / 1000) as i16
}

/// Mapgen branch chosen by the two-roll prologue of `0ade3`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MapgenBranch {
    /// First `one_to(0x14) < 3` → famine/special path (`0xfa` marker).
    Famine,
    /// Else second `one_to(0x14) < 3` → region-seed path.
    RegionSeeds,
    /// Else → large mapgen path.
    LargeMapgen,
}

/// Translation of the random terrain/paint code picker `0aea5`. Rolls
/// `one_to(5)` and maps 1..=5 → paint codes `0xfa/f2/f3/f4/f5`. Returns
/// `None` when the roll is outside 1..=5 (DOS then leaves the prior code).
pub fn pick_random_terrain_paint_code(roll_one_to_5: u16) -> Option<u8> {
    match roll_one_to_5 {
        1 => Some(0xfa),
        2 => Some(0xf2),
        3 => Some(0xf3),
        4 => Some(0xf4),
        5 => Some(0xf5),
        _ => None,
    }
}

/// Translation of the branch picker at the head of `0ade3`.
pub fn plan_mapgen_branch(roll_a: u16, roll_b: u16) -> MapgenBranch {
    if roll_a < 3 {
        MapgenBranch::Famine
    } else if roll_b < 3 {
        MapgenBranch::RegionSeeds
    } else {
        MapgenBranch::LargeMapgen
    }
}

/// Translation of the terrain-code gate of `31fef`: only tiles with
/// `word6 == 3` continue; those are rewritten to `2`. Returns whether the
/// body should continue past the gate.
pub fn terrain_code3_rewrite_continues(tile_word6: u16) -> bool {
    tile_word6 == 3
}

/// Spawn-on-rewrite roll of `31fef`: after rewriting code 3→2,
/// `one_to(0xa) < 4` triggers a category-9 create/place.
pub fn terrain_code3_spawn_triggers(roll_1_to_a: u16) -> bool {
    roll_1_to_a < 4
}

/// Inclusive score-word window checked by `1cac1` after looking up service
/// record `0x59`: continue only when `word12` is in `0x28..=0x1c2`.
pub const SERVICE_SCORE_WORD_MIN: i16 = 0x28;
pub const SERVICE_SCORE_WORD_MAX: i16 = 0x1c2;

/// Translation of the score-word range gate of `1cac1`.
pub fn service_score_word_in_range(word_12: i16) -> bool {
    word_12 >= SERVICE_SCORE_WORD_MIN && word_12 <= SERVICE_SCORE_WORD_MAX
}

/// Translation of the per-item amount formula in `21a89`:
/// `amount = item.word12 / table[(item.type & 0x7fff) * 0x21 + 3]`.
pub fn item_table_amount(word_12: i16, table_byte_3: u8) -> i16 {
    let divisor = i16::from(table_byte_3);
    if divisor == 0 {
        // DOS `idiv` by 0 would fault; treat as unreachable — return 0.
        return 0;
    }
    word_12 / divisor
}

/// Service-id chosen by the type gate of `277e9`: item type `0x3e` → `0x7d`,
/// otherwise `0xa4`.
pub fn service_id_for_item_type(item_type: u16) -> u16 {
    if item_type == 0x3e {
        0x7d
    } else {
        0xa4
    }
}

/// HP damage applied by `277e9` after a successful service lookup:
/// `hp / 6 + 1`.
pub fn service_hp_damage(hp_word_10: i16) -> i16 {
    hp_word_10 / 6 + 1
}

/// Early continue gate of `23be3`: skip when the actor far pointer is null,
/// actor `+0x10 == 0x80`, paired `+0xc == 0x80`, or actor map bytes `+0xd/+0xe`
/// are zero.
pub fn actor_service_prologue_continues(
    has_actor: bool,
    actor_word_10: u16,
    paired_word_0c: u16,
    actor_byte_0d: u8,
    actor_byte_0e: u8,
) -> bool {
    has_actor
        && actor_word_10 != 0x80
        && paired_word_0c != 0x80
        && actor_byte_0d != 0
        && actor_byte_0e != 0
}

/// Charge amounts planned by `256e6` from an item `word12`:
/// first `word12 * -1 / 5 - 1`, second `word12 * -5 / 5 - 1`.
pub fn plan_dual_charge_amounts(word_12: i16) -> (i16, i16) {
    let first = word_12.wrapping_mul(-1) / 5 - 1;
    let second = word_12.wrapping_mul(-5) / 5 - 1;
    (first, second)
}

/// Class/type gate of `23814` for item types `0x803a` / `0x803b`:
/// `0x803a` applies when actor class `>= 6`, `0x803b` when class `<= 3`.
pub fn item_class_effect_applies(item_type: u16, actor_class: u8) -> bool {
    match item_type {
        0x803a => actor_class >= 6,
        0x803b => actor_class <= 3,
        _ => false,
    }
}

/// Tick count planned by `224f0` from an item `word12`: `word12 / 10 + 1`.
pub fn plan_stat_drain_ticks(word_12: i16) -> i16 {
    word_12 / 10 + 1
}

/// Recovery roll gate of `04747`: continue when `one_to(0xa) < 2`.
pub fn stat_recovery_roll_continues(roll: u16) -> bool {
    roll < 2
}

/// Recovery delta of `04747`: `stat_byte / 6 + 1`.
pub fn stat_recovery_delta(stat_byte: u8) -> i16 {
    i16::from(stat_byte) / 6 + 1
}

/// Clamp recovered current against max (`04747` word and byte paths).
pub fn clamp_stat_recovery(current: i16, delta: i16, max: i16) -> i16 {
    let next = current.wrapping_add(delta);
    if next > max {
        max
    } else {
        next
    }
}

/// Early continue gate of `25ae4`: skip when actor is hidden (`+0x2d & 0x80`),
/// actor far-pair `+0xc/+0xe` is null, or an optional paired record has
/// `+0xc == 0x80`.
pub fn actor_clear_effects_prologue_continues(
    actor_hidden: bool,
    actor_has_pair: bool,
    has_paired: bool,
    paired_word_0c: u16,
) -> bool {
    !actor_hidden && actor_has_pair && (!has_paired || paired_word_0c != 0x80)
}

/// Charge amount planned by `221e3`: `word12 / 4 + 1`.
pub fn plan_quarter_charge_amount(word_12: i16) -> i16 {
    word_12 / 4 + 1
}

/// Duration planned by `221e3`: `word12 * 0x1e + 0x1e`.
pub fn plan_scaled_duration_x30(word_12: i16) -> i16 {
    word_12.wrapping_mul(0x1e).wrapping_add(0x1e)
}

/// Duration planned by `254c9`: `word12 * 0xa`.
pub fn plan_scaled_duration_x10(word_12: i16) -> i16 {
    word_12.wrapping_mul(0xa)
}

/// Player-match gate of `2346e`: actor far pointer equals the current player.
pub fn actor_is_current_player(
    actor_off: u16,
    actor_seg: u16,
    player_off: u16,
    player_seg: u16,
) -> bool {
    actor_off == player_off && actor_seg == player_seg
}

/// Whether a child charge (`246ac`) exceeds the remaining transfer budget.
pub fn charge_transfer_exceeds(remaining: i16, child_word_12: i16) -> bool {
    child_word_12 > remaining
}

/// Remaining transfer budget after consuming a child charge (`246ac`).
pub fn charge_transfer_remainder(remaining: i16, child_word_12: i16) -> i16 {
    remaining.wrapping_sub(child_word_12)
}

/// Display-mode branch of `1293a`: special path when mode word `== 2`.
pub fn display_mode_is_two(mode_word: u16) -> bool {
    mode_word == 2
}

/// Teleport candidate acceptance of `25193`: each axis abs-delta must be
/// `>= 0xa` from the origin.
pub fn teleport_candidate_far_enough(origin_x: i16, origin_y: i16, x: i16, y: i16) -> bool {
    let dx = if x >= origin_x {
        x - origin_x
    } else {
        origin_x - x
    };
    let dy = if y >= origin_y {
        y - origin_y
    } else {
        origin_y - y
    };
    dx >= 0xa && dy >= 0xa
}

/// Linked-record match gate of `1721d`: far pointer is `40ae:2890` and
/// `byte+0xf == 0`.
pub fn linked_record_is_target_type(seg: u16, off: u16, byte_0f: u8) -> bool {
    seg == 0x40ae && off == 0x2890 && byte_0f == 0
}

/// Negative fifth-charge of `22631`: `-(word12 / 5 + 1)`.
pub fn plan_neg_fifth_charge(word_12: i16) -> i16 {
    (word_12 / 5 + 1).wrapping_mul(-1)
}

/// Duration of `22631`: `word12 * 0x14 + 0x1e`.
pub fn plan_scaled_duration_x20_plus_30(word_12: i16) -> i16 {
    word_12.wrapping_mul(0x14).wrapping_add(0x1e)
}

/// Negated charge of `22631` / similar: `word12 * -1`.
pub fn plan_negated_charge(word_12: i16) -> i16 {
    word_12.wrapping_mul(-1)
}

/// Scaled amount of `23a53`: `(word12 / 10 + 1) * 0x19`.
pub fn plan_tenth_times_25(word_12: i16) -> i16 {
    (word_12 / 10 + 1).wrapping_mul(0x19)
}

/// Double-negated charge of `2406a`: `word12 * -2`.
pub fn plan_neg_double_charge(word_12: i16) -> i16 {
    word_12.wrapping_mul(-2)
}

/// Duration of `2406a`: `word12 * 6`.
pub fn plan_scaled_duration_x6(word_12: i16) -> i16 {
    word_12.wrapping_mul(6)
}

/// Roll gate of `22d53`: continue when `one_to(0xa) < 4`.
pub fn effect_roll_lt4_continues(roll: u16) -> bool {
    roll < 4
}

/// Prologue gate of `2bd6b`: skip when actor `+0x10 == 0x80`.
pub fn actor_word10_not_sentinel(actor_word_10: u16) -> bool {
    actor_word_10 != 0x80
}

/// Item-table index of `23956` / `2406a`: `(type & 0x7fff) * 0x21`.
pub fn item_table_row_offset(item_type: u16) -> u16 {
    (item_type & 0x7fff).wrapping_mul(0x21)
}

/// Shared UI column-width formula of the `38883`/`38924`/`389cc`/`38b28`/
/// `38bcf` family: `(tile_h / 2 + 5) * scale`.
pub fn plan_ui_column_width(tile_h: i16, scale: i16) -> i16 {
    (tile_h / 2 + 5).wrapping_mul(scale)
}

/// Status-word divisor used by `3c223`: `word / 0x14`.
pub fn plan_status_word_div20(word: i16) -> i16 {
    word / 0x14
}

/// Duration of `24c58`: `word12 * 3`.
pub fn plan_scaled_duration_x3(word_12: i16) -> i16 {
    word_12.wrapping_mul(3)
}

/// Roll gate of `22353`: continue when `one_to(0x14) < 0xb`.
pub fn effect_roll_lt11_continues(roll: u16) -> bool {
    roll < 0xb
}

/// Transform prologue of `26fa2`/`27115`: continue when the actor class byte
/// is not already `target` and `one_to(0xa) >= 6`.
pub fn actor_class_transform_continues(class_byte: u8, target: u8, roll: u16) -> bool {
    class_byte != target && roll >= 6
}

/// Early continue gate of `2cb66`: skip when actor hidden or paired `+0xc`
/// is `0x80`; then continue unless `one_to(4) == 1`.
pub fn paired_effect_roll_continues(actor_hidden: bool, paired_word_0c: u16, roll: u16) -> bool {
    !actor_hidden && paired_word_0c != 0x80 && roll != 1
}

/// Item-type dispatch of `22ba3`: types `0x8008` / `0x8009` / `0x800a`.
pub fn item_type_is_message_variant(item_type: u16) -> bool {
    matches!(item_type, 0x8008 | 0x8009 | 0x800a)
}

/// Actor class gate of `3c12e` / `3c025`: `byte+0x27 == 5`.
pub fn actor_class_is_five(class_byte: u8) -> bool {
    class_byte == 5
}

/// Non-null far-pointer gate used by `0d1c6` / `2439d`.
pub fn far_ptr_is_nonzero(off: u16, seg: u16) -> bool {
    off != 0 || seg != 0
}

/// Placement prologue extract of `0cec3`: both coordinates must be non-zero.
/// Full body is [`crate::game::map::resolve_empty_object_placement_position`].
pub fn placement_coords_nonzero(x: i16, y: i16) -> bool {
    x != 0 && y != 0
}

/// Key-accept gate of `38c72`: accept Enter (`0xd`), Esc (`0x1b`), or
/// Backspace (`0x8`).
pub fn text_input_key_is_control(key: u16) -> bool {
    matches!(key, 0x8 | 0xd | 0x1b)
}

/// Score scaling of `2e1b3`: `(score / 6) * 100`.
pub fn plan_score_percent_base(score: i16) -> i16 {
    (score / 6).wrapping_mul(100)
}

/// Resistance divisor clamp of `2e1b3`: `0 → 10`, else keep; then if `> 10`
/// divide the percent base by it.
pub fn plan_score_percent_adjusted(percent_base: i16, resistance: i16) -> i16 {
    let r = if resistance == 0 { 10 } else { resistance };
    if r > 10 {
        percent_base / r
    } else {
        percent_base
    }
}

/// Layout Y offset of `074e7`: `base + (tile_h/2+5) * row`.
pub fn plan_ui_row_y(base: i16, tile_h: i16, row: i16) -> i16 {
    base.wrapping_add((tile_h / 2 + 5).wrapping_mul(row))
}

/// Layout X offset of `074e7`: `tile_w * col + tile_w`.
pub fn plan_ui_col_x(tile_w: i16, col: i16) -> i16 {
    tile_w.wrapping_mul(col).wrapping_add(tile_w)
}

/// Text-attribute specials of `370a5` / `36f9c`: `0xfa` or `0xf2..=0xf5`.
pub fn text_attr_is_special(attr: u8) -> bool {
    attr == 0xfa || (0xf2..=0xf5).contains(&attr)
}

/// Far-pointer equality used by `2f514` list unlink.
pub fn far_ptrs_equal(a_off: u16, a_seg: u16, b_off: u16, b_seg: u16) -> bool {
    a_off == b_off && a_seg == b_seg
}

/// Service-table row stride of `27707`: `index * 0xc`.
pub fn plan_service_table_row(index: u16) -> u16 {
    index.wrapping_mul(0xc)
}

/// Service-entry stride of `27707`: `index * 0x32`.
pub fn plan_service_entry_offset(index: u16) -> u16 {
    index.wrapping_mul(0x32)
}

/// Hidden-actor early skip of `28448`: `+0x2d & 0x80`.
pub fn actor_is_hidden(flags_2d: u8) -> bool {
    flags_2d & 0x80 != 0
}

/// Tile object presence of `095ab` / `1203c`: far pointer at terrain slot
/// is non-null.
pub fn tile_object_far_ptr_present(off: u16, seg: u16) -> bool {
    far_ptr_is_nonzero(off, seg)
}

/// Display-mode branch of `36be4`: special path when mode word `== 1`.
pub fn display_mode_is_one(mode_word: u16) -> bool {
    mode_word == 1
}

/// Linked-list match of `0706e`: entry `+0x8` equals the sought type word.
pub fn linked_entry_type_matches(entry_word_08: u16, sought: u16) -> bool {
    entry_word_08 == sought
}

/// Empty-charge gate of `0706e`: entry `+0xc == 0`.
pub fn linked_entry_charge_is_zero(entry_word_0c: u16) -> bool {
    entry_word_0c == 0
}

/// Stack non-empty gate of `33c14`: count word `!= 0`.
pub fn alloc_stack_nonempty(count: u16) -> bool {
    count != 0
}

/// Terrain code gate extract of `09b0d` / `08448`: tile `word6 == 2`.
/// Full body of `09b0d` is [`crate::game::mapgen::place_floor_scatter_objects`].
pub fn terrain_code_is_two(word6: u16) -> bool {
    word6 == 2
}

/// Terrain code gate of `0c6ab` / `0c6d3` / `0d058`: tile `word6 == 8`.
pub fn terrain_code_is_eight(word6: u16) -> bool {
    word6 == 8
}

/// Terrain code gate of `0d058`: tile `word6 == 3`.
pub fn terrain_code_is_three(word6: u16) -> bool {
    word6 == 3
}

/// Actor flag gate of `0de87`: `+0x2d & 0x10`.
pub fn actor_flag2d_bit4(flags_2d: u8) -> bool {
    flags_2d & 0x10 != 0
}

/// Actor flag gate of `0df97`: `+0x2d & 0x20`.
pub fn actor_flag2d_bit5(flags_2d: u8) -> bool {
    flags_2d & 0x20 != 0
}

/// Actor flag gate of `0dfed`: `+0x2d & 0x40`.
pub fn actor_flag2d_bit6(flags_2d: u8) -> bool {
    flags_2d & 0x40 != 0
}

/// Odd/even service pick of `0efaf`: odd → `7`, even → `8`.
pub fn plan_odd_even_service_id(arg: u16) -> u16 {
    if arg & 1 != 0 {
        7
    } else {
        8
    }
}

/// Signed index gate of `123fb`: `si < 0`.
pub fn signed_index_is_negative(index: i16) -> bool {
    index < 0
}

/// Direction-loop skip of `17f28`: index `== 5`.
pub fn dir_index_is_five(index: u16) -> bool {
    index == 5
}

/// Keypad ring walked by neighbor scan `17f28` (`si = 1..9`, skip center `5`).
pub const NEIGHBOR_KEYPAD_SCAN_DIRECTIONS: [u16; 8] = [1, 2, 3, 4, 6, 7, 8, 9];

/// Ordered keypad indices visited by `17f28` around the actor map position.
pub fn plan_neighbor_keypad_scan_directions() -> &'static [u16] {
    &NEIGHBOR_KEYPAD_SCAN_DIRECTIONS
}

/// Prompt string emitted by direction helper `17aa8` for the current player.
pub const WHICH_DIRECTION_PROMPT: &str = "which direction?";

/// Outcomes of direction-selection helper `17aa8` (used by operate/bash/kick).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum WhichDirectionDecision {
    /// Current player: emit [`WHICH_DIRECTION_PROMPT`] and read a key.
    PromptPlayer,
    /// Non-current actor with a linked record at `+10/+12`: compute facing via
    /// `041d:097d` (boundary) from the two map-x samples.
    ComputeFromLinkedRecord,
    /// Non-current actor without that link: roll keypad `1..9` until not `5`.
    RandomKeypadExcludingCenter,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct WhichDirectionPlan {
    pub decision: WhichDirectionDecision,
    pub prompt: Option<&'static str>,
}

/// Gameplay core of `17aa8`: choose how a direction is obtained for an actor.
pub const fn plan_which_direction_selection(
    actor_is_current_player: bool,
    linked_record_at_plus_10_present: bool,
) -> WhichDirectionPlan {
    if actor_is_current_player {
        return WhichDirectionPlan {
            decision: WhichDirectionDecision::PromptPlayer,
            prompt: Some(WHICH_DIRECTION_PROMPT),
        };
    }
    if linked_record_at_plus_10_present {
        return WhichDirectionPlan {
            decision: WhichDirectionDecision::ComputeFromLinkedRecord,
            prompt: None,
        };
    }
    WhichDirectionPlan {
        decision: WhichDirectionDecision::RandomKeypadExcludingCenter,
        prompt: None,
    }
}

/// Non-current path of `17aa8`: keep rolling `one_to(9)` until the result is not
/// keypad center `5`.
pub fn plan_random_keypad_excluding_center<F>(mut one_to_nine: F) -> u16
where
    F: FnMut() -> u16,
{
    loop {
        let roll = one_to_nine();
        if roll != 5 {
            return roll;
        }
    }
}

/// Carry-capacity formula from monster weigh/inspect `1d126`:
/// `physical_capacity_score(0x0406) * 10 + 0x32`.
pub const fn plan_monster_carry_capacity_lbs(physical_capacity_score: u16) -> u16 {
    physical_capacity_score.wrapping_mul(10).wrapping_add(0x32)
}

/// Messages from monster weigh/inspect `1d126` after the cursor-pick UI.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MonsterWeighInspectMessage {
    CantSeeMonsterThere,
    HeWeighsLbs,
    HeCanCarryLbs,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MonsterWeighInspectDecision {
    /// Cursor pick cancelled / no tile actor / LOS failed.
    CantSee,
    /// Visible tile actor: report carried-load weight and carry capacity.
    Report {
        weight_lbs: u16,
        carry_capacity_lbs: u16,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MonsterWeighInspectPlan {
    pub decision: MonsterWeighInspectDecision,
    pub message: MonsterWeighInspectMessage,
}

/// Gameplay core of monster weigh/inspect `1d126` after the platform cursor
/// pick (`1c04e`) and tile-word2 actor resolve. `tile_actor_visible` is the
/// `041d:0ea1` result; `carried_load_score` is `127b:4018` /
/// [`calculate_carried_load_score`]; `physical_capacity_score` is effect score
/// `0x0406`.
pub const fn plan_monster_weigh_inspect(
    tile_actor_present: bool,
    tile_actor_visible: bool,
    carried_load_score: u16,
    physical_capacity_score: u16,
) -> MonsterWeighInspectPlan {
    if !tile_actor_present || !tile_actor_visible {
        return MonsterWeighInspectPlan {
            decision: MonsterWeighInspectDecision::CantSee,
            message: MonsterWeighInspectMessage::CantSeeMonsterThere,
        };
    }
    MonsterWeighInspectPlan {
        decision: MonsterWeighInspectDecision::Report {
            weight_lbs: carried_load_score,
            carry_capacity_lbs: plan_monster_carry_capacity_lbs(physical_capacity_score),
        },
        message: MonsterWeighInspectMessage::HeWeighsLbs,
    }
}

/// Confusion effect kind searched by creature-step helper `1e0e4`.
pub const EFFECT_DRIVEN_DIRECTION_CONFUSION_KIND: u16 = 0x0089;

/// Esc key code that interrupts the `1e0e4` service path.
pub const EFFECT_DRIVEN_DIRECTION_ESC_KEY: u16 = 0x1b;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EffectDrivenDirectionDecision {
    /// Service returned Esc — interrupt / turn-delay path.
    EscInterrupt,
    /// Confusion effect present — roll keypad excluding center.
    ConfusedRandomKeypad,
    /// Use the supplied effect word `+12` as the keypad direction.
    UseEffectDirection { keypad_direction: u16 },
}

/// Direction-selection core of creature helper `1e0e4` after the platform
/// service probes: Esc interrupts; confusion (`0x89`) forces a random keypad
/// excluding `5`; otherwise the effect's word `+12` is the direction.
pub fn plan_effect_driven_direction(
    service_key: Option<u16>,
    confusion_effect_present: bool,
    effect_word_12: u16,
) -> EffectDrivenDirectionDecision {
    if matches!(service_key, Some(EFFECT_DRIVEN_DIRECTION_ESC_KEY)) {
        return EffectDrivenDirectionDecision::EscInterrupt;
    }
    if confusion_effect_present {
        return EffectDrivenDirectionDecision::ConfusedRandomKeypad;
    }
    EffectDrivenDirectionDecision::UseEffectDirection {
        keypad_direction: effect_word_12,
    }
}

/// Entry gates of non-player creature processor `1ded9`: skip the current
/// player, then require visibility from the current actor (`041d:1128`).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum NonPlayerVisibleProcessorDecision {
    SkipCurrentPlayer,
    NotVisible,
    Continue,
}

pub const fn plan_non_player_visible_processor_entry(
    actor_is_current_player: bool,
    visible_from_current_actor: bool,
) -> NonPlayerVisibleProcessorDecision {
    if actor_is_current_player {
        return NonPlayerVisibleProcessorDecision::SkipCurrentPlayer;
    }
    if !visible_from_current_actor {
        return NonPlayerVisibleProcessorDecision::NotVisible;
    }
    NonPlayerVisibleProcessorDecision::Continue
}

/// Temporary kind allocated by `1e07c` before place/free (`0x8092`).
pub const ALLOC_TOUCH_FREE_TEMP_KIND: u16 = 0x8092;

/// Sound/mode selector pushed by `1e07c` before allocation (`3625:1249(0x10)`).
pub const ALLOC_TOUCH_FREE_MODE_SELECTOR: u16 = 0x10;

/// Place-service code used by `1e07c` (`1de8:2e6e` arg `0xc`).
pub const ALLOC_TOUCH_FREE_PLACE_CODE: u16 = 0xc;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AllocTouchFreePlan {
    pub mode_selector: u16,
    pub temp_kind: u16,
    pub place_code: u16,
    /// Actor map bytes `+2b/+2c` passed to the place helper.
    pub place_at_actor_map_position: bool,
    pub free_after_place: bool,
}

/// Gameplay skeleton of alloc/place/free helper `1e07c`.
pub const fn plan_alloc_touch_free() -> AllocTouchFreePlan {
    AllocTouchFreePlan {
        mode_selector: ALLOC_TOUCH_FREE_MODE_SELECTOR,
        temp_kind: ALLOC_TOUCH_FREE_TEMP_KIND,
        place_code: ALLOC_TOUCH_FREE_PLACE_CODE,
        place_at_actor_map_position: true,
        free_after_place: true,
    }
}

/// Kind searched on the actor-tile item chain by creature position processor
/// `1e4e9` (`41d:2648` over tile word0 → `40ac:000a` list).
pub const CREATURE_TILE_ITEM_GATE_KIND: u16 = 0x55;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CreaturePositionProcessorDecision {
    /// Tile word0 item chain is null — skip.
    NoTileItemChain,
    /// Item chain present but no kind-`0x55` child — skip.
    MissingGateEffect,
    /// Kind-`0x55` present — continue into the position body.
    Continue,
}

/// Entry gates of creature position processor `1e4e9`: require a non-null tile
/// item-chain head at the actor map position, then a kind-`0x55` effect on that
/// chain head's child list. The body after this gate is direction-table
/// pathfinding ([`plan_directional_actor_step`]); ability cadence lives in the
/// actor-turn scheduler, not here.
pub const fn plan_creature_position_processor_entry(
    tile_item_chain_present: bool,
    gate_effect_kind_55_present: bool,
) -> CreaturePositionProcessorDecision {
    if !tile_item_chain_present {
        return CreaturePositionProcessorDecision::NoTileItemChain;
    }
    if !gate_effect_kind_55_present {
        return CreaturePositionProcessorDecision::MissingGateEffect;
    }
    CreaturePositionProcessorDecision::Continue
}

/// Descriptor index used by callback dispatch `20313`: `item_type & 0x7fff`,
/// then stride-`0x21` into the descriptor table (same mask as
/// [`item_type_clear_high_bit`]).
pub const fn plan_descriptor_callback_table_index(item_type_word_08: u16) -> u16 {
    item_type_clear_high_bit(item_type_word_08).wrapping_mul(0x21)
}

/// Abs-delta gate of `1aa13` / teleport family: `|a| >= thresh`.
pub fn abs_delta_at_least(delta: i16, thresh: i16) -> bool {
    let a = if delta < 0 {
        delta.wrapping_neg()
    } else {
        delta
    };
    a >= thresh
}

/// Adjacent-axis gate of `1d430`: `|dx| <= 1` and `|dy| <= 1`.
pub fn deltas_within_one(dx: i16, dy: i16) -> bool {
    let ax = if dx < 0 { dx.wrapping_neg() } else { dx };
    let ay = if dy < 0 { dy.wrapping_neg() } else { dy };
    ax <= 1 && ay <= 1
}

/// Empty-byte gate of `1b626` / `1b8a2`: `*ptr == 0`.
pub fn byte_is_zero(value: u8) -> bool {
    value == 0
}

/// Slot-count gate of `1b626`: index `< 0x28`.
pub fn slot_index_below_40(index: u16) -> bool {
    index < 0x28
}

/// Charge-positive gate of `1cba7`: signed `word12 > 0`.
pub fn charge_word_positive(word12: i16) -> bool {
    word12 > 0
}

/// Charge-low gate of `1cba7`: signed `word12 < 0xa`.
pub fn charge_word_below_10(word12: i16) -> bool {
    word12 < 0xa
}

/// Roll gate of `1cba7`: continue when `one_to(0x14) < 9`.
pub fn effect_roll_lt9_continues(roll: u16) -> bool {
    roll < 9
}

/// Arg threshold of `0d08a`: `arg > 0x28`.
pub fn arg_above_40(arg: i16) -> bool {
    arg > 0x28
}

/// Roll gate of `0d08a`: continue when `one_to(0x14) < 0x10`.
pub fn effect_roll_lt16_continues(roll: u16) -> bool {
    roll < 0x10
}

/// Tile flag-byte gate of `20071`: `+0x1 & 0x2`.
pub fn tile_flag_bit1(flags: u8) -> bool {
    flags & 0x2 != 0
}

/// Actor flag gate of `2e406`: `+0x2d & 0x4`.
pub fn actor_flag2d_bit2(flags_2d: u8) -> bool {
    flags_2d & 0x4 != 0
}

/// Axis-delta gate of `26bf8`: signed delta `< 2`.
pub fn signed_delta_below_two(delta: i16) -> bool {
    delta < 2
}

/// Radius/arg gate of `20cee`: `arg > 4` (`cmp [bp+0xa],0x4; jng` —
/// oracle-corrected from the misread `== 4`).
pub fn arg_above_four(arg: u16) -> bool {
    arg > 4
}

/// Sign pick of `1f531`: positive delta → `1`, else `-1`.
pub fn plan_delta_sign_unit(delta: i16) -> i16 {
    if delta > 0 {
        1
    } else {
        -1
    }
}

/// Item-type mask of `1fbb8` / `20071`: `type & 0x7fff`.
pub const fn item_type_clear_high_bit(item_type: u16) -> u16 {
    item_type & 0x7fff
}

/// Sentinel gate reused for `+0xc` / `+0x10`: word `!= 0x80`.
pub fn word_not_sentinel_80(word: u16) -> bool {
    word != 0x80
}

/// Terrain/flag byte of `2e6a3`: value `== 0x20`.
pub fn byte_is_space_code(value: u8) -> bool {
    value == 0x20
}

/// Class-zero gate of `2a636`: `byte+0x27 == 0`.
pub fn actor_class_byte_is_zero(class_byte: u8) -> bool {
    class_byte == 0
}

/// Class-set gate of `2a636`: types `6/0xc/0xe/0xf/0x14/0x16`.
pub fn actor_class_in_special_set(class_byte: u8) -> bool {
    matches!(class_byte, 0x6 | 0xc | 0xe | 0xf | 0x14 | 0x16)
}

/// Non-negative arg gate of `2a636`: signed `arg >= 0`.
pub fn arg_nonnegative(arg: i16) -> bool {
    arg >= 0
}

/// Yes-key gate of `36d0c`: key `== 0x79` (`'y'`).
pub fn key_is_yes(key: u16) -> bool {
    key == 0x79
}

/// Menu-flag gate of `37499`: word `[0x18] != 0`.
pub fn menu_flag_nonzero(flag: u16) -> bool {
    flag != 0
}

/// Menu-arg gate of `37499`: `arg <= 0x14`.
pub fn arg_at_most_20(arg: u16) -> bool {
    arg <= 0x14
}

/// Linked-type gate of `32991`: word `+0x8 == 0xb`.
pub fn linked_type_is_eleven(word8: u16) -> bool {
    word8 == 0xb
}

/// Charge-nonzero gate of `32991`: word `+0x12 != 0`.
pub fn charge_word_nonzero(word12: u16) -> bool {
    word12 != 0
}

/// Roll gate of `2bea9`: continue when `one_to(0xa) < 4`.
pub fn effect_roll_lt4_from_ten_continues(roll: u16) -> bool {
    roll < 4
}

/// Effect size planned by `2bea9` from argument quantity word `+0x12`:
/// `quantity / 3 + 1` (signed DOS `idiv`).
pub fn plan_paired_effect_size_div3_plus1(word12: i16) -> i16 {
    word12.wrapping_div(3).wrapping_add(1)
}

/// Entry gates of paired-record effect `2bea9`: both records must be active
/// (actor `+0x10 != 0x80`, arg `+0x0c != 0x80`), then `one_to(10) < 4` continues
/// into the visibility/sound/apply body.
pub const fn plan_paired_effect_2bea9_entry(
    actor_word10_sentinel: bool,
    arg_word0c_sentinel: bool,
    roll_one_to_10: u16,
) -> bool {
    !actor_word10_sentinel && !arg_word0c_sentinel && roll_one_to_10 < 4
}

/// Roll gate of `2d051`: continue when `one_to(0x14) >= 2`.
pub fn effect_roll_ge2_continues(roll: u16) -> bool {
    roll >= 2
}

/// Quantity decay of `2d051`: `word12 - word12/3 - 1` (signed DOS `idiv`).
pub fn plan_quantity_decay_minus_third_minus1(word12: i16) -> i16 {
    word12.wrapping_sub(word12.wrapping_div(3)).wrapping_sub(1)
}

/// Entry of wound/decay processor `2d051`: skip when arg `+0xc == 0x80`, else
/// require `one_to(20) >= 2`, then decay quantity and search kind-`0x47`.
pub const fn plan_wound_decay_2d051_entry(arg_word0c_sentinel: bool, roll_one_to_20: u16) -> bool {
    !arg_word0c_sentinel && roll_one_to_20 >= 2
}

/// Amount gate of `20fef`: computed amount `> 4` (`cmp [bp-0x14],0x4;
/// jng` — oracle-corrected from the misread `== 4`).
pub fn amount_above_four(amount: i16) -> bool {
    amount > 4
}

/// BIOS-key mode of `3fdef`: mode byte `== 1` (skipped as platform; kept for twins).
pub fn bios_key_mode_is_one(mode: u8) -> bool {
    mode == 1
}

/// Record flag of `2e984`: word `+0x10 & 0x10`.
pub fn record_flag_bit4(word_10: u16) -> bool {
    word_10 & 0x10 != 0
}

/// Item-type gate of `3094c`: type `== 0x804f`.
pub fn item_type_is_804f(item_type: u16) -> bool {
    item_type == 0x804f
}

/// Item-type gate of `3094c`: type `== 0x8051`.
pub fn item_type_is_8051(item_type: u16) -> bool {
    item_type == 0x8051
}

/// Table-word gate of `0f29b`: word `== 0xff`.
pub fn table_word_is_ff(word: u16) -> bool {
    word == 0xff
}

/// Busy-wait bound of `3625b`: counter `< 0xc350`.
pub fn counter_below_50000(count: u16) -> bool {
    count < 0xc350
}

/// Timing clamp of `3625b`: delta `< 0x14`.
pub fn timing_delta_below_20(delta: u16) -> bool {
    delta < 0x14
}

/// UI table entry of `385c1`: word `!= 0`.
pub fn ui_table_entry_nonzero(word: u16) -> bool {
    word != 0
}

/// UI stride of `385c1`: `panel * 0x1e + index * 0xa`.
pub fn plan_ui_table_offset(panel: u16, index: u16) -> u16 {
    panel
        .wrapping_mul(0x1e)
        .wrapping_add(index.wrapping_mul(0xa))
}

/// Slot stride of `3ad5a`: `index * 6`.
pub fn plan_slot_stride6(index: u16) -> u16 {
    index.wrapping_mul(6)
}

/// Slot-loop gate of `3ad5a`: index `< 9`.
pub fn slot_index_below_nine(index: u16) -> bool {
    index < 9
}

/// Charge clamp of `3ad5a`: negative → `0`.
pub fn clamp_charge_nonnegative(charge: i16) -> i16 {
    if charge < 0 {
        0
    } else {
        charge
    }
}

/// Roll gate of `3baa9`: continue when `one_to(0x14) >= 0xd`.
pub fn effect_roll_ge13_continues(roll: u16) -> bool {
    roll >= 0xd
}

/// Byte-equality gate of `3baa9`: `a == b`.
pub fn bytes_equal(a: u8, b: u8) -> bool {
    a == b
}

/// Signed nonzero gate of `21775`: delta `!= 0`.
pub fn signed_delta_nonzero(delta: i16) -> bool {
    delta != 0
}

/// Viewport scale of `05f90`: `(coord - origin + 1) * tile_scale`.
pub fn plan_viewport_scaled_delta(coord: i16, origin: i16, tile_scale: i16) -> i16 {
    coord
        .wrapping_sub(origin)
        .wrapping_add(1)
        .wrapping_mul(tile_scale)
}

/// Loop bound of `05fb7`: counter `< limit`.
pub fn counter_below_limit(counter: i16, limit: i16) -> bool {
    counter < limit
}

/// Service-row stride of `2b4d9` / `2b933`: `index * 0xb`.
pub fn plan_service_row_stride11(index: u16) -> u16 {
    index.wrapping_mul(0xb)
}

/// Record flag of `2b4d9`: word `+0x1f & 0x4000`.
pub fn record_flag_bit14(word_1f: u16) -> bool {
    word_1f & 0x4000 != 0
}

/// Compare gate of `30ca8`: `lhs >= rhs` (signed).
pub fn signed_ge(lhs: i16, rhs: i16) -> bool {
    lhs >= rhs
}

/// Sentinel word of `383d6`: value `== 0xffff`.
pub fn word_is_minus_one(word: u16) -> bool {
    word == 0xffff
}

/// Nonzero word gate of `2911e`: value `!= 0`.
pub fn word_is_nonzero(word: u16) -> bool {
    word != 0
}

/// UI Y scale of `3a0f3`: `tile_h * 3`.
pub fn plan_ui_y_times3(tile_h: i16) -> i16 {
    tile_h.wrapping_mul(3)
}

/// Pointer-table index of `35ba7` / `35c52`: `index * 4`.
pub fn plan_ptr_table_index4(index: u16) -> u16 {
    index.wrapping_mul(4)
}

/// Rect extent of `3719d`: `hi - lo`.
pub fn plan_rect_extent(hi: i16, lo: i16) -> i16 {
    hi.wrapping_sub(lo)
}

/// Span length of `3eed1`: `end - start + 1`.
pub fn plan_span_length(start: i16, end: i16) -> i16 {
    end.wrapping_sub(start).wrapping_add(1)
}

/// Inclusive loop gate of `3eed1`: `index <= limit`.
pub fn index_at_most(index: i16, limit: i16) -> bool {
    index <= limit
}

/// Cursor adjust of `3edf1`: `coord + origin - 1`.
pub fn plan_cursor_adjusted(coord: u8, origin: u8) -> u8 {
    coord.wrapping_add(origin).wrapping_sub(1)
}

/// Index prelude of `0f03d`: `index - 1`.
pub fn plan_index_minus_one(index: u16) -> u16 {
    index.wrapping_sub(1)
}

/// Zero-init gate of `292d2`: word `== 0`.
pub fn word_is_zero(word: u16) -> bool {
    word == 0
}

/// Panel size constants of `381fa`: width `0x12`, height `0x30`.
pub fn plan_panel_size_12x30() -> (u16, u16) {
    (0x12, 0x30)
}

/// DOS get-date AH of `3ed38`: `0x2a`.
pub fn dos_ah_get_date() -> u8 {
    0x2a
}

/// DOS get-time AH of `3ed55`: `0x2c`.
pub fn dos_ah_get_time() -> u8 {
    0x2c
}

/// DOS set-date AH of `3f42d`: `0x2b`.
pub fn dos_ah_set_date() -> u8 {
    0x2b
}

/// DOS set-time AH of `3f449`: `0x2d`.
pub fn dos_ah_set_time() -> u8 {
    0x2d
}

/// Alt-dispatch gate of `3f380`: `flag9 == 0 && word_f != 0`.
pub fn platform_alt_dispatch(flag9: u8, word_f: u16) -> bool {
    flag9 == 0 && word_f != 0
}

/// PC-speaker PIT divisor of `3f465`: when `freq > 0x12`, `0x1234DD / freq`.
pub fn plan_speaker_pit_divisor(freq: u16) -> Option<u16> {
    if freq <= 0x12 {
        None
    } else {
        Some(((0x0012_34DDu32) / u32::from(freq)) as u16)
    }
}

/// Speaker-off port mask of `3f498`: `port & 0xfc`.
pub fn speaker_port_mask_off(port: u8) -> u8 {
    port & 0xfc
}

/// Far-byte clear of `3f4e3`: write value is `0`.
pub fn clear_byte_zero() -> u8 {
    0
}

/// Const push of `3f624`: first arg `1`.
pub fn plan_const_one() -> u16 {
    1
}

/// Year bias of `3f645`: `year + 0xf844`.
pub fn plan_date_year_bias(year: u16) -> u16 {
    year.wrapping_add(0xf844)
}

/// Leap-day gate of `3f645`: `month > 2 && (year & 3) == 0`.
pub fn plan_leap_day_adjust(month: i8, year: u16) -> bool {
    month > 2 && (year & 3) == 0
}

/// Day-index scale of `3f645`: `day_index * 0x18 + hour`.
pub fn plan_day_index_times24(day_index: u16, hour: u8) -> u16 {
    day_index.wrapping_mul(0x18).wrapping_add(u16::from(hour))
}

/// Depth-budget thresholds of `0e3be`:
/// `<5 → 0xf`, `<0xf → 0x1e`, `<0x1e → 0x32`, else `0x4b`.
pub fn plan_depth_spawn_threshold(depth: i16) -> i16 {
    if depth < 5 {
        0xf
    } else if depth < 0xf {
        0x1e
    } else if depth < 0x1e {
        0x32
    } else {
        0x4b
    }
}

/// Player-flag gate of `14974`: current player and `+0x30 & 0x4`.
pub fn player_flag4_message_applies(is_player: bool, actor_flags_30: u8) -> bool {
    is_player && actor_flags_30 & 0x4 != 0
}

/// Tile effect-slot presence of `23e74`: far pointer at `+0x4` is non-null.
pub fn tile_effect_far_ptr_present(off: u16, seg: u16) -> bool {
    far_ptr_is_nonzero(off, seg)
}

/// Roll gate of `05e06`: continue when `one_to(0x14) < 8`.
pub fn effect_roll_lt8_continues(roll: u16) -> bool {
    roll < 8
}

/// Prompt-entry gate of `05e06`: signed `key > 0x1b` continues into y/n loop.
pub fn key_gt_escape_continues(key: u16) -> bool {
    (key as i16) > 0x1b
}

/// Key gate of `1e0e4`: any key EXCEPT escape continues (`cmp ax,0x1b;
/// jnz` — oracle-corrected from the shared `> 0x1b` misframing).
pub fn key_not_escape_continues(key: u16) -> bool {
    key != 0x1b
}

/// UI Y offset of `37343`: `tile_h * scale`.
pub fn plan_ui_y_scaled(tile_h: i16, scale: i16) -> i16 {
    tile_h.wrapping_mul(scale)
}

/// Linked-record charge gate of `17974`: word `+0xa == 0`.
pub fn linked_record_word_a_is_zero(word_0a: u16) -> bool {
    word_0a == 0
}

/// Panel-flag gate of `0757e`: UI word `[0x16] != 0`.
pub fn ui_panel_flag_nonzero(flag_word: u16) -> bool {
    flag_word != 0
}

/// Space-key exit of `0757e`: key code `== 0x20`.
pub fn key_is_space(key: u16) -> bool {
    key == 0x20
}

/// Panel Y of `0757e`: `(row + 1) * tile_scale + ((tile_h / 2) + 5) * 4`.
pub fn plan_ui_panel_y(row: i16, tile_scale: i16, tile_h: i16) -> i16 {
    let half = tile_h / 2 + 5;
    row.wrapping_add(1)
        .wrapping_mul(tile_scale)
        .wrapping_add(half.wrapping_mul(4))
}

/// Status X of `05c40`: `base * 0x14`.
pub fn plan_ui_base_x20(base: i16) -> i16 {
    base.wrapping_mul(0x14)
}

/// Status row Y of `05c40`: `(tile_h * row) / 2 + ((tile_h / 2) + 5) * 2`.
pub fn plan_ui_half_row_y(tile_h: i16, row: i16) -> i16 {
    let half_span = tile_h.wrapping_mul(row) / 2;
    let step = tile_h / 2 + 5;
    half_span.wrapping_add(step.wrapping_mul(2))
}

/// Placement seed of `09c9f`: `one_to(n) + 2`.
pub fn plan_placement_roll_plus2(roll: u16) -> u16 {
    roll.wrapping_add(2)
}

/// Tile object-id gate of `0b478`: word `+0x2 != 0`.
pub fn tile_object_id_nonzero(word2: u16) -> bool {
    word2 != 0
}

/// Actor flag gate of `1182f`: `+0x2d & 0x2`.
pub fn actor_flag2d_bit1(flags_2d: u8) -> bool {
    flags_2d & 0x2 != 0
}

/// Actor flag gate of `133b0` / `18a57`: `+0x30 & 0x10`.
pub fn actor_flag30_bit4(flags_30: u8) -> bool {
    flags_30 & 0x10 != 0
}

/// Actor flag gate of `14ac6` / `14003` family: `+0x30 & 0x4`.
pub fn actor_flag30_bit2(flags_30: u8) -> bool {
    flags_30 & 0x4 != 0
}

/// Actor flag gate of `14ac6`: `+0x30 & 0x80`.
pub fn actor_flag30_bit7(flags_30: u8) -> bool {
    flags_30 & 0x80 != 0
}

/// Actor flag gate of `18a57`: `+0x30 & 0x20`.
pub fn actor_flag30_bit5(flags_30: u8) -> bool {
    flags_30 & 0x20 != 0
}

/// Arg override of `09073`: use explicit count when `arg != 0`.
pub fn spawn_count_arg_nonzero(arg: u16) -> bool {
    arg != 0
}

/// Default spawn budget of `09073`: `depth * 0x32 + 0x64`.
pub fn plan_spawn_budget_from_depth(depth: i16) -> i16 {
    depth.wrapping_mul(0x32).wrapping_add(0x64)
}

/// Depth default of `1009d`: when `arg < 1`, use `depth / 3 + 1`.
pub fn plan_depth_arg_or_default(arg: i16, depth: i16) -> i16 {
    if arg < 1 {
        depth / 3 + 1
    } else {
        arg
    }
}

/// Depth cap gate of `1009d` / `0fd1e`: value STRICTLY `> 0x1e`
/// (`cmp ax,0x1e; jng` — oracle-corrected: 30 itself takes the low path).
pub fn depth_above_30(value: i16) -> bool {
    value > 0x1e
}

/// Depth clamp of `0e7c6`: force into `1..=0x1e`.
pub fn clamp_depth_1_to_30(depth: i16) -> i16 {
    if depth > 0x1e {
        0x1e
    } else if depth < 1 {
        1
    } else {
        depth
    }
}

/// Spawn-budget seed of `0fd1e`: `arg * 2 + 8`, then clamp to `0x1e`.
pub fn plan_spawn_seed_from_arg(arg: i16) -> i16 {
    let v = arg.wrapping_mul(2).wrapping_add(8);
    if v > 0x1e {
        0x1e
    } else {
        v
    }
}

/// Famine clamp of `0fd1e`: when famine flag set, also clamp seed to `0x14`.
pub fn plan_spawn_seed_famine_clamp(seed: i16, famine: bool) -> i16 {
    if famine && seed > 0x14 {
        0x14
    } else {
        seed
    }
}

/// Mapgen branch of `09e77`: `one_to(4) - 1` is in `0..=3`.
pub fn mapgen_roll_branch_in_range(roll: u16) -> bool {
    roll.wrapping_sub(1) <= 3
}

/// Edge-roll gate of `0aad5`: continue when `one_to(0x14) < 2`.
pub fn effect_roll_lt2_continues(roll: u16) -> bool {
    roll < 2
}

/// Service-table flag of `11de2`: word `+0x2e & 0x2`.
pub fn service_flag_bit1(word_2e: u16) -> bool {
    word_2e & 0x2 != 0
}

/// Service-table flag of `17368`: word `+0x2e & 0x18`.
pub fn service_flag_bits3_4(word_2e: u16) -> bool {
    word_2e & 0x18 != 0
}

/// Dialog-ready gate of `12c03` / `1301f`: word `[0xec4] != 0`.
pub fn dialog_ready_flag_nonzero(flag: u16) -> bool {
    flag != 0
}

/// Tile flag-row offset of `0bc21` / `0b478`: `row * 0x64`.
pub fn plan_tile_flag_row_offset(row: u16) -> u16 {
    row.wrapping_mul(0x64)
}

/// Tile map-row offset of `0bc21`: `row * 0x190`.
pub fn plan_tile_map_row_offset(row: u16) -> u16 {
    row.wrapping_mul(0x190)
}

/// Map-projection clamp bounds from the map-bounds helper `09854`: x `1..=0x62`,
/// y `1..=0x30`.
pub const MAP_PROJECTION_X_MAX: i16 = 0x62;
pub const MAP_PROJECTION_Y_THRESHOLD: i16 = 0x31;
pub const MAP_PROJECTION_Y_MAX: i16 = 0x30;
pub const MAP_PROJECTION_MIN: i16 = 1;

/// Translation of the position-projection helper `2d8e4`. It projects a base
/// position by `scale` steps along a direction using the segment `4057`
/// direction-delta tables (`+0x24` for x, `+0x10` for y — the same per-direction
/// deltas as [`crate::game::direction`]): `x = delta_x*scale + base_x`,
/// `y = delta_y*scale + base_y`.
///
/// It then clamps toward the map bounds (`09854`: x `1..=0x62`, y `1..=0x30`),
/// but faithfully reproduces an ORIGINAL BUG: the y-clamp block compares the y
/// projection yet writes its result to the x output (`les bx,[bp+0x0a]` instead
/// of `[bp+0x0e]`). Consequently the returned y is the *unclamped* raw
/// projection, and whenever raw y reaches `0x31`+ the x output is forced to
/// `0x30` rather than y being clamped. The x output is otherwise clamped to
/// `1..=0x62` normally. The reproduced bug is pending emulator (Ph5.5)
/// confirmation.
pub fn project_and_clamp_map_target(
    base_x: i16,
    base_y: i16,
    delta_x: i16,
    delta_y: i16,
    scale: i16,
) -> (i16, i16) {
    let raw_x = delta_x.wrapping_mul(scale).wrapping_add(base_x);
    let raw_y = delta_y.wrapping_mul(scale).wrapping_add(base_y);

    // x-clamp (`2d923`): `>= max+1 -> max`, then `<= 0 -> 1`.
    let mut x = if raw_x >= MAP_PROJECTION_X_MAX + 1 {
        MAP_PROJECTION_X_MAX
    } else {
        raw_x
    };
    if x <= 0 {
        x = MAP_PROJECTION_MIN;
    }

    // y-clamp (`2d93f`) — ORIGINAL BUG: threshold reads raw y, but writes x.
    if raw_y >= MAP_PROJECTION_Y_THRESHOLD {
        x = MAP_PROJECTION_Y_MAX;
    }
    if x <= 0 {
        x = MAP_PROJECTION_MIN;
    }

    // The y output is never clamped: the clamp writes landed on x.
    (x, raw_y)
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorStatusFlags30 {
    flags_30: u8,
}

impl ActorStatusFlags30 {
    pub const fn from_status_flags_30(flags_30: u8) -> Self {
        Self { flags_30 }
    }

    pub const fn uses_special_terrain_movement(self) -> bool {
        self.flags_30 & ACTOR_STATUS_SPECIAL_TERRAIN_MOVEMENT != 0
    }

    pub const fn needs_airborne_push_off(self) -> bool {
        self.flags_30 & ACTOR_STATUS_AIRBORNE_NEEDS_PUSH_OFF != 0
    }

    pub const fn is_stuck_in_tile_trap(self) -> bool {
        self.flags_30 & ACTOR_STATUS_STUCK_IN_TILE_TRAP != 0
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncumbranceCollapseMessage {
    PlayerCollapsesUnderLoad,
    MonsterCollapsesUnderLoad,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncumbranceMovementDecision {
    ContinueMovement,
    CollapseConsumesTurn,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncumbranceCollapseOutcome {
    pub checked_encumbrance: bool,
    pub carried_load_score: Option<u16>,
    pub physical_capacity_score: Option<u16>,
    pub load_capacity_threshold: Option<u16>,
    pub message: Option<EncumbranceCollapseMessage>,
    pub decision: EncumbranceMovementDecision,
    pub continues_to_success_turn_delay_tail: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CarriedLoadItemRecord {
    pub next: Option<usize>,
    pub quantity: u8,
    pub weight_effect_word_12: Option<u16>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorEquipmentLoadout {
    pub slots: [Option<usize>; EQUIPMENT_LOAD_SLOT_COUNT],
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CarriedLoadSource {
    EquipmentSlot(usize),
    CarriedInventory,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CarriedLoadContribution {
    pub source: CarriedLoadSource,
    pub item_record: usize,
    pub quantity: u8,
    pub weight_effect_word_12: Option<u16>,
    pub contribution: u16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CarriedLoadScoreOutcome {
    pub base_effect_score: u16,
    pub contributions: Vec<CarriedLoadContribution>,
    pub total_score: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DirectionalActorStepAttempt {
    pub direction: Direction,
    pub destination: ActorMapPosition,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorEffectivePositionContext {
    pub is_current_actor: bool,
    pub map_position: ActorMapPosition,
    pub pending_target_record_present: bool,
    pub actor_state_flags: u8,
    pub active_target_position: Option<ActorMapPosition>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorEffectivePositionTargetSelectionReason {
    CurrentActor,
    PendingTargetPromptFlag,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorEffectivePositionPlan {
    RunTargetSelection {
        reason: ActorEffectivePositionTargetSelectionReason,
    },
    UseActiveTargetPosition {
        position: ActorMapPosition,
        dos_return: i16,
    },
    UseActorMapPosition {
        position: ActorMapPosition,
        dos_return: i16,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DirectActorMovementRoute {
    SpecialTerrainMovement { direction: Direction },
    NormalMovement,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AirbornePushOffTileCheck {
    pub direction: Direction,
    pub position: ActorMapPosition,
    pub tile_word6: Option<u16>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AirbornePushOffMessage {
    PlayerPushesOffWall,
    MonsterPushesOffWall,
    PlayerFeetDangling,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AirbornePushOffDecision {
    ContinueMovement,
    Blocked,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct AirbornePushOffOutcome {
    pub checked_tiles: Vec<AirbornePushOffTileCheck>,
    pub support_tile: Option<AirbornePushOffTileCheck>,
    pub message: Option<AirbornePushOffMessage>,
    pub decision: AirbornePushOffDecision,
    pub current_actor_failed_turn_cost: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorTileEntryObjectRecord {
    pub object_record: usize,
    pub has_entry_blocking_effect: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorTileEntryObjectCheck {
    pub object_record: usize,
    pub has_entry_blocking_effect: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorTileEntryDecision {
    EnterTile,
    BlockedOutOfBounds,
    BlockedByTerrain,
    BlockedByActor,
    BlockedByObjectEffect,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ActorTileEntryOutcome {
    pub position: ActorMapPosition,
    pub checked_objects: Vec<ActorTileEntryObjectCheck>,
    pub decision: ActorTileEntryDecision,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpecialTerrainSlideContext {
    pub origin: ActorMapPosition,
    pub direction: Direction,
    pub is_current_actor: bool,
    pub active_target_position: Option<ActorMapPosition>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpecialTerrainSlideTraceTile {
    pub trace_passable: bool,
    pub terrain_word6: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SpecialTerrainSlideLandingProbeStage {
    LoopCandidate,
    FinalLandingCandidate,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpecialTerrainSlideLandingProbe {
    pub attempt_index: usize,
    pub stage: SpecialTerrainSlideLandingProbeStage,
    pub position: ActorMapPosition,
    pub allows_landing: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpecialTerrainSlideTraceProbe {
    pub attempt_index: usize,
    pub position: ActorMapPosition,
    pub trace_passable: bool,
    pub terrain_word6: u16,
    pub wall_entry_effect_allowed: Option<bool>,
    pub continues_slide: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpecialTerrainSlideTargetStopCheck {
    pub landing_position: ActorMapPosition,
    pub active_target_position: ActorMapPosition,
    pub roll_1_to_20: u16,
    pub stops_slide: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpecialTerrainSlideSoundCheck {
    pub visibility_position: ActorMapPosition,
    pub roll_1_to_20: u16,
    pub visible_to_current_actor: Option<bool>,
    pub sound_effect: Option<OriginalSoundEffect>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpecialTerrainSlidePlacement {
    pub removes_origin_actor_occupancy: bool,
    pub places_destination_actor_occupancy: bool,
    pub destination: ActorMapPosition,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SpecialTerrainSlideDecision {
    LandAfterTraceLimit,
    LandNearActiveTarget,
    LandAfterBlockedTrace,
    BlockedOnFirstTraceForNonCurrentActor,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SpecialTerrainSlideOutcome {
    pub origin: ActorMapPosition,
    pub direction: Direction,
    pub landing_probes: Vec<SpecialTerrainSlideLandingProbe>,
    pub trace_probes: Vec<SpecialTerrainSlideTraceProbe>,
    pub target_stop_checks: Vec<SpecialTerrainSlideTargetStopCheck>,
    pub final_landing: Option<ActorMapPosition>,
    pub placement: Option<SpecialTerrainSlidePlacement>,
    pub sound_check: Option<SpecialTerrainSlideSoundCheck>,
    pub object_interaction: Option<SuccessfulMovementObjectInteractionCall>,
    pub applied_turn_delay: Option<u16>,
    pub accumulated_turn_delay: u16,
    pub decision: SpecialTerrainSlideDecision,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StandingTileTrapObjectRecord {
    pub object_record: usize,
    pub has_pit_trap_effect: bool,
    pub has_web_trap_effect: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum StandingTileTrapEffectKind {
    PitTrap,
    WebTrap,
}

impl StandingTileTrapEffectKind {
    pub const fn effect_code(self) -> u16 {
        match self {
            Self::PitTrap => PIT_TRAP_EFFECT_CODE,
            Self::WebTrap => WEB_TRAP_EFFECT_CODE,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StandingTileTrapEffectCall {
    pub object_record: usize,
    pub effect_kind: StandingTileTrapEffectKind,
    pub effect_code: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum StandingTileTrapMovementDecision {
    ContinueNormalMovement,
    ResolveTrapEffectAndReturnSuccess,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct StandingTileTrapMovementOutcome {
    pub checked_objects: Vec<StandingTileTrapObjectRecord>,
    pub trap_effect_call: Option<StandingTileTrapEffectCall>,
    pub clears_stuck_flag: bool,
    pub continues_to_normal_movement: bool,
    pub returns_success_without_turn_delay: bool,
    pub decision: StandingTileTrapMovementDecision,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum StandingPitTrapMessage {
    StillStuckInPit,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StandingPitTrapEffectOutcome {
    pub message: StandingPitTrapMessage,
    pub applied_turn_delay: u16,
    pub accumulated_turn_delay: u16,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum StandingWebTrapStuckMessage {
    PlayerStillStuckInWeb,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StandingWebTrapStuckTurnOutcome {
    pub message: Option<StandingWebTrapStuckMessage>,
    pub applied_turn_delay: u16,
    pub accumulated_turn_delay: u16,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum WebTrapEntryMessage {
    PlayerRipsThroughWeb,
    VisibleMonsterRipsThroughWeb,
    PlayerSticksToWeb,
    VisibleMonsterSticksToWeb,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum WebTrapEntryDecision {
    RipsFree,
    SticksToWeb,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct WebTrapStuckTurnSchedule {
    pub callback_selector: u16,
    pub mode: u16,
    pub duration_seed: u16,
    pub delay: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct WebTrapEntryEffectOutcome {
    pub physical_capacity_score: i16,
    pub web_strength_word_12: i16,
    pub web_strength_reduction: i16,
    pub escape_margin_score: i16,
    pub message: Option<WebTrapEntryMessage>,
    pub sets_stuck_in_tile_trap_flag: bool,
    pub stuck_turn_schedule: Option<WebTrapStuckTurnSchedule>,
    pub decision: WebTrapEntryDecision,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct OccupiedActorMovementContext {
    pub mover_is_current_actor: bool,
    pub destination_actor_is_current_actor: bool,
    pub mover_has_active_target: bool,
    pub destination_actor_has_active_target: bool,
    pub destination_actor_flags_2d: u8,
    pub destination_actor_has_active_target_after_control_reset: bool,
    pub destination_visible_to_current_actor: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OccupiedActorMovementMessage {
    SpellcastInterrupted,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OccupiedActorMovementDecision {
    CurrentActorInteraction,
    BlockMovement,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct OccupiedActorMovementOutcome {
    pub decision: OccupiedActorMovementDecision,
    pub reaction_roll_1_to_10: Option<u16>,
    pub reset_destination_control: bool,
    pub message: Option<OccupiedActorMovementMessage>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CurrentActorOccupiedActorInteractionContext {
    pub attack_connected: bool,
    pub current_actor_combat_power_score: i16,
    pub current_actor_physical_capacity_effect_score: i16,
    pub current_actor_attack_turn_delay_loadout: AttackTurnDelayLoadout,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CurrentActorOccupiedActorInteractionOutcome {
    pub attack_connected: bool,
    pub hit_sound_effect: Option<OriginalSoundEffect>,
    pub apply_hit_effect: bool,
    pub attack_timing: AttackTurnDelayDivisorOutcome,
    pub attack_turn_delay_divisor: i16,
    pub base_movement_turn_delay_cost: i16,
    pub applied_turn_delay: i16,
    pub accumulated_turn_delay: u16,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EmptyDestinationMovementDecision {
    EnterDestination,
    BlockMovement,
    CurrentActorWallDigging,
    CurrentActorBlockedDestinationObject,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EmptyDestinationMovementOutcome {
    pub destination_tile_word6: u16,
    pub checked_wall_entry_effect: bool,
    pub wall_entry_effect_allowed: Option<bool>,
    pub decision: EmptyDestinationMovementDecision,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum HeldWallDiggingToolSlot {
    FirstHeldItem,
    SecondHeldItem,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct HeldWallDiggingToolCandidate {
    pub slot: HeldWallDiggingToolSlot,
    pub matches_wall_digging_tool_kind: bool,
    pub ready_state: u8,
}

impl HeldWallDiggingToolCandidate {
    pub const fn is_usable_wall_digging_tool(self) -> bool {
        self.matches_wall_digging_tool_kind && self.ready_state == WALL_DIGGING_TOOL_READY_STATE
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum WallDiggingMessage {
    PlayerStartsDigging,
    PlayerDigsThroughWall,
    PlayerDiggingIsTiring,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CurrentActorWallDiggingDecision {
    BlockedWithoutTool,
    WallDugThrough,
    DiggingFatiguesPlayer,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CurrentActorWallDiggingOutcome {
    pub selected_tool: Option<HeldWallDiggingToolCandidate>,
    pub hit_wall_sound_effect: Option<OriginalSoundEffect>,
    pub messages: Vec<WallDiggingMessage>,
    pub chance_roll_1_to_100: Option<i16>,
    pub digging_effect_score: Option<i16>,
    pub wall_terrain_replaced: bool,
    pub call_blocked_wall_handler: bool,
    pub decision: CurrentActorWallDiggingDecision,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BlockedDestinationObjectRecord {
    pub object_record: usize,
    pub child_effect_head: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BlockedDestinationObjectEffectCall {
    pub object_record: usize,
    pub child_effect_head: Option<usize>,
    pub effect_code: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BlockedDestinationObjectInteractionOutcome {
    pub effect_call: Option<BlockedDestinationObjectEffectCall>,
    pub continues_to_blocked_tail: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SuccessfulMovementPlacement {
    pub destination: ActorMapPosition,
    pub clears_previous_actor_tile: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SuccessfulMovementObjectInteractionCall {
    pub object_record: usize,
    pub mode: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SuccessfulDirectActorMovementOutcome {
    pub placement: SuccessfulMovementPlacement,
    pub current_actor_step_sound_effect: Option<OriginalSoundEffect>,
    pub destination_object_checked: bool,
    pub destination_object_interaction: Option<SuccessfulMovementObjectInteractionCall>,
    pub applied_turn_delay: u16,
    pub accumulated_turn_delay: u16,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorTurnDelay {
    pub accumulated_delay: u16,
}

impl ActorTurnDelay {
    pub const fn new(accumulated_delay: u16) -> Self {
        Self { accumulated_delay }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorMovementTurnDelayCost {
    pub descriptor_base_turn_delay_cost: u8,
    pub effect_code: u16,
    pub effect_adjusted_turn_delay_cost: i16,
    pub minimum_turn_delay_cost: u16,
    pub resolved_turn_delay_cost: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorNaturalRecoveryState {
    pub hit_point_recovery_rate: u8,
    pub max_hit_points: u16,
    pub current_hit_points: u16,
    pub max_magic_energy: u8,
    pub current_magic_energy: u8,
    pub magic_energy_recovery_rate: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorTurnUpkeepNaturalRecovery {
    pub hit_point_recovery_amount: i16,
    pub magic_energy_recovery_amount: u8,
    pub refresh_hit_point_display: bool,
    pub refresh_magic_energy_display: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorTurnUpkeepEffectRemoval {
    pub effect_record: usize,
    pub effect_code: u16,
    pub show_less_tired_message: bool,
    pub refresh_hit_point_display_after_notice: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorTurnUpkeepOutcome {
    pub skipped_disabled_actor: bool,
    pub current_actor_recovery_roll_1_to_20: Option<u16>,
    pub natural_recovery: Option<ActorTurnUpkeepNaturalRecovery>,
    pub removed_effect: Option<ActorTurnUpkeepEffectRemoval>,
    pub applied_turn_delay: Option<u16>,
    pub accumulated_turn_delay: u16,
    pub refresh_current_actor_display: bool,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BlockedDirectActorMovementOutcome {
    pub applied_current_actor_cost: Option<u16>,
    pub accumulated_turn_delay: u16,
    pub dos_return: i16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DirectionalActorMovementOutcome {
    pub requested_direction: Direction,
    pub attempted_directions: Vec<Direction>,
    pub successful_direction: Option<Direction>,
    pub random_step_fallback: bool,
    pub dos_return: i16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DirectionalActorStepOutcome {
    pub origin: ActorMapPosition,
    pub requested_direction: Direction,
    pub attempted_steps: Vec<DirectionalActorStepAttempt>,
    pub successful_step: Option<DirectionalActorStepAttempt>,
    pub random_step_fallback: bool,
    pub dos_return: i16,
}

pub const fn directional_actor_movement_attempt_order(
    requested_direction: Direction,
) -> [Direction; DIRECTIONAL_ACTOR_MOVEMENT_ATTEMPT_COUNT] {
    let clockwise_1 = requested_direction.screen_clockwise_neighbor();
    let counterclockwise_1 = requested_direction.screen_counterclockwise_neighbor();
    let clockwise_2 = clockwise_1.screen_clockwise_neighbor();
    let counterclockwise_2 = counterclockwise_1.screen_counterclockwise_neighbor();
    let clockwise_3 = clockwise_2.screen_clockwise_neighbor();
    let counterclockwise_3 = counterclockwise_2.screen_counterclockwise_neighbor();

    [
        requested_direction,
        clockwise_1,
        counterclockwise_1,
        clockwise_2,
        counterclockwise_2,
        clockwise_3,
        counterclockwise_3,
    ]
}

pub const fn actor_step_destination(
    origin: ActorMapPosition,
    direction: Direction,
) -> ActorMapPosition {
    let delta = direction.map_delta();
    ActorMapPosition {
        x: origin.x.wrapping_add(delta.dx),
        y: origin.y.wrapping_add(delta.dy),
    }
}

pub fn actor_direction_toward_target(
    source_position: ActorMapPosition,
    target_position: ActorMapPosition,
) -> Option<Direction> {
    let dx = target_position.x.wrapping_sub(source_position.x);
    let dy = target_position.y.wrapping_sub(source_position.y);
    Direction::from_delta(dx, dy)
}

pub const fn plan_actor_effective_position(
    context: ActorEffectivePositionContext,
) -> ActorEffectivePositionPlan {
    if context.is_current_actor {
        return ActorEffectivePositionPlan::RunTargetSelection {
            reason: ActorEffectivePositionTargetSelectionReason::CurrentActor,
        };
    }

    if context.pending_target_record_present
        && context.actor_state_flags & ACTOR_FLAG_PENDING_TARGET_PROMPT != 0
    {
        return ActorEffectivePositionPlan::RunTargetSelection {
            reason: ActorEffectivePositionTargetSelectionReason::PendingTargetPromptFlag,
        };
    }

    if let Some(position) = context.active_target_position {
        return ActorEffectivePositionPlan::UseActiveTargetPosition {
            position,
            dos_return: ACTOR_EFFECTIVE_POSITION_ACTIVE_TARGET_DOS_RETURN,
        };
    }

    ActorEffectivePositionPlan::UseActorMapPosition {
        position: context.map_position,
        dos_return: ACTOR_EFFECTIVE_POSITION_ACTOR_TILE_DOS_RETURN,
    }
}

pub const fn route_direct_actor_movement(
    actor_status_flags_30: ActorStatusFlags30,
    requested_direction: Direction,
) -> DirectActorMovementRoute {
    if actor_status_flags_30.uses_special_terrain_movement() {
        DirectActorMovementRoute::SpecialTerrainMovement {
            direction: requested_direction,
        }
    } else {
        DirectActorMovementRoute::NormalMovement
    }
}

pub const fn encumbrance_load_capacity_threshold(physical_capacity_score: u16) -> u16 {
    physical_capacity_score
        .wrapping_mul(ENCUMBRANCE_CAPACITY_MULTIPLIER)
        .wrapping_add(ENCUMBRANCE_CAPACITY_BASE)
}

pub fn calculate_carried_load_score(
    base_effect_score: u16,
    equipment_loadout: Option<&ActorEquipmentLoadout>,
    carried_inventory_head: Option<usize>,
    item_records: &[CarriedLoadItemRecord],
) -> CarriedLoadScoreOutcome {
    let mut contributions = Vec::new();
    let mut total_score = base_effect_score;

    if let Some(loadout) = equipment_loadout {
        for slot_index in 0..EQUIPMENT_LOAD_SLOT_COUNT {
            let cursor = loadout.slots[slot_index];
            if slot_index == 1 && cursor.is_some() && cursor == loadout.slots[0] {
                continue;
            }
            if slot_index == 2 && cursor.is_some() && cursor == loadout.slots[1] {
                continue;
            }

            add_carried_load_chain_contributions(
                CarriedLoadSource::EquipmentSlot(slot_index),
                cursor,
                item_records,
                &mut total_score,
                &mut contributions,
            );
        }
    }

    add_carried_load_chain_contributions(
        CarriedLoadSource::CarriedInventory,
        carried_inventory_head,
        item_records,
        &mut total_score,
        &mut contributions,
    );

    CarriedLoadScoreOutcome {
        base_effect_score,
        contributions,
        total_score,
    }
}

pub fn plan_encumbrance_collapse_gate<L, S>(
    is_current_actor: bool,
    actor_has_active_target: bool,
    visible_to_current_actor: bool,
    mut carried_load_score: L,
    mut physical_capacity_score: S,
) -> EncumbranceCollapseOutcome
where
    L: FnMut() -> u16,
    S: FnMut() -> u16,
{
    if !is_current_actor && !actor_has_active_target {
        return EncumbranceCollapseOutcome {
            checked_encumbrance: false,
            carried_load_score: None,
            physical_capacity_score: None,
            load_capacity_threshold: None,
            message: None,
            decision: EncumbranceMovementDecision::ContinueMovement,
            continues_to_success_turn_delay_tail: false,
        };
    }

    let carried_load_score = carried_load_score();
    let physical_capacity_score = physical_capacity_score();
    let load_capacity_threshold = encumbrance_load_capacity_threshold(physical_capacity_score);
    let collapses = (carried_load_score as i16) > (load_capacity_threshold as i16);

    if !collapses {
        return EncumbranceCollapseOutcome {
            checked_encumbrance: true,
            carried_load_score: Some(carried_load_score),
            physical_capacity_score: Some(physical_capacity_score),
            load_capacity_threshold: Some(load_capacity_threshold),
            message: None,
            decision: EncumbranceMovementDecision::ContinueMovement,
            continues_to_success_turn_delay_tail: false,
        };
    }

    EncumbranceCollapseOutcome {
        checked_encumbrance: true,
        carried_load_score: Some(carried_load_score),
        physical_capacity_score: Some(physical_capacity_score),
        load_capacity_threshold: Some(load_capacity_threshold),
        message: if is_current_actor {
            Some(EncumbranceCollapseMessage::PlayerCollapsesUnderLoad)
        } else {
            visible_to_current_actor
                .then_some(EncumbranceCollapseMessage::MonsterCollapsesUnderLoad)
        },
        decision: EncumbranceMovementDecision::CollapseConsumesTurn,
        continues_to_success_turn_delay_tail: true,
    }
}

fn add_carried_load_chain_contributions(
    source: CarriedLoadSource,
    mut cursor: Option<usize>,
    item_records: &[CarriedLoadItemRecord],
    total_score: &mut u16,
    contributions: &mut Vec<CarriedLoadContribution>,
) {
    while let Some(item_record) = cursor {
        let Some(item) = item_records.get(item_record) else {
            break;
        };
        let contribution = carried_load_item_contribution(*item);
        *total_score = total_score.wrapping_add(contribution);
        contributions.push(CarriedLoadContribution {
            source,
            item_record,
            quantity: item.quantity,
            weight_effect_word_12: item.weight_effect_word_12,
            contribution,
        });
        cursor = item.next;
    }
}

const fn carried_load_item_contribution(item: CarriedLoadItemRecord) -> u16 {
    let quantity = item.quantity as u16;
    if let Some(weight) = item.weight_effect_word_12 {
        weight.wrapping_mul(quantity)
    } else {
        quantity
    }
}

pub fn plan_airborne_actor_push_off_gate<F>(
    origin: ActorMapPosition,
    is_current_actor: bool,
    visible_to_current_actor: bool,
    mut tile_word6_at: F,
) -> AirbornePushOffOutcome
where
    F: FnMut(ActorMapPosition) -> Option<u16>,
{
    let mut checked_tiles = Vec::new();
    for direction in [
        Direction::DownLeft,
        Direction::Down,
        Direction::DownRight,
        Direction::Left,
        Direction::Right,
        Direction::UpLeft,
        Direction::Up,
        Direction::UpRight,
    ] {
        let position = actor_step_destination(origin, direction);
        let check = AirbornePushOffTileCheck {
            direction,
            position,
            tile_word6: tile_word6_at(position),
        };
        checked_tiles.push(check);

        if matches!(
            check.tile_word6,
            Some(WALL_TERRAIN_WORD6 | HARD_WALL_TERRAIN_WORD6)
        ) {
            return AirbornePushOffOutcome {
                checked_tiles,
                support_tile: Some(check),
                message: if is_current_actor {
                    Some(AirbornePushOffMessage::PlayerPushesOffWall)
                } else {
                    visible_to_current_actor.then_some(AirbornePushOffMessage::MonsterPushesOffWall)
                },
                decision: AirbornePushOffDecision::ContinueMovement,
                current_actor_failed_turn_cost: false,
            };
        }
    }

    AirbornePushOffOutcome {
        checked_tiles,
        support_tile: None,
        message: is_current_actor.then_some(AirbornePushOffMessage::PlayerFeetDangling),
        decision: AirbornePushOffDecision::Blocked,
        current_actor_failed_turn_cost: is_current_actor,
    }
}

pub const fn actor_tile_entry_position_is_in_bounds(position: ActorMapPosition) -> bool {
    position.x >= ACTOR_TILE_ENTRY_X_MIN
        && position.x <= ACTOR_TILE_ENTRY_X_MAX
        && position.y >= ACTOR_TILE_ENTRY_Y_MIN
        && position.y <= ACTOR_TILE_ENTRY_Y_MAX
}

pub fn plan_actor_tile_entry(
    position: ActorMapPosition,
    terrain_word6: u16,
    has_actor_occupant: bool,
    tile_objects: &[ActorTileEntryObjectRecord],
) -> ActorTileEntryOutcome {
    if !actor_tile_entry_position_is_in_bounds(position) {
        return ActorTileEntryOutcome {
            position,
            checked_objects: Vec::new(),
            decision: ActorTileEntryDecision::BlockedOutOfBounds,
            dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
        };
    }

    if matches!(terrain_word6, WALL_TERRAIN_WORD6 | HARD_WALL_TERRAIN_WORD6) {
        return ActorTileEntryOutcome {
            position,
            checked_objects: Vec::new(),
            decision: ActorTileEntryDecision::BlockedByTerrain,
            dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
        };
    }

    if has_actor_occupant {
        return ActorTileEntryOutcome {
            position,
            checked_objects: Vec::new(),
            decision: ActorTileEntryDecision::BlockedByActor,
            dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
        };
    }

    let mut checked_objects = Vec::new();
    for object in tile_objects.iter().copied() {
        checked_objects.push(ActorTileEntryObjectCheck {
            object_record: object.object_record,
            has_entry_blocking_effect: object.has_entry_blocking_effect,
        });

        if object.has_entry_blocking_effect {
            return ActorTileEntryOutcome {
                position,
                checked_objects,
                decision: ActorTileEntryDecision::BlockedByObjectEffect,
                dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
            };
        }
    }

    ActorTileEntryOutcome {
        position,
        checked_objects,
        decision: ActorTileEntryDecision::EnterTile,
        dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
    }
}

pub fn resolve_special_terrain_slide_movement<S, T, W, R, V, C, O>(
    actor_turn_delay: &mut ActorTurnDelay,
    context: SpecialTerrainSlideContext,
    mut strict_landing_at: S,
    mut trace_tile_at: T,
    mut wall_entry_effect_allows_slide: W,
    mut roll_1_to_20: R,
    mut visible_to_current_actor: V,
    mut actor_movement_turn_delay_cost: C,
    mut destination_object_at: O,
) -> SpecialTerrainSlideOutcome
where
    S: FnMut(ActorMapPosition) -> bool,
    T: FnMut(ActorMapPosition) -> SpecialTerrainSlideTraceTile,
    W: FnMut() -> bool,
    R: FnMut() -> u16,
    V: FnMut(ActorMapPosition) -> bool,
    C: FnMut() -> u16,
    O: FnMut(ActorMapPosition) -> Option<usize>,
{
    let mut landing_probes = Vec::new();
    let mut trace_probes = Vec::new();
    let mut target_stop_checks = Vec::new();
    let mut candidate = context.origin;
    let mut last_strict_landing = context.origin;
    let mut attempt_index = 0;

    while attempt_index < SPECIAL_TERRAIN_SLIDE_MAX_TRACE_ADVANCES {
        let allows_landing = strict_landing_at(candidate);
        landing_probes.push(SpecialTerrainSlideLandingProbe {
            attempt_index,
            stage: SpecialTerrainSlideLandingProbeStage::LoopCandidate,
            position: candidate,
            allows_landing,
        });

        if allows_landing {
            last_strict_landing = candidate;

            if let Some(active_target_position) = context.active_target_position {
                if !context.is_current_actor
                    && special_terrain_slide_target_is_near_landing(
                        candidate,
                        active_target_position,
                    )
                {
                    let roll = roll_1_to_20();
                    let stops_slide = roll < SPECIAL_TERRAIN_SLIDE_LOW_ROLL_MAX_EXCLUSIVE;
                    target_stop_checks.push(SpecialTerrainSlideTargetStopCheck {
                        landing_position: candidate,
                        active_target_position,
                        roll_1_to_20: roll,
                        stops_slide,
                    });

                    if stops_slide {
                        let final_landing = special_terrain_slide_final_landing(
                            &mut landing_probes,
                            attempt_index,
                            candidate,
                            last_strict_landing,
                            &mut strict_landing_at,
                        );
                        return finish_special_terrain_slide_landing(
                            actor_turn_delay,
                            context,
                            landing_probes,
                            trace_probes,
                            target_stop_checks,
                            final_landing,
                            SpecialTerrainSlideDecision::LandNearActiveTarget,
                            &mut roll_1_to_20,
                            &mut visible_to_current_actor,
                            &mut actor_movement_turn_delay_cost,
                            &mut destination_object_at,
                        );
                    }
                }
            }
        }

        let next_candidate = actor_step_destination(candidate, context.direction);
        let trace_tile = trace_tile_at(next_candidate);
        let mut wall_entry_effect_allowed = None;
        let mut continues_slide = trace_tile.trace_passable;

        if !continues_slide && trace_tile.terrain_word6 == WALL_TERRAIN_WORD6 {
            let allowed = wall_entry_effect_allows_slide();
            wall_entry_effect_allowed = Some(allowed);
            continues_slide = allowed;
        }

        trace_probes.push(SpecialTerrainSlideTraceProbe {
            attempt_index,
            position: next_candidate,
            trace_passable: trace_tile.trace_passable,
            terrain_word6: trace_tile.terrain_word6,
            wall_entry_effect_allowed,
            continues_slide,
        });

        if continues_slide {
            candidate = next_candidate;
            attempt_index += 1;
            continue;
        }

        if attempt_index == 0 && !context.is_current_actor {
            return SpecialTerrainSlideOutcome {
                origin: context.origin,
                direction: context.direction,
                landing_probes,
                trace_probes,
                target_stop_checks,
                final_landing: None,
                placement: None,
                sound_check: None,
                object_interaction: None,
                applied_turn_delay: None,
                accumulated_turn_delay: actor_turn_delay.accumulated_delay,
                decision: SpecialTerrainSlideDecision::BlockedOnFirstTraceForNonCurrentActor,
                dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
            };
        }

        return finish_special_terrain_slide_after_blocked_trace(
            actor_turn_delay,
            context,
            landing_probes,
            trace_probes,
            target_stop_checks,
            last_strict_landing,
            next_candidate,
            &mut roll_1_to_20,
            &mut visible_to_current_actor,
            &mut actor_movement_turn_delay_cost,
            &mut destination_object_at,
        );
    }

    let final_landing = special_terrain_slide_final_landing(
        &mut landing_probes,
        attempt_index,
        candidate,
        last_strict_landing,
        &mut strict_landing_at,
    );
    finish_special_terrain_slide_landing(
        actor_turn_delay,
        context,
        landing_probes,
        trace_probes,
        target_stop_checks,
        final_landing,
        SpecialTerrainSlideDecision::LandAfterTraceLimit,
        &mut roll_1_to_20,
        &mut visible_to_current_actor,
        &mut actor_movement_turn_delay_cost,
        &mut destination_object_at,
    )
}

fn special_terrain_slide_final_landing<S>(
    landing_probes: &mut Vec<SpecialTerrainSlideLandingProbe>,
    attempt_index: usize,
    candidate: ActorMapPosition,
    last_strict_landing: ActorMapPosition,
    strict_landing_at: &mut S,
) -> ActorMapPosition
where
    S: FnMut(ActorMapPosition) -> bool,
{
    let allows_landing = strict_landing_at(candidate);
    landing_probes.push(SpecialTerrainSlideLandingProbe {
        attempt_index,
        stage: SpecialTerrainSlideLandingProbeStage::FinalLandingCandidate,
        position: candidate,
        allows_landing,
    });

    if allows_landing {
        candidate
    } else {
        last_strict_landing
    }
}

fn finish_special_terrain_slide_landing<R, V, C, O>(
    actor_turn_delay: &mut ActorTurnDelay,
    context: SpecialTerrainSlideContext,
    landing_probes: Vec<SpecialTerrainSlideLandingProbe>,
    trace_probes: Vec<SpecialTerrainSlideTraceProbe>,
    target_stop_checks: Vec<SpecialTerrainSlideTargetStopCheck>,
    final_landing: ActorMapPosition,
    decision: SpecialTerrainSlideDecision,
    roll_1_to_20: &mut R,
    visible_to_current_actor: &mut V,
    actor_movement_turn_delay_cost: &mut C,
    destination_object_at: &mut O,
) -> SpecialTerrainSlideOutcome
where
    R: FnMut() -> u16,
    V: FnMut(ActorMapPosition) -> bool,
    C: FnMut() -> u16,
    O: FnMut(ActorMapPosition) -> Option<usize>,
{
    let placement = special_terrain_slide_placement(final_landing);
    let sound_check =
        special_terrain_slide_sound_check(final_landing, roll_1_to_20, visible_to_current_actor);
    let object_interaction = special_terrain_slide_object_interaction(
        context.is_current_actor,
        final_landing,
        destination_object_at,
    );
    let applied_turn_delay = actor_movement_turn_delay_cost();
    actor_turn_delay.accumulated_delay = actor_turn_delay
        .accumulated_delay
        .wrapping_add(applied_turn_delay);

    SpecialTerrainSlideOutcome {
        origin: context.origin,
        direction: context.direction,
        landing_probes,
        trace_probes,
        target_stop_checks,
        final_landing: Some(final_landing),
        placement: Some(placement),
        sound_check: Some(sound_check),
        object_interaction,
        applied_turn_delay: Some(applied_turn_delay),
        accumulated_turn_delay: actor_turn_delay.accumulated_delay,
        decision,
        dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
    }
}

fn finish_special_terrain_slide_after_blocked_trace<R, V, C, O>(
    actor_turn_delay: &mut ActorTurnDelay,
    context: SpecialTerrainSlideContext,
    landing_probes: Vec<SpecialTerrainSlideLandingProbe>,
    trace_probes: Vec<SpecialTerrainSlideTraceProbe>,
    target_stop_checks: Vec<SpecialTerrainSlideTargetStopCheck>,
    final_landing: ActorMapPosition,
    blocked_trace_position: ActorMapPosition,
    roll_1_to_20: &mut R,
    visible_to_current_actor: &mut V,
    actor_movement_turn_delay_cost: &mut C,
    destination_object_at: &mut O,
) -> SpecialTerrainSlideOutcome
where
    R: FnMut() -> u16,
    V: FnMut(ActorMapPosition) -> bool,
    C: FnMut() -> u16,
    O: FnMut(ActorMapPosition) -> Option<usize>,
{
    let sound_check =
        special_terrain_slide_sound_check(context.origin, roll_1_to_20, visible_to_current_actor);
    let placement = special_terrain_slide_placement(final_landing);
    let applied_turn_delay = actor_movement_turn_delay_cost();
    actor_turn_delay.accumulated_delay = actor_turn_delay
        .accumulated_delay
        .wrapping_add(applied_turn_delay);
    let object_interaction = special_terrain_slide_object_interaction(
        context.is_current_actor,
        blocked_trace_position,
        destination_object_at,
    );

    SpecialTerrainSlideOutcome {
        origin: context.origin,
        direction: context.direction,
        landing_probes,
        trace_probes,
        target_stop_checks,
        final_landing: Some(final_landing),
        placement: Some(placement),
        sound_check: Some(sound_check),
        object_interaction,
        applied_turn_delay: Some(applied_turn_delay),
        accumulated_turn_delay: actor_turn_delay.accumulated_delay,
        decision: SpecialTerrainSlideDecision::LandAfterBlockedTrace,
        dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
    }
}

const fn special_terrain_slide_placement(
    destination: ActorMapPosition,
) -> SpecialTerrainSlidePlacement {
    SpecialTerrainSlidePlacement {
        removes_origin_actor_occupancy: true,
        places_destination_actor_occupancy: true,
        destination,
    }
}

fn special_terrain_slide_sound_check<R, V>(
    visibility_position: ActorMapPosition,
    roll_1_to_20: &mut R,
    visible_to_current_actor: &mut V,
) -> SpecialTerrainSlideSoundCheck
where
    R: FnMut() -> u16,
    V: FnMut(ActorMapPosition) -> bool,
{
    let roll = roll_1_to_20();
    if roll >= SPECIAL_TERRAIN_SLIDE_LOW_ROLL_MAX_EXCLUSIVE {
        return SpecialTerrainSlideSoundCheck {
            visibility_position,
            roll_1_to_20: roll,
            visible_to_current_actor: None,
            sound_effect: None,
        };
    }

    let visible = visible_to_current_actor(visibility_position);
    SpecialTerrainSlideSoundCheck {
        visibility_position,
        roll_1_to_20: roll,
        visible_to_current_actor: Some(visible),
        sound_effect: visible.then(|| {
            OriginalSoundEffect::from_selector(SPECIAL_TERRAIN_SLIDE_SOUND_SELECTOR)
                .expect("selector 10 is a recovered PC speaker effect")
        }),
    }
}

fn special_terrain_slide_object_interaction<O>(
    is_current_actor: bool,
    position: ActorMapPosition,
    destination_object_at: &mut O,
) -> Option<SuccessfulMovementObjectInteractionCall>
where
    O: FnMut(ActorMapPosition) -> Option<usize>,
{
    if !is_current_actor {
        return None;
    }

    destination_object_at(position).map(|object_record| SuccessfulMovementObjectInteractionCall {
        object_record,
        mode: SPECIAL_TERRAIN_SLIDE_OBJECT_INTERACTION_MODE,
    })
}

fn special_terrain_slide_target_is_near_landing(
    landing_position: ActorMapPosition,
    active_target_position: ActorMapPosition,
) -> bool {
    special_terrain_slide_abs_i16(landing_position.x.wrapping_sub(active_target_position.x)) <= 1
        && special_terrain_slide_abs_i16(landing_position.y.wrapping_sub(active_target_position.y))
            <= 1
}

const fn special_terrain_slide_abs_i16(value: i16) -> i16 {
    if value < 0 {
        value.wrapping_neg()
    } else {
        value
    }
}

pub fn plan_standing_tile_trap_movement_gate(
    actor_status_flags_30: ActorStatusFlags30,
    current_tile_objects: &[StandingTileTrapObjectRecord],
) -> StandingTileTrapMovementOutcome {
    if !actor_status_flags_30.is_stuck_in_tile_trap() {
        return StandingTileTrapMovementOutcome {
            checked_objects: Vec::new(),
            trap_effect_call: None,
            clears_stuck_flag: false,
            continues_to_normal_movement: true,
            returns_success_without_turn_delay: false,
            decision: StandingTileTrapMovementDecision::ContinueNormalMovement,
        };
    }

    let mut checked_objects = Vec::new();
    for object in current_tile_objects.iter().copied() {
        checked_objects.push(object);

        let effect_kind = if object.has_pit_trap_effect {
            Some(StandingTileTrapEffectKind::PitTrap)
        } else if object.has_web_trap_effect {
            Some(StandingTileTrapEffectKind::WebTrap)
        } else {
            None
        };

        if let Some(effect_kind) = effect_kind {
            return StandingTileTrapMovementOutcome {
                checked_objects,
                trap_effect_call: Some(StandingTileTrapEffectCall {
                    object_record: object.object_record,
                    effect_kind,
                    effect_code: effect_kind.effect_code(),
                }),
                clears_stuck_flag: false,
                continues_to_normal_movement: false,
                returns_success_without_turn_delay: true,
                decision: StandingTileTrapMovementDecision::ResolveTrapEffectAndReturnSuccess,
            };
        }
    }

    StandingTileTrapMovementOutcome {
        checked_objects,
        trap_effect_call: None,
        clears_stuck_flag: true,
        continues_to_normal_movement: true,
        returns_success_without_turn_delay: false,
        decision: StandingTileTrapMovementDecision::ContinueNormalMovement,
    }
}

pub fn resolve_standing_pit_trap_effect<F>(
    actor_turn_delay: &mut ActorTurnDelay,
    mut actor_movement_turn_delay_cost: F,
) -> StandingPitTrapEffectOutcome
where
    F: FnMut() -> u16,
{
    let applied_turn_delay = actor_movement_turn_delay_cost();
    actor_turn_delay.accumulated_delay = actor_turn_delay
        .accumulated_delay
        .wrapping_add(applied_turn_delay);

    StandingPitTrapEffectOutcome {
        message: StandingPitTrapMessage::StillStuckInPit,
        applied_turn_delay,
        accumulated_turn_delay: actor_turn_delay.accumulated_delay,
        dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
    }
}

pub fn resolve_standing_web_trap_stuck_turn<F>(
    actor_turn_delay: &mut ActorTurnDelay,
    is_current_actor: bool,
    mut actor_movement_turn_delay_cost: F,
) -> StandingWebTrapStuckTurnOutcome
where
    F: FnMut() -> u16,
{
    let applied_turn_delay = actor_movement_turn_delay_cost();
    actor_turn_delay.accumulated_delay = actor_turn_delay
        .accumulated_delay
        .wrapping_add(applied_turn_delay);

    StandingWebTrapStuckTurnOutcome {
        message: is_current_actor.then_some(StandingWebTrapStuckMessage::PlayerStillStuckInWeb),
        applied_turn_delay,
        accumulated_turn_delay: actor_turn_delay.accumulated_delay,
        dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
    }
}

pub const fn plan_web_trap_entry_effect(
    is_current_actor: bool,
    visible_to_current_actor: bool,
    physical_capacity_score: i16,
    web_strength_word_12: i16,
    duration_seed: u16,
) -> WebTrapEntryEffectOutcome {
    let web_strength_reduction = web_strength_word_12 / WEB_TRAP_ESCAPE_STRENGTH_DIVISOR;
    let escape_margin_score = physical_capacity_score.wrapping_sub(web_strength_reduction);

    if escape_margin_score > WEB_TRAP_ESCAPE_MARGIN_THRESHOLD {
        return WebTrapEntryEffectOutcome {
            physical_capacity_score,
            web_strength_word_12,
            web_strength_reduction,
            escape_margin_score,
            message: if is_current_actor {
                Some(WebTrapEntryMessage::PlayerRipsThroughWeb)
            } else if visible_to_current_actor {
                Some(WebTrapEntryMessage::VisibleMonsterRipsThroughWeb)
            } else {
                None
            },
            sets_stuck_in_tile_trap_flag: false,
            stuck_turn_schedule: None,
            decision: WebTrapEntryDecision::RipsFree,
            dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
        };
    }

    WebTrapEntryEffectOutcome {
        physical_capacity_score,
        web_strength_word_12,
        web_strength_reduction,
        escape_margin_score,
        message: if is_current_actor {
            Some(WebTrapEntryMessage::PlayerSticksToWeb)
        } else if visible_to_current_actor {
            Some(WebTrapEntryMessage::VisibleMonsterSticksToWeb)
        } else {
            None
        },
        sets_stuck_in_tile_trap_flag: true,
        stuck_turn_schedule: Some(WebTrapStuckTurnSchedule {
            callback_selector: WEB_TRAP_STUCK_TURN_CALLBACK_SELECTOR,
            mode: WEB_TRAP_STUCK_TURN_MODE,
            duration_seed,
            delay: duration_seed.wrapping_mul(WEB_TRAP_STUCK_TURN_DELAY_MULTIPLIER),
        }),
        decision: WebTrapEntryDecision::SticksToWeb,
        dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
    }
}

pub fn plan_occupied_actor_movement_gate<F>(
    context: OccupiedActorMovementContext,
    mut reaction_roll_1_to_10: F,
) -> OccupiedActorMovementOutcome
where
    F: FnMut() -> u16,
{
    if context.mover_is_current_actor {
        return OccupiedActorMovementOutcome {
            decision: OccupiedActorMovementDecision::CurrentActorInteraction,
            reaction_roll_1_to_10: None,
            reset_destination_control: false,
            message: None,
        };
    }

    if context.destination_actor_is_current_actor
        || (context.mover_has_active_target && context.destination_actor_has_active_target)
    {
        return OccupiedActorMovementOutcome {
            decision: OccupiedActorMovementDecision::BlockMovement,
            reaction_roll_1_to_10: None,
            reset_destination_control: false,
            message: None,
        };
    }

    let reaction_roll = reaction_roll_1_to_10();
    if reaction_roll >= OCCUPIED_ACTOR_CONTROL_RESET_ROLL_MAX_EXCLUSIVE {
        return OccupiedActorMovementOutcome {
            decision: OccupiedActorMovementDecision::BlockMovement,
            reaction_roll_1_to_10: Some(reaction_roll),
            reset_destination_control: false,
            message: None,
        };
    }

    let message = (context.destination_actor_has_active_target_after_control_reset
        && context.destination_actor_flags_2d & ACTOR_FLAG_SPELLCAST_INTERRUPTIBLE_WHEN_BUMPED
            != 0
        && context.destination_visible_to_current_actor)
        .then_some(OccupiedActorMovementMessage::SpellcastInterrupted);

    OccupiedActorMovementOutcome {
        decision: OccupiedActorMovementDecision::BlockMovement,
        reaction_roll_1_to_10: Some(reaction_roll),
        reset_destination_control: true,
        message,
    }
}

pub fn finish_current_actor_occupied_actor_interaction<C>(
    actor_turn_delay: &mut ActorTurnDelay,
    context: CurrentActorOccupiedActorInteractionContext,
    mut current_actor_movement_turn_delay_cost: C,
) -> CurrentActorOccupiedActorInteractionOutcome
where
    C: FnMut() -> i16,
{
    let hit_sound_effect = context.attack_connected.then(|| {
        OriginalSoundEffect::from_selector(CURRENT_ACTOR_OCCUPIED_ACTOR_HIT_SOUND_SELECTOR)
            .expect("selector 1 is a recovered PC speaker effect")
    });
    let apply_hit_effect = context.attack_connected;
    let attack_timing = resolve_attack_turn_delay_divisor(
        context.current_actor_combat_power_score,
        context.current_actor_physical_capacity_effect_score,
        context.current_actor_attack_turn_delay_loadout,
    );
    let attack_turn_delay_divisor = attack_timing.final_divisor;
    assert_ne!(
        attack_turn_delay_divisor, 0,
        "original occupied-actor interaction divisor must not be zero"
    );
    let base_movement_turn_delay_cost = current_actor_movement_turn_delay_cost();
    let applied_turn_delay =
        (base_movement_turn_delay_cost / attack_turn_delay_divisor).wrapping_add(1);
    actor_turn_delay.accumulated_delay = actor_turn_delay
        .accumulated_delay
        .wrapping_add(applied_turn_delay as u16);

    CurrentActorOccupiedActorInteractionOutcome {
        attack_connected: context.attack_connected,
        hit_sound_effect,
        apply_hit_effect,
        attack_timing,
        attack_turn_delay_divisor,
        base_movement_turn_delay_cost,
        applied_turn_delay,
        accumulated_turn_delay: actor_turn_delay.accumulated_delay,
        dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
    }
}

pub fn plan_empty_destination_movement_entry<F>(
    is_current_actor: bool,
    destination_allows_entry: bool,
    destination_tile_word6: u16,
    mut wall_entry_effect_allows_movement: F,
) -> EmptyDestinationMovementOutcome
where
    F: FnMut() -> bool,
{
    if destination_allows_entry {
        return EmptyDestinationMovementOutcome {
            destination_tile_word6,
            checked_wall_entry_effect: false,
            wall_entry_effect_allowed: None,
            decision: EmptyDestinationMovementDecision::EnterDestination,
        };
    }

    if destination_tile_word6 == WALL_TERRAIN_WORD6 {
        let wall_entry_effect_allowed = wall_entry_effect_allows_movement();
        if wall_entry_effect_allowed {
            return EmptyDestinationMovementOutcome {
                destination_tile_word6,
                checked_wall_entry_effect: true,
                wall_entry_effect_allowed: Some(true),
                decision: EmptyDestinationMovementDecision::EnterDestination,
            };
        }

        if !is_current_actor {
            return EmptyDestinationMovementOutcome {
                destination_tile_word6,
                checked_wall_entry_effect: true,
                wall_entry_effect_allowed: Some(false),
                decision: EmptyDestinationMovementDecision::BlockMovement,
            };
        }
    } else if !is_current_actor {
        return EmptyDestinationMovementOutcome {
            destination_tile_word6,
            checked_wall_entry_effect: false,
            wall_entry_effect_allowed: None,
            decision: EmptyDestinationMovementDecision::BlockMovement,
        };
    }

    let decision = if matches!(
        destination_tile_word6,
        WALL_TERRAIN_WORD6 | HARD_WALL_TERRAIN_WORD6
    ) {
        EmptyDestinationMovementDecision::CurrentActorWallDigging
    } else {
        EmptyDestinationMovementDecision::CurrentActorBlockedDestinationObject
    };

    EmptyDestinationMovementOutcome {
        destination_tile_word6,
        checked_wall_entry_effect: destination_tile_word6 == WALL_TERRAIN_WORD6,
        wall_entry_effect_allowed: (destination_tile_word6 == WALL_TERRAIN_WORD6).then_some(false),
        decision,
    }
}

pub const fn select_held_wall_digging_tool(
    first_held_item: Option<HeldWallDiggingToolCandidate>,
    second_held_item: Option<HeldWallDiggingToolCandidate>,
) -> Option<HeldWallDiggingToolCandidate> {
    if let Some(candidate) = first_held_item {
        if candidate.is_usable_wall_digging_tool() {
            return Some(candidate);
        }
    }

    if let Some(candidate) = second_held_item {
        if candidate.is_usable_wall_digging_tool() {
            return Some(candidate);
        }
    }

    None
}

pub fn plan_current_actor_wall_digging<F, G>(
    first_held_item: Option<HeldWallDiggingToolCandidate>,
    second_held_item: Option<HeldWallDiggingToolCandidate>,
    mut chance_roll_1_to_100: F,
    mut digging_effect_score: G,
) -> CurrentActorWallDiggingOutcome
where
    F: FnMut() -> i16,
    G: FnMut() -> i16,
{
    let Some(selected_tool) = select_held_wall_digging_tool(first_held_item, second_held_item)
    else {
        return CurrentActorWallDiggingOutcome {
            selected_tool: None,
            hit_wall_sound_effect: None,
            messages: Vec::new(),
            chance_roll_1_to_100: None,
            digging_effect_score: None,
            wall_terrain_replaced: false,
            call_blocked_wall_handler: true,
            decision: CurrentActorWallDiggingDecision::BlockedWithoutTool,
        };
    };

    let hit_wall_sound_effect = Some(
        OriginalSoundEffect::from_selector(CURRENT_ACTOR_WALL_DIGGING_SOUND_SELECTOR)
            .expect("selector 4 is a recovered PC speaker effect"),
    );
    let chance_roll = chance_roll_1_to_100();
    let effect_score = digging_effect_score();
    let wall_terrain_replaced = chance_roll <= effect_score;
    let mut messages = vec![WallDiggingMessage::PlayerStartsDigging];

    let decision = if wall_terrain_replaced {
        messages.push(WallDiggingMessage::PlayerDigsThroughWall);
        CurrentActorWallDiggingDecision::WallDugThrough
    } else {
        messages.push(WallDiggingMessage::PlayerDiggingIsTiring);
        CurrentActorWallDiggingDecision::DiggingFatiguesPlayer
    };

    CurrentActorWallDiggingOutcome {
        selected_tool: Some(selected_tool),
        hit_wall_sound_effect,
        messages,
        chance_roll_1_to_100: Some(chance_roll),
        digging_effect_score: Some(effect_score),
        wall_terrain_replaced,
        call_blocked_wall_handler: false,
        decision,
    }
}

pub const fn plan_blocked_destination_object_interaction(
    destination_object: Option<BlockedDestinationObjectRecord>,
) -> BlockedDestinationObjectInteractionOutcome {
    let effect_call = if let Some(object) = destination_object {
        Some(BlockedDestinationObjectEffectCall {
            object_record: object.object_record,
            child_effect_head: object.child_effect_head,
            effect_code: BLOCKED_DESTINATION_OBJECT_EFFECT_CODE,
        })
    } else {
        None
    };

    BlockedDestinationObjectInteractionOutcome {
        effect_call,
        continues_to_blocked_tail: true,
    }
}

pub fn finish_successful_direct_actor_movement<F>(
    actor_turn_delay: &mut ActorTurnDelay,
    destination: ActorMapPosition,
    is_current_actor: bool,
    destination_object: Option<usize>,
    mut actor_movement_turn_delay_cost: F,
) -> SuccessfulDirectActorMovementOutcome
where
    F: FnMut() -> u16,
{
    let current_actor_step_sound_effect = is_current_actor.then(|| {
        OriginalSoundEffect::from_selector(CURRENT_ACTOR_SUCCESSFUL_STEP_SOUND_SELECTOR)
            .expect("selector 0 is a recovered PC speaker effect")
    });
    let destination_object_checked = is_current_actor;
    let destination_object_interaction = if is_current_actor {
        destination_object.map(|object_record| SuccessfulMovementObjectInteractionCall {
            object_record,
            mode: SUCCESSFUL_MOVEMENT_DESTINATION_OBJECT_MODE,
        })
    } else {
        None
    };
    let applied_turn_delay = actor_movement_turn_delay_cost();
    actor_turn_delay.accumulated_delay = actor_turn_delay
        .accumulated_delay
        .wrapping_add(applied_turn_delay);

    SuccessfulDirectActorMovementOutcome {
        placement: SuccessfulMovementPlacement {
            destination,
            clears_previous_actor_tile: true,
        },
        current_actor_step_sound_effect,
        destination_object_checked,
        destination_object_interaction,
        applied_turn_delay,
        accumulated_turn_delay: actor_turn_delay.accumulated_delay,
        dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
    }
}

pub fn finish_blocked_direct_actor_movement<F>(
    actor_turn_delay: &mut ActorTurnDelay,
    is_current_actor: bool,
    mut current_actor_movement_turn_delay_cost: F,
) -> BlockedDirectActorMovementOutcome
where
    F: FnMut() -> u16,
{
    let applied_current_actor_cost = if is_current_actor {
        let cost = current_actor_movement_turn_delay_cost();
        actor_turn_delay.accumulated_delay = actor_turn_delay.accumulated_delay.wrapping_add(cost);
        Some(cost)
    } else {
        None
    };

    BlockedDirectActorMovementOutcome {
        applied_current_actor_cost,
        accumulated_turn_delay: actor_turn_delay.accumulated_delay,
        dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
    }
}

pub const fn resolve_actor_movement_turn_delay_cost(
    descriptor_base_turn_delay_cost: u8,
    effect_adjusted_turn_delay_cost: i16,
    is_current_actor: bool,
) -> ActorMovementTurnDelayCost {
    let minimum_turn_delay_cost = if is_current_actor {
        CURRENT_ACTOR_MOVEMENT_TURN_DELAY_MINIMUM
    } else {
        ACTOR_MOVEMENT_TURN_DELAY_MINIMUM
    };

    let resolved_turn_delay_cost = if is_current_actor
        && effect_adjusted_turn_delay_cost < CURRENT_ACTOR_MOVEMENT_TURN_DELAY_MINIMUM as i16
    {
        CURRENT_ACTOR_MOVEMENT_TURN_DELAY_MINIMUM
    } else if effect_adjusted_turn_delay_cost <= 0 {
        ACTOR_MOVEMENT_TURN_DELAY_MINIMUM
    } else {
        effect_adjusted_turn_delay_cost as u16
    };

    ActorMovementTurnDelayCost {
        descriptor_base_turn_delay_cost,
        effect_code: ACTOR_MOVEMENT_TURN_DELAY_EFFECT_CODE,
        effect_adjusted_turn_delay_cost,
        minimum_turn_delay_cost,
        resolved_turn_delay_cost,
    }
}

pub fn finish_actor_turn_upkeep<R, C>(
    actor_turn_delay: &mut ActorTurnDelay,
    actor_flags_2d: u8,
    is_current_actor: bool,
    natural_recovery_state: &mut ActorNaturalRecoveryState,
    removable_effect_record: Option<usize>,
    mut recovery_roll_1_to_20: R,
    mut actor_movement_turn_delay_cost: C,
) -> ActorTurnUpkeepOutcome
where
    R: FnMut() -> u16,
    C: FnMut() -> u16,
{
    if actor_flags_2d & ACTOR_TURN_UPKEEP_DISABLED_FLAG_2D != 0 {
        return ActorTurnUpkeepOutcome {
            skipped_disabled_actor: true,
            current_actor_recovery_roll_1_to_20: None,
            natural_recovery: None,
            removed_effect: None,
            applied_turn_delay: None,
            accumulated_turn_delay: actor_turn_delay.accumulated_delay,
            refresh_current_actor_display: false,
            dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
        };
    }

    let mut current_actor_recovery_roll_1_to_20 = None;
    let mut natural_recovery = None;
    if is_current_actor {
        let recovery_roll = recovery_roll_1_to_20();
        current_actor_recovery_roll_1_to_20 = Some(recovery_roll);
        if recovery_roll < ACTOR_TURN_UPKEEP_RECOVERY_MAX_EXCLUSIVE {
            natural_recovery = Some(apply_actor_turn_natural_recovery(natural_recovery_state));
        }
    }

    let removed_effect =
        removable_effect_record.map(|effect_record| ActorTurnUpkeepEffectRemoval {
            effect_record,
            effect_code: ACTOR_TURN_UPKEEP_TIREDNESS_EFFECT_CODE,
            show_less_tired_message: is_current_actor,
            refresh_hit_point_display_after_notice: is_current_actor,
        });

    let applied_turn_delay = actor_movement_turn_delay_cost();
    actor_turn_delay.accumulated_delay = actor_turn_delay
        .accumulated_delay
        .wrapping_add(applied_turn_delay);

    ActorTurnUpkeepOutcome {
        skipped_disabled_actor: false,
        current_actor_recovery_roll_1_to_20,
        natural_recovery,
        removed_effect,
        applied_turn_delay: Some(applied_turn_delay),
        accumulated_turn_delay: actor_turn_delay.accumulated_delay,
        refresh_current_actor_display: is_current_actor,
        dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
    }
}

fn apply_actor_turn_natural_recovery(
    state: &mut ActorNaturalRecoveryState,
) -> ActorTurnUpkeepNaturalRecovery {
    let hit_point_recovery_amount =
        actor_turn_upkeep_recovery_amount(state.hit_point_recovery_rate);
    let updated_hit_points = state
        .current_hit_points
        .wrapping_add(hit_point_recovery_amount as u16);
    state.current_hit_points = if (updated_hit_points as i16) > (state.max_hit_points as i16) {
        state.max_hit_points
    } else {
        updated_hit_points
    };

    let magic_energy_recovery_amount =
        actor_turn_upkeep_recovery_amount(state.magic_energy_recovery_rate) as u8;
    let updated_magic_energy = state
        .current_magic_energy
        .wrapping_add(magic_energy_recovery_amount);
    state.current_magic_energy = if updated_magic_energy > state.max_magic_energy {
        state.max_magic_energy
    } else {
        updated_magic_energy
    };

    ActorTurnUpkeepNaturalRecovery {
        hit_point_recovery_amount,
        magic_energy_recovery_amount,
        refresh_hit_point_display: true,
        refresh_magic_energy_display: true,
    }
}

pub const fn actor_turn_upkeep_recovery_amount(recovery_rate: u8) -> i16 {
    recovery_rate as i16 / ACTOR_TURN_UPKEEP_RECOVERY_DIVISOR + 1
}

pub fn plan_directional_actor_movement<F>(
    requested_direction: Direction,
    mut try_direction: F,
) -> DirectionalActorMovementOutcome
where
    F: FnMut(Direction) -> bool,
{
    let mut attempted_directions = Vec::new();
    for direction in directional_actor_movement_attempt_order(requested_direction) {
        attempted_directions.push(direction);
        if try_direction(direction) {
            return DirectionalActorMovementOutcome {
                requested_direction,
                attempted_directions,
                successful_direction: Some(direction),
                random_step_fallback: false,
                dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
            };
        }
    }

    DirectionalActorMovementOutcome {
        requested_direction,
        attempted_directions,
        successful_direction: None,
        random_step_fallback: true,
        dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
    }
}

pub fn plan_directional_actor_step<F>(
    origin: ActorMapPosition,
    requested_direction: Direction,
    mut try_step: F,
) -> DirectionalActorStepOutcome
where
    F: FnMut(DirectionalActorStepAttempt) -> bool,
{
    let mut attempted_steps = Vec::new();
    for direction in directional_actor_movement_attempt_order(requested_direction) {
        let attempt = DirectionalActorStepAttempt {
            direction,
            destination: actor_step_destination(origin, direction),
        };
        attempted_steps.push(attempt);
        if try_step(attempt) {
            return DirectionalActorStepOutcome {
                origin,
                requested_direction,
                attempted_steps,
                successful_step: Some(attempt),
                random_step_fallback: false,
                dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
            };
        }
    }

    DirectionalActorStepOutcome {
        origin,
        requested_direction,
        attempted_steps,
        successful_step: None,
        random_step_fallback: true,
        dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
    }
}

/// Child-effect kind that marks a tile-chain record as non-countable for the
/// player-tile look helper `0d1c6` (`41d:2648` search key `0x55`).
pub const PLAYER_TILE_LOOK_SKIP_EFFECT_KIND: u16 = 0x55;

/// Actor flag `+30 & 0x20` — dangling/airborne posture used by `0d1c6`.
pub const PLAYER_TILE_LOOK_AIRBORNE_FLAG: u8 = 0x20;

/// Actor flag `+30 & 0x10` — flying posture used by `0d1c6`.
pub const PLAYER_TILE_LOOK_FLYING_FLAG: u8 = 0x10;

/// Messages emitted by the player-tile object look helper `0d1c6`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PlayerTileObjectLookMessage {
    StumbleOverSomething,
    SeePileOfStuff,
    HoverOverItem,
    StandOnItem,
    SitOnThronePrompt,
}

/// Outcomes of `0d1c6` after the current-player / tile-word2 gate.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PlayerTileObjectLookDecision {
    /// Null actor, tile source ≠ current player, or zero countable objects.
    Silent,
    /// Visibility helper `041d:1128` rejected the tile.
    Stumble,
    /// More than one countable object on the tile.
    Pile,
    /// Exactly one countable object; prefix depends on airborne/flying flags.
    /// Stand path may also raise the throne y/n prompt when the object's
    /// descriptor table entry is the throne template (`DS:0x3f56`).
    DescribeSingle { hover: bool, throne_prompt: bool },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PlayerTileObjectLookPlan {
    pub decision: PlayerTileObjectLookDecision,
    pub message: Option<PlayerTileObjectLookMessage>,
    /// Secondary message after a stand-on description (throne y/n).
    pub followup_message: Option<PlayerTileObjectLookMessage>,
    /// When [`PlayerTileObjectLookDecision::DescribeSingle`], the sole counted
    /// object record index for `0d01:05e5` / [`crate::game::runtime`] name build.
    pub named_object: Option<usize>,
    /// `y` accepted on the throne prompt → call adventure-effect `254c:2a2c`.
    pub invoke_throne_effect: bool,
}

/// Gameplay core of player-tile object look/inspect `0d1c6` (mid `0d25c`).
///
/// Preconditions already applied by the caller:
/// - actor far pointer non-null
/// - tile at actor `+0d/+0e` word2 resolves through `[40ac:000e]` to the
///   **current player** record (global `[4057:0143]/[4057:0145]`)
///
/// `countable_object_indices` is the ordered list of chain records that would
/// increment `si` in the original (records whose child chain lacks effect
/// kind [`PLAYER_TILE_LOOK_SKIP_EFFECT_KIND`], after continuation-span walks).
/// `tile_visible` is the first `041d:1128` / `052f8` result. Hover posture
/// re-calls that helper; pass the second result as `hover_recheck_visible`.
/// `is_throne_descriptor` is the stand-path compare of the object's stride-11
/// descriptor row against `DS:0x3f56`. `throne_yes` is `'y'` / `0x79`.
pub fn plan_player_tile_object_look(
    countable_object_indices: &[usize],
    tile_visible: bool,
    actor_status_flags: u8,
    hover_recheck_visible: bool,
    is_throne_descriptor: bool,
    throne_yes: bool,
) -> PlayerTileObjectLookPlan {
    let silent = || PlayerTileObjectLookPlan {
        decision: PlayerTileObjectLookDecision::Silent,
        message: None,
        followup_message: None,
        named_object: None,
        invoke_throne_effect: false,
    };

    let count = countable_object_indices.len();
    if count == 0 {
        return silent();
    }

    if !tile_visible {
        return PlayerTileObjectLookPlan {
            decision: PlayerTileObjectLookDecision::Stumble,
            message: Some(PlayerTileObjectLookMessage::StumbleOverSomething),
            followup_message: None,
            named_object: None,
            invoke_throne_effect: false,
        };
    }

    if count > 1 {
        return PlayerTileObjectLookPlan {
            decision: PlayerTileObjectLookDecision::Pile,
            message: Some(PlayerTileObjectLookMessage::SeePileOfStuff),
            followup_message: None,
            named_object: None,
            invoke_throne_effect: false,
        };
    }

    let named_object = Some(countable_object_indices[0]);
    let hover = actor_status_flags & PLAYER_TILE_LOOK_AIRBORNE_FLAG != 0
        || actor_status_flags & PLAYER_TILE_LOOK_FLYING_FLAG != 0;

    if hover {
        if !hover_recheck_visible {
            return silent();
        }
        return PlayerTileObjectLookPlan {
            decision: PlayerTileObjectLookDecision::DescribeSingle {
                hover: true,
                throne_prompt: false,
            },
            message: Some(PlayerTileObjectLookMessage::HoverOverItem),
            followup_message: None,
            named_object,
            invoke_throne_effect: false,
        };
    }

    let throne_prompt = is_throne_descriptor;
    PlayerTileObjectLookPlan {
        decision: PlayerTileObjectLookDecision::DescribeSingle {
            hover: false,
            throne_prompt,
        },
        message: Some(PlayerTileObjectLookMessage::StandOnItem),
        followup_message: throne_prompt.then_some(PlayerTileObjectLookMessage::SitOnThronePrompt),
        named_object,
        invoke_throne_effect: throne_prompt && throne_yes,
    }
}

/// Count records in a linked item/object chain the way `0d1c6` increments `si`:
/// each record whose child-effect list lacks kind `0x55` is countable. Span
/// continuation (`+10 & 1` / `& 0x10`) and descriptor `+1f & 0x8000` walks are
/// left to the caller when building `child_effect_heads` / advancing the chain;
/// this helper only applies the per-record skip-effect gate.
pub fn count_player_tile_look_objects(
    chain: &[Option<usize>],
    child_effect_heads: &[Option<usize>],
    child_effects: &[crate::game::linked_record::LinkedRecord],
) -> Vec<usize> {
    use crate::game::linked_record::find_first_by_primary_word;

    let mut counted = Vec::new();
    for &maybe_idx in chain {
        let Some(idx) = maybe_idx else {
            continue;
        };
        let effect_head = child_effect_heads.get(idx).copied().flatten();
        if find_first_by_primary_word(
            child_effects,
            effect_head,
            PLAYER_TILE_LOOK_SKIP_EFFECT_KIND,
        )
        .is_none()
        {
            counted.push(idx);
        }
    }
    counted
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn actor_flagged_update_selects_branch_by_flag() {
        // Flag set: charge turn delay into +0x24.
        assert_eq!(
            plan_actor_flagged_update(ACTOR_FLAGGED_UPDATE_FLAG, 100, 6, true),
            ActorFlaggedUpdateDecision::ChargeTurnDelay {
                turn_delay_cost: 6,
                accumulated_turn_delay: 106,
            }
        );
        // Flag clear, has linked entity -> no prep.
        assert_eq!(
            plan_actor_flagged_update(0, 100, 6, true),
            ActorFlaggedUpdateDecision::LinkedEntityAction { needs_prep: false }
        );
        // Flag clear, no linked entity -> prep first.
        assert_eq!(
            plan_actor_flagged_update(0, 100, 6, false),
            ActorFlaggedUpdateDecision::LinkedEntityAction { needs_prep: true }
        );
    }

    #[test]
    fn random_step_movement_records_direct_move_call_and_dos_return() {
        assert_eq!(
            plan_random_step_movement(false, || 3),
            RandomStepMovementPlan {
                direct_movement_call: None,
                dos_return: RANDOM_STEP_NO_MOVE_DOS_RETURN,
            }
        );

        // Rolls 5, 5, then 8: the two center rolls are rerolled before the
        // routine calls direct movement and forces DOS return 1.
        let mut rolls = [
            RANDOM_STEP_CENTER_DIRECTION,
            RANDOM_STEP_CENTER_DIRECTION,
            8,
        ]
        .into_iter();
        let mut roll_count = 0;
        let plan = plan_random_step_movement(true, || {
            roll_count += 1;
            rolls.next().unwrap()
        });

        assert_eq!(roll_count, 3);
        assert_eq!(
            plan,
            RandomStepMovementPlan {
                direct_movement_call: Some(RandomStepDirectMovementCall {
                    keypad_direction: 8,
                }),
                dos_return: RANDOM_STEP_MOVEMENT_DOS_RETURN,
            }
        );
    }

    #[test]
    fn remap_directional_burst_keypad_rotates_cardinals() {
        assert_eq!(remap_directional_burst_keypad(1), 3);
        assert_eq!(remap_directional_burst_keypad(2), 6);
        assert_eq!(remap_directional_burst_keypad(3), 9);
        assert_eq!(remap_directional_burst_keypad(4), 2);
        assert_eq!(remap_directional_burst_keypad(6), 8);
        assert_eq!(remap_directional_burst_keypad(7), 1);
        assert_eq!(remap_directional_burst_keypad(8), 4);
        assert_eq!(remap_directional_burst_keypad(9), 7);
    }

    #[test]
    fn plan_random_directional_burst_plans_four_remapped_steps() {
        let mut fives = [3u16].into_iter();
        let mut nines = [5u16, 5, 2].into_iter();
        let plan =
            plan_random_directional_burst(|| fives.next().unwrap(), || nines.next().unwrap());
        assert_eq!(plan.burst_length, 8); // 3+5
        assert_eq!(plan.step_directions, [2, 6, 8, 4]);
    }

    #[test]
    fn plan_paired_record_sentinel_gate_matches_early_returns() {
        assert_eq!(
            plan_paired_record_sentinel_gate(0x80, true, 0),
            PairedRecordSentinelGate::EarlyReturn
        );
        assert_eq!(
            plan_paired_record_sentinel_gate(0, false, 0),
            PairedRecordSentinelGate::EarlyReturn
        );
        assert_eq!(
            plan_paired_record_sentinel_gate(0, true, 0x80),
            PairedRecordSentinelGate::EarlyReturn
        );
        assert_eq!(
            plan_paired_record_sentinel_gate(0, true, 0x49),
            PairedRecordSentinelGate::Continue
        );
    }

    #[test]
    fn actor_proximity_gate_matches_flag_and_radius() {
        assert!(!actor_proximity_gate(1, 0, 10, 10, 10, 10));
        assert!(actor_proximity_gate(0, 0, 10, 10, 10, 10)); // radius 10, dist 0
        assert!(actor_proximity_gate(0, 0, 10, 10, 15, 10)); // dist 5 < 10
        assert!(!actor_proximity_gate(0, 0, 10, 10, 20, 10)); // dist 10 >= 10
        assert_eq!(actor_proximity_radius(20), 20);
        assert_eq!(actor_proximity_radius(21), 20);
    }

    #[test]
    fn plan_asleep_wake_attempt_matches_04c8b_branches() {
        assert_eq!(
            plan_asleep_wake_attempt(false, 0, 1),
            AsleepWakeAttempt::None
        );
        assert_eq!(
            plan_asleep_wake_attempt(true, 0x50, 1),
            AsleepWakeAttempt::RandomNear
        );
        assert_eq!(
            plan_asleep_wake_attempt(true, 0x65, 1),
            AsleepWakeAttempt::None
        );
        assert_eq!(
            plan_asleep_wake_attempt(true, 4, 5),
            AsleepWakeAttempt::CloseLos
        );
        assert_eq!(
            plan_asleep_wake_attempt(true, 0x50, 5),
            AsleepWakeAttempt::None
        );
    }

    #[test]
    fn resolve_target_position_matches_13f5a_branches() {
        assert_eq!(
            resolve_target_position(true, false, 0, None, 1, 2),
            ResolveTargetPosition::ForwardToPlayerPath
        );
        assert_eq!(
            resolve_target_position(false, true, 4, None, 1, 2),
            ResolveTargetPosition::ForwardToPlayerPath
        );
        assert_eq!(
            resolve_target_position(false, true, 0, Some((9, 8)), 1, 2),
            ResolveTargetPosition::FromLinkedObject { x: 9, y: 8 }
        );
        assert_eq!(
            resolve_target_position(false, false, 0, None, 3, 4),
            ResolveTargetPosition::FromActor { x: 3, y: 4 }
        );
    }

    #[test]
    fn player_match_message_gate_matches_22b22() {
        assert!(player_match_message_gate(true, 1));
        assert!(player_match_message_gate(true, 5));
        assert!(!player_match_message_gate(true, 6));
        assert!(!player_match_message_gate(false, 1));
    }

    #[test]
    fn actor_action_roll_continues_matches_230af() {
        assert!(actor_action_roll_continues(1));
        assert!(!actor_action_roll_continues(2));
        assert!(!actor_action_roll_continues(0x14));
    }

    #[test]
    fn item_effect_applies_matches_27af1_type_gates() {
        assert!(!item_effect_applies(0x8087, 5, 0));
        assert!(item_effect_applies(0x8087, 6, 0));
        assert!(item_effect_applies(0x8088, 2, 0));
        assert!(!item_effect_applies(0x8088, 3, 0));
        assert!(item_effect_applies(0x8089, 0, 0xb));
        assert!(!item_effect_applies(0x8089, 0, 0xa));
        assert!(item_effect_applies(0x1234, 0, 0));
    }

    #[test]
    fn plan_non_player_turn_cost_message_matches_126c8() {
        assert_eq!(
            plan_non_player_turn_cost_message(true, 1),
            NonPlayerTurnCostPlan {
                apply_turn_cost: false,
                emit_message: false,
            }
        );
        assert_eq!(
            plan_non_player_turn_cost_message(false, 4),
            NonPlayerTurnCostPlan {
                apply_turn_cost: true,
                emit_message: true,
            }
        );
        assert_eq!(
            plan_non_player_turn_cost_message(false, 5),
            NonPlayerTurnCostPlan {
                apply_turn_cost: true,
                emit_message: false,
            }
        );
    }

    #[test]
    fn scale_actor_score_word_x10_matches_22063() {
        assert_eq!(scale_actor_score_word_x10_if_not_player(true, 7), 7);
        assert_eq!(scale_actor_score_word_x10_if_not_player(false, 7), 70);
        assert_eq!(unscale_actor_score_word_x10_if_not_player(false, 70), 7);
        assert_eq!(unscale_actor_score_word_x10_if_not_player(true, 70), 70);
    }

    #[test]
    fn actor_class_takes_damage_path_matches_21f41() {
        assert!(actor_class_takes_damage_path(3));
        assert!(actor_class_takes_damage_path(5));
        assert!(actor_class_takes_damage_path(6));
        assert!(actor_class_takes_damage_path(9));
        assert!(!actor_class_takes_damage_path(4));
        assert!(!actor_class_takes_damage_path(0));
    }

    #[test]
    fn paired_charge_sentinel_continues_matches_30101() {
        assert!(!paired_charge_sentinel_continues(0x80, 0));
        assert!(!paired_charge_sentinel_continues(0, 0x80));
        assert!(paired_charge_sentinel_continues(0x49, 0));
    }

    #[test]
    fn plan_random_item_type_matches_335ee() {
        assert_eq!(plan_random_item_type(1, 9), RANDOM_ITEM_TYPE_803E);
        assert_eq!(plan_random_item_type(4, 5), RANDOM_ITEM_TYPE_803D);
        assert_eq!(plan_random_item_type(4, 6), RANDOM_ITEM_TYPE_803F);
    }

    #[test]
    fn linked_item_damage_matches_2e355() {
        assert_eq!(linked_item_damage(10, 100), 1);
        assert_eq!(linked_item_damage(50, 100), 5);
        assert_eq!(linked_item_damage(0, 1000), 0);
    }

    #[test]
    fn plan_mapgen_branch_matches_0ade3() {
        assert_eq!(plan_mapgen_branch(1, 9), MapgenBranch::Famine);
        assert_eq!(plan_mapgen_branch(3, 1), MapgenBranch::RegionSeeds);
        assert_eq!(plan_mapgen_branch(3, 3), MapgenBranch::LargeMapgen);
    }

    #[test]
    fn pick_random_terrain_paint_code_matches_0aea5() {
        assert_eq!(pick_random_terrain_paint_code(1), Some(0xfa));
        assert_eq!(pick_random_terrain_paint_code(2), Some(0xf2));
        assert_eq!(pick_random_terrain_paint_code(3), Some(0xf3));
        assert_eq!(pick_random_terrain_paint_code(4), Some(0xf4));
        assert_eq!(pick_random_terrain_paint_code(5), Some(0xf5));
        assert_eq!(pick_random_terrain_paint_code(0), None);
        assert_eq!(pick_random_terrain_paint_code(6), None);
    }

    #[test]
    fn terrain_code3_gates_match_31fef() {
        assert!(terrain_code3_rewrite_continues(3));
        assert!(!terrain_code3_rewrite_continues(2));
        assert!(terrain_code3_spawn_triggers(1));
        assert!(!terrain_code3_spawn_triggers(4));
    }

    #[test]
    fn service_score_word_in_range_matches_1cac1() {
        assert!(!service_score_word_in_range(0x27));
        assert!(service_score_word_in_range(0x28));
        assert!(service_score_word_in_range(0x1c2));
        assert!(!service_score_word_in_range(0x1c3));
    }

    #[test]
    fn item_table_amount_matches_21a89() {
        assert_eq!(item_table_amount(100, 5), 20);
        assert_eq!(item_table_amount(7, 3), 2);
    }

    #[test]
    fn service_id_and_hp_damage_match_277e9() {
        assert_eq!(service_id_for_item_type(0x3e), 0x7d);
        assert_eq!(service_id_for_item_type(0x40), 0xa4);
        assert_eq!(service_hp_damage(12), 3);
        assert_eq!(service_hp_damage(5), 1);
    }

    #[test]
    fn actor_service_prologue_continues_matches_23be3() {
        assert!(!actor_service_prologue_continues(false, 0, 0, 1, 1));
        assert!(!actor_service_prologue_continues(true, 0x80, 0, 1, 1));
        assert!(!actor_service_prologue_continues(true, 0, 0x80, 1, 1));
        assert!(!actor_service_prologue_continues(true, 0, 0, 0, 1));
        assert!(actor_service_prologue_continues(true, 0, 0, 1, 1));
    }

    #[test]
    fn plan_dual_charge_amounts_matches_256e6() {
        // Toward-zero idiv (not floor): 8*-1/5-1 = -1-1 = -2.
        assert_eq!(plan_dual_charge_amounts(10), (-3, -11));
        assert_eq!(plan_dual_charge_amounts(5), (-2, -6));
        assert_eq!(plan_dual_charge_amounts(8), (-2, -9));
    }

    #[test]
    fn item_class_effect_applies_matches_23814() {
        assert!(item_class_effect_applies(0x803a, 6));
        assert!(!item_class_effect_applies(0x803a, 5));
        assert!(item_class_effect_applies(0x803b, 3));
        assert!(!item_class_effect_applies(0x803b, 4));
        assert!(!item_class_effect_applies(0x803c, 6));
    }

    #[test]
    fn plan_stat_drain_ticks_matches_224f0() {
        assert_eq!(plan_stat_drain_ticks(10), 2);
        assert_eq!(plan_stat_drain_ticks(25), 3);
        assert_eq!(plan_stat_drain_ticks(0), 1);
    }

    #[test]
    fn stat_recovery_helpers_match_04747() {
        assert!(stat_recovery_roll_continues(0));
        assert!(stat_recovery_roll_continues(1));
        assert!(!stat_recovery_roll_continues(2));
        assert_eq!(stat_recovery_delta(12), 3);
        assert_eq!(stat_recovery_delta(5), 1);
        assert_eq!(clamp_stat_recovery(8, 3, 10), 10);
        assert_eq!(clamp_stat_recovery(5, 3, 10), 8);
    }

    #[test]
    fn actor_clear_effects_prologue_matches_25ae4() {
        assert!(!actor_clear_effects_prologue_continues(
            true, true, false, 0
        ));
        assert!(!actor_clear_effects_prologue_continues(
            false, false, false, 0
        ));
        assert!(!actor_clear_effects_prologue_continues(
            false, true, true, 0x80
        ));
        assert!(actor_clear_effects_prologue_continues(false, true, true, 0));
        assert!(actor_clear_effects_prologue_continues(
            false, true, false, 0x80
        ));
    }

    #[test]
    fn charge_and_duration_planners_match_221e3_254c9() {
        assert_eq!(plan_quarter_charge_amount(8), 3);
        assert_eq!(plan_quarter_charge_amount(3), 1);
        assert_eq!(plan_scaled_duration_x30(2), 90);
        assert_eq!(plan_scaled_duration_x10(7), 70);
    }

    #[test]
    fn actor_is_current_player_matches_2346e() {
        assert!(actor_is_current_player(0x100, 0x4057, 0x100, 0x4057));
        assert!(!actor_is_current_player(0x100, 0x4057, 0x200, 0x4057));
    }

    #[test]
    fn charge_transfer_helpers_match_246ac() {
        assert!(charge_transfer_exceeds(5, 6));
        assert!(!charge_transfer_exceeds(5, 5));
        assert_eq!(charge_transfer_remainder(10, 3), 7);
    }

    #[test]
    fn display_mode_and_teleport_and_linked_match() {
        assert!(display_mode_is_two(2));
        assert!(!display_mode_is_two(1));
        assert!(teleport_candidate_far_enough(10, 10, 25, 25));
        assert!(!teleport_candidate_far_enough(10, 10, 15, 25));
        assert!(linked_record_is_target_type(0x40ae, 0x2890, 0));
        assert!(!linked_record_is_target_type(0x40ae, 0x2890, 1));
    }

    #[test]
    fn charge_duration_and_roll_helpers_match_batch() {
        assert_eq!(plan_neg_fifth_charge(10), -3);
        assert_eq!(plan_scaled_duration_x20_plus_30(2), 70);
        assert_eq!(plan_negated_charge(7), -7);
        assert_eq!(plan_tenth_times_25(10), 50);
        assert_eq!(plan_neg_double_charge(5), -10);
        assert_eq!(plan_scaled_duration_x6(4), 24);
        assert!(effect_roll_lt4_continues(3));
        assert!(!effect_roll_lt4_continues(4));
        assert!(actor_word10_not_sentinel(0));
        assert!(!actor_word10_not_sentinel(0x80));
        assert_eq!(item_table_row_offset(0x8002), 0x42);
        assert_eq!(item_table_row_offset(2), 0x42);
    }

    #[test]
    fn ui_and_transform_helpers_match_batch() {
        assert_eq!(plan_ui_column_width(10, 2), 20);
        assert_eq!(plan_ui_column_width(10, 3), 30);
        assert_eq!(plan_status_word_div20(40), 2);
        assert_eq!(plan_scaled_duration_x3(7), 21);
        assert!(effect_roll_lt11_continues(10));
        assert!(!effect_roll_lt11_continues(11));
        assert!(actor_class_transform_continues(0, 0x56, 6));
        assert!(!actor_class_transform_continues(0x56, 0x56, 9));
        assert!(!actor_class_transform_continues(0, 0x56, 5));
        assert!(paired_effect_roll_continues(false, 0, 2));
        assert!(!paired_effect_roll_continues(true, 0, 2));
        assert!(!paired_effect_roll_continues(false, 0x80, 2));
        assert!(!paired_effect_roll_continues(false, 0, 1));
    }

    #[test]
    fn layout_gates_and_score_helpers_match_batch() {
        assert!(item_type_is_message_variant(0x8008));
        assert!(item_type_is_message_variant(0x800a));
        assert!(!item_type_is_message_variant(0x800b));
        assert!(actor_class_is_five(5));
        assert!(!actor_class_is_five(4));
        assert!(far_ptr_is_nonzero(1, 0));
        assert!(!far_ptr_is_nonzero(0, 0));
        assert!(placement_coords_nonzero(1, 2));
        assert!(!placement_coords_nonzero(0, 2));
        assert!(text_input_key_is_control(0xd));
        assert!(text_input_key_is_control(0x8));
        assert!(!text_input_key_is_control(0x41));
        assert_eq!(plan_score_percent_base(12), 200);
        assert_eq!(plan_score_percent_adjusted(200, 0), 200);
        assert_eq!(plan_score_percent_adjusted(200, 20), 10);
        assert_eq!(plan_ui_row_y(100, 10, 2), 120);
        assert_eq!(plan_ui_col_x(8, 3), 32);
    }

    #[test]
    fn attr_list_and_table_helpers_match_batch() {
        assert!(text_attr_is_special(0xfa));
        assert!(text_attr_is_special(0xf2));
        assert!(text_attr_is_special(0xf5));
        assert!(!text_attr_is_special(0xf1));
        assert!(far_ptrs_equal(1, 2, 1, 2));
        assert!(!far_ptrs_equal(1, 2, 1, 3));
        assert_eq!(plan_service_table_row(3), 0x24);
        assert_eq!(plan_service_entry_offset(2), 0x64);
        assert!(actor_is_hidden(0x80));
        assert!(!actor_is_hidden(0x01));
        assert!(tile_object_far_ptr_present(1, 0));
        assert!(!tile_object_far_ptr_present(0, 0));
    }

    #[test]
    fn depth_display_and_list_helpers_match_batch() {
        assert!(display_mode_is_one(1));
        assert!(!display_mode_is_one(2));
        assert!(linked_entry_type_matches(0x55, 0x55));
        assert!(linked_entry_charge_is_zero(0));
        assert!(!linked_entry_charge_is_zero(1));
        assert!(alloc_stack_nonempty(3));
        assert!(!alloc_stack_nonempty(0));
        assert!(terrain_code_is_two(2));
        assert!(!terrain_code_is_two(3));
        assert_eq!(plan_depth_spawn_threshold(4), 0xf);
        assert_eq!(plan_depth_spawn_threshold(10), 0x1e);
        assert_eq!(plan_depth_spawn_threshold(20), 0x32);
        assert_eq!(plan_depth_spawn_threshold(30), 0x4b);
        assert!(player_flag4_message_applies(true, 0x4));
        assert!(!player_flag4_message_applies(true, 0));
        assert!(!player_flag4_message_applies(false, 0x4));
        assert!(tile_effect_far_ptr_present(1, 0));
    }

    #[test]
    fn esc_roll_and_ui_scale_helpers_match_batch() {
        assert!(effect_roll_lt8_continues(7));
        assert!(!effect_roll_lt8_continues(8));
        assert!(!key_gt_escape_continues(0x1b));
        assert!(!key_gt_escape_continues(0x0d));
        assert!(key_gt_escape_continues(0x1c));
        assert_eq!(plan_ui_y_scaled(10, 6), 60);
        assert_eq!(plan_ui_y_scaled(10, 9), 90);
        assert!(linked_record_word_a_is_zero(0));
        assert!(!linked_record_word_a_is_zero(1));
    }

    #[test]
    fn panel_status_and_tile_helpers_match_batch() {
        assert!(ui_panel_flag_nonzero(1));
        assert!(!ui_panel_flag_nonzero(0));
        assert!(key_is_space(0x20));
        assert!(!key_is_space(0x1b));
        assert_eq!(plan_ui_panel_y(0, 12, 10), 12 + ((10 / 2) + 5) * 4);
        assert_eq!(plan_ui_base_x20(7), 140);
        assert_eq!(plan_ui_half_row_y(10, 2), (10 * 2) / 2 + ((10 / 2) + 5) * 2);
        assert_eq!(plan_placement_roll_plus2(3), 5);
        assert!(tile_object_id_nonzero(1));
        assert!(!tile_object_id_nonzero(0));
    }

    #[test]
    fn actor_flag_and_spawn_budget_helpers_match_batch() {
        assert!(actor_flag2d_bit1(0x2));
        assert!(!actor_flag2d_bit1(0x80));
        assert!(actor_flag30_bit4(0x10));
        assert!(!actor_flag30_bit4(0x4));
        assert!(actor_flag30_bit2(0x4));
        assert!(actor_flag30_bit7(0x80));
        assert!(actor_flag30_bit5(0x20));
        assert!(spawn_count_arg_nonzero(3));
        assert!(!spawn_count_arg_nonzero(0));
        assert_eq!(plan_spawn_budget_from_depth(2), 0x64 + 0x64);
        assert_eq!(plan_depth_arg_or_default(0, 9), 4);
        assert_eq!(plan_depth_arg_or_default(5, 9), 5);
        assert!(!depth_above_30(0x1e));
        assert!(depth_above_30(0x1f));
        assert!(!depth_above_30(0x1d));
    }

    #[test]
    fn clamp_spawn_and_service_flag_helpers_match_batch() {
        assert_eq!(clamp_depth_1_to_30(0), 1);
        assert_eq!(clamp_depth_1_to_30(40), 0x1e);
        assert_eq!(clamp_depth_1_to_30(10), 10);
        assert_eq!(plan_spawn_seed_from_arg(5), 0x12);
        assert_eq!(plan_spawn_seed_from_arg(20), 0x1e);
        assert_eq!(plan_spawn_seed_famine_clamp(0x18, true), 0x14);
        assert_eq!(plan_spawn_seed_famine_clamp(0x18, false), 0x18);
        assert!(mapgen_roll_branch_in_range(1));
        assert!(mapgen_roll_branch_in_range(4));
        assert!(!mapgen_roll_branch_in_range(5));
        assert!(effect_roll_lt2_continues(1));
        assert!(!effect_roll_lt2_continues(2));
        assert!(service_flag_bit1(0x2));
        assert!(service_flag_bits3_4(0x8));
        assert!(!service_flag_bits3_4(0x2));
        assert!(dialog_ready_flag_nonzero(1));
        assert!(!dialog_ready_flag_nonzero(0));
        assert_eq!(plan_tile_flag_row_offset(3), 0x12c);
        assert_eq!(plan_tile_map_row_offset(2), 0x320);
    }

    #[test]
    fn terrain_and_flag2d_extra_helpers_match_batch() {
        assert!(terrain_code_is_eight(8));
        assert!(!terrain_code_is_eight(2));
        assert!(terrain_code_is_three(3));
        assert!(!terrain_code_is_three(8));
        assert!(actor_flag2d_bit4(0x10));
        assert!(actor_flag2d_bit5(0x20));
        assert!(actor_flag2d_bit6(0x40));
        assert!(!actor_flag2d_bit4(0x20));
    }

    #[test]
    fn odd_even_delta_and_charge_helpers_match_batch() {
        assert_eq!(plan_odd_even_service_id(1), 7);
        assert_eq!(plan_odd_even_service_id(2), 8);
        assert!(signed_index_is_negative(-1));
        assert!(!signed_index_is_negative(0));
        assert!(dir_index_is_five(5));
        assert_eq!(
            plan_neighbor_keypad_scan_directions(),
            &[1, 2, 3, 4, 6, 7, 8, 9]
        );
        assert_eq!(
            plan_which_direction_selection(true, false),
            WhichDirectionPlan {
                decision: WhichDirectionDecision::PromptPlayer,
                prompt: Some(WHICH_DIRECTION_PROMPT),
            }
        );
        assert_eq!(
            plan_which_direction_selection(false, true).decision,
            WhichDirectionDecision::ComputeFromLinkedRecord
        );
        assert_eq!(
            plan_which_direction_selection(false, false).decision,
            WhichDirectionDecision::RandomKeypadExcludingCenter
        );
        let mut rolls = [5u16, 5, 8].into_iter();
        assert_eq!(
            plan_random_keypad_excluding_center(|| rolls.next().unwrap()),
            8
        );
        assert_eq!(plan_monster_carry_capacity_lbs(10), 150);
        assert_eq!(
            plan_monster_weigh_inspect(false, true, 40, 10).decision,
            MonsterWeighInspectDecision::CantSee
        );
        assert_eq!(
            plan_monster_weigh_inspect(true, false, 40, 10).message,
            MonsterWeighInspectMessage::CantSeeMonsterThere
        );
        assert_eq!(
            plan_monster_weigh_inspect(true, true, 40, 10),
            MonsterWeighInspectPlan {
                decision: MonsterWeighInspectDecision::Report {
                    weight_lbs: 40,
                    carry_capacity_lbs: 150,
                },
                message: MonsterWeighInspectMessage::HeWeighsLbs,
            }
        );
        assert_eq!(
            plan_effect_driven_direction(Some(0x1b), false, 8),
            EffectDrivenDirectionDecision::EscInterrupt
        );
        assert_eq!(
            plan_effect_driven_direction(None, true, 8),
            EffectDrivenDirectionDecision::ConfusedRandomKeypad
        );
        assert_eq!(
            plan_effect_driven_direction(None, false, 6),
            EffectDrivenDirectionDecision::UseEffectDirection {
                keypad_direction: 6
            }
        );
        assert_eq!(
            plan_non_player_visible_processor_entry(true, true),
            NonPlayerVisibleProcessorDecision::SkipCurrentPlayer
        );
        assert_eq!(
            plan_non_player_visible_processor_entry(false, false),
            NonPlayerVisibleProcessorDecision::NotVisible
        );
        assert_eq!(
            plan_non_player_visible_processor_entry(false, true),
            NonPlayerVisibleProcessorDecision::Continue
        );
        assert_eq!(
            plan_alloc_touch_free(),
            AllocTouchFreePlan {
                mode_selector: 0x10,
                temp_kind: 0x8092,
                place_code: 0xc,
                place_at_actor_map_position: true,
                free_after_place: true,
            }
        );
        assert_eq!(plan_descriptor_callback_table_index(0x8005), 5 * 0x21);
        assert_eq!(
            plan_creature_position_processor_entry(false, false),
            CreaturePositionProcessorDecision::NoTileItemChain
        );
        assert_eq!(
            plan_creature_position_processor_entry(true, false),
            CreaturePositionProcessorDecision::MissingGateEffect
        );
        assert_eq!(
            plan_creature_position_processor_entry(true, true),
            CreaturePositionProcessorDecision::Continue
        );
        assert!(abs_delta_at_least(-10, 0xa));
        assert!(!abs_delta_at_least(5, 0xa));
        assert!(deltas_within_one(1, -1));
        assert!(!deltas_within_one(2, 0));
        assert!(byte_is_zero(0));
        assert!(slot_index_below_40(0x27));
        assert!(!slot_index_below_40(0x28));
        assert!(charge_word_positive(1));
        assert!(charge_word_below_10(9));
        assert!(effect_roll_lt9_continues(8));
        assert!(!effect_roll_lt9_continues(9));
        assert!(arg_above_40(0x29));
        assert!(effect_roll_lt16_continues(0xf));
        assert!(!effect_roll_lt16_continues(0x10));
    }

    #[test]
    fn tile_flag_delta_sign_helpers_match_batch() {
        assert!(tile_flag_bit1(0x2));
        assert!(!tile_flag_bit1(0x1));
        assert!(actor_flag2d_bit2(0x4));
        assert!(signed_delta_below_two(1));
        assert!(!signed_delta_below_two(2));
        assert!(!arg_above_four(4));
        assert!(arg_above_four(5));
        assert_eq!(plan_delta_sign_unit(5), 1);
        assert_eq!(plan_delta_sign_unit(-3), -1);
        assert_eq!(item_type_clear_high_bit(0x8005), 5);
    }

    #[test]
    fn sentinel_class_key_menu_helpers_match_batch() {
        assert!(word_not_sentinel_80(0));
        assert!(!word_not_sentinel_80(0x80));
        assert!(byte_is_space_code(0x20));
        assert!(actor_class_byte_is_zero(0));
        assert!(actor_class_in_special_set(0xc));
        assert!(!actor_class_in_special_set(1));
        assert!(arg_nonnegative(0));
        assert!(!arg_nonnegative(-1));
        assert!(key_is_yes(0x79));
        assert!(menu_flag_nonzero(1));
        assert!(arg_at_most_20(0x14));
        assert!(!arg_at_most_20(0x15));
        assert!(linked_type_is_eleven(0xb));
        assert!(charge_word_nonzero(1));
        assert!(effect_roll_lt4_from_ten_continues(3));
        assert!(!effect_roll_lt4_from_ten_continues(4));
        assert_eq!(plan_paired_effect_size_div3_plus1(10), 4);
        assert_eq!(plan_paired_effect_size_div3_plus1(2), 1);
        assert!(plan_paired_effect_2bea9_entry(false, false, 3));
        assert!(!plan_paired_effect_2bea9_entry(true, false, 3));
        assert!(!plan_paired_effect_2bea9_entry(false, false, 4));
        assert!(effect_roll_ge2_continues(2));
        assert!(!effect_roll_ge2_continues(1));
        assert_eq!(plan_quantity_decay_minus_third_minus1(10), 6);
        assert_eq!(plan_quantity_decay_minus_third_minus1(3), 1);
        assert!(plan_wound_decay_2d051_entry(false, 2));
        assert!(!plan_wound_decay_2d051_entry(true, 2));
        assert!(!plan_wound_decay_2d051_entry(false, 1));
        assert!(!amount_above_four(4));
        assert!(amount_above_four(5));
    }

    #[test]
    fn record_item_ui_slot_helpers_match_batch() {
        assert!(record_flag_bit4(0x10));
        assert!(!record_flag_bit4(0x20));
        assert!(item_type_is_804f(0x804f));
        assert!(item_type_is_8051(0x8051));
        assert!(table_word_is_ff(0xff));
        assert!(counter_below_50000(0xc34f));
        assert!(!counter_below_50000(0xc350));
        assert!(timing_delta_below_20(0x13));
        assert!(ui_table_entry_nonzero(1));
        assert_eq!(plan_ui_table_offset(2, 3), 0x1e * 2 + 0xa * 3);
        assert_eq!(plan_slot_stride6(4), 24);
        assert!(slot_index_below_nine(8));
        assert_eq!(clamp_charge_nonnegative(-3), 0);
        assert!(effect_roll_ge13_continues(0xd));
        assert!(!effect_roll_ge13_continues(0xc));
        assert!(bytes_equal(5, 5));
        assert!(signed_delta_nonzero(1));
        assert!(!signed_delta_nonzero(0));
    }

    #[test]
    fn viewport_service_compare_helpers_match_batch() {
        assert_eq!(plan_viewport_scaled_delta(10, 3, 12), (10 - 3 + 1) * 12);
        assert!(counter_below_limit(2, 5));
        assert!(!counter_below_limit(5, 5));
        assert_eq!(plan_service_row_stride11(3), 0x21);
        assert!(record_flag_bit14(0x4000));
        assert!(signed_ge(5, 5));
        assert!(!signed_ge(4, 5));
        assert!(word_is_minus_one(0xffff));
        assert!(word_is_nonzero(1));
        assert_eq!(plan_ui_y_times3(10), 30);
    }

    #[test]
    fn ptr_table_rect_span_helpers_match_batch() {
        assert_eq!(plan_ptr_table_index4(3), 12);
        assert_eq!(plan_rect_extent(20, 5), 15);
        assert_eq!(plan_span_length(2, 5), 4);
        assert!(index_at_most(5, 5));
        assert!(!index_at_most(6, 5));
        assert_eq!(plan_cursor_adjusted(3, 2), 4);
        assert_eq!(plan_index_minus_one(5), 4);
        assert!(word_is_zero(0));
        assert!(!word_is_zero(1));
        assert_eq!(plan_panel_size_12x30(), (0x12, 0x30));
    }

    #[test]
    fn platform_stub_helpers_match_batch() {
        assert_eq!(dos_ah_get_date(), 0x2a);
        assert_eq!(dos_ah_get_time(), 0x2c);
        assert_eq!(dos_ah_set_date(), 0x2b);
        assert_eq!(dos_ah_set_time(), 0x2d);
        assert!(platform_alt_dispatch(0, 1));
        assert!(!platform_alt_dispatch(1, 1));
        assert!(!platform_alt_dispatch(0, 0));
        assert_eq!(plan_speaker_pit_divisor(0x12), None);
        assert_eq!(
            plan_speaker_pit_divisor(0x13),
            Some((0x0012_34DD / 0x13) as u16)
        );
        assert_eq!(speaker_port_mask_off(0xff), 0xfc);
        assert_eq!(clear_byte_zero(), 0);
        assert_eq!(plan_const_one(), 1);
        assert_eq!(plan_date_year_bias(0), 0xf844);
        assert!(plan_leap_day_adjust(3, 0));
        assert!(!plan_leap_day_adjust(2, 0));
        assert!(!plan_leap_day_adjust(3, 1));
        assert_eq!(plan_day_index_times24(2, 5), 0x18 * 2 + 5);
        assert!(bios_key_mode_is_one(1));
        assert!(!bios_key_mode_is_one(0));
    }

    #[test]
    fn project_and_clamp_map_target_projects_in_bounds() {
        // raw_x = 1*3 + 50 = 53, raw_y = -1*3 + 25 = 22; both in range.
        assert_eq!(project_and_clamp_map_target(50, 25, 1, -1, 3), (53, 22));
    }

    #[test]
    fn project_and_clamp_map_target_clamps_x_extremes() {
        // raw_x = 1*20 + 90 = 110 -> 0x62 (98); raw_y = 10 in range.
        assert_eq!(project_and_clamp_map_target(90, 10, 1, 0, 20), (0x62, 10));
        // raw_x = -1*10 + 2 = -8 -> 1.
        assert_eq!(project_and_clamp_map_target(2, 10, -1, 0, 10), (1, 10));
    }

    #[test]
    fn project_and_clamp_map_target_reproduces_y_clamp_bug() {
        // raw_y = 1*10 + 40 = 50 (>= 0x31): the buggy y-clamp forces x to 0x30
        // and leaves y unclamped (out of the intended 1..=0x30 range).
        assert_eq!(project_and_clamp_map_target(50, 40, 0, 1, 10), (0x30, 50));
    }

    fn occupied_actor_context() -> OccupiedActorMovementContext {
        OccupiedActorMovementContext {
            mover_is_current_actor: false,
            destination_actor_is_current_actor: false,
            mover_has_active_target: false,
            destination_actor_has_active_target: false,
            destination_actor_flags_2d: 0,
            destination_actor_has_active_target_after_control_reset: false,
            destination_visible_to_current_actor: false,
        }
    }

    fn current_actor_occupied_actor_interaction_context(
        attack_connected: bool,
    ) -> CurrentActorOccupiedActorInteractionContext {
        CurrentActorOccupiedActorInteractionContext {
            attack_connected,
            current_actor_combat_power_score: 18,
            current_actor_physical_capacity_effect_score: 10,
            current_actor_attack_turn_delay_loadout: AttackTurnDelayLoadout {
                primary_hand: Some(crate::game::combat::AttackTurnDelayItem {
                    record_index: 3,
                    delay_weight: 10,
                }),
                secondary_hand: None,
            },
        }
    }

    const fn effective_position_context() -> ActorEffectivePositionContext {
        ActorEffectivePositionContext {
            is_current_actor: false,
            map_position: ActorMapPosition::new(10, 20),
            pending_target_record_present: false,
            actor_state_flags: 0,
            active_target_position: None,
        }
    }

    const fn carried_load_item(
        next: Option<usize>,
        quantity: u8,
        weight_effect_word_12: Option<u16>,
    ) -> CarriedLoadItemRecord {
        CarriedLoadItemRecord {
            next,
            quantity,
            weight_effect_word_12,
        }
    }

    #[test]
    fn movement_attempt_order_matches_original_up_direction_side_steps() {
        assert_eq!(
            directional_actor_movement_attempt_order(Direction::Up),
            [
                Direction::Up,
                Direction::UpRight,
                Direction::UpLeft,
                Direction::Right,
                Direction::Left,
                Direction::DownRight,
                Direction::DownLeft,
            ]
        );
    }

    #[test]
    fn movement_attempt_order_matches_original_down_left_direction_side_steps() {
        assert_eq!(
            directional_actor_movement_attempt_order(Direction::DownLeft),
            [
                Direction::DownLeft,
                Direction::Left,
                Direction::Down,
                Direction::UpLeft,
                Direction::DownRight,
                Direction::Up,
                Direction::Right,
            ]
        );
    }

    #[test]
    fn actor_step_destination_matches_original_direction_delta_add() {
        let origin = ActorMapPosition::new(10, 20);

        assert_eq!(
            actor_step_destination(origin, Direction::Up),
            ActorMapPosition::new(10, 19)
        );
        assert_eq!(
            actor_step_destination(origin, Direction::DownLeft),
            ActorMapPosition::new(9, 21)
        );
    }

    #[test]
    fn actor_step_destination_preserves_original_word_wrapping() {
        assert_eq!(
            actor_step_destination(ActorMapPosition::new(0, 0), Direction::UpLeft),
            ActorMapPosition::new(-1, -1)
        );
    }

    #[test]
    fn actor_direction_toward_target_matches_original_delta_helper() {
        assert_eq!(
            actor_direction_toward_target(
                ActorMapPosition::new(10, 20),
                ActorMapPosition::new(12, 18)
            ),
            Some(Direction::UpRight)
        );
        assert_eq!(
            actor_direction_toward_target(
                ActorMapPosition::new(20, 10),
                ActorMapPosition::new(18, 14)
            ),
            Some(Direction::DownLeft)
        );
        assert_eq!(
            actor_direction_toward_target(
                ActorMapPosition::new(10, 20),
                ActorMapPosition::new(10, 20)
            ),
            None
        );
    }

    #[test]
    fn effective_position_current_actor_delegates_to_target_selection() {
        let plan = plan_actor_effective_position(ActorEffectivePositionContext {
            is_current_actor: true,
            pending_target_record_present: true,
            actor_state_flags: ACTOR_FLAG_PENDING_TARGET_PROMPT,
            active_target_position: Some(ActorMapPosition::new(30, 40)),
            ..effective_position_context()
        });

        assert_eq!(
            plan,
            ActorEffectivePositionPlan::RunTargetSelection {
                reason: ActorEffectivePositionTargetSelectionReason::CurrentActor,
            }
        );
    }

    #[test]
    fn effective_position_pending_target_flag_delegates_before_active_target_position() {
        let plan = plan_actor_effective_position(ActorEffectivePositionContext {
            pending_target_record_present: true,
            actor_state_flags: ACTOR_FLAG_PENDING_TARGET_PROMPT,
            active_target_position: Some(ActorMapPosition::new(30, 40)),
            ..effective_position_context()
        });

        assert_eq!(
            plan,
            ActorEffectivePositionPlan::RunTargetSelection {
                reason: ActorEffectivePositionTargetSelectionReason::PendingTargetPromptFlag,
            }
        );
    }

    #[test]
    fn effective_position_pending_target_without_prompt_flag_uses_active_target_position() {
        let plan = plan_actor_effective_position(ActorEffectivePositionContext {
            pending_target_record_present: true,
            active_target_position: Some(ActorMapPosition::new(30, 40)),
            ..effective_position_context()
        });

        assert_eq!(
            plan,
            ActorEffectivePositionPlan::UseActiveTargetPosition {
                position: ActorMapPosition::new(30, 40),
                dos_return: ACTOR_EFFECTIVE_POSITION_ACTIVE_TARGET_DOS_RETURN,
            }
        );
    }

    #[test]
    fn effective_position_uses_active_target_position_with_success_return() {
        let plan = plan_actor_effective_position(ActorEffectivePositionContext {
            active_target_position: Some(ActorMapPosition::new(7, 8)),
            ..effective_position_context()
        });

        assert_eq!(
            plan,
            ActorEffectivePositionPlan::UseActiveTargetPosition {
                position: ActorMapPosition::new(7, 8),
                dos_return: ACTOR_EFFECTIVE_POSITION_ACTIVE_TARGET_DOS_RETURN,
            }
        );
    }

    #[test]
    fn effective_position_uses_actor_map_position_without_active_target() {
        let plan = plan_actor_effective_position(effective_position_context());

        assert_eq!(
            plan,
            ActorEffectivePositionPlan::UseActorMapPosition {
                position: ActorMapPosition::new(10, 20),
                dos_return: ACTOR_EFFECTIVE_POSITION_ACTOR_TILE_DOS_RETURN,
            }
        );
    }

    #[test]
    fn actor_status_flags_30_decode_special_terrain_movement_bit() {
        assert!(!ActorStatusFlags30::from_status_flags_30(0).uses_special_terrain_movement());
        assert!(
            ActorStatusFlags30::from_status_flags_30(ACTOR_STATUS_SPECIAL_TERRAIN_MOVEMENT)
                .uses_special_terrain_movement()
        );
        assert!(ActorStatusFlags30::from_status_flags_30(
            ACTOR_STATUS_SPECIAL_TERRAIN_MOVEMENT | 0x80
        )
        .uses_special_terrain_movement());
    }

    #[test]
    fn actor_status_flags_30_decode_airborne_push_off_bit() {
        assert!(!ActorStatusFlags30::from_status_flags_30(0).needs_airborne_push_off());
        assert!(
            ActorStatusFlags30::from_status_flags_30(ACTOR_STATUS_AIRBORNE_NEEDS_PUSH_OFF)
                .needs_airborne_push_off()
        );
        assert!(ActorStatusFlags30::from_status_flags_30(
            ACTOR_STATUS_AIRBORNE_NEEDS_PUSH_OFF | 0x80
        )
        .needs_airborne_push_off());
    }

    #[test]
    fn actor_status_flags_30_decode_stuck_in_tile_trap_bit() {
        assert!(!ActorStatusFlags30::from_status_flags_30(0).is_stuck_in_tile_trap());
        assert!(
            ActorStatusFlags30::from_status_flags_30(ACTOR_STATUS_STUCK_IN_TILE_TRAP)
                .is_stuck_in_tile_trap()
        );
        assert!(
            ActorStatusFlags30::from_status_flags_30(ACTOR_STATUS_STUCK_IN_TILE_TRAP | 0x80)
                .is_stuck_in_tile_trap()
        );
    }

    #[test]
    fn direct_actor_movement_routes_special_terrain_actor_to_delegate() {
        assert_eq!(
            route_direct_actor_movement(
                ActorStatusFlags30::from_status_flags_30(ACTOR_STATUS_SPECIAL_TERRAIN_MOVEMENT),
                Direction::UpLeft,
            ),
            DirectActorMovementRoute::SpecialTerrainMovement {
                direction: Direction::UpLeft,
            }
        );
    }

    #[test]
    fn direct_actor_movement_without_special_terrain_flag_continues_normal_body() {
        assert_eq!(
            route_direct_actor_movement(
                ActorStatusFlags30::from_status_flags_30(0x80),
                Direction::Down
            ),
            DirectActorMovementRoute::NormalMovement
        );
    }

    #[test]
    fn direct_actor_movement_does_not_read_overlapping_state_flags_2d() {
        let actor_state_flags_2d_confusion_bit = 0x10;
        assert_ne!(
            actor_state_flags_2d_confusion_bit & ACTOR_STATUS_SPECIAL_TERRAIN_MOVEMENT,
            0
        );

        assert_eq!(
            route_direct_actor_movement(
                ActorStatusFlags30::from_status_flags_30(0),
                Direction::Down
            ),
            DirectActorMovementRoute::NormalMovement,
            "127b:0c00 reads actor byte +0x30; the same numeric bit in +0x2d is unrelated"
        );
    }

    #[test]
    fn carried_load_score_starts_from_recovered_effect_score() {
        let outcome =
            calculate_carried_load_score(14, None, None, &[carried_load_item(None, 1, Some(5))]);

        assert_eq!(
            outcome,
            CarriedLoadScoreOutcome {
                base_effect_score: 14,
                contributions: vec![],
                total_score: 14,
            }
        );
    }

    #[test]
    fn carried_load_score_walks_equipment_chains_and_skips_duplicate_first_slots() {
        let mut slots = [None; EQUIPMENT_LOAD_SLOT_COUNT];
        slots[0] = Some(0);
        slots[1] = Some(0);
        slots[2] = Some(0);
        slots[3] = Some(2);
        let loadout = ActorEquipmentLoadout { slots };
        let items = [
            carried_load_item(Some(1), 2, Some(10)),
            carried_load_item(None, 3, None),
            carried_load_item(None, 4, Some(5)),
        ];

        let outcome = calculate_carried_load_score(7, Some(&loadout), None, &items);

        assert_eq!(
            outcome.contributions,
            vec![
                CarriedLoadContribution {
                    source: CarriedLoadSource::EquipmentSlot(0),
                    item_record: 0,
                    quantity: 2,
                    weight_effect_word_12: Some(10),
                    contribution: 20,
                },
                CarriedLoadContribution {
                    source: CarriedLoadSource::EquipmentSlot(0),
                    item_record: 1,
                    quantity: 3,
                    weight_effect_word_12: None,
                    contribution: 3,
                },
                CarriedLoadContribution {
                    source: CarriedLoadSource::EquipmentSlot(3),
                    item_record: 2,
                    quantity: 4,
                    weight_effect_word_12: Some(5),
                    contribution: 20,
                },
            ]
        );
        assert_eq!(outcome.total_score, 50);
    }

    #[test]
    fn carried_load_score_walks_carried_inventory_after_equipment() {
        let mut slots = [None; EQUIPMENT_LOAD_SLOT_COUNT];
        slots[0] = Some(0);
        let loadout = ActorEquipmentLoadout { slots };
        let items = [
            carried_load_item(None, 2, Some(10)),
            carried_load_item(Some(2), 3, None),
            carried_load_item(None, 4, Some(5)),
        ];

        let outcome = calculate_carried_load_score(1, Some(&loadout), Some(1), &items);

        assert_eq!(
            outcome
                .contributions
                .iter()
                .map(|contribution| (contribution.source, contribution.item_record))
                .collect::<Vec<_>>(),
            [
                (CarriedLoadSource::EquipmentSlot(0), 0),
                (CarriedLoadSource::CarriedInventory, 1),
                (CarriedLoadSource::CarriedInventory, 2),
            ]
        );
        assert_eq!(outcome.total_score, 44);
    }

    #[test]
    fn carried_load_score_preserves_original_low_word_wrapping() {
        let items = [
            carried_load_item(Some(1), 200, Some(400)),
            carried_load_item(None, 10, None),
        ];

        let outcome = calculate_carried_load_score(0xfff0, None, Some(0), &items);

        assert_eq!(outcome.contributions[0].contribution, 14_464);
        assert_eq!(outcome.contributions[1].contribution, 10);
        assert_eq!(outcome.total_score, 14_458);
    }

    #[test]
    fn carried_load_score_stops_invalid_chains_safely() {
        let items = [carried_load_item(Some(99), 2, Some(10))];

        let outcome = calculate_carried_load_score(0, None, Some(0), &items);

        assert_eq!(outcome.contributions.len(), 1);
        assert_eq!(outcome.total_score, 20);
    }

    #[test]
    fn encumbrance_gate_skips_untargeted_non_current_actor() {
        let mut load_calls = 0;
        let mut capacity_calls = 0;

        let outcome = plan_encumbrance_collapse_gate(
            false,
            false,
            true,
            || {
                load_calls += 1;
                500
            },
            || {
                capacity_calls += 1;
                1
            },
        );

        assert_eq!(
            outcome,
            EncumbranceCollapseOutcome {
                checked_encumbrance: false,
                carried_load_score: None,
                physical_capacity_score: None,
                load_capacity_threshold: None,
                message: None,
                decision: EncumbranceMovementDecision::ContinueMovement,
                continues_to_success_turn_delay_tail: false,
            }
        );
        assert_eq!(load_calls, 0);
        assert_eq!(capacity_calls, 0);
    }

    #[test]
    fn encumbrance_gate_allows_actor_at_capacity_threshold() {
        let outcome = plan_encumbrance_collapse_gate(true, false, true, || 70, || 2);

        assert_eq!(
            outcome,
            EncumbranceCollapseOutcome {
                checked_encumbrance: true,
                carried_load_score: Some(70),
                physical_capacity_score: Some(2),
                load_capacity_threshold: Some(70),
                message: None,
                decision: EncumbranceMovementDecision::ContinueMovement,
                continues_to_success_turn_delay_tail: false,
            }
        );
    }

    #[test]
    fn encumbrance_gate_collapses_current_actor_under_excess_load() {
        let outcome = plan_encumbrance_collapse_gate(true, false, false, || 71, || 2);

        assert_eq!(
            outcome,
            EncumbranceCollapseOutcome {
                checked_encumbrance: true,
                carried_load_score: Some(71),
                physical_capacity_score: Some(2),
                load_capacity_threshold: Some(70),
                message: Some(EncumbranceCollapseMessage::PlayerCollapsesUnderLoad),
                decision: EncumbranceMovementDecision::CollapseConsumesTurn,
                continues_to_success_turn_delay_tail: true,
            }
        );
    }

    #[test]
    fn encumbrance_gate_visible_targeted_monster_reports_collapse() {
        let visible = plan_encumbrance_collapse_gate(false, true, true, || 71, || 2);
        let hidden = plan_encumbrance_collapse_gate(false, true, false, || 71, || 2);

        assert_eq!(
            visible.message,
            Some(EncumbranceCollapseMessage::MonsterCollapsesUnderLoad)
        );
        assert_eq!(
            visible.decision,
            EncumbranceMovementDecision::CollapseConsumesTurn
        );
        assert_eq!(hidden.message, None);
        assert_eq!(
            hidden.decision,
            EncumbranceMovementDecision::CollapseConsumesTurn
        );
    }

    #[test]
    fn encumbrance_gate_preserves_original_wrapping_and_signed_compare() {
        let outcome = plan_encumbrance_collapse_gate(true, false, true, || 1, || 4_000);

        assert_eq!(
            outcome.load_capacity_threshold,
            Some(encumbrance_load_capacity_threshold(4_000))
        );
        assert_eq!(outcome.load_capacity_threshold, Some(40_050));
        assert!(1i16 > outcome.load_capacity_threshold.unwrap() as i16);
        assert_eq!(
            outcome.decision,
            EncumbranceMovementDecision::CollapseConsumesTurn
        );
    }

    #[test]
    fn airborne_push_off_gate_scans_keypad_neighbors_and_skips_center() {
        let origin = ActorMapPosition::new(10, 20);
        let outcome = plan_airborne_actor_push_off_gate(origin, true, true, |position| {
            (position == ActorMapPosition::new(11, 20)).then_some(WALL_TERRAIN_WORD6)
        });

        assert_eq!(
            outcome.checked_tiles,
            vec![
                AirbornePushOffTileCheck {
                    direction: Direction::DownLeft,
                    position: ActorMapPosition::new(9, 21),
                    tile_word6: None,
                },
                AirbornePushOffTileCheck {
                    direction: Direction::Down,
                    position: ActorMapPosition::new(10, 21),
                    tile_word6: None,
                },
                AirbornePushOffTileCheck {
                    direction: Direction::DownRight,
                    position: ActorMapPosition::new(11, 21),
                    tile_word6: None,
                },
                AirbornePushOffTileCheck {
                    direction: Direction::Left,
                    position: ActorMapPosition::new(9, 20),
                    tile_word6: None,
                },
                AirbornePushOffTileCheck {
                    direction: Direction::Right,
                    position: ActorMapPosition::new(11, 20),
                    tile_word6: Some(WALL_TERRAIN_WORD6),
                },
            ]
        );
        assert_eq!(outcome.support_tile, outcome.checked_tiles.last().copied());
        assert_eq!(
            outcome.message,
            Some(AirbornePushOffMessage::PlayerPushesOffWall)
        );
        assert_eq!(outcome.decision, AirbornePushOffDecision::ContinueMovement);
        assert!(!outcome.current_actor_failed_turn_cost);
    }

    #[test]
    fn airborne_push_off_gate_accepts_second_original_support_tile_value() {
        let origin = ActorMapPosition::new(10, 20);
        let outcome = plan_airborne_actor_push_off_gate(origin, false, true, |position| {
            (position == ActorMapPosition::new(10, 19)).then_some(HARD_WALL_TERRAIN_WORD6)
        });

        assert_eq!(
            outcome.support_tile,
            Some(AirbornePushOffTileCheck {
                direction: Direction::Up,
                position: ActorMapPosition::new(10, 19),
                tile_word6: Some(HARD_WALL_TERRAIN_WORD6),
            })
        );
        assert_eq!(
            outcome.message,
            Some(AirbornePushOffMessage::MonsterPushesOffWall)
        );
        assert_eq!(outcome.decision, AirbornePushOffDecision::ContinueMovement);
    }

    #[test]
    fn airborne_push_off_gate_blocks_without_support_tiles() {
        let origin = ActorMapPosition::new(10, 20);
        let outcome = plan_airborne_actor_push_off_gate(origin, true, true, |_| Some(7));

        assert_eq!(outcome.checked_tiles.len(), 8);
        assert_eq!(outcome.support_tile, None);
        assert_eq!(
            outcome.message,
            Some(AirbornePushOffMessage::PlayerFeetDangling)
        );
        assert_eq!(outcome.decision, AirbornePushOffDecision::Blocked);
        assert!(outcome.current_actor_failed_turn_cost);
    }

    #[test]
    fn airborne_push_off_gate_visible_monster_message_is_visibility_gated() {
        let origin = ActorMapPosition::new(10, 20);
        let hidden_outcome = plan_airborne_actor_push_off_gate(origin, false, false, |position| {
            (position == ActorMapPosition::new(9, 21)).then_some(WALL_TERRAIN_WORD6)
        });
        let blocked_monster_outcome =
            plan_airborne_actor_push_off_gate(origin, false, true, |_| None);

        assert_eq!(hidden_outcome.message, None);
        assert_eq!(
            hidden_outcome.decision,
            AirbornePushOffDecision::ContinueMovement
        );
        assert_eq!(blocked_monster_outcome.message, None);
        assert_eq!(
            blocked_monster_outcome.decision,
            AirbornePushOffDecision::Blocked
        );
        assert!(!blocked_monster_outcome.current_actor_failed_turn_cost);
    }

    #[test]
    fn actor_tile_entry_bounds_match_original_map_window() {
        assert!(actor_tile_entry_position_is_in_bounds(
            ActorMapPosition::new(ACTOR_TILE_ENTRY_X_MIN, ACTOR_TILE_ENTRY_Y_MIN)
        ));
        assert!(actor_tile_entry_position_is_in_bounds(
            ActorMapPosition::new(ACTOR_TILE_ENTRY_X_MAX, ACTOR_TILE_ENTRY_Y_MAX)
        ));

        for position in [
            ActorMapPosition::new(ACTOR_TILE_ENTRY_X_MIN - 1, ACTOR_TILE_ENTRY_Y_MIN),
            ActorMapPosition::new(ACTOR_TILE_ENTRY_X_MAX + 1, ACTOR_TILE_ENTRY_Y_MIN),
            ActorMapPosition::new(ACTOR_TILE_ENTRY_X_MIN, ACTOR_TILE_ENTRY_Y_MIN - 1),
            ActorMapPosition::new(ACTOR_TILE_ENTRY_X_MIN, ACTOR_TILE_ENTRY_Y_MAX + 1),
        ] {
            let outcome = plan_actor_tile_entry(
                position,
                2,
                false,
                &[ActorTileEntryObjectRecord {
                    object_record: 12,
                    has_entry_blocking_effect: true,
                }],
            );

            assert_eq!(outcome.checked_objects, vec![]);
            assert_eq!(outcome.decision, ActorTileEntryDecision::BlockedOutOfBounds);
            assert_eq!(outcome.dos_return, DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN);
        }
    }

    #[test]
    fn actor_tile_entry_blocks_wall_terrain_before_object_scan() {
        for terrain_word6 in [WALL_TERRAIN_WORD6, HARD_WALL_TERRAIN_WORD6] {
            let outcome = plan_actor_tile_entry(
                ActorMapPosition::new(10, 20),
                terrain_word6,
                false,
                &[ActorTileEntryObjectRecord {
                    object_record: 12,
                    has_entry_blocking_effect: true,
                }],
            );

            assert_eq!(outcome.checked_objects, vec![]);
            assert_eq!(outcome.decision, ActorTileEntryDecision::BlockedByTerrain);
            assert_eq!(outcome.dos_return, DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN);
        }
    }

    #[test]
    fn actor_tile_entry_blocks_actor_occupant_before_object_scan() {
        let outcome = plan_actor_tile_entry(
            ActorMapPosition::new(10, 20),
            2,
            true,
            &[ActorTileEntryObjectRecord {
                object_record: 12,
                has_entry_blocking_effect: true,
            }],
        );

        assert_eq!(outcome.checked_objects, vec![]);
        assert_eq!(outcome.decision, ActorTileEntryDecision::BlockedByActor);
        assert_eq!(outcome.dos_return, DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN);
    }

    #[test]
    fn actor_tile_entry_enters_empty_passable_destination() {
        let position = ActorMapPosition::new(10, 20);
        let outcome = plan_actor_tile_entry(position, 2, false, &[]);

        assert_eq!(
            outcome,
            ActorTileEntryOutcome {
                position,
                checked_objects: vec![],
                decision: ActorTileEntryDecision::EnterTile,
                dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
            }
        );
    }

    #[test]
    fn actor_tile_entry_scans_objects_until_entry_blocking_effect() {
        let outcome = plan_actor_tile_entry(
            ActorMapPosition::new(10, 20),
            2,
            false,
            &[
                ActorTileEntryObjectRecord {
                    object_record: 7,
                    has_entry_blocking_effect: false,
                },
                ActorTileEntryObjectRecord {
                    object_record: 8,
                    has_entry_blocking_effect: true,
                },
                ActorTileEntryObjectRecord {
                    object_record: 9,
                    has_entry_blocking_effect: true,
                },
            ],
        );

        assert_eq!(
            outcome.checked_objects,
            vec![
                ActorTileEntryObjectCheck {
                    object_record: 7,
                    has_entry_blocking_effect: false,
                },
                ActorTileEntryObjectCheck {
                    object_record: 8,
                    has_entry_blocking_effect: true,
                },
            ]
        );
        assert_eq!(
            outcome.decision,
            ActorTileEntryDecision::BlockedByObjectEffect
        );
        assert_eq!(outcome.dos_return, DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN);
    }

    #[test]
    fn actor_tile_entry_enters_when_object_chain_has_no_blocking_effect() {
        let outcome = plan_actor_tile_entry(
            ActorMapPosition::new(10, 20),
            2,
            false,
            &[
                ActorTileEntryObjectRecord {
                    object_record: 7,
                    has_entry_blocking_effect: false,
                },
                ActorTileEntryObjectRecord {
                    object_record: 8,
                    has_entry_blocking_effect: false,
                },
            ],
        );

        assert_eq!(
            outcome.checked_objects,
            vec![
                ActorTileEntryObjectCheck {
                    object_record: 7,
                    has_entry_blocking_effect: false,
                },
                ActorTileEntryObjectCheck {
                    object_record: 8,
                    has_entry_blocking_effect: false,
                },
            ]
        );
        assert_eq!(outcome.decision, ActorTileEntryDecision::EnterTile);
        assert_eq!(outcome.dos_return, DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN);
    }

    #[test]
    fn special_terrain_slide_advances_through_four_trace_passable_tiles() {
        let origin = ActorMapPosition::new(10, 10);
        let mut actor_turn_delay = ActorTurnDelay::new(100);

        let outcome = resolve_special_terrain_slide_movement(
            &mut actor_turn_delay,
            SpecialTerrainSlideContext {
                origin,
                direction: Direction::Right,
                is_current_actor: false,
                active_target_position: None,
            },
            |position| position != origin,
            |_| SpecialTerrainSlideTraceTile {
                trace_passable: true,
                terrain_word6: 2,
            },
            || false,
            || SPECIAL_TERRAIN_SLIDE_RANDOM_EVENT_ROLL_LIMIT,
            |_| true,
            || 5,
            |_| None,
        );

        assert_eq!(outcome.final_landing, Some(ActorMapPosition::new(14, 10)));
        assert_eq!(
            outcome
                .trace_probes
                .iter()
                .map(|probe| probe.position)
                .collect::<Vec<_>>(),
            vec![
                ActorMapPosition::new(11, 10),
                ActorMapPosition::new(12, 10),
                ActorMapPosition::new(13, 10),
                ActorMapPosition::new(14, 10),
            ]
        );
        assert_eq!(
            outcome.landing_probes,
            vec![
                SpecialTerrainSlideLandingProbe {
                    attempt_index: 0,
                    stage: SpecialTerrainSlideLandingProbeStage::LoopCandidate,
                    position: ActorMapPosition::new(10, 10),
                    allows_landing: false,
                },
                SpecialTerrainSlideLandingProbe {
                    attempt_index: 1,
                    stage: SpecialTerrainSlideLandingProbeStage::LoopCandidate,
                    position: ActorMapPosition::new(11, 10),
                    allows_landing: true,
                },
                SpecialTerrainSlideLandingProbe {
                    attempt_index: 2,
                    stage: SpecialTerrainSlideLandingProbeStage::LoopCandidate,
                    position: ActorMapPosition::new(12, 10),
                    allows_landing: true,
                },
                SpecialTerrainSlideLandingProbe {
                    attempt_index: 3,
                    stage: SpecialTerrainSlideLandingProbeStage::LoopCandidate,
                    position: ActorMapPosition::new(13, 10),
                    allows_landing: true,
                },
                SpecialTerrainSlideLandingProbe {
                    attempt_index: 4,
                    stage: SpecialTerrainSlideLandingProbeStage::FinalLandingCandidate,
                    position: ActorMapPosition::new(14, 10),
                    allows_landing: true,
                },
            ]
        );
        assert_eq!(
            outcome.placement,
            Some(SpecialTerrainSlidePlacement {
                removes_origin_actor_occupancy: true,
                places_destination_actor_occupancy: true,
                destination: ActorMapPosition::new(14, 10),
            })
        );
        assert_eq!(outcome.sound_check.unwrap().sound_effect, None);
        assert_eq!(outcome.applied_turn_delay, Some(5));
        assert_eq!(outcome.accumulated_turn_delay, 105);
        assert_eq!(outcome.dos_return, DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN);
    }

    #[test]
    fn special_terrain_slide_remembers_last_strict_landing() {
        let origin = ActorMapPosition::new(10, 10);
        let mut actor_turn_delay = ActorTurnDelay::new(0);

        let outcome = resolve_special_terrain_slide_movement(
            &mut actor_turn_delay,
            SpecialTerrainSlideContext {
                origin,
                direction: Direction::Right,
                is_current_actor: false,
                active_target_position: None,
            },
            |position| position.x > origin.x && position.x <= 12,
            |_| SpecialTerrainSlideTraceTile {
                trace_passable: true,
                terrain_word6: 2,
            },
            || false,
            || SPECIAL_TERRAIN_SLIDE_RANDOM_EVENT_ROLL_LIMIT,
            |_| true,
            || 3,
            |_| None,
        );

        assert_eq!(outcome.final_landing, Some(ActorMapPosition::new(12, 10)));
        assert_eq!(
            outcome
                .landing_probes
                .last()
                .map(|probe| (probe.position, probe.allows_landing)),
            Some((ActorMapPosition::new(14, 10), false))
        );
        assert_eq!(
            outcome.placement.unwrap().destination,
            ActorMapPosition::new(12, 10)
        );
    }

    #[test]
    fn special_terrain_slide_non_current_actor_blocked_on_first_trace_returns_zero() {
        let origin = ActorMapPosition::new(10, 10);
        let mut actor_turn_delay = ActorTurnDelay::new(33);
        let mut wall_effect_checks = 0;
        let mut movement_cost_calls = 0;

        let outcome = resolve_special_terrain_slide_movement(
            &mut actor_turn_delay,
            SpecialTerrainSlideContext {
                origin,
                direction: Direction::Right,
                is_current_actor: false,
                active_target_position: None,
            },
            |_| false,
            |_| SpecialTerrainSlideTraceTile {
                trace_passable: false,
                terrain_word6: 2,
            },
            || {
                wall_effect_checks += 1;
                true
            },
            || SPECIAL_TERRAIN_SLIDE_RANDOM_EVENT_ROLL_LIMIT,
            |_| true,
            || {
                movement_cost_calls += 1;
                5
            },
            |_| None,
        );

        assert_eq!(
            outcome.decision,
            SpecialTerrainSlideDecision::BlockedOnFirstTraceForNonCurrentActor
        );
        assert_eq!(outcome.final_landing, None);
        assert_eq!(outcome.placement, None);
        assert_eq!(outcome.sound_check, None);
        assert_eq!(outcome.applied_turn_delay, None);
        assert_eq!(outcome.accumulated_turn_delay, 33);
        assert_eq!(outcome.dos_return, DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN);
        assert_eq!(wall_effect_checks, 0);
        assert_eq!(movement_cost_calls, 0);
    }

    #[test]
    fn special_terrain_slide_current_actor_blocked_first_trace_lands_and_interacts() {
        let origin = ActorMapPosition::new(10, 10);
        let blocked_position = ActorMapPosition::new(11, 10);
        let mut actor_turn_delay = ActorTurnDelay::new(0);
        let mut visible_positions = Vec::new();

        let outcome = resolve_special_terrain_slide_movement(
            &mut actor_turn_delay,
            SpecialTerrainSlideContext {
                origin,
                direction: Direction::Right,
                is_current_actor: true,
                active_target_position: None,
            },
            |_| false,
            |_| SpecialTerrainSlideTraceTile {
                trace_passable: false,
                terrain_word6: 2,
            },
            || false,
            || SPECIAL_TERRAIN_SLIDE_LOW_ROLL_MAX_EXCLUSIVE - 1,
            |position| {
                visible_positions.push(position);
                true
            },
            || 7,
            |position| (position == blocked_position).then_some(42),
        );

        assert_eq!(
            outcome.decision,
            SpecialTerrainSlideDecision::LandAfterBlockedTrace
        );
        assert_eq!(outcome.final_landing, Some(origin));
        assert_eq!(
            outcome.placement.unwrap().destination,
            ActorMapPosition::new(10, 10)
        );
        assert_eq!(
            outcome.sound_check,
            Some(SpecialTerrainSlideSoundCheck {
                visibility_position: origin,
                roll_1_to_20: SPECIAL_TERRAIN_SLIDE_LOW_ROLL_MAX_EXCLUSIVE - 1,
                visible_to_current_actor: Some(true),
                sound_effect: Some(OriginalSoundEffect::SustainedHighNoise),
            })
        );
        assert_eq!(visible_positions, vec![origin]);
        assert_eq!(
            outcome.object_interaction,
            Some(SuccessfulMovementObjectInteractionCall {
                object_record: 42,
                mode: SPECIAL_TERRAIN_SLIDE_OBJECT_INTERACTION_MODE,
            })
        );
        assert_eq!(outcome.applied_turn_delay, Some(7));
        assert_eq!(outcome.accumulated_turn_delay, 7);
        assert_eq!(outcome.dos_return, DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN);
    }

    #[test]
    fn special_terrain_slide_wall_entry_effect_allows_continuation_through_wall3() {
        let origin = ActorMapPosition::new(10, 10);
        let wall_position = ActorMapPosition::new(11, 10);
        let blocked_position = ActorMapPosition::new(12, 10);
        let mut denied_turn_delay = ActorTurnDelay::new(0);
        let mut denied_wall_checks = 0;

        let denied = resolve_special_terrain_slide_movement(
            &mut denied_turn_delay,
            SpecialTerrainSlideContext {
                origin,
                direction: Direction::Right,
                is_current_actor: false,
                active_target_position: None,
            },
            |_| false,
            |_| SpecialTerrainSlideTraceTile {
                trace_passable: false,
                terrain_word6: WALL_TERRAIN_WORD6,
            },
            || {
                denied_wall_checks += 1;
                false
            },
            || SPECIAL_TERRAIN_SLIDE_RANDOM_EVENT_ROLL_LIMIT,
            |_| true,
            || -> u16 { panic!("blocked non-current actor should not be charged") },
            |_| None,
        );

        assert_eq!(denied_wall_checks, 1);
        assert_eq!(
            denied.trace_probes[0],
            SpecialTerrainSlideTraceProbe {
                attempt_index: 0,
                position: wall_position,
                trace_passable: false,
                terrain_word6: WALL_TERRAIN_WORD6,
                wall_entry_effect_allowed: Some(false),
                continues_slide: false,
            }
        );
        assert_eq!(
            denied.decision,
            SpecialTerrainSlideDecision::BlockedOnFirstTraceForNonCurrentActor
        );

        let mut allowed_turn_delay = ActorTurnDelay::new(0);
        let allowed = resolve_special_terrain_slide_movement(
            &mut allowed_turn_delay,
            SpecialTerrainSlideContext {
                origin,
                direction: Direction::Right,
                is_current_actor: false,
                active_target_position: None,
            },
            |position| position == wall_position,
            |position| SpecialTerrainSlideTraceTile {
                trace_passable: false,
                terrain_word6: if position == wall_position {
                    WALL_TERRAIN_WORD6
                } else {
                    2
                },
            },
            || true,
            || SPECIAL_TERRAIN_SLIDE_RANDOM_EVENT_ROLL_LIMIT,
            |_| true,
            || 4,
            |_| None,
        );

        assert_eq!(
            allowed.trace_probes,
            vec![
                SpecialTerrainSlideTraceProbe {
                    attempt_index: 0,
                    position: wall_position,
                    trace_passable: false,
                    terrain_word6: WALL_TERRAIN_WORD6,
                    wall_entry_effect_allowed: Some(true),
                    continues_slide: true,
                },
                SpecialTerrainSlideTraceProbe {
                    attempt_index: 1,
                    position: blocked_position,
                    trace_passable: false,
                    terrain_word6: 2,
                    wall_entry_effect_allowed: None,
                    continues_slide: false,
                },
            ]
        );
        assert_eq!(allowed.final_landing, Some(wall_position));
        assert_eq!(
            allowed.decision,
            SpecialTerrainSlideDecision::LandAfterBlockedTrace
        );
        assert_eq!(allowed.applied_turn_delay, Some(4));
    }

    #[test]
    fn special_terrain_slide_near_active_target_can_stop_non_current_actor_early() {
        let origin = ActorMapPosition::new(10, 10);
        let first_step = ActorMapPosition::new(11, 10);
        let active_target = ActorMapPosition::new(12, 10);
        let mut actor_turn_delay = ActorTurnDelay::new(0);
        let rolls = [
            SPECIAL_TERRAIN_SLIDE_LOW_ROLL_MAX_EXCLUSIVE - 1,
            SPECIAL_TERRAIN_SLIDE_RANDOM_EVENT_ROLL_LIMIT,
        ];
        let mut roll_index = 0;

        let outcome = resolve_special_terrain_slide_movement(
            &mut actor_turn_delay,
            SpecialTerrainSlideContext {
                origin,
                direction: Direction::Right,
                is_current_actor: false,
                active_target_position: Some(active_target),
            },
            |position| position == first_step,
            |_| SpecialTerrainSlideTraceTile {
                trace_passable: true,
                terrain_word6: 2,
            },
            || false,
            || {
                let roll = rolls[roll_index];
                roll_index += 1;
                roll
            },
            |_| true,
            || 6,
            |_| None,
        );

        assert_eq!(
            outcome.decision,
            SpecialTerrainSlideDecision::LandNearActiveTarget
        );
        assert_eq!(outcome.final_landing, Some(first_step));
        assert_eq!(outcome.trace_probes.len(), 1);
        assert_eq!(
            outcome.target_stop_checks,
            vec![SpecialTerrainSlideTargetStopCheck {
                landing_position: first_step,
                active_target_position: active_target,
                roll_1_to_20: SPECIAL_TERRAIN_SLIDE_LOW_ROLL_MAX_EXCLUSIVE - 1,
                stops_slide: true,
            }]
        );
        assert_eq!(
            outcome.sound_check.unwrap().roll_1_to_20,
            SPECIAL_TERRAIN_SLIDE_RANDOM_EVENT_ROLL_LIMIT
        );
        assert_eq!(roll_index, 2);
    }

    #[test]
    fn standing_tile_trap_gate_skips_scan_without_stuck_flag() {
        let objects = [StandingTileTrapObjectRecord {
            object_record: 7,
            has_pit_trap_effect: true,
            has_web_trap_effect: true,
        }];

        let outcome = plan_standing_tile_trap_movement_gate(
            ActorStatusFlags30::from_status_flags_30(0),
            &objects,
        );

        assert_eq!(
            outcome,
            StandingTileTrapMovementOutcome {
                checked_objects: vec![],
                trap_effect_call: None,
                clears_stuck_flag: false,
                continues_to_normal_movement: true,
                returns_success_without_turn_delay: false,
                decision: StandingTileTrapMovementDecision::ContinueNormalMovement,
            }
        );
    }

    #[test]
    fn standing_tile_trap_gate_resolves_first_pit_trap_and_suppresses_movement() {
        let objects = [
            StandingTileTrapObjectRecord {
                object_record: 3,
                has_pit_trap_effect: false,
                has_web_trap_effect: false,
            },
            StandingTileTrapObjectRecord {
                object_record: 5,
                has_pit_trap_effect: true,
                has_web_trap_effect: true,
            },
            StandingTileTrapObjectRecord {
                object_record: 8,
                has_pit_trap_effect: false,
                has_web_trap_effect: true,
            },
        ];

        let outcome = plan_standing_tile_trap_movement_gate(
            ActorStatusFlags30::from_status_flags_30(ACTOR_STATUS_STUCK_IN_TILE_TRAP),
            &objects,
        );

        assert_eq!(outcome.checked_objects, objects[..2]);
        assert_eq!(
            outcome.trap_effect_call,
            Some(StandingTileTrapEffectCall {
                object_record: 5,
                effect_kind: StandingTileTrapEffectKind::PitTrap,
                effect_code: PIT_TRAP_EFFECT_CODE,
            })
        );
        assert!(!outcome.clears_stuck_flag);
        assert!(!outcome.continues_to_normal_movement);
        assert!(outcome.returns_success_without_turn_delay);
        assert_eq!(
            outcome.decision,
            StandingTileTrapMovementDecision::ResolveTrapEffectAndReturnSuccess
        );
    }

    #[test]
    fn standing_tile_trap_gate_resolves_web_trap_when_pit_effect_absent() {
        let objects = [StandingTileTrapObjectRecord {
            object_record: 11,
            has_pit_trap_effect: false,
            has_web_trap_effect: true,
        }];

        let outcome = plan_standing_tile_trap_movement_gate(
            ActorStatusFlags30::from_status_flags_30(ACTOR_STATUS_STUCK_IN_TILE_TRAP),
            &objects,
        );

        assert_eq!(
            outcome.trap_effect_call,
            Some(StandingTileTrapEffectCall {
                object_record: 11,
                effect_kind: StandingTileTrapEffectKind::WebTrap,
                effect_code: WEB_TRAP_EFFECT_CODE,
            })
        );
        assert!(!outcome.continues_to_normal_movement);
        assert!(outcome.returns_success_without_turn_delay);
    }

    #[test]
    fn standing_tile_trap_gate_clears_stuck_flag_when_no_trap_effect_remains() {
        let objects = [
            StandingTileTrapObjectRecord {
                object_record: 1,
                has_pit_trap_effect: false,
                has_web_trap_effect: false,
            },
            StandingTileTrapObjectRecord {
                object_record: 2,
                has_pit_trap_effect: false,
                has_web_trap_effect: false,
            },
        ];

        let outcome = plan_standing_tile_trap_movement_gate(
            ActorStatusFlags30::from_status_flags_30(ACTOR_STATUS_STUCK_IN_TILE_TRAP),
            &objects,
        );

        assert_eq!(outcome.checked_objects, objects);
        assert_eq!(outcome.trap_effect_call, None);
        assert!(outcome.clears_stuck_flag);
        assert!(outcome.continues_to_normal_movement);
        assert!(!outcome.returns_success_without_turn_delay);
        assert_eq!(
            outcome.decision,
            StandingTileTrapMovementDecision::ContinueNormalMovement
        );
    }

    #[test]
    fn standing_pit_trap_effect_reports_stuck_message_and_charges_turn_delay() {
        let mut movement_cost_calls = 0;
        let mut turn_delay = ActorTurnDelay::new(12);

        let outcome = resolve_standing_pit_trap_effect(&mut turn_delay, || {
            movement_cost_calls += 1;
            7
        });

        assert_eq!(
            outcome,
            StandingPitTrapEffectOutcome {
                message: StandingPitTrapMessage::StillStuckInPit,
                applied_turn_delay: 7,
                accumulated_turn_delay: 19,
                dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
            }
        );
        assert_eq!(movement_cost_calls, 1);
        assert_eq!(turn_delay.accumulated_delay, 19);
    }

    #[test]
    fn standing_pit_trap_effect_preserves_original_turn_delay_wrapping() {
        let mut turn_delay = ActorTurnDelay::new(0xfffe);

        let outcome = resolve_standing_pit_trap_effect(&mut turn_delay, || 5);

        assert_eq!(outcome.applied_turn_delay, 5);
        assert_eq!(outcome.accumulated_turn_delay, 3);
        assert_eq!(turn_delay.accumulated_delay, 3);
    }

    #[test]
    fn standing_web_trap_stuck_turn_reports_player_message_and_charges_turn_delay() {
        let mut movement_cost_calls = 0;
        let mut turn_delay = ActorTurnDelay::new(4);

        let outcome = resolve_standing_web_trap_stuck_turn(&mut turn_delay, true, || {
            movement_cost_calls += 1;
            9
        });

        assert_eq!(
            outcome,
            StandingWebTrapStuckTurnOutcome {
                message: Some(StandingWebTrapStuckMessage::PlayerStillStuckInWeb),
                applied_turn_delay: 9,
                accumulated_turn_delay: 13,
                dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
            }
        );
        assert_eq!(movement_cost_calls, 1);
        assert_eq!(turn_delay.accumulated_delay, 13);
    }

    #[test]
    fn standing_web_trap_stuck_turn_non_current_actor_is_silent_but_still_charged() {
        let mut turn_delay = ActorTurnDelay::new(20);

        let outcome = resolve_standing_web_trap_stuck_turn(&mut turn_delay, false, || 3);

        assert_eq!(
            outcome,
            StandingWebTrapStuckTurnOutcome {
                message: None,
                applied_turn_delay: 3,
                accumulated_turn_delay: 23,
                dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
            }
        );
        assert_eq!(turn_delay.accumulated_delay, 23);
    }

    #[test]
    fn standing_web_trap_stuck_turn_preserves_original_turn_delay_wrapping() {
        let mut turn_delay = ActorTurnDelay::new(0xffff);

        let outcome = resolve_standing_web_trap_stuck_turn(&mut turn_delay, true, || 2);

        assert_eq!(outcome.accumulated_turn_delay, 1);
        assert_eq!(turn_delay.accumulated_delay, 1);
    }

    #[test]
    fn web_trap_entry_margin_above_threshold_rips_current_actor_free() {
        let outcome = plan_web_trap_entry_effect(true, true, 20, 12, 4);

        assert_eq!(
            outcome,
            WebTrapEntryEffectOutcome {
                physical_capacity_score: 20,
                web_strength_word_12: 12,
                web_strength_reduction: 2,
                escape_margin_score: WEB_TRAP_ESCAPE_MARGIN_THRESHOLD + 1,
                message: Some(WebTrapEntryMessage::PlayerRipsThroughWeb),
                sets_stuck_in_tile_trap_flag: false,
                stuck_turn_schedule: None,
                decision: WebTrapEntryDecision::RipsFree,
                dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
            }
        );
    }

    #[test]
    fn web_trap_entry_margin_at_threshold_sticks_and_schedules_stuck_turn() {
        let outcome = plan_web_trap_entry_effect(true, true, 19, 12, 4);

        assert_eq!(
            outcome,
            WebTrapEntryEffectOutcome {
                physical_capacity_score: 19,
                web_strength_word_12: 12,
                web_strength_reduction: 2,
                escape_margin_score: WEB_TRAP_ESCAPE_MARGIN_THRESHOLD,
                message: Some(WebTrapEntryMessage::PlayerSticksToWeb),
                sets_stuck_in_tile_trap_flag: true,
                stuck_turn_schedule: Some(WebTrapStuckTurnSchedule {
                    callback_selector: WEB_TRAP_STUCK_TURN_CALLBACK_SELECTOR,
                    mode: WEB_TRAP_STUCK_TURN_MODE,
                    duration_seed: 4,
                    delay: 200,
                }),
                decision: WebTrapEntryDecision::SticksToWeb,
                dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
            }
        );
    }

    #[test]
    fn web_trap_entry_non_current_messages_are_visibility_gated() {
        let visible_rips = plan_web_trap_entry_effect(false, true, 20, 12, 1);
        let hidden_rips = plan_web_trap_entry_effect(false, false, 20, 12, 1);
        let visible_sticks = plan_web_trap_entry_effect(false, true, 19, 12, 1);
        let hidden_sticks = plan_web_trap_entry_effect(false, false, 19, 12, 1);

        assert_eq!(
            visible_rips.message,
            Some(WebTrapEntryMessage::VisibleMonsterRipsThroughWeb)
        );
        assert_eq!(hidden_rips.message, None);
        assert_eq!(
            visible_sticks.message,
            Some(WebTrapEntryMessage::VisibleMonsterSticksToWeb)
        );
        assert_eq!(hidden_sticks.message, None);
        assert!(hidden_sticks.sets_stuck_in_tile_trap_flag);
        assert!(hidden_sticks.stuck_turn_schedule.is_some());
    }

    #[test]
    fn web_trap_entry_uses_signed_division_and_wrapping_subtract() {
        let negative_strength = plan_web_trap_entry_effect(true, true, 1, -7, 0);
        let wrapped_margin = plan_web_trap_entry_effect(true, true, i16::MIN, 6, 0);

        assert_eq!(negative_strength.web_strength_reduction, -1);
        assert_eq!(negative_strength.escape_margin_score, 2);
        assert_eq!(
            negative_strength.decision,
            WebTrapEntryDecision::SticksToWeb
        );
        assert_eq!(wrapped_margin.web_strength_reduction, 1);
        assert_eq!(wrapped_margin.escape_margin_score, i16::MAX);
        assert_eq!(wrapped_margin.decision, WebTrapEntryDecision::RipsFree);
    }

    #[test]
    fn web_trap_entry_schedule_delay_preserves_original_low_word_multiply() {
        let outcome = plan_web_trap_entry_effect(true, true, 0, 0, 0x8000);

        assert_eq!(
            outcome.stuck_turn_schedule,
            Some(WebTrapStuckTurnSchedule {
                callback_selector: WEB_TRAP_STUCK_TURN_CALLBACK_SELECTOR,
                mode: WEB_TRAP_STUCK_TURN_MODE,
                duration_seed: 0x8000,
                delay: 0,
            })
        );
    }

    #[test]
    fn occupied_actor_gate_routes_current_actor_to_interaction_without_reaction_roll() {
        let mut roll_calls = 0;
        let outcome = plan_occupied_actor_movement_gate(
            OccupiedActorMovementContext {
                mover_is_current_actor: true,
                ..occupied_actor_context()
            },
            || {
                roll_calls += 1;
                1
            },
        );

        assert_eq!(
            outcome,
            OccupiedActorMovementOutcome {
                decision: OccupiedActorMovementDecision::CurrentActorInteraction,
                reaction_roll_1_to_10: None,
                reset_destination_control: false,
                message: None,
            }
        );
        assert_eq!(roll_calls, 0);
    }

    #[test]
    fn occupied_actor_gate_blocks_destination_current_actor_without_reaction_roll() {
        let mut roll_calls = 0;
        let outcome = plan_occupied_actor_movement_gate(
            OccupiedActorMovementContext {
                destination_actor_is_current_actor: true,
                ..occupied_actor_context()
            },
            || {
                roll_calls += 1;
                1
            },
        );

        assert_eq!(
            outcome,
            OccupiedActorMovementOutcome {
                decision: OccupiedActorMovementDecision::BlockMovement,
                reaction_roll_1_to_10: None,
                reset_destination_control: false,
                message: None,
            }
        );
        assert_eq!(roll_calls, 0);
    }

    #[test]
    fn occupied_actor_gate_blocks_two_targeted_actors_without_reaction_roll() {
        let mut roll_calls = 0;
        let outcome = plan_occupied_actor_movement_gate(
            OccupiedActorMovementContext {
                mover_has_active_target: true,
                destination_actor_has_active_target: true,
                ..occupied_actor_context()
            },
            || {
                roll_calls += 1;
                1
            },
        );

        assert_eq!(
            outcome,
            OccupiedActorMovementOutcome {
                decision: OccupiedActorMovementDecision::BlockMovement,
                reaction_roll_1_to_10: None,
                reset_destination_control: false,
                message: None,
            }
        );
        assert_eq!(roll_calls, 0);
    }

    #[test]
    fn occupied_actor_gate_high_reaction_roll_blocks_without_control_reset() {
        let outcome = plan_occupied_actor_movement_gate(
            OccupiedActorMovementContext {
                mover_has_active_target: true,
                destination_actor_flags_2d: ACTOR_FLAG_SPELLCAST_INTERRUPTIBLE_WHEN_BUMPED,
                destination_actor_has_active_target_after_control_reset: true,
                destination_visible_to_current_actor: true,
                ..occupied_actor_context()
            },
            || OCCUPIED_ACTOR_CONTROL_RESET_ROLL_MAX_EXCLUSIVE,
        );

        assert_eq!(
            outcome,
            OccupiedActorMovementOutcome {
                decision: OccupiedActorMovementDecision::BlockMovement,
                reaction_roll_1_to_10: Some(OCCUPIED_ACTOR_CONTROL_RESET_ROLL_MAX_EXCLUSIVE),
                reset_destination_control: false,
                message: None,
            }
        );
    }

    #[test]
    fn occupied_actor_gate_low_reaction_roll_resets_control_and_reports_spellcast_interrupt() {
        let outcome = plan_occupied_actor_movement_gate(
            OccupiedActorMovementContext {
                destination_actor_has_active_target: true,
                destination_actor_flags_2d: ACTOR_FLAG_SPELLCAST_INTERRUPTIBLE_WHEN_BUMPED,
                destination_actor_has_active_target_after_control_reset: true,
                destination_visible_to_current_actor: true,
                ..occupied_actor_context()
            },
            || OCCUPIED_ACTOR_CONTROL_RESET_ROLL_MAX_EXCLUSIVE - 1,
        );

        assert_eq!(
            outcome,
            OccupiedActorMovementOutcome {
                decision: OccupiedActorMovementDecision::BlockMovement,
                reaction_roll_1_to_10: Some(OCCUPIED_ACTOR_CONTROL_RESET_ROLL_MAX_EXCLUSIVE - 1),
                reset_destination_control: true,
                message: Some(OccupiedActorMovementMessage::SpellcastInterrupted),
            }
        );
    }

    #[test]
    fn occupied_actor_gate_spellcast_interrupt_message_needs_target_flag_and_visibility() {
        for context in [
            OccupiedActorMovementContext {
                destination_actor_has_active_target: true,
                destination_actor_flags_2d: 0,
                destination_actor_has_active_target_after_control_reset: true,
                destination_visible_to_current_actor: true,
                ..occupied_actor_context()
            },
            OccupiedActorMovementContext {
                destination_actor_has_active_target: true,
                destination_actor_flags_2d: ACTOR_FLAG_SPELLCAST_INTERRUPTIBLE_WHEN_BUMPED,
                destination_actor_has_active_target_after_control_reset: false,
                destination_visible_to_current_actor: true,
                ..occupied_actor_context()
            },
            OccupiedActorMovementContext {
                destination_actor_has_active_target: true,
                destination_actor_flags_2d: ACTOR_FLAG_SPELLCAST_INTERRUPTIBLE_WHEN_BUMPED,
                destination_actor_has_active_target_after_control_reset: true,
                destination_visible_to_current_actor: false,
                ..occupied_actor_context()
            },
        ] {
            let outcome = plan_occupied_actor_movement_gate(context, || {
                OCCUPIED_ACTOR_CONTROL_RESET_ROLL_MAX_EXCLUSIVE - 1
            });

            assert_eq!(
                outcome,
                OccupiedActorMovementOutcome {
                    decision: OccupiedActorMovementDecision::BlockMovement,
                    reaction_roll_1_to_10: Some(
                        OCCUPIED_ACTOR_CONTROL_RESET_ROLL_MAX_EXCLUSIVE - 1
                    ),
                    reset_destination_control: true,
                    message: None,
                }
            );
        }
    }

    #[test]
    fn current_actor_occupied_actor_interaction_connected_attack_plays_hit_sound() {
        use std::cell::RefCell;

        let mut turn_delay = ActorTurnDelay::new(20);
        let calls = RefCell::new(Vec::new());

        let outcome = finish_current_actor_occupied_actor_interaction(
            &mut turn_delay,
            current_actor_occupied_actor_interaction_context(true),
            || {
                calls
                    .borrow_mut()
                    .push("current_actor_movement_turn_delay_cost");
                10
            },
        );

        assert_eq!(
            outcome,
            CurrentActorOccupiedActorInteractionOutcome {
                attack_connected: true,
                hit_sound_effect: Some(OriginalSoundEffect::LongRumbleRoll),
                apply_hit_effect: true,
                attack_timing: crate::game::combat::AttackTurnDelayDivisorOutcome {
                    combat_power_score: 18,
                    base_divisor: 3,
                    selected_item: Some(crate::game::combat::AttackTurnDelaySelectedItem {
                        slot: crate::game::combat::EquippedAttackItemSlot::PrimaryHand,
                        record_index: 3,
                        raw_delay_weight: 10,
                        normalized_delay_weight: 10,
                    }),
                    item_delay_weight_for_ratio: 10,
                    physical_capacity_score: 10,
                    item_to_capacity_ratio: 1,
                    adjusted_divisor: 3,
                    final_divisor: 3,
                },
                attack_turn_delay_divisor: 3,
                base_movement_turn_delay_cost: 10,
                applied_turn_delay: 4,
                accumulated_turn_delay: 24,
                dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
            }
        );
        assert_eq!(turn_delay.accumulated_delay, 24);
        assert_eq!(
            calls.into_inner(),
            ["current_actor_movement_turn_delay_cost"]
        );
    }

    #[test]
    fn current_actor_occupied_actor_interaction_unconnected_attack_skips_hit_effects() {
        let mut turn_delay = ActorTurnDelay::new(20);

        let outcome = finish_current_actor_occupied_actor_interaction(
            &mut turn_delay,
            CurrentActorOccupiedActorInteractionContext {
                current_actor_combat_power_score: 18,
                current_actor_physical_capacity_effect_score: 10,
                current_actor_attack_turn_delay_loadout: AttackTurnDelayLoadout::default(),
                ..current_actor_occupied_actor_interaction_context(false)
            },
            || 9,
        );

        assert_eq!(
            outcome,
            CurrentActorOccupiedActorInteractionOutcome {
                attack_connected: false,
                hit_sound_effect: None,
                apply_hit_effect: false,
                attack_timing: crate::game::combat::AttackTurnDelayDivisorOutcome {
                    combat_power_score: 18,
                    base_divisor: 3,
                    selected_item: None,
                    item_delay_weight_for_ratio: 0,
                    physical_capacity_score: 10,
                    item_to_capacity_ratio: 0,
                    adjusted_divisor: 4,
                    final_divisor: 4,
                },
                attack_turn_delay_divisor: 4,
                base_movement_turn_delay_cost: 9,
                applied_turn_delay: 3,
                accumulated_turn_delay: 23,
                dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
            }
        );
        assert_eq!(turn_delay.accumulated_delay, 23);
    }

    #[test]
    fn current_actor_occupied_actor_interaction_preserves_signed_division_and_word_wrapping() {
        let mut turn_delay = ActorTurnDelay::new(0);

        let outcome = finish_current_actor_occupied_actor_interaction(
            &mut turn_delay,
            CurrentActorOccupiedActorInteractionContext {
                current_actor_combat_power_score: 11,
                ..current_actor_occupied_actor_interaction_context(false)
            },
            || -5,
        );

        assert_eq!(outcome.attack_turn_delay_divisor, 2);
        assert_eq!(outcome.applied_turn_delay, -1);
        assert_eq!(outcome.accumulated_turn_delay, 0xffff);
        assert_eq!(turn_delay.accumulated_delay, 0xffff);
    }

    #[test]
    fn empty_destination_entry_accepts_passable_tile_without_wall_effect_check() {
        let mut wall_effect_calls = 0;

        let outcome = plan_empty_destination_movement_entry(true, true, WALL_TERRAIN_WORD6, || {
            wall_effect_calls += 1;
            false
        });

        assert_eq!(
            outcome,
            EmptyDestinationMovementOutcome {
                destination_tile_word6: WALL_TERRAIN_WORD6,
                checked_wall_entry_effect: false,
                wall_entry_effect_allowed: None,
                decision: EmptyDestinationMovementDecision::EnterDestination,
            }
        );
        assert_eq!(wall_effect_calls, 0);
    }

    #[test]
    fn empty_destination_entry_accepts_wall_when_wall_entry_effect_allows_movement() {
        let mut wall_effect_calls = 0;

        let outcome =
            plan_empty_destination_movement_entry(false, false, WALL_TERRAIN_WORD6, || {
                wall_effect_calls += 1;
                true
            });

        assert_eq!(
            outcome,
            EmptyDestinationMovementOutcome {
                destination_tile_word6: WALL_TERRAIN_WORD6,
                checked_wall_entry_effect: true,
                wall_entry_effect_allowed: Some(true),
                decision: EmptyDestinationMovementDecision::EnterDestination,
            }
        );
        assert_eq!(wall_effect_calls, 1);
    }

    #[test]
    fn empty_destination_entry_blocks_non_current_actor_after_failed_wall_effect() {
        let outcome =
            plan_empty_destination_movement_entry(false, false, WALL_TERRAIN_WORD6, || false);

        assert_eq!(
            outcome,
            EmptyDestinationMovementOutcome {
                destination_tile_word6: WALL_TERRAIN_WORD6,
                checked_wall_entry_effect: true,
                wall_entry_effect_allowed: Some(false),
                decision: EmptyDestinationMovementDecision::BlockMovement,
            }
        );
    }

    #[test]
    fn empty_destination_entry_routes_current_actor_wall_into_digging_path() {
        let outcome =
            plan_empty_destination_movement_entry(true, false, WALL_TERRAIN_WORD6, || false);

        assert_eq!(
            outcome,
            EmptyDestinationMovementOutcome {
                destination_tile_word6: WALL_TERRAIN_WORD6,
                checked_wall_entry_effect: true,
                wall_entry_effect_allowed: Some(false),
                decision: EmptyDestinationMovementDecision::CurrentActorWallDigging,
            }
        );
    }

    #[test]
    fn empty_destination_entry_routes_hard_wall_without_wall_entry_effect_check() {
        let mut wall_effect_calls = 0;

        let outcome =
            plan_empty_destination_movement_entry(true, false, HARD_WALL_TERRAIN_WORD6, || {
                wall_effect_calls += 1;
                true
            });

        assert_eq!(
            outcome,
            EmptyDestinationMovementOutcome {
                destination_tile_word6: HARD_WALL_TERRAIN_WORD6,
                checked_wall_entry_effect: false,
                wall_entry_effect_allowed: None,
                decision: EmptyDestinationMovementDecision::CurrentActorWallDigging,
            }
        );
        assert_eq!(wall_effect_calls, 0);
    }

    #[test]
    fn empty_destination_entry_routes_current_actor_non_wall_to_blocked_object_path() {
        let mut wall_effect_calls = 0;

        let outcome = plan_empty_destination_movement_entry(true, false, 6, || {
            wall_effect_calls += 1;
            true
        });

        assert_eq!(
            outcome,
            EmptyDestinationMovementOutcome {
                destination_tile_word6: 6,
                checked_wall_entry_effect: false,
                wall_entry_effect_allowed: None,
                decision: EmptyDestinationMovementDecision::CurrentActorBlockedDestinationObject,
            }
        );
        assert_eq!(wall_effect_calls, 0);
    }

    #[test]
    fn held_wall_digging_tool_selection_prefers_first_usable_held_item() {
        let first = HeldWallDiggingToolCandidate {
            slot: HeldWallDiggingToolSlot::FirstHeldItem,
            matches_wall_digging_tool_kind: true,
            ready_state: WALL_DIGGING_TOOL_READY_STATE,
        };
        let second = HeldWallDiggingToolCandidate {
            slot: HeldWallDiggingToolSlot::SecondHeldItem,
            matches_wall_digging_tool_kind: true,
            ready_state: WALL_DIGGING_TOOL_READY_STATE,
        };

        assert_eq!(
            select_held_wall_digging_tool(Some(first), Some(second)),
            Some(first)
        );
    }

    #[test]
    fn held_wall_digging_tool_selection_falls_back_to_second_usable_held_item() {
        let first = HeldWallDiggingToolCandidate {
            slot: HeldWallDiggingToolSlot::FirstHeldItem,
            matches_wall_digging_tool_kind: true,
            ready_state: 2,
        };
        let second = HeldWallDiggingToolCandidate {
            slot: HeldWallDiggingToolSlot::SecondHeldItem,
            matches_wall_digging_tool_kind: true,
            ready_state: WALL_DIGGING_TOOL_READY_STATE,
        };

        assert_eq!(
            select_held_wall_digging_tool(Some(first), Some(second)),
            Some(second)
        );
    }

    #[test]
    fn wall_digging_without_usable_tool_calls_blocked_wall_handler() {
        let mut roll_calls = 0;
        let mut score_calls = 0;
        let held_item = HeldWallDiggingToolCandidate {
            slot: HeldWallDiggingToolSlot::FirstHeldItem,
            matches_wall_digging_tool_kind: false,
            ready_state: WALL_DIGGING_TOOL_READY_STATE,
        };

        let outcome = plan_current_actor_wall_digging(
            Some(held_item),
            None,
            || {
                roll_calls += 1;
                1
            },
            || {
                score_calls += 1;
                100
            },
        );

        assert_eq!(
            outcome,
            CurrentActorWallDiggingOutcome {
                selected_tool: None,
                hit_wall_sound_effect: None,
                messages: vec![],
                chance_roll_1_to_100: None,
                digging_effect_score: None,
                wall_terrain_replaced: false,
                call_blocked_wall_handler: true,
                decision: CurrentActorWallDiggingDecision::BlockedWithoutTool,
            }
        );
        assert_eq!(roll_calls, 0);
        assert_eq!(score_calls, 0);
    }

    #[test]
    fn wall_digging_success_replaces_wall_after_start_message_and_sound() {
        let tool = HeldWallDiggingToolCandidate {
            slot: HeldWallDiggingToolSlot::FirstHeldItem,
            matches_wall_digging_tool_kind: true,
            ready_state: WALL_DIGGING_TOOL_READY_STATE,
        };

        let outcome = plan_current_actor_wall_digging(Some(tool), None, || 40, || 40);

        assert_eq!(
            outcome,
            CurrentActorWallDiggingOutcome {
                selected_tool: Some(tool),
                hit_wall_sound_effect: Some(OriginalSoundEffect::ChaoticSparkle),
                messages: vec![
                    WallDiggingMessage::PlayerStartsDigging,
                    WallDiggingMessage::PlayerDigsThroughWall,
                ],
                chance_roll_1_to_100: Some(40),
                digging_effect_score: Some(40),
                wall_terrain_replaced: true,
                call_blocked_wall_handler: false,
                decision: CurrentActorWallDiggingDecision::WallDugThrough,
            }
        );
    }

    #[test]
    fn wall_digging_failed_roll_reports_tiring_message() {
        let tool = HeldWallDiggingToolCandidate {
            slot: HeldWallDiggingToolSlot::FirstHeldItem,
            matches_wall_digging_tool_kind: true,
            ready_state: WALL_DIGGING_TOOL_READY_STATE,
        };

        let outcome = plan_current_actor_wall_digging(Some(tool), None, || 41, || 40);

        assert_eq!(
            outcome,
            CurrentActorWallDiggingOutcome {
                selected_tool: Some(tool),
                hit_wall_sound_effect: Some(OriginalSoundEffect::ChaoticSparkle),
                messages: vec![
                    WallDiggingMessage::PlayerStartsDigging,
                    WallDiggingMessage::PlayerDiggingIsTiring,
                ],
                chance_roll_1_to_100: Some(41),
                digging_effect_score: Some(40),
                wall_terrain_replaced: false,
                call_blocked_wall_handler: false,
                decision: CurrentActorWallDiggingDecision::DiggingFatiguesPlayer,
            }
        );
    }

    #[test]
    fn wall_digging_uses_original_signed_score_compare() {
        let tool = HeldWallDiggingToolCandidate {
            slot: HeldWallDiggingToolSlot::FirstHeldItem,
            matches_wall_digging_tool_kind: true,
            ready_state: WALL_DIGGING_TOOL_READY_STATE,
        };

        let outcome = plan_current_actor_wall_digging(Some(tool), None, || 1, || -1);

        assert_eq!(
            outcome.decision,
            CurrentActorWallDiggingDecision::DiggingFatiguesPlayer
        );
        assert!(!outcome.wall_terrain_replaced);
    }

    #[test]
    fn blocked_destination_object_interaction_without_object_skips_effect_call() {
        assert_eq!(
            plan_blocked_destination_object_interaction(None),
            BlockedDestinationObjectInteractionOutcome {
                effect_call: None,
                continues_to_blocked_tail: true,
            }
        );
    }

    #[test]
    fn blocked_destination_object_interaction_calls_object_effect_head() {
        assert_eq!(
            plan_blocked_destination_object_interaction(Some(BlockedDestinationObjectRecord {
                object_record: 17,
                child_effect_head: Some(29),
            })),
            BlockedDestinationObjectInteractionOutcome {
                effect_call: Some(BlockedDestinationObjectEffectCall {
                    object_record: 17,
                    child_effect_head: Some(29),
                    effect_code: BLOCKED_DESTINATION_OBJECT_EFFECT_CODE,
                }),
                continues_to_blocked_tail: true,
            }
        );
    }

    #[test]
    fn successful_direct_actor_movement_places_actor_and_charges_turn_delay() {
        let mut turn_delay = ActorTurnDelay::new(30);
        let destination = ActorMapPosition::new(12, 18);

        let outcome = finish_successful_direct_actor_movement(
            &mut turn_delay,
            destination,
            false,
            Some(17),
            || 9,
        );

        assert_eq!(
            outcome,
            SuccessfulDirectActorMovementOutcome {
                placement: SuccessfulMovementPlacement {
                    destination,
                    clears_previous_actor_tile: true,
                },
                current_actor_step_sound_effect: None,
                destination_object_checked: false,
                destination_object_interaction: None,
                applied_turn_delay: 9,
                accumulated_turn_delay: 39,
                dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
            }
        );
        assert_eq!(turn_delay.accumulated_delay, 39);
    }

    #[test]
    fn successful_direct_actor_movement_current_actor_plays_step_sound_and_checks_destination_object(
    ) {
        let mut turn_delay = ActorTurnDelay::new(30);
        let destination = ActorMapPosition::new(12, 18);

        let outcome = finish_successful_direct_actor_movement(
            &mut turn_delay,
            destination,
            true,
            Some(17),
            || 9,
        );

        assert_eq!(
            outcome,
            SuccessfulDirectActorMovementOutcome {
                placement: SuccessfulMovementPlacement {
                    destination,
                    clears_previous_actor_tile: true,
                },
                current_actor_step_sound_effect: Some(OriginalSoundEffect::RollingCaveRumble),
                destination_object_checked: true,
                destination_object_interaction: Some(SuccessfulMovementObjectInteractionCall {
                    object_record: 17,
                    mode: SUCCESSFUL_MOVEMENT_DESTINATION_OBJECT_MODE,
                }),
                applied_turn_delay: 9,
                accumulated_turn_delay: 39,
                dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
            }
        );
    }

    #[test]
    fn successful_direct_actor_movement_current_actor_skips_missing_destination_object() {
        let mut turn_delay = ActorTurnDelay::new(30);

        let outcome = finish_successful_direct_actor_movement(
            &mut turn_delay,
            ActorMapPosition::new(12, 18),
            true,
            None,
            || 9,
        );

        assert_eq!(outcome.destination_object_checked, true);
        assert_eq!(outcome.destination_object_interaction, None);
    }

    #[test]
    fn successful_direct_actor_movement_preserves_original_turn_delay_wrapping() {
        let mut turn_delay = ActorTurnDelay::new(0xfffe);

        let outcome = finish_successful_direct_actor_movement(
            &mut turn_delay,
            ActorMapPosition::new(12, 18),
            false,
            None,
            || 5,
        );

        assert_eq!(outcome.accumulated_turn_delay, 3);
        assert_eq!(turn_delay.accumulated_delay, 3);
    }

    #[test]
    fn blocked_direct_actor_movement_charges_current_actor_turn_delay() {
        let mut turn_delay = ActorTurnDelay::new(30);
        let mut cost_calls = 0;

        let outcome = finish_blocked_direct_actor_movement(&mut turn_delay, true, || {
            cost_calls += 1;
            7
        });

        assert_eq!(
            outcome,
            BlockedDirectActorMovementOutcome {
                applied_current_actor_cost: Some(7),
                accumulated_turn_delay: 37,
                dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
            }
        );
        assert_eq!(turn_delay.accumulated_delay, 37);
        assert_eq!(cost_calls, 1);
    }

    #[test]
    fn blocked_direct_actor_movement_skips_turn_delay_for_non_current_actor() {
        let mut turn_delay = ActorTurnDelay::new(30);
        let mut cost_calls = 0;

        let outcome = finish_blocked_direct_actor_movement(&mut turn_delay, false, || {
            cost_calls += 1;
            7
        });

        assert_eq!(
            outcome,
            BlockedDirectActorMovementOutcome {
                applied_current_actor_cost: None,
                accumulated_turn_delay: 30,
                dos_return: DIRECT_ACTOR_MOVEMENT_BLOCKED_DOS_RETURN,
            }
        );
        assert_eq!(turn_delay.accumulated_delay, 30);
        assert_eq!(cost_calls, 0);
    }

    #[test]
    fn blocked_direct_actor_movement_preserves_original_word_wrapping() {
        let mut turn_delay = ActorTurnDelay::new(0xfffe);

        let outcome = finish_blocked_direct_actor_movement(&mut turn_delay, true, || 5);

        assert_eq!(outcome.accumulated_turn_delay, 3);
        assert_eq!(turn_delay.accumulated_delay, 3);
    }

    #[test]
    fn actor_movement_turn_delay_cost_uses_effect_adjusted_positive_score() {
        let cost = resolve_actor_movement_turn_delay_cost(12, 7, false);

        assert_eq!(
            cost,
            ActorMovementTurnDelayCost {
                descriptor_base_turn_delay_cost: 12,
                effect_code: ACTOR_MOVEMENT_TURN_DELAY_EFFECT_CODE,
                effect_adjusted_turn_delay_cost: 7,
                minimum_turn_delay_cost: ACTOR_MOVEMENT_TURN_DELAY_MINIMUM,
                resolved_turn_delay_cost: 7,
            }
        );
    }

    #[test]
    fn actor_movement_turn_delay_cost_floors_non_current_actor_at_one() {
        assert_eq!(
            resolve_actor_movement_turn_delay_cost(4, 0, false).resolved_turn_delay_cost,
            ACTOR_MOVEMENT_TURN_DELAY_MINIMUM
        );
        assert_eq!(
            resolve_actor_movement_turn_delay_cost(4, -5, false).resolved_turn_delay_cost,
            ACTOR_MOVEMENT_TURN_DELAY_MINIMUM
        );
    }

    #[test]
    fn actor_movement_turn_delay_cost_floors_current_actor_at_two() {
        assert_eq!(
            resolve_actor_movement_turn_delay_cost(4, 1, true).resolved_turn_delay_cost,
            CURRENT_ACTOR_MOVEMENT_TURN_DELAY_MINIMUM
        );
        assert_eq!(
            resolve_actor_movement_turn_delay_cost(4, -1, true).resolved_turn_delay_cost,
            CURRENT_ACTOR_MOVEMENT_TURN_DELAY_MINIMUM
        );
        assert_eq!(
            resolve_actor_movement_turn_delay_cost(4, 2, true).resolved_turn_delay_cost,
            CURRENT_ACTOR_MOVEMENT_TURN_DELAY_MINIMUM
        );
        assert_eq!(
            resolve_actor_movement_turn_delay_cost(4, 3, true).resolved_turn_delay_cost,
            3
        );
    }

    const fn actor_natural_recovery_state() -> ActorNaturalRecoveryState {
        ActorNaturalRecoveryState {
            hit_point_recovery_rate: 12,
            max_hit_points: 100,
            current_hit_points: 50,
            max_magic_energy: 40,
            current_magic_energy: 10,
            magic_energy_recovery_rate: 6,
        }
    }

    #[test]
    fn actor_turn_upkeep_disabled_actor_returns_success_without_side_effects() {
        let mut turn_delay = ActorTurnDelay::new(77);
        let mut recovery_state = actor_natural_recovery_state();
        let mut roll_calls = 0;
        let mut cost_calls = 0;

        let outcome = finish_actor_turn_upkeep(
            &mut turn_delay,
            ACTOR_TURN_UPKEEP_DISABLED_FLAG_2D,
            true,
            &mut recovery_state,
            Some(4),
            || {
                roll_calls += 1;
                1
            },
            || {
                cost_calls += 1;
                9
            },
        );

        assert_eq!(
            outcome,
            ActorTurnUpkeepOutcome {
                skipped_disabled_actor: true,
                current_actor_recovery_roll_1_to_20: None,
                natural_recovery: None,
                removed_effect: None,
                applied_turn_delay: None,
                accumulated_turn_delay: 77,
                refresh_current_actor_display: false,
                dos_return: DIRECT_ACTOR_MOVEMENT_SUCCESS_DOS_RETURN,
            }
        );
        assert_eq!(turn_delay.accumulated_delay, 77);
        assert_eq!(recovery_state, actor_natural_recovery_state());
        assert_eq!(roll_calls, 0);
        assert_eq!(cost_calls, 0);
    }

    #[test]
    fn actor_turn_upkeep_current_actor_recovers_vitals_and_refreshes_display() {
        let mut turn_delay = ActorTurnDelay::new(20);
        let mut recovery_state = actor_natural_recovery_state();

        let outcome = finish_actor_turn_upkeep(
            &mut turn_delay,
            0,
            true,
            &mut recovery_state,
            None,
            || ACTOR_TURN_UPKEEP_RECOVERY_MAX_EXCLUSIVE - 1,
            || 8,
        );

        assert_eq!(
            outcome.natural_recovery,
            Some(ActorTurnUpkeepNaturalRecovery {
                hit_point_recovery_amount: 3,
                magic_energy_recovery_amount: 2,
                refresh_hit_point_display: true,
                refresh_magic_energy_display: true,
            })
        );
        assert_eq!(
            recovery_state,
            ActorNaturalRecoveryState {
                current_hit_points: 53,
                current_magic_energy: 12,
                ..actor_natural_recovery_state()
            }
        );
        assert_eq!(
            outcome.current_actor_recovery_roll_1_to_20,
            Some(ACTOR_TURN_UPKEEP_RECOVERY_MAX_EXCLUSIVE - 1)
        );
        assert_eq!(outcome.applied_turn_delay, Some(8));
        assert_eq!(outcome.accumulated_turn_delay, 28);
        assert!(outcome.refresh_current_actor_display);
    }

    #[test]
    fn actor_turn_upkeep_high_recovery_roll_skips_natural_recovery() {
        let mut turn_delay = ActorTurnDelay::new(20);
        let mut recovery_state = actor_natural_recovery_state();

        let outcome = finish_actor_turn_upkeep(
            &mut turn_delay,
            0,
            true,
            &mut recovery_state,
            None,
            || ACTOR_TURN_UPKEEP_RECOVERY_MAX_EXCLUSIVE,
            || 8,
        );

        assert_eq!(
            outcome.current_actor_recovery_roll_1_to_20,
            Some(ACTOR_TURN_UPKEEP_RECOVERY_MAX_EXCLUSIVE)
        );
        assert_eq!(outcome.natural_recovery, None);
        assert_eq!(recovery_state, actor_natural_recovery_state());
        assert_eq!(outcome.applied_turn_delay, Some(8));
        assert!(outcome.refresh_current_actor_display);
    }

    #[test]
    fn actor_turn_upkeep_removes_tiredness_effect_and_reports_less_tired_message() {
        let mut turn_delay = ActorTurnDelay::new(0xfffe);
        let mut recovery_state = actor_natural_recovery_state();

        let outcome = finish_actor_turn_upkeep(
            &mut turn_delay,
            0,
            true,
            &mut recovery_state,
            Some(91),
            || ACTOR_TURN_UPKEEP_RECOVERY_ROLL_LIMIT,
            || 5,
        );

        assert_eq!(
            outcome.removed_effect,
            Some(ActorTurnUpkeepEffectRemoval {
                effect_record: 91,
                effect_code: ACTOR_TURN_UPKEEP_TIREDNESS_EFFECT_CODE,
                show_less_tired_message: true,
                refresh_hit_point_display_after_notice: true,
            })
        );
        assert_eq!(outcome.accumulated_turn_delay, 3);
        assert_eq!(turn_delay.accumulated_delay, 3);
        assert!(outcome.refresh_current_actor_display);
    }

    #[test]
    fn actor_turn_upkeep_non_current_actor_skips_recovery_roll_but_charges_turn() {
        let mut turn_delay = ActorTurnDelay::new(12);
        let mut recovery_state = actor_natural_recovery_state();
        let mut roll_calls = 0;

        let outcome = finish_actor_turn_upkeep(
            &mut turn_delay,
            0,
            false,
            &mut recovery_state,
            Some(91),
            || {
                roll_calls += 1;
                1
            },
            || 4,
        );

        assert_eq!(roll_calls, 0);
        assert_eq!(recovery_state, actor_natural_recovery_state());
        assert_eq!(
            outcome.removed_effect,
            Some(ActorTurnUpkeepEffectRemoval {
                effect_record: 91,
                effect_code: ACTOR_TURN_UPKEEP_TIREDNESS_EFFECT_CODE,
                show_less_tired_message: false,
                refresh_hit_point_display_after_notice: false,
            })
        );
        assert_eq!(outcome.current_actor_recovery_roll_1_to_20, None);
        assert_eq!(outcome.natural_recovery, None);
        assert_eq!(outcome.applied_turn_delay, Some(4));
        assert_eq!(outcome.accumulated_turn_delay, 16);
        assert!(!outcome.refresh_current_actor_display);
    }

    #[test]
    fn actor_turn_upkeep_recovery_preserves_original_wrapping_and_signed_hp_clamp() {
        let mut turn_delay = ActorTurnDelay::new(0);
        let mut recovery_state = ActorNaturalRecoveryState {
            hit_point_recovery_rate: 20,
            max_hit_points: 0xfff0,
            current_hit_points: 0xfffe,
            max_magic_energy: 100,
            current_magic_energy: 250,
            magic_energy_recovery_rate: 60,
        };

        let outcome = finish_actor_turn_upkeep(
            &mut turn_delay,
            0,
            true,
            &mut recovery_state,
            None,
            || 1,
            || 0,
        );

        assert_eq!(
            outcome.natural_recovery,
            Some(ActorTurnUpkeepNaturalRecovery {
                hit_point_recovery_amount: 4,
                magic_energy_recovery_amount: 11,
                refresh_hit_point_display: true,
                refresh_magic_energy_display: true,
            })
        );
        assert_eq!(recovery_state.current_hit_points, 0xfff0);
        assert_eq!(recovery_state.current_magic_energy, 5);
    }

    #[test]
    fn directional_actor_movement_stops_after_first_successful_direction() {
        let mut attempted_by_helper = Vec::new();
        let outcome = plan_directional_actor_movement(Direction::Up, |direction| {
            attempted_by_helper.push(direction);
            direction == Direction::Right
        });

        assert_eq!(
            outcome,
            DirectionalActorMovementOutcome {
                requested_direction: Direction::Up,
                attempted_directions: vec![
                    Direction::Up,
                    Direction::UpRight,
                    Direction::UpLeft,
                    Direction::Right,
                ],
                successful_direction: Some(Direction::Right),
                random_step_fallback: false,
                dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
            }
        );
        assert_eq!(attempted_by_helper, outcome.attempted_directions);
    }

    #[test]
    fn directional_actor_movement_falls_back_to_random_step_after_all_attempts_fail() {
        let outcome = plan_directional_actor_movement(Direction::Right, |_| false);

        assert_eq!(
            outcome,
            DirectionalActorMovementOutcome {
                requested_direction: Direction::Right,
                attempted_directions: vec![
                    Direction::Right,
                    Direction::DownRight,
                    Direction::UpRight,
                    Direction::Down,
                    Direction::Up,
                    Direction::DownLeft,
                    Direction::UpLeft,
                ],
                successful_direction: None,
                random_step_fallback: true,
                dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
            }
        );
    }

    #[test]
    fn directional_actor_step_reports_destinations_until_first_success() {
        let origin = ActorMapPosition::new(10, 20);
        let outcome = plan_directional_actor_step(origin, Direction::Up, |attempt| {
            attempt.destination == ActorMapPosition::new(11, 20)
        });

        assert_eq!(
            outcome,
            DirectionalActorStepOutcome {
                origin,
                requested_direction: Direction::Up,
                attempted_steps: vec![
                    DirectionalActorStepAttempt {
                        direction: Direction::Up,
                        destination: ActorMapPosition::new(10, 19),
                    },
                    DirectionalActorStepAttempt {
                        direction: Direction::UpRight,
                        destination: ActorMapPosition::new(11, 19),
                    },
                    DirectionalActorStepAttempt {
                        direction: Direction::UpLeft,
                        destination: ActorMapPosition::new(9, 19),
                    },
                    DirectionalActorStepAttempt {
                        direction: Direction::Right,
                        destination: ActorMapPosition::new(11, 20),
                    },
                ],
                successful_step: Some(DirectionalActorStepAttempt {
                    direction: Direction::Right,
                    destination: ActorMapPosition::new(11, 20),
                }),
                random_step_fallback: false,
                dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
            }
        );
    }

    #[test]
    fn directional_actor_step_falls_back_after_all_destinations_fail() {
        let origin = ActorMapPosition::new(10, 20);
        let outcome = plan_directional_actor_step(origin, Direction::Right, |_| false);

        assert_eq!(
            outcome.attempted_steps,
            vec![
                DirectionalActorStepAttempt {
                    direction: Direction::Right,
                    destination: ActorMapPosition::new(11, 20),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::DownRight,
                    destination: ActorMapPosition::new(11, 21),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::UpRight,
                    destination: ActorMapPosition::new(11, 19),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::Down,
                    destination: ActorMapPosition::new(10, 21),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::Up,
                    destination: ActorMapPosition::new(10, 19),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::DownLeft,
                    destination: ActorMapPosition::new(9, 21),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::UpLeft,
                    destination: ActorMapPosition::new(9, 19),
                },
            ]
        );
        assert_eq!(outcome.successful_step, None);
        assert!(outcome.random_step_fallback);
        assert_eq!(outcome.dos_return, DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN);
    }

    #[test]
    fn plan_player_tile_object_look_matches_0d1c6_branches() {
        assert_eq!(
            plan_player_tile_object_look(&[], true, 0, true, false, false).decision,
            PlayerTileObjectLookDecision::Silent
        );
        assert_eq!(
            plan_player_tile_object_look(&[3], false, 0, true, false, false),
            PlayerTileObjectLookPlan {
                decision: PlayerTileObjectLookDecision::Stumble,
                message: Some(PlayerTileObjectLookMessage::StumbleOverSomething),
                followup_message: None,
                named_object: None,
                invoke_throne_effect: false,
            }
        );
        assert_eq!(
            plan_player_tile_object_look(&[1, 2], true, 0, true, false, false).message,
            Some(PlayerTileObjectLookMessage::SeePileOfStuff)
        );
        assert_eq!(
            plan_player_tile_object_look(
                &[7],
                true,
                PLAYER_TILE_LOOK_FLYING_FLAG,
                true,
                false,
                false
            ),
            PlayerTileObjectLookPlan {
                decision: PlayerTileObjectLookDecision::DescribeSingle {
                    hover: true,
                    throne_prompt: false,
                },
                message: Some(PlayerTileObjectLookMessage::HoverOverItem),
                followup_message: None,
                named_object: Some(7),
                invoke_throne_effect: false,
            }
        );
        assert_eq!(
            plan_player_tile_object_look(
                &[7],
                true,
                PLAYER_TILE_LOOK_AIRBORNE_FLAG,
                false,
                false,
                false
            )
            .decision,
            PlayerTileObjectLookDecision::Silent
        );
        assert_eq!(
            plan_player_tile_object_look(&[4], true, 0, true, false, false),
            PlayerTileObjectLookPlan {
                decision: PlayerTileObjectLookDecision::DescribeSingle {
                    hover: false,
                    throne_prompt: false,
                },
                message: Some(PlayerTileObjectLookMessage::StandOnItem),
                followup_message: None,
                named_object: Some(4),
                invoke_throne_effect: false,
            }
        );
        assert_eq!(
            plan_player_tile_object_look(&[4], true, 0, true, true, true),
            PlayerTileObjectLookPlan {
                decision: PlayerTileObjectLookDecision::DescribeSingle {
                    hover: false,
                    throne_prompt: true,
                },
                message: Some(PlayerTileObjectLookMessage::StandOnItem),
                followup_message: Some(PlayerTileObjectLookMessage::SitOnThronePrompt),
                named_object: Some(4),
                invoke_throne_effect: true,
            }
        );
    }

    #[test]
    fn count_player_tile_look_objects_skips_effect_kind_0x55() {
        use crate::game::linked_record::LinkedRecord;

        let effects = [
            LinkedRecord {
                next: Some(1),
                word_08: PLAYER_TILE_LOOK_SKIP_EFFECT_KIND,
                ..LinkedRecord::default()
            },
            LinkedRecord {
                previous: Some(0),
                word_08: 0x10,
                ..LinkedRecord::default()
            },
        ];
        // Object 0 has skip effect → not counted; object 1 has no 0x55 → counted.
        let counted =
            count_player_tile_look_objects(&[Some(0), Some(1)], &[Some(0), Some(1)], &effects);
        assert_eq!(counted, vec![1]);
    }
}
