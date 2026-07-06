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
}
