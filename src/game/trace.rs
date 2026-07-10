use crate::game::direction::Direction;
use crate::game::map::{
    clear_map_tile_object_chain, map_tile_object_chain_head, AuxCell, TileCell,
    TileWord0ServiceUpdate, AUX_FLAG_01, PLAYABLE_X_MAX, PLAYABLE_X_MIN, PLAYABLE_Y_MAX,
    PLAYABLE_Y_MIN,
};
use crate::game::sound::TRAP_DOOR_NEAR_MISS_SOUND_SELECTOR;
use crate::game::spawn::{
    prepend_spawn_child, spawn_adventure_object, AdventureObjectSpawnOutcome,
    AdventureObjectSpawnRequest, AdventureObjectSpawnTables, SpawnCategoryRecord, SpawnChildRecord,
    SpawnEffectSpec, SpawnedRecord,
};

pub const MAX_TRACE_DELTA: i16 = 0x0c;
pub const INTERMEDIATE_TRACE_X_MIN: i16 = 1;
pub const INTERMEDIATE_TRACE_X_MAX: i16 = 0x63;
pub const INTERMEDIATE_TRACE_Y_MIN: i16 = 1;
pub const INTERMEDIATE_TRACE_Y_MAX: i16 = 0x31;
pub const TILE_WORD6_BLOCKED_3: u16 = 3;
pub const TILE_WORD6_BLOCKED_8: u16 = 8;
pub const RANDOM_POSITION_TILE_WORD6: u16 = 2;
pub const RANDOM_MUTATION_REPLACED_WORD6: u16 = 6;
pub const RANDOM_MUTATION_DEEP_DEPTH_THRESHOLD: i16 = 0x28;
pub const RANDOM_MUTATION_DEEP_ROLL_ACCEPT_MIN: u16 = 0x10;
pub const RANDOM_MUTATION_LOW_DEPTH_THRESHOLD: i16 = 0x06;
pub const RANDOM_MUTATION_LOW_DEPTH_ALT_ROLL_MIN: u16 = 0x0f;
pub const RANDOM_MUTATION_SPAWN_BYTE_12: i16 = 4;
pub const RANDOM_MUTATION_SPAWN_BYTE_13: i16 = 9;
pub const RANDOM_MUTATION_SPAWN_WILDCARD: i16 = -1;
pub const ENCOUNTER_POSITION_SEARCH_INITIAL_RADIUS: i16 = 2;
pub const ENCOUNTER_POSITION_SEARCH_RADIUS_STEP: i16 = 2;
pub const ENCOUNTER_POSITION_SEARCH_RADIUS_LIMIT_EXCLUSIVE: i16 = 0x41;
pub const ENCOUNTER_POSITION_SEARCH_RANDOM_RETRIES_PER_RADIUS: usize = 0x20;
pub const ENCOUNTER_OCCUPANT_POSITION_SEARCH_INITIAL_RADIUS: i16 = 2;
pub const ENCOUNTER_OCCUPANT_POSITION_SEARCH_RADIUS_STEP: i16 = 2;
pub const ENCOUNTER_OCCUPANT_POSITION_SEARCH_RADIUS_LIMIT: i16 = 0x10;
pub const ENCOUNTER_OCCUPANT_POSITION_SEARCH_OCCUPANCY_RETRIES_PER_RADIUS: usize = 0x10;
pub const TRACE_BLOCKER_MARKER_ID: u16 = 0x045c;
pub const TILE_WORD4_TABLE_LEN: usize = 0x03e8;
pub const TILE_WORD0_TABLE_LEN: usize = 0x012c;
pub const TILE_WORD2_TABLE_LEN: usize = 0x0041;
pub const TILE_WORD4_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE: usize = 0x03e6;
pub const TILE_WORD0_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE: usize = 0x012b;
pub const TILE_WORD2_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE: usize = 0x0041;
pub const RECORD_FLAG_BYPASS_PASSABILITY: u8 = 0x08;
pub const RECORD_FLAG_RANDOM_DISPLAY_GLYPH: u8 = 0x10;
pub const RECORD_FLAG_RESTRICTED_DESTINATION: u8 = 0x20;
pub const RECORD_FLAG_CAN_ENTER_RESTRICTED_DESTINATION: u8 = 0x40;
pub const RECORD_FLAG_DISABLED: u8 = 0x80;
pub const RECORD_FLAG_SKIP_EMPTY_PLACEMENT_NOTIFICATIONS_10: u8 = 0x10;
pub const RECORD_FLAG_SKIP_EMPTY_PLACEMENT_NOTIFICATIONS_20: u8 = 0x20;
pub const RECORD_FLAG_CONTINUES_FEATURE_CHAIN_SLICE: u8 = 0x01;
pub const RECORD_FLAG_SKIP_POSITIONED_WORD4_DETACH_0C: u8 = 0x80;
pub const MAP_TILE_WORD0_OBJECT_CHAIN_RENDER_CODE: u16 = 0x03f0;
pub const MAP_TILE_WORD2_EMPTY_OBJECT_RENDER_CODE: u16 = 0x03f0;
pub const EMPTY_RECORD_REMOVAL_RENDER_CODE: u16 = 0x03ee;
pub const EMPTY_PLACEMENT_NOTIFY_CURRENT_CODE: u16 = 0x045e;
pub const EMPTY_PLACEMENT_NOTIFY_PLACED_CODE: u16 = 0x03f1;
pub const EMPTY_PLACEMENT_RANDOM_GLYPH_BASE: u8 = 0x40;
pub const TRACE_BLOCKER_EXCEPTION_MARKER_ID: u16 = 0x0055;
pub const LINE_OF_SIGHT_SCORE_MAX: i16 = 0x64;
pub const MAP_TILE_LINE_OF_SIGHT_BONUS_FEATURE_ID: u16 = 0x0025;
pub const SOURCE_LINE_OF_SIGHT_EFFECT_CODE: u16 = 0x0410;
pub const ADVENTURE_EFFECT_SCORE_FLOOR_DEFAULT: i16 = 3;
pub const ADVENTURE_EFFECT_RELATED_SLOT_COUNT: usize = 0x10;
pub const ADVENTURE_EFFECT_SKIP_FIRST_TWO_RELATED_SLOTS_CODE: u16 = 0x040a;
pub const ADVENTURE_EFFECT_DUPLICATE_FIRST_RELATED_SLOT_CODE_A: u16 = 0x0408;
pub const ADVENTURE_EFFECT_DUPLICATE_FIRST_RELATED_SLOT_CODE_B: u16 = 0x0409;
pub const ADVENTURE_EFFECT_NO_SCORE_FLOOR_CODE: u16 = 0x0418;
pub const ADVENTURE_EFFECT_CALLBACK_REMOVE_FEAR_SELECTOR: u16 = 28;
pub const ADVENTURE_EFFECT_CALLBACK_ATTACH_STATUS_CHILD_SELECTOR: u16 = 32;
pub const ADVENTURE_EFFECT_CALLBACK_CHARMED_RANDOM_STEP_SELECTOR: u16 = 37;
pub const ADVENTURE_EFFECT_CALLBACK_TRAP_DOOR_NEAR_MISS_SELECTOR: u16 = 55;
pub const ADVENTURE_EFFECT_CALLBACK_RANDOM_MOVE_SELECTOR: u16 = 61;
pub const ADVENTURE_EFFECT_CALLBACK_REGENERATE_HIT_POINTS_SELECTOR: u16 = 66;
pub const ADVENTURE_EFFECT_CALLBACK_CLEAR_BLINDNESS_SELECTOR: u16 = 78;
pub const ADVENTURE_EFFECT_CALLBACK_CONFUSED_RANDOM_STEP_SELECTOR: u16 = 80;
pub const ADVENTURE_EFFECT_CALLBACK_DISPEL_SPIRIT_CLOUD_SELECTOR: u16 = 81;
pub const ADVENTURE_EFFECT_CALLBACK_FEAR_TURN_AWAY_SELECTOR: u16 = 93;
pub const ADVENTURE_EFFECT_CALLBACK_RESTORE_MAGIC_ENERGY_SELECTOR: u16 = 97;
pub const ADVENTURE_EFFECT_CALLBACK_FADE_MAGIC_AURA_SELECTOR: u16 = 102;
pub const ADVENTURE_EFFECT_CALLBACK_RUNNING_AWAY_STATUS_SELECTOR: u16 = 140;
pub const ADVENTURE_EFFECT_CALLBACK_DECAY_TIMED_STATUS_SELECTOR: u16 = 143;
pub const ADVENTURE_EFFECT_CALLBACK_PROTECT_FROM_EVIL_SELECTOR: u16 = 144;
pub const ADVENTURE_EFFECT_CALLBACK_PROTECT_FROM_GOOD_SELECTOR: u16 = 145;
pub const ADVENTURE_EFFECT_CALLBACK_EXTINGUISH_LIGHT_DARKNESS_SELECTOR: u16 = 146;
pub const ADVENTURE_EFFECT_CALLBACK_FREE_TAMED_MONSTER_SELECTOR: u16 = 147;
pub const ADVENTURE_EFFECT_CALLBACK_TAMED_MONSTER_FOLLOW_SELECTOR: u16 = 148;
pub const ADVENTURE_STATUS_CHILD_KIND: u16 = 0x003c;
pub const ADVENTURE_STATUS_CHILD_CALLBACK_SELECTOR: u16 = 0x0080;
pub const ADVENTURE_STATUS_CHILD_EFFECT_CODE: u16 = 0x03ff;
pub const CHARMED_RANDOM_STEP_ROLL_LIMIT: u16 = 0x14;
pub const CHARMED_RANDOM_STEP_TRIGGER_ROLL: u16 = 0x01;
pub const CHARMED_RANDOM_STEP_TRIGGER_MAX_EXCLUSIVE: u16 = 0x02;
pub const CHARMED_CONTROL_FLAGS_MODE_STILL_CHARMED: u16 = 0x0001;
pub const CONFUSED_RANDOM_STEP_ROLL_LIMIT: u16 = 0x14;
pub const CONFUSED_RANDOM_STEP_TRIGGER_MAX_EXCLUSIVE: u16 = 0x02;
pub const HIT_POINT_REGENERATION_DIVISOR: i16 = 0x0a;
pub const HIT_POINT_REGENERATION_MESSAGE_ROLL_LIMIT: u16 = 0x0a;
pub const HIT_POINT_REGENERATION_MESSAGE_ACCEPT_MAX_EXCLUSIVE: u16 = 0x06;
pub const RANDOM_MOVE_ACTIVATION_ROLL_LIMIT: u16 = 0x0a;
pub const RANDOM_MOVE_ACTIVATION_MINIMUM: u16 = 0x06;
pub const RANDOM_MOVE_DIRECTION_ROLL_LIMIT: u16 = 0x09;
pub const RANDOM_MOVE_CENTER_KEYPAD_ROLL: u16 = 0x05;
pub const SPIRIT_CLOUD_EFFECT_LOOKUP_CODE: u16 = 0x008b;
pub const FEAR_STATUS_EFFECT_WORD_08: u16 = 0x0038;
pub const FEAR_TURN_AWAY_RESIST_KIND_3: u8 = 3;
pub const FEAR_TURN_AWAY_RESIST_KIND_5: u8 = 5;
pub const FEAR_TURN_AWAY_RESIST_KIND_6: u8 = 6;
pub const FEAR_TURN_AWAY_RESIST_KIND_9: u8 = 9;
pub const RUNNING_AWAY_FEAR_CONTROL_MODE: u16 = 0x0001;
pub const RUNNING_AWAY_FEAR_CHILD_WORD_08: u16 = 0x00a9;
pub const RUNNING_AWAY_FEAR_CHILD_CALLBACK_SELECTOR: u16 = 0x008c;
pub const RUNNING_AWAY_FEAR_CHILD_EFFECT_CODE: u16 = 0x0414;
pub const RUNNING_AWAY_STATUS_RECOVERY_ROLL_LIMIT: u16 = 0x0a;
pub const RUNNING_AWAY_STATUS_RECOVERY_MAX_EXCLUSIVE: u16 = 0x04;
pub const RUNNING_AWAY_STATUS_TRAIL_RENDER_MODE: u16 = 0x0004;
pub const PROTECT_FROM_EVIL_MIN_DEITY_INDEX_BYTE_2F: u8 = 0x06;
pub const PROTECT_FROM_GOOD_MAX_DEITY_INDEX_BYTE_2F: u8 = 0x03;
pub const LIGHT_SOURCE_EFFECT_WORD_08: u16 = 0x8010;
pub const DARKNESS_SOURCE_EFFECT_WORD_08: u16 = 0x8011;
pub const LIGHT_DARKNESS_SOURCE_ACTOR_STATUS_WORD_10_SENTINEL: u16 = 0x0080;
pub const LIGHT_DARKNESS_TRIGGERING_EFFECT_STATE_WORD_0C_SENTINEL: u16 = 0x0080;
pub const FREE_TAMED_MONSTER_CONTROL_FLAGS_MODE: u16 = 0x0001;
pub const FREE_TAMED_MONSTER_TRIGGERING_EFFECT_STATE_WORD_0C_SENTINEL: u16 = 0x0080;
pub const TAMED_MONSTER_FOLLOW_CHILD_EFFECT_WORD_08: u16 = 0x0058;
pub const TAMED_MONSTER_STANDOFF_CHILD_EFFECT_WORD_08: u16 = 0x0059;
pub const TAMED_MONSTER_TARGETING_CHILD_EFFECT_WORD_08: u16 = 0x0081;
pub const TAMED_MONSTER_SILENCE_CHILD_EFFECT_WORD_08: u16 = 0x0089;
pub const TAMED_MONSTER_FOLLOW_FLAG_2D: u8 = 0x01;
pub const TAMED_MONSTER_TOO_FAR_DISTANCE_SQUARED_LIMIT: i32 = 0x00e1;
pub const TAMED_MONSTER_NEEDS_TARGET_MAGIC_RECOVERY_MIN: u8 = 0x0a;
pub const MAGIC_ENERGY_RESTORE_DIVISOR: i16 = 0x1e;
pub const MAGIC_AURA_EFFECT_WORD_08_FLAG: u16 = 0x8000;
pub const TIMED_STATUS_DECAY_DIVISOR: i16 = 0x0a;
pub const STATUS_APPLIER_DESCRIPTOR_INDEX_MASK: u16 = 0x7fff;
pub const STATUS_APPLIER_FLAG_NO_DUPLICATE_CHILD: u16 = 0x1000;
pub const STATUS_APPLIER_FLAG_SUPPRESS_CHILD_PARAMETER: u16 = 0x0100;
pub const STATUS_APPLIER_FLAG_EXTEND_EXISTING_CHILD: u16 = 0x0002;
pub const STATUS_APPLIER_FLAG_SKIP_TIMER_SCHEDULING: u16 = 0x0008;
pub const STATUS_APPLIER_FLAG_DURATION_DIVIDE_BY_TEN_PLUS_ONE: u16 = 0x0040;
pub const STATUS_APPLIER_FLAG_DURATION_TIMES_FOUR: u16 = 0x0020;
pub const STATUS_APPLIER_FLAG_NEGATE_DURATION: u16 = 0x0080;
pub const STATUS_APPLIER_FLAG_SET_ACTOR_STATE_FLAGS: u16 = 0x4000;
pub const STATUS_APPLIER_FLAG_SET_ACTOR_STATUS_FLAGS: u16 = 0x8000;
pub const STATUS_APPLIER_NORMAL_REMOVAL_EVENT_KIND: u16 = 0x008e;
pub const STATUS_APPLIER_EXTEND_REMOVAL_EVENT_KIND: u16 = 0x00ae;
pub const STATUS_APPLIER_TRIGGER_FLAG_SKIP_TIMER_SCHEDULING: u16 = 0x0008;
pub const STATUS_EXTENSION_MESSAGE_CHILD_KIND: u16 = 0x0049;
/// Scheduled status events store the callback selector in event word `+0x0c`;
/// the pump `041d:2e6e` dispatches it through `4ca5:0x16d1` (flat `0x4E121`).
/// Selector `0x8e` (142) is `remove_status_child` (`041d:2a22`, flat `0x6BF2`),
/// the normal one-shot removal; selector `0xae` (174) is the extension handler
/// `2f51:0bf1` (flat `0x30101`), which tail-calls `remove_status_child`.
pub const STATUS_REMOVAL_NORMAL_EVENT_SELECTOR: u16 = 0x008e;
pub const STATUS_EXTENSION_EVENT_SELECTOR: u16 = 0x00ae;
/// Status child word `+0x0c` sentinel (`== 0x80`) skips the removal entirely.
pub const STATUS_CHILD_SENTINEL_WORD_0C: u16 = 0x0080;
/// Status child word `+0x0c` bit `0x1` links a continuation record in the chain
/// walked by `remove_status_child` (`6dd4`: `child = [child]` while set).
pub const STATUS_CHILD_CONTINUATION_FLAG_0C: u16 = 0x0001;
/// Descriptor word `+0x09` bit `0x200`: on removal, mark every live actor tile
/// dirty (`6d58` walks the actor list at `[0x13f]`).
pub const STATUS_REMOVAL_FLAG_REDRAW_ACTORS: u16 = 0x0200;
/// Descriptor word `+0x09` bit `0x400`: on removal for the current actor, mark
/// the entire 100x50 tile map dirty for redraw (`6dd0` near-calls `0x6BB4` =
/// `041d:29e4`, which loops `si < 0x64`, `di < 0x32` ORing tile byte `+1 |= 1`).
pub const STATUS_REMOVAL_FLAG_REDRAW_WHOLE_MAP: u16 = 0x0400;
pub const ACTOR_BODY_FIFTH_BAND_COUNT: i16 = 5;
pub const ACTOR_TACTICAL_CHILD_EFFECT_FLAG: u16 = 0x8000;
pub const ACTOR_TACTICAL_EFFECT_CANDIDATE_LIMIT: usize = 0x14;
pub const ACTOR_TACTICAL_STATUS_CLEANUP_EFFECT_KINDS: [u16; 0x0b] = [
    0x8090, 0x001a, 0x808c, 0x8077, 0x8061, 0x8062, 0x8059, 0x8005, 0x809c, 0x043d, 0x8028,
];
pub const ADVENTURE_RECORD_FLAG_BLINDNESS: u8 = 0x80;
pub const INTERACTION_CUSTOM_DESCRIPTION_EFFECT_CODE: u16 = 0x0095;
pub const INTERACTION_ILLUSION_DISGUISE_EFFECT_CODE: u16 = 0x043d;
pub const INTERACTION_ILLUSION_REVEALING_SIGHT_EFFECT_CODE: u16 = 0x0039;
pub const INTERACTION_ILLUSION_DISGUISED_NAME: &str = "townsperson";
pub const INTERACTION_ILLUSION_REVEAL_MESSAGE: &str = "you see through the illusion!";
pub const INTERACTION_CORPSE_DESCRIPTION_SUFFIX: &str = " corpse";
pub const INTERACTION_ALIGNMENT_NAME_ROLL_LIMIT: u16 = 9;
pub const INTERACTION_ALIGNMENT_NAMES: [&str; 9] = [
    "lawful good",
    "neutral good",
    "chaotic good",
    "lawful neutral",
    "neutral neutral",
    "chaotic neutral",
    "lawful evil",
    "neutral evil",
    "chaotic evil",
];
// The original scans these actor-kind values before applying display glyph overrides.
pub const INTERACTION_DISPLAY_GLYPH_KIND_TABLE: [u8; 4] = [0, 7, 8, 16];
pub const INTERACTION_DISPLAY_GLYPH_SUBTYPE_GATE: u8 = 7;
pub const INTERACTION_DISPLAY_GLYPH_SUBTYPE_MATCH: u8 = 0x49;
pub const INTERACTION_DISPLAY_GLYPH_SUBTYPE_DEFAULT: u8 = 0x46;
pub const INTERACTION_DISPLAY_GLYPH_FIXED_OVERRIDES: [(u8, u8); 3] =
    [(7, 0xa8), (8, 0xeb), (16, 0x0f)];

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TracePoint {
    pub x: i16,
    pub y: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct TraceRecord {
    pub flags_2d: u8,
    pub flags_30: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorTraceRecord {
    pub position: TracePoint,
    pub flags_2d: u8,
    pub flags_30: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct TraceListRecord {
    pub next: Option<usize>,
    pub word_08: u16,
    pub child_head_14: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct MapTileWord4FeatureRecord {
    pub next: Option<usize>,
    pub feature_id_word_08: u16,
    pub line_of_sight_score_bonus_word_12: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct ObjectKindRecord {
    pub next: Option<usize>,
    pub byte_12: u8,
    pub byte_13: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct PositionTargetRecord {
    pub next: Option<usize>,
    pub previous: Option<usize>,
    pub flags_0c: u8,
    pub byte_0d_x: u8,
    pub byte_0e_y: u8,
    pub byte_2b_x: u8,
    pub byte_2c_y: u8,
    pub byte_2e_glyph: u8,
    pub flags_2d: u8,
    pub flags_30: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PlacementHelper {
    AssignRecordToTileObjectChain,
    AssignEmptyPositionRecord,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PlacementSideEffect {
    pub helper: PlacementHelper,
    pub position: TracePoint,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncounterPositionSearchMessage {
    NoDungeonPositionAvailable,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct EncounterPositionSearchOutcome {
    pub accepted_position: Option<TracePoint>,
    pub checked_positions: Vec<TracePoint>,
    pub cleared_position: Option<TracePoint>,
    pub message: Option<EncounterPositionSearchMessage>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterOccupantPosition {
    pub position: TracePoint,
    pub record_index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterOccupantPositionCheck {
    pub position: TracePoint,
    pub record_index: Option<usize>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct EncounterOccupantPositionSearchOutcome {
    pub occupant: Option<EncounterOccupantPosition>,
    pub bounds_checked_positions: Vec<TracePoint>,
    pub occupancy_checks: Vec<EncounterOccupantPositionCheck>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PlacementDecision {
    Noop,
    SearchRandom,
    Place(PlacementSideEffect),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PlacementTableResult {
    NoTarget,
    SlotFull,
    PlacedInNewSlot { slot: usize },
    InsertedIntoExistingSlot { slot: usize },
    PositionOnlyOnOccupiedTile { slot: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LineOfSightMapPathMode {
    Diagonal,
    Vertical,
    Horizontal,
    YMajor,
    XMajor,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct LineOfSightMapPath {
    pub mode: LineOfSightMapPathMode,
    pub points: Vec<TracePoint>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct EntityLineOfSightIntermediatePassabilityWalk {
    pub map_path: LineOfSightMapPath,
    pub passability_checked_tiles: Vec<TracePoint>,
    pub blocked_map_tile_before_destination: Option<TracePoint>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorLineOfSightBlockingFeature {
    Word4TraceBlockerMarker,
    Word0TraceBlockerMarkerWithoutException,
    TileWord6Blocked3,
    TileWord6Blocked8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorLineOfSightTileBlocker {
    pub position: TracePoint,
    pub feature: ActorLineOfSightBlockingFeature,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorLineOfSightMapTileState {
    pub tile: TileCell,
    pub word0_head: Option<usize>,
    pub word4_head: Option<usize>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ActorLineOfSightBlockingWalk {
    pub map_path: LineOfSightMapPath,
    pub checked_tiles: Vec<TracePoint>,
    pub blocked_before_destination: Option<ActorLineOfSightTileBlocker>,
    pub destination_blocker: Option<ActorLineOfSightTileBlocker>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LineOfSightDestinationScoreGate {
    Allowed,
    DestinationScoreTooLow {
        threshold: i16,
        destination_score: i16,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EntityLineOfSightDestinationGate {
    Allowed,
    MissingDestinationRecord,
    DestinationScoreTooLow {
        threshold: i16,
        destination_score: i16,
    },
    RestrictedDestination,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AdventureEffectCallbackRequest {
    pub adventure_effect_record_index: usize,
    pub effect_code_word_0e: u16,
    pub effect_callback_selector_word_0a: u16,
    pub current_adventure_effect_score: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AdventureStatusChildAttachmentOutcome {
    pub child_index: usize,
    pub child_effect: SpawnEffectSpec,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorStatusApplierDescriptor {
    /// Descriptor word `+0x09`.
    pub flags_word_09: u16,
    /// Descriptor word `+0x0b`.
    pub child_parameter_word_0b: u16,
    /// Descriptor word `+0x15`.
    pub child_kind_word_15: u16,
    /// Descriptor word `+0x17`.
    pub actor_flag_or_effect_code_word_17: u16,
    /// Descriptor word `+0x19`.
    pub timer_scale_word_19: u16,
    /// Descriptor word `+0x1f`.
    pub child_callback_selector_word_1f: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorStatusApplierSkipReason {
    SourceActorInactive,
    TriggeringEffectSentinel,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorStatusChildApplication {
    ExistingChildNoOp {
        child_kind_word_08: u16,
        existing_child_record_index: usize,
    },
    ExtendExistingChild {
        child_kind_word_08: u16,
        existing_child_record_index: usize,
        added_magnitude_word_12: u16,
    },
    CreateChild {
        child_effect: SpawnEffectSpec,
        owned_actor_state_mask_2d: u8,
        owned_actor_status_mask_30: u8,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorStatusRemovalSchedule {
    /// Event record word `+0x0c` installed by `041d:26de`.
    pub event_kind_word_0c: u16,
    /// Event record word `+0x08` stores current time plus this delay.
    pub delay_ticks_word_14: u16,
    /// Extension schedules carry the just-added magnitude in event word `+0x1a`.
    pub extension_decrement_word_1a: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorStatusApplierPlan {
    pub descriptor_index: u16,
    pub skip_reason: Option<ActorStatusApplierSkipReason>,
    pub transformed_magnitude_word_12: u16,
    pub child_application: Option<ActorStatusChildApplication>,
    pub removal_schedule: Option<ActorStatusRemovalSchedule>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ScheduledStatusExtensionNextChild {
    pub child_kind_word_08: u16,
    pub descriptor_index_word_12: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ScheduledStatusExtensionSkipReason {
    StatusChildSentinel,
    SourceActorInactive,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ScheduledStatusExtensionCall {
    RemoveStatusChild {
        source_actor_record_index: usize,
        status_child_record_index: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ScheduledStatusExtensionOutcome {
    pub skip_reason: Option<ScheduledStatusExtensionSkipReason>,
    pub remaining_magnitude_word_12: u16,
    pub current_actor_message_descriptor_index: Option<u16>,
    pub removal_call: Option<ScheduledStatusExtensionCall>,
    pub dos_return: i16,
}

/// One record in the chain walked by `remove_status_child` (`0x6BF2`). The
/// walk starts at the removed status child and follows the continuation link
/// (`+0x0c & 0x1`). Only records of kind `0x49` drive flag/message effects, and
/// only when the owning actor is the current actor.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StatusRemovalChainChild {
    /// Child word `+0x08` (record kind).
    pub kind_word_08: u16,
    /// Child word `+0x0c`; bit `0x1` links the next chain record.
    pub flags_word_0c: u16,
    /// Descriptor `4ca5[child+0x12 * 0x21]` reached only for `0x49` records.
    pub descriptor: Option<StatusRemovalDescriptor>,
}

/// Fields of the status descriptor consulted while reversing an applied status.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StatusRemovalDescriptor {
    /// Descriptor word `+0x09` (the same flag word the applier reads).
    pub flags_word_09: u16,
    /// Low byte of descriptor word `+0x17`: the actor flag mask that was set.
    pub actor_flag_mask_word_17: u8,
    /// Descriptor `+0x1b`/`+0x1d`: a non-null wear-off message string pointer.
    pub has_wear_off_message: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ScheduledStatusRemovalSkipReason {
    SourceActorInactive,
    StatusChildNull,
    StatusChildSentinel,
}

/// A single `0x49` chain record's reversal effects on the current actor.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StatusRemovalFlagClear {
    /// Bits cleared from actor state byte `+0x2d` (`desc +0x09 & 0x4000`).
    pub cleared_state_mask_2d: u8,
    /// Bits cleared from actor status byte `+0x30` (`desc +0x09 & 0x8000`).
    pub cleared_status_mask_30: u8,
    /// A wear-off message is printed (`desc +0x1b`/`+0x1d` non-null).
    pub wear_off_message: bool,
    /// Every live actor's tile is marked dirty (`desc +0x09 & 0x200`).
    pub redraw_all_actors: bool,
    /// The whole 100x50 map is marked dirty for redraw (`desc +0x09 & 0x400`,
    /// near call to `0x6BB4`).
    pub redraw_whole_map: bool,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ScheduledStatusRemovalOutcome {
    pub skip_reason: Option<ScheduledStatusRemovalSkipReason>,
    /// One entry per processed `0x49` chain record (current actor only).
    pub flag_clears: Vec<StatusRemovalFlagClear>,
    /// The removed child is unlinked from the effect list and freed (`6df3`).
    pub unlinked_and_freed: bool,
    /// The current actor's display is refreshed after removal (`3874:0x0a`).
    pub refreshed_current_actor: bool,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CharmedRandomStepMessage {
    YouAreStillCharmed,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CharmedRandomStepPlayerControlCall {
    ResetMonsterControlFlags {
        source_record_index: usize,
        control_mode: u16,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CharmedRandomStepDirectionCall {
    SetActorDirection {
        source_record_index: usize,
        direction: Direction,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CharmedRandomStepMovementCall {
    FinishActorTurnUpkeep { source_record_index: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CharmedRandomStepOutcome {
    pub activation_roll_1_to_20: u16,
    pub rejected_center_direction_rolls: usize,
    pub message: Option<CharmedRandomStepMessage>,
    pub player_control_call: Option<CharmedRandomStepPlayerControlCall>,
    pub movement_direction: Option<Direction>,
    pub direction_call: Option<CharmedRandomStepDirectionCall>,
    pub movement_call: Option<CharmedRandomStepMovementCall>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct ConfusedActorTargetLinks {
    /// DOS source actor target pair at record words `+0c/+0e`.
    pub pending_target_record_index: Option<usize>,
    /// DOS source actor target pair at record words `+10/+12`.
    pub active_target_record_index: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConfusedRandomStepMessage {
    WhaHuh,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConfusedRandomStepTargetRefresh {
    pub copied_target_record_index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConfusedRandomStepDirectionCall {
    SetActorDirection {
        source_record_index: usize,
        direction: Direction,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConfusedRandomStepMovementCall {
    FinishActorTurnUpkeep { source_record_index: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConfusedRandomStepOutcome {
    pub activation_roll_1_to_20: u16,
    pub target_refresh: Option<ConfusedRandomStepTargetRefresh>,
    pub rejected_center_direction_rolls: usize,
    pub message: Option<ConfusedRandomStepMessage>,
    pub movement_direction: Option<Direction>,
    pub direction_call: Option<ConfusedRandomStepDirectionCall>,
    pub movement_call: Option<ConfusedRandomStepMovementCall>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RegeneratingActorHitPoints {
    pub max_hit_points_word_0e: u16,
    pub current_hit_points_word_10: u16,
    pub regeneration_rate_byte_28: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorHitPointBandState {
    /// Original actor-body word `+0e`, interpreted with DOS signed arithmetic.
    pub max_hit_points: i16,
    /// Original actor-body word `+10`, interpreted with DOS signed comparisons.
    pub current_hit_points: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorMagicRecoveryComparison {
    /// Original actor-body byte `+09`, currently identified as magic-energy recovery rate.
    pub actor_magic_energy_recovery_rate: u8,
    /// Active target actor-body byte `+09`.
    pub active_target_magic_energy_recovery_rate: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct ActorTacticalChildEffectRecord {
    pub next: Option<usize>,
    pub flags_word_08: u16,
    pub tactical_mask_word_10: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorTacticalEffectCandidate {
    pub child_effect_record_index: usize,
    pub already_tried: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorTacticalStatusEffectRemoval {
    pub child_effect_kind: u16,
    pub child_effect_record_index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum HitPointRegenerationMessage {
    PlayerRegenerates,
    MonsterRegenerates,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum HitPointRegenerationCall {
    ResolveMonsterName { source_record_index: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct HitPointRegenerationOutcome {
    pub message_roll_1_to_10: Option<u16>,
    pub message: Option<HitPointRegenerationMessage>,
    pub monster_name_call: Option<HitPointRegenerationCall>,
    pub regeneration_amount: i16,
    pub unclamped_current_hit_points_word_10: u16,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RandomMoveEffectDosReturn {
    ImmediateZero,
    FromDirectionalMovement,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RandomMoveEffectOutcome {
    pub activation_roll_1_to_10: u16,
    pub rejected_center_direction_rolls: usize,
    pub movement_direction: Option<Direction>,
    pub dos_return: RandomMoveEffectDosReturn,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpiritCloudLookupRequest {
    pub code: u16,
    pub source_word_08: u16,
    pub source_word_0a: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SpiritCloudDispelMessage {
    DarkCloudDissipates,
    NoSpiritFound,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SpiritCloudDispelCall {
    ApplySpiritCloudRemoval {
        source_record_index: usize,
        spirit_cloud_record_index: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpiritCloudDispelOutcome {
    pub lookup_request: SpiritCloudLookupRequest,
    pub dispel_call: Option<SpiritCloudDispelCall>,
    pub message: SpiritCloudDispelMessage,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FearStatusReductionMessage {
    YouAreNotAfraid,
    YouAreLessAfraid,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FearStatusReductionCall {
    RemoveFearStatus {
        source_record_index: usize,
        fear_status_record_index: usize,
    },
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct FearStatusReductionOutcome {
    pub lookup_word_08: u16,
    pub removed_status_records: Vec<usize>,
    pub removal_calls: Vec<FearStatusReductionCall>,
    pub partially_reduced_status_record: Option<usize>,
    pub remaining_reduction_word_12: u16,
    pub message: FearStatusReductionMessage,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct FearTurnAwayAffectedActor {
    pub actor_kind_byte_27: u8,
    pub power_level_byte_28: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct InteractionDisplayGlyphPlan {
    pub checked_actor_kinds: [u8; 4],
    pub original_display_glyph: u8,
    pub override_display_glyph: Option<u8>,
    pub display_glyph_after: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct InteractionDescriptionActorState {
    pub actor_record_index: usize,
    pub position: TracePoint,
    pub actor_kind: u8,
    pub actor_subtype: u8,
    pub display_glyph: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct InteractionCustomDescriptionEffect {
    pub effect_record_index: usize,
    pub table_index_word_12: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct InteractionAlignmentNamePlan {
    pub checked_illusion_disguise_effect_code: u16,
    pub illusion_disguise_effect_present: bool,
    pub random_alignment_roll_1_to_9: Option<u16>,
    pub alignment_table_index: usize,
    pub alignment_name: Option<&'static str>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct InteractionCorpseDescriptionPlan {
    pub actor_kind: u8,
    pub actor_subtype: u8,
    pub resolved_actor_name: String,
    pub suffix: &'static str,
    pub description: String,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum InteractionDescriptionTextSource {
    CustomDescriptionEffect {
        effect_record_index: usize,
        table_index_word_12: u16,
    },
    IllusionDisguisedTownsperson,
    NormalDescription,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum InteractionDescriptionMessage {
    PlayerSeesThroughIllusion,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum InteractionDescriptionCall {
    RemoveIllusionDisguise {
        actor_record_index: usize,
        illusion_effect_record_index: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct InteractionDescriptionPreludePlan {
    pub checked_custom_description_effect_code: u16,
    pub checked_illusion_disguise_effect_code: Option<u16>,
    pub checked_revealing_sight_effect_code: Option<u16>,
    pub text_source: InteractionDescriptionTextSource,
    pub message: Option<InteractionDescriptionMessage>,
    pub illusion_removal_call: Option<InteractionDescriptionCall>,
    pub aux_dirty_position: Option<TracePoint>,
    pub display_glyph_plan: Option<InteractionDisplayGlyphPlan>,
    pub falls_through_to_normal_description: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FearTurnAwayMessage {
    ItHasNoEffect,
    ItTurnsAndRuns,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FearTurnAwayCall {
    ApplyRunningAwayFear {
        affected_actor_record_index: usize,
        triggering_effect_record_index: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct FearTurnAwayOutcome {
    pub checked_power_resistance: bool,
    pub resisted_by_power: bool,
    pub message: Option<FearTurnAwayMessage>,
    pub running_away_call: Option<FearTurnAwayCall>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RunningAwayFearDirectionSource {
    AwayFromCaster,
    RandomFallback,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RunningAwayFearControlCall {
    ResetMonsterControlFlags {
        affected_actor_record_index: usize,
        control_mode: u16,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RunningAwayFearChildEffectCall {
    AttachRunningAwayChild {
        affected_actor_record_index: usize,
        triggering_effect_record_index: usize,
        child_effect: SpawnEffectSpec,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RunningAwayFearMessage {
    YouAreRunningAway,
    MonsterRunsAway,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RunningAwayFearMonsterNameCall {
    ResolveMonsterName { affected_actor_record_index: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RunningAwayFearOutcome {
    pub direction_source: RunningAwayFearDirectionSource,
    pub rejected_center_direction_rolls: usize,
    pub selected_direction: Direction,
    pub control_call: RunningAwayFearControlCall,
    pub child_effect_call: RunningAwayFearChildEffectCall,
    pub monster_name_call: Option<RunningAwayFearMonsterNameCall>,
    pub message: Option<RunningAwayFearMessage>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RunningAwayStatusMessage {
    YouAreMoreInControlOfYourFeet,
    MonsterRegainedControlOfFeet,
    YouAreStillRunningAway,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RunningAwayStatusMovementCall {
    MoveActorInDirection {
        affected_actor_record_index: usize,
        direction: Direction,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RunningAwayStatusRemovalCall {
    RemoveRunningAwayStatus {
        affected_actor_record_index: usize,
        running_away_effect_record_index: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RunningAwayStatusMonsterNameCall {
    ResolveMonsterName { affected_actor_record_index: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RunningAwayStatusCurrentActorCall {
    CheckCurrentActorScreenState {
        affected_actor_record_index: usize,
    },
    RenderRunningAwayTrail {
        position: TracePoint,
        direction: Direction,
        render_mode: u16,
        display_glyph_byte_2e: u8,
    },
    RefreshCurrentActorDisplay {
        affected_actor_record_index: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RunningAwayStatusOutcome {
    pub movement_call: RunningAwayStatusMovementCall,
    pub recovery_roll_1_to_10: u16,
    pub removal_call: Option<RunningAwayStatusRemovalCall>,
    pub monster_name_call: Option<RunningAwayStatusMonsterNameCall>,
    pub current_actor_screen_check_call: Option<RunningAwayStatusCurrentActorCall>,
    pub current_actor_trail_render_call: Option<RunningAwayStatusCurrentActorCall>,
    pub current_actor_display_refresh_call: Option<RunningAwayStatusCurrentActorCall>,
    pub message: Option<RunningAwayStatusMessage>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DeityProtectionBand {
    ProtectFromEvil,
    ProtectFromGood,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DeityProtectionMessage {
    PlayerFeelsProtected,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DeityProtectionScoreOutcome {
    pub protection_band: DeityProtectionBand,
    pub deity_gate_matched: bool,
    pub message: Option<DeityProtectionMessage>,
    pub adjusted_effect_score: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct LightDarknessSourceActorState {
    pub record_index: usize,
    pub status_word_10: u16,
    pub effect_tile_x_byte_0d: u8,
    pub effect_tile_y_byte_0e: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct LightDarknessTriggeringEffectState {
    pub record_index: usize,
    pub effect_id_word_08: u16,
    pub state_flags_word_0c: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LightDarknessExpireSkipReason {
    NullSourceRecord,
    SourceActorStatusWord10Sentinel,
    TriggeringEffectStateWord0cSentinel,
    MissingSourceActorEffectTile,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LightDarknessExpireMessage {
    LightFromActorGoesOut,
    DarknessFromActorGoesOut,
    ActorSourceGoesOut,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LightDarknessExpireCall {
    CheckCurrentActorCanSeeSourceTile {
        source_effect_tile: TracePoint,
    },
    ResolveSourceActorName {
        source_record_index: usize,
    },
    ExpireActorEffect {
        source_record_index: usize,
        effect_record_index: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct LightDarknessExpireOutcome {
    pub skip_reason: Option<LightDarknessExpireSkipReason>,
    pub visibility_call: Option<LightDarknessExpireCall>,
    pub source_name_call: Option<LightDarknessExpireCall>,
    pub message: Option<LightDarknessExpireMessage>,
    pub expire_call: Option<LightDarknessExpireCall>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct FreeTamedMonsterSourceActorState {
    pub record_index: usize,
    pub flags_2d: u8,
    pub map_position_byte_2b_2c: TracePoint,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct TamedMonsterTargetLinks {
    /// DOS source actor target pair at record words `+0c/+0e`.
    pub pending_target_record_index: Option<usize>,
    /// DOS source actor target pair at record words `+10/+12`.
    pub active_target_record_index: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct FreeTamedMonsterTriggeringEffectState {
    pub state_flags_word_0c: u16,
}

#[derive(Debug, Clone, PartialEq, Eq, Default)]
pub struct FreeTamedMonsterChildEffectMatches {
    pub follow_effect_record_index: Option<usize>,
    pub standoff_effect_record_index: Option<usize>,
    pub targeting_effect_record_indices: Vec<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FreeTamedMonsterSkipReason {
    SourceActorDisabled,
    NoTamedTargetPointer,
    TriggeringEffectStateWord0cSentinel,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FreeTamedMonsterMessage {
    ItIsFreed,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FreeTamedMonsterCall {
    /// DOS helper `2f51:41f9`.
    ResetMonsterControlFlags {
        tamed_actor_record_index: usize,
        control_mode: u16,
    },
    /// DOS helper `041d:2648`.
    FindTamedChildEffect { child_effect_word_08: u16 },
    /// DOS helper `041d:2a22`.
    RemoveTamedChildEffect {
        tamed_actor_record_index: usize,
        child_effect_record_index: usize,
        child_effect_word_08: u16,
    },
    MarkTamedActorAuxTileDirty {
        position: TracePoint,
        aux_flag_mask: u8,
    },
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct FreeTamedMonsterOutcome {
    pub skip_reason: Option<FreeTamedMonsterSkipReason>,
    pub control_call: Option<FreeTamedMonsterCall>,
    pub cleared_tamed_target_links: bool,
    pub message: Option<FreeTamedMonsterMessage>,
    pub child_effect_lookup_calls: Vec<FreeTamedMonsterCall>,
    pub child_effect_removal_calls: Vec<FreeTamedMonsterCall>,
    pub aux_dirty_call: Option<FreeTamedMonsterCall>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TamedMonsterFollowSourceActorState {
    pub record_index: usize,
    pub flags_2d: u8,
    pub map_position_byte_2b_2c: TracePoint,
    pub master_map_position_byte_2b_2c: TracePoint,
    pub magic_energy_recovery_rate: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TamedMonsterFollowEffectState {
    pub record_index: usize,
    pub standoff_distance_word_12: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TamedMonsterFollowCurrentActorState {
    pub record_index: usize,
    pub map_position_byte_2b_2c: TracePoint,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TamedMonsterTargetSelectionResult {
    Cancelled,
    EmptyTile,
    Actor { record_index: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TamedMonsterFollowContext {
    pub silence_child_effect_found: bool,
    pub silence_gate_allows_action: bool,
    pub active_target_is_disabled: bool,
    pub current_actor: TamedMonsterFollowCurrentActorState,
    pub current_actor_can_see_tamed_monster: bool,
    pub target_selection_result: TamedMonsterTargetSelectionResult,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TamedMonsterStandoffRelation {
    TowardMaster,
    AwayFromMaster,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TamedMonsterFollowAction {
    ReleasedTooFar,
    RandomStep,
    KeepsActiveCombatTarget,
    NoMovement,
    SelectedNewCombatTarget {
        target_record_index: usize,
    },
    ClearedRejectedTargetSelection,
    DirectionalStep {
        relation: TamedMonsterStandoffRelation,
        direction: Direction,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TamedMonsterFollowMessage {
    TamedMonsterYellsNeedsTarget,
    CantSeeEmBoss,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TamedMonsterFollowCall {
    /// DOS helper `041d:2648`.
    FindSilenceChildEffect { child_effect_word_08: u16 },
    /// DOS helper `2844:06c1`.
    CheckSilencedTamedMonsterCanAct { tamed_actor_record_index: usize },
    /// Selector 147 at `254c:0624`.
    ReleaseTamedMonster {
        tamed_actor_record_index: usize,
        follow_effect_record_index: usize,
    },
    /// DOS helper `2844:0008`.
    FinishTamedMonsterTurnUpkeep { tamed_actor_record_index: usize },
    /// DOS helper `0f48:23af`.
    ReviewActiveCombatTarget {
        tamed_actor_record_index: usize,
        active_target_record_index: usize,
    },
    /// DOS helper `041d:0ea1`.
    CheckCurrentActorCanSeeTamedMonster {
        current_actor_position: TracePoint,
        tamed_actor_position: TracePoint,
    },
    /// DOS helper `0f48:005f`.
    ResolveTamedMonsterName { tamed_actor_record_index: usize },
    /// DOS helper `1de8:2d71`.
    RefreshCurrentActorDisplay { current_actor_record_index: usize },
    /// DOS helper `1bbc:048e`.
    PromptForTamedMonsterTarget { current_actor_record_index: usize },
    /// DOS helper `041d:097d`.
    ComputeStandoffDirection { delta: TracePoint },
    /// DOS helper `2844:0cde`.
    MoveTamedMonsterDirection {
        tamed_actor_record_index: usize,
        direction: Direction,
    },
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TamedMonsterFollowOutcome {
    pub action: TamedMonsterFollowAction,
    pub calls: Vec<TamedMonsterFollowCall>,
    pub messages: Vec<TamedMonsterFollowMessage>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MagicEnergyPool {
    pub max_magic_energy_byte_12: u8,
    pub current_magic_energy_byte_13: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MagicEnergyRestoreMessage {
    PlayerMagicalEnergiesSwell,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MagicEnergyRestoreOutcome {
    pub scaled_restore_signed_quotient: i16,
    pub applied_restore_byte: u8,
    pub message: Option<MagicEnergyRestoreMessage>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MagicAuraFadeMessage {
    MagicalAuraFadesAway,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MagicAuraFadeCall {
    RemoveMagicAura {
        source_record_index: usize,
        aura_effect_record_index: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MagicAuraFadeOutcome {
    pub matched_aura_effect_record_index: Option<usize>,
    pub fade_call: Option<MagicAuraFadeCall>,
    pub message: Option<MagicAuraFadeMessage>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TimedStatusDecayCall {
    RemoveSourceRecord { source_record_index: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TimedStatusDecayOutcome {
    pub signed_decay_amount: i16,
    pub remaining_effect_word_12: u16,
    pub expiration_call: Option<TimedStatusDecayCall>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ClearBlindnessStatusMessage {
    PlayerCanSeeAgain,
    MonsterCanSeeAgain,
    PlayerWasNotBlind,
    MonsterWasNotBlind,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ClearBlindnessStatusOutcome {
    pub message: ClearBlindnessStatusMessage,
    pub cleared_blindness: bool,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TrapDoorNearMissMessage {
    YouAlmostFallThroughTrapDoor,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TrapDoorNearMissOutcome {
    pub sound_selector: u16,
    pub message: TrapDoorNearMissMessage,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MapTileWord0ObjectChainPlacementMessage {
    OccupancyTableFull,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MapTileWord0ObjectChainRenderCall {
    pub target: usize,
    pub code: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MapTileWord0ObjectChainPlacementOutcome {
    pub table_result: PlacementTableResult,
    pub message: Option<MapTileWord0ObjectChainPlacementMessage>,
    pub render_call: Option<MapTileWord0ObjectChainRenderCall>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MapTileWord2EmptyObjectPlacementMessage {
    OccupancyTableFull,
    TileAlreadyOccupied,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MapTileWord2EmptyObjectPlacementRenderRoutine {
    TargetRender,
    RelatedRender,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MapTileWord2EmptyObjectPlacementRenderCall {
    pub routine: MapTileWord2EmptyObjectPlacementRenderRoutine,
    pub target: usize,
    pub code: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MapTileWord2EmptyObjectPlacementOutcome {
    pub table_result: PlacementTableResult,
    pub message: Option<MapTileWord2EmptyObjectPlacementMessage>,
    pub target_render_call: Option<MapTileWord2EmptyObjectPlacementRenderCall>,
    pub related_render_calls: [Option<MapTileWord2EmptyObjectPlacementRenderCall>; 2],
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct EmptyPlacementRelatedRecords {
    pub first: Option<usize>,
    pub second: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EmptyRecordRemovalMessage {
    Word2HeadMismatch,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EmptyRecordRemovalRenderRoutine {
    TargetRender,
    RelatedRender,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EmptyRecordRemovalResult {
    pub position: TracePoint,
    pub target_render_routine: EmptyRecordRemovalRenderRoutine,
    pub target_render_code: u16,
    pub related_render_routine: EmptyRecordRemovalRenderRoutine,
    pub related_render_targets: [Option<usize>; 2],
    pub word2_slot: usize,
    pub word2_head_matched_target: bool,
    pub target_coordinates_cleared: bool,
    pub message: Option<EmptyRecordRemovalMessage>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EmptyRecordRemovalVisualOutcome {
    VisualDisabled,
    RejectedByCurrentVisibility,
    RejectedByPositionVisibility,
    Displayed,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EmptyRecordRemovalVisualUpdate {
    pub position: TracePoint,
    pub outcome: EmptyRecordRemovalVisualOutcome,
    pub restored_current_target_coordinates: bool,
    pub final_current_target_coordinates_cleared: bool,
    pub display_word: Option<u16>,
    pub aux_glyph: Option<u8>,
    pub aux_dirty_cleared: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EmptyPlacementGlyphSource {
    TargetByte2e,
    RandomRoll,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EmptyPlacementVisualUpdate {
    pub position: TracePoint,
    pub display_char: u8,
    pub aux_glyph: u8,
    pub source: EmptyPlacementGlyphSource,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EmptyPlacementNotificationTarget {
    Word0ChildHead {
        record_index: usize,
        child_head: Option<usize>,
    },
    Word4Head {
        head: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EmptyPlacementNotificationCall {
    pub code: u16,
    pub target: EmptyPlacementNotificationTarget,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MapTileFeatureChainDetachResult {
    pub slice_tail: usize,
    pub previous_before_slice: Option<usize>,
    pub next_after_slice: Option<usize>,
    pub map_tile_feature_table_updated: bool,
    pub map_tile_feature_chain_cleared: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PositionedMapTileFeatureChainDetachResult {
    pub dos_return: u16,
    pub update: Option<MapTileFeatureChainDetachResult>,
    pub external_cleanup_target: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TileWord2ServiceCall {
    LocalRemoval,
    ExternalPositionCleanup,
    ExternalVisualCleanup,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TileWord2ServiceRequest {
    pub slot: usize,
    pub target: Option<usize>,
    pub calls: [TileWord2ServiceCall; 3],
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TileWord0ServiceCall {
    pub position: TracePoint,
    pub update: Option<TileWord0ServiceUpdate>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RandomMutationSpawnRequest {
    pub arg_06_byte_13: i16,
    pub arg_08_byte_12: i16,
    pub arg_0a: i16,
    pub arg_0c_depth: i16,
    pub arg_0e: i16,
    pub arg_10_selector: i16,
}

impl RandomMutationSpawnRequest {
    pub const fn adventure_object_spawn_request(self) -> AdventureObjectSpawnRequest {
        AdventureObjectSpawnRequest {
            family_selector_arg_06: self.arg_06_byte_13,
            category_index_arg_08: self.arg_08_byte_12,
            variant_index_arg_0a: self.arg_0a,
            depth_arg_0c: self.arg_0c_depth,
            effect_word_arg_0e: self.arg_0e,
            child_group_arg_10: self.arg_10_selector,
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct RandomMutationAdventureObjectPlacementOutcome {
    pub spawn: AdventureObjectSpawnOutcome,
    pub placement: PlacementSideEffect,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TraceObjectTables {
    pub map_tile_feature_heads: [Option<usize>; TILE_WORD4_TABLE_LEN],
    pub map_tile_object_heads: [Option<usize>; TILE_WORD0_TABLE_LEN],
    pub map_tile_empty_object_heads: [Option<usize>; TILE_WORD2_TABLE_LEN],
}

impl TraceObjectTables {
    pub const fn new() -> Self {
        Self {
            map_tile_feature_heads: [None; TILE_WORD4_TABLE_LEN],
            map_tile_object_heads: [None; TILE_WORD0_TABLE_LEN],
            map_tile_empty_object_heads: [None; TILE_WORD2_TABLE_LEN],
        }
    }

    pub fn clear(&mut self) {
        self.map_tile_feature_heads.fill(None);
        self.map_tile_object_heads.fill(None);
        self.map_tile_empty_object_heads.fill(None);
    }
}

impl Default for TraceObjectTables {
    fn default() -> Self {
        Self::new()
    }
}

impl TracePoint {
    pub const fn new(x: i16, y: i16) -> Self {
        Self { x, y }
    }

    pub const fn is_playable(self) -> bool {
        self.x >= PLAYABLE_X_MIN as i16
            && self.x <= PLAYABLE_X_MAX as i16
            && self.y >= PLAYABLE_Y_MIN as i16
            && self.y <= PLAYABLE_Y_MAX as i16
    }

    pub const fn is_in_intermediate_trace_bounds(self) -> bool {
        self.x >= INTERMEDIATE_TRACE_X_MIN
            && self.x <= INTERMEDIATE_TRACE_X_MAX
            && self.y >= INTERMEDIATE_TRACE_Y_MIN
            && self.y <= INTERMEDIATE_TRACE_Y_MAX
    }
}

impl TraceRecord {
    pub const fn is_disabled(self) -> bool {
        self.flags_30 & RECORD_FLAG_DISABLED != 0
    }

    pub const fn bypasses_intermediate_passability(self) -> bool {
        self.flags_2d & RECORD_FLAG_BYPASS_PASSABILITY != 0
    }

    pub const fn can_enter_restricted_destination(self) -> bool {
        self.flags_2d & RECORD_FLAG_CAN_ENTER_RESTRICTED_DESTINATION != 0
    }

    pub const fn is_restricted_destination(self) -> bool {
        self.flags_2d & RECORD_FLAG_RESTRICTED_DESTINATION != 0
    }
}

impl ActorTraceRecord {
    pub const fn as_trace_record(self) -> TraceRecord {
        TraceRecord {
            flags_2d: self.flags_2d,
            flags_30: self.flags_30,
        }
    }
}

pub fn within_trace_delta(start: TracePoint, target: TracePoint) -> bool {
    abs_delta(start.x, target.x) <= MAX_TRACE_DELTA as i32
        && abs_delta(start.y, target.y) <= MAX_TRACE_DELTA as i32
}

pub fn line_of_sight_map_path(start: TracePoint, target: TracePoint) -> LineOfSightMapPath {
    let delta_x = target.x.wrapping_sub(start.x);
    let delta_y = target.y.wrapping_sub(start.y);
    let abs_delta_x = delta_x.wrapping_abs();
    let abs_delta_y = delta_y.wrapping_abs();
    let step_x = if delta_x > 0 { 1 } else { -1 };
    let step_y = if delta_y > 0 { 1 } else { -1 };
    let mode = line_of_sight_map_path_mode(abs_delta_x, abs_delta_y);
    let line_constant = dos_i16_add(
        dos_i16_neg(dos_i16_mul_low(delta_y, start.x)),
        dos_i16_mul_low(delta_x, start.y),
    );
    let mut cursor = start;
    let mut remaining = TracePoint::new(delta_x, delta_y);
    let mut points = Vec::new();

    while remaining.x != 0 || remaining.y != 0 {
        cursor = match mode {
            LineOfSightMapPathMode::Diagonal => {
                TracePoint::new(cursor.x.wrapping_add(step_x), cursor.y.wrapping_add(step_y))
            }
            LineOfSightMapPathMode::Vertical => {
                TracePoint::new(cursor.x, cursor.y.wrapping_add(step_y))
            }
            LineOfSightMapPathMode::Horizontal => {
                TracePoint::new(cursor.x.wrapping_add(step_x), cursor.y)
            }
            LineOfSightMapPathMode::YMajor => {
                let y = cursor.y.wrapping_add(step_y);
                let numerator = dos_i16_sub(line_constant, dos_i16_mul_low(delta_x, y));
                let x = numerator / dos_i16_neg(delta_y);
                TracePoint::new(x, y)
            }
            LineOfSightMapPathMode::XMajor => {
                let x = cursor.x.wrapping_add(step_x);
                let numerator = dos_i16_add(dos_i16_mul_low(delta_y, x), line_constant);
                let y = numerator / delta_x;
                TracePoint::new(x, y)
            }
        };

        points.push(cursor);
        remaining = TracePoint::new(
            target.x.wrapping_sub(cursor.x),
            target.y.wrapping_sub(cursor.y),
        );
    }

    LineOfSightMapPath { mode, points }
}

pub fn entity_line_of_sight_intermediate_passability_walk<F>(
    start: TracePoint,
    target: TracePoint,
    source_record: TraceRecord,
    mut tile_passability_allows: F,
) -> EntityLineOfSightIntermediatePassabilityWalk
where
    F: FnMut(TracePoint) -> bool,
{
    let map_path = line_of_sight_map_path(start, target);
    let mut passability_checked_tiles = Vec::new();
    let mut blocked_map_tile_before_destination = None;

    if !source_record.bypasses_intermediate_passability() {
        for tile in &map_path.points {
            passability_checked_tiles.push(*tile);
            if !tile_passability_allows(*tile) && *tile != target {
                blocked_map_tile_before_destination = Some(*tile);
                break;
            }
        }
    }

    EntityLineOfSightIntermediatePassabilityWalk {
        map_path,
        passability_checked_tiles,
        blocked_map_tile_before_destination,
    }
}

pub fn actor_line_of_sight_blocking_walk<F>(
    actor: ActorTraceRecord,
    target: TracePoint,
    records: &[TraceListRecord],
    mut map_tile_state_at: F,
) -> ActorLineOfSightBlockingWalk
where
    F: FnMut(TracePoint) -> ActorLineOfSightMapTileState,
{
    let map_path = line_of_sight_map_path(actor.position, target);
    let mut checked_tiles = Vec::new();
    let mut blocked_before_destination = None;
    let mut destination_blocker = None;

    for position in &map_path.points {
        checked_tiles.push(*position);
        let tile_state = map_tile_state_at(*position);
        let blocker = actor_line_of_sight_tile_blocker(
            *position,
            actor.as_trace_record(),
            tile_state,
            records,
        );
        if let Some(blocker) = blocker {
            if *position == target {
                destination_blocker = Some(blocker);
            } else {
                blocked_before_destination = Some(blocker);
            }
            break;
        }
    }

    ActorLineOfSightBlockingWalk {
        map_path,
        checked_tiles,
        blocked_before_destination,
        destination_blocker,
    }
}

pub fn actor_line_of_sight_tile_blocker(
    position: TracePoint,
    actor_record: TraceRecord,
    tile_state: ActorLineOfSightMapTileState,
    records: &[TraceListRecord],
) -> Option<ActorLineOfSightTileBlocker> {
    let bypasses_intermediate_blockers = actor_record.bypasses_intermediate_passability();

    if !bypasses_intermediate_blockers
        && trace_list_contains_record_kind(records, tile_state.word4_head, TRACE_BLOCKER_MARKER_ID)
    {
        return Some(ActorLineOfSightTileBlocker {
            position,
            feature: ActorLineOfSightBlockingFeature::Word4TraceBlockerMarker,
        });
    }

    if !bypasses_intermediate_blockers
        && word0_child_trace_blocker_without_exception(records, tile_state.word0_head)
    {
        return Some(ActorLineOfSightTileBlocker {
            position,
            feature: ActorLineOfSightBlockingFeature::Word0TraceBlockerMarkerWithoutException,
        });
    }

    if tile_state.tile.word6 == TILE_WORD6_BLOCKED_3 && !bypasses_intermediate_blockers {
        return Some(ActorLineOfSightTileBlocker {
            position,
            feature: ActorLineOfSightBlockingFeature::TileWord6Blocked3,
        });
    }

    if tile_state.tile.word6 == TILE_WORD6_BLOCKED_8 {
        return Some(ActorLineOfSightTileBlocker {
            position,
            feature: ActorLineOfSightBlockingFeature::TileWord6Blocked8,
        });
    }

    None
}

pub fn entity_trace_precheck(
    source: Option<TraceRecord>,
    start: TracePoint,
    target: TracePoint,
) -> bool {
    let Some(source) = source else {
        return false;
    };

    within_trace_delta(start, target) && !source.is_disabled()
}

pub fn actor_trace_precheck(actor: ActorTraceRecord, target: TracePoint) -> bool {
    actor.position.is_playable()
        && within_trace_delta(actor.position, target)
        && !actor.as_trace_record().is_disabled()
}

pub fn destination_record_allowed(source: TraceRecord, destination: TraceRecord) -> bool {
    !destination.is_restricted_destination() || source.can_enter_restricted_destination()
}

pub fn line_of_sight_destination_score_threshold(source_score: i16) -> i16 {
    LINE_OF_SIGHT_SCORE_MAX.wrapping_sub(source_score)
}

pub fn line_of_sight_destination_score_allows(source_score: i16, destination_score: i16) -> bool {
    destination_score >= line_of_sight_destination_score_threshold(source_score)
}

pub fn line_of_sight_destination_score_gate(
    source_score: i16,
    destination_score: i16,
) -> LineOfSightDestinationScoreGate {
    let threshold = line_of_sight_destination_score_threshold(source_score);
    if destination_score < threshold {
        LineOfSightDestinationScoreGate::DestinationScoreTooLow {
            threshold,
            destination_score,
        }
    } else {
        LineOfSightDestinationScoreGate::Allowed
    }
}

pub fn entity_line_of_sight_destination_gate(
    source_record: TraceRecord,
    destination_record: Option<TraceRecord>,
    source_effect_score: i16,
    destination_map_score: i16,
) -> EntityLineOfSightDestinationGate {
    let Some(destination_record) = destination_record else {
        return EntityLineOfSightDestinationGate::MissingDestinationRecord;
    };

    match line_of_sight_destination_score_gate(source_effect_score, destination_map_score) {
        LineOfSightDestinationScoreGate::Allowed => {}
        LineOfSightDestinationScoreGate::DestinationScoreTooLow {
            threshold,
            destination_score,
        } => {
            return EntityLineOfSightDestinationGate::DestinationScoreTooLow {
                threshold,
                destination_score,
            };
        }
    }

    if !destination_record_allowed(source_record, destination_record) {
        return EntityLineOfSightDestinationGate::RestrictedDestination;
    }

    EntityLineOfSightDestinationGate::Allowed
}

pub fn source_line_of_sight_effect_score<F>(
    descriptor_line_of_sight_base_byte_1a: u8,
    direct_effect_head_08: Option<usize>,
    related_slots_1c: Option<&[Option<usize>; ADVENTURE_EFFECT_RELATED_SLOT_COUNT]>,
    effect_records: &[SpawnChildRecord],
    related_records: &[TraceListRecord],
    callback: F,
) -> i16
where
    F: FnMut(AdventureEffectCallbackRequest) -> i16,
{
    adventure_effect_score(
        i16::from(descriptor_line_of_sight_base_byte_1a),
        SOURCE_LINE_OF_SIGHT_EFFECT_CODE,
        direct_effect_head_08,
        related_slots_1c,
        effect_records,
        related_records,
        callback,
    )
}

pub fn adventure_effect_score<F>(
    initial_score: i16,
    effect_code_word_0e: u16,
    direct_effect_head_08: Option<usize>,
    related_slots_1c: Option<&[Option<usize>; ADVENTURE_EFFECT_RELATED_SLOT_COUNT]>,
    effect_records: &[SpawnChildRecord],
    related_records: &[TraceListRecord],
    mut callback: F,
) -> i16
where
    F: FnMut(AdventureEffectCallbackRequest) -> i16,
{
    let mut score = scan_adventure_effect_score_list(
        initial_score,
        effect_code_word_0e,
        direct_effect_head_08,
        effect_records,
        &mut callback,
    );

    if let Some(related_slots) = related_slots_1c {
        let duplicate_first_related_slot = matches!(
            (related_slots[0], related_slots[1]),
            (Some(first), Some(second)) if first == second
        ) && matches!(
            effect_code_word_0e,
            ADVENTURE_EFFECT_DUPLICATE_FIRST_RELATED_SLOT_CODE_A
                | ADVENTURE_EFFECT_DUPLICATE_FIRST_RELATED_SLOT_CODE_B
        );

        for (slot_index, slot_head) in related_slots.iter().copied().enumerate() {
            if effect_code_word_0e == ADVENTURE_EFFECT_SKIP_FIRST_TWO_RELATED_SLOTS_CODE
                && slot_index < 2
            {
                continue;
            }
            if duplicate_first_related_slot && slot_index == 1 {
                continue;
            }

            let mut related_cursor = slot_head;
            while let Some(related_index) = related_cursor {
                let Some(related_record) = related_records.get(related_index) else {
                    break;
                };
                score = scan_adventure_effect_score_list(
                    score,
                    effect_code_word_0e,
                    related_record.child_head_14,
                    effect_records,
                    &mut callback,
                );
                related_cursor = related_record.next;
            }
        }
    }

    if score < ADVENTURE_EFFECT_SCORE_FLOOR_DEFAULT
        && effect_code_word_0e != ADVENTURE_EFFECT_NO_SCORE_FLOOR_CODE
        && effect_code_word_0e != ADVENTURE_EFFECT_DUPLICATE_FIRST_RELATED_SLOT_CODE_B
    {
        ADVENTURE_EFFECT_SCORE_FLOOR_DEFAULT
    } else {
        score
    }
}

fn scan_adventure_effect_score_list<F>(
    mut score: i16,
    effect_code_word_0e: u16,
    effect_head: Option<usize>,
    effect_records: &[SpawnChildRecord],
    callback: &mut F,
) -> i16
where
    F: FnMut(AdventureEffectCallbackRequest) -> i16,
{
    let mut cursor = effect_head;

    while let Some(effect_index) = cursor {
        let Some(effect) = effect_records.get(effect_index) else {
            break;
        };

        if effect.word_0e == effect_code_word_0e {
            if effect.word_0a != 0 {
                score = callback(AdventureEffectCallbackRequest {
                    adventure_effect_record_index: effect_index,
                    effect_code_word_0e,
                    effect_callback_selector_word_0a: effect.word_0a,
                    current_adventure_effect_score: score,
                });
            } else {
                score = score.wrapping_add(effect.word_12 as i16);
            }
        }

        cursor = effect.next;
    }

    score
}

pub const fn actor_status_applier_magnitude_word_12(
    descriptor_flags_word_09: u16,
    triggering_effect_magnitude_word_12: u16,
) -> u16 {
    let mut magnitude = triggering_effect_magnitude_word_12 as i16;
    if descriptor_flags_word_09 & STATUS_APPLIER_FLAG_DURATION_DIVIDE_BY_TEN_PLUS_ONE != 0 {
        magnitude = magnitude / 10 + 1;
    }
    if descriptor_flags_word_09 & STATUS_APPLIER_FLAG_DURATION_TIMES_FOUR != 0 {
        magnitude = magnitude.wrapping_mul(4);
    }
    if descriptor_flags_word_09 & STATUS_APPLIER_FLAG_NEGATE_DURATION != 0 {
        magnitude = magnitude.wrapping_neg();
    }
    magnitude as u16
}

pub const fn actor_status_applier_timer_delay_word_14(
    descriptor_timer_scale_word_19: u16,
    triggering_effect_magnitude_word_12: u16,
) -> u16 {
    descriptor_timer_scale_word_19.wrapping_mul(triggering_effect_magnitude_word_12)
}

pub fn plan_actor_status_applier(
    source_actor_flags_2d: u8,
    triggering_effect_word_08: u16,
    triggering_effect_flags_word_0c: u16,
    triggering_effect_magnitude_word_12: u16,
    descriptor: ActorStatusApplierDescriptor,
    existing_matching_child_record_index: Option<usize>,
) -> ActorStatusApplierPlan {
    let descriptor_index = triggering_effect_word_08 & STATUS_APPLIER_DESCRIPTOR_INDEX_MASK;
    let transformed_magnitude_word_12 = actor_status_applier_magnitude_word_12(
        descriptor.flags_word_09,
        triggering_effect_magnitude_word_12,
    );

    if source_actor_flags_2d & RECORD_FLAG_DISABLED != 0 {
        return ActorStatusApplierPlan {
            descriptor_index,
            skip_reason: Some(ActorStatusApplierSkipReason::SourceActorInactive),
            transformed_magnitude_word_12,
            child_application: None,
            removal_schedule: None,
            dos_return: 1,
        };
    }
    if triggering_effect_flags_word_0c == 0x0080 {
        return ActorStatusApplierPlan {
            descriptor_index,
            skip_reason: Some(ActorStatusApplierSkipReason::TriggeringEffectSentinel),
            transformed_magnitude_word_12,
            child_application: None,
            removal_schedule: None,
            dos_return: 1,
        };
    }

    if descriptor.flags_word_09 & STATUS_APPLIER_FLAG_NO_DUPLICATE_CHILD != 0 {
        if let Some(existing_child_record_index) = existing_matching_child_record_index {
            return ActorStatusApplierPlan {
                descriptor_index,
                skip_reason: None,
                transformed_magnitude_word_12,
                child_application: Some(ActorStatusChildApplication::ExistingChildNoOp {
                    child_kind_word_08: descriptor.child_kind_word_15,
                    existing_child_record_index,
                }),
                removal_schedule: None,
                dos_return: 0,
            };
        }
    }

    let child_application =
        if descriptor.flags_word_09 & STATUS_APPLIER_FLAG_EXTEND_EXISTING_CHILD != 0 {
            if let Some(existing_child_record_index) = existing_matching_child_record_index {
                ActorStatusChildApplication::ExtendExistingChild {
                    child_kind_word_08: descriptor.child_kind_word_15,
                    existing_child_record_index,
                    added_magnitude_word_12: transformed_magnitude_word_12,
                }
            } else {
                create_actor_status_child_application(descriptor, transformed_magnitude_word_12)
            }
        } else {
            create_actor_status_child_application(descriptor, transformed_magnitude_word_12)
        };

    let removal_schedule =
        if triggering_effect_flags_word_0c & STATUS_APPLIER_TRIGGER_FLAG_SKIP_TIMER_SCHEDULING != 0
            || descriptor.flags_word_09 & STATUS_APPLIER_FLAG_SKIP_TIMER_SCHEDULING != 0
        {
            None
        } else {
            let extends_existing =
                descriptor.flags_word_09 & STATUS_APPLIER_FLAG_EXTEND_EXISTING_CHILD != 0;
            Some(ActorStatusRemovalSchedule {
                event_kind_word_0c: if extends_existing {
                    STATUS_APPLIER_EXTEND_REMOVAL_EVENT_KIND
                } else {
                    STATUS_APPLIER_NORMAL_REMOVAL_EVENT_KIND
                },
                delay_ticks_word_14: actor_status_applier_timer_delay_word_14(
                    descriptor.timer_scale_word_19,
                    triggering_effect_magnitude_word_12,
                ),
                extension_decrement_word_1a: if extends_existing {
                    transformed_magnitude_word_12
                } else {
                    0
                },
            })
        };

    ActorStatusApplierPlan {
        descriptor_index,
        skip_reason: None,
        transformed_magnitude_word_12,
        child_application: Some(child_application),
        removal_schedule,
        dos_return: 0,
    }
}

fn create_actor_status_child_application(
    descriptor: ActorStatusApplierDescriptor,
    transformed_magnitude_word_12: u16,
) -> ActorStatusChildApplication {
    let mut owned_actor_state_mask_2d = 0;
    let mut owned_actor_status_mask_30 = 0;
    let effect_code_word_0e =
        if descriptor.flags_word_09 & STATUS_APPLIER_FLAG_SET_ACTOR_STATE_FLAGS != 0 {
            owned_actor_state_mask_2d = descriptor.actor_flag_or_effect_code_word_17 as u8;
            0
        } else if descriptor.flags_word_09 & STATUS_APPLIER_FLAG_SET_ACTOR_STATUS_FLAGS != 0 {
            owned_actor_status_mask_30 = descriptor.actor_flag_or_effect_code_word_17 as u8;
            0
        } else {
            descriptor.actor_flag_or_effect_code_word_17
        };
    let parameter_word_10 =
        if descriptor.flags_word_09 & STATUS_APPLIER_FLAG_SUPPRESS_CHILD_PARAMETER != 0 {
            0
        } else {
            descriptor.child_parameter_word_0b
        };

    ActorStatusChildApplication::CreateChild {
        child_effect: SpawnEffectSpec {
            word_08: descriptor.child_kind_word_15,
            word_0a: descriptor.child_callback_selector_word_1f,
            word_0e: effect_code_word_0e,
            word_10: parameter_word_10,
            word_12: transformed_magnitude_word_12,
        },
        owned_actor_state_mask_2d,
        owned_actor_status_mask_30,
    }
}

pub fn resolve_scheduled_status_extension_event(
    source_actor_record_index: usize,
    source_actor_flags_2d: u8,
    source_is_current_actor: bool,
    status_child_record_index: usize,
    status_child_flags_word_0c: u16,
    status_child_magnitude_word_12: u16,
    event_decrement_word_1a: u16,
    next_child: Option<ScheduledStatusExtensionNextChild>,
) -> ScheduledStatusExtensionOutcome {
    if status_child_flags_word_0c == 0x0080 {
        return ScheduledStatusExtensionOutcome {
            skip_reason: Some(ScheduledStatusExtensionSkipReason::StatusChildSentinel),
            remaining_magnitude_word_12: status_child_magnitude_word_12,
            current_actor_message_descriptor_index: None,
            removal_call: None,
            dos_return: 1,
        };
    }
    if source_actor_flags_2d & RECORD_FLAG_DISABLED != 0 {
        return ScheduledStatusExtensionOutcome {
            skip_reason: Some(ScheduledStatusExtensionSkipReason::SourceActorInactive),
            remaining_magnitude_word_12: status_child_magnitude_word_12,
            current_actor_message_descriptor_index: None,
            removal_call: None,
            dos_return: 1,
        };
    }

    let remaining_magnitude_word_12 =
        status_child_magnitude_word_12.wrapping_sub(event_decrement_word_1a);
    if remaining_magnitude_word_12 == 0 {
        return ScheduledStatusExtensionOutcome {
            skip_reason: None,
            remaining_magnitude_word_12,
            current_actor_message_descriptor_index: None,
            removal_call: Some(ScheduledStatusExtensionCall::RemoveStatusChild {
                source_actor_record_index,
                status_child_record_index,
            }),
            dos_return: 1,
        };
    }

    let current_actor_message_descriptor_index = if source_is_current_actor
        && matches!(
            next_child,
            Some(ScheduledStatusExtensionNextChild {
                child_kind_word_08: STATUS_EXTENSION_MESSAGE_CHILD_KIND,
                ..
            })
        ) {
        next_child.map(|child| child.descriptor_index_word_12)
    } else {
        None
    };

    ScheduledStatusExtensionOutcome {
        skip_reason: None,
        remaining_magnitude_word_12,
        current_actor_message_descriptor_index,
        removal_call: None,
        dos_return: 1,
    }
}

/// `remove_status_child` at `0x6BF2` (`041d:2a22`), the callback for scheduled
/// status event selector `0x8e` and the routine the extension handler tail-calls
/// once a status decays to zero. It reverses a timed status: for the current
/// actor it walks the child chain from `status_child`, and for every `0x49`
/// record it clears the descriptor's actor flag masks, prints the wear-off
/// message, and requests the descriptor-selected redraws; then it unlinks and
/// frees the status child and refreshes the current actor's display.
///
/// `chain` is the sequence of records reachable from the removed child by the
/// `+0x0c & 0x1` continuation link, starting with the child itself.
pub fn resolve_scheduled_status_removal_event(
    source_actor_flags_2d: u8,
    source_is_current_actor: bool,
    status_child_present: bool,
    status_child_flags_word_0c: u16,
    chain: &[StatusRemovalChainChild],
) -> ScheduledStatusRemovalOutcome {
    // `6bfe`: an inactive source actor short-circuits before any list work.
    if source_actor_flags_2d & RECORD_FLAG_DISABLED != 0 {
        return ScheduledStatusRemovalOutcome {
            skip_reason: Some(ScheduledStatusRemovalSkipReason::SourceActorInactive),
            flag_clears: Vec::new(),
            unlinked_and_freed: false,
            refreshed_current_actor: false,
            dos_return: 1,
        };
    }
    // `6c08`: a null status child pointer also returns without touching lists.
    if !status_child_present {
        return ScheduledStatusRemovalOutcome {
            skip_reason: Some(ScheduledStatusRemovalSkipReason::StatusChildNull),
            flag_clears: Vec::new(),
            unlinked_and_freed: false,
            refreshed_current_actor: false,
            dos_return: 1,
        };
    }
    // `6c10`: a sentinel child (`+0x0c == 0x80`) is left in place.
    if status_child_flags_word_0c == STATUS_CHILD_SENTINEL_WORD_0C {
        return ScheduledStatusRemovalOutcome {
            skip_reason: Some(ScheduledStatusRemovalSkipReason::StatusChildSentinel),
            flag_clears: Vec::new(),
            unlinked_and_freed: false,
            refreshed_current_actor: false,
            dos_return: 1,
        };
    }

    // `6c2d`..`6de8`: walk the continuation chain. Flag/message reversal runs
    // only for the current actor and only on `0x49` records; other actors just
    // reach the unlink tail with no chain effects.
    let mut flag_clears = Vec::new();
    if source_is_current_actor {
        for child in chain {
            if child.kind_word_08 != STATUS_EXTENSION_MESSAGE_CHILD_KIND {
                // `6c4d`: non-`0x49` records advance without processing.
                if child.flags_word_0c & STATUS_CHILD_CONTINUATION_FLAG_0C == 0 {
                    break;
                }
                continue;
            }
            if let Some(descriptor) = child.descriptor {
                let cleared_state_mask_2d =
                    if descriptor.flags_word_09 & STATUS_APPLIER_FLAG_SET_ACTOR_STATE_FLAGS != 0 {
                        descriptor.actor_flag_mask_word_17
                    } else {
                        0
                    };
                let cleared_status_mask_30 =
                    if descriptor.flags_word_09 & STATUS_APPLIER_FLAG_SET_ACTOR_STATUS_FLAGS != 0 {
                        descriptor.actor_flag_mask_word_17
                    } else {
                        0
                    };
                flag_clears.push(StatusRemovalFlagClear {
                    cleared_state_mask_2d,
                    cleared_status_mask_30,
                    wear_off_message: descriptor.has_wear_off_message,
                    redraw_all_actors: descriptor.flags_word_09 & STATUS_REMOVAL_FLAG_REDRAW_ACTORS
                        != 0,
                    redraw_whole_map: descriptor.flags_word_09
                        & STATUS_REMOVAL_FLAG_REDRAW_WHOLE_MAP
                        != 0,
                });
            }
            // `6dd4`: stop once a record lacks the continuation link.
            if child.flags_word_0c & STATUS_CHILD_CONTINUATION_FLAG_0C == 0 {
                break;
            }
        }
    }

    // `6df3`..`6eb4`: the child is always spliced out of the effect list and
    // freed, and the current actor's display is refreshed afterward.
    ScheduledStatusRemovalOutcome {
        skip_reason: None,
        flag_clears,
        unlinked_and_freed: true,
        refreshed_current_actor: source_is_current_actor,
        dos_return: 0,
    }
}

pub fn attach_source_status_effect_child(
    source: &mut SpawnedRecord,
    spawn_children: &mut Vec<SpawnChildRecord>,
    triggering_effect_word_12: u16,
) -> AdventureStatusChildAttachmentOutcome {
    let child_effect = SpawnEffectSpec {
        word_08: ADVENTURE_STATUS_CHILD_KIND,
        word_0a: ADVENTURE_STATUS_CHILD_CALLBACK_SELECTOR,
        word_0e: ADVENTURE_STATUS_CHILD_EFFECT_CODE,
        word_10: 0,
        word_12: triggering_effect_word_12,
    };
    let child_index = prepend_spawn_child(source, spawn_children, child_effect);

    AdventureStatusChildAttachmentOutcome {
        child_index,
        child_effect,
        dos_return: 0,
    }
}

pub fn charmed_random_step_effect<F>(
    source_record_index: usize,
    source_is_current_actor: bool,
    activation_roll_1_to_20: u16,
    mut direction_roll_1_to_9: F,
) -> CharmedRandomStepOutcome
where
    F: FnMut() -> u16,
{
    if activation_roll_1_to_20 >= CHARMED_RANDOM_STEP_TRIGGER_MAX_EXCLUSIVE {
        return CharmedRandomStepOutcome {
            activation_roll_1_to_20,
            rejected_center_direction_rolls: 0,
            message: None,
            player_control_call: None,
            movement_direction: None,
            direction_call: None,
            movement_call: None,
            dos_return: 0,
        };
    }

    let mut rejected_center_direction_rolls = 0;
    loop {
        let direction_roll = direction_roll_1_to_9();
        if direction_roll == RANDOM_MOVE_CENTER_KEYPAD_ROLL {
            rejected_center_direction_rolls += 1;
            continue;
        }

        let direction = keypad_direction_roll(direction_roll)
            .expect("DOS charmed random-step roll must be in 1..=9 and not 5");
        return CharmedRandomStepOutcome {
            activation_roll_1_to_20,
            rejected_center_direction_rolls,
            message: source_is_current_actor
                .then_some(CharmedRandomStepMessage::YouAreStillCharmed),
            player_control_call: source_is_current_actor.then_some(
                CharmedRandomStepPlayerControlCall::ResetMonsterControlFlags {
                    source_record_index,
                    control_mode: CHARMED_CONTROL_FLAGS_MODE_STILL_CHARMED,
                },
            ),
            movement_direction: Some(direction),
            direction_call: Some(CharmedRandomStepDirectionCall::SetActorDirection {
                source_record_index,
                direction,
            }),
            movement_call: Some(CharmedRandomStepMovementCall::FinishActorTurnUpkeep {
                source_record_index,
            }),
            dos_return: 1,
        };
    }
}

pub fn confused_random_step_effect<F>(
    source_record_index: usize,
    source_is_current_actor: bool,
    activation_roll_1_to_20: u16,
    target_links: &mut ConfusedActorTargetLinks,
    mut direction_roll_1_to_9: F,
) -> ConfusedRandomStepOutcome
where
    F: FnMut() -> u16,
{
    if activation_roll_1_to_20 >= CONFUSED_RANDOM_STEP_TRIGGER_MAX_EXCLUSIVE {
        return ConfusedRandomStepOutcome {
            activation_roll_1_to_20,
            target_refresh: None,
            rejected_center_direction_rolls: 0,
            message: None,
            movement_direction: None,
            direction_call: None,
            movement_call: None,
            dos_return: 0,
        };
    }

    if let Some(pending_target) = target_links.pending_target_record_index {
        if target_links.active_target_record_index != Some(pending_target) {
            target_links.active_target_record_index = Some(pending_target);
            return ConfusedRandomStepOutcome {
                activation_roll_1_to_20,
                target_refresh: Some(ConfusedRandomStepTargetRefresh {
                    copied_target_record_index: pending_target,
                }),
                rejected_center_direction_rolls: 0,
                message: None,
                movement_direction: None,
                direction_call: None,
                movement_call: None,
                dos_return: 0,
            };
        }
    }

    let mut rejected_center_direction_rolls = 0;
    loop {
        let direction_roll = direction_roll_1_to_9();
        if direction_roll == RANDOM_MOVE_CENTER_KEYPAD_ROLL {
            rejected_center_direction_rolls += 1;
            continue;
        }

        let direction = keypad_direction_roll(direction_roll)
            .expect("DOS confused random-step roll must be in 1..=9 and not 5");
        return ConfusedRandomStepOutcome {
            activation_roll_1_to_20,
            target_refresh: None,
            rejected_center_direction_rolls,
            message: source_is_current_actor.then_some(ConfusedRandomStepMessage::WhaHuh),
            movement_direction: Some(direction),
            direction_call: Some(ConfusedRandomStepDirectionCall::SetActorDirection {
                source_record_index,
                direction,
            }),
            movement_call: Some(ConfusedRandomStepMovementCall::FinishActorTurnUpkeep {
                source_record_index,
            }),
            dos_return: 1,
        };
    }
}

pub const fn actor_hit_point_regeneration_amount(regeneration_rate_byte_28: u8) -> i16 {
    (regeneration_rate_byte_28 as i16) / HIT_POINT_REGENERATION_DIVISOR + 1
}

pub fn actor_hit_point_health_band(hit_points: ActorHitPointBandState) -> u16 {
    actor_body_descending_fifth_band(hit_points.max_hit_points, hit_points.current_hit_points)
}

pub fn active_target_magic_recovery_advantage_band(
    comparison: ActorMagicRecoveryComparison,
) -> u16 {
    if comparison.actor_magic_energy_recovery_rate
        >= comparison.active_target_magic_energy_recovery_rate
    {
        return 0;
    }

    actor_body_descending_fifth_band(
        comparison.active_target_magic_energy_recovery_rate as i16,
        comparison.actor_magic_energy_recovery_rate as i16,
    )
}

pub fn collect_actor_tactical_effect_candidates(
    child_effect_records: &[ActorTacticalChildEffectRecord],
    child_effect_head: Option<usize>,
    required_tactical_mask: u16,
) -> Vec<ActorTacticalEffectCandidate> {
    let mut candidates = Vec::new();
    let mut cursor = child_effect_head;

    while let Some(index) = cursor {
        if candidates.len() >= ACTOR_TACTICAL_EFFECT_CANDIDATE_LIMIT {
            break;
        }

        let Some(record) = child_effect_records.get(index) else {
            break;
        };

        if record.flags_word_08 & ACTOR_TACTICAL_CHILD_EFFECT_FLAG != 0
            && record.tactical_mask_word_10 & required_tactical_mask == required_tactical_mask
        {
            candidates.push(ActorTacticalEffectCandidate {
                child_effect_record_index: index,
                already_tried: false,
            });
        }

        cursor = record.next;
    }

    candidates
}

pub fn cleanup_actor_tactical_status_effects(
    child_effect_head: &mut Option<usize>,
    child_effects: &mut [SpawnChildRecord],
) -> Vec<ActorTacticalStatusEffectRemoval> {
    let mut removals = Vec::new();

    for child_effect_kind in ACTOR_TACTICAL_STATUS_CLEANUP_EFFECT_KINDS {
        let Some(child_effect_record_index) =
            find_spawn_child_by_effect_kind(*child_effect_head, child_effects, child_effect_kind)
        else {
            continue;
        };

        if detach_spawn_child_from_source_effects(
            child_effect_head,
            child_effects,
            child_effect_record_index,
        ) {
            removals.push(ActorTacticalStatusEffectRemoval {
                child_effect_kind,
                child_effect_record_index,
            });
        }
    }

    removals
}

pub fn regenerate_actor_hit_points_effect<F>(
    source_record_index: usize,
    source_is_current_actor: bool,
    source_visible_to_current_actor: bool,
    hit_points: &mut RegeneratingActorHitPoints,
    mut message_roll_1_to_10: F,
) -> HitPointRegenerationOutcome
where
    F: FnMut() -> u16,
{
    let mut message_roll = None;
    let mut message = None;
    let mut monster_name_call = None;
    let wounded_before_regeneration =
        (hit_points.current_hit_points_word_10 as i16) < (hit_points.max_hit_points_word_0e as i16);

    if wounded_before_regeneration {
        if source_is_current_actor {
            let roll = message_roll_1_to_10();
            message_roll = Some(roll);
            if roll < HIT_POINT_REGENERATION_MESSAGE_ACCEPT_MAX_EXCLUSIVE {
                message = Some(HitPointRegenerationMessage::PlayerRegenerates);
            }
        } else if source_visible_to_current_actor {
            let roll = message_roll_1_to_10();
            message_roll = Some(roll);
            if roll < HIT_POINT_REGENERATION_MESSAGE_ACCEPT_MAX_EXCLUSIVE {
                monster_name_call = Some(HitPointRegenerationCall::ResolveMonsterName {
                    source_record_index,
                });
                message = Some(HitPointRegenerationMessage::MonsterRegenerates);
            }
        }
    }

    let regeneration_amount =
        actor_hit_point_regeneration_amount(hit_points.regeneration_rate_byte_28);
    let unclamped_current_hit_points_word_10 = hit_points
        .current_hit_points_word_10
        .wrapping_add(regeneration_amount as u16);
    hit_points.current_hit_points_word_10 = if (unclamped_current_hit_points_word_10 as i16)
        < (hit_points.max_hit_points_word_0e as i16)
    {
        unclamped_current_hit_points_word_10
    } else {
        hit_points.max_hit_points_word_0e
    };

    HitPointRegenerationOutcome {
        message_roll_1_to_10: message_roll,
        message,
        monster_name_call,
        regeneration_amount,
        unclamped_current_hit_points_word_10,
        dos_return: 0,
    }
}

pub fn random_move_effect<F>(
    activation_roll_1_to_10: u16,
    mut direction_roll_1_to_9: F,
) -> RandomMoveEffectOutcome
where
    F: FnMut() -> u16,
{
    if activation_roll_1_to_10 < RANDOM_MOVE_ACTIVATION_MINIMUM {
        return RandomMoveEffectOutcome {
            activation_roll_1_to_10,
            rejected_center_direction_rolls: 0,
            movement_direction: None,
            dos_return: RandomMoveEffectDosReturn::ImmediateZero,
        };
    }

    let mut rejected_center_direction_rolls = 0;
    loop {
        let direction_roll = direction_roll_1_to_9();
        if direction_roll == RANDOM_MOVE_CENTER_KEYPAD_ROLL {
            rejected_center_direction_rolls += 1;
            continue;
        }

        let movement_direction = keypad_direction_roll(direction_roll)
            .expect("DOS random move direction roll must be in 1..=9 and not 5");
        return RandomMoveEffectOutcome {
            activation_roll_1_to_10,
            rejected_center_direction_rolls,
            movement_direction: Some(movement_direction),
            dos_return: RandomMoveEffectDosReturn::FromDirectionalMovement,
        };
    }
}

pub const fn dispel_spirit_cloud_effect(
    source_record_index: usize,
    source_word_08: u16,
    source_word_0a: u16,
    found_spirit_cloud_record_index: Option<usize>,
) -> SpiritCloudDispelOutcome {
    let lookup_request = SpiritCloudLookupRequest {
        code: SPIRIT_CLOUD_EFFECT_LOOKUP_CODE,
        source_word_08,
        source_word_0a,
    };

    match found_spirit_cloud_record_index {
        Some(spirit_cloud_record_index) => SpiritCloudDispelOutcome {
            lookup_request,
            dispel_call: Some(SpiritCloudDispelCall::ApplySpiritCloudRemoval {
                source_record_index,
                spirit_cloud_record_index,
            }),
            message: SpiritCloudDispelMessage::DarkCloudDissipates,
            dos_return: 1,
        },
        None => SpiritCloudDispelOutcome {
            lookup_request,
            dispel_call: None,
            message: SpiritCloudDispelMessage::NoSpiritFound,
            dos_return: 1,
        },
    }
}

pub fn reduce_fear_status_effect(
    source_record_index: usize,
    source_effect_head_08: &mut Option<usize>,
    effect_records: &mut [SpawnChildRecord],
    triggering_effect_word_12: u16,
) -> FearStatusReductionOutcome {
    let mut remaining_reduction_word_12 = triggering_effect_word_12;
    let mut matched_fear_status = find_spawn_child_by_effect_kind(
        *source_effect_head_08,
        effect_records,
        FEAR_STATUS_EFFECT_WORD_08,
    );
    let mut removed_status_records = Vec::new();
    let mut removal_calls = Vec::new();
    let mut partially_reduced_status_record = None;

    while let Some(fear_status_record_index) = matched_fear_status {
        if (remaining_reduction_word_12 as i16) <= 0 {
            break;
        }

        let fear_status_word_12 = effect_records[fear_status_record_index].word_12;
        remaining_reduction_word_12 = remaining_reduction_word_12.wrapping_sub(fear_status_word_12);

        if (remaining_reduction_word_12 as i16) < 0 {
            let reduced_status_word_12 = effect_records[fear_status_record_index]
                .word_12
                .wrapping_sub(triggering_effect_word_12);
            effect_records[fear_status_record_index].word_12 = reduced_status_word_12;
            partially_reduced_status_record = Some(fear_status_record_index);
            break;
        }

        detach_spawn_child_from_source_effects(
            source_effect_head_08,
            effect_records,
            fear_status_record_index,
        );
        removed_status_records.push(fear_status_record_index);
        removal_calls.push(FearStatusReductionCall::RemoveFearStatus {
            source_record_index,
            fear_status_record_index,
        });
        matched_fear_status = find_spawn_child_by_effect_kind(
            *source_effect_head_08,
            effect_records,
            FEAR_STATUS_EFFECT_WORD_08,
        );
    }

    let message = if matched_fear_status.is_some() {
        FearStatusReductionMessage::YouAreLessAfraid
    } else {
        FearStatusReductionMessage::YouAreNotAfraid
    };

    FearStatusReductionOutcome {
        lookup_word_08: FEAR_STATUS_EFFECT_WORD_08,
        removed_status_records,
        removal_calls,
        partially_reduced_status_record,
        remaining_reduction_word_12,
        message,
        dos_return: 0,
    }
}

pub const fn fear_turn_away_checks_power_resistance(actor_kind_byte_27: u8) -> bool {
    match actor_kind_byte_27 {
        FEAR_TURN_AWAY_RESIST_KIND_3
        | FEAR_TURN_AWAY_RESIST_KIND_5
        | FEAR_TURN_AWAY_RESIST_KIND_6
        | FEAR_TURN_AWAY_RESIST_KIND_9 => true,
        _ => false,
    }
}

pub fn fear_turn_away_effect(
    affected_actor_record_index: usize,
    triggering_effect_record_index: usize,
    affected_actor: FearTurnAwayAffectedActor,
    caster_power_level_byte_28: u8,
    caster_is_current_actor: bool,
) -> FearTurnAwayOutcome {
    let checked_power_resistance =
        fear_turn_away_checks_power_resistance(affected_actor.actor_kind_byte_27);
    let resisted_by_power =
        checked_power_resistance && affected_actor.power_level_byte_28 > caster_power_level_byte_28;

    if resisted_by_power {
        return FearTurnAwayOutcome {
            checked_power_resistance,
            resisted_by_power,
            message: caster_is_current_actor.then_some(FearTurnAwayMessage::ItHasNoEffect),
            running_away_call: None,
            dos_return: 0,
        };
    }

    FearTurnAwayOutcome {
        checked_power_resistance,
        resisted_by_power,
        message: caster_is_current_actor.then_some(FearTurnAwayMessage::ItTurnsAndRuns),
        running_away_call: Some(FearTurnAwayCall::ApplyRunningAwayFear {
            affected_actor_record_index,
            triggering_effect_record_index,
        }),
        dos_return: 0,
    }
}

pub const fn interaction_display_glyph_override(actor_kind: u8, actor_subtype: u8) -> Option<u8> {
    if actor_kind == 0 {
        if actor_subtype == INTERACTION_DISPLAY_GLYPH_SUBTYPE_GATE {
            return Some(INTERACTION_DISPLAY_GLYPH_SUBTYPE_MATCH);
        }
        return Some(INTERACTION_DISPLAY_GLYPH_SUBTYPE_DEFAULT);
    }

    let mut override_index = 0;
    while override_index < INTERACTION_DISPLAY_GLYPH_FIXED_OVERRIDES.len() {
        let (override_kind, glyph) = INTERACTION_DISPLAY_GLYPH_FIXED_OVERRIDES[override_index];
        if actor_kind == override_kind {
            return Some(glyph);
        }
        override_index += 1;
    }

    None
}

pub const fn plan_interaction_display_glyph(
    actor_kind: u8,
    actor_subtype: u8,
    current_display_glyph: u8,
) -> InteractionDisplayGlyphPlan {
    let override_display_glyph = interaction_display_glyph_override(actor_kind, actor_subtype);
    let display_glyph_after = match override_display_glyph {
        Some(glyph) => glyph,
        None => current_display_glyph,
    };

    InteractionDisplayGlyphPlan {
        checked_actor_kinds: INTERACTION_DISPLAY_GLYPH_KIND_TABLE,
        original_display_glyph: current_display_glyph,
        override_display_glyph,
        display_glyph_after,
    }
}

pub fn plan_interaction_alignment_name<F>(
    actor_alignment_index: u8,
    illusion_disguise_effect_present: bool,
    mut random_alignment_roll_1_to_9: F,
) -> InteractionAlignmentNamePlan
where
    F: FnMut() -> u16,
{
    let (random_alignment_roll_1_to_9, alignment_table_index) = if illusion_disguise_effect_present
    {
        let roll = random_alignment_roll_1_to_9();
        (Some(roll), roll.saturating_sub(1) as usize)
    } else {
        (None, actor_alignment_index as usize)
    };

    InteractionAlignmentNamePlan {
        checked_illusion_disguise_effect_code: INTERACTION_ILLUSION_DISGUISE_EFFECT_CODE,
        illusion_disguise_effect_present,
        random_alignment_roll_1_to_9,
        alignment_table_index,
        alignment_name: INTERACTION_ALIGNMENT_NAMES
            .get(alignment_table_index)
            .copied(),
    }
}

pub fn plan_interaction_corpse_description(
    actor_kind: u8,
    actor_subtype: u8,
    resolved_actor_name: &str,
) -> InteractionCorpseDescriptionPlan {
    let mut description = String::from(resolved_actor_name);
    description.push_str(INTERACTION_CORPSE_DESCRIPTION_SUFFIX);

    InteractionCorpseDescriptionPlan {
        actor_kind,
        actor_subtype,
        resolved_actor_name: resolved_actor_name.to_owned(),
        suffix: INTERACTION_CORPSE_DESCRIPTION_SUFFIX,
        description,
    }
}

pub const fn plan_interaction_description_prelude(
    actor: InteractionDescriptionActorState,
    custom_description_effect: Option<InteractionCustomDescriptionEffect>,
    illusion_disguise_effect_record_index: Option<usize>,
    current_actor_has_illusion_revealing_sight: bool,
) -> InteractionDescriptionPreludePlan {
    if let Some(custom_effect) = custom_description_effect {
        return InteractionDescriptionPreludePlan {
            checked_custom_description_effect_code: INTERACTION_CUSTOM_DESCRIPTION_EFFECT_CODE,
            checked_illusion_disguise_effect_code: None,
            checked_revealing_sight_effect_code: None,
            text_source: InteractionDescriptionTextSource::CustomDescriptionEffect {
                effect_record_index: custom_effect.effect_record_index,
                table_index_word_12: custom_effect.table_index_word_12,
            },
            message: None,
            illusion_removal_call: None,
            aux_dirty_position: None,
            display_glyph_plan: None,
            falls_through_to_normal_description: false,
        };
    }

    let Some(illusion_effect_record_index) = illusion_disguise_effect_record_index else {
        return InteractionDescriptionPreludePlan {
            checked_custom_description_effect_code: INTERACTION_CUSTOM_DESCRIPTION_EFFECT_CODE,
            checked_illusion_disguise_effect_code: Some(INTERACTION_ILLUSION_DISGUISE_EFFECT_CODE),
            checked_revealing_sight_effect_code: None,
            text_source: InteractionDescriptionTextSource::NormalDescription,
            message: None,
            illusion_removal_call: None,
            aux_dirty_position: None,
            display_glyph_plan: None,
            falls_through_to_normal_description: true,
        };
    };

    if !current_actor_has_illusion_revealing_sight {
        return InteractionDescriptionPreludePlan {
            checked_custom_description_effect_code: INTERACTION_CUSTOM_DESCRIPTION_EFFECT_CODE,
            checked_illusion_disguise_effect_code: Some(INTERACTION_ILLUSION_DISGUISE_EFFECT_CODE),
            checked_revealing_sight_effect_code: Some(
                INTERACTION_ILLUSION_REVEALING_SIGHT_EFFECT_CODE,
            ),
            text_source: InteractionDescriptionTextSource::IllusionDisguisedTownsperson,
            message: None,
            illusion_removal_call: None,
            aux_dirty_position: None,
            display_glyph_plan: None,
            falls_through_to_normal_description: false,
        };
    }

    InteractionDescriptionPreludePlan {
        checked_custom_description_effect_code: INTERACTION_CUSTOM_DESCRIPTION_EFFECT_CODE,
        checked_illusion_disguise_effect_code: Some(INTERACTION_ILLUSION_DISGUISE_EFFECT_CODE),
        checked_revealing_sight_effect_code: Some(INTERACTION_ILLUSION_REVEALING_SIGHT_EFFECT_CODE),
        text_source: InteractionDescriptionTextSource::NormalDescription,
        message: Some(InteractionDescriptionMessage::PlayerSeesThroughIllusion),
        illusion_removal_call: Some(InteractionDescriptionCall::RemoveIllusionDisguise {
            actor_record_index: actor.actor_record_index,
            illusion_effect_record_index,
        }),
        aux_dirty_position: Some(actor.position),
        display_glyph_plan: Some(plan_interaction_display_glyph(
            actor.actor_kind,
            actor.actor_subtype,
            actor.display_glyph,
        )),
        falls_through_to_normal_description: true,
    }
}

pub fn running_away_fear_effect<F>(
    affected_actor_record_index: usize,
    triggering_effect_record_index: usize,
    triggering_effect_word_12: u16,
    affected_actor_is_current_actor: bool,
    affected_actor_visible_to_current_actor: bool,
    direction_away_from_caster: Option<Direction>,
    mut fallback_direction_roll_1_to_9: F,
) -> RunningAwayFearOutcome
where
    F: FnMut() -> u16,
{
    let (direction_source, rejected_center_direction_rolls, selected_direction) =
        match direction_away_from_caster {
            Some(direction) => (RunningAwayFearDirectionSource::AwayFromCaster, 0, direction),
            None => {
                let mut rejected_center_direction_rolls = 0;
                loop {
                    let direction_roll = fallback_direction_roll_1_to_9();
                    if direction_roll == RANDOM_MOVE_CENTER_KEYPAD_ROLL {
                        rejected_center_direction_rolls += 1;
                        continue;
                    }

                    let direction = keypad_direction_roll(direction_roll)
                        .expect("DOS running-away fallback roll must be in 1..=9 and not 5");
                    break (
                        RunningAwayFearDirectionSource::RandomFallback,
                        rejected_center_direction_rolls,
                        direction,
                    );
                }
            }
        };

    let child_effect = SpawnEffectSpec {
        word_08: RUNNING_AWAY_FEAR_CHILD_WORD_08,
        word_0a: RUNNING_AWAY_FEAR_CHILD_CALLBACK_SELECTOR,
        word_0e: RUNNING_AWAY_FEAR_CHILD_EFFECT_CODE,
        word_10: triggering_effect_word_12,
        word_12: selected_direction.keypad() as u16,
    };
    let visible_monster_message =
        !affected_actor_is_current_actor && affected_actor_visible_to_current_actor;

    RunningAwayFearOutcome {
        direction_source,
        rejected_center_direction_rolls,
        selected_direction,
        control_call: RunningAwayFearControlCall::ResetMonsterControlFlags {
            affected_actor_record_index,
            control_mode: RUNNING_AWAY_FEAR_CONTROL_MODE,
        },
        child_effect_call: RunningAwayFearChildEffectCall::AttachRunningAwayChild {
            affected_actor_record_index,
            triggering_effect_record_index,
            child_effect,
        },
        monster_name_call: visible_monster_message.then_some(
            RunningAwayFearMonsterNameCall::ResolveMonsterName {
                affected_actor_record_index,
            },
        ),
        message: if affected_actor_is_current_actor {
            Some(RunningAwayFearMessage::YouAreRunningAway)
        } else {
            visible_monster_message.then_some(RunningAwayFearMessage::MonsterRunsAway)
        },
        dos_return: 1,
    }
}

pub fn running_away_status_effect(
    affected_actor_record_index: usize,
    running_away_effect_record_index: usize,
    running_direction: Direction,
    recovery_roll_1_to_10: u16,
    affected_actor_is_current_actor: bool,
    affected_actor_visible_to_current_actor: bool,
    current_actor_screen_check_nonzero: bool,
    affected_actor_position: TracePoint,
    affected_actor_display_glyph_byte_2e: u8,
) -> RunningAwayStatusOutcome {
    let movement_call = RunningAwayStatusMovementCall::MoveActorInDirection {
        affected_actor_record_index,
        direction: running_direction,
    };

    if recovery_roll_1_to_10 < RUNNING_AWAY_STATUS_RECOVERY_MAX_EXCLUSIVE {
        return RunningAwayStatusOutcome {
            movement_call,
            recovery_roll_1_to_10,
            removal_call: Some(RunningAwayStatusRemovalCall::RemoveRunningAwayStatus {
                affected_actor_record_index,
                running_away_effect_record_index,
            }),
            monster_name_call: (!affected_actor_is_current_actor
                && affected_actor_visible_to_current_actor)
                .then_some(RunningAwayStatusMonsterNameCall::ResolveMonsterName {
                    affected_actor_record_index,
                }),
            current_actor_screen_check_call: None,
            current_actor_trail_render_call: None,
            current_actor_display_refresh_call: None,
            message: if affected_actor_is_current_actor {
                Some(RunningAwayStatusMessage::YouAreMoreInControlOfYourFeet)
            } else {
                affected_actor_visible_to_current_actor
                    .then_some(RunningAwayStatusMessage::MonsterRegainedControlOfFeet)
            },
            dos_return: 1,
        };
    }

    let current_actor_screen_check_call = affected_actor_is_current_actor.then_some(
        RunningAwayStatusCurrentActorCall::CheckCurrentActorScreenState {
            affected_actor_record_index,
        },
    );
    let current_actor_trail_render_call = (affected_actor_is_current_actor
        && !current_actor_screen_check_nonzero)
        .then_some(RunningAwayStatusCurrentActorCall::RenderRunningAwayTrail {
            position: affected_actor_position,
            direction: running_direction,
            render_mode: RUNNING_AWAY_STATUS_TRAIL_RENDER_MODE,
            display_glyph_byte_2e: affected_actor_display_glyph_byte_2e,
        });
    let current_actor_display_refresh_call = affected_actor_is_current_actor.then_some(
        RunningAwayStatusCurrentActorCall::RefreshCurrentActorDisplay {
            affected_actor_record_index,
        },
    );

    RunningAwayStatusOutcome {
        movement_call,
        recovery_roll_1_to_10,
        removal_call: None,
        monster_name_call: None,
        current_actor_screen_check_call,
        current_actor_trail_render_call,
        current_actor_display_refresh_call,
        message: affected_actor_is_current_actor
            .then_some(RunningAwayStatusMessage::YouAreStillRunningAway),
        dos_return: 1,
    }
}

pub const fn deity_protection_gate_matches(
    protection_band: DeityProtectionBand,
    checked_actor_deity_index_byte_2f: u8,
) -> bool {
    match protection_band {
        DeityProtectionBand::ProtectFromEvil => {
            checked_actor_deity_index_byte_2f >= PROTECT_FROM_EVIL_MIN_DEITY_INDEX_BYTE_2F
        }
        DeityProtectionBand::ProtectFromGood => {
            checked_actor_deity_index_byte_2f <= PROTECT_FROM_GOOD_MAX_DEITY_INDEX_BYTE_2F
        }
    }
}

pub fn deity_protection_score_effect(
    protection_band: DeityProtectionBand,
    checked_actor_deity_index_byte_2f: u8,
    affected_actor_is_current_actor: bool,
    protection_score_bonus_word_12: u16,
    current_effect_score: i16,
) -> DeityProtectionScoreOutcome {
    let deity_gate_matched =
        deity_protection_gate_matches(protection_band, checked_actor_deity_index_byte_2f);
    let adjusted_effect_score = if deity_gate_matched {
        current_effect_score.wrapping_add(protection_score_bonus_word_12 as i16)
    } else {
        current_effect_score
    };

    DeityProtectionScoreOutcome {
        protection_band,
        deity_gate_matched,
        message: (deity_gate_matched && affected_actor_is_current_actor)
            .then_some(DeityProtectionMessage::PlayerFeelsProtected),
        adjusted_effect_score,
    }
}

pub fn protect_from_evil_deity_band_score_effect(
    checked_actor_deity_index_byte_2f: u8,
    affected_actor_is_current_actor: bool,
    protection_score_bonus_word_12: u16,
    current_effect_score: i16,
) -> DeityProtectionScoreOutcome {
    deity_protection_score_effect(
        DeityProtectionBand::ProtectFromEvil,
        checked_actor_deity_index_byte_2f,
        affected_actor_is_current_actor,
        protection_score_bonus_word_12,
        current_effect_score,
    )
}

pub fn protect_from_good_deity_band_score_effect(
    checked_actor_deity_index_byte_2f: u8,
    affected_actor_is_current_actor: bool,
    protection_score_bonus_word_12: u16,
    current_effect_score: i16,
) -> DeityProtectionScoreOutcome {
    deity_protection_score_effect(
        DeityProtectionBand::ProtectFromGood,
        checked_actor_deity_index_byte_2f,
        affected_actor_is_current_actor,
        protection_score_bonus_word_12,
        current_effect_score,
    )
}

pub const fn light_darkness_expire_message_for_effect_kind(
    effect_word_08: u16,
) -> LightDarknessExpireMessage {
    match effect_word_08 {
        LIGHT_SOURCE_EFFECT_WORD_08 => LightDarknessExpireMessage::LightFromActorGoesOut,
        DARKNESS_SOURCE_EFFECT_WORD_08 => LightDarknessExpireMessage::DarknessFromActorGoesOut,
        _ => LightDarknessExpireMessage::ActorSourceGoesOut,
    }
}

pub fn expire_light_or_darkness_source_effect(
    source: Option<LightDarknessSourceActorState>,
    effect: LightDarknessTriggeringEffectState,
    source_tile_visible_to_current_actor: bool,
) -> LightDarknessExpireOutcome {
    let Some(source) = source else {
        return LightDarknessExpireOutcome {
            skip_reason: Some(LightDarknessExpireSkipReason::NullSourceRecord),
            visibility_call: None,
            source_name_call: None,
            message: None,
            expire_call: None,
            dos_return: 1,
        };
    };

    if source.status_word_10 == LIGHT_DARKNESS_SOURCE_ACTOR_STATUS_WORD_10_SENTINEL {
        return LightDarknessExpireOutcome {
            skip_reason: Some(LightDarknessExpireSkipReason::SourceActorStatusWord10Sentinel),
            visibility_call: None,
            source_name_call: None,
            message: None,
            expire_call: None,
            dos_return: 1,
        };
    }

    if effect.state_flags_word_0c == LIGHT_DARKNESS_TRIGGERING_EFFECT_STATE_WORD_0C_SENTINEL {
        return LightDarknessExpireOutcome {
            skip_reason: Some(LightDarknessExpireSkipReason::TriggeringEffectStateWord0cSentinel),
            visibility_call: None,
            source_name_call: None,
            message: None,
            expire_call: None,
            dos_return: 1,
        };
    }

    if source.effect_tile_x_byte_0d == 0 || source.effect_tile_y_byte_0e == 0 {
        return LightDarknessExpireOutcome {
            skip_reason: Some(LightDarknessExpireSkipReason::MissingSourceActorEffectTile),
            visibility_call: None,
            source_name_call: None,
            message: None,
            expire_call: None,
            dos_return: 1,
        };
    }

    let source_effect_tile = TracePoint {
        x: i16::from(source.effect_tile_x_byte_0d),
        y: i16::from(source.effect_tile_y_byte_0e),
    };
    let visibility_call =
        Some(LightDarknessExpireCall::CheckCurrentActorCanSeeSourceTile { source_effect_tile });
    let source_name_call = source_tile_visible_to_current_actor.then_some(
        LightDarknessExpireCall::ResolveSourceActorName {
            source_record_index: source.record_index,
        },
    );
    let message = source_tile_visible_to_current_actor.then_some(
        light_darkness_expire_message_for_effect_kind(effect.effect_id_word_08),
    );

    LightDarknessExpireOutcome {
        skip_reason: None,
        visibility_call,
        source_name_call,
        message,
        expire_call: Some(LightDarknessExpireCall::ExpireActorEffect {
            source_record_index: source.record_index,
            effect_record_index: effect.record_index,
        }),
        dos_return: 1,
    }
}

const fn free_tamed_monster_skip_outcome(
    skip_reason: FreeTamedMonsterSkipReason,
) -> FreeTamedMonsterOutcome {
    FreeTamedMonsterOutcome {
        skip_reason: Some(skip_reason),
        control_call: None,
        cleared_tamed_target_links: false,
        message: None,
        child_effect_lookup_calls: Vec::new(),
        child_effect_removal_calls: Vec::new(),
        aux_dirty_call: None,
        dos_return: 1,
    }
}

/// Adventure-effect callback selector 147 at `254c:0624`.
pub fn release_tamed_monster_effect(
    source: FreeTamedMonsterSourceActorState,
    target_links: &mut TamedMonsterTargetLinks,
    triggering_effect: Option<FreeTamedMonsterTriggeringEffectState>,
    child_effect_matches: &FreeTamedMonsterChildEffectMatches,
) -> FreeTamedMonsterOutcome {
    if source.flags_2d & RECORD_FLAG_DISABLED != 0 {
        return free_tamed_monster_skip_outcome(FreeTamedMonsterSkipReason::SourceActorDisabled);
    }

    if target_links.pending_target_record_index.is_none() {
        return free_tamed_monster_skip_outcome(FreeTamedMonsterSkipReason::NoTamedTargetPointer);
    }

    if triggering_effect.is_some_and(|effect| {
        effect.state_flags_word_0c == FREE_TAMED_MONSTER_TRIGGERING_EFFECT_STATE_WORD_0C_SENTINEL
    }) {
        return free_tamed_monster_skip_outcome(
            FreeTamedMonsterSkipReason::TriggeringEffectStateWord0cSentinel,
        );
    }

    let control_call = FreeTamedMonsterCall::ResetMonsterControlFlags {
        tamed_actor_record_index: source.record_index,
        control_mode: FREE_TAMED_MONSTER_CONTROL_FLAGS_MODE,
    };

    target_links.pending_target_record_index = None;
    target_links.active_target_record_index = None;

    let mut child_effect_lookup_calls = Vec::new();
    let mut child_effect_removal_calls = Vec::new();

    child_effect_lookup_calls.push(FreeTamedMonsterCall::FindTamedChildEffect {
        child_effect_word_08: TAMED_MONSTER_FOLLOW_CHILD_EFFECT_WORD_08,
    });
    if let Some(child_effect_record_index) = child_effect_matches.follow_effect_record_index {
        child_effect_removal_calls.push(FreeTamedMonsterCall::RemoveTamedChildEffect {
            tamed_actor_record_index: source.record_index,
            child_effect_record_index,
            child_effect_word_08: TAMED_MONSTER_FOLLOW_CHILD_EFFECT_WORD_08,
        });
    }

    child_effect_lookup_calls.push(FreeTamedMonsterCall::FindTamedChildEffect {
        child_effect_word_08: TAMED_MONSTER_STANDOFF_CHILD_EFFECT_WORD_08,
    });
    if let Some(child_effect_record_index) = child_effect_matches.standoff_effect_record_index {
        child_effect_removal_calls.push(FreeTamedMonsterCall::RemoveTamedChildEffect {
            tamed_actor_record_index: source.record_index,
            child_effect_record_index,
            child_effect_word_08: TAMED_MONSTER_STANDOFF_CHILD_EFFECT_WORD_08,
        });
    }

    for child_effect_record_index in &child_effect_matches.targeting_effect_record_indices {
        child_effect_lookup_calls.push(FreeTamedMonsterCall::FindTamedChildEffect {
            child_effect_word_08: TAMED_MONSTER_TARGETING_CHILD_EFFECT_WORD_08,
        });
        child_effect_removal_calls.push(FreeTamedMonsterCall::RemoveTamedChildEffect {
            tamed_actor_record_index: source.record_index,
            child_effect_record_index: *child_effect_record_index,
            child_effect_word_08: TAMED_MONSTER_TARGETING_CHILD_EFFECT_WORD_08,
        });
    }
    child_effect_lookup_calls.push(FreeTamedMonsterCall::FindTamedChildEffect {
        child_effect_word_08: TAMED_MONSTER_TARGETING_CHILD_EFFECT_WORD_08,
    });

    FreeTamedMonsterOutcome {
        skip_reason: None,
        control_call: Some(control_call),
        cleared_tamed_target_links: true,
        message: Some(FreeTamedMonsterMessage::ItIsFreed),
        child_effect_lookup_calls,
        child_effect_removal_calls,
        aux_dirty_call: Some(FreeTamedMonsterCall::MarkTamedActorAuxTileDirty {
            position: source.map_position_byte_2b_2c,
            aux_flag_mask: AUX_FLAG_01,
        }),
        dos_return: 1,
    }
}

fn tamed_monster_follow_random_step_outcome(
    calls: &mut Vec<TamedMonsterFollowCall>,
    source_record_index: usize,
    action: TamedMonsterFollowAction,
) -> TamedMonsterFollowOutcome {
    calls.push(TamedMonsterFollowCall::FinishTamedMonsterTurnUpkeep {
        tamed_actor_record_index: source_record_index,
    });
    TamedMonsterFollowOutcome {
        action,
        calls: std::mem::take(calls),
        messages: Vec::new(),
        dos_return: 1,
    }
}

fn tamed_monster_follow_directional_step_outcome(
    calls: &mut Vec<TamedMonsterFollowCall>,
    source_record_index: usize,
    relation: TamedMonsterStandoffRelation,
    delta: TracePoint,
) -> TamedMonsterFollowOutcome {
    calls.push(TamedMonsterFollowCall::ComputeStandoffDirection { delta });
    if let Some(direction) = Direction::from_delta(delta.x, delta.y) {
        calls.push(TamedMonsterFollowCall::MoveTamedMonsterDirection {
            tamed_actor_record_index: source_record_index,
            direction,
        });
        TamedMonsterFollowOutcome {
            action: TamedMonsterFollowAction::DirectionalStep {
                relation,
                direction,
            },
            calls: std::mem::take(calls),
            messages: Vec::new(),
            dos_return: 1,
        }
    } else {
        tamed_monster_follow_random_step_outcome(
            calls,
            source_record_index,
            TamedMonsterFollowAction::RandomStep,
        )
    }
}

fn tamed_monster_follow_standoff_outcome(
    calls: &mut Vec<TamedMonsterFollowCall>,
    source: TamedMonsterFollowSourceActorState,
    effect: TamedMonsterFollowEffectState,
) -> TamedMonsterFollowOutcome {
    let toward_master_delta = TracePoint::new(
        source
            .master_map_position_byte_2b_2c
            .x
            .wrapping_sub(source.map_position_byte_2b_2c.x),
        source
            .master_map_position_byte_2b_2c
            .y
            .wrapping_sub(source.map_position_byte_2b_2c.y),
    );
    let abs_delta_x = toward_master_delta.x.wrapping_abs();
    let abs_delta_y = toward_master_delta.y.wrapping_abs();
    let standoff_distance = effect.standoff_distance_word_12;

    if abs_delta_x > standoff_distance || abs_delta_y > standoff_distance {
        return tamed_monster_follow_directional_step_outcome(
            calls,
            source.record_index,
            TamedMonsterStandoffRelation::TowardMaster,
            toward_master_delta,
        );
    }

    if abs_delta_x < standoff_distance || abs_delta_y < standoff_distance {
        return tamed_monster_follow_directional_step_outcome(
            calls,
            source.record_index,
            TamedMonsterStandoffRelation::AwayFromMaster,
            TracePoint::new(
                toward_master_delta.x.wrapping_neg(),
                toward_master_delta.y.wrapping_neg(),
            ),
        );
    }

    tamed_monster_follow_random_step_outcome(
        calls,
        source.record_index,
        TamedMonsterFollowAction::RandomStep,
    )
}

/// Adventure-effect callback selector 148 at `254c:0755`.
pub fn tamed_monster_follow_standoff_effect(
    source: TamedMonsterFollowSourceActorState,
    target_links: &mut TamedMonsterTargetLinks,
    effect: TamedMonsterFollowEffectState,
    context: TamedMonsterFollowContext,
) -> TamedMonsterFollowOutcome {
    let mut calls = vec![TamedMonsterFollowCall::FindSilenceChildEffect {
        child_effect_word_08: TAMED_MONSTER_SILENCE_CHILD_EFFECT_WORD_08,
    }];

    if context.silence_child_effect_found {
        calls.push(TamedMonsterFollowCall::CheckSilencedTamedMonsterCanAct {
            tamed_actor_record_index: source.record_index,
        });
        if !context.silence_gate_allows_action {
            return tamed_monster_follow_random_step_outcome(
                &mut calls,
                source.record_index,
                TamedMonsterFollowAction::RandomStep,
            );
        }
    }

    let distance_x = abs_delta(
        source.map_position_byte_2b_2c.x,
        source.master_map_position_byte_2b_2c.x,
    );
    let distance_y = abs_delta(
        source.map_position_byte_2b_2c.y,
        source.master_map_position_byte_2b_2c.y,
    );
    if distance_x * distance_x + distance_y * distance_y
        > TAMED_MONSTER_TOO_FAR_DISTANCE_SQUARED_LIMIT
    {
        calls.push(TamedMonsterFollowCall::ReleaseTamedMonster {
            tamed_actor_record_index: source.record_index,
            follow_effect_record_index: effect.record_index,
        });
        return tamed_monster_follow_random_step_outcome(
            &mut calls,
            source.record_index,
            TamedMonsterFollowAction::ReleasedTooFar,
        );
    }

    if source.flags_2d & TAMED_MONSTER_FOLLOW_FLAG_2D == 0 {
        return tamed_monster_follow_random_step_outcome(
            &mut calls,
            source.record_index,
            TamedMonsterFollowAction::RandomStep,
        );
    }

    if let Some(active_target_record_index) = target_links.active_target_record_index {
        calls.push(TamedMonsterFollowCall::ReviewActiveCombatTarget {
            tamed_actor_record_index: source.record_index,
            active_target_record_index,
        });
        if context.active_target_is_disabled {
            target_links.active_target_record_index = None;
        }

        if target_links.active_target_record_index.is_some() {
            return TamedMonsterFollowOutcome {
                action: TamedMonsterFollowAction::KeepsActiveCombatTarget,
                calls,
                messages: Vec::new(),
                dos_return: 1,
            };
        }

        calls.push(
            TamedMonsterFollowCall::CheckCurrentActorCanSeeTamedMonster {
                current_actor_position: context.current_actor.map_position_byte_2b_2c,
                tamed_actor_position: source.map_position_byte_2b_2c,
            },
        );
        if !context.current_actor_can_see_tamed_monster
            || source.magic_energy_recovery_rate < TAMED_MONSTER_NEEDS_TARGET_MAGIC_RECOVERY_MIN
        {
            return TamedMonsterFollowOutcome {
                action: TamedMonsterFollowAction::NoMovement,
                calls,
                messages: Vec::new(),
                dos_return: 1,
            };
        }

        calls.push(TamedMonsterFollowCall::ResolveTamedMonsterName {
            tamed_actor_record_index: source.record_index,
        });
        calls.push(TamedMonsterFollowCall::RefreshCurrentActorDisplay {
            current_actor_record_index: context.current_actor.record_index,
        });
        calls.push(TamedMonsterFollowCall::PromptForTamedMonsterTarget {
            current_actor_record_index: context.current_actor.record_index,
        });

        let mut messages = vec![TamedMonsterFollowMessage::TamedMonsterYellsNeedsTarget];
        match context.target_selection_result {
            TamedMonsterTargetSelectionResult::Cancelled => TamedMonsterFollowOutcome {
                action: TamedMonsterFollowAction::ClearedRejectedTargetSelection,
                calls,
                messages,
                dos_return: 1,
            },
            TamedMonsterTargetSelectionResult::EmptyTile => {
                messages.push(TamedMonsterFollowMessage::CantSeeEmBoss);
                TamedMonsterFollowOutcome {
                    action: TamedMonsterFollowAction::NoMovement,
                    calls,
                    messages,
                    dos_return: 1,
                }
            }
            TamedMonsterTargetSelectionResult::Actor { record_index }
                if record_index == context.current_actor.record_index
                    || record_index == source.record_index =>
            {
                TamedMonsterFollowOutcome {
                    action: TamedMonsterFollowAction::ClearedRejectedTargetSelection,
                    calls,
                    messages,
                    dos_return: 1,
                }
            }
            TamedMonsterTargetSelectionResult::Actor { record_index } => {
                target_links.active_target_record_index = Some(record_index);
                TamedMonsterFollowOutcome {
                    action: TamedMonsterFollowAction::SelectedNewCombatTarget {
                        target_record_index: record_index,
                    },
                    calls,
                    messages,
                    dos_return: 1,
                }
            }
        }
    } else {
        tamed_monster_follow_standoff_outcome(&mut calls, source, effect)
    }
}

pub const fn magic_energy_restore_quotient(
    max_magic_energy_byte_12: u8,
    effect_magnitude_word_12: u16,
) -> i16 {
    let product_low_word = (max_magic_energy_byte_12 as u16).wrapping_mul(effect_magnitude_word_12);
    (product_low_word as i16) / MAGIC_ENERGY_RESTORE_DIVISOR
}

pub fn restore_magic_energy_from_effect_magnitude(
    magic_energy_pool: &mut MagicEnergyPool,
    effect_magnitude_word_12: u16,
    source_is_current_actor: bool,
) -> MagicEnergyRestoreOutcome {
    let scaled_restore_signed_quotient = magic_energy_restore_quotient(
        magic_energy_pool.max_magic_energy_byte_12,
        effect_magnitude_word_12,
    );
    let applied_restore_byte = scaled_restore_signed_quotient as u8;
    let restored_current = magic_energy_pool
        .current_magic_energy_byte_13
        .wrapping_add(applied_restore_byte);
    magic_energy_pool.current_magic_energy_byte_13 =
        if restored_current > magic_energy_pool.max_magic_energy_byte_12 {
            magic_energy_pool.max_magic_energy_byte_12
        } else {
            restored_current
        };

    MagicEnergyRestoreOutcome {
        scaled_restore_signed_quotient,
        applied_restore_byte,
        message: source_is_current_actor
            .then_some(MagicEnergyRestoreMessage::PlayerMagicalEnergiesSwell),
        dos_return: 0,
    }
}

pub fn fade_matching_magic_aura_effect(
    source_record_index: usize,
    source_effect_head_14: Option<usize>,
    effect_records: &[SpawnChildRecord],
    triggering_effect_word_12: u16,
) -> MagicAuraFadeOutcome {
    let mut cursor = source_effect_head_14;

    while let Some(effect_index) = cursor {
        let Some(effect) = effect_records.get(effect_index) else {
            break;
        };

        if effect.word_08 & MAGIC_AURA_EFFECT_WORD_08_FLAG != 0
            && (effect.word_12 as i16) <= (triggering_effect_word_12 as i16)
        {
            return MagicAuraFadeOutcome {
                matched_aura_effect_record_index: Some(effect_index),
                fade_call: Some(MagicAuraFadeCall::RemoveMagicAura {
                    source_record_index,
                    aura_effect_record_index: effect_index,
                }),
                message: Some(MagicAuraFadeMessage::MagicalAuraFadesAway),
                dos_return: 1,
            };
        }

        cursor = effect.next;
    }

    MagicAuraFadeOutcome {
        matched_aura_effect_record_index: None,
        fade_call: None,
        message: None,
        dos_return: 1,
    }
}

pub const fn timed_status_decay_amount(effect_word_12: u16) -> i16 {
    (effect_word_12 as i16) / TIMED_STATUS_DECAY_DIVISOR
}

pub fn decay_timed_status_effect(
    source_record_index: usize,
    effect_word_12: &mut u16,
) -> TimedStatusDecayOutcome {
    let signed_decay_amount = timed_status_decay_amount(*effect_word_12);
    *effect_word_12 = effect_word_12.wrapping_sub(signed_decay_amount as u16);
    let expiration_call =
        ((*effect_word_12 as i16) <= 0).then_some(TimedStatusDecayCall::RemoveSourceRecord {
            source_record_index,
        });

    TimedStatusDecayOutcome {
        signed_decay_amount,
        remaining_effect_word_12: *effect_word_12,
        expiration_call,
        dos_return: 1,
    }
}

pub fn clear_blindness_status_effect(
    source_flags_30: &mut u8,
    source_is_current_actor: bool,
) -> ClearBlindnessStatusOutcome {
    if *source_flags_30 & ADVENTURE_RECORD_FLAG_BLINDNESS != 0 {
        *source_flags_30 &= !ADVENTURE_RECORD_FLAG_BLINDNESS;
        ClearBlindnessStatusOutcome {
            message: if source_is_current_actor {
                ClearBlindnessStatusMessage::PlayerCanSeeAgain
            } else {
                ClearBlindnessStatusMessage::MonsterCanSeeAgain
            },
            cleared_blindness: true,
            dos_return: 1,
        }
    } else {
        ClearBlindnessStatusOutcome {
            message: if source_is_current_actor {
                ClearBlindnessStatusMessage::PlayerWasNotBlind
            } else {
                ClearBlindnessStatusMessage::MonsterWasNotBlind
            },
            cleared_blindness: false,
            dos_return: 0,
        }
    }
}

pub const fn trap_door_near_miss_effect() -> TrapDoorNearMissOutcome {
    TrapDoorNearMissOutcome {
        sound_selector: TRAP_DOOR_NEAR_MISS_SOUND_SELECTOR,
        message: TrapDoorNearMissMessage::YouAlmostFallThroughTrapDoor,
        dos_return: 1,
    }
}

pub const fn dungeon_depth_line_of_sight_base_score(dungeon_depth: i16) -> i16 {
    if dungeon_depth < 7 {
        0x64
    } else if dungeon_depth < 0x0c {
        0x4b
    } else if dungeon_depth < 0x11 {
        0x32
    } else {
        0x19
    }
}

pub fn map_tile_line_of_sight_score(
    dungeon_depth: i16,
    word4_records: &[MapTileWord4FeatureRecord],
    word4_head: Option<usize>,
) -> i16 {
    let mut score = 0i16;
    let mut cursor = word4_head;

    while let Some(index) = cursor {
        let Some(record) = word4_records.get(index) else {
            break;
        };

        if record.feature_id_word_08 == MAP_TILE_LINE_OF_SIGHT_BONUS_FEATURE_ID {
            score = score.wrapping_add(record.line_of_sight_score_bonus_word_12);
            break;
        }

        cursor = record.next;
    }

    score.wrapping_add(dungeon_depth_line_of_sight_base_score(dungeon_depth))
}

pub const fn tile_word6_allows_intermediate_trace(word6: u16) -> bool {
    word6 != TILE_WORD6_BLOCKED_3 && word6 != TILE_WORD6_BLOCKED_8
}

pub fn tile_allows_basic_intermediate_trace(position: TracePoint, tile: TileCell) -> bool {
    position.is_in_intermediate_trace_bounds() && tile_word6_allows_intermediate_trace(tile.word6)
}

pub fn tile_allows_strict_intermediate_trace(
    position: TracePoint,
    tile: TileCell,
    records: &[TraceListRecord],
    word0_head: Option<usize>,
) -> bool {
    tile_allows_basic_intermediate_trace(position, tile)
        && tile.word2 == 0
        && (tile.word0 == 0
            || !trace_list_has_child_record_kind(records, word0_head, TRACE_BLOCKER_MARKER_ID))
}

pub const fn direction_delta(direction: Direction) -> TracePoint {
    let delta = direction.map_delta();
    TracePoint::new(delta.dx, delta.dy)
}

pub fn directional_neighbor_word6_matches<F>(
    origin: TracePoint,
    direction: Direction,
    supplied_word6: u16,
    mut tile_at: F,
) -> bool
where
    F: FnMut(TracePoint) -> Option<TileCell>,
{
    let delta = direction_delta(direction);
    let forward_strip = [
        offset_trace_point(origin, -1, delta.y),
        offset_trace_point(origin, 0, delta.y),
        offset_trace_point(origin, 1, delta.y),
    ];
    let side_strip = [
        offset_trace_point(origin, delta.x, -1),
        offset_trace_point(origin, delta.x, 0),
        offset_trace_point(origin, delta.x, 1),
    ];

    match direction {
        Direction::DownLeft | Direction::DownRight | Direction::UpLeft | Direction::UpRight => {
            strip_has_word6(&forward_strip, supplied_word6, &mut tile_at)
                || strip_has_word6(&forward_strip, TILE_WORD6_BLOCKED_8, &mut tile_at)
                || strip_has_word6(&side_strip, supplied_word6, &mut tile_at)
                || strip_has_word6(&side_strip, TILE_WORD6_BLOCKED_8, &mut tile_at)
        }
        Direction::Down | Direction::Up => {
            strip_has_word6(&forward_strip, supplied_word6, &mut tile_at)
                || strip_has_word6(&forward_strip, TILE_WORD6_BLOCKED_8, &mut tile_at)
        }
        Direction::Left | Direction::Right => {
            strip_has_word6(&side_strip, supplied_word6, &mut tile_at)
                || strip_has_word6(&side_strip, TILE_WORD6_BLOCKED_8, &mut tile_at)
        }
    }
}

pub fn trace_list_contains_record_kind(
    records: &[TraceListRecord],
    head: Option<usize>,
    value: u16,
) -> bool {
    let mut cursor = head;
    while let Some(index) = cursor {
        let Some(record) = records.get(index) else {
            return false;
        };

        if record.word_08 == value {
            return true;
        }

        cursor = record.next;
    }

    false
}

pub fn trace_list_has_child_record_kind(
    records: &[TraceListRecord],
    head: Option<usize>,
    value: u16,
) -> bool {
    let mut cursor = head;
    while let Some(index) = cursor {
        let Some(record) = records.get(index) else {
            return false;
        };

        if trace_list_contains_record_kind(records, record.child_head_14, value) {
            return true;
        }

        cursor = record.next;
    }

    false
}

pub fn object_lists_allow_intermediate_trace(
    records: &[TraceListRecord],
    word0_head: Option<usize>,
    word4_head: Option<usize>,
) -> bool {
    !trace_list_has_child_record_kind(records, word0_head, TRACE_BLOCKER_MARKER_ID)
        && !trace_list_contains_record_kind(records, word4_head, TRACE_BLOCKER_MARKER_ID)
}

/// Translation of actor-placement passability `0xcac0`: in intermediate-trace
/// bounds, terrain not `3`/`8`, empty `word2`, and no `0x45c` marker in any
/// word0-chain child's list. Matches [`tile_allows_strict_intermediate_trace`].
pub fn actor_placement_tile_passable(
    position: TracePoint,
    tile: TileCell,
    records: &[TraceListRecord],
    word0_head: Option<usize>,
) -> bool {
    tile_allows_strict_intermediate_trace(position, tile, records, word0_head)
}

/// Translation of LOS/blocker passability `0xcc06`: in intermediate-trace
/// bounds, terrain not `3`/`8`, no `0x45c` in word0 children's lists, and no
/// `0x45c` on the word4 feature chain. Does not require empty `word2`.
pub fn los_tile_passable(
    position: TracePoint,
    tile: TileCell,
    records: &[TraceListRecord],
    word0_head: Option<usize>,
    word4_head: Option<usize>,
) -> bool {
    tile_allows_basic_intermediate_trace(position, tile)
        && object_lists_allow_intermediate_trace(records, word0_head, word4_head)
}

pub fn word0_child_trace_blocker_without_exception(
    records: &[TraceListRecord],
    word0_head: Option<usize>,
) -> bool {
    let mut cursor = word0_head;
    while let Some(index) = cursor {
        let Some(record) = records.get(index) else {
            return false;
        };

        let child_head = record.child_head_14;
        if trace_list_contains_record_kind(records, child_head, TRACE_BLOCKER_MARKER_ID)
            && !trace_list_contains_record_kind(
                records,
                child_head,
                TRACE_BLOCKER_EXCEPTION_MARKER_ID,
            )
        {
            return true;
        }

        cursor = record.next;
    }

    false
}

pub fn random_position_candidate_allowed(
    position: TracePoint,
    tile: TileCell,
    records: &[TraceListRecord],
    word0_head: Option<usize>,
) -> bool {
    position.is_playable()
        && tile.word6 == RANDOM_POSITION_TILE_WORD6
        && (tile.word0 == 0
            || !trace_list_has_child_record_kind(records, word0_head, TRACE_BLOCKER_MARKER_ID))
}

pub fn empty_random_position_candidate_allowed(
    position: TracePoint,
    tile: TileCell,
    records: &[TraceListRecord],
    word0_head: Option<usize>,
) -> bool {
    random_position_candidate_allowed(position, tile, records, word0_head) && tile.word2 == 0
}

pub fn assign_position_record(
    record: Option<&mut PositionTargetRecord>,
    position: TracePoint,
) -> Option<PlacementSideEffect> {
    let record = record?;
    record.byte_0d_x = position.x as u8;
    record.byte_0e_y = position.y as u8;

    Some(PlacementSideEffect {
        helper: PlacementHelper::AssignRecordToTileObjectChain,
        position,
    })
}

pub fn explicit_position_assignment(
    record: Option<&mut PositionTargetRecord>,
    position: TracePoint,
) -> Option<PlacementSideEffect> {
    if position.x == 0 || position.y == 0 {
        return None;
    }

    assign_position_record(record, position)
}

pub fn explicit_spawned_adventure_object_position_assignment(
    record: Option<&mut SpawnedRecord>,
    position: TracePoint,
) -> Option<PlacementSideEffect> {
    if position.x == 0 || position.y == 0 {
        return None;
    }

    let record = record?;
    record.map_x_byte_0d = position.x as u8;
    record.map_y_byte_0e = position.y as u8;

    Some(PlacementSideEffect {
        helper: PlacementHelper::AssignRecordToTileObjectChain,
        position,
    })
}

pub fn position_assignment_entry(
    record: Option<&mut PositionTargetRecord>,
    position: TracePoint,
) -> PlacementDecision {
    let Some(record) = record else {
        return PlacementDecision::Noop;
    };

    if position.x == 0 || position.y == 0 {
        return PlacementDecision::SearchRandom;
    }

    record.byte_0d_x = position.x as u8;
    record.byte_0e_y = position.y as u8;

    PlacementDecision::Place(PlacementSideEffect {
        helper: PlacementHelper::AssignRecordToTileObjectChain,
        position,
    })
}

pub fn random_position_assignment_candidate(
    record: Option<&mut PositionTargetRecord>,
    position: TracePoint,
    tile: TileCell,
    records: &[TraceListRecord],
    word0_head: Option<usize>,
) -> Option<PlacementSideEffect> {
    if !random_position_candidate_allowed(position, tile, records, word0_head) {
        return None;
    }

    assign_position_record(record, position)
}

pub fn random_position_assignment_search<I, F>(
    record: Option<&mut PositionTargetRecord>,
    candidates: I,
    records: &[TraceListRecord],
    mut tile_at: F,
) -> Option<PlacementSideEffect>
where
    I: IntoIterator<Item = TracePoint>,
    F: FnMut(TracePoint) -> Option<(TileCell, Option<usize>)>,
{
    let record = record?;

    for position in candidates {
        let Some((tile, word0_head)) = tile_at(position) else {
            continue;
        };
        if random_position_candidate_allowed(position, tile, records, word0_head) {
            return assign_position_record(Some(record), position);
        }
    }

    None
}

pub fn explicit_empty_position_placement(
    position: TracePoint,
    tile: TileCell,
) -> Option<PlacementSideEffect> {
    if position.x == 0 || position.y == 0 || tile.word2 != 0 {
        return None;
    }

    Some(PlacementSideEffect {
        helper: PlacementHelper::AssignEmptyPositionRecord,
        position,
    })
}

pub fn empty_position_assignment_entry(position: TracePoint, tile: TileCell) -> PlacementDecision {
    if position.x == 0 || position.y == 0 || tile.word2 != 0 {
        return PlacementDecision::SearchRandom;
    }

    PlacementDecision::Place(PlacementSideEffect {
        helper: PlacementHelper::AssignEmptyPositionRecord,
        position,
    })
}

pub fn empty_random_position_placement_candidate(
    position: TracePoint,
    tile: TileCell,
    records: &[TraceListRecord],
    word0_head: Option<usize>,
) -> Option<PlacementSideEffect> {
    if !empty_random_position_candidate_allowed(position, tile, records, word0_head) {
        return None;
    }

    Some(PlacementSideEffect {
        helper: PlacementHelper::AssignEmptyPositionRecord,
        position,
    })
}

pub fn empty_random_position_placement_search<I, F>(
    candidates: I,
    records: &[TraceListRecord],
    mut tile_at: F,
) -> Option<PlacementSideEffect>
where
    I: IntoIterator<Item = TracePoint>,
    F: FnMut(TracePoint) -> Option<(TileCell, Option<usize>)>,
{
    for position in candidates {
        let Some((tile, word0_head)) = tile_at(position) else {
            continue;
        };
        if empty_random_position_candidate_allowed(position, tile, records, word0_head) {
            return Some(PlacementSideEffect {
                helper: PlacementHelper::AssignEmptyPositionRecord,
                position,
            });
        }
    }

    None
}

pub fn encounter_position_search<R, A>(
    origin: TracePoint,
    mut roll_1_to_limit: R,
    mut accepts_position: A,
) -> EncounterPositionSearchOutcome
where
    R: FnMut(u16) -> u16,
    A: FnMut(TracePoint) -> bool,
{
    let mut checked_positions = vec![origin];
    if accepts_position(origin) {
        return EncounterPositionSearchOutcome {
            accepted_position: Some(origin),
            checked_positions,
            cleared_position: None,
            message: None,
            dos_return: 1,
        };
    }

    let mut radius = ENCOUNTER_POSITION_SEARCH_INITIAL_RADIUS;
    let mut retry_counter = 0;
    let mut candidate = encounter_position_search_candidate(origin, radius, &mut roll_1_to_limit);

    loop {
        checked_positions.push(candidate);
        if accepts_position(candidate) && radius < ENCOUNTER_POSITION_SEARCH_RADIUS_LIMIT_EXCLUSIVE
        {
            return EncounterPositionSearchOutcome {
                accepted_position: Some(candidate),
                checked_positions,
                cleared_position: None,
                message: None,
                dos_return: 1,
            };
        }

        if radius >= ENCOUNTER_POSITION_SEARCH_RADIUS_LIMIT_EXCLUSIVE {
            break;
        }

        if retry_counter < ENCOUNTER_POSITION_SEARCH_RANDOM_RETRIES_PER_RADIUS {
            candidate = encounter_position_search_candidate(origin, radius, &mut roll_1_to_limit);
            retry_counter += 1;
        } else {
            radius = radius.wrapping_add(ENCOUNTER_POSITION_SEARCH_RADIUS_STEP);
            retry_counter = 0;
        }
    }

    EncounterPositionSearchOutcome {
        accepted_position: None,
        checked_positions,
        cleared_position: Some(TracePoint::new(0, 0)),
        message: Some(EncounterPositionSearchMessage::NoDungeonPositionAvailable),
        dos_return: 0,
    }
}

pub fn encounter_occupant_position_search<R, O>(
    origin: TracePoint,
    mut roll_1_to_limit: R,
    mut occupant_at: O,
) -> EncounterOccupantPositionSearchOutcome
where
    R: FnMut(u16) -> u16,
    O: FnMut(TracePoint) -> Option<usize>,
{
    let mut bounds_checked_positions = Vec::new();
    let mut occupancy_checks = Vec::new();
    let mut radius = ENCOUNTER_OCCUPANT_POSITION_SEARCH_INITIAL_RADIUS;
    let mut occupancy_retry_counter = 0;
    let mut candidate = next_in_bounds_encounter_position_candidate(
        origin,
        radius,
        &mut roll_1_to_limit,
        &mut bounds_checked_positions,
    );

    loop {
        let record_index = occupant_at(candidate);
        occupancy_checks.push(EncounterOccupantPositionCheck {
            position: candidate,
            record_index,
        });

        if let Some(record_index) = record_index {
            return EncounterOccupantPositionSearchOutcome {
                occupant: Some(EncounterOccupantPosition {
                    position: candidate,
                    record_index,
                }),
                bounds_checked_positions,
                occupancy_checks,
            };
        }

        if radius >= ENCOUNTER_OCCUPANT_POSITION_SEARCH_RADIUS_LIMIT {
            break;
        }

        if occupancy_retry_counter < ENCOUNTER_OCCUPANT_POSITION_SEARCH_OCCUPANCY_RETRIES_PER_RADIUS
        {
            candidate = next_in_bounds_encounter_position_candidate(
                origin,
                radius,
                &mut roll_1_to_limit,
                &mut bounds_checked_positions,
            );
            occupancy_retry_counter += 1;
        } else {
            radius = radius.wrapping_add(ENCOUNTER_OCCUPANT_POSITION_SEARCH_RADIUS_STEP);
            occupancy_retry_counter = 0;
        }
    }

    EncounterOccupantPositionSearchOutcome {
        occupant: None,
        bounds_checked_positions,
        occupancy_checks,
    }
}

pub fn place_record(
    tile: &mut TileCell,
    aux: &mut AuxCell,
    word0_table: &mut [Option<usize>],
    records: &mut [PositionTargetRecord],
    target: Option<usize>,
    position: TracePoint,
) -> PlacementTableResult {
    let Some(target) = target.filter(|index| *index < records.len()) else {
        return PlacementTableResult::NoTarget;
    };

    mark_placement_aux_cell(aux);

    if tile.word0 == 0 {
        let Some(slot) =
            find_free_occupancy_slot(word0_table, TILE_WORD0_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE)
        else {
            return PlacementTableResult::SlotFull;
        };

        tile.word0 = slot as u16;
        word0_table[slot] = Some(target);
        write_record_chain_position(records, target, position);
        PlacementTableResult::PlacedInNewSlot { slot }
    } else {
        let slot = tile.word0 as usize;
        let old_head = word0_table.get(slot).copied().flatten();
        let last_new = write_record_chain_position(records, target, position);

        if let Some(table_slot) = word0_table.get_mut(slot) {
            *table_slot = Some(target);
        }

        if let Some(last_new) = last_new {
            records[last_new].next = old_head;
            if let Some(old_head) = old_head.and_then(|index| records.get_mut(index)) {
                old_head.previous = Some(last_new);
            }
        }

        PlacementTableResult::InsertedIntoExistingSlot { slot }
    }
}

pub fn place_map_tile_object_chain(
    tile: &mut TileCell,
    aux: &mut AuxCell,
    word0_table: &mut [Option<usize>],
    records: &mut [PositionTargetRecord],
    target: Option<usize>,
    position: TracePoint,
) -> MapTileWord0ObjectChainPlacementOutcome {
    // Typed body of tile object-chain attach `0xb27c` (word0 / `40ac:000a` table,
    // slot limit `0x12b`, coord stamp, aux dirty, render key `0x3f0`).
    let table_result = place_record(tile, aux, word0_table, records, target, position);
    let message = match table_result {
        PlacementTableResult::SlotFull => {
            Some(MapTileWord0ObjectChainPlacementMessage::OccupancyTableFull)
        }
        _ => None,
    };
    let render_call = if table_result == PlacementTableResult::NoTarget {
        None
    } else {
        target.map(|target| MapTileWord0ObjectChainRenderCall {
            target,
            code: MAP_TILE_WORD0_OBJECT_CHAIN_RENDER_CODE,
        })
    };

    MapTileWord0ObjectChainPlacementOutcome {
        table_result,
        message,
        render_call,
    }
}

pub fn place_map_tile_feature_chain(
    tile: &mut TileCell,
    aux: &mut AuxCell,
    word4_table: &mut [Option<usize>],
    records: &mut [PositionTargetRecord],
    target: usize,
) -> PlacementTableResult {
    if target >= records.len() {
        return PlacementTableResult::NoTarget;
    }

    mark_placement_aux_cell(aux);

    if tile.word4 == 0 {
        let Some(slot) =
            find_free_occupancy_slot(word4_table, TILE_WORD4_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE)
        else {
            return PlacementTableResult::SlotFull;
        };

        tile.word4 = slot as u16;
        word4_table[slot] = Some(target);
        PlacementTableResult::PlacedInNewSlot { slot }
    } else {
        let slot = tile.word4 as usize;
        let old_head = word4_table.get(slot).copied().flatten();

        if let Some(table_slot) = word4_table.get_mut(slot) {
            *table_slot = Some(target);
        }

        let tail = find_record_chain_tail(records, target);
        records[tail].next = old_head;
        if let Some(old_head) = old_head.and_then(|index| records.get_mut(index)) {
            old_head.previous = Some(tail);
        }

        PlacementTableResult::InsertedIntoExistingSlot { slot }
    }
}

pub fn place_empty_record(
    tile: &mut TileCell,
    aux: &mut AuxCell,
    word2_table: &mut [Option<usize>],
    records: &mut [PositionTargetRecord],
    target: usize,
    position: TracePoint,
) -> PlacementTableResult {
    if target >= records.len() {
        return PlacementTableResult::NoTarget;
    }

    mark_placement_aux_cell(aux);

    let result = if tile.word2 == 0 {
        if let Some(slot) =
            find_free_occupancy_slot(word2_table, TILE_WORD2_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE)
        {
            tile.word2 = slot as u16;
            word2_table[slot] = Some(target);
            PlacementTableResult::PlacedInNewSlot { slot }
        } else {
            PlacementTableResult::SlotFull
        }
    } else {
        PlacementTableResult::PositionOnlyOnOccupiedTile {
            slot: tile.word2 as usize,
        }
    };

    records[target].byte_2b_x = position.x as u8;
    records[target].byte_2c_y = position.y as u8;
    result
}

pub fn place_map_tile_empty_object(
    tile: &mut TileCell,
    aux: &mut AuxCell,
    word2_table: &mut [Option<usize>],
    records: &mut [PositionTargetRecord],
    target: usize,
    related: Option<EmptyPlacementRelatedRecords>,
    position: TracePoint,
) -> MapTileWord2EmptyObjectPlacementOutcome {
    // Typed body of tile empty-object attach `0xb478` (word2 / `40ac:000e`
    // table, slot limit `0x41`, aux dirty, coord stamp, render key `0x3f0`).
    let table_result = place_empty_record(tile, aux, word2_table, records, target, position);
    if table_result == PlacementTableResult::NoTarget {
        return MapTileWord2EmptyObjectPlacementOutcome {
            table_result,
            message: None,
            target_render_call: None,
            related_render_calls: [None, None],
        };
    }

    let related_render_targets =
        propagate_empty_record_related_positions(records, related, position);
    let related_render_calls = related_render_targets.map(|target| {
        target.map(|target| MapTileWord2EmptyObjectPlacementRenderCall {
            routine: MapTileWord2EmptyObjectPlacementRenderRoutine::RelatedRender,
            target,
            code: MAP_TILE_WORD2_EMPTY_OBJECT_RENDER_CODE,
        })
    });

    let message = match table_result {
        PlacementTableResult::SlotFull => {
            Some(MapTileWord2EmptyObjectPlacementMessage::OccupancyTableFull)
        }
        PlacementTableResult::PositionOnlyOnOccupiedTile { .. } => {
            Some(MapTileWord2EmptyObjectPlacementMessage::TileAlreadyOccupied)
        }
        _ => None,
    };

    MapTileWord2EmptyObjectPlacementOutcome {
        table_result,
        message,
        target_render_call: Some(MapTileWord2EmptyObjectPlacementRenderCall {
            routine: MapTileWord2EmptyObjectPlacementRenderRoutine::TargetRender,
            target,
            code: MAP_TILE_WORD2_EMPTY_OBJECT_RENDER_CODE,
        }),
        related_render_calls,
    }
}

pub fn propagate_empty_record_related_positions(
    records: &mut [PositionTargetRecord],
    related: Option<EmptyPlacementRelatedRecords>,
    position: TracePoint,
) -> [Option<usize>; 2] {
    let Some(related) = related else {
        return [None, None];
    };

    let first = related
        .first
        .filter(|index| write_record_position(records, *index, position));
    let second = if related.second != related.first {
        related
            .second
            .filter(|index| write_record_position(records, *index, position))
    } else {
        None
    };

    [first, second]
}

/// Outcome of the word0 object-chain removal helper `0xbc21` (singleton head).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MapTileObjectRemovalMessage {
    /// Tile word0 table head was null (`message 0x1a`).
    Word0HeadNull,
    /// Walked the chain without finding `target` (`message 0x1f`).
    TargetNotOnChain,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MapTileObjectRemovalResult {
    pub position: TracePoint,
    pub word0_slot: usize,
    pub cleared_singleton_head: bool,
    pub target_coordinates_cleared: bool,
    pub message: Option<MapTileObjectRemovalMessage>,
}

/// Translation of the singleton word0-head removal path in `0xbc21`.
///
/// Marks aux dirty, emits render `0x3ee`, then when the tile's word0 table head
/// equals `target` and that record's next is null, clears the table slot, tile
/// `word0`, and target `+0d/+0e`. Multi-node splice / descriptor walks remain
/// for a follow-up deepen; callers that need the full body still use the Mem
/// twin until that lands.
pub fn remove_map_tile_object_singleton(
    tile: &mut TileCell,
    aux: &mut AuxCell,
    word0_table: &mut [Option<usize>],
    records: &mut [PositionTargetRecord],
    target: usize,
) -> Option<MapTileObjectRemovalResult> {
    let target_record = records.get(target)?;
    let position = TracePoint::new(
        target_record.byte_0d_x as i16,
        target_record.byte_0e_y as i16,
    );
    let word0_slot = tile.word0 as usize;
    mark_placement_aux_cell(aux);

    let head = word0_table.get(word0_slot).copied().flatten();
    if head.is_none() {
        return Some(MapTileObjectRemovalResult {
            position,
            word0_slot,
            cleared_singleton_head: false,
            target_coordinates_cleared: false,
            message: Some(MapTileObjectRemovalMessage::Word0HeadNull),
        });
    }

    if head != Some(target) {
        return Some(MapTileObjectRemovalResult {
            position,
            word0_slot,
            cleared_singleton_head: false,
            target_coordinates_cleared: false,
            message: Some(MapTileObjectRemovalMessage::TargetNotOnChain),
        });
    }

    let next = records.get(target)?.next;
    if next.is_some() {
        // Multi-node splice path — not yet typed; leave state unchanged.
        return Some(MapTileObjectRemovalResult {
            position,
            word0_slot,
            cleared_singleton_head: false,
            target_coordinates_cleared: false,
            message: Some(MapTileObjectRemovalMessage::TargetNotOnChain),
        });
    }

    if let Some(table_slot) = word0_table.get_mut(word0_slot) {
        *table_slot = None;
    }
    tile.word0 = 0;
    let target_record = records.get_mut(target)?;
    target_record.byte_0d_x = 0;
    target_record.byte_0e_y = 0;

    Some(MapTileObjectRemovalResult {
        position,
        word0_slot,
        cleared_singleton_head: true,
        target_coordinates_cleared: true,
        message: None,
    })
}

pub fn remove_empty_record(
    tile: &mut TileCell,
    aux: &mut AuxCell,
    word2_table: &mut [Option<usize>],
    records: &mut [PositionTargetRecord],
    target: usize,
    related: Option<EmptyPlacementRelatedRecords>,
) -> Option<EmptyRecordRemovalResult> {
    let target_record = records.get(target)?;
    let position = TracePoint::new(
        target_record.byte_2b_x as i16,
        target_record.byte_2c_y as i16,
    );
    let word2_slot = tile.word2 as usize;

    mark_placement_aux_cell(aux);
    let related_render_targets =
        propagate_empty_record_related_positions(records, related, position);

    let word2_head_matched_target = word2_table.get(word2_slot).copied().flatten() == Some(target);
    let mut target_coordinates_cleared = false;
    let message = if word2_head_matched_target {
        if let Some(table_slot) = word2_table.get_mut(word2_slot) {
            *table_slot = None;
        }
        tile.word2 = 0;
        let target_record = records.get_mut(target)?;
        target_record.byte_2b_x = 0;
        target_record.byte_2c_y = 0;
        target_coordinates_cleared = true;
        None
    } else {
        Some(EmptyRecordRemovalMessage::Word2HeadMismatch)
    };

    Some(EmptyRecordRemovalResult {
        position,
        target_render_routine: EmptyRecordRemovalRenderRoutine::TargetRender,
        target_render_code: EMPTY_RECORD_REMOVAL_RENDER_CODE,
        related_render_routine: EmptyRecordRemovalRenderRoutine::RelatedRender,
        related_render_targets,
        word2_slot,
        word2_head_matched_target,
        target_coordinates_cleared,
        message,
    })
}

pub fn apply_empty_record_removal_visual_tail(
    aux: &mut AuxCell,
    target: &mut PositionTargetRecord,
    position: TracePoint,
    visual_enabled: bool,
    current_record_is_target: bool,
    current_visibility_accepts: bool,
    position_visibility_accepts: bool,
    display_word: u16,
) -> EmptyRecordRemovalVisualUpdate {
    if !visual_enabled {
        return EmptyRecordRemovalVisualUpdate {
            position,
            outcome: EmptyRecordRemovalVisualOutcome::VisualDisabled,
            restored_current_target_coordinates: false,
            final_current_target_coordinates_cleared: false,
            display_word: None,
            aux_glyph: None,
            aux_dirty_cleared: false,
        };
    }

    let mut restored_current_target_coordinates = false;
    if current_record_is_target {
        target.byte_2b_x = position.x as u8;
        target.byte_2c_y = position.y as u8;
        restored_current_target_coordinates = true;
    }

    let (outcome, display_word, aux_glyph, aux_dirty_cleared) = if !current_visibility_accepts {
        (
            EmptyRecordRemovalVisualOutcome::RejectedByCurrentVisibility,
            None,
            None,
            false,
        )
    } else if !position_visibility_accepts {
        (
            EmptyRecordRemovalVisualOutcome::RejectedByPositionVisibility,
            None,
            None,
            false,
        )
    } else {
        let glyph = display_word as u8;
        aux.glyph = glyph;
        aux.flags &= !AUX_FLAG_01;
        (
            EmptyRecordRemovalVisualOutcome::Displayed,
            Some(display_word),
            Some(glyph),
            true,
        )
    };

    let mut final_current_target_coordinates_cleared = false;
    if current_record_is_target {
        target.byte_2b_x = 0;
        target.byte_2c_y = 0;
        final_current_target_coordinates_cleared = true;
    }

    EmptyRecordRemovalVisualUpdate {
        position,
        outcome,
        restored_current_target_coordinates,
        final_current_target_coordinates_cleared,
        display_word,
        aux_glyph,
        aux_dirty_cleared,
    }
}

pub fn apply_empty_placement_visual_cell(
    aux: &mut AuxCell,
    target: PositionTargetRecord,
    current_record_flags_2d: u8,
    random_roll_1_to_3a: u8,
) -> EmptyPlacementVisualUpdate {
    let (display_char, source) = if current_record_flags_2d & RECORD_FLAG_RANDOM_DISPLAY_GLYPH != 0
    {
        (
            random_roll_1_to_3a.wrapping_add(EMPTY_PLACEMENT_RANDOM_GLYPH_BASE),
            EmptyPlacementGlyphSource::RandomRoll,
        )
    } else {
        (
            target.byte_2e_glyph,
            EmptyPlacementGlyphSource::TargetByte2e,
        )
    };

    aux.flags &= !AUX_FLAG_01;
    aux.glyph = target.byte_2e_glyph;

    EmptyPlacementVisualUpdate {
        position: TracePoint::new(target.byte_2b_x as i16, target.byte_2c_y as i16),
        display_char,
        aux_glyph: target.byte_2e_glyph,
        source,
    }
}

pub fn empty_placement_notification_calls(
    target_flags_30: u8,
    current_record_is_target: bool,
    records: &[TraceListRecord],
    word0_head: Option<usize>,
    word4_head: Option<usize>,
) -> Vec<EmptyPlacementNotificationCall> {
    if target_flags_30 & RECORD_FLAG_SKIP_EMPTY_PLACEMENT_NOTIFICATIONS_10 != 0
        || target_flags_30 & RECORD_FLAG_SKIP_EMPTY_PLACEMENT_NOTIFICATIONS_20 != 0
    {
        return Vec::new();
    }

    let mut calls = Vec::new();
    let mut cursor = word0_head;
    while let Some(index) = cursor {
        let Some(record) = records.get(index) else {
            break;
        };

        let target = EmptyPlacementNotificationTarget::Word0ChildHead {
            record_index: index,
            child_head: record.child_head_14,
        };
        push_empty_placement_notification_pair(&mut calls, current_record_is_target, target);
        cursor = record.next;
    }

    if let Some(head) = word4_head {
        push_empty_placement_notification_pair(
            &mut calls,
            current_record_is_target,
            EmptyPlacementNotificationTarget::Word4Head { head },
        );
    }

    calls
}

pub fn reset_tile_word6_to_random_position(tile: &mut TileCell) {
    tile.word6 = RANDOM_POSITION_TILE_WORD6;
}

pub fn mark_tile_word6_after_tile_object_service(
    tile: &mut TileCell,
    word0_table: &mut [Option<usize>],
    position: TracePoint,
) -> Option<TileWord0ServiceCall> {
    let service_call = if map_tile_object_chain_head(tile, word0_table).is_some() {
        Some(TileWord0ServiceCall {
            position,
            update: clear_map_tile_object_chain(tile, word0_table),
        })
    } else {
        None
    };

    if tile.word6 != RANDOM_POSITION_TILE_WORD6 {
        tile.word6 = RANDOM_MUTATION_REPLACED_WORD6;
    }

    service_call
}

pub fn detach_tile_feature_chain_slice(
    tile: &mut TileCell,
    word4_table: &mut [Option<usize>],
    records: &mut [PositionTargetRecord],
    start: usize,
) -> Option<MapTileFeatureChainDetachResult> {
    let mut tail = start;
    loop {
        let record = records.get(tail)?;
        if record.flags_0c & RECORD_FLAG_CONTINUES_FEATURE_CHAIN_SLICE == 0 {
            break;
        }
        tail = record.next?;
    }

    let previous_before_slice = records.get(start)?.previous;
    let next_after_slice = records.get(tail)?.next;

    if let Some(previous) = previous_before_slice {
        records.get_mut(previous)?.next = next_after_slice;
    }

    if let Some(after) = next_after_slice {
        records.get_mut(after)?.previous = previous_before_slice;
    }

    let mut map_tile_feature_table_updated = false;
    let mut map_tile_feature_chain_cleared = false;
    let word4_slot = tile.word4 as usize;
    if word4_table.get(word4_slot).copied().flatten() == Some(start) {
        let table_slot = word4_table.get_mut(word4_slot)?;
        *table_slot = next_after_slice;
        map_tile_feature_table_updated = true;

        if next_after_slice.is_none() {
            tile.word4 = 0;
            map_tile_feature_chain_cleared = true;
        }
    }

    records.get_mut(tail)?.next = None;
    records.get_mut(start)?.previous = None;

    Some(MapTileFeatureChainDetachResult {
        slice_tail: tail,
        previous_before_slice,
        next_after_slice,
        map_tile_feature_table_updated,
        map_tile_feature_chain_cleared,
    })
}

pub fn detach_positioned_tile_feature_chain_slice(
    tile: &mut TileCell,
    aux: &mut AuxCell,
    word4_table: &mut [Option<usize>],
    records: &mut [PositionTargetRecord],
    target: Option<usize>,
) -> PositionedMapTileFeatureChainDetachResult {
    let Some(target) = target.filter(|index| *index < records.len()) else {
        return PositionedMapTileFeatureChainDetachResult {
            dos_return: 1,
            update: None,
            external_cleanup_target: None,
        };
    };

    let target_record = records[target];
    if target_record.flags_0c == RECORD_FLAG_SKIP_POSITIONED_WORD4_DETACH_0C
        && target_record.byte_0d_x == 0
    {
        return PositionedMapTileFeatureChainDetachResult {
            dos_return: 1,
            update: None,
            external_cleanup_target: None,
        };
    }

    let update = detach_tile_feature_chain_slice(tile, word4_table, records, target);
    let external_cleanup_target = update.map(|_| target);
    if update.is_some() {
        mark_placement_aux_cell(aux);
    }

    PositionedMapTileFeatureChainDetachResult {
        dos_return: 1,
        update,
        external_cleanup_target,
    }
}

pub fn map_tile_empty_object_service_request(
    tile: TileCell,
    word2_table: &[Option<usize>],
) -> Option<TileWord2ServiceRequest> {
    if tile.word2 == 0 {
        return None;
    }

    let slot = tile.word2 as usize;
    let target = word2_table.get(slot).copied()?;
    Some(TileWord2ServiceRequest {
        slot,
        target,
        calls: [
            TileWord2ServiceCall::LocalRemoval,
            TileWord2ServiceCall::ExternalPositionCleanup,
            TileWord2ServiceCall::ExternalVisualCleanup,
        ],
    })
}

pub fn prepare_tile_for_random_mutation(position: TracePoint, tile: &mut TileCell) -> bool {
    if !position.is_playable() || tile.word6 == TILE_WORD6_BLOCKED_8 {
        return false;
    }

    if tile.word6 == TILE_WORD6_BLOCKED_3 {
        tile.word6 = RANDOM_MUTATION_REPLACED_WORD6;
    }

    true
}

pub fn object_kind_list_contains(
    records: &[ObjectKindRecord],
    head: Option<usize>,
    byte_12: u8,
    byte_13: u8,
) -> bool {
    let mut cursor = head;
    while let Some(index) = cursor {
        let Some(record) = records.get(index) else {
            return false;
        };

        if record.byte_12 == byte_12 && record.byte_13 == byte_13 {
            return true;
        }

        cursor = record.next;
    }

    false
}

pub fn random_mutation_object_list_allowed(
    records: &[ObjectKindRecord],
    word0_head: Option<usize>,
) -> bool {
    !object_kind_list_contains(records, word0_head, 4, 9)
}

pub const fn random_mutation_spawn_request(
    depth: i16,
    deep_depth_roll_1_to_20: u16,
    low_depth_roll_1_to_20: u16,
) -> Option<RandomMutationSpawnRequest> {
    if depth > RANDOM_MUTATION_DEEP_DEPTH_THRESHOLD
        && deep_depth_roll_1_to_20 < RANDOM_MUTATION_DEEP_ROLL_ACCEPT_MIN
    {
        return None;
    }

    let selector = if depth < RANDOM_MUTATION_LOW_DEPTH_THRESHOLD {
        if low_depth_roll_1_to_20 < RANDOM_MUTATION_LOW_DEPTH_ALT_ROLL_MIN {
            0
        } else {
            2
        }
    } else {
        RANDOM_MUTATION_SPAWN_WILDCARD
    };

    Some(RandomMutationSpawnRequest {
        arg_06_byte_13: RANDOM_MUTATION_SPAWN_BYTE_13,
        arg_08_byte_12: RANDOM_MUTATION_SPAWN_BYTE_12,
        arg_0a: RANDOM_MUTATION_SPAWN_WILDCARD,
        arg_0c_depth: depth,
        arg_0e: RANDOM_MUTATION_SPAWN_WILDCARD,
        arg_10_selector: selector,
    })
}

pub const fn random_mutation_adventure_object_spawn_request(
    depth: i16,
    deep_depth_roll_1_to_20: u16,
    low_depth_roll_1_to_20: u16,
) -> Option<AdventureObjectSpawnRequest> {
    match random_mutation_spawn_request(depth, deep_depth_roll_1_to_20, low_depth_roll_1_to_20) {
        Some(request) => Some(request.adventure_object_spawn_request()),
        None => None,
    }
}

pub fn place_random_mutation_adventure_object<F, H>(
    position: TracePoint,
    tile: &mut TileCell,
    object_records: &[ObjectKindRecord],
    word0_head: Option<usize>,
    spawned_records: &mut Vec<SpawnedRecord>,
    spawned_record_head: &mut Option<usize>,
    spawn_children: &mut Vec<SpawnChildRecord>,
    spawn_categories: &[SpawnCategoryRecord<'_>],
    spawn_tables: AdventureObjectSpawnTables<'_>,
    depth: i16,
    deep_depth_roll_1_to_20: u16,
    low_depth_roll_1_to_20: u16,
    one_to_limit: F,
    high_bit_extra_word_10: H,
) -> Option<RandomMutationAdventureObjectPlacementOutcome>
where
    F: FnMut(u16) -> u16,
    H: FnMut(usize) -> Option<u16>,
{
    // Typed body of random tile mutation / object place `0xd01d`
    // (playable + not hard-wall, soft-wall→6, depth gates, spawn 4/9).
    if !prepare_tile_for_random_mutation(position, tile) {
        return None;
    }

    if !random_mutation_object_list_allowed(object_records, word0_head) {
        return None;
    }

    let request = random_mutation_adventure_object_spawn_request(
        depth,
        deep_depth_roll_1_to_20,
        low_depth_roll_1_to_20,
    )?;
    let spawn = spawn_adventure_object(
        spawned_records,
        spawned_record_head,
        spawn_children,
        spawn_categories,
        request,
        spawn_tables,
        one_to_limit,
        high_bit_extra_word_10,
    )?;
    let placement = explicit_spawned_adventure_object_position_assignment(
        spawned_records.get_mut(spawn.effects.record_index),
        position,
    )?;

    Some(RandomMutationAdventureObjectPlacementOutcome { spawn, placement })
}

fn abs_delta(a: i16, b: i16) -> i32 {
    (a as i32 - b as i32).abs()
}

fn line_of_sight_map_path_mode(abs_delta_x: i16, abs_delta_y: i16) -> LineOfSightMapPathMode {
    let mut mode = LineOfSightMapPathMode::Diagonal;
    if abs_delta_x == abs_delta_y {
        mode = LineOfSightMapPathMode::Diagonal;
    }
    if abs_delta_y > abs_delta_x {
        mode = LineOfSightMapPathMode::YMajor;
    }
    if abs_delta_x > abs_delta_y {
        mode = LineOfSightMapPathMode::XMajor;
    }
    if abs_delta_x == 0 {
        mode = LineOfSightMapPathMode::Vertical;
    }
    if abs_delta_y == 0 {
        mode = LineOfSightMapPathMode::Horizontal;
    }
    mode
}

fn dos_i16_mul_low(left: i16, right: i16) -> i16 {
    left.wrapping_mul(right)
}

fn dos_u16_mul_low(left: u16, right: u16) -> u16 {
    left.wrapping_mul(right)
}

fn dos_i16_add(left: i16, right: i16) -> i16 {
    left.wrapping_add(right)
}

fn dos_i16_sub(left: i16, right: i16) -> i16 {
    left.wrapping_sub(right)
}

fn dos_i16_neg(value: i16) -> i16 {
    value.wrapping_neg()
}

fn actor_body_descending_fifth_band(total: i16, value: i16) -> u16 {
    let band_width = total / ACTOR_BODY_FIFTH_BAND_COUNT;
    let mut band = 0;

    while band < ACTOR_BODY_FIFTH_BAND_COUNT {
        let upper = dos_i16_sub(
            total,
            dos_u16_mul_low(band_width as u16, band as u16) as i16,
        );

        if upper >= value {
            let lower = dos_i16_sub(
                total,
                dos_u16_mul_low((band + 1) as u16, band_width as u16) as i16,
            );
            if lower <= value {
                return band as u16;
            }
        }

        band += 1;
    }

    0
}

fn offset_trace_point(origin: TracePoint, dx: i16, dy: i16) -> TracePoint {
    TracePoint::new(origin.x.wrapping_add(dx), origin.y.wrapping_add(dy))
}

fn encounter_position_search_candidate<R>(
    origin: TracePoint,
    radius: i16,
    roll_1_to_limit: &mut R,
) -> TracePoint
where
    R: FnMut(u16) -> u16,
{
    let limit = (radius as u16) * 2 - 1;
    let x_roll = roll_1_to_limit(limit);
    debug_assert!((1..=limit).contains(&x_roll));
    let y_roll = roll_1_to_limit(limit);
    debug_assert!((1..=limit).contains(&y_roll));

    TracePoint::new(
        origin.x.wrapping_add(radius).wrapping_sub(x_roll as i16),
        origin.y.wrapping_add(radius).wrapping_sub(y_roll as i16),
    )
}

fn next_in_bounds_encounter_position_candidate<R>(
    origin: TracePoint,
    radius: i16,
    roll_1_to_limit: &mut R,
    bounds_checked_positions: &mut Vec<TracePoint>,
) -> TracePoint
where
    R: FnMut(u16) -> u16,
{
    loop {
        let candidate = encounter_position_search_candidate(origin, radius, roll_1_to_limit);
        bounds_checked_positions.push(candidate);
        if candidate.is_playable() {
            return candidate;
        }
    }
}

fn strip_has_word6<F>(strip: &[TracePoint; 3], word6: u16, tile_at: &mut F) -> bool
where
    F: FnMut(TracePoint) -> Option<TileCell>,
{
    strip
        .iter()
        .any(|position| tile_at(*position).is_some_and(|tile| tile.word6 == word6))
}

fn mark_placement_aux_cell(aux: &mut AuxCell) {
    aux.flags |= AUX_FLAG_01;
}

fn find_free_occupancy_slot(table: &[Option<usize>], limit_exclusive: usize) -> Option<usize> {
    let limit = table.len().min(limit_exclusive);
    (1..limit).find(|index| table[*index].is_none())
}

fn write_record_chain_position(
    records: &mut [PositionTargetRecord],
    start: usize,
    position: TracePoint,
) -> Option<usize> {
    let mut cursor = Some(start);
    let mut last = None;

    while let Some(index) = cursor {
        let Some(record) = records.get_mut(index) else {
            break;
        };

        record.byte_0d_x = position.x as u8;
        record.byte_0e_y = position.y as u8;
        cursor = record.next;
        last = Some(index);
    }

    last
}

fn find_record_chain_tail(records: &[PositionTargetRecord], start: usize) -> usize {
    let mut tail = start;

    while let Some(next) = records.get(tail).and_then(|record| record.next) {
        if next >= records.len() {
            break;
        }
        tail = next;
    }

    tail
}

fn write_record_position(
    records: &mut [PositionTargetRecord],
    index: usize,
    position: TracePoint,
) -> bool {
    let Some(record) = records.get_mut(index) else {
        return false;
    };

    record.byte_0d_x = position.x as u8;
    record.byte_0e_y = position.y as u8;
    true
}

fn push_empty_placement_notification_pair(
    calls: &mut Vec<EmptyPlacementNotificationCall>,
    current_record_is_target: bool,
    target: EmptyPlacementNotificationTarget,
) {
    if current_record_is_target {
        calls.push(EmptyPlacementNotificationCall {
            code: EMPTY_PLACEMENT_NOTIFY_CURRENT_CODE,
            target,
        });
    }

    calls.push(EmptyPlacementNotificationCall {
        code: EMPTY_PLACEMENT_NOTIFY_PLACED_CODE,
        target,
    });
}

fn find_spawn_child_by_effect_kind(
    head: Option<usize>,
    records: &[SpawnChildRecord],
    word_08: u16,
) -> Option<usize> {
    let mut cursor = head;

    while let Some(index) = cursor {
        let record = records.get(index)?;
        if record.word_08 == word_08 {
            return Some(index);
        }
        cursor = record.next;
    }

    None
}

fn detach_spawn_child_from_source_effects(
    source_effect_head: &mut Option<usize>,
    records: &mut [SpawnChildRecord],
    index: usize,
) -> bool {
    let Some(record) = records.get(index) else {
        return false;
    };
    let previous = record.previous;
    let next = record.next;

    if let Some(previous) = previous {
        let Some(previous_record) = records.get_mut(previous) else {
            return false;
        };
        previous_record.next = next;
    } else if *source_effect_head == Some(index) {
        *source_effect_head = next;
    }

    if let Some(next) = next {
        let Some(next_record) = records.get_mut(next) else {
            return false;
        };
        next_record.previous = previous;
    }

    let Some(record) = records.get_mut(index) else {
        return false;
    };
    record.next = None;
    record.previous = None;
    true
}

fn keypad_direction_roll(roll: u16) -> Option<Direction> {
    match roll {
        1 => Some(Direction::DownLeft),
        2 => Some(Direction::Down),
        3 => Some(Direction::DownRight),
        4 => Some(Direction::Left),
        6 => Some(Direction::Right),
        7 => Some(Direction::UpLeft),
        8 => Some(Direction::Up),
        9 => Some(Direction::UpRight),
        _ => None,
    }
}

#[cfg(test)]
mod tests {
    use crate::game::spawn::SpawnVariantRecord;

    use super::*;

    fn tile_with_word6(word6: u16) -> TileCell {
        TileCell {
            word6,
            ..TileCell::default()
        }
    }

    fn empty_adventure_object_spawn_tables<'a>() -> AdventureObjectSpawnTables<'a> {
        AdventureObjectSpawnTables {
            effect_words: &[],
            effect_table: &[],
            child_group_words: &[],
            child_definitions: &[],
            descriptors: &[],
        }
    }

    fn empty_adventure_effect_related_slots() -> [Option<usize>; ADVENTURE_EFFECT_RELATED_SLOT_COUNT]
    {
        [None; ADVENTURE_EFFECT_RELATED_SLOT_COUNT]
    }

    fn unused_adventure_effect_callback(_: AdventureEffectCallbackRequest) -> i16 {
        panic!("callback effect should not run")
    }

    #[test]
    fn actor_hit_point_health_band_matches_original_descending_fifths() {
        let band = |current_hit_points| {
            actor_hit_point_health_band(ActorHitPointBandState {
                max_hit_points: 100,
                current_hit_points,
            })
        };

        assert_eq!(band(101), 0);
        assert_eq!(band(100), 0);
        assert_eq!(band(80), 0);
        assert_eq!(band(79), 1);
        assert_eq!(band(60), 1);
        assert_eq!(band(59), 2);
        assert_eq!(band(40), 2);
        assert_eq!(band(39), 3);
        assert_eq!(band(20), 3);
        assert_eq!(band(19), 4);
        assert_eq!(band(0), 4);
        assert_eq!(band(-1), 0);
    }

    #[test]
    fn actor_hit_point_health_band_preserves_signed_division_truncation() {
        let band = |current_hit_points| {
            actor_hit_point_health_band(ActorHitPointBandState {
                max_hit_points: 23,
                current_hit_points,
            })
        };

        assert_eq!(band(23), 0);
        assert_eq!(band(19), 0);
        assert_eq!(band(18), 1);
        assert_eq!(band(15), 1);
        assert_eq!(band(14), 2);
    }

    #[test]
    fn active_target_magic_recovery_advantage_band_matches_original_target_comparison() {
        let band = |actor_magic_energy_recovery_rate| {
            active_target_magic_recovery_advantage_band(ActorMagicRecoveryComparison {
                actor_magic_energy_recovery_rate,
                active_target_magic_energy_recovery_rate: 100,
            })
        };

        assert_eq!(band(101), 0);
        assert_eq!(band(100), 0);
        assert_eq!(band(99), 0);
        assert_eq!(band(80), 0);
        assert_eq!(band(79), 1);
        assert_eq!(band(60), 1);
        assert_eq!(band(59), 2);
        assert_eq!(band(40), 2);
        assert_eq!(band(39), 3);
        assert_eq!(band(20), 3);
        assert_eq!(band(19), 4);
        assert_eq!(band(0), 4);
    }

    #[test]
    fn active_target_magic_recovery_advantage_band_matches_original_zero_width_fallthrough() {
        assert_eq!(
            active_target_magic_recovery_advantage_band(ActorMagicRecoveryComparison {
                actor_magic_energy_recovery_rate: 0,
                active_target_magic_energy_recovery_rate: 4,
            }),
            0
        );
    }

    #[test]
    fn actor_tactical_effect_candidates_match_high_bit_and_required_mask() {
        let records = [
            ActorTacticalChildEffectRecord {
                next: Some(1),
                flags_word_08: ACTOR_TACTICAL_CHILD_EFFECT_FLAG,
                tactical_mask_word_10: 0x0045,
            },
            ActorTacticalChildEffectRecord {
                next: Some(2),
                flags_word_08: 0,
                tactical_mask_word_10: 0x0045,
            },
            ActorTacticalChildEffectRecord {
                next: Some(3),
                flags_word_08: ACTOR_TACTICAL_CHILD_EFFECT_FLAG,
                tactical_mask_word_10: 0x0041,
            },
            ActorTacticalChildEffectRecord {
                next: None,
                flags_word_08: ACTOR_TACTICAL_CHILD_EFFECT_FLAG,
                tactical_mask_word_10: 0x0047,
            },
        ];

        assert_eq!(
            collect_actor_tactical_effect_candidates(&records, Some(0), 0x0045),
            vec![
                ActorTacticalEffectCandidate {
                    child_effect_record_index: 0,
                    already_tried: false,
                },
                ActorTacticalEffectCandidate {
                    child_effect_record_index: 3,
                    already_tried: false,
                },
            ]
        );
    }

    #[test]
    fn actor_tactical_effect_candidates_stop_at_invalid_next_pointer() {
        let records = [ActorTacticalChildEffectRecord {
            next: Some(99),
            flags_word_08: ACTOR_TACTICAL_CHILD_EFFECT_FLAG,
            tactical_mask_word_10: 0xffff,
        }];

        assert_eq!(
            collect_actor_tactical_effect_candidates(&records, Some(0), 0x0001),
            vec![ActorTacticalEffectCandidate {
                child_effect_record_index: 0,
                already_tried: false,
            }]
        );
    }

    #[test]
    fn actor_tactical_effect_candidates_match_original_twenty_entry_limit() {
        let records: Vec<_> = (0..25)
            .map(|index| ActorTacticalChildEffectRecord {
                next: (index < 24).then_some(index + 1),
                flags_word_08: ACTOR_TACTICAL_CHILD_EFFECT_FLAG,
                tactical_mask_word_10: 0x8000,
            })
            .collect();

        let candidates = collect_actor_tactical_effect_candidates(&records, Some(0), 0x8000);

        assert_eq!(candidates.len(), ACTOR_TACTICAL_EFFECT_CANDIDATE_LIMIT);
        assert_eq!(
            candidates.first(),
            Some(&ActorTacticalEffectCandidate {
                child_effect_record_index: 0,
                already_tried: false,
            })
        );
        assert_eq!(
            candidates.last(),
            Some(&ActorTacticalEffectCandidate {
                child_effect_record_index: 19,
                already_tried: false,
            })
        );
    }

    #[test]
    fn actor_tactical_status_cleanup_removes_matching_effects_from_chain() {
        let mut head = Some(0);
        let mut child_effects = [
            SpawnChildRecord {
                next: Some(1),
                previous: None,
                word_08: 0x8090,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: Some(2),
                previous: Some(0),
                word_08: 0x1234,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: Some(3),
                previous: Some(1),
                word_08: 0x043d,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: None,
                previous: Some(2),
                word_08: 0x8028,
                ..SpawnChildRecord::default()
            },
        ];

        assert_eq!(
            cleanup_actor_tactical_status_effects(&mut head, &mut child_effects),
            vec![
                ActorTacticalStatusEffectRemoval {
                    child_effect_kind: 0x8090,
                    child_effect_record_index: 0,
                },
                ActorTacticalStatusEffectRemoval {
                    child_effect_kind: 0x043d,
                    child_effect_record_index: 2,
                },
                ActorTacticalStatusEffectRemoval {
                    child_effect_kind: 0x8028,
                    child_effect_record_index: 3,
                },
            ]
        );

        assert_eq!(head, Some(1));
        assert_eq!(child_effects[1].next, None);
        assert_eq!(child_effects[1].previous, None);
        assert_eq!(child_effects[0].next, None);
        assert_eq!(child_effects[2].previous, None);
        assert_eq!(child_effects[3].previous, None);
    }

    #[test]
    fn actor_tactical_status_cleanup_removes_only_first_match_per_original_table_entry() {
        let mut head = Some(0);
        let mut child_effects = [
            SpawnChildRecord {
                next: Some(1),
                previous: None,
                word_08: 0x001a,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: None,
                previous: Some(0),
                word_08: 0x001a,
                ..SpawnChildRecord::default()
            },
        ];

        assert_eq!(
            cleanup_actor_tactical_status_effects(&mut head, &mut child_effects),
            vec![ActorTacticalStatusEffectRemoval {
                child_effect_kind: 0x001a,
                child_effect_record_index: 0,
            }]
        );
        assert_eq!(head, Some(1));
        assert_eq!(child_effects[1].previous, None);
    }

    #[test]
    fn actor_tactical_status_cleanup_preserves_unlisted_effects() {
        let mut head = Some(0);
        let mut child_effects = [SpawnChildRecord {
            next: None,
            previous: None,
            word_08: 0x1234,
            ..SpawnChildRecord::default()
        }];

        assert_eq!(
            cleanup_actor_tactical_status_effects(&mut head, &mut child_effects),
            Vec::new()
        );
        assert_eq!(head, Some(0));
        assert_eq!(child_effects[0].next, None);
        assert_eq!(child_effects[0].previous, None);
    }

    #[test]
    fn trace_point_playable_matches_signed_original_bounds() {
        assert!(TracePoint::new(1, 1).is_playable());
        assert!(TracePoint::new(0x62, 0x30).is_playable());

        assert!(!TracePoint::new(0, 1).is_playable());
        assert!(!TracePoint::new(-1, 1).is_playable());
        assert!(!TracePoint::new(0x63, 1).is_playable());
        assert!(!TracePoint::new(1, 0).is_playable());
        assert!(!TracePoint::new(1, -1).is_playable());
        assert!(!TracePoint::new(1, 0x31).is_playable());
    }

    #[test]
    fn within_trace_delta_matches_original_prechecks() {
        let start = TracePoint::new(10, 20);

        assert!(within_trace_delta(start, TracePoint::new(22, 32)));
        assert!(within_trace_delta(start, TracePoint::new(-2, 8)));

        assert!(!within_trace_delta(start, TracePoint::new(23, 20)));
        assert!(!within_trace_delta(start, TracePoint::new(10, 33)));
    }

    #[test]
    fn line_of_sight_map_path_matches_original_straight_and_diagonal_modes() {
        assert_eq!(
            line_of_sight_map_path(TracePoint::new(2, 2), TracePoint::new(5, 5)),
            LineOfSightMapPath {
                mode: LineOfSightMapPathMode::Diagonal,
                points: vec![
                    TracePoint::new(3, 3),
                    TracePoint::new(4, 4),
                    TracePoint::new(5, 5),
                ],
            }
        );
        assert_eq!(
            line_of_sight_map_path(TracePoint::new(4, 2), TracePoint::new(4, 5)),
            LineOfSightMapPath {
                mode: LineOfSightMapPathMode::Vertical,
                points: vec![
                    TracePoint::new(4, 3),
                    TracePoint::new(4, 4),
                    TracePoint::new(4, 5),
                ],
            }
        );
        assert_eq!(
            line_of_sight_map_path(TracePoint::new(2, 4), TracePoint::new(5, 4)),
            LineOfSightMapPath {
                mode: LineOfSightMapPathMode::Horizontal,
                points: vec![
                    TracePoint::new(3, 4),
                    TracePoint::new(4, 4),
                    TracePoint::new(5, 4),
                ],
            }
        );
    }

    #[test]
    fn line_of_sight_map_path_matches_original_interpolated_modes() {
        assert_eq!(
            line_of_sight_map_path(TracePoint::new(2, 2), TracePoint::new(4, 6)),
            LineOfSightMapPath {
                mode: LineOfSightMapPathMode::YMajor,
                points: vec![
                    TracePoint::new(2, 3),
                    TracePoint::new(3, 4),
                    TracePoint::new(3, 5),
                    TracePoint::new(4, 6),
                ],
            }
        );
        assert_eq!(
            line_of_sight_map_path(TracePoint::new(2, 2), TracePoint::new(6, 4)),
            LineOfSightMapPath {
                mode: LineOfSightMapPathMode::XMajor,
                points: vec![
                    TracePoint::new(3, 2),
                    TracePoint::new(4, 3),
                    TracePoint::new(5, 3),
                    TracePoint::new(6, 4),
                ],
            }
        );
    }

    #[test]
    fn line_of_sight_map_path_matches_original_reverse_and_zero_length_paths() {
        assert_eq!(
            line_of_sight_map_path(TracePoint::new(6, 4), TracePoint::new(2, 2)),
            LineOfSightMapPath {
                mode: LineOfSightMapPathMode::XMajor,
                points: vec![
                    TracePoint::new(5, 3),
                    TracePoint::new(4, 3),
                    TracePoint::new(3, 2),
                    TracePoint::new(2, 2),
                ],
            }
        );
        assert_eq!(
            line_of_sight_map_path(TracePoint::new(7, 9), TracePoint::new(7, 9)),
            LineOfSightMapPath {
                mode: LineOfSightMapPathMode::Horizontal,
                points: Vec::new(),
            }
        );
    }

    #[test]
    fn entity_line_of_sight_intermediate_passability_checks_each_map_tile() {
        let mut calls = Vec::new();
        let walk = entity_line_of_sight_intermediate_passability_walk(
            TracePoint::new(2, 2),
            TracePoint::new(5, 5),
            TraceRecord::default(),
            |tile| {
                calls.push(tile);
                true
            },
        );

        assert_eq!(
            walk.map_path,
            LineOfSightMapPath {
                mode: LineOfSightMapPathMode::Diagonal,
                points: vec![
                    TracePoint::new(3, 3),
                    TracePoint::new(4, 4),
                    TracePoint::new(5, 5),
                ],
            }
        );
        assert_eq!(walk.passability_checked_tiles, calls);
        assert_eq!(
            walk.passability_checked_tiles,
            [
                TracePoint::new(3, 3),
                TracePoint::new(4, 4),
                TracePoint::new(5, 5),
            ]
        );
        assert_eq!(walk.blocked_map_tile_before_destination, None);
    }

    #[test]
    fn entity_line_of_sight_intermediate_passability_stops_on_blocked_map_tile() {
        let blocked_tile = TracePoint::new(4, 4);
        let walk = entity_line_of_sight_intermediate_passability_walk(
            TracePoint::new(2, 2),
            TracePoint::new(5, 5),
            TraceRecord::default(),
            |tile| tile != blocked_tile,
        );

        assert_eq!(
            walk.passability_checked_tiles,
            [TracePoint::new(3, 3), blocked_tile]
        );
        assert_eq!(walk.blocked_map_tile_before_destination, Some(blocked_tile));
    }

    #[test]
    fn entity_line_of_sight_intermediate_passability_allows_blocked_destination_tile() {
        let destination = TracePoint::new(5, 5);
        let walk = entity_line_of_sight_intermediate_passability_walk(
            TracePoint::new(2, 2),
            destination,
            TraceRecord::default(),
            |tile| tile != destination,
        );

        assert_eq!(
            walk.passability_checked_tiles,
            [TracePoint::new(3, 3), TracePoint::new(4, 4), destination,]
        );
        assert_eq!(walk.blocked_map_tile_before_destination, None);
    }

    #[test]
    fn entity_line_of_sight_intermediate_passability_bypass_skips_tile_checks() {
        let mut calls = 0;
        let source_record = TraceRecord {
            flags_2d: RECORD_FLAG_BYPASS_PASSABILITY,
            flags_30: 0,
        };
        let walk = entity_line_of_sight_intermediate_passability_walk(
            TracePoint::new(2, 2),
            TracePoint::new(5, 5),
            source_record,
            |_| {
                calls += 1;
                false
            },
        );

        assert!(walk.passability_checked_tiles.is_empty());
        assert_eq!(walk.blocked_map_tile_before_destination, None);
        assert_eq!(calls, 0);
    }

    #[test]
    fn actor_line_of_sight_blocking_walk_checks_each_map_tile() {
        let actor = ActorTraceRecord {
            position: TracePoint::new(2, 2),
            flags_2d: 0,
            flags_30: 0,
        };
        let mut calls = Vec::new();
        let walk =
            actor_line_of_sight_blocking_walk(actor, TracePoint::new(5, 5), &[], |position| {
                calls.push(position);
                ActorLineOfSightMapTileState {
                    tile: tile_with_word6(0),
                    word0_head: None,
                    word4_head: None,
                }
            });

        assert_eq!(
            walk.map_path,
            LineOfSightMapPath {
                mode: LineOfSightMapPathMode::Diagonal,
                points: vec![
                    TracePoint::new(3, 3),
                    TracePoint::new(4, 4),
                    TracePoint::new(5, 5),
                ],
            }
        );
        assert_eq!(walk.checked_tiles, calls);
        assert_eq!(
            walk.checked_tiles,
            [
                TracePoint::new(3, 3),
                TracePoint::new(4, 4),
                TracePoint::new(5, 5),
            ]
        );
        assert_eq!(walk.blocked_before_destination, None);
        assert_eq!(walk.destination_blocker, None);
    }

    #[test]
    fn actor_line_of_sight_blocking_walk_blocks_tile_feature_marker_before_destination() {
        let actor = ActorTraceRecord {
            position: TracePoint::new(2, 2),
            flags_2d: 0,
            flags_30: 0,
        };
        let records = [TraceListRecord {
            next: None,
            word_08: TRACE_BLOCKER_MARKER_ID,
            child_head_14: None,
        }];
        let blocked_tile = TracePoint::new(4, 4);
        let walk =
            actor_line_of_sight_blocking_walk(actor, TracePoint::new(5, 5), &records, |position| {
                ActorLineOfSightMapTileState {
                    tile: tile_with_word6(0),
                    word0_head: None,
                    word4_head: (position == blocked_tile).then_some(0),
                }
            });

        assert_eq!(walk.checked_tiles, [TracePoint::new(3, 3), blocked_tile]);
        assert_eq!(
            walk.blocked_before_destination,
            Some(ActorLineOfSightTileBlocker {
                position: blocked_tile,
                feature: ActorLineOfSightBlockingFeature::Word4TraceBlockerMarker,
            })
        );
        assert_eq!(walk.destination_blocker, None);
    }

    #[test]
    fn actor_line_of_sight_blocking_walk_honors_tile_object_marker_exception() {
        let actor = ActorTraceRecord {
            position: TracePoint::new(2, 2),
            flags_2d: 0,
            flags_30: 0,
        };
        let records = [
            TraceListRecord {
                next: None,
                word_08: 0x1000,
                child_head_14: Some(1),
            },
            TraceListRecord {
                next: Some(2),
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_EXCEPTION_MARKER_ID,
                child_head_14: None,
            },
        ];
        let walk =
            actor_line_of_sight_blocking_walk(actor, TracePoint::new(5, 5), &records, |_| {
                ActorLineOfSightMapTileState {
                    tile: tile_with_word6(0),
                    word0_head: Some(0),
                    word4_head: None,
                }
            });

        assert_eq!(
            walk.checked_tiles,
            [
                TracePoint::new(3, 3),
                TracePoint::new(4, 4),
                TracePoint::new(5, 5),
            ]
        );
        assert_eq!(walk.blocked_before_destination, None);
        assert_eq!(walk.destination_blocker, None);
    }

    #[test]
    fn actor_line_of_sight_blocking_walk_blocks_tile_object_marker_without_exception() {
        let actor = ActorTraceRecord {
            position: TracePoint::new(2, 2),
            flags_2d: 0,
            flags_30: 0,
        };
        let records = [
            TraceListRecord {
                next: None,
                word_08: 0x1000,
                child_head_14: Some(1),
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
        ];
        let blocked_tile = TracePoint::new(3, 3);
        let walk =
            actor_line_of_sight_blocking_walk(actor, TracePoint::new(5, 5), &records, |_| {
                ActorLineOfSightMapTileState {
                    tile: tile_with_word6(0),
                    word0_head: Some(0),
                    word4_head: None,
                }
            });

        assert_eq!(walk.checked_tiles, [blocked_tile]);
        assert_eq!(
            walk.blocked_before_destination,
            Some(ActorLineOfSightTileBlocker {
                position: blocked_tile,
                feature: ActorLineOfSightBlockingFeature::Word0TraceBlockerMarkerWithoutException,
            })
        );
    }

    #[test]
    fn actor_line_of_sight_blocking_walk_bypass_skips_selected_blockers() {
        let actor = ActorTraceRecord {
            position: TracePoint::new(2, 2),
            flags_2d: RECORD_FLAG_BYPASS_PASSABILITY,
            flags_30: 0,
        };
        let records = [
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
            TraceListRecord {
                next: None,
                word_08: 0x1000,
                child_head_14: Some(2),
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
        ];
        let walk =
            actor_line_of_sight_blocking_walk(actor, TracePoint::new(5, 5), &records, |_| {
                ActorLineOfSightMapTileState {
                    tile: tile_with_word6(TILE_WORD6_BLOCKED_3),
                    word0_head: Some(1),
                    word4_head: Some(0),
                }
            });

        assert_eq!(
            walk.checked_tiles,
            [
                TracePoint::new(3, 3),
                TracePoint::new(4, 4),
                TracePoint::new(5, 5),
            ]
        );
        assert_eq!(walk.blocked_before_destination, None);
        assert_eq!(walk.destination_blocker, None);
    }

    #[test]
    fn actor_line_of_sight_blocking_walk_word6_8_ignores_bypass() {
        let actor = ActorTraceRecord {
            position: TracePoint::new(2, 2),
            flags_2d: RECORD_FLAG_BYPASS_PASSABILITY,
            flags_30: 0,
        };
        let blocked_tile = TracePoint::new(4, 4);
        let walk =
            actor_line_of_sight_blocking_walk(actor, TracePoint::new(5, 5), &[], |position| {
                ActorLineOfSightMapTileState {
                    tile: tile_with_word6(if position == blocked_tile {
                        TILE_WORD6_BLOCKED_8
                    } else {
                        0
                    }),
                    word0_head: None,
                    word4_head: None,
                }
            });

        assert_eq!(
            walk.blocked_before_destination,
            Some(ActorLineOfSightTileBlocker {
                position: blocked_tile,
                feature: ActorLineOfSightBlockingFeature::TileWord6Blocked8,
            })
        );
    }

    #[test]
    fn actor_line_of_sight_blocking_walk_records_destination_blocker_as_success_path() {
        let actor = ActorTraceRecord {
            position: TracePoint::new(2, 2),
            flags_2d: 0,
            flags_30: 0,
        };
        let destination = TracePoint::new(5, 5);
        let walk = actor_line_of_sight_blocking_walk(actor, destination, &[], |position| {
            ActorLineOfSightMapTileState {
                tile: tile_with_word6(if position == destination {
                    TILE_WORD6_BLOCKED_8
                } else {
                    0
                }),
                word0_head: None,
                word4_head: None,
            }
        });

        assert_eq!(
            walk.checked_tiles,
            [TracePoint::new(3, 3), TracePoint::new(4, 4), destination,]
        );
        assert_eq!(walk.blocked_before_destination, None);
        assert_eq!(
            walk.destination_blocker,
            Some(ActorLineOfSightTileBlocker {
                position: destination,
                feature: ActorLineOfSightBlockingFeature::TileWord6Blocked8,
            })
        );
    }

    #[test]
    fn entity_trace_precheck_matches_original_early_rejects() {
        let source = TraceRecord::default();
        let disabled = TraceRecord {
            flags_30: RECORD_FLAG_DISABLED,
            ..TraceRecord::default()
        };

        assert!(entity_trace_precheck(
            Some(source),
            TracePoint::new(5, 5),
            TracePoint::new(17, 17)
        ));
        assert!(!entity_trace_precheck(
            None,
            TracePoint::new(5, 5),
            TracePoint::new(6, 6)
        ));
        assert!(!entity_trace_precheck(
            Some(source),
            TracePoint::new(5, 5),
            TracePoint::new(18, 5)
        ));
        assert!(!entity_trace_precheck(
            Some(disabled),
            TracePoint::new(5, 5),
            TracePoint::new(6, 6)
        ));
    }

    #[test]
    fn actor_trace_precheck_matches_original_early_rejects() {
        let actor = ActorTraceRecord {
            position: TracePoint::new(5, 5),
            flags_2d: 0,
            flags_30: 0,
        };

        assert!(actor_trace_precheck(actor, TracePoint::new(17, 17)));
        assert!(!actor_trace_precheck(
            ActorTraceRecord {
                position: TracePoint::new(0, 5),
                ..actor
            },
            TracePoint::new(5, 5)
        ));
        assert!(!actor_trace_precheck(actor, TracePoint::new(18, 5)));
        assert!(!actor_trace_precheck(
            ActorTraceRecord {
                flags_30: RECORD_FLAG_DISABLED,
                ..actor
            },
            TracePoint::new(6, 6)
        ));
    }

    #[test]
    fn destination_record_allowed_matches_original_flag_gate() {
        let source = TraceRecord::default();
        let privileged_source = TraceRecord {
            flags_2d: RECORD_FLAG_CAN_ENTER_RESTRICTED_DESTINATION,
            flags_30: 0,
        };
        let destination = TraceRecord::default();
        let restricted_destination = TraceRecord {
            flags_2d: RECORD_FLAG_RESTRICTED_DESTINATION,
            flags_30: 0,
        };

        assert!(destination_record_allowed(source, destination));
        assert!(!destination_record_allowed(source, restricted_destination));
        assert!(destination_record_allowed(
            privileged_source,
            restricted_destination
        ));
    }

    #[test]
    fn line_of_sight_destination_score_threshold_matches_original_compare() {
        assert_eq!(line_of_sight_destination_score_threshold(0), 100);
        assert_eq!(line_of_sight_destination_score_threshold(30), 70);
        assert_eq!(line_of_sight_destination_score_threshold(125), -25);

        assert!(!line_of_sight_destination_score_allows(30, 69));
        assert!(line_of_sight_destination_score_allows(30, 70));
        assert!(line_of_sight_destination_score_allows(125, -25));
        assert_eq!(
            line_of_sight_destination_score_gate(30, 69),
            LineOfSightDestinationScoreGate::DestinationScoreTooLow {
                threshold: 70,
                destination_score: 69,
            }
        );
        assert_eq!(
            line_of_sight_destination_score_gate(30, 70),
            LineOfSightDestinationScoreGate::Allowed
        );
    }

    #[test]
    fn entity_line_of_sight_destination_gate_matches_original_final_checks() {
        let source = TraceRecord::default();
        let destination = TraceRecord::default();
        let restricted_destination = TraceRecord {
            flags_2d: RECORD_FLAG_RESTRICTED_DESTINATION,
            flags_30: 0,
        };
        let privileged_source = TraceRecord {
            flags_2d: RECORD_FLAG_CAN_ENTER_RESTRICTED_DESTINATION,
            flags_30: 0,
        };

        assert_eq!(
            entity_line_of_sight_destination_gate(source, None, 30, 80),
            EntityLineOfSightDestinationGate::MissingDestinationRecord
        );
        assert_eq!(
            entity_line_of_sight_destination_gate(source, Some(destination), 30, 69),
            EntityLineOfSightDestinationGate::DestinationScoreTooLow {
                threshold: 70,
                destination_score: 69,
            }
        );
        assert_eq!(
            entity_line_of_sight_destination_gate(source, Some(restricted_destination), 30, 70,),
            EntityLineOfSightDestinationGate::RestrictedDestination
        );
        assert_eq!(
            entity_line_of_sight_destination_gate(
                privileged_source,
                Some(restricted_destination),
                30,
                70,
            ),
            EntityLineOfSightDestinationGate::Allowed
        );
    }

    #[test]
    fn source_line_of_sight_effect_score_uses_descriptor_base_and_direct_effects() {
        let effects = [
            SpawnChildRecord {
                next: Some(1),
                word_0e: 0x1234,
                word_12: 70,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: Some(2),
                word_0e: SOURCE_LINE_OF_SIGHT_EFFECT_CODE,
                word_12: 5,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: None,
                word_0e: SOURCE_LINE_OF_SIGHT_EFFECT_CODE,
                word_12: 2,
                ..SpawnChildRecord::default()
            },
        ];

        assert_eq!(
            source_line_of_sight_effect_score(
                4,
                Some(0),
                None,
                &effects,
                &[],
                unused_adventure_effect_callback
            ),
            11
        );
    }

    #[test]
    fn source_line_of_sight_effect_score_applies_default_score_floor() {
        assert_eq!(
            source_line_of_sight_effect_score(
                1,
                None,
                None,
                &[],
                &[],
                unused_adventure_effect_callback
            ),
            ADVENTURE_EFFECT_SCORE_FLOOR_DEFAULT
        );
    }

    #[test]
    fn adventure_effect_score_callback_replaces_current_effect_score() {
        let effects = [SpawnChildRecord {
            word_0a: 7,
            word_0e: SOURCE_LINE_OF_SIGHT_EFFECT_CODE,
            word_12: 99,
            ..SpawnChildRecord::default()
        }];
        let mut callback_requests = Vec::new();

        let score = adventure_effect_score(
            10,
            SOURCE_LINE_OF_SIGHT_EFFECT_CODE,
            Some(0),
            None,
            &effects,
            &[],
            |request| {
                callback_requests.push(request);
                request.current_adventure_effect_score + 20
            },
        );

        assert_eq!(score, 30);
        assert_eq!(
            callback_requests,
            [AdventureEffectCallbackRequest {
                adventure_effect_record_index: 0,
                effect_code_word_0e: SOURCE_LINE_OF_SIGHT_EFFECT_CODE,
                effect_callback_selector_word_0a: 7,
                current_adventure_effect_score: 10,
            }]
        );
    }

    #[test]
    fn adventure_effect_score_scans_related_roguelike_effect_lists() {
        let effects = [
            SpawnChildRecord {
                next: Some(1),
                word_0e: SOURCE_LINE_OF_SIGHT_EFFECT_CODE,
                word_12: 4,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: None,
                word_0e: 0x1234,
                word_12: 100,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: None,
                word_0e: SOURCE_LINE_OF_SIGHT_EFFECT_CODE,
                word_12: 6,
                ..SpawnChildRecord::default()
            },
        ];
        let related_records = [
            TraceListRecord {
                next: Some(1),
                word_08: 0,
                child_head_14: Some(0),
            },
            TraceListRecord {
                next: None,
                word_08: 0,
                child_head_14: Some(2),
            },
        ];
        let mut related_slots = empty_adventure_effect_related_slots();
        related_slots[5] = Some(0);

        assert_eq!(
            adventure_effect_score(
                3,
                SOURCE_LINE_OF_SIGHT_EFFECT_CODE,
                None,
                Some(&related_slots),
                &effects,
                &related_records,
                unused_adventure_effect_callback
            ),
            13
        );
    }

    #[test]
    fn adventure_effect_score_skips_first_two_related_slots_for_primary_effect() {
        let effects = [
            SpawnChildRecord {
                word_0e: ADVENTURE_EFFECT_SKIP_FIRST_TWO_RELATED_SLOTS_CODE,
                word_12: 20,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                word_0e: ADVENTURE_EFFECT_SKIP_FIRST_TWO_RELATED_SLOTS_CODE,
                word_12: 7,
                ..SpawnChildRecord::default()
            },
        ];
        let related_records = [
            TraceListRecord {
                next: None,
                word_08: 0,
                child_head_14: Some(0),
            },
            TraceListRecord {
                next: None,
                word_08: 0,
                child_head_14: Some(0),
            },
            TraceListRecord {
                next: None,
                word_08: 0,
                child_head_14: Some(1),
            },
        ];
        let mut related_slots = empty_adventure_effect_related_slots();
        related_slots[0] = Some(0);
        related_slots[1] = Some(1);
        related_slots[2] = Some(2);

        assert_eq!(
            adventure_effect_score(
                3,
                ADVENTURE_EFFECT_SKIP_FIRST_TWO_RELATED_SLOTS_CODE,
                None,
                Some(&related_slots),
                &effects,
                &related_records,
                unused_adventure_effect_callback
            ),
            10
        );
    }

    #[test]
    fn adventure_effect_score_skips_duplicate_first_related_slot_for_pair_effect_codes() {
        let related_records = [TraceListRecord {
            next: None,
            word_08: 0,
            child_head_14: Some(0),
        }];
        let mut related_slots = empty_adventure_effect_related_slots();
        related_slots[0] = Some(0);
        related_slots[1] = Some(0);

        let code_409_effects = [SpawnChildRecord {
            word_0e: ADVENTURE_EFFECT_DUPLICATE_FIRST_RELATED_SLOT_CODE_B,
            word_12: (-2i16) as u16,
            ..SpawnChildRecord::default()
        }];
        assert_eq!(
            adventure_effect_score(
                0,
                ADVENTURE_EFFECT_DUPLICATE_FIRST_RELATED_SLOT_CODE_B,
                None,
                Some(&related_slots),
                &code_409_effects,
                &related_records,
                unused_adventure_effect_callback
            ),
            -2
        );

        let code_408_effects = [SpawnChildRecord {
            word_0e: ADVENTURE_EFFECT_DUPLICATE_FIRST_RELATED_SLOT_CODE_A,
            word_12: 4,
            ..SpawnChildRecord::default()
        }];
        assert_eq!(
            adventure_effect_score(
                3,
                ADVENTURE_EFFECT_DUPLICATE_FIRST_RELATED_SLOT_CODE_A,
                None,
                Some(&related_slots),
                &code_408_effects,
                &related_records,
                unused_adventure_effect_callback
            ),
            7
        );
    }

    #[test]
    fn adventure_effect_score_floor_has_dos_effect_code_exceptions() {
        assert_eq!(
            adventure_effect_score(
                1,
                0x1234,
                None,
                None,
                &[],
                &[],
                unused_adventure_effect_callback
            ),
            ADVENTURE_EFFECT_SCORE_FLOOR_DEFAULT
        );
        assert_eq!(
            adventure_effect_score(
                1,
                ADVENTURE_EFFECT_NO_SCORE_FLOOR_CODE,
                None,
                None,
                &[],
                &[],
                unused_adventure_effect_callback
            ),
            1
        );
        assert_eq!(
            adventure_effect_score(
                1,
                ADVENTURE_EFFECT_DUPLICATE_FIRST_RELATED_SLOT_CODE_B,
                None,
                None,
                &[],
                &[],
                unused_adventure_effect_callback
            ),
            1
        );
    }

    const HEX_HALLUCINATION_STATUS_APPLIER_DESCRIPTOR: ActorStatusApplierDescriptor =
        ActorStatusApplierDescriptor {
            flags_word_09: STATUS_APPLIER_FLAG_SET_ACTOR_STATE_FLAGS
                | STATUS_APPLIER_FLAG_NO_DUPLICATE_CHILD
                | 0x0400
                | STATUS_APPLIER_FLAG_DURATION_DIVIDE_BY_TEN_PLUS_ONE,
            child_parameter_word_0b: 0x1009,
            child_kind_word_15: 0x0096,
            actor_flag_or_effect_code_word_17: 0x0010,
            timer_scale_word_19: 20,
            child_callback_selector_word_1f: 0,
        };

    const CHARM_STATUS_APPLIER_DESCRIPTOR: ActorStatusApplierDescriptor =
        ActorStatusApplierDescriptor {
            flags_word_09: STATUS_APPLIER_FLAG_NO_DUPLICATE_CHILD
                | STATUS_APPLIER_FLAG_SUPPRESS_CHILD_PARAMETER,
            child_parameter_word_0b: 0x1009,
            child_kind_word_15: 0x0030,
            actor_flag_or_effect_code_word_17: 0x03fe,
            timer_scale_word_19: 500,
            child_callback_selector_word_1f: ADVENTURE_EFFECT_CALLBACK_CHARMED_RANDOM_STEP_SELECTOR,
        };

    #[test]
    fn actor_status_applier_plans_hex_hallucination_child_and_removal_event() {
        assert_eq!(
            plan_actor_status_applier(
                0,
                0x809c,
                0,
                20,
                HEX_HALLUCINATION_STATUS_APPLIER_DESCRIPTOR,
                None,
            ),
            ActorStatusApplierPlan {
                descriptor_index: 0x009c,
                skip_reason: None,
                transformed_magnitude_word_12: 3,
                child_application: Some(ActorStatusChildApplication::CreateChild {
                    child_effect: SpawnEffectSpec {
                        word_08: 0x0096,
                        word_0a: 0,
                        word_0e: 0,
                        word_10: 0x1009,
                        word_12: 3,
                    },
                    owned_actor_state_mask_2d: 0x10,
                    owned_actor_status_mask_30: 0,
                }),
                removal_schedule: Some(ActorStatusRemovalSchedule {
                    event_kind_word_0c: STATUS_APPLIER_NORMAL_REMOVAL_EVENT_KIND,
                    delay_ticks_word_14: 400,
                    extension_decrement_word_1a: 0,
                }),
                dos_return: 0,
            }
        );
    }

    #[test]
    fn actor_status_applier_plans_charm_child_with_callback_and_no_actor_flags() {
        assert_eq!(
            plan_actor_status_applier(0, 0x800b, 0, 20, CHARM_STATUS_APPLIER_DESCRIPTOR, None),
            ActorStatusApplierPlan {
                descriptor_index: 0x000b,
                skip_reason: None,
                transformed_magnitude_word_12: 20,
                child_application: Some(ActorStatusChildApplication::CreateChild {
                    child_effect: SpawnEffectSpec {
                        word_08: 0x0030,
                        word_0a: ADVENTURE_EFFECT_CALLBACK_CHARMED_RANDOM_STEP_SELECTOR,
                        word_0e: 0x03fe,
                        word_10: 0,
                        word_12: 20,
                    },
                    owned_actor_state_mask_2d: 0,
                    owned_actor_status_mask_30: 0,
                }),
                removal_schedule: Some(ActorStatusRemovalSchedule {
                    event_kind_word_0c: STATUS_APPLIER_NORMAL_REMOVAL_EVENT_KIND,
                    delay_ticks_word_14: 10_000,
                    extension_decrement_word_1a: 0,
                }),
                dos_return: 0,
            }
        );
    }

    #[test]
    fn actor_status_applier_no_duplicate_child_returns_before_status_tail() {
        assert_eq!(
            plan_actor_status_applier(
                0,
                0x809c,
                0,
                20,
                HEX_HALLUCINATION_STATUS_APPLIER_DESCRIPTOR,
                Some(7),
            ),
            ActorStatusApplierPlan {
                descriptor_index: 0x009c,
                skip_reason: None,
                transformed_magnitude_word_12: 3,
                child_application: Some(ActorStatusChildApplication::ExistingChildNoOp {
                    child_kind_word_08: 0x0096,
                    existing_child_record_index: 7,
                }),
                removal_schedule: None,
                dos_return: 0,
            }
        );
    }

    #[test]
    fn actor_status_applier_extension_reuses_child_and_schedules_ae_event() {
        let descriptor = ActorStatusApplierDescriptor {
            flags_word_09: STATUS_APPLIER_FLAG_EXTEND_EXISTING_CHILD,
            child_parameter_word_0b: 0x2222,
            child_kind_word_15: 0x0044,
            actor_flag_or_effect_code_word_17: 0x0418,
            timer_scale_word_19: 5,
            child_callback_selector_word_1f: 0,
        };

        assert_eq!(
            plan_actor_status_applier(0, 0x8044, 0, 6, descriptor, Some(3)),
            ActorStatusApplierPlan {
                descriptor_index: 0x0044,
                skip_reason: None,
                transformed_magnitude_word_12: 6,
                child_application: Some(ActorStatusChildApplication::ExtendExistingChild {
                    child_kind_word_08: 0x0044,
                    existing_child_record_index: 3,
                    added_magnitude_word_12: 6,
                }),
                removal_schedule: Some(ActorStatusRemovalSchedule {
                    event_kind_word_0c: STATUS_APPLIER_EXTEND_REMOVAL_EVENT_KIND,
                    delay_ticks_word_14: 30,
                    extension_decrement_word_1a: 6,
                }),
                dos_return: 0,
            }
        );
    }

    #[test]
    fn actor_status_applier_skips_timer_for_trigger_or_descriptor_skip_flags() {
        let descriptor = ActorStatusApplierDescriptor {
            flags_word_09: STATUS_APPLIER_FLAG_SKIP_TIMER_SCHEDULING,
            child_parameter_word_0b: 0,
            child_kind_word_15: 0x0044,
            actor_flag_or_effect_code_word_17: 0x0418,
            timer_scale_word_19: 5,
            child_callback_selector_word_1f: 0,
        };
        assert_eq!(
            plan_actor_status_applier(0, 0x8044, 0, 6, descriptor, None).removal_schedule,
            None
        );

        let descriptor = ActorStatusApplierDescriptor {
            flags_word_09: 0,
            ..descriptor
        };
        assert_eq!(
            plan_actor_status_applier(
                0,
                0x8044,
                STATUS_APPLIER_TRIGGER_FLAG_SKIP_TIMER_SCHEDULING,
                6,
                descriptor,
                None,
            )
            .removal_schedule,
            None
        );
    }

    #[test]
    fn actor_status_applier_preserves_original_word_arithmetic() {
        assert_eq!(
            actor_status_applier_magnitude_word_12(
                STATUS_APPLIER_FLAG_DURATION_DIVIDE_BY_TEN_PLUS_ONE
                    | STATUS_APPLIER_FLAG_DURATION_TIMES_FOUR
                    | STATUS_APPLIER_FLAG_NEGATE_DURATION,
                20,
            ),
            (-12i16) as u16
        );
        assert_eq!(
            actor_status_applier_timer_delay_word_14(500, 200),
            100_000u32 as u16
        );
    }

    #[test]
    fn actor_status_applier_inactive_and_sentinel_paths_return_one() {
        assert_eq!(
            plan_actor_status_applier(
                RECORD_FLAG_DISABLED,
                0x809c,
                0,
                20,
                HEX_HALLUCINATION_STATUS_APPLIER_DESCRIPTOR,
                None,
            )
            .skip_reason,
            Some(ActorStatusApplierSkipReason::SourceActorInactive)
        );
        assert_eq!(
            plan_actor_status_applier(
                0,
                0x809c,
                0x0080,
                20,
                HEX_HALLUCINATION_STATUS_APPLIER_DESCRIPTOR,
                None,
            ),
            ActorStatusApplierPlan {
                descriptor_index: 0x009c,
                skip_reason: Some(ActorStatusApplierSkipReason::TriggeringEffectSentinel),
                transformed_magnitude_word_12: 3,
                child_application: None,
                removal_schedule: None,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn scheduled_status_extension_event_subtracts_and_reports_current_actor_message() {
        assert_eq!(
            resolve_scheduled_status_extension_event(
                4,
                0,
                true,
                9,
                0,
                10,
                3,
                Some(ScheduledStatusExtensionNextChild {
                    child_kind_word_08: STATUS_EXTENSION_MESSAGE_CHILD_KIND,
                    descriptor_index_word_12: 0x009c,
                }),
            ),
            ScheduledStatusExtensionOutcome {
                skip_reason: None,
                remaining_magnitude_word_12: 7,
                current_actor_message_descriptor_index: Some(0x009c),
                removal_call: None,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn scheduled_status_extension_event_removes_child_when_word_reaches_zero() {
        assert_eq!(
            resolve_scheduled_status_extension_event(4, 0, true, 9, 0, 6, 6, None),
            ScheduledStatusExtensionOutcome {
                skip_reason: None,
                remaining_magnitude_word_12: 0,
                current_actor_message_descriptor_index: None,
                removal_call: Some(ScheduledStatusExtensionCall::RemoveStatusChild {
                    source_actor_record_index: 4,
                    status_child_record_index: 9,
                }),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn scheduled_status_extension_event_uses_raw_word_subtract_not_signed_floor() {
        assert_eq!(
            resolve_scheduled_status_extension_event(4, 0, false, 9, 0, 5, 6, None),
            ScheduledStatusExtensionOutcome {
                skip_reason: None,
                remaining_magnitude_word_12: 0xffff,
                current_actor_message_descriptor_index: None,
                removal_call: None,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn scheduled_status_extension_event_skip_paths_do_not_mutate_magnitude() {
        assert_eq!(
            resolve_scheduled_status_extension_event(4, 0, true, 9, 0x0080, 10, 3, None),
            ScheduledStatusExtensionOutcome {
                skip_reason: Some(ScheduledStatusExtensionSkipReason::StatusChildSentinel),
                remaining_magnitude_word_12: 10,
                current_actor_message_descriptor_index: None,
                removal_call: None,
                dos_return: 1,
            }
        );
        assert_eq!(
            resolve_scheduled_status_extension_event(
                4,
                RECORD_FLAG_DISABLED,
                true,
                9,
                0,
                10,
                3,
                None,
            ),
            ScheduledStatusExtensionOutcome {
                skip_reason: Some(ScheduledStatusExtensionSkipReason::SourceActorInactive),
                remaining_magnitude_word_12: 10,
                current_actor_message_descriptor_index: None,
                removal_call: None,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn scheduled_status_removal_event_skip_paths_leave_lists_untouched() {
        // `6bfe`: inactive source.
        assert_eq!(
            resolve_scheduled_status_removal_event(RECORD_FLAG_DISABLED, true, true, 0, &[]),
            ScheduledStatusRemovalOutcome {
                skip_reason: Some(ScheduledStatusRemovalSkipReason::SourceActorInactive),
                flag_clears: Vec::new(),
                unlinked_and_freed: false,
                refreshed_current_actor: false,
                dos_return: 1,
            }
        );
        // `6c08`: null child pointer.
        assert_eq!(
            resolve_scheduled_status_removal_event(0, true, false, 0, &[]),
            ScheduledStatusRemovalOutcome {
                skip_reason: Some(ScheduledStatusRemovalSkipReason::StatusChildNull),
                flag_clears: Vec::new(),
                unlinked_and_freed: false,
                refreshed_current_actor: false,
                dos_return: 1,
            }
        );
        // `6c10`: sentinel child (`+0x0c == 0x80`).
        assert_eq!(
            resolve_scheduled_status_removal_event(
                0,
                true,
                true,
                STATUS_CHILD_SENTINEL_WORD_0C,
                &[],
            ),
            ScheduledStatusRemovalOutcome {
                skip_reason: Some(ScheduledStatusRemovalSkipReason::StatusChildSentinel),
                flag_clears: Vec::new(),
                unlinked_and_freed: false,
                refreshed_current_actor: false,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn scheduled_status_removal_event_non_current_actor_only_unlinks() {
        // A monster's status child: no `0x49` processing, just unlink + free,
        // and no current-actor refresh.
        let chain = [StatusRemovalChainChild {
            kind_word_08: 0x0030,
            flags_word_0c: STATUS_CHILD_CONTINUATION_FLAG_0C,
            descriptor: Some(StatusRemovalDescriptor {
                flags_word_09: STATUS_APPLIER_FLAG_SET_ACTOR_STATE_FLAGS,
                actor_flag_mask_word_17: 0x10,
                has_wear_off_message: true,
            }),
        }];
        assert_eq!(
            resolve_scheduled_status_removal_event(0, false, true, 0, &chain),
            ScheduledStatusRemovalOutcome {
                skip_reason: None,
                flag_clears: Vec::new(),
                unlinked_and_freed: true,
                refreshed_current_actor: false,
                dos_return: 0,
            }
        );
    }

    #[test]
    fn scheduled_status_removal_event_current_actor_clears_state_flags_and_messages() {
        // Charm-style status: primary `0x30` record links a `0x49` metadata
        // record whose descriptor sets `+0x2d` state flags (`0x4000`) with a
        // wear-off message.
        let chain = [
            StatusRemovalChainChild {
                kind_word_08: 0x0030,
                flags_word_0c: STATUS_CHILD_CONTINUATION_FLAG_0C,
                descriptor: None,
            },
            StatusRemovalChainChild {
                kind_word_08: STATUS_EXTENSION_MESSAGE_CHILD_KIND,
                flags_word_0c: 0,
                descriptor: Some(StatusRemovalDescriptor {
                    flags_word_09: STATUS_APPLIER_FLAG_SET_ACTOR_STATE_FLAGS,
                    actor_flag_mask_word_17: 0x10,
                    has_wear_off_message: true,
                }),
            },
        ];
        assert_eq!(
            resolve_scheduled_status_removal_event(0, true, true, 0, &chain),
            ScheduledStatusRemovalOutcome {
                skip_reason: None,
                flag_clears: vec![StatusRemovalFlagClear {
                    cleared_state_mask_2d: 0x10,
                    cleared_status_mask_30: 0,
                    wear_off_message: true,
                    redraw_all_actors: false,
                    redraw_whole_map: false,
                }],
                unlinked_and_freed: true,
                refreshed_current_actor: true,
                dos_return: 0,
            }
        );
    }

    #[test]
    fn scheduled_status_removal_event_blind_status_clears_status_byte_and_recomputes_vision() {
        // Blindness-style status: descriptor sets `+0x30` status flags (`0x8000`)
        // and requests a full visibility recompute (`0x400`) plus actor redraw
        // (`0x200`) as the obscuring status wears off.
        let chain = [StatusRemovalChainChild {
            kind_word_08: STATUS_EXTENSION_MESSAGE_CHILD_KIND,
            flags_word_0c: 0,
            descriptor: Some(StatusRemovalDescriptor {
                flags_word_09: STATUS_APPLIER_FLAG_SET_ACTOR_STATUS_FLAGS
                    | STATUS_REMOVAL_FLAG_REDRAW_ACTORS
                    | STATUS_REMOVAL_FLAG_REDRAW_WHOLE_MAP,
                actor_flag_mask_word_17: ADVENTURE_RECORD_FLAG_BLINDNESS,
                has_wear_off_message: false,
            }),
        }];
        assert_eq!(
            resolve_scheduled_status_removal_event(0, true, true, 0, &chain),
            ScheduledStatusRemovalOutcome {
                skip_reason: None,
                flag_clears: vec![StatusRemovalFlagClear {
                    cleared_state_mask_2d: 0,
                    cleared_status_mask_30: ADVENTURE_RECORD_FLAG_BLINDNESS,
                    wear_off_message: false,
                    redraw_all_actors: true,
                    redraw_whole_map: true,
                }],
                unlinked_and_freed: true,
                refreshed_current_actor: true,
                dos_return: 0,
            }
        );
    }

    #[test]
    fn attach_source_status_effect_child_matches_selector_32_empty_child_list() {
        let mut source = SpawnedRecord::default();
        let mut spawn_children = Vec::new();

        let outcome = attach_source_status_effect_child(&mut source, &mut spawn_children, 0x1234);

        assert_eq!(
            outcome,
            AdventureStatusChildAttachmentOutcome {
                child_index: 0,
                child_effect: SpawnEffectSpec {
                    word_08: ADVENTURE_STATUS_CHILD_KIND,
                    word_0a: ADVENTURE_STATUS_CHILD_CALLBACK_SELECTOR,
                    word_0e: ADVENTURE_STATUS_CHILD_EFFECT_CODE,
                    word_10: 0,
                    word_12: 0x1234,
                },
                dos_return: 0,
            }
        );
        assert_eq!(source.child_head, Some(0));
        assert_eq!(
            spawn_children,
            [SpawnChildRecord {
                next: None,
                previous: None,
                word_08: ADVENTURE_STATUS_CHILD_KIND,
                word_0a: ADVENTURE_STATUS_CHILD_CALLBACK_SELECTOR,
                word_0c: 0,
                word_0e: ADVENTURE_STATUS_CHILD_EFFECT_CODE,
                word_10: 0,
                word_12: 0x1234,
            }]
        );
    }

    #[test]
    fn attach_source_status_effect_child_matches_selector_32_prepend_path() {
        let mut source = SpawnedRecord {
            child_head: Some(0),
            ..SpawnedRecord::default()
        };
        let mut spawn_children = vec![SpawnChildRecord {
            word_08: 0x040a,
            word_0e: 0x040a,
            word_12: 7,
            ..SpawnChildRecord::default()
        }];

        let outcome = attach_source_status_effect_child(&mut source, &mut spawn_children, 0xfffe);

        assert_eq!(outcome.child_index, 1);
        assert_eq!(outcome.dos_return, 0);
        assert_eq!(source.child_head, Some(1));
        assert_eq!(spawn_children[1].next, Some(0));
        assert_eq!(spawn_children[1].previous, None);
        assert_eq!(spawn_children[0].previous, Some(1));
        assert_eq!(spawn_children[0].next, None);
        assert_eq!(
            spawn_children[1],
            SpawnChildRecord {
                next: Some(0),
                previous: None,
                word_08: ADVENTURE_STATUS_CHILD_KIND,
                word_0a: ADVENTURE_STATUS_CHILD_CALLBACK_SELECTOR,
                word_0c: 0,
                word_0e: ADVENTURE_STATUS_CHILD_EFFECT_CODE,
                word_10: 0,
                word_12: 0xfffe,
            }
        );
    }

    #[test]
    fn charmed_random_step_effect_matches_selector_37_activation_miss() {
        let mut direction_roll_calls = 0;

        assert_eq!(
            charmed_random_step_effect(4, true, 2, || {
                direction_roll_calls += 1;
                Direction::Right.keypad() as u16
            }),
            CharmedRandomStepOutcome {
                activation_roll_1_to_20: 2,
                rejected_center_direction_rolls: 0,
                message: None,
                player_control_call: None,
                movement_direction: None,
                direction_call: None,
                movement_call: None,
                dos_return: 0,
            }
        );
        assert_eq!(direction_roll_calls, 0);
    }

    #[test]
    fn charmed_random_step_effect_matches_selector_37_current_actor_path() {
        let direction_rolls = [
            RANDOM_MOVE_CENTER_KEYPAD_ROLL,
            RANDOM_MOVE_CENTER_KEYPAD_ROLL,
            Direction::DownRight.keypad() as u16,
        ];
        let mut direction_rolls = direction_rolls.into_iter();

        assert_eq!(
            charmed_random_step_effect(4, true, CHARMED_RANDOM_STEP_TRIGGER_ROLL, || {
                direction_rolls.next().unwrap()
            }),
            CharmedRandomStepOutcome {
                activation_roll_1_to_20: CHARMED_RANDOM_STEP_TRIGGER_ROLL,
                rejected_center_direction_rolls: 2,
                message: Some(CharmedRandomStepMessage::YouAreStillCharmed),
                player_control_call: Some(
                    CharmedRandomStepPlayerControlCall::ResetMonsterControlFlags {
                        source_record_index: 4,
                        control_mode: CHARMED_CONTROL_FLAGS_MODE_STILL_CHARMED,
                    },
                ),
                movement_direction: Some(Direction::DownRight),
                direction_call: Some(CharmedRandomStepDirectionCall::SetActorDirection {
                    source_record_index: 4,
                    direction: Direction::DownRight,
                }),
                movement_call: Some(CharmedRandomStepMovementCall::FinishActorTurnUpkeep {
                    source_record_index: 4,
                }),
                dos_return: 1,
            }
        );
        assert_eq!(direction_rolls.next(), None);
    }

    #[test]
    fn charmed_random_step_effect_matches_selector_37_monster_path() {
        assert_eq!(
            charmed_random_step_effect(8, false, CHARMED_RANDOM_STEP_TRIGGER_ROLL, || {
                Direction::Up.keypad() as u16
            }),
            CharmedRandomStepOutcome {
                activation_roll_1_to_20: CHARMED_RANDOM_STEP_TRIGGER_ROLL,
                rejected_center_direction_rolls: 0,
                message: None,
                player_control_call: None,
                movement_direction: Some(Direction::Up),
                direction_call: Some(CharmedRandomStepDirectionCall::SetActorDirection {
                    source_record_index: 8,
                    direction: Direction::Up,
                }),
                movement_call: Some(CharmedRandomStepMovementCall::FinishActorTurnUpkeep {
                    source_record_index: 8,
                }),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn confused_random_step_effect_matches_selector_80_activation_miss() {
        let mut target_links = ConfusedActorTargetLinks {
            pending_target_record_index: Some(12),
            active_target_record_index: Some(8),
        };
        let mut direction_roll_calls = 0;

        assert_eq!(
            confused_random_step_effect(4, true, 2, &mut target_links, || {
                direction_roll_calls += 1;
                Direction::Right.keypad() as u16
            }),
            ConfusedRandomStepOutcome {
                activation_roll_1_to_20: 2,
                target_refresh: None,
                rejected_center_direction_rolls: 0,
                message: None,
                movement_direction: None,
                direction_call: None,
                movement_call: None,
                dos_return: 0,
            }
        );
        assert_eq!(direction_roll_calls, 0);
        assert_eq!(
            target_links,
            ConfusedActorTargetLinks {
                pending_target_record_index: Some(12),
                active_target_record_index: Some(8),
            }
        );
    }

    #[test]
    fn confused_random_step_effect_matches_selector_80_target_refresh_short_circuit() {
        let mut target_links = ConfusedActorTargetLinks {
            pending_target_record_index: Some(12),
            active_target_record_index: Some(8),
        };
        let mut direction_roll_calls = 0;

        assert_eq!(
            confused_random_step_effect(4, true, 1, &mut target_links, || {
                direction_roll_calls += 1;
                Direction::Right.keypad() as u16
            }),
            ConfusedRandomStepOutcome {
                activation_roll_1_to_20: 1,
                target_refresh: Some(ConfusedRandomStepTargetRefresh {
                    copied_target_record_index: 12,
                }),
                rejected_center_direction_rolls: 0,
                message: None,
                movement_direction: None,
                direction_call: None,
                movement_call: None,
                dos_return: 0,
            }
        );
        assert_eq!(direction_roll_calls, 0);
        assert_eq!(
            target_links,
            ConfusedActorTargetLinks {
                pending_target_record_index: Some(12),
                active_target_record_index: Some(12),
            }
        );
    }

    #[test]
    fn confused_random_step_effect_matches_selector_80_null_pending_target_keeps_active_target() {
        let mut target_links = ConfusedActorTargetLinks {
            pending_target_record_index: None,
            active_target_record_index: Some(12),
        };

        assert_eq!(
            confused_random_step_effect(4, false, 1, &mut target_links, || {
                Direction::Right.keypad() as u16
            }),
            ConfusedRandomStepOutcome {
                activation_roll_1_to_20: 1,
                target_refresh: None,
                rejected_center_direction_rolls: 0,
                message: None,
                movement_direction: Some(Direction::Right),
                direction_call: Some(ConfusedRandomStepDirectionCall::SetActorDirection {
                    source_record_index: 4,
                    direction: Direction::Right,
                }),
                movement_call: Some(ConfusedRandomStepMovementCall::FinishActorTurnUpkeep {
                    source_record_index: 4,
                }),
                dos_return: 1,
            }
        );
        assert_eq!(
            target_links,
            ConfusedActorTargetLinks {
                pending_target_record_index: None,
                active_target_record_index: Some(12),
            }
        );
    }

    #[test]
    fn confused_random_step_effect_matches_selector_80_current_actor_message_path() {
        let mut target_links = ConfusedActorTargetLinks {
            pending_target_record_index: Some(12),
            active_target_record_index: Some(12),
        };
        let direction_roll = Direction::DownRight.keypad() as u16;

        assert_eq!(
            confused_random_step_effect(4, true, 1, &mut target_links, || direction_roll),
            ConfusedRandomStepOutcome {
                activation_roll_1_to_20: 1,
                target_refresh: None,
                rejected_center_direction_rolls: 0,
                message: Some(ConfusedRandomStepMessage::WhaHuh),
                movement_direction: Some(Direction::DownRight),
                direction_call: Some(ConfusedRandomStepDirectionCall::SetActorDirection {
                    source_record_index: 4,
                    direction: Direction::DownRight,
                }),
                movement_call: Some(ConfusedRandomStepMovementCall::FinishActorTurnUpkeep {
                    source_record_index: 4,
                }),
                dos_return: 1,
            }
        );
        assert_eq!(
            target_links,
            ConfusedActorTargetLinks {
                pending_target_record_index: Some(12),
                active_target_record_index: Some(12),
            }
        );
    }

    #[test]
    fn confused_random_step_effect_matches_selector_80_monster_path_rejects_center_keypad() {
        let mut target_links = ConfusedActorTargetLinks::default();
        let direction_rolls = [
            RANDOM_MOVE_CENTER_KEYPAD_ROLL,
            Direction::UpLeft.keypad() as u16,
        ];
        let mut direction_rolls = direction_rolls.into_iter();

        assert_eq!(
            confused_random_step_effect(8, false, 1, &mut target_links, || {
                direction_rolls.next().unwrap()
            }),
            ConfusedRandomStepOutcome {
                activation_roll_1_to_20: 1,
                target_refresh: None,
                rejected_center_direction_rolls: 1,
                message: None,
                movement_direction: Some(Direction::UpLeft),
                direction_call: Some(ConfusedRandomStepDirectionCall::SetActorDirection {
                    source_record_index: 8,
                    direction: Direction::UpLeft,
                }),
                movement_call: Some(ConfusedRandomStepMovementCall::FinishActorTurnUpkeep {
                    source_record_index: 8,
                }),
                dos_return: 1,
            }
        );
        assert_eq!(direction_rolls.next(), None);
        assert_eq!(target_links, ConfusedActorTargetLinks::default());
    }

    #[test]
    fn regenerate_actor_hit_points_effect_matches_selector_66_player_message_path() {
        let mut hit_points = RegeneratingActorHitPoints {
            max_hit_points_word_0e: 50,
            current_hit_points_word_10: 40,
            regeneration_rate_byte_28: 25,
        };
        let mut roll_calls = 0;

        assert_eq!(
            regenerate_actor_hit_points_effect(4, true, false, &mut hit_points, || {
                roll_calls += 1;
                5
            }),
            HitPointRegenerationOutcome {
                message_roll_1_to_10: Some(5),
                message: Some(HitPointRegenerationMessage::PlayerRegenerates),
                monster_name_call: None,
                regeneration_amount: 3,
                unclamped_current_hit_points_word_10: 43,
                dos_return: 0,
            }
        );
        assert_eq!(roll_calls, 1);
        assert_eq!(hit_points.current_hit_points_word_10, 43);
    }

    #[test]
    fn regenerate_actor_hit_points_effect_matches_selector_66_visible_monster_message_path() {
        let mut hit_points = RegeneratingActorHitPoints {
            max_hit_points_word_0e: 50,
            current_hit_points_word_10: 20,
            regeneration_rate_byte_28: 19,
        };

        assert_eq!(
            regenerate_actor_hit_points_effect(8, false, true, &mut hit_points, || 5),
            HitPointRegenerationOutcome {
                message_roll_1_to_10: Some(5),
                message: Some(HitPointRegenerationMessage::MonsterRegenerates),
                monster_name_call: Some(HitPointRegenerationCall::ResolveMonsterName {
                    source_record_index: 8,
                }),
                regeneration_amount: 2,
                unclamped_current_hit_points_word_10: 22,
                dos_return: 0,
            }
        );
        assert_eq!(hit_points.current_hit_points_word_10, 22);
    }

    #[test]
    fn regenerate_actor_hit_points_effect_matches_selector_66_hidden_monster_heals_silently() {
        let mut hit_points = RegeneratingActorHitPoints {
            max_hit_points_word_0e: 50,
            current_hit_points_word_10: 20,
            regeneration_rate_byte_28: 19,
        };
        let mut roll_calls = 0;

        assert_eq!(
            regenerate_actor_hit_points_effect(8, false, false, &mut hit_points, || {
                roll_calls += 1;
                5
            }),
            HitPointRegenerationOutcome {
                message_roll_1_to_10: None,
                message: None,
                monster_name_call: None,
                regeneration_amount: 2,
                unclamped_current_hit_points_word_10: 22,
                dos_return: 0,
            }
        );
        assert_eq!(roll_calls, 0);
        assert_eq!(hit_points.current_hit_points_word_10, 22);
    }

    #[test]
    fn regenerate_actor_hit_points_effect_matches_selector_66_signed_clamp_after_add() {
        let mut hit_points = RegeneratingActorHitPoints {
            max_hit_points_word_0e: 50,
            current_hit_points_word_10: 48,
            regeneration_rate_byte_28: 25,
        };

        assert_eq!(
            regenerate_actor_hit_points_effect(4, true, false, &mut hit_points, || 6),
            HitPointRegenerationOutcome {
                message_roll_1_to_10: Some(6),
                message: None,
                monster_name_call: None,
                regeneration_amount: 3,
                unclamped_current_hit_points_word_10: 51,
                dos_return: 0,
            }
        );
        assert_eq!(hit_points.current_hit_points_word_10, 50);
    }

    #[test]
    fn regenerate_actor_hit_points_effect_matches_selector_66_full_actor_skips_message_roll() {
        let mut hit_points = RegeneratingActorHitPoints {
            max_hit_points_word_0e: 50,
            current_hit_points_word_10: 50,
            regeneration_rate_byte_28: 25,
        };
        let mut roll_calls = 0;

        assert_eq!(
            regenerate_actor_hit_points_effect(4, true, false, &mut hit_points, || {
                roll_calls += 1;
                5
            }),
            HitPointRegenerationOutcome {
                message_roll_1_to_10: None,
                message: None,
                monster_name_call: None,
                regeneration_amount: 3,
                unclamped_current_hit_points_word_10: 53,
                dos_return: 0,
            }
        );
        assert_eq!(roll_calls, 0);
        assert_eq!(hit_points.current_hit_points_word_10, 50);
    }

    #[test]
    fn regenerate_actor_hit_points_effect_matches_selector_66_wrapped_negative_hp_avoids_clamp() {
        let mut hit_points = RegeneratingActorHitPoints {
            max_hit_points_word_0e: 0x7fff,
            current_hit_points_word_10: 0x7fff,
            regeneration_rate_byte_28: 0,
        };
        let mut roll_calls = 0;

        assert_eq!(
            regenerate_actor_hit_points_effect(4, true, false, &mut hit_points, || {
                roll_calls += 1;
                5
            }),
            HitPointRegenerationOutcome {
                message_roll_1_to_10: None,
                message: None,
                monster_name_call: None,
                regeneration_amount: 1,
                unclamped_current_hit_points_word_10: 0x8000,
                dos_return: 0,
            }
        );
        assert_eq!(roll_calls, 0);
        assert_eq!(hit_points.current_hit_points_word_10, 0x8000);
    }

    #[test]
    fn random_move_effect_matches_selector_61_activation_reject() {
        let mut direction_roll_calls = 0;

        let outcome = random_move_effect(RANDOM_MOVE_ACTIVATION_MINIMUM - 1, || {
            direction_roll_calls += 1;
            1
        });

        assert_eq!(
            outcome,
            RandomMoveEffectOutcome {
                activation_roll_1_to_10: RANDOM_MOVE_ACTIVATION_MINIMUM - 1,
                rejected_center_direction_rolls: 0,
                movement_direction: None,
                dos_return: RandomMoveEffectDosReturn::ImmediateZero,
            }
        );
        assert_eq!(direction_roll_calls, 0);
    }

    #[test]
    fn random_move_effect_matches_selector_61_rejects_center_keypad_rolls() {
        let direction_rolls = [
            RANDOM_MOVE_CENTER_KEYPAD_ROLL,
            RANDOM_MOVE_CENTER_KEYPAD_ROLL,
            Direction::UpLeft.keypad() as u16,
        ];
        let mut direction_rolls = direction_rolls.into_iter();

        assert_eq!(
            random_move_effect(RANDOM_MOVE_ACTIVATION_MINIMUM, || {
                direction_rolls.next().unwrap()
            }),
            RandomMoveEffectOutcome {
                activation_roll_1_to_10: RANDOM_MOVE_ACTIVATION_MINIMUM,
                rejected_center_direction_rolls: 2,
                movement_direction: Some(Direction::UpLeft),
                dos_return: RandomMoveEffectDosReturn::FromDirectionalMovement,
            }
        );
        assert_eq!(direction_rolls.next(), None);
    }

    #[test]
    fn random_move_effect_matches_selector_61_allows_high_activation_roll() {
        assert_eq!(
            random_move_effect(RANDOM_MOVE_ACTIVATION_ROLL_LIMIT, || {
                Direction::UpRight.keypad() as u16
            }),
            RandomMoveEffectOutcome {
                activation_roll_1_to_10: RANDOM_MOVE_ACTIVATION_ROLL_LIMIT,
                rejected_center_direction_rolls: 0,
                movement_direction: Some(Direction::UpRight),
                dos_return: RandomMoveEffectDosReturn::FromDirectionalMovement,
            }
        );
    }

    #[test]
    fn dispel_spirit_cloud_effect_matches_selector_81_found_branch() {
        assert_eq!(
            dispel_spirit_cloud_effect(4, 0x1200, 0x3400, Some(9)),
            SpiritCloudDispelOutcome {
                lookup_request: SpiritCloudLookupRequest {
                    code: SPIRIT_CLOUD_EFFECT_LOOKUP_CODE,
                    source_word_08: 0x1200,
                    source_word_0a: 0x3400,
                },
                dispel_call: Some(SpiritCloudDispelCall::ApplySpiritCloudRemoval {
                    source_record_index: 4,
                    spirit_cloud_record_index: 9,
                }),
                message: SpiritCloudDispelMessage::DarkCloudDissipates,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn dispel_spirit_cloud_effect_matches_selector_81_missing_branch() {
        assert_eq!(
            dispel_spirit_cloud_effect(4, 0x1200, 0x3400, None),
            SpiritCloudDispelOutcome {
                lookup_request: SpiritCloudLookupRequest {
                    code: SPIRIT_CLOUD_EFFECT_LOOKUP_CODE,
                    source_word_08: 0x1200,
                    source_word_0a: 0x3400,
                },
                dispel_call: None,
                message: SpiritCloudDispelMessage::NoSpiritFound,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn reduce_fear_status_effect_matches_selector_28_no_fear_records() {
        let mut source_effect_head = Some(0);
        let mut effect_records = [SpawnChildRecord {
            word_08: 0x1234,
            word_12: 7,
            ..SpawnChildRecord::default()
        }];

        assert_eq!(
            reduce_fear_status_effect(4, &mut source_effect_head, &mut effect_records, 10),
            FearStatusReductionOutcome {
                lookup_word_08: FEAR_STATUS_EFFECT_WORD_08,
                removed_status_records: vec![],
                removal_calls: vec![],
                partially_reduced_status_record: None,
                remaining_reduction_word_12: 10,
                message: FearStatusReductionMessage::YouAreNotAfraid,
                dos_return: 0,
            }
        );
        assert_eq!(source_effect_head, Some(0));
        assert_eq!(effect_records[0].word_12, 7);
    }

    #[test]
    fn reduce_fear_status_effect_matches_selector_28_consumes_single_fear_record() {
        let mut source_effect_head = Some(0);
        let mut effect_records = [SpawnChildRecord {
            word_08: FEAR_STATUS_EFFECT_WORD_08,
            word_12: 4,
            ..SpawnChildRecord::default()
        }];

        assert_eq!(
            reduce_fear_status_effect(4, &mut source_effect_head, &mut effect_records, 10),
            FearStatusReductionOutcome {
                lookup_word_08: FEAR_STATUS_EFFECT_WORD_08,
                removed_status_records: vec![0],
                removal_calls: vec![FearStatusReductionCall::RemoveFearStatus {
                    source_record_index: 4,
                    fear_status_record_index: 0,
                }],
                partially_reduced_status_record: None,
                remaining_reduction_word_12: 6,
                message: FearStatusReductionMessage::YouAreNotAfraid,
                dos_return: 0,
            }
        );
        assert_eq!(source_effect_head, None);
        assert_eq!(effect_records[0].next, None);
        assert_eq!(effect_records[0].previous, None);
    }

    #[test]
    fn reduce_fear_status_effect_matches_selector_28_partially_reduces_stronger_fear_record() {
        let mut source_effect_head = Some(0);
        let mut effect_records = [SpawnChildRecord {
            word_08: FEAR_STATUS_EFFECT_WORD_08,
            word_12: 8,
            ..SpawnChildRecord::default()
        }];

        assert_eq!(
            reduce_fear_status_effect(4, &mut source_effect_head, &mut effect_records, 5),
            FearStatusReductionOutcome {
                lookup_word_08: FEAR_STATUS_EFFECT_WORD_08,
                removed_status_records: vec![],
                removal_calls: vec![],
                partially_reduced_status_record: Some(0),
                remaining_reduction_word_12: 5u16.wrapping_sub(8),
                message: FearStatusReductionMessage::YouAreLessAfraid,
                dos_return: 0,
            }
        );
        assert_eq!(source_effect_head, Some(0));
        assert_eq!(effect_records[0].word_12, 3);
    }

    #[test]
    fn reduce_fear_status_effect_matches_selector_28_zero_reduction_leaves_fear_record() {
        let mut source_effect_head = Some(0);
        let mut effect_records = [SpawnChildRecord {
            word_08: FEAR_STATUS_EFFECT_WORD_08,
            word_12: 8,
            ..SpawnChildRecord::default()
        }];

        assert_eq!(
            reduce_fear_status_effect(4, &mut source_effect_head, &mut effect_records, 0),
            FearStatusReductionOutcome {
                lookup_word_08: FEAR_STATUS_EFFECT_WORD_08,
                removed_status_records: vec![],
                removal_calls: vec![],
                partially_reduced_status_record: None,
                remaining_reduction_word_12: 0,
                message: FearStatusReductionMessage::YouAreLessAfraid,
                dos_return: 0,
            }
        );
        assert_eq!(source_effect_head, Some(0));
        assert_eq!(effect_records[0].word_12, 8);
    }

    #[test]
    fn reduce_fear_status_effect_matches_selector_28_partial_after_removal_uses_original_magnitude()
    {
        let mut source_effect_head = Some(0);
        let mut effect_records = [
            SpawnChildRecord {
                next: Some(1),
                previous: None,
                word_08: FEAR_STATUS_EFFECT_WORD_08,
                word_12: 3,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: None,
                previous: Some(0),
                word_08: FEAR_STATUS_EFFECT_WORD_08,
                word_12: 10,
                ..SpawnChildRecord::default()
            },
        ];

        assert_eq!(
            reduce_fear_status_effect(4, &mut source_effect_head, &mut effect_records, 5),
            FearStatusReductionOutcome {
                lookup_word_08: FEAR_STATUS_EFFECT_WORD_08,
                removed_status_records: vec![0],
                removal_calls: vec![FearStatusReductionCall::RemoveFearStatus {
                    source_record_index: 4,
                    fear_status_record_index: 0,
                }],
                partially_reduced_status_record: Some(1),
                remaining_reduction_word_12: 2u16.wrapping_sub(10),
                message: FearStatusReductionMessage::YouAreLessAfraid,
                dos_return: 0,
            }
        );
        assert_eq!(source_effect_head, Some(1));
        assert_eq!(effect_records[0].next, None);
        assert_eq!(effect_records[1].previous, None);
        assert_eq!(effect_records[1].word_12, 5);
    }

    #[test]
    fn reduce_fear_status_effect_matches_selector_28_exact_reduction_with_more_fear_left() {
        let mut source_effect_head = Some(0);
        let mut effect_records = [
            SpawnChildRecord {
                next: Some(1),
                previous: None,
                word_08: FEAR_STATUS_EFFECT_WORD_08,
                word_12: 5,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: None,
                previous: Some(0),
                word_08: FEAR_STATUS_EFFECT_WORD_08,
                word_12: 9,
                ..SpawnChildRecord::default()
            },
        ];

        assert_eq!(
            reduce_fear_status_effect(4, &mut source_effect_head, &mut effect_records, 5),
            FearStatusReductionOutcome {
                lookup_word_08: FEAR_STATUS_EFFECT_WORD_08,
                removed_status_records: vec![0],
                removal_calls: vec![FearStatusReductionCall::RemoveFearStatus {
                    source_record_index: 4,
                    fear_status_record_index: 0,
                }],
                partially_reduced_status_record: None,
                remaining_reduction_word_12: 0,
                message: FearStatusReductionMessage::YouAreLessAfraid,
                dos_return: 0,
            }
        );
        assert_eq!(source_effect_head, Some(1));
        assert_eq!(effect_records[1].word_12, 9);
    }

    #[test]
    fn fear_turn_away_effect_matches_selector_93_stronger_gated_actor_resists() {
        assert_eq!(
            fear_turn_away_effect(
                7,
                3,
                FearTurnAwayAffectedActor {
                    actor_kind_byte_27: FEAR_TURN_AWAY_RESIST_KIND_3,
                    power_level_byte_28: 12,
                },
                11,
                true,
            ),
            FearTurnAwayOutcome {
                checked_power_resistance: true,
                resisted_by_power: true,
                message: Some(FearTurnAwayMessage::ItHasNoEffect),
                running_away_call: None,
                dos_return: 0,
            }
        );
    }

    #[test]
    fn fear_turn_away_effect_matches_selector_93_silent_resistance_for_non_current_caster() {
        assert_eq!(
            fear_turn_away_effect(
                7,
                3,
                FearTurnAwayAffectedActor {
                    actor_kind_byte_27: FEAR_TURN_AWAY_RESIST_KIND_9,
                    power_level_byte_28: 20,
                },
                4,
                false,
            ),
            FearTurnAwayOutcome {
                checked_power_resistance: true,
                resisted_by_power: true,
                message: None,
                running_away_call: None,
                dos_return: 0,
            }
        );
    }

    #[test]
    fn fear_turn_away_effect_matches_selector_93_equal_power_succeeds() {
        assert_eq!(
            fear_turn_away_effect(
                7,
                3,
                FearTurnAwayAffectedActor {
                    actor_kind_byte_27: FEAR_TURN_AWAY_RESIST_KIND_5,
                    power_level_byte_28: 12,
                },
                12,
                true,
            ),
            FearTurnAwayOutcome {
                checked_power_resistance: true,
                resisted_by_power: false,
                message: Some(FearTurnAwayMessage::ItTurnsAndRuns),
                running_away_call: Some(FearTurnAwayCall::ApplyRunningAwayFear {
                    affected_actor_record_index: 7,
                    triggering_effect_record_index: 3,
                }),
                dos_return: 0,
            }
        );
    }

    #[test]
    fn fear_turn_away_effect_matches_selector_93_non_gated_actor_kind_always_turns() {
        assert_eq!(
            fear_turn_away_effect(
                7,
                3,
                FearTurnAwayAffectedActor {
                    actor_kind_byte_27: 4,
                    power_level_byte_28: 200,
                },
                1,
                false,
            ),
            FearTurnAwayOutcome {
                checked_power_resistance: false,
                resisted_by_power: false,
                message: None,
                running_away_call: Some(FearTurnAwayCall::ApplyRunningAwayFear {
                    affected_actor_record_index: 7,
                    triggering_effect_record_index: 3,
                }),
                dos_return: 0,
            }
        );
    }

    #[test]
    fn interaction_display_glyph_uses_subtype_sensitive_actor_kind() {
        assert_eq!(
            plan_interaction_display_glyph(0, INTERACTION_DISPLAY_GLYPH_SUBTYPE_GATE, b'?'),
            InteractionDisplayGlyphPlan {
                checked_actor_kinds: INTERACTION_DISPLAY_GLYPH_KIND_TABLE,
                original_display_glyph: b'?',
                override_display_glyph: Some(INTERACTION_DISPLAY_GLYPH_SUBTYPE_MATCH),
                display_glyph_after: INTERACTION_DISPLAY_GLYPH_SUBTYPE_MATCH,
            }
        );
        assert_eq!(
            plan_interaction_display_glyph(0, INTERACTION_DISPLAY_GLYPH_SUBTYPE_GATE - 1, b'?'),
            InteractionDisplayGlyphPlan {
                checked_actor_kinds: INTERACTION_DISPLAY_GLYPH_KIND_TABLE,
                original_display_glyph: b'?',
                override_display_glyph: Some(INTERACTION_DISPLAY_GLYPH_SUBTYPE_DEFAULT),
                display_glyph_after: INTERACTION_DISPLAY_GLYPH_SUBTYPE_DEFAULT,
            }
        );
    }

    #[test]
    fn interaction_display_glyph_uses_recovered_fixed_kind_table() {
        for (actor_kind, display_glyph) in INTERACTION_DISPLAY_GLYPH_FIXED_OVERRIDES {
            assert_eq!(
                interaction_display_glyph_override(actor_kind, 0),
                Some(display_glyph)
            );
        }
    }

    #[test]
    fn interaction_display_glyph_preserves_unknown_actor_kind() {
        assert_eq!(
            plan_interaction_display_glyph(4, INTERACTION_DISPLAY_GLYPH_SUBTYPE_GATE, b'@'),
            InteractionDisplayGlyphPlan {
                checked_actor_kinds: INTERACTION_DISPLAY_GLYPH_KIND_TABLE,
                original_display_glyph: b'@',
                override_display_glyph: None,
                display_glyph_after: b'@',
            }
        );
    }

    #[test]
    fn interaction_alignment_name_uses_actor_alignment_without_illusion() {
        let mut random_rolls = 0;

        assert_eq!(
            plan_interaction_alignment_name(6, false, || {
                random_rolls += 1;
                1
            }),
            InteractionAlignmentNamePlan {
                checked_illusion_disguise_effect_code: INTERACTION_ILLUSION_DISGUISE_EFFECT_CODE,
                illusion_disguise_effect_present: false,
                random_alignment_roll_1_to_9: None,
                alignment_table_index: 6,
                alignment_name: Some("lawful evil"),
            }
        );
        assert_eq!(random_rolls, 0);
    }

    #[test]
    fn interaction_alignment_name_randomizes_disguised_illusion_alignment() {
        assert_eq!(
            plan_interaction_alignment_name(6, true, || 3),
            InteractionAlignmentNamePlan {
                checked_illusion_disguise_effect_code: INTERACTION_ILLUSION_DISGUISE_EFFECT_CODE,
                illusion_disguise_effect_present: true,
                random_alignment_roll_1_to_9: Some(3),
                alignment_table_index: 2,
                alignment_name: Some("chaotic good"),
            }
        );
    }

    #[test]
    fn interaction_alignment_name_table_matches_recovered_alignment_strings() {
        assert_eq!(
            INTERACTION_ALIGNMENT_NAMES,
            [
                "lawful good",
                "neutral good",
                "chaotic good",
                "lawful neutral",
                "neutral neutral",
                "chaotic neutral",
                "lawful evil",
                "neutral evil",
                "chaotic evil",
            ]
        );
        assert_eq!(
            plan_interaction_alignment_name(9, false, || {
                panic!("valid actor alignment path should not roll")
            }),
            InteractionAlignmentNamePlan {
                checked_illusion_disguise_effect_code: INTERACTION_ILLUSION_DISGUISE_EFFECT_CODE,
                illusion_disguise_effect_present: false,
                random_alignment_roll_1_to_9: None,
                alignment_table_index: 9,
                alignment_name: None,
            }
        );
    }

    #[test]
    fn interaction_corpse_description_appends_recovered_suffix_to_actor_name() {
        assert_eq!(
            plan_interaction_corpse_description(2, 4, "green dragon"),
            InteractionCorpseDescriptionPlan {
                actor_kind: 2,
                actor_subtype: 4,
                resolved_actor_name: "green dragon".to_owned(),
                suffix: INTERACTION_CORPSE_DESCRIPTION_SUFFIX,
                description: "green dragon corpse".to_owned(),
            }
        );
    }

    #[test]
    fn interaction_corpse_description_preserves_original_suffix_spacing() {
        assert_eq!(INTERACTION_CORPSE_DESCRIPTION_SUFFIX, " corpse");
        assert_eq!(
            plan_interaction_corpse_description(7, 0, "townsperson").description,
            "townsperson corpse"
        );
    }

    #[test]
    fn interaction_description_prelude_custom_description_effect_takes_priority() {
        let actor = InteractionDescriptionActorState {
            actor_record_index: 11,
            position: TracePoint::new(23, 17),
            actor_kind: 8,
            actor_subtype: 0,
            display_glyph: b'?',
        };

        assert_eq!(
            plan_interaction_description_prelude(
                actor,
                Some(InteractionCustomDescriptionEffect {
                    effect_record_index: 5,
                    table_index_word_12: 9,
                }),
                Some(6),
                true,
            ),
            InteractionDescriptionPreludePlan {
                checked_custom_description_effect_code: INTERACTION_CUSTOM_DESCRIPTION_EFFECT_CODE,
                checked_illusion_disguise_effect_code: None,
                checked_revealing_sight_effect_code: None,
                text_source: InteractionDescriptionTextSource::CustomDescriptionEffect {
                    effect_record_index: 5,
                    table_index_word_12: 9,
                },
                message: None,
                illusion_removal_call: None,
                aux_dirty_position: None,
                display_glyph_plan: None,
                falls_through_to_normal_description: false,
            }
        );
    }

    #[test]
    fn interaction_description_prelude_without_illusion_continues_normal_description() {
        let actor = InteractionDescriptionActorState {
            actor_record_index: 11,
            position: TracePoint::new(23, 17),
            actor_kind: 8,
            actor_subtype: 0,
            display_glyph: b'?',
        };

        assert_eq!(
            plan_interaction_description_prelude(actor, None, None, false),
            InteractionDescriptionPreludePlan {
                checked_custom_description_effect_code: INTERACTION_CUSTOM_DESCRIPTION_EFFECT_CODE,
                checked_illusion_disguise_effect_code: Some(
                    INTERACTION_ILLUSION_DISGUISE_EFFECT_CODE
                ),
                checked_revealing_sight_effect_code: None,
                text_source: InteractionDescriptionTextSource::NormalDescription,
                message: None,
                illusion_removal_call: None,
                aux_dirty_position: None,
                display_glyph_plan: None,
                falls_through_to_normal_description: true,
            }
        );
    }

    #[test]
    fn interaction_description_prelude_hidden_illusion_uses_disguised_townsperson_name() {
        let actor = InteractionDescriptionActorState {
            actor_record_index: 11,
            position: TracePoint::new(23, 17),
            actor_kind: 8,
            actor_subtype: 0,
            display_glyph: b'?',
        };

        assert_eq!(INTERACTION_ILLUSION_DISGUISED_NAME, "townsperson");
        assert_eq!(
            plan_interaction_description_prelude(actor, None, Some(6), false),
            InteractionDescriptionPreludePlan {
                checked_custom_description_effect_code: INTERACTION_CUSTOM_DESCRIPTION_EFFECT_CODE,
                checked_illusion_disguise_effect_code: Some(
                    INTERACTION_ILLUSION_DISGUISE_EFFECT_CODE
                ),
                checked_revealing_sight_effect_code: Some(
                    INTERACTION_ILLUSION_REVEALING_SIGHT_EFFECT_CODE
                ),
                text_source: InteractionDescriptionTextSource::IllusionDisguisedTownsperson,
                message: None,
                illusion_removal_call: None,
                aux_dirty_position: None,
                display_glyph_plan: None,
                falls_through_to_normal_description: false,
            }
        );
    }

    #[test]
    fn interaction_description_prelude_reveals_illusion_and_updates_display_glyph() {
        let actor = InteractionDescriptionActorState {
            actor_record_index: 11,
            position: TracePoint::new(23, 17),
            actor_kind: 8,
            actor_subtype: 0,
            display_glyph: b'?',
        };

        assert_eq!(
            INTERACTION_ILLUSION_REVEAL_MESSAGE,
            "you see through the illusion!"
        );
        assert_eq!(
            plan_interaction_description_prelude(actor, None, Some(6), true),
            InteractionDescriptionPreludePlan {
                checked_custom_description_effect_code: INTERACTION_CUSTOM_DESCRIPTION_EFFECT_CODE,
                checked_illusion_disguise_effect_code: Some(
                    INTERACTION_ILLUSION_DISGUISE_EFFECT_CODE
                ),
                checked_revealing_sight_effect_code: Some(
                    INTERACTION_ILLUSION_REVEALING_SIGHT_EFFECT_CODE
                ),
                text_source: InteractionDescriptionTextSource::NormalDescription,
                message: Some(InteractionDescriptionMessage::PlayerSeesThroughIllusion),
                illusion_removal_call: Some(InteractionDescriptionCall::RemoveIllusionDisguise {
                    actor_record_index: 11,
                    illusion_effect_record_index: 6,
                }),
                aux_dirty_position: Some(TracePoint::new(23, 17)),
                display_glyph_plan: Some(InteractionDisplayGlyphPlan {
                    checked_actor_kinds: INTERACTION_DISPLAY_GLYPH_KIND_TABLE,
                    original_display_glyph: b'?',
                    override_display_glyph: Some(0xeb),
                    display_glyph_after: 0xeb,
                }),
                falls_through_to_normal_description: true,
            }
        );
    }

    #[test]
    fn running_away_fear_effect_matches_original_direction_from_caster() {
        let mut fallback_roll_calls = 0;

        assert_eq!(
            running_away_fear_effect(7, 3, 0x1234, true, false, Some(Direction::UpRight), || {
                fallback_roll_calls += 1;
                Direction::Down.keypad() as u16
            },),
            RunningAwayFearOutcome {
                direction_source: RunningAwayFearDirectionSource::AwayFromCaster,
                rejected_center_direction_rolls: 0,
                selected_direction: Direction::UpRight,
                control_call: RunningAwayFearControlCall::ResetMonsterControlFlags {
                    affected_actor_record_index: 7,
                    control_mode: RUNNING_AWAY_FEAR_CONTROL_MODE,
                },
                child_effect_call: RunningAwayFearChildEffectCall::AttachRunningAwayChild {
                    affected_actor_record_index: 7,
                    triggering_effect_record_index: 3,
                    child_effect: SpawnEffectSpec {
                        word_08: RUNNING_AWAY_FEAR_CHILD_WORD_08,
                        word_0a: RUNNING_AWAY_FEAR_CHILD_CALLBACK_SELECTOR,
                        word_0e: RUNNING_AWAY_FEAR_CHILD_EFFECT_CODE,
                        word_10: 0x1234,
                        word_12: Direction::UpRight.keypad() as u16,
                    },
                },
                monster_name_call: None,
                message: Some(RunningAwayFearMessage::YouAreRunningAway),
                dos_return: 1,
            }
        );
        assert_eq!(fallback_roll_calls, 0);
    }

    #[test]
    fn running_away_fear_effect_matches_original_random_visible_monster_path() {
        let fallback_rolls = [
            RANDOM_MOVE_CENTER_KEYPAD_ROLL,
            RANDOM_MOVE_CENTER_KEYPAD_ROLL,
            Direction::DownLeft.keypad() as u16,
        ];
        let mut fallback_rolls = fallback_rolls.into_iter();

        let outcome = running_away_fear_effect(7, 3, 0x0008, false, true, None, || {
            fallback_rolls.next().unwrap()
        });

        assert_eq!(
            outcome,
            RunningAwayFearOutcome {
                direction_source: RunningAwayFearDirectionSource::RandomFallback,
                rejected_center_direction_rolls: 2,
                selected_direction: Direction::DownLeft,
                control_call: RunningAwayFearControlCall::ResetMonsterControlFlags {
                    affected_actor_record_index: 7,
                    control_mode: RUNNING_AWAY_FEAR_CONTROL_MODE,
                },
                child_effect_call: RunningAwayFearChildEffectCall::AttachRunningAwayChild {
                    affected_actor_record_index: 7,
                    triggering_effect_record_index: 3,
                    child_effect: SpawnEffectSpec {
                        word_08: RUNNING_AWAY_FEAR_CHILD_WORD_08,
                        word_0a: RUNNING_AWAY_FEAR_CHILD_CALLBACK_SELECTOR,
                        word_0e: RUNNING_AWAY_FEAR_CHILD_EFFECT_CODE,
                        word_10: 0x0008,
                        word_12: Direction::DownLeft.keypad() as u16,
                    },
                },
                monster_name_call: Some(RunningAwayFearMonsterNameCall::ResolveMonsterName {
                    affected_actor_record_index: 7,
                },),
                message: Some(RunningAwayFearMessage::MonsterRunsAway),
                dos_return: 1,
            }
        );
        assert_eq!(fallback_rolls.next(), None);
    }

    #[test]
    fn running_away_status_effect_matches_selector_140_current_actor_recovers() {
        assert_eq!(
            running_away_status_effect(
                7,
                3,
                Direction::UpRight,
                RUNNING_AWAY_STATUS_RECOVERY_MAX_EXCLUSIVE - 1,
                true,
                false,
                false,
                TracePoint { x: 12, y: 9 },
                0x40,
            ),
            RunningAwayStatusOutcome {
                movement_call: RunningAwayStatusMovementCall::MoveActorInDirection {
                    affected_actor_record_index: 7,
                    direction: Direction::UpRight,
                },
                recovery_roll_1_to_10: RUNNING_AWAY_STATUS_RECOVERY_MAX_EXCLUSIVE - 1,
                removal_call: Some(RunningAwayStatusRemovalCall::RemoveRunningAwayStatus {
                    affected_actor_record_index: 7,
                    running_away_effect_record_index: 3,
                },),
                monster_name_call: None,
                current_actor_screen_check_call: None,
                current_actor_trail_render_call: None,
                current_actor_display_refresh_call: None,
                message: Some(RunningAwayStatusMessage::YouAreMoreInControlOfYourFeet),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn running_away_status_effect_matches_selector_140_visible_monster_recovers() {
        assert_eq!(
            running_away_status_effect(
                7,
                3,
                Direction::Down,
                1,
                false,
                true,
                false,
                TracePoint { x: 12, y: 9 },
                0x40,
            ),
            RunningAwayStatusOutcome {
                movement_call: RunningAwayStatusMovementCall::MoveActorInDirection {
                    affected_actor_record_index: 7,
                    direction: Direction::Down,
                },
                recovery_roll_1_to_10: 1,
                removal_call: Some(RunningAwayStatusRemovalCall::RemoveRunningAwayStatus {
                    affected_actor_record_index: 7,
                    running_away_effect_record_index: 3,
                },),
                monster_name_call: Some(RunningAwayStatusMonsterNameCall::ResolveMonsterName {
                    affected_actor_record_index: 7,
                },),
                current_actor_screen_check_call: None,
                current_actor_trail_render_call: None,
                current_actor_display_refresh_call: None,
                message: Some(RunningAwayStatusMessage::MonsterRegainedControlOfFeet),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn running_away_status_effect_matches_selector_140_hidden_monster_recovers_silently() {
        assert_eq!(
            running_away_status_effect(
                7,
                3,
                Direction::Left,
                1,
                false,
                false,
                false,
                TracePoint { x: 12, y: 9 },
                0x40,
            ),
            RunningAwayStatusOutcome {
                movement_call: RunningAwayStatusMovementCall::MoveActorInDirection {
                    affected_actor_record_index: 7,
                    direction: Direction::Left,
                },
                recovery_roll_1_to_10: 1,
                removal_call: Some(RunningAwayStatusRemovalCall::RemoveRunningAwayStatus {
                    affected_actor_record_index: 7,
                    running_away_effect_record_index: 3,
                },),
                monster_name_call: None,
                current_actor_screen_check_call: None,
                current_actor_trail_render_call: None,
                current_actor_display_refresh_call: None,
                message: None,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn running_away_status_effect_matches_selector_140_current_actor_keeps_running_with_trail_render(
    ) {
        assert_eq!(
            running_away_status_effect(
                7,
                3,
                Direction::DownLeft,
                RUNNING_AWAY_STATUS_RECOVERY_MAX_EXCLUSIVE,
                true,
                false,
                false,
                TracePoint { x: 12, y: 9 },
                0x40,
            ),
            RunningAwayStatusOutcome {
                movement_call: RunningAwayStatusMovementCall::MoveActorInDirection {
                    affected_actor_record_index: 7,
                    direction: Direction::DownLeft,
                },
                recovery_roll_1_to_10: RUNNING_AWAY_STATUS_RECOVERY_MAX_EXCLUSIVE,
                removal_call: None,
                monster_name_call: None,
                current_actor_screen_check_call: Some(
                    RunningAwayStatusCurrentActorCall::CheckCurrentActorScreenState {
                        affected_actor_record_index: 7,
                    },
                ),
                current_actor_trail_render_call: Some(
                    RunningAwayStatusCurrentActorCall::RenderRunningAwayTrail {
                        position: TracePoint { x: 12, y: 9 },
                        direction: Direction::DownLeft,
                        render_mode: RUNNING_AWAY_STATUS_TRAIL_RENDER_MODE,
                        display_glyph_byte_2e: 0x40,
                    },
                ),
                current_actor_display_refresh_call: Some(
                    RunningAwayStatusCurrentActorCall::RefreshCurrentActorDisplay {
                        affected_actor_record_index: 7,
                    },
                ),
                message: Some(RunningAwayStatusMessage::YouAreStillRunningAway),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn running_away_status_effect_matches_selector_140_current_actor_screen_check_skips_trail_render(
    ) {
        assert_eq!(
            running_away_status_effect(
                7,
                3,
                Direction::DownLeft,
                RUNNING_AWAY_STATUS_RECOVERY_ROLL_LIMIT,
                true,
                false,
                true,
                TracePoint { x: 12, y: 9 },
                0x40,
            ),
            RunningAwayStatusOutcome {
                movement_call: RunningAwayStatusMovementCall::MoveActorInDirection {
                    affected_actor_record_index: 7,
                    direction: Direction::DownLeft,
                },
                recovery_roll_1_to_10: RUNNING_AWAY_STATUS_RECOVERY_ROLL_LIMIT,
                removal_call: None,
                monster_name_call: None,
                current_actor_screen_check_call: Some(
                    RunningAwayStatusCurrentActorCall::CheckCurrentActorScreenState {
                        affected_actor_record_index: 7,
                    },
                ),
                current_actor_trail_render_call: None,
                current_actor_display_refresh_call: Some(
                    RunningAwayStatusCurrentActorCall::RefreshCurrentActorDisplay {
                        affected_actor_record_index: 7,
                    },
                ),
                message: Some(RunningAwayStatusMessage::YouAreStillRunningAway),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn running_away_status_effect_matches_selector_140_non_current_actor_keeps_running_silently() {
        assert_eq!(
            running_away_status_effect(
                7,
                3,
                Direction::Right,
                RUNNING_AWAY_STATUS_RECOVERY_MAX_EXCLUSIVE,
                false,
                true,
                false,
                TracePoint { x: 12, y: 9 },
                0x40,
            ),
            RunningAwayStatusOutcome {
                movement_call: RunningAwayStatusMovementCall::MoveActorInDirection {
                    affected_actor_record_index: 7,
                    direction: Direction::Right,
                },
                recovery_roll_1_to_10: RUNNING_AWAY_STATUS_RECOVERY_MAX_EXCLUSIVE,
                removal_call: None,
                monster_name_call: None,
                current_actor_screen_check_call: None,
                current_actor_trail_render_call: None,
                current_actor_display_refresh_call: None,
                message: None,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn protect_from_evil_deity_band_score_matches_selector_144_gate_and_player_message() {
        assert_eq!(
            protect_from_evil_deity_band_score_effect(5, true, 25, 40),
            DeityProtectionScoreOutcome {
                protection_band: DeityProtectionBand::ProtectFromEvil,
                deity_gate_matched: false,
                message: None,
                adjusted_effect_score: 40,
            }
        );

        assert_eq!(
            protect_from_evil_deity_band_score_effect(6, true, 25, 40),
            DeityProtectionScoreOutcome {
                protection_band: DeityProtectionBand::ProtectFromEvil,
                deity_gate_matched: true,
                message: Some(DeityProtectionMessage::PlayerFeelsProtected),
                adjusted_effect_score: 65,
            }
        );
    }

    #[test]
    fn protect_from_evil_deity_band_score_matches_selector_144_silent_non_player_bonus() {
        assert_eq!(
            protect_from_evil_deity_band_score_effect(7, false, 25, 40),
            DeityProtectionScoreOutcome {
                protection_band: DeityProtectionBand::ProtectFromEvil,
                deity_gate_matched: true,
                message: None,
                adjusted_effect_score: 65,
            }
        );
    }

    #[test]
    fn protect_from_good_deity_band_score_matches_selector_145_gate_and_player_message() {
        assert_eq!(
            protect_from_good_deity_band_score_effect(4, true, 25, 40),
            DeityProtectionScoreOutcome {
                protection_band: DeityProtectionBand::ProtectFromGood,
                deity_gate_matched: false,
                message: None,
                adjusted_effect_score: 40,
            }
        );

        assert_eq!(
            protect_from_good_deity_band_score_effect(3, true, 25, 40),
            DeityProtectionScoreOutcome {
                protection_band: DeityProtectionBand::ProtectFromGood,
                deity_gate_matched: true,
                message: Some(DeityProtectionMessage::PlayerFeelsProtected),
                adjusted_effect_score: 65,
            }
        );
    }

    #[test]
    fn deity_protection_score_preserves_dos_word_wrapping() {
        assert_eq!(
            protect_from_good_deity_band_score_effect(0, false, 1, i16::MAX),
            DeityProtectionScoreOutcome {
                protection_band: DeityProtectionBand::ProtectFromGood,
                deity_gate_matched: true,
                message: None,
                adjusted_effect_score: i16::MIN,
            }
        );
    }

    fn light_darkness_source_actor_state() -> LightDarknessSourceActorState {
        LightDarknessSourceActorState {
            record_index: 7,
            status_word_10: 0,
            effect_tile_x_byte_0d: 12,
            effect_tile_y_byte_0e: 9,
        }
    }

    fn light_darkness_triggering_effect_state(
        effect_id_word_08: u16,
    ) -> LightDarknessTriggeringEffectState {
        LightDarknessTriggeringEffectState {
            record_index: 3,
            effect_id_word_08,
            state_flags_word_0c: 0,
        }
    }

    #[test]
    fn expire_light_darkness_effect_matches_selector_146_early_exits() {
        let effect = light_darkness_triggering_effect_state(LIGHT_SOURCE_EFFECT_WORD_08);

        assert_eq!(
            expire_light_or_darkness_source_effect(None, effect, true),
            LightDarknessExpireOutcome {
                skip_reason: Some(LightDarknessExpireSkipReason::NullSourceRecord),
                visibility_call: None,
                source_name_call: None,
                message: None,
                expire_call: None,
                dos_return: 1,
            }
        );

        assert_eq!(
            expire_light_or_darkness_source_effect(
                Some(LightDarknessSourceActorState {
                    status_word_10: LIGHT_DARKNESS_SOURCE_ACTOR_STATUS_WORD_10_SENTINEL,
                    ..light_darkness_source_actor_state()
                }),
                effect,
                true,
            ),
            LightDarknessExpireOutcome {
                skip_reason: Some(LightDarknessExpireSkipReason::SourceActorStatusWord10Sentinel),
                visibility_call: None,
                source_name_call: None,
                message: None,
                expire_call: None,
                dos_return: 1,
            }
        );

        assert_eq!(
            expire_light_or_darkness_source_effect(
                Some(light_darkness_source_actor_state()),
                LightDarknessTriggeringEffectState {
                    state_flags_word_0c: LIGHT_DARKNESS_TRIGGERING_EFFECT_STATE_WORD_0C_SENTINEL,
                    ..effect
                },
                true,
            ),
            LightDarknessExpireOutcome {
                skip_reason: Some(
                    LightDarknessExpireSkipReason::TriggeringEffectStateWord0cSentinel
                ),
                visibility_call: None,
                source_name_call: None,
                message: None,
                expire_call: None,
                dos_return: 1,
            }
        );

        assert_eq!(
            expire_light_or_darkness_source_effect(
                Some(LightDarknessSourceActorState {
                    effect_tile_x_byte_0d: 0,
                    ..light_darkness_source_actor_state()
                }),
                effect,
                true,
            ),
            LightDarknessExpireOutcome {
                skip_reason: Some(LightDarknessExpireSkipReason::MissingSourceActorEffectTile),
                visibility_call: None,
                source_name_call: None,
                message: None,
                expire_call: None,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn expire_light_darkness_effect_matches_selector_146_visible_light_message() {
        assert_eq!(
            expire_light_or_darkness_source_effect(
                Some(light_darkness_source_actor_state()),
                light_darkness_triggering_effect_state(LIGHT_SOURCE_EFFECT_WORD_08),
                true,
            ),
            LightDarknessExpireOutcome {
                skip_reason: None,
                visibility_call: Some(LightDarknessExpireCall::CheckCurrentActorCanSeeSourceTile {
                    source_effect_tile: TracePoint { x: 12, y: 9 },
                },),
                source_name_call: Some(LightDarknessExpireCall::ResolveSourceActorName {
                    source_record_index: 7,
                }),
                message: Some(LightDarknessExpireMessage::LightFromActorGoesOut),
                expire_call: Some(LightDarknessExpireCall::ExpireActorEffect {
                    source_record_index: 7,
                    effect_record_index: 3,
                },),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn expire_light_darkness_effect_matches_selector_146_visible_darkness_message() {
        assert_eq!(
            expire_light_or_darkness_source_effect(
                Some(light_darkness_source_actor_state()),
                light_darkness_triggering_effect_state(DARKNESS_SOURCE_EFFECT_WORD_08),
                true,
            ),
            LightDarknessExpireOutcome {
                skip_reason: None,
                visibility_call: Some(LightDarknessExpireCall::CheckCurrentActorCanSeeSourceTile {
                    source_effect_tile: TracePoint { x: 12, y: 9 },
                },),
                source_name_call: Some(LightDarknessExpireCall::ResolveSourceActorName {
                    source_record_index: 7,
                }),
                message: Some(LightDarknessExpireMessage::DarknessFromActorGoesOut),
                expire_call: Some(LightDarknessExpireCall::ExpireActorEffect {
                    source_record_index: 7,
                    effect_record_index: 3,
                },),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn expire_light_darkness_effect_matches_selector_146_invisible_source_expires_silently() {
        assert_eq!(
            expire_light_or_darkness_source_effect(
                Some(light_darkness_source_actor_state()),
                light_darkness_triggering_effect_state(LIGHT_SOURCE_EFFECT_WORD_08),
                false,
            ),
            LightDarknessExpireOutcome {
                skip_reason: None,
                visibility_call: Some(LightDarknessExpireCall::CheckCurrentActorCanSeeSourceTile {
                    source_effect_tile: TracePoint { x: 12, y: 9 },
                },),
                source_name_call: None,
                message: None,
                expire_call: Some(LightDarknessExpireCall::ExpireActorEffect {
                    source_record_index: 7,
                    effect_record_index: 3,
                },),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn expire_light_darkness_effect_matches_selector_146_unrecognized_effect_still_goes_out() {
        assert_eq!(
            expire_light_or_darkness_source_effect(
                Some(light_darkness_source_actor_state()),
                light_darkness_triggering_effect_state(0x9999),
                true,
            )
            .message,
            Some(LightDarknessExpireMessage::ActorSourceGoesOut)
        );
    }

    fn free_tamed_monster_source_actor_state() -> FreeTamedMonsterSourceActorState {
        FreeTamedMonsterSourceActorState {
            record_index: 17,
            flags_2d: 0,
            map_position_byte_2b_2c: TracePoint { x: 22, y: 14 },
        }
    }

    fn tamed_monster_target_links() -> TamedMonsterTargetLinks {
        TamedMonsterTargetLinks {
            pending_target_record_index: Some(29),
            active_target_record_index: Some(31),
        }
    }

    #[test]
    fn free_tamed_monster_effect_matches_selector_147_early_exits() {
        let mut disabled_links = tamed_monster_target_links();
        assert_eq!(
            release_tamed_monster_effect(
                FreeTamedMonsterSourceActorState {
                    flags_2d: RECORD_FLAG_DISABLED,
                    ..free_tamed_monster_source_actor_state()
                },
                &mut disabled_links,
                None,
                &FreeTamedMonsterChildEffectMatches::default(),
            ),
            FreeTamedMonsterOutcome {
                skip_reason: Some(FreeTamedMonsterSkipReason::SourceActorDisabled),
                control_call: None,
                cleared_tamed_target_links: false,
                message: None,
                child_effect_lookup_calls: Vec::new(),
                child_effect_removal_calls: Vec::new(),
                aux_dirty_call: None,
                dos_return: 1,
            }
        );
        assert_eq!(disabled_links, tamed_monster_target_links());

        let mut untargeted_links = TamedMonsterTargetLinks {
            pending_target_record_index: None,
            active_target_record_index: Some(31),
        };
        assert_eq!(
            release_tamed_monster_effect(
                free_tamed_monster_source_actor_state(),
                &mut untargeted_links,
                None,
                &FreeTamedMonsterChildEffectMatches::default(),
            ),
            FreeTamedMonsterOutcome {
                skip_reason: Some(FreeTamedMonsterSkipReason::NoTamedTargetPointer),
                control_call: None,
                cleared_tamed_target_links: false,
                message: None,
                child_effect_lookup_calls: Vec::new(),
                child_effect_removal_calls: Vec::new(),
                aux_dirty_call: None,
                dos_return: 1,
            }
        );
        assert_eq!(
            untargeted_links,
            TamedMonsterTargetLinks {
                pending_target_record_index: None,
                active_target_record_index: Some(31),
            }
        );

        let mut sentinel_links = tamed_monster_target_links();
        assert_eq!(
            release_tamed_monster_effect(
                free_tamed_monster_source_actor_state(),
                &mut sentinel_links,
                Some(FreeTamedMonsterTriggeringEffectState {
                    state_flags_word_0c:
                        FREE_TAMED_MONSTER_TRIGGERING_EFFECT_STATE_WORD_0C_SENTINEL,
                }),
                &FreeTamedMonsterChildEffectMatches::default(),
            ),
            FreeTamedMonsterOutcome {
                skip_reason: Some(FreeTamedMonsterSkipReason::TriggeringEffectStateWord0cSentinel),
                control_call: None,
                cleared_tamed_target_links: false,
                message: None,
                child_effect_lookup_calls: Vec::new(),
                child_effect_removal_calls: Vec::new(),
                aux_dirty_call: None,
                dos_return: 1,
            }
        );
        assert_eq!(sentinel_links, tamed_monster_target_links());
    }

    #[test]
    fn free_tamed_monster_effect_matches_selector_147_no_child_effects() {
        let mut target_links = tamed_monster_target_links();

        assert_eq!(
            release_tamed_monster_effect(
                free_tamed_monster_source_actor_state(),
                &mut target_links,
                None,
                &FreeTamedMonsterChildEffectMatches::default(),
            ),
            FreeTamedMonsterOutcome {
                skip_reason: None,
                control_call: Some(FreeTamedMonsterCall::ResetMonsterControlFlags {
                    tamed_actor_record_index: 17,
                    control_mode: FREE_TAMED_MONSTER_CONTROL_FLAGS_MODE,
                }),
                cleared_tamed_target_links: true,
                message: Some(FreeTamedMonsterMessage::ItIsFreed),
                child_effect_lookup_calls: vec![
                    FreeTamedMonsterCall::FindTamedChildEffect {
                        child_effect_word_08: TAMED_MONSTER_FOLLOW_CHILD_EFFECT_WORD_08,
                    },
                    FreeTamedMonsterCall::FindTamedChildEffect {
                        child_effect_word_08: TAMED_MONSTER_STANDOFF_CHILD_EFFECT_WORD_08,
                    },
                    FreeTamedMonsterCall::FindTamedChildEffect {
                        child_effect_word_08: TAMED_MONSTER_TARGETING_CHILD_EFFECT_WORD_08,
                    },
                ],
                child_effect_removal_calls: Vec::new(),
                aux_dirty_call: Some(FreeTamedMonsterCall::MarkTamedActorAuxTileDirty {
                    position: TracePoint { x: 22, y: 14 },
                    aux_flag_mask: AUX_FLAG_01,
                }),
                dos_return: 1,
            }
        );
        assert_eq!(target_links, TamedMonsterTargetLinks::default());
    }

    #[test]
    fn free_tamed_monster_effect_matches_selector_147_removes_tamed_child_effects() {
        let mut target_links = tamed_monster_target_links();

        assert_eq!(
            release_tamed_monster_effect(
                free_tamed_monster_source_actor_state(),
                &mut target_links,
                Some(FreeTamedMonsterTriggeringEffectState {
                    state_flags_word_0c: 0,
                }),
                &FreeTamedMonsterChildEffectMatches {
                    follow_effect_record_index: Some(41),
                    standoff_effect_record_index: Some(43),
                    targeting_effect_record_indices: vec![47, 53],
                },
            ),
            FreeTamedMonsterOutcome {
                skip_reason: None,
                control_call: Some(FreeTamedMonsterCall::ResetMonsterControlFlags {
                    tamed_actor_record_index: 17,
                    control_mode: FREE_TAMED_MONSTER_CONTROL_FLAGS_MODE,
                }),
                cleared_tamed_target_links: true,
                message: Some(FreeTamedMonsterMessage::ItIsFreed),
                child_effect_lookup_calls: vec![
                    FreeTamedMonsterCall::FindTamedChildEffect {
                        child_effect_word_08: TAMED_MONSTER_FOLLOW_CHILD_EFFECT_WORD_08,
                    },
                    FreeTamedMonsterCall::FindTamedChildEffect {
                        child_effect_word_08: TAMED_MONSTER_STANDOFF_CHILD_EFFECT_WORD_08,
                    },
                    FreeTamedMonsterCall::FindTamedChildEffect {
                        child_effect_word_08: TAMED_MONSTER_TARGETING_CHILD_EFFECT_WORD_08,
                    },
                    FreeTamedMonsterCall::FindTamedChildEffect {
                        child_effect_word_08: TAMED_MONSTER_TARGETING_CHILD_EFFECT_WORD_08,
                    },
                    FreeTamedMonsterCall::FindTamedChildEffect {
                        child_effect_word_08: TAMED_MONSTER_TARGETING_CHILD_EFFECT_WORD_08,
                    },
                ],
                child_effect_removal_calls: vec![
                    FreeTamedMonsterCall::RemoveTamedChildEffect {
                        tamed_actor_record_index: 17,
                        child_effect_record_index: 41,
                        child_effect_word_08: TAMED_MONSTER_FOLLOW_CHILD_EFFECT_WORD_08,
                    },
                    FreeTamedMonsterCall::RemoveTamedChildEffect {
                        tamed_actor_record_index: 17,
                        child_effect_record_index: 43,
                        child_effect_word_08: TAMED_MONSTER_STANDOFF_CHILD_EFFECT_WORD_08,
                    },
                    FreeTamedMonsterCall::RemoveTamedChildEffect {
                        tamed_actor_record_index: 17,
                        child_effect_record_index: 47,
                        child_effect_word_08: TAMED_MONSTER_TARGETING_CHILD_EFFECT_WORD_08,
                    },
                    FreeTamedMonsterCall::RemoveTamedChildEffect {
                        tamed_actor_record_index: 17,
                        child_effect_record_index: 53,
                        child_effect_word_08: TAMED_MONSTER_TARGETING_CHILD_EFFECT_WORD_08,
                    },
                ],
                aux_dirty_call: Some(FreeTamedMonsterCall::MarkTamedActorAuxTileDirty {
                    position: TracePoint { x: 22, y: 14 },
                    aux_flag_mask: AUX_FLAG_01,
                }),
                dos_return: 1,
            }
        );
        assert_eq!(target_links, TamedMonsterTargetLinks::default());
    }

    fn tamed_monster_follow_source_actor_state(
        map_position_byte_2b_2c: TracePoint,
        master_map_position_byte_2b_2c: TracePoint,
    ) -> TamedMonsterFollowSourceActorState {
        TamedMonsterFollowSourceActorState {
            record_index: 17,
            flags_2d: TAMED_MONSTER_FOLLOW_FLAG_2D,
            map_position_byte_2b_2c,
            master_map_position_byte_2b_2c,
            magic_energy_recovery_rate: TAMED_MONSTER_NEEDS_TARGET_MAGIC_RECOVERY_MIN,
        }
    }

    fn tamed_monster_follow_effect(
        standoff_distance_word_12: i16,
    ) -> TamedMonsterFollowEffectState {
        TamedMonsterFollowEffectState {
            record_index: 41,
            standoff_distance_word_12,
        }
    }

    fn tamed_monster_follow_context(
        target_selection_result: TamedMonsterTargetSelectionResult,
    ) -> TamedMonsterFollowContext {
        TamedMonsterFollowContext {
            silence_child_effect_found: false,
            silence_gate_allows_action: true,
            active_target_is_disabled: false,
            current_actor: TamedMonsterFollowCurrentActorState {
                record_index: 3,
                map_position_byte_2b_2c: TracePoint { x: 12, y: 9 },
            },
            current_actor_can_see_tamed_monster: true,
            target_selection_result,
        }
    }

    #[test]
    fn tamed_monster_follow_effect_matches_selector_148_too_far_release() {
        let mut target_links = TamedMonsterTargetLinks {
            pending_target_record_index: Some(3),
            active_target_record_index: None,
        };

        assert_eq!(
            tamed_monster_follow_standoff_effect(
                tamed_monster_follow_source_actor_state(
                    TracePoint { x: 1, y: 1 },
                    TracePoint { x: 20, y: 1 },
                ),
                &mut target_links,
                tamed_monster_follow_effect(3),
                tamed_monster_follow_context(TamedMonsterTargetSelectionResult::Cancelled),
            ),
            TamedMonsterFollowOutcome {
                action: TamedMonsterFollowAction::ReleasedTooFar,
                calls: vec![
                    TamedMonsterFollowCall::FindSilenceChildEffect {
                        child_effect_word_08: TAMED_MONSTER_SILENCE_CHILD_EFFECT_WORD_08,
                    },
                    TamedMonsterFollowCall::ReleaseTamedMonster {
                        tamed_actor_record_index: 17,
                        follow_effect_record_index: 41,
                    },
                    TamedMonsterFollowCall::FinishTamedMonsterTurnUpkeep {
                        tamed_actor_record_index: 17,
                    },
                ],
                messages: Vec::new(),
                dos_return: 1,
            }
        );
        assert_eq!(target_links.active_target_record_index, None);
    }

    #[test]
    fn tamed_monster_follow_effect_matches_selector_148_silence_gate_random_step() {
        let mut target_links = TamedMonsterTargetLinks {
            pending_target_record_index: Some(3),
            active_target_record_index: None,
        };

        assert_eq!(
            tamed_monster_follow_standoff_effect(
                tamed_monster_follow_source_actor_state(
                    TracePoint { x: 10, y: 10 },
                    TracePoint { x: 12, y: 10 },
                ),
                &mut target_links,
                tamed_monster_follow_effect(3),
                TamedMonsterFollowContext {
                    silence_child_effect_found: true,
                    silence_gate_allows_action: false,
                    ..tamed_monster_follow_context(TamedMonsterTargetSelectionResult::Cancelled)
                },
            ),
            TamedMonsterFollowOutcome {
                action: TamedMonsterFollowAction::RandomStep,
                calls: vec![
                    TamedMonsterFollowCall::FindSilenceChildEffect {
                        child_effect_word_08: TAMED_MONSTER_SILENCE_CHILD_EFFECT_WORD_08,
                    },
                    TamedMonsterFollowCall::CheckSilencedTamedMonsterCanAct {
                        tamed_actor_record_index: 17,
                    },
                    TamedMonsterFollowCall::FinishTamedMonsterTurnUpkeep {
                        tamed_actor_record_index: 17,
                    },
                ],
                messages: Vec::new(),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn tamed_monster_follow_effect_matches_selector_148_requires_follow_flag() {
        let mut target_links = TamedMonsterTargetLinks {
            pending_target_record_index: Some(3),
            active_target_record_index: None,
        };

        assert_eq!(
            tamed_monster_follow_standoff_effect(
                TamedMonsterFollowSourceActorState {
                    flags_2d: 0,
                    ..tamed_monster_follow_source_actor_state(
                        TracePoint { x: 10, y: 10 },
                        TracePoint { x: 12, y: 10 },
                    )
                },
                &mut target_links,
                tamed_monster_follow_effect(3),
                tamed_monster_follow_context(TamedMonsterTargetSelectionResult::Cancelled),
            )
            .action,
            TamedMonsterFollowAction::RandomStep
        );
    }

    #[test]
    fn tamed_monster_follow_effect_matches_selector_148_keeps_living_active_target() {
        let mut target_links = TamedMonsterTargetLinks {
            pending_target_record_index: Some(3),
            active_target_record_index: Some(44),
        };

        assert_eq!(
            tamed_monster_follow_standoff_effect(
                tamed_monster_follow_source_actor_state(
                    TracePoint { x: 10, y: 10 },
                    TracePoint { x: 12, y: 10 },
                ),
                &mut target_links,
                tamed_monster_follow_effect(3),
                tamed_monster_follow_context(TamedMonsterTargetSelectionResult::Cancelled),
            ),
            TamedMonsterFollowOutcome {
                action: TamedMonsterFollowAction::KeepsActiveCombatTarget,
                calls: vec![
                    TamedMonsterFollowCall::FindSilenceChildEffect {
                        child_effect_word_08: TAMED_MONSTER_SILENCE_CHILD_EFFECT_WORD_08,
                    },
                    TamedMonsterFollowCall::ReviewActiveCombatTarget {
                        tamed_actor_record_index: 17,
                        active_target_record_index: 44,
                    },
                ],
                messages: Vec::new(),
                dos_return: 1,
            }
        );
        assert_eq!(target_links.active_target_record_index, Some(44));
    }

    #[test]
    fn tamed_monster_follow_effect_matches_selector_148_retargets_after_dead_target() {
        let mut target_links = TamedMonsterTargetLinks {
            pending_target_record_index: Some(3),
            active_target_record_index: Some(44),
        };

        assert_eq!(
            tamed_monster_follow_standoff_effect(
                tamed_monster_follow_source_actor_state(
                    TracePoint { x: 10, y: 10 },
                    TracePoint { x: 12, y: 10 },
                ),
                &mut target_links,
                tamed_monster_follow_effect(3),
                TamedMonsterFollowContext {
                    active_target_is_disabled: true,
                    target_selection_result: TamedMonsterTargetSelectionResult::Actor {
                        record_index: 55,
                    },
                    ..tamed_monster_follow_context(TamedMonsterTargetSelectionResult::Cancelled)
                },
            ),
            TamedMonsterFollowOutcome {
                action: TamedMonsterFollowAction::SelectedNewCombatTarget {
                    target_record_index: 55,
                },
                calls: vec![
                    TamedMonsterFollowCall::FindSilenceChildEffect {
                        child_effect_word_08: TAMED_MONSTER_SILENCE_CHILD_EFFECT_WORD_08,
                    },
                    TamedMonsterFollowCall::ReviewActiveCombatTarget {
                        tamed_actor_record_index: 17,
                        active_target_record_index: 44,
                    },
                    TamedMonsterFollowCall::CheckCurrentActorCanSeeTamedMonster {
                        current_actor_position: TracePoint { x: 12, y: 9 },
                        tamed_actor_position: TracePoint { x: 10, y: 10 },
                    },
                    TamedMonsterFollowCall::ResolveTamedMonsterName {
                        tamed_actor_record_index: 17,
                    },
                    TamedMonsterFollowCall::RefreshCurrentActorDisplay {
                        current_actor_record_index: 3,
                    },
                    TamedMonsterFollowCall::PromptForTamedMonsterTarget {
                        current_actor_record_index: 3,
                    },
                ],
                messages: vec![TamedMonsterFollowMessage::TamedMonsterYellsNeedsTarget],
                dos_return: 1,
            }
        );
        assert_eq!(target_links.active_target_record_index, Some(55));
    }

    #[test]
    fn tamed_monster_follow_effect_matches_selector_148_empty_target_selection_message() {
        let mut target_links = TamedMonsterTargetLinks {
            pending_target_record_index: Some(3),
            active_target_record_index: Some(44),
        };

        assert_eq!(
            tamed_monster_follow_standoff_effect(
                tamed_monster_follow_source_actor_state(
                    TracePoint { x: 10, y: 10 },
                    TracePoint { x: 12, y: 10 },
                ),
                &mut target_links,
                tamed_monster_follow_effect(3),
                TamedMonsterFollowContext {
                    active_target_is_disabled: true,
                    target_selection_result: TamedMonsterTargetSelectionResult::EmptyTile,
                    ..tamed_monster_follow_context(TamedMonsterTargetSelectionResult::Cancelled)
                },
            )
            .messages,
            vec![
                TamedMonsterFollowMessage::TamedMonsterYellsNeedsTarget,
                TamedMonsterFollowMessage::CantSeeEmBoss,
            ]
        );
        assert_eq!(target_links.active_target_record_index, None);
    }

    #[test]
    fn tamed_monster_follow_effect_matches_selector_148_standoff_movement() {
        let mut toward_links = TamedMonsterTargetLinks {
            pending_target_record_index: Some(3),
            active_target_record_index: None,
        };
        assert_eq!(
            tamed_monster_follow_standoff_effect(
                tamed_monster_follow_source_actor_state(
                    TracePoint { x: 10, y: 10 },
                    TracePoint { x: 14, y: 10 },
                ),
                &mut toward_links,
                tamed_monster_follow_effect(3),
                tamed_monster_follow_context(TamedMonsterTargetSelectionResult::Cancelled),
            )
            .action,
            TamedMonsterFollowAction::DirectionalStep {
                relation: TamedMonsterStandoffRelation::TowardMaster,
                direction: Direction::Right,
            }
        );

        let mut away_links = TamedMonsterTargetLinks {
            pending_target_record_index: Some(3),
            active_target_record_index: None,
        };
        assert_eq!(
            tamed_monster_follow_standoff_effect(
                tamed_monster_follow_source_actor_state(
                    TracePoint { x: 10, y: 10 },
                    TracePoint { x: 11, y: 10 },
                ),
                &mut away_links,
                tamed_monster_follow_effect(3),
                tamed_monster_follow_context(TamedMonsterTargetSelectionResult::Cancelled),
            )
            .action,
            TamedMonsterFollowAction::DirectionalStep {
                relation: TamedMonsterStandoffRelation::AwayFromMaster,
                direction: Direction::Left,
            }
        );

        let mut boundary_links = TamedMonsterTargetLinks {
            pending_target_record_index: Some(3),
            active_target_record_index: None,
        };
        assert_eq!(
            tamed_monster_follow_standoff_effect(
                tamed_monster_follow_source_actor_state(
                    TracePoint { x: 10, y: 10 },
                    TracePoint { x: 13, y: 13 },
                ),
                &mut boundary_links,
                tamed_monster_follow_effect(3),
                tamed_monster_follow_context(TamedMonsterTargetSelectionResult::Cancelled),
            )
            .action,
            TamedMonsterFollowAction::RandomStep
        );
    }

    #[test]
    fn restore_magic_energy_effect_matches_selector_97_player_message_path() {
        let mut magic_energy_pool = MagicEnergyPool {
            max_magic_energy_byte_12: 90,
            current_magic_energy_byte_13: 20,
        };

        assert_eq!(
            restore_magic_energy_from_effect_magnitude(&mut magic_energy_pool, 10, true),
            MagicEnergyRestoreOutcome {
                scaled_restore_signed_quotient: 30,
                applied_restore_byte: 30,
                message: Some(MagicEnergyRestoreMessage::PlayerMagicalEnergiesSwell),
                dos_return: 0,
            }
        );
        assert_eq!(
            magic_energy_pool,
            MagicEnergyPool {
                max_magic_energy_byte_12: 90,
                current_magic_energy_byte_13: 50,
            }
        );
    }

    #[test]
    fn restore_magic_energy_effect_matches_selector_97_clamp_without_monster_message() {
        let mut magic_energy_pool = MagicEnergyPool {
            max_magic_energy_byte_12: 50,
            current_magic_energy_byte_13: 25,
        };

        assert_eq!(
            restore_magic_energy_from_effect_magnitude(&mut magic_energy_pool, 30, false),
            MagicEnergyRestoreOutcome {
                scaled_restore_signed_quotient: 50,
                applied_restore_byte: 50,
                message: None,
                dos_return: 0,
            }
        );
        assert_eq!(magic_energy_pool.current_magic_energy_byte_13, 50);
    }

    #[test]
    fn restore_magic_energy_effect_matches_selector_97_low_byte_addition() {
        let mut magic_energy_pool = MagicEnergyPool {
            max_magic_energy_byte_12: 200,
            current_magic_energy_byte_13: 10,
        };

        assert_eq!(
            restore_magic_energy_from_effect_magnitude(&mut magic_energy_pool, 60, false),
            MagicEnergyRestoreOutcome {
                scaled_restore_signed_quotient: 400,
                applied_restore_byte: 144,
                message: None,
                dos_return: 0,
            }
        );
        assert_eq!(magic_energy_pool.current_magic_energy_byte_13, 154);
    }

    #[test]
    fn restore_magic_energy_effect_matches_selector_97_signed_product_low_word() {
        let mut magic_energy_pool = MagicEnergyPool {
            max_magic_energy_byte_12: 200,
            current_magic_energy_byte_13: 10,
        };

        assert_eq!(
            restore_magic_energy_from_effect_magnitude(&mut magic_energy_pool, 200, false),
            MagicEnergyRestoreOutcome {
                scaled_restore_signed_quotient: -851,
                applied_restore_byte: 173,
                message: None,
                dos_return: 0,
            }
        );
        assert_eq!(magic_energy_pool.current_magic_energy_byte_13, 183);
    }

    #[test]
    fn restore_magic_energy_effect_matches_selector_97_wrap_before_clamp() {
        let mut magic_energy_pool = MagicEnergyPool {
            max_magic_energy_byte_12: 200,
            current_magic_energy_byte_13: 180,
        };

        assert_eq!(
            restore_magic_energy_from_effect_magnitude(&mut magic_energy_pool, 15, false,),
            MagicEnergyRestoreOutcome {
                scaled_restore_signed_quotient: 100,
                applied_restore_byte: 100,
                message: None,
                dos_return: 0,
            }
        );
        assert_eq!(magic_energy_pool.current_magic_energy_byte_13, 24);
    }

    #[test]
    fn fade_matching_magic_aura_effect_matches_selector_102_first_eligible_aura() {
        let effect_records = [
            SpawnChildRecord {
                next: Some(1),
                word_08: 0x0004,
                word_12: 1,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: Some(2),
                word_08: MAGIC_AURA_EFFECT_WORD_08_FLAG | 0x0005,
                word_12: 8,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: None,
                word_08: MAGIC_AURA_EFFECT_WORD_08_FLAG | 0x0006,
                word_12: 7,
                ..SpawnChildRecord::default()
            },
        ];

        assert_eq!(
            fade_matching_magic_aura_effect(4, Some(0), &effect_records, 7),
            MagicAuraFadeOutcome {
                matched_aura_effect_record_index: Some(2),
                fade_call: Some(MagicAuraFadeCall::RemoveMagicAura {
                    source_record_index: 4,
                    aura_effect_record_index: 2,
                }),
                message: Some(MagicAuraFadeMessage::MagicalAuraFadesAway),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn fade_matching_magic_aura_effect_matches_selector_102_signed_magnitude_compare() {
        let effect_records = [SpawnChildRecord {
            word_08: MAGIC_AURA_EFFECT_WORD_08_FLAG,
            word_12: (-2i16) as u16,
            ..SpawnChildRecord::default()
        }];

        assert_eq!(
            fade_matching_magic_aura_effect(4, Some(0), &effect_records, 1),
            MagicAuraFadeOutcome {
                matched_aura_effect_record_index: Some(0),
                fade_call: Some(MagicAuraFadeCall::RemoveMagicAura {
                    source_record_index: 4,
                    aura_effect_record_index: 0,
                }),
                message: Some(MagicAuraFadeMessage::MagicalAuraFadesAway),
                dos_return: 1,
            }
        );
    }

    #[test]
    fn fade_matching_magic_aura_effect_matches_selector_102_no_match_returns_one() {
        let effect_records = [SpawnChildRecord {
            word_08: MAGIC_AURA_EFFECT_WORD_08_FLAG,
            word_12: 5,
            ..SpawnChildRecord::default()
        }];

        assert_eq!(
            fade_matching_magic_aura_effect(4, Some(0), &effect_records, 4),
            MagicAuraFadeOutcome {
                matched_aura_effect_record_index: None,
                fade_call: None,
                message: None,
                dos_return: 1,
            }
        );
        assert_eq!(
            fade_matching_magic_aura_effect(4, None, &effect_records, 4),
            MagicAuraFadeOutcome {
                matched_aura_effect_record_index: None,
                fade_call: None,
                message: None,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn decay_timed_status_effect_matches_selector_143_positive_decay() {
        let mut effect_word_12 = 100;

        assert_eq!(
            decay_timed_status_effect(4, &mut effect_word_12),
            TimedStatusDecayOutcome {
                signed_decay_amount: 10,
                remaining_effect_word_12: 90,
                expiration_call: None,
                dos_return: 1,
            }
        );
        assert_eq!(effect_word_12, 90);
    }

    #[test]
    fn decay_timed_status_effect_matches_selector_143_low_positive_stalls() {
        let mut effect_word_12 = 9;

        assert_eq!(
            decay_timed_status_effect(4, &mut effect_word_12),
            TimedStatusDecayOutcome {
                signed_decay_amount: 0,
                remaining_effect_word_12: 9,
                expiration_call: None,
                dos_return: 1,
            }
        );
        assert_eq!(effect_word_12, 9);
    }

    #[test]
    fn decay_timed_status_effect_matches_selector_143_zero_expires_source_record() {
        let mut effect_word_12 = 0;

        assert_eq!(
            decay_timed_status_effect(4, &mut effect_word_12),
            TimedStatusDecayOutcome {
                signed_decay_amount: 0,
                remaining_effect_word_12: 0,
                expiration_call: Some(TimedStatusDecayCall::RemoveSourceRecord {
                    source_record_index: 4,
                }),
                dos_return: 1,
            }
        );
        assert_eq!(effect_word_12, 0);
    }

    #[test]
    fn decay_timed_status_effect_matches_selector_143_signed_negative_word() {
        let mut effect_word_12 = (-20i16) as u16;

        assert_eq!(
            decay_timed_status_effect(4, &mut effect_word_12),
            TimedStatusDecayOutcome {
                signed_decay_amount: -2,
                remaining_effect_word_12: (-18i16) as u16,
                expiration_call: Some(TimedStatusDecayCall::RemoveSourceRecord {
                    source_record_index: 4,
                }),
                dos_return: 1,
            }
        );
        assert_eq!(effect_word_12, (-18i16) as u16);
    }

    #[test]
    fn clear_blindness_status_effect_matches_selector_78_player_cleared_path() {
        let mut flags_30 = ADVENTURE_RECORD_FLAG_BLINDNESS | 0x04;

        assert_eq!(
            clear_blindness_status_effect(&mut flags_30, true),
            ClearBlindnessStatusOutcome {
                message: ClearBlindnessStatusMessage::PlayerCanSeeAgain,
                cleared_blindness: true,
                dos_return: 1,
            }
        );
        assert_eq!(flags_30, 0x04);
    }

    #[test]
    fn clear_blindness_status_effect_matches_selector_78_monster_cleared_path() {
        let mut flags_30 = ADVENTURE_RECORD_FLAG_BLINDNESS | 0x20;

        assert_eq!(
            clear_blindness_status_effect(&mut flags_30, false),
            ClearBlindnessStatusOutcome {
                message: ClearBlindnessStatusMessage::MonsterCanSeeAgain,
                cleared_blindness: true,
                dos_return: 1,
            }
        );
        assert_eq!(flags_30, 0x20);
    }

    #[test]
    fn clear_blindness_status_effect_matches_selector_78_player_not_blind_path() {
        let mut flags_30 = 0x04;

        assert_eq!(
            clear_blindness_status_effect(&mut flags_30, true),
            ClearBlindnessStatusOutcome {
                message: ClearBlindnessStatusMessage::PlayerWasNotBlind,
                cleared_blindness: false,
                dos_return: 0,
            }
        );
        assert_eq!(flags_30, 0x04);
    }

    #[test]
    fn clear_blindness_status_effect_matches_selector_78_monster_not_blind_path() {
        let mut flags_30 = 0x20;

        assert_eq!(
            clear_blindness_status_effect(&mut flags_30, false),
            ClearBlindnessStatusOutcome {
                message: ClearBlindnessStatusMessage::MonsterWasNotBlind,
                cleared_blindness: false,
                dos_return: 0,
            }
        );
        assert_eq!(flags_30, 0x20);
    }

    #[test]
    fn trap_door_near_miss_effect_matches_selector_55_call_plan() {
        assert_eq!(
            trap_door_near_miss_effect(),
            TrapDoorNearMissOutcome {
                sound_selector: TRAP_DOOR_NEAR_MISS_SOUND_SELECTOR,
                message: TrapDoorNearMissMessage::YouAlmostFallThroughTrapDoor,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn dungeon_depth_line_of_sight_base_score_matches_original_thresholds() {
        assert_eq!(dungeon_depth_line_of_sight_base_score(-1), 100);
        assert_eq!(dungeon_depth_line_of_sight_base_score(6), 100);
        assert_eq!(dungeon_depth_line_of_sight_base_score(7), 75);
        assert_eq!(dungeon_depth_line_of_sight_base_score(11), 75);
        assert_eq!(dungeon_depth_line_of_sight_base_score(12), 50);
        assert_eq!(dungeon_depth_line_of_sight_base_score(16), 50);
        assert_eq!(dungeon_depth_line_of_sight_base_score(17), 25);
    }

    #[test]
    fn map_tile_line_of_sight_score_matches_original_feature_bonus() {
        let records = [
            MapTileWord4FeatureRecord {
                next: Some(1),
                feature_id_word_08: 0x1000,
                line_of_sight_score_bonus_word_12: 7,
            },
            MapTileWord4FeatureRecord {
                next: Some(2),
                feature_id_word_08: MAP_TILE_LINE_OF_SIGHT_BONUS_FEATURE_ID,
                line_of_sight_score_bonus_word_12: 30,
            },
            MapTileWord4FeatureRecord {
                next: None,
                feature_id_word_08: MAP_TILE_LINE_OF_SIGHT_BONUS_FEATURE_ID,
                line_of_sight_score_bonus_word_12: 90,
            },
        ];

        assert_eq!(map_tile_line_of_sight_score(9, &records, Some(0)), 105);
    }

    #[test]
    fn map_tile_line_of_sight_score_matches_original_no_bonus_and_missing_record() {
        let records = [MapTileWord4FeatureRecord {
            next: Some(3),
            feature_id_word_08: 0x1000,
            line_of_sight_score_bonus_word_12: 99,
        }];

        assert_eq!(map_tile_line_of_sight_score(13, &records, Some(0)), 50);
        assert_eq!(map_tile_line_of_sight_score(18, &records, Some(9)), 25);
        assert_eq!(map_tile_line_of_sight_score(5, &records, None), 100);
    }

    #[test]
    fn passability_bypass_flag_matches_original_flag_test() {
        assert!(!TraceRecord::default().bypasses_intermediate_passability());
        assert!(TraceRecord {
            flags_2d: RECORD_FLAG_BYPASS_PASSABILITY,
            flags_30: 0,
        }
        .bypasses_intermediate_passability());
    }

    #[test]
    fn intermediate_trace_bounds_match_original() {
        assert!(TracePoint::new(1, 1).is_in_intermediate_trace_bounds());
        assert!(TracePoint::new(0x63, 0x31).is_in_intermediate_trace_bounds());

        assert!(!TracePoint::new(0, 1).is_in_intermediate_trace_bounds());
        assert!(!TracePoint::new(0x64, 1).is_in_intermediate_trace_bounds());
        assert!(!TracePoint::new(1, 0).is_in_intermediate_trace_bounds());
        assert!(!TracePoint::new(1, 0x32).is_in_intermediate_trace_bounds());
    }

    #[test]
    fn basic_intermediate_trace_tile_matches_original_word6_blockers() {
        assert!(tile_word6_allows_intermediate_trace(0));
        assert!(tile_word6_allows_intermediate_trace(2));
        assert!(!tile_word6_allows_intermediate_trace(TILE_WORD6_BLOCKED_3));
        assert!(!tile_word6_allows_intermediate_trace(TILE_WORD6_BLOCKED_8));

        assert!(tile_allows_basic_intermediate_trace(
            TracePoint::new(7, 9),
            TileCell {
                word6: 0,
                ..TileCell::default()
            },
        ));
        assert!(!tile_allows_basic_intermediate_trace(
            TracePoint::new(7, 9),
            TileCell {
                word6: TILE_WORD6_BLOCKED_3,
                ..TileCell::default()
            },
        ));
        assert!(!tile_allows_basic_intermediate_trace(
            TracePoint::new(0, 9),
            TileCell {
                word6: 0,
                ..TileCell::default()
            },
        ));
    }

    #[test]
    fn direction_delta_matches_original_tables() {
        let cases = [
            (Direction::DownLeft, TracePoint::new(-1, 1)),
            (Direction::Down, TracePoint::new(0, 1)),
            (Direction::DownRight, TracePoint::new(1, 1)),
            (Direction::Left, TracePoint::new(-1, 0)),
            (Direction::Right, TracePoint::new(1, 0)),
            (Direction::UpLeft, TracePoint::new(-1, -1)),
            (Direction::Up, TracePoint::new(0, -1)),
            (Direction::UpRight, TracePoint::new(1, -1)),
        ];

        for (direction, expected) in cases {
            assert_eq!(direction_delta(direction), expected);
        }
    }

    #[test]
    fn directional_neighbor_word6_matches_vertical_literal_8_scan() {
        let origin = TracePoint::new(10, 20);
        let mut calls = Vec::new();

        let blocked = directional_neighbor_word6_matches(origin, Direction::Up, 5, |position| {
            calls.push(position);
            Some(tile_with_word6(if position == TracePoint::new(11, 19) {
                TILE_WORD6_BLOCKED_8
            } else {
                0
            }))
        });

        assert!(blocked);
        assert_eq!(
            calls,
            [
                TracePoint::new(9, 19),
                TracePoint::new(10, 19),
                TracePoint::new(11, 19),
                TracePoint::new(9, 19),
                TracePoint::new(10, 19),
                TracePoint::new(11, 19),
            ]
        );
    }

    #[test]
    fn directional_neighbor_word6_matches_horizontal_supplied_scan() {
        let origin = TracePoint::new(10, 20);
        let mut calls = Vec::new();

        let blocked = directional_neighbor_word6_matches(origin, Direction::Left, 5, |position| {
            calls.push(position);
            Some(tile_with_word6(if position == TracePoint::new(9, 21) {
                5
            } else {
                0
            }))
        });

        assert!(blocked);
        assert_eq!(
            calls,
            [
                TracePoint::new(9, 19),
                TracePoint::new(9, 20),
                TracePoint::new(9, 21),
            ]
        );
    }

    #[test]
    fn directional_neighbor_word6_matches_diagonal_order_and_duplicate() {
        let origin = TracePoint::new(10, 20);
        let mut calls = Vec::new();

        let blocked =
            directional_neighbor_word6_matches(origin, Direction::UpRight, 5, |position| {
                calls.push(position);
                Some(tile_with_word6(0))
            });

        assert!(!blocked);
        assert_eq!(
            calls,
            [
                TracePoint::new(9, 19),
                TracePoint::new(10, 19),
                TracePoint::new(11, 19),
                TracePoint::new(9, 19),
                TracePoint::new(10, 19),
                TracePoint::new(11, 19),
                TracePoint::new(11, 19),
                TracePoint::new(11, 20),
                TracePoint::new(11, 21),
                TracePoint::new(11, 19),
                TracePoint::new(11, 20),
                TracePoint::new(11, 21),
            ]
        );
    }

    #[test]
    fn directional_neighbor_word6_matches_diagonal_side_strip_supplied_match() {
        let origin = TracePoint::new(10, 20);
        let mut calls = Vec::new();

        let blocked =
            directional_neighbor_word6_matches(origin, Direction::DownLeft, 7, |position| {
                calls.push(position);
                Some(tile_with_word6(if position == TracePoint::new(9, 20) {
                    7
                } else {
                    0
                }))
            });

        assert!(blocked);
        assert_eq!(
            calls,
            [
                TracePoint::new(9, 21),
                TracePoint::new(10, 21),
                TracePoint::new(11, 21),
                TracePoint::new(9, 21),
                TracePoint::new(10, 21),
                TracePoint::new(11, 21),
                TracePoint::new(9, 19),
                TracePoint::new(9, 20),
            ]
        );
    }

    #[test]
    fn directional_neighbor_word6_matches_word6_three_only_matches_when_supplied() {
        let origin = TracePoint::new(10, 20);
        let tile_at = |position| {
            Some(tile_with_word6(if position == TracePoint::new(11, 19) {
                TILE_WORD6_BLOCKED_3
            } else {
                0
            }))
        };

        assert!(!directional_neighbor_word6_matches(
            origin,
            Direction::Right,
            5,
            tile_at,
        ));
        assert!(directional_neighbor_word6_matches(
            origin,
            Direction::Right,
            TILE_WORD6_BLOCKED_3,
            tile_at,
        ));
    }

    #[test]
    fn directional_neighbor_word6_matches_missing_tiles_do_not_match() {
        let origin = TracePoint::new(10, 20);

        assert!(!directional_neighbor_word6_matches(
            origin,
            Direction::Down,
            5,
            |_| None,
        ));
    }

    #[test]
    fn trace_list_contains_record_kind_matches_helper_usage() {
        let records = [
            TraceListRecord {
                next: Some(2),
                word_08: 0x1111,
                child_head_14: None,
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
            TraceListRecord {
                next: Some(1),
                word_08: 0x2222,
                child_head_14: None,
            },
        ];

        assert!(trace_list_contains_record_kind(
            &records,
            Some(0),
            TRACE_BLOCKER_MARKER_ID
        ));
        assert!(!trace_list_contains_record_kind(&records, Some(0), 0x3333));
        assert!(!trace_list_contains_record_kind(
            &records,
            None,
            TRACE_BLOCKER_MARKER_ID
        ));
    }

    #[test]
    fn object_lists_allow_intermediate_trace_matches_original_marker_checks() {
        let records = [
            TraceListRecord {
                next: Some(1),
                word_08: 0x1000,
                child_head_14: None,
            },
            TraceListRecord {
                next: None,
                word_08: 0x1001,
                child_head_14: Some(2),
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
            TraceListRecord {
                next: Some(4),
                word_08: 0x2000,
                child_head_14: None,
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
            TraceListRecord {
                next: None,
                word_08: 0x3000,
                child_head_14: None,
            },
        ];

        assert!(!object_lists_allow_intermediate_trace(
            &records,
            Some(0),
            None
        ));
        assert!(!object_lists_allow_intermediate_trace(
            &records,
            None,
            Some(3)
        ));
        assert!(object_lists_allow_intermediate_trace(
            &records,
            Some(5),
            Some(5)
        ));
        assert!(object_lists_allow_intermediate_trace(&records, None, None));
    }

    #[test]
    fn actor_placement_and_los_passable_match_strict_and_object_list_helpers() {
        let open = TileCell {
            word6: 2,
            ..TileCell::default()
        };
        let pos = TracePoint::new(10, 10);
        assert!(actor_placement_tile_passable(pos, open, &[], None));
        assert!(los_tile_passable(pos, open, &[], None, None));

        let wall = TileCell {
            word6: TILE_WORD6_BLOCKED_3,
            ..TileCell::default()
        };
        assert!(!actor_placement_tile_passable(pos, wall, &[], None));
        assert!(!los_tile_passable(pos, wall, &[], None, None));

        let occupied = TileCell {
            word6: 2,
            word2: 1,
            ..TileCell::default()
        };
        assert!(!actor_placement_tile_passable(pos, occupied, &[], None));
        assert!(los_tile_passable(pos, occupied, &[], None, None));
    }

    #[test]
    fn strict_intermediate_trace_matches_original_extra_checks() {
        let records = [
            TraceListRecord {
                next: None,
                word_08: 0x1000,
                child_head_14: Some(1),
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
            TraceListRecord {
                next: None,
                word_08: 0x2000,
                child_head_14: None,
            },
        ];
        let position = TracePoint::new(9, 11);

        assert!(tile_allows_strict_intermediate_trace(
            position,
            TileCell::default(),
            &records,
            None
        ));
        assert!(!tile_allows_strict_intermediate_trace(
            position,
            TileCell {
                word2: 1,
                ..TileCell::default()
            },
            &records,
            None
        ));
        assert!(!tile_allows_strict_intermediate_trace(
            position,
            TileCell {
                word6: TILE_WORD6_BLOCKED_8,
                ..TileCell::default()
            },
            &records,
            None
        ));
        assert!(!tile_allows_strict_intermediate_trace(
            position,
            TileCell {
                word0: 1,
                ..TileCell::default()
            },
            &records,
            Some(0)
        ));
        assert!(tile_allows_strict_intermediate_trace(
            position,
            TileCell {
                word0: 1,
                ..TileCell::default()
            },
            &records,
            Some(2)
        ));
    }

    #[test]
    fn trace_object_tables_match_original_clear_sizes() {
        let tables = TraceObjectTables::new();

        assert_eq!(tables.map_tile_feature_heads.len(), 0x03e8);
        assert_eq!(tables.map_tile_object_heads.len(), 0x012c);
        assert_eq!(tables.map_tile_empty_object_heads.len(), 0x0041);
        assert!(tables.map_tile_feature_heads.iter().all(Option::is_none));
        assert!(tables.map_tile_object_heads.iter().all(Option::is_none));
        assert!(tables
            .map_tile_empty_object_heads
            .iter()
            .all(Option::is_none));
    }

    #[test]
    fn trace_object_tables_clear_matches_original() {
        let mut tables = TraceObjectTables::new();
        tables.map_tile_feature_heads[999] = Some(1);
        tables.map_tile_object_heads[299] = Some(2);
        tables.map_tile_empty_object_heads[64] = Some(3);

        tables.clear();

        assert!(tables.map_tile_feature_heads.iter().all(Option::is_none));
        assert!(tables.map_tile_object_heads.iter().all(Option::is_none));
        assert!(tables
            .map_tile_empty_object_heads
            .iter()
            .all(Option::is_none));
    }

    #[test]
    fn random_position_candidate_matches_original_loop_predicate() {
        let records = [
            TraceListRecord {
                next: None,
                word_08: 0x1000,
                child_head_14: Some(1),
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
            TraceListRecord {
                next: None,
                word_08: 0x2000,
                child_head_14: None,
            },
        ];
        let position = TracePoint::new(7, 9);
        let open_tile = TileCell {
            word6: RANDOM_POSITION_TILE_WORD6,
            ..TileCell::default()
        };

        assert!(random_position_candidate_allowed(
            position, open_tile, &records, None
        ));
        assert!(!random_position_candidate_allowed(
            TracePoint::new(0, 9),
            open_tile,
            &records,
            None
        ));
        assert!(!random_position_candidate_allowed(
            position,
            TileCell {
                word6: 0,
                ..TileCell::default()
            },
            &records,
            None
        ));
        assert!(!random_position_candidate_allowed(
            position,
            TileCell {
                word0: 1,
                ..open_tile
            },
            &records,
            Some(0)
        ));
        assert!(random_position_candidate_allowed(
            position,
            TileCell {
                word0: 1,
                ..open_tile
            },
            &records,
            Some(2)
        ));
    }

    #[test]
    fn empty_random_position_candidate_matches_original_loop_predicate() {
        let records = [
            TraceListRecord {
                next: None,
                word_08: 0x1000,
                child_head_14: Some(1),
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
            TraceListRecord {
                next: None,
                word_08: 0x2000,
                child_head_14: None,
            },
        ];
        let position = TracePoint::new(7, 9);
        let open_tile = TileCell {
            word6: RANDOM_POSITION_TILE_WORD6,
            ..TileCell::default()
        };

        assert!(empty_random_position_candidate_allowed(
            position, open_tile, &records, None
        ));
        assert!(!empty_random_position_candidate_allowed(
            position,
            TileCell {
                word2: 1,
                ..open_tile
            },
            &records,
            None
        ));
        assert!(!empty_random_position_candidate_allowed(
            position,
            TileCell {
                word6: 0,
                ..TileCell::default()
            },
            &records,
            None
        ));
        assert!(!empty_random_position_candidate_allowed(
            position,
            TileCell {
                word0: 1,
                ..open_tile
            },
            &records,
            Some(0)
        ));
        assert!(empty_random_position_candidate_allowed(
            position,
            TileCell {
                word0: 1,
                ..open_tile
            },
            &records,
            Some(2)
        ));
    }

    #[test]
    fn explicit_position_assignment_matches_original_direct_branch() {
        let mut record = PositionTargetRecord::default();

        assert_eq!(
            explicit_position_assignment(Some(&mut record), TracePoint::new(7, 9)),
            Some(PlacementSideEffect {
                helper: PlacementHelper::AssignRecordToTileObjectChain,
                position: TracePoint::new(7, 9),
            })
        );
        assert_eq!(
            record,
            PositionTargetRecord {
                byte_0d_x: 7,
                byte_0e_y: 9,
                ..PositionTargetRecord::default()
            }
        );

        assert_eq!(
            explicit_position_assignment(Some(&mut record), TracePoint::new(0, 9)),
            None
        );
        assert_eq!(
            explicit_position_assignment(None, TracePoint::new(7, 9)),
            None
        );
    }

    #[test]
    fn explicit_spawned_adventure_object_position_assignment_matches_original_direct_branch() {
        let mut record = SpawnedRecord::default();

        assert_eq!(
            explicit_spawned_adventure_object_position_assignment(
                Some(&mut record),
                TracePoint::new(7, 9),
            ),
            Some(PlacementSideEffect {
                helper: PlacementHelper::AssignRecordToTileObjectChain,
                position: TracePoint::new(7, 9),
            })
        );
        assert_eq!(record.map_x_byte_0d, 7);
        assert_eq!(record.map_y_byte_0e, 9);

        assert_eq!(
            explicit_spawned_adventure_object_position_assignment(
                Some(&mut record),
                TracePoint::new(0, 9),
            ),
            None
        );
        assert_eq!(record.map_x_byte_0d, 7);
        assert_eq!(record.map_y_byte_0e, 9);
        assert_eq!(
            explicit_spawned_adventure_object_position_assignment(None, TracePoint::new(7, 9),),
            None
        );
    }

    #[test]
    fn position_assignment_entry_matches_original_branch_selection() {
        let mut record = PositionTargetRecord::default();

        assert_eq!(
            position_assignment_entry(Some(&mut record), TracePoint::new(0x107, 0x109)),
            PlacementDecision::Place(PlacementSideEffect {
                helper: PlacementHelper::AssignRecordToTileObjectChain,
                position: TracePoint::new(0x107, 0x109),
            })
        );
        assert_eq!(
            record,
            PositionTargetRecord {
                byte_0d_x: 7,
                byte_0e_y: 9,
                ..PositionTargetRecord::default()
            }
        );

        assert_eq!(
            position_assignment_entry(Some(&mut record), TracePoint::new(0, 9)),
            PlacementDecision::SearchRandom
        );
        assert_eq!(
            position_assignment_entry(None, TracePoint::new(7, 9)),
            PlacementDecision::Noop
        );
    }

    #[test]
    fn random_position_assignment_candidate_matches_original_accepted_branch() {
        let records = [
            TraceListRecord {
                next: None,
                word_08: 0x1000,
                child_head_14: Some(1),
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
            TraceListRecord {
                next: None,
                word_08: 0x2000,
                child_head_14: None,
            },
        ];
        let mut record = PositionTargetRecord::default();
        let open_tile = TileCell {
            word6: RANDOM_POSITION_TILE_WORD6,
            ..TileCell::default()
        };

        assert_eq!(
            random_position_assignment_candidate(
                Some(&mut record),
                TracePoint::new(7, 9),
                open_tile,
                &records,
                None,
            ),
            Some(PlacementSideEffect {
                helper: PlacementHelper::AssignRecordToTileObjectChain,
                position: TracePoint::new(7, 9),
            })
        );
        assert_eq!(
            record,
            PositionTargetRecord {
                byte_0d_x: 7,
                byte_0e_y: 9,
                ..PositionTargetRecord::default()
            }
        );

        record = PositionTargetRecord::default();
        assert_eq!(
            random_position_assignment_candidate(
                Some(&mut record),
                TracePoint::new(7, 9),
                TileCell {
                    word0: 1,
                    ..open_tile
                },
                &records,
                Some(0),
            ),
            None
        );
        assert_eq!(record, PositionTargetRecord::default());
    }

    #[test]
    fn random_position_assignment_search_matches_original_retry_loop() {
        let records = [
            TraceListRecord {
                next: None,
                word_08: 0x1000,
                child_head_14: Some(1),
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
        ];
        let mut record = PositionTargetRecord::default();
        let open_tile = TileCell {
            word6: RANDOM_POSITION_TILE_WORD6,
            ..TileCell::default()
        };
        let candidates = [
            TracePoint::new(0x63, 9),
            TracePoint::new(7, 9),
            TracePoint::new(8, 10),
            TracePoint::new(9, 11),
        ];
        let mut queried = Vec::new();

        assert_eq!(
            random_position_assignment_search(
                Some(&mut record),
                candidates,
                &records,
                |position| {
                    queried.push(position);
                    match (position.x, position.y) {
                        (0x63, 9) => Some((open_tile, None)),
                        (7, 9) => Some((
                            TileCell {
                                word6: 8,
                                ..TileCell::default()
                            },
                            None,
                        )),
                        (8, 10) => Some((
                            TileCell {
                                word0: 1,
                                ..open_tile
                            },
                            Some(0),
                        )),
                        (9, 11) => Some((open_tile, None)),
                        _ => None,
                    }
                },
            ),
            Some(PlacementSideEffect {
                helper: PlacementHelper::AssignRecordToTileObjectChain,
                position: TracePoint::new(9, 11),
            })
        );

        assert_eq!(queried, candidates);
        assert_eq!(record.byte_0d_x, 9);
        assert_eq!(record.byte_0e_y, 11);

        assert_eq!(
            random_position_assignment_search(
                None,
                [TracePoint::new(9, 11)],
                &records,
                |_| panic!("null target should return before candidate lookup"),
            ),
            None
        );
    }

    #[test]
    fn explicit_empty_position_placement_matches_original_direct_branch() {
        assert_eq!(
            explicit_empty_position_placement(
                TracePoint::new(7, 9),
                TileCell {
                    word2: 0,
                    ..TileCell::default()
                },
            ),
            Some(PlacementSideEffect {
                helper: PlacementHelper::AssignEmptyPositionRecord,
                position: TracePoint::new(7, 9),
            })
        );
        assert_eq!(
            explicit_empty_position_placement(
                TracePoint::new(7, 9),
                TileCell {
                    word2: 1,
                    ..TileCell::default()
                },
            ),
            None
        );
        assert_eq!(
            explicit_empty_position_placement(
                TracePoint::new(0, 9),
                TileCell {
                    word2: 0,
                    ..TileCell::default()
                },
            ),
            None
        );
    }

    #[test]
    fn empty_random_position_placement_search_matches_original_retry_loop() {
        let records = [
            TraceListRecord {
                next: None,
                word_08: 0x1000,
                child_head_14: Some(1),
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
        ];
        let open_tile = TileCell {
            word6: RANDOM_POSITION_TILE_WORD6,
            ..TileCell::default()
        };
        let candidates = [
            TracePoint::new(7, 9),
            TracePoint::new(8, 10),
            TracePoint::new(9, 11),
        ];
        let mut queried = Vec::new();

        assert_eq!(
            empty_random_position_placement_search(candidates, &records, |position| {
                queried.push(position);
                match (position.x, position.y) {
                    (7, 9) => Some((
                        TileCell {
                            word2: 1,
                            ..open_tile
                        },
                        None,
                    )),
                    (8, 10) => Some((
                        TileCell {
                            word0: 1,
                            ..open_tile
                        },
                        Some(0),
                    )),
                    (9, 11) => Some((open_tile, None)),
                    _ => None,
                }
            }),
            Some(PlacementSideEffect {
                helper: PlacementHelper::AssignEmptyPositionRecord,
                position: TracePoint::new(9, 11),
            })
        );

        assert_eq!(queried, candidates);
        assert_eq!(
            empty_random_position_placement_search([TracePoint::new(7, 9)], &records, |_| { None },),
            None
        );
    }

    #[test]
    fn encounter_position_search_accepts_original_dungeon_position() {
        let origin = TracePoint::new(7, 9);

        let outcome = encounter_position_search(
            origin,
            |_| panic!("accepted origin should not request random rolls"),
            |position| position == origin,
        );

        assert_eq!(
            outcome,
            EncounterPositionSearchOutcome {
                accepted_position: Some(origin),
                checked_positions: vec![origin],
                cleared_position: None,
                message: None,
                dos_return: 1,
            }
        );
    }

    #[test]
    fn encounter_position_search_uses_original_radius_candidate_formula() {
        let origin = TracePoint::new(10, 20);
        let mut rolls = [1, 3].into_iter();
        let mut limits = Vec::new();
        let accepted_candidate = TracePoint::new(11, 19);

        let outcome = encounter_position_search(
            origin,
            |limit| {
                limits.push(limit);
                rolls.next().unwrap()
            },
            |position| position == accepted_candidate,
        );

        assert_eq!(limits, [3, 3]);
        assert_eq!(outcome.accepted_position, Some(accepted_candidate));
        assert_eq!(outcome.checked_positions, [origin, accepted_candidate]);
        assert_eq!(outcome.cleared_position, None);
        assert_eq!(outcome.message, None);
        assert_eq!(outcome.dos_return, 1);
    }

    #[test]
    fn encounter_position_search_rechecks_last_candidate_after_radius_expands() {
        let origin = TracePoint::new(10, 20);
        let repeated_candidate = TracePoint::new(11, 21);
        let mut limits = Vec::new();
        let mut predicate_calls = 0;

        let outcome = encounter_position_search(
            origin,
            |limit| {
                limits.push(limit);
                1
            },
            |position| {
                predicate_calls += 1;
                position == repeated_candidate && predicate_calls == 35
            },
        );

        assert_eq!(
            limits,
            vec![3; (1 + ENCOUNTER_POSITION_SEARCH_RANDOM_RETRIES_PER_RADIUS) * 2]
        );
        assert_eq!(outcome.accepted_position, Some(repeated_candidate));
        assert_eq!(outcome.checked_positions.len(), 35);
        assert_eq!(outcome.checked_positions[0], origin);
        assert!(outcome.checked_positions[1..]
            .iter()
            .all(|position| *position == repeated_candidate));
        assert_eq!(outcome.cleared_position, None);
        assert_eq!(outcome.message, None);
        assert_eq!(outcome.dos_return, 1);
    }

    #[test]
    fn encounter_position_search_clears_position_after_exhaustion() {
        let origin = TracePoint::new(10, 20);
        let mut limits = Vec::new();

        let outcome = encounter_position_search(
            origin,
            |limit| {
                limits.push(limit);
                1
            },
            |_| false,
        );

        assert_eq!(outcome.accepted_position, None);
        assert_eq!(outcome.cleared_position, Some(TracePoint::new(0, 0)));
        assert_eq!(
            outcome.message,
            Some(EncounterPositionSearchMessage::NoDungeonPositionAvailable)
        );
        assert_eq!(outcome.dos_return, 0);
        assert_eq!(limits.len(), 2050);
        assert_eq!(outcome.checked_positions.len(), 1058);
        assert_eq!(outcome.checked_positions[0], origin);
    }

    #[test]
    fn encounter_occupant_position_search_returns_first_occupied_dungeon_candidate() {
        let origin = TracePoint::new(10, 20);
        let mut rolls = [1, 3].into_iter();
        let mut limits = Vec::new();
        let occupied_position = TracePoint::new(11, 19);

        let outcome = encounter_occupant_position_search(
            origin,
            |limit| {
                limits.push(limit);
                rolls.next().unwrap()
            },
            |position| (position == occupied_position).then_some(7),
        );

        assert_eq!(limits, [3, 3]);
        assert_eq!(
            outcome.occupant,
            Some(EncounterOccupantPosition {
                position: occupied_position,
                record_index: 7,
            })
        );
        assert_eq!(outcome.bounds_checked_positions, [occupied_position]);
        assert_eq!(
            outcome.occupancy_checks,
            [EncounterOccupantPositionCheck {
                position: occupied_position,
                record_index: Some(7),
            }]
        );
    }

    #[test]
    fn encounter_occupant_position_search_filters_out_of_bounds_candidates_before_lookup() {
        let origin = TracePoint::new(1, 1);
        let mut rolls = [3, 3, 2, 2].into_iter();
        let mut limits = Vec::new();
        let out_of_bounds_position = TracePoint::new(0, 0);
        let open_position = TracePoint::new(1, 1);

        let outcome = encounter_occupant_position_search(
            origin,
            |limit| {
                limits.push(limit);
                rolls.next().unwrap()
            },
            |position| {
                assert_eq!(position, open_position);
                Some(3)
            },
        );

        assert_eq!(limits, [3, 3, 3, 3]);
        assert_eq!(
            outcome.bounds_checked_positions,
            [out_of_bounds_position, open_position]
        );
        assert_eq!(
            outcome.occupancy_checks,
            [EncounterOccupantPositionCheck {
                position: open_position,
                record_index: Some(3),
            }]
        );
        assert_eq!(
            outcome.occupant,
            Some(EncounterOccupantPosition {
                position: open_position,
                record_index: 3,
            })
        );
    }

    #[test]
    fn encounter_occupant_position_search_rechecks_last_candidate_after_radius_expands() {
        let origin = TracePoint::new(10, 20);
        let repeated_candidate = TracePoint::new(11, 21);
        let mut limits = Vec::new();
        let mut occupancy_calls = 0;

        let outcome = encounter_occupant_position_search(
            origin,
            |limit| {
                limits.push(limit);
                1
            },
            |position| {
                occupancy_calls += 1;
                (position == repeated_candidate && occupancy_calls == 18).then_some(11)
            },
        );

        assert_eq!(
            limits,
            vec![3; (1 + ENCOUNTER_OCCUPANT_POSITION_SEARCH_OCCUPANCY_RETRIES_PER_RADIUS) * 2]
        );
        assert_eq!(outcome.bounds_checked_positions.len(), 17);
        assert!(outcome
            .bounds_checked_positions
            .iter()
            .all(|position| *position == repeated_candidate));
        assert_eq!(outcome.occupancy_checks.len(), 18);
        assert_eq!(
            outcome.occupant,
            Some(EncounterOccupantPosition {
                position: repeated_candidate,
                record_index: 11,
            })
        );
    }

    #[test]
    fn encounter_occupant_position_search_returns_null_after_radius_limit() {
        let origin = TracePoint::new(10, 20);
        let mut limits = Vec::new();

        let outcome = encounter_occupant_position_search(
            origin,
            |limit| {
                limits.push(limit);
                1
            },
            |_| None,
        );

        assert_eq!(outcome.occupant, None);
        assert_eq!(outcome.bounds_checked_positions.len(), 113);
        assert_eq!(outcome.occupancy_checks.len(), 120);
        assert_eq!(limits.len(), 226);
        assert_eq!(
            &limits[..34],
            vec![3; (1 + ENCOUNTER_OCCUPANT_POSITION_SEARCH_OCCUPANCY_RETRIES_PER_RADIUS) * 2]
                .as_slice()
        );
        assert_eq!(&limits[34..66], vec![7; 32].as_slice());
        assert_eq!(
            outcome.occupancy_checks.last(),
            Some(&EncounterOccupantPositionCheck {
                position: TracePoint::new(23, 33),
                record_index: None,
            })
        );
    }

    #[test]
    fn empty_position_assignment_entry_matches_original_branch_selection() {
        assert_eq!(
            empty_position_assignment_entry(
                TracePoint::new(7, 9),
                TileCell {
                    word2: 0,
                    word6: 0,
                    ..TileCell::default()
                },
            ),
            PlacementDecision::Place(PlacementSideEffect {
                helper: PlacementHelper::AssignEmptyPositionRecord,
                position: TracePoint::new(7, 9),
            })
        );
        assert_eq!(
            empty_position_assignment_entry(
                TracePoint::new(7, 9),
                TileCell {
                    word2: 1,
                    ..TileCell::default()
                },
            ),
            PlacementDecision::SearchRandom
        );
        assert_eq!(
            empty_position_assignment_entry(
                TracePoint::new(0, 9),
                TileCell {
                    word2: 0,
                    ..TileCell::default()
                },
            ),
            PlacementDecision::SearchRandom
        );
    }

    #[test]
    fn empty_random_position_placement_candidate_matches_original_accepted_branch() {
        let records = [
            TraceListRecord {
                next: None,
                word_08: 0x1000,
                child_head_14: Some(1),
            },
            TraceListRecord {
                next: None,
                word_08: TRACE_BLOCKER_MARKER_ID,
                child_head_14: None,
            },
            TraceListRecord {
                next: None,
                word_08: 0x2000,
                child_head_14: None,
            },
        ];
        let open_tile = TileCell {
            word6: RANDOM_POSITION_TILE_WORD6,
            ..TileCell::default()
        };

        assert_eq!(
            empty_random_position_placement_candidate(
                TracePoint::new(7, 9),
                open_tile,
                &records,
                None,
            ),
            Some(PlacementSideEffect {
                helper: PlacementHelper::AssignEmptyPositionRecord,
                position: TracePoint::new(7, 9),
            })
        );
        assert_eq!(
            empty_random_position_placement_candidate(
                TracePoint::new(7, 9),
                TileCell {
                    word2: 1,
                    ..open_tile
                },
                &records,
                None,
            ),
            None
        );
    }

    #[test]
    fn place_record_matches_original_new_tile_object_slot() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word0_table = vec![None; TILE_WORD0_TABLE_LEN];
        let mut records = [
            PositionTargetRecord {
                next: Some(1),
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord::default(),
        ];

        assert_eq!(
            place_record(
                &mut tile,
                &mut aux,
                &mut word0_table,
                &mut records,
                Some(0),
                TracePoint::new(7, 9),
            ),
            PlacementTableResult::PlacedInNewSlot { slot: 1 }
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word0, 1);
        assert_eq!(word0_table[1], Some(0));
        assert_eq!(records[0].byte_0d_x, 7);
        assert_eq!(records[0].byte_0e_y, 9);
        assert_eq!(records[1].byte_0d_x, 7);
        assert_eq!(records[1].byte_0e_y, 9);
        assert_eq!(records[1].next, None);
    }

    #[test]
    fn place_record_matches_original_existing_tile_object_slot() {
        let mut tile = TileCell {
            word0: 5,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word0_table = vec![None; TILE_WORD0_TABLE_LEN];
        word0_table[5] = Some(3);
        let mut records = [
            PositionTargetRecord {
                next: Some(1),
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord::default(),
            PositionTargetRecord::default(),
            PositionTargetRecord::default(),
        ];

        assert_eq!(
            place_record(
                &mut tile,
                &mut aux,
                &mut word0_table,
                &mut records,
                Some(0),
                TracePoint::new(7, 9),
            ),
            PlacementTableResult::InsertedIntoExistingSlot { slot: 5 }
        );

        assert_eq!(tile.word0, 5);
        assert_eq!(word0_table[5], Some(0));
        assert_eq!(records[0].byte_0d_x, 7);
        assert_eq!(records[1].byte_0e_y, 9);
        assert_eq!(records[1].next, Some(3));
        assert_eq!(records[3].previous, Some(1));
        assert_eq!(records[3].byte_0d_x, 0);
    }

    #[test]
    fn place_record_matches_original_full_tile_object_table() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word0_table = vec![None; TILE_WORD0_TABLE_LEN];
        word0_table
            .iter_mut()
            .take(TILE_WORD0_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE)
            .skip(1)
            .for_each(|slot| *slot = Some(99));
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            place_record(
                &mut tile,
                &mut aux,
                &mut word0_table,
                &mut records,
                Some(0),
                TracePoint::new(7, 9),
            ),
            PlacementTableResult::SlotFull
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word0, 0);
        assert_eq!(records[0], PositionTargetRecord::default());
    }

    #[test]
    fn place_map_tile_object_chain_matches_original_common_render_tail() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word0_table = vec![None; TILE_WORD0_TABLE_LEN];
        let mut records = [
            PositionTargetRecord {
                next: Some(1),
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord::default(),
        ];

        let outcome = place_map_tile_object_chain(
            &mut tile,
            &mut aux,
            &mut word0_table,
            &mut records,
            Some(0),
            TracePoint::new(7, 9),
        );

        assert_eq!(
            outcome,
            MapTileWord0ObjectChainPlacementOutcome {
                table_result: PlacementTableResult::PlacedInNewSlot { slot: 1 },
                message: None,
                render_call: Some(MapTileWord0ObjectChainRenderCall {
                    target: 0,
                    code: MAP_TILE_WORD0_OBJECT_CHAIN_RENDER_CODE,
                }),
            }
        );
        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word0, 1);
        assert_eq!(word0_table[1], Some(0));
        assert_eq!(records[0].byte_0d_x, 7);
        assert_eq!(records[1].byte_0e_y, 9);
    }

    #[test]
    fn place_map_tile_object_chain_matches_original_null_target_return() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word0_table = vec![None; TILE_WORD0_TABLE_LEN];
        let mut records = [PositionTargetRecord::default()];

        let outcome = place_map_tile_object_chain(
            &mut tile,
            &mut aux,
            &mut word0_table,
            &mut records,
            None,
            TracePoint::new(7, 9),
        );

        assert_eq!(
            outcome,
            MapTileWord0ObjectChainPlacementOutcome {
                table_result: PlacementTableResult::NoTarget,
                message: None,
                render_call: None,
            }
        );
        assert_eq!(aux, AuxCell::default());
        assert_eq!(tile, TileCell::default());
        assert!(word0_table.iter().all(Option::is_none));
        assert_eq!(records[0], PositionTargetRecord::default());
    }

    #[test]
    fn place_map_tile_object_chain_matches_original_full_table_message_then_render() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word0_table = vec![None; TILE_WORD0_TABLE_LEN];
        word0_table
            .iter_mut()
            .take(TILE_WORD0_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE)
            .skip(1)
            .for_each(|slot| *slot = Some(99));
        let mut records = [PositionTargetRecord::default()];

        let outcome = place_map_tile_object_chain(
            &mut tile,
            &mut aux,
            &mut word0_table,
            &mut records,
            Some(0),
            TracePoint::new(7, 9),
        );

        assert_eq!(
            outcome,
            MapTileWord0ObjectChainPlacementOutcome {
                table_result: PlacementTableResult::SlotFull,
                message: Some(MapTileWord0ObjectChainPlacementMessage::OccupancyTableFull),
                render_call: Some(MapTileWord0ObjectChainRenderCall {
                    target: 0,
                    code: MAP_TILE_WORD0_OBJECT_CHAIN_RENDER_CODE,
                }),
            }
        );
        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word0, 0);
        assert_eq!(records[0], PositionTargetRecord::default());
    }

    #[test]
    fn place_map_tile_feature_chain_matches_original_new_tile_feature_slot() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        let mut records = [
            PositionTargetRecord {
                next: Some(1),
                byte_0d_x: 0xaa,
                byte_0e_y: 0xbb,
                byte_2b_x: 0xcc,
                byte_2c_y: 0xdd,
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord {
                byte_0d_x: 0x11,
                byte_0e_y: 0x22,
                byte_2b_x: 0x33,
                byte_2c_y: 0x44,
                ..PositionTargetRecord::default()
            },
        ];

        assert_eq!(
            place_map_tile_feature_chain(&mut tile, &mut aux, &mut word4_table, &mut records, 0,),
            PlacementTableResult::PlacedInNewSlot { slot: 1 }
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word4, 1);
        assert_eq!(word4_table[1], Some(0));
        assert_eq!(records[0].next, Some(1));
        assert_eq!(records[0].byte_0d_x, 0xaa);
        assert_eq!(records[0].byte_0e_y, 0xbb);
        assert_eq!(records[0].byte_2b_x, 0xcc);
        assert_eq!(records[0].byte_2c_y, 0xdd);
        assert_eq!(records[1].byte_0d_x, 0x11);
        assert_eq!(records[1].byte_0e_y, 0x22);
        assert_eq!(records[1].byte_2b_x, 0x33);
        assert_eq!(records[1].byte_2c_y, 0x44);
    }

    #[test]
    fn place_map_tile_feature_chain_matches_original_existing_tile_feature_slot() {
        let mut tile = TileCell {
            word4: 5,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table[5] = Some(3);
        let mut records = [
            PositionTargetRecord {
                next: Some(1),
                byte_0d_x: 0xaa,
                byte_0e_y: 0xbb,
                byte_2b_x: 0xcc,
                byte_2c_y: 0xdd,
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord {
                byte_0d_x: 0x11,
                byte_0e_y: 0x22,
                byte_2b_x: 0x33,
                byte_2c_y: 0x44,
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord::default(),
            PositionTargetRecord {
                byte_0d_x: 0x55,
                byte_0e_y: 0x66,
                ..PositionTargetRecord::default()
            },
        ];

        assert_eq!(
            place_map_tile_feature_chain(&mut tile, &mut aux, &mut word4_table, &mut records, 0,),
            PlacementTableResult::InsertedIntoExistingSlot { slot: 5 }
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word4, 5);
        assert_eq!(word4_table[5], Some(0));
        assert_eq!(records[0].byte_0d_x, 0xaa);
        assert_eq!(records[0].byte_0e_y, 0xbb);
        assert_eq!(records[0].byte_2b_x, 0xcc);
        assert_eq!(records[0].byte_2c_y, 0xdd);
        assert_eq!(records[1].next, Some(3));
        assert_eq!(records[1].byte_0d_x, 0x11);
        assert_eq!(records[1].byte_0e_y, 0x22);
        assert_eq!(records[3].previous, Some(1));
        assert_eq!(records[3].byte_0d_x, 0x55);
        assert_eq!(records[3].byte_0e_y, 0x66);
    }

    #[test]
    fn place_map_tile_feature_chain_matches_original_last_allowed_slot() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table
            .iter_mut()
            .take(TILE_WORD4_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE - 1)
            .skip(1)
            .for_each(|slot| *slot = Some(99));
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            place_map_tile_feature_chain(&mut tile, &mut aux, &mut word4_table, &mut records, 0,),
            PlacementTableResult::PlacedInNewSlot {
                slot: TILE_WORD4_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE - 1
            }
        );

        assert_eq!(
            tile.word4,
            (TILE_WORD4_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE - 1) as u16
        );
        assert_eq!(
            word4_table[TILE_WORD4_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE - 1],
            Some(0)
        );
    }

    #[test]
    fn place_map_tile_feature_chain_matches_original_rejects_slot_limit() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table
            .iter_mut()
            .take(TILE_WORD4_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE)
            .skip(1)
            .for_each(|slot| *slot = Some(99));
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            place_map_tile_feature_chain(&mut tile, &mut aux, &mut word4_table, &mut records, 0,),
            PlacementTableResult::SlotFull
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word4, 0);
        assert_eq!(word4_table[TILE_WORD4_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE], None);
        assert_eq!(records[0], PositionTargetRecord::default());
    }

    #[test]
    fn place_map_tile_feature_chain_ignores_invalid_safe_rust_target() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            place_map_tile_feature_chain(&mut tile, &mut aux, &mut word4_table, &mut records, 7,),
            PlacementTableResult::NoTarget
        );

        assert_eq!(aux, AuxCell::default());
        assert_eq!(tile, TileCell::default());
        assert!(word4_table.iter().all(Option::is_none));
    }

    #[test]
    fn place_empty_record_matches_original_new_tile_empty_object_slot() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            place_empty_record(
                &mut tile,
                &mut aux,
                &mut word2_table,
                &mut records,
                0,
                TracePoint::new(7, 9),
            ),
            PlacementTableResult::PlacedInNewSlot { slot: 1 }
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word2, 1);
        assert_eq!(word2_table[1], Some(0));
        assert_eq!(records[0].byte_2b_x, 7);
        assert_eq!(records[0].byte_2c_y, 9);
    }

    #[test]
    fn place_empty_record_matches_original_occupied_tile_empty_object_tile() {
        let mut tile = TileCell {
            word2: 7,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        word2_table[7] = Some(99);
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            place_empty_record(
                &mut tile,
                &mut aux,
                &mut word2_table,
                &mut records,
                0,
                TracePoint::new(7, 9),
            ),
            PlacementTableResult::PositionOnlyOnOccupiedTile { slot: 7 }
        );

        assert_eq!(tile.word2, 7);
        assert_eq!(word2_table[7], Some(99));
        assert_eq!(records[0].byte_2b_x, 7);
        assert_eq!(records[0].byte_2c_y, 9);
    }

    #[test]
    fn place_empty_record_matches_original_full_tile_empty_object_table() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        word2_table
            .iter_mut()
            .take(TILE_WORD2_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE)
            .skip(1)
            .for_each(|slot| *slot = Some(99));
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            place_empty_record(
                &mut tile,
                &mut aux,
                &mut word2_table,
                &mut records,
                0,
                TracePoint::new(7, 9),
            ),
            PlacementTableResult::SlotFull
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word2, 0);
        assert_eq!(records[0].byte_2b_x, 7);
        assert_eq!(records[0].byte_2c_y, 9);
    }

    #[test]
    fn place_map_tile_empty_object_matches_original_target_and_related_render_calls() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        let mut records = [
            PositionTargetRecord::default(),
            PositionTargetRecord::default(),
            PositionTargetRecord::default(),
        ];

        let outcome = place_map_tile_empty_object(
            &mut tile,
            &mut aux,
            &mut word2_table,
            &mut records,
            0,
            Some(EmptyPlacementRelatedRecords {
                first: Some(1),
                second: Some(2),
            }),
            TracePoint::new(7, 9),
        );

        assert_eq!(
            outcome,
            MapTileWord2EmptyObjectPlacementOutcome {
                table_result: PlacementTableResult::PlacedInNewSlot { slot: 1 },
                message: None,
                target_render_call: Some(MapTileWord2EmptyObjectPlacementRenderCall {
                    routine: MapTileWord2EmptyObjectPlacementRenderRoutine::TargetRender,
                    target: 0,
                    code: MAP_TILE_WORD2_EMPTY_OBJECT_RENDER_CODE,
                }),
                related_render_calls: [
                    Some(MapTileWord2EmptyObjectPlacementRenderCall {
                        routine: MapTileWord2EmptyObjectPlacementRenderRoutine::RelatedRender,
                        target: 1,
                        code: MAP_TILE_WORD2_EMPTY_OBJECT_RENDER_CODE,
                    }),
                    Some(MapTileWord2EmptyObjectPlacementRenderCall {
                        routine: MapTileWord2EmptyObjectPlacementRenderRoutine::RelatedRender,
                        target: 2,
                        code: MAP_TILE_WORD2_EMPTY_OBJECT_RENDER_CODE,
                    }),
                ],
            }
        );
        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word2, 1);
        assert_eq!(word2_table[1], Some(0));
        assert_eq!(records[0].byte_2b_x, 7);
        assert_eq!(records[0].byte_2c_y, 9);
        assert_eq!(records[1].byte_0d_x, 7);
        assert_eq!(records[1].byte_0e_y, 9);
        assert_eq!(records[2].byte_0d_x, 7);
        assert_eq!(records[2].byte_0e_y, 9);
    }

    #[test]
    fn place_map_tile_empty_object_matches_original_full_table_message_then_render() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        word2_table
            .iter_mut()
            .take(TILE_WORD2_OCCUPANCY_SLOT_LIMIT_EXCLUSIVE)
            .skip(1)
            .for_each(|slot| *slot = Some(99));
        let mut records = [PositionTargetRecord::default()];

        let outcome = place_map_tile_empty_object(
            &mut tile,
            &mut aux,
            &mut word2_table,
            &mut records,
            0,
            None,
            TracePoint::new(7, 9),
        );

        assert_eq!(
            outcome,
            MapTileWord2EmptyObjectPlacementOutcome {
                table_result: PlacementTableResult::SlotFull,
                message: Some(MapTileWord2EmptyObjectPlacementMessage::OccupancyTableFull),
                target_render_call: Some(MapTileWord2EmptyObjectPlacementRenderCall {
                    routine: MapTileWord2EmptyObjectPlacementRenderRoutine::TargetRender,
                    target: 0,
                    code: MAP_TILE_WORD2_EMPTY_OBJECT_RENDER_CODE,
                }),
                related_render_calls: [None, None],
            }
        );
        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word2, 0);
        assert_eq!(records[0].byte_2b_x, 7);
        assert_eq!(records[0].byte_2c_y, 9);
    }

    #[test]
    fn place_map_tile_empty_object_matches_original_occupied_tile_message_then_render() {
        let mut tile = TileCell {
            word2: 7,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        word2_table[7] = Some(99);
        let mut records = [PositionTargetRecord::default()];

        let outcome = place_map_tile_empty_object(
            &mut tile,
            &mut aux,
            &mut word2_table,
            &mut records,
            0,
            None,
            TracePoint::new(7, 9),
        );

        assert_eq!(
            outcome,
            MapTileWord2EmptyObjectPlacementOutcome {
                table_result: PlacementTableResult::PositionOnlyOnOccupiedTile { slot: 7 },
                message: Some(MapTileWord2EmptyObjectPlacementMessage::TileAlreadyOccupied),
                target_render_call: Some(MapTileWord2EmptyObjectPlacementRenderCall {
                    routine: MapTileWord2EmptyObjectPlacementRenderRoutine::TargetRender,
                    target: 0,
                    code: MAP_TILE_WORD2_EMPTY_OBJECT_RENDER_CODE,
                }),
                related_render_calls: [None, None],
            }
        );
        assert_eq!(tile.word2, 7);
        assert_eq!(word2_table[7], Some(99));
        assert_eq!(records[0].byte_2b_x, 7);
        assert_eq!(records[0].byte_2c_y, 9);
    }

    #[test]
    fn place_map_tile_empty_object_ignores_invalid_safe_rust_target() {
        let mut tile = TileCell::default();
        let mut aux = AuxCell::default();
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        let mut records = [PositionTargetRecord::default()];

        let outcome = place_map_tile_empty_object(
            &mut tile,
            &mut aux,
            &mut word2_table,
            &mut records,
            7,
            Some(EmptyPlacementRelatedRecords {
                first: Some(0),
                second: None,
            }),
            TracePoint::new(7, 9),
        );

        assert_eq!(
            outcome,
            MapTileWord2EmptyObjectPlacementOutcome {
                table_result: PlacementTableResult::NoTarget,
                message: None,
                target_render_call: None,
                related_render_calls: [None, None],
            }
        );
        assert_eq!(aux, AuxCell::default());
        assert_eq!(tile, TileCell::default());
        assert!(word2_table.iter().all(Option::is_none));
        assert_eq!(records[0], PositionTargetRecord::default());
    }

    #[test]
    fn propagate_empty_record_related_positions_matches_original_no_related_pointer() {
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            propagate_empty_record_related_positions(&mut records, None, TracePoint::new(7, 9),),
            [None, None]
        );
        assert_eq!(records[0], PositionTargetRecord::default());
    }

    #[test]
    fn propagate_empty_record_related_positions_matches_original_first_and_second() {
        let mut records = [
            PositionTargetRecord::default(),
            PositionTargetRecord::default(),
            PositionTargetRecord::default(),
        ];

        assert_eq!(
            propagate_empty_record_related_positions(
                &mut records,
                Some(EmptyPlacementRelatedRecords {
                    first: Some(0),
                    second: Some(2),
                }),
                TracePoint::new(0x107, 0x109),
            ),
            [Some(0), Some(2)]
        );

        assert_eq!(records[0].byte_0d_x, 7);
        assert_eq!(records[0].byte_0e_y, 9);
        assert_eq!(records[1], PositionTargetRecord::default());
        assert_eq!(records[2].byte_0d_x, 7);
        assert_eq!(records[2].byte_0e_y, 9);
    }

    #[test]
    fn propagate_empty_record_related_positions_matches_original_skips_aliased_second() {
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            propagate_empty_record_related_positions(
                &mut records,
                Some(EmptyPlacementRelatedRecords {
                    first: Some(0),
                    second: Some(0),
                }),
                TracePoint::new(7, 9),
            ),
            [Some(0), None]
        );

        assert_eq!(records[0].byte_0d_x, 7);
        assert_eq!(records[0].byte_0e_y, 9);
    }

    #[test]
    fn propagate_empty_record_related_positions_matches_original_second_only() {
        let mut records = [
            PositionTargetRecord::default(),
            PositionTargetRecord::default(),
            PositionTargetRecord::default(),
        ];

        assert_eq!(
            propagate_empty_record_related_positions(
                &mut records,
                Some(EmptyPlacementRelatedRecords {
                    first: None,
                    second: Some(2),
                }),
                TracePoint::new(7, 9),
            ),
            [None, Some(2)]
        );

        assert_eq!(records[0], PositionTargetRecord::default());
        assert_eq!(records[2].byte_0d_x, 7);
        assert_eq!(records[2].byte_0e_y, 9);
    }

    #[test]
    fn remove_empty_record_matches_original_clears_matching_tile_empty_object_head() {
        let mut tile = TileCell {
            word2: 7,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        word2_table[7] = Some(0);
        let mut records = [PositionTargetRecord {
            byte_2b_x: 12,
            byte_2c_y: 14,
            ..PositionTargetRecord::default()
        }];

        assert_eq!(
            remove_empty_record(&mut tile, &mut aux, &mut word2_table, &mut records, 0, None,),
            Some(EmptyRecordRemovalResult {
                position: TracePoint::new(12, 14),
                target_render_routine: EmptyRecordRemovalRenderRoutine::TargetRender,
                target_render_code: EMPTY_RECORD_REMOVAL_RENDER_CODE,
                related_render_routine: EmptyRecordRemovalRenderRoutine::RelatedRender,
                related_render_targets: [None, None],
                word2_slot: 7,
                word2_head_matched_target: true,
                target_coordinates_cleared: true,
                message: None,
            })
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word2, 0);
        assert_eq!(word2_table[7], None);
        assert_eq!(records[0].byte_2b_x, 0);
        assert_eq!(records[0].byte_2c_y, 0);
    }

    #[test]
    fn remove_map_tile_object_singleton_clears_matching_word0_head() {
        let mut tile = TileCell {
            word0: 3,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word0_table = vec![None; 0x12c];
        word0_table[3] = Some(0);
        let mut records = [PositionTargetRecord {
            byte_0d_x: 5,
            byte_0e_y: 6,
            ..PositionTargetRecord::default()
        }];

        assert_eq!(
            remove_map_tile_object_singleton(
                &mut tile,
                &mut aux,
                &mut word0_table,
                &mut records,
                0,
            ),
            Some(MapTileObjectRemovalResult {
                position: TracePoint::new(5, 6),
                word0_slot: 3,
                cleared_singleton_head: true,
                target_coordinates_cleared: true,
                message: None,
            })
        );
        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word0, 0);
        assert_eq!(word0_table[3], None);
        assert_eq!(records[0].byte_0d_x, 0);
        assert_eq!(records[0].byte_0e_y, 0);
    }

    #[test]
    fn remove_empty_record_matches_original_related_position_updates() {
        let mut tile = TileCell {
            word2: 7,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        word2_table[7] = Some(0);
        let mut records = [
            PositionTargetRecord {
                byte_2b_x: 12,
                byte_2c_y: 14,
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord::default(),
            PositionTargetRecord::default(),
        ];

        assert_eq!(
            remove_empty_record(
                &mut tile,
                &mut aux,
                &mut word2_table,
                &mut records,
                0,
                Some(EmptyPlacementRelatedRecords {
                    first: Some(1),
                    second: Some(2),
                }),
            ),
            Some(EmptyRecordRemovalResult {
                position: TracePoint::new(12, 14),
                target_render_routine: EmptyRecordRemovalRenderRoutine::TargetRender,
                target_render_code: EMPTY_RECORD_REMOVAL_RENDER_CODE,
                related_render_routine: EmptyRecordRemovalRenderRoutine::RelatedRender,
                related_render_targets: [Some(1), Some(2)],
                word2_slot: 7,
                word2_head_matched_target: true,
                target_coordinates_cleared: true,
                message: None,
            })
        );

        assert_eq!(records[1].byte_0d_x, 12);
        assert_eq!(records[1].byte_0e_y, 14);
        assert_eq!(records[2].byte_0d_x, 12);
        assert_eq!(records[2].byte_0e_y, 14);
        assert_eq!(records[0].byte_2b_x, 0);
        assert_eq!(records[0].byte_2c_y, 0);
    }

    #[test]
    fn remove_empty_record_matches_original_tile_empty_object_head_mismatch_message() {
        let mut tile = TileCell {
            word2: 7,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        word2_table[7] = Some(2);
        let mut records = [
            PositionTargetRecord {
                byte_2b_x: 12,
                byte_2c_y: 14,
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord::default(),
        ];

        assert_eq!(
            remove_empty_record(
                &mut tile,
                &mut aux,
                &mut word2_table,
                &mut records,
                0,
                Some(EmptyPlacementRelatedRecords {
                    first: Some(1),
                    second: None,
                }),
            ),
            Some(EmptyRecordRemovalResult {
                position: TracePoint::new(12, 14),
                target_render_routine: EmptyRecordRemovalRenderRoutine::TargetRender,
                target_render_code: EMPTY_RECORD_REMOVAL_RENDER_CODE,
                related_render_routine: EmptyRecordRemovalRenderRoutine::RelatedRender,
                related_render_targets: [Some(1), None],
                word2_slot: 7,
                word2_head_matched_target: false,
                target_coordinates_cleared: false,
                message: Some(EmptyRecordRemovalMessage::Word2HeadMismatch),
            })
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word2, 7);
        assert_eq!(word2_table[7], Some(2));
        assert_eq!(records[0].byte_2b_x, 12);
        assert_eq!(records[0].byte_2c_y, 14);
        assert_eq!(records[1].byte_0d_x, 12);
        assert_eq!(records[1].byte_0e_y, 14);
    }

    #[test]
    fn remove_empty_record_ignores_invalid_safe_rust_target() {
        let mut tile = TileCell {
            word2: 7,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        word2_table[7] = Some(0);
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            remove_empty_record(&mut tile, &mut aux, &mut word2_table, &mut records, 9, None,),
            None
        );

        assert_eq!(aux, AuxCell::default());
        assert_eq!(tile.word2, 7);
        assert_eq!(word2_table[7], Some(0));
        assert_eq!(records[0], PositionTargetRecord::default());
    }

    #[test]
    fn empty_record_removal_visual_tail_matches_original_disabled_gate() {
        let mut aux = AuxCell {
            glyph: b' ',
            flags: AUX_FLAG_01,
        };
        let mut target = PositionTargetRecord::default();

        assert_eq!(
            apply_empty_record_removal_visual_tail(
                &mut aux,
                &mut target,
                TracePoint::new(12, 14),
                false,
                true,
                true,
                true,
                0x1234,
            ),
            EmptyRecordRemovalVisualUpdate {
                position: TracePoint::new(12, 14),
                outcome: EmptyRecordRemovalVisualOutcome::VisualDisabled,
                restored_current_target_coordinates: false,
                final_current_target_coordinates_cleared: false,
                display_word: None,
                aux_glyph: None,
                aux_dirty_cleared: false,
            }
        );

        assert_eq!(aux.glyph, b' ');
        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(target.byte_2b_x, 0);
        assert_eq!(target.byte_2c_y, 0);
    }

    #[test]
    fn empty_record_removal_visual_tail_matches_original_current_visibility_reject() {
        let mut aux = AuxCell {
            glyph: b' ',
            flags: AUX_FLAG_01,
        };
        let mut target = PositionTargetRecord::default();

        assert_eq!(
            apply_empty_record_removal_visual_tail(
                &mut aux,
                &mut target,
                TracePoint::new(12, 14),
                true,
                true,
                false,
                true,
                0x1234,
            ),
            EmptyRecordRemovalVisualUpdate {
                position: TracePoint::new(12, 14),
                outcome: EmptyRecordRemovalVisualOutcome::RejectedByCurrentVisibility,
                restored_current_target_coordinates: true,
                final_current_target_coordinates_cleared: true,
                display_word: None,
                aux_glyph: None,
                aux_dirty_cleared: false,
            }
        );

        assert_eq!(aux.glyph, b' ');
        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(target.byte_2b_x, 0);
        assert_eq!(target.byte_2c_y, 0);
    }

    #[test]
    fn empty_record_removal_visual_tail_matches_original_position_visibility_reject() {
        let mut aux = AuxCell {
            glyph: b' ',
            flags: AUX_FLAG_01,
        };
        let mut target = PositionTargetRecord::default();

        assert_eq!(
            apply_empty_record_removal_visual_tail(
                &mut aux,
                &mut target,
                TracePoint::new(12, 14),
                true,
                true,
                true,
                false,
                0x1234,
            ),
            EmptyRecordRemovalVisualUpdate {
                position: TracePoint::new(12, 14),
                outcome: EmptyRecordRemovalVisualOutcome::RejectedByPositionVisibility,
                restored_current_target_coordinates: true,
                final_current_target_coordinates_cleared: true,
                display_word: None,
                aux_glyph: None,
                aux_dirty_cleared: false,
            }
        );

        assert_eq!(aux.glyph, b' ');
        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(target.byte_2b_x, 0);
        assert_eq!(target.byte_2c_y, 0);
    }

    #[test]
    fn empty_record_removal_visual_tail_matches_original_displayed_current_target() {
        let mut aux = AuxCell {
            glyph: b' ',
            flags: AUX_FLAG_01,
        };
        let mut target = PositionTargetRecord::default();

        assert_eq!(
            apply_empty_record_removal_visual_tail(
                &mut aux,
                &mut target,
                TracePoint::new(12, 14),
                true,
                true,
                true,
                true,
                0x1234,
            ),
            EmptyRecordRemovalVisualUpdate {
                position: TracePoint::new(12, 14),
                outcome: EmptyRecordRemovalVisualOutcome::Displayed,
                restored_current_target_coordinates: true,
                final_current_target_coordinates_cleared: true,
                display_word: Some(0x1234),
                aux_glyph: Some(0x34),
                aux_dirty_cleared: true,
            }
        );

        assert_eq!(aux.glyph, 0x34);
        assert_eq!(aux.flags & AUX_FLAG_01, 0);
        assert_eq!(target.byte_2b_x, 0);
        assert_eq!(target.byte_2c_y, 0);
    }

    #[test]
    fn empty_record_removal_visual_tail_matches_original_displayed_non_current_target() {
        let mut aux = AuxCell {
            glyph: b' ',
            flags: AUX_FLAG_01,
        };
        let mut target = PositionTargetRecord {
            byte_2b_x: 0xaa,
            byte_2c_y: 0xbb,
            ..PositionTargetRecord::default()
        };

        assert_eq!(
            apply_empty_record_removal_visual_tail(
                &mut aux,
                &mut target,
                TracePoint::new(12, 14),
                true,
                false,
                true,
                true,
                0x1205,
            ),
            EmptyRecordRemovalVisualUpdate {
                position: TracePoint::new(12, 14),
                outcome: EmptyRecordRemovalVisualOutcome::Displayed,
                restored_current_target_coordinates: false,
                final_current_target_coordinates_cleared: false,
                display_word: Some(0x1205),
                aux_glyph: Some(0x05),
                aux_dirty_cleared: true,
            }
        );

        assert_eq!(aux.glyph, 0x05);
        assert_eq!(aux.flags & AUX_FLAG_01, 0);
        assert_eq!(target.byte_2b_x, 0xaa);
        assert_eq!(target.byte_2c_y, 0xbb);
    }

    #[test]
    fn apply_empty_placement_visual_cell_matches_original_target_glyph_branch() {
        let mut aux = AuxCell {
            glyph: b' ',
            flags: AUX_FLAG_01,
        };

        assert_eq!(
            apply_empty_placement_visual_cell(
                &mut aux,
                PositionTargetRecord {
                    byte_2b_x: 7,
                    byte_2c_y: 9,
                    byte_2e_glyph: b'Z',
                    ..PositionTargetRecord::default()
                },
                0,
                3,
            ),
            EmptyPlacementVisualUpdate {
                position: TracePoint::new(7, 9),
                display_char: b'Z',
                aux_glyph: b'Z',
                source: EmptyPlacementGlyphSource::TargetByte2e,
            }
        );
        assert_eq!(aux.glyph, b'Z');
        assert_eq!(aux.flags & AUX_FLAG_01, 0);
    }

    #[test]
    fn apply_empty_placement_visual_cell_matches_original_random_glyph_branch() {
        let mut aux = AuxCell {
            glyph: b' ',
            flags: AUX_FLAG_01,
        };

        assert_eq!(
            apply_empty_placement_visual_cell(
                &mut aux,
                PositionTargetRecord {
                    byte_2b_x: 7,
                    byte_2c_y: 9,
                    byte_2e_glyph: b'Z',
                    ..PositionTargetRecord::default()
                },
                RECORD_FLAG_RANDOM_DISPLAY_GLYPH,
                0x3a,
            ),
            EmptyPlacementVisualUpdate {
                position: TracePoint::new(7, 9),
                display_char: 0x7a,
                aux_glyph: b'Z',
                source: EmptyPlacementGlyphSource::RandomRoll,
            }
        );
        assert_eq!(aux.glyph, b'Z');
        assert_eq!(aux.flags & AUX_FLAG_01, 0);
    }

    #[test]
    fn empty_placement_notification_calls_match_original_flag_gates() {
        let records = [TraceListRecord {
            next: None,
            word_08: 0,
            child_head_14: Some(2),
        }];

        assert!(empty_placement_notification_calls(
            RECORD_FLAG_SKIP_EMPTY_PLACEMENT_NOTIFICATIONS_10,
            true,
            &records,
            Some(0),
            Some(9),
        )
        .is_empty());
        assert!(empty_placement_notification_calls(
            RECORD_FLAG_SKIP_EMPTY_PLACEMENT_NOTIFICATIONS_20,
            true,
            &records,
            Some(0),
            Some(9),
        )
        .is_empty());
    }

    #[test]
    fn empty_placement_notification_calls_match_original_tile_object_and_tile_feature_lists() {
        let records = [
            TraceListRecord {
                next: Some(2),
                word_08: 0,
                child_head_14: Some(10),
            },
            TraceListRecord {
                next: None,
                word_08: 0,
                child_head_14: Some(99),
            },
            TraceListRecord {
                next: None,
                word_08: 0,
                child_head_14: None,
            },
        ];

        assert_eq!(
            empty_placement_notification_calls(0, false, &records, Some(0), Some(5)),
            vec![
                EmptyPlacementNotificationCall {
                    code: EMPTY_PLACEMENT_NOTIFY_PLACED_CODE,
                    target: EmptyPlacementNotificationTarget::Word0ChildHead {
                        record_index: 0,
                        child_head: Some(10),
                    },
                },
                EmptyPlacementNotificationCall {
                    code: EMPTY_PLACEMENT_NOTIFY_PLACED_CODE,
                    target: EmptyPlacementNotificationTarget::Word0ChildHead {
                        record_index: 2,
                        child_head: None,
                    },
                },
                EmptyPlacementNotificationCall {
                    code: EMPTY_PLACEMENT_NOTIFY_PLACED_CODE,
                    target: EmptyPlacementNotificationTarget::Word4Head { head: 5 },
                },
            ]
        );
    }

    #[test]
    fn empty_placement_notification_calls_match_original_current_record_extra_code() {
        let records = [TraceListRecord {
            next: None,
            word_08: 0,
            child_head_14: Some(10),
        }];

        assert_eq!(
            empty_placement_notification_calls(0, true, &records, Some(0), Some(5)),
            vec![
                EmptyPlacementNotificationCall {
                    code: EMPTY_PLACEMENT_NOTIFY_CURRENT_CODE,
                    target: EmptyPlacementNotificationTarget::Word0ChildHead {
                        record_index: 0,
                        child_head: Some(10),
                    },
                },
                EmptyPlacementNotificationCall {
                    code: EMPTY_PLACEMENT_NOTIFY_PLACED_CODE,
                    target: EmptyPlacementNotificationTarget::Word0ChildHead {
                        record_index: 0,
                        child_head: Some(10),
                    },
                },
                EmptyPlacementNotificationCall {
                    code: EMPTY_PLACEMENT_NOTIFY_CURRENT_CODE,
                    target: EmptyPlacementNotificationTarget::Word4Head { head: 5 },
                },
                EmptyPlacementNotificationCall {
                    code: EMPTY_PLACEMENT_NOTIFY_PLACED_CODE,
                    target: EmptyPlacementNotificationTarget::Word4Head { head: 5 },
                },
            ]
        );
    }

    #[test]
    fn reset_tile_word6_to_random_position_matches_original() {
        let mut tile = TileCell {
            word0: 1,
            word2: 2,
            word4: 3,
            word6: 8,
        };

        reset_tile_word6_to_random_position(&mut tile);

        assert_eq!(
            tile,
            TileCell {
                word0: 1,
                word2: 2,
                word4: 3,
                word6: RANDOM_POSITION_TILE_WORD6,
            }
        );
    }

    #[test]
    fn mark_tile_word6_after_tile_object_service_matches_original_service_and_replace() {
        let mut tile = TileCell {
            word0: 4,
            word6: 3,
            ..TileCell::default()
        };
        let mut word0_table = vec![None; TILE_WORD0_TABLE_LEN];
        word0_table[4] = Some(99);

        assert_eq!(
            mark_tile_word6_after_tile_object_service(
                &mut tile,
                &mut word0_table,
                TracePoint::new(7, 9),
            ),
            Some(TileWord0ServiceCall {
                position: TracePoint::new(7, 9),
                update: Some(TileWord0ServiceUpdate {
                    slot: 4,
                    detached_head: Some(99),
                }),
            })
        );
        assert_eq!(tile.word0, 0);
        assert_eq!(tile.word6, RANDOM_MUTATION_REPLACED_WORD6);
        assert_eq!(word0_table[4], None);
    }

    #[test]
    fn mark_tile_word6_after_tile_object_service_matches_original_no_service_when_tile_object_list_empty(
    ) {
        let mut tile = TileCell {
            word0: 4,
            word6: 0,
            ..TileCell::default()
        };
        let mut word0_table = vec![None; TILE_WORD0_TABLE_LEN];

        assert_eq!(
            mark_tile_word6_after_tile_object_service(
                &mut tile,
                &mut word0_table,
                TracePoint::new(7, 9)
            ),
            None
        );
        assert_eq!(tile.word0, 4);
        assert_eq!(tile.word6, RANDOM_MUTATION_REPLACED_WORD6);
    }

    #[test]
    fn mark_tile_word6_after_tile_object_service_matches_original_preserves_floor_terrain() {
        let mut tile = TileCell {
            word0: 4,
            word6: RANDOM_POSITION_TILE_WORD6,
            ..TileCell::default()
        };
        let mut word0_table = vec![None; TILE_WORD0_TABLE_LEN];
        word0_table[4] = Some(99);

        assert_eq!(
            mark_tile_word6_after_tile_object_service(
                &mut tile,
                &mut word0_table,
                TracePoint::new(7, 9),
            ),
            Some(TileWord0ServiceCall {
                position: TracePoint::new(7, 9),
                update: Some(TileWord0ServiceUpdate {
                    slot: 4,
                    detached_head: Some(99),
                }),
            })
        );
        assert_eq!(tile.word0, 0);
        assert_eq!(tile.word6, RANDOM_POSITION_TILE_WORD6);
        assert_eq!(word0_table[4], None);
    }

    #[test]
    fn detach_positioned_tile_feature_chain_slice_matches_original_null_target_skip() {
        let mut tile = TileCell {
            word4: 5,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table[5] = Some(0);
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            detach_positioned_tile_feature_chain_slice(
                &mut tile,
                &mut aux,
                &mut word4_table,
                &mut records,
                None,
            ),
            PositionedMapTileFeatureChainDetachResult {
                dos_return: 1,
                update: None,
                external_cleanup_target: None,
            }
        );

        assert_eq!(aux, AuxCell::default());
        assert_eq!(tile.word4, 5);
        assert_eq!(word4_table[5], Some(0));
        assert_eq!(records[0], PositionTargetRecord::default());
    }

    #[test]
    fn detach_positioned_tile_feature_chain_slice_matches_original_skip_flag_skip() {
        let mut tile = TileCell {
            word4: 5,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table[5] = Some(0);
        let mut records = [PositionTargetRecord {
            flags_0c: RECORD_FLAG_SKIP_POSITIONED_WORD4_DETACH_0C,
            ..PositionTargetRecord::default()
        }];

        assert_eq!(
            detach_positioned_tile_feature_chain_slice(
                &mut tile,
                &mut aux,
                &mut word4_table,
                &mut records,
                Some(0),
            ),
            PositionedMapTileFeatureChainDetachResult {
                dos_return: 1,
                update: None,
                external_cleanup_target: None,
            }
        );

        assert_eq!(aux, AuxCell::default());
        assert_eq!(tile.word4, 5);
        assert_eq!(word4_table[5], Some(0));
        assert_eq!(
            records[0].flags_0c,
            RECORD_FLAG_SKIP_POSITIONED_WORD4_DETACH_0C
        );
    }

    #[test]
    fn detach_positioned_tile_feature_chain_slice_matches_original_skip_flag_nonzero_x_continues() {
        let mut tile = TileCell {
            word4: 5,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table[5] = Some(0);
        let mut records = [PositionTargetRecord {
            flags_0c: RECORD_FLAG_SKIP_POSITIONED_WORD4_DETACH_0C,
            byte_0d_x: 1,
            ..PositionTargetRecord::default()
        }];

        assert_eq!(
            detach_positioned_tile_feature_chain_slice(
                &mut tile,
                &mut aux,
                &mut word4_table,
                &mut records,
                Some(0),
            ),
            PositionedMapTileFeatureChainDetachResult {
                dos_return: 1,
                update: Some(MapTileFeatureChainDetachResult {
                    slice_tail: 0,
                    previous_before_slice: None,
                    next_after_slice: None,
                    map_tile_feature_table_updated: true,
                    map_tile_feature_chain_cleared: true,
                }),
                external_cleanup_target: Some(0),
            }
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word4, 0);
        assert_eq!(word4_table[5], None);
        assert_eq!(
            records[0].flags_0c,
            RECORD_FLAG_SKIP_POSITIONED_WORD4_DETACH_0C
        );
        assert_eq!(records[0].byte_0d_x, 1);
    }

    #[test]
    fn detach_positioned_tile_feature_chain_slice_matches_original_single_tile_head() {
        let mut tile = TileCell {
            word4: 5,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table[5] = Some(0);
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            detach_positioned_tile_feature_chain_slice(
                &mut tile,
                &mut aux,
                &mut word4_table,
                &mut records,
                Some(0),
            ),
            PositionedMapTileFeatureChainDetachResult {
                dos_return: 1,
                update: Some(MapTileFeatureChainDetachResult {
                    slice_tail: 0,
                    previous_before_slice: None,
                    next_after_slice: None,
                    map_tile_feature_table_updated: true,
                    map_tile_feature_chain_cleared: true,
                }),
                external_cleanup_target: Some(0),
            }
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word4, 0);
        assert_eq!(word4_table[5], None);
        assert_eq!(records[0].next, None);
        assert_eq!(records[0].previous, None);
    }

    #[test]
    fn detach_positioned_tile_feature_chain_slice_matches_original_updates_tile_head_to_after() {
        let mut tile = TileCell {
            word4: 5,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table[5] = Some(0);
        let mut records = [
            PositionTargetRecord {
                next: Some(1),
                flags_0c: RECORD_FLAG_CONTINUES_FEATURE_CHAIN_SLICE,
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord {
                next: Some(2),
                previous: Some(0),
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord {
                previous: Some(1),
                ..PositionTargetRecord::default()
            },
        ];

        assert_eq!(
            detach_positioned_tile_feature_chain_slice(
                &mut tile,
                &mut aux,
                &mut word4_table,
                &mut records,
                Some(0),
            ),
            PositionedMapTileFeatureChainDetachResult {
                dos_return: 1,
                update: Some(MapTileFeatureChainDetachResult {
                    slice_tail: 1,
                    previous_before_slice: None,
                    next_after_slice: Some(2),
                    map_tile_feature_table_updated: true,
                    map_tile_feature_chain_cleared: false,
                }),
                external_cleanup_target: Some(0),
            }
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word4, 5);
        assert_eq!(word4_table[5], Some(2));
        assert_eq!(records[0].previous, None);
        assert_eq!(records[1].next, None);
        assert_eq!(records[2].previous, None);
    }

    #[test]
    fn detach_positioned_tile_feature_chain_slice_matches_original_table_mismatch_keeps_tile_word4()
    {
        let mut tile = TileCell {
            word4: 5,
            ..TileCell::default()
        };
        let mut aux = AuxCell::default();
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table[5] = Some(9);
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            detach_positioned_tile_feature_chain_slice(
                &mut tile,
                &mut aux,
                &mut word4_table,
                &mut records,
                Some(0),
            ),
            PositionedMapTileFeatureChainDetachResult {
                dos_return: 1,
                update: Some(MapTileFeatureChainDetachResult {
                    slice_tail: 0,
                    previous_before_slice: None,
                    next_after_slice: None,
                    map_tile_feature_table_updated: false,
                    map_tile_feature_chain_cleared: false,
                }),
                external_cleanup_target: Some(0),
            }
        );

        assert_eq!(aux.flags & AUX_FLAG_01, AUX_FLAG_01);
        assert_eq!(tile.word4, 5);
        assert_eq!(word4_table[5], Some(9));
        assert_eq!(records[0].next, None);
        assert_eq!(records[0].previous, None);
    }

    #[test]
    fn detach_tile_feature_chain_slice_matches_original_single_tile_head() {
        let mut tile = TileCell {
            word4: 5,
            ..TileCell::default()
        };
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table[5] = Some(0);
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            detach_tile_feature_chain_slice(&mut tile, &mut word4_table, &mut records, 0),
            Some(MapTileFeatureChainDetachResult {
                slice_tail: 0,
                previous_before_slice: None,
                next_after_slice: None,
                map_tile_feature_table_updated: true,
                map_tile_feature_chain_cleared: true,
            })
        );
        assert_eq!(tile.word4, 0);
        assert_eq!(word4_table[5], None);
        assert_eq!(records[0].next, None);
        assert_eq!(records[0].previous, None);
    }

    #[test]
    fn detach_tile_feature_chain_slice_matches_original_flagged_chain_slice_middle() {
        let mut tile = TileCell {
            word4: 5,
            ..TileCell::default()
        };
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table[5] = Some(9);
        let mut records = [
            PositionTargetRecord {
                next: Some(1),
                previous: Some(3),
                flags_0c: RECORD_FLAG_CONTINUES_FEATURE_CHAIN_SLICE,
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord {
                next: Some(2),
                previous: Some(0),
                flags_0c: RECORD_FLAG_CONTINUES_FEATURE_CHAIN_SLICE,
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord {
                next: Some(4),
                previous: Some(1),
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord {
                next: Some(0),
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord {
                previous: Some(2),
                ..PositionTargetRecord::default()
            },
        ];

        assert_eq!(
            detach_tile_feature_chain_slice(&mut tile, &mut word4_table, &mut records, 0),
            Some(MapTileFeatureChainDetachResult {
                slice_tail: 2,
                previous_before_slice: Some(3),
                next_after_slice: Some(4),
                map_tile_feature_table_updated: false,
                map_tile_feature_chain_cleared: false,
            })
        );
        assert_eq!(tile.word4, 5);
        assert_eq!(word4_table[5], Some(9));
        assert_eq!(records[3].next, Some(4));
        assert_eq!(records[4].previous, Some(3));
        assert_eq!(records[0].previous, None);
        assert_eq!(records[0].next, Some(1));
        assert_eq!(records[1].next, Some(2));
        assert_eq!(records[2].next, None);
    }

    #[test]
    fn detach_tile_feature_chain_slice_matches_original_tile_head_updates_to_after() {
        let mut tile = TileCell {
            word4: 5,
            ..TileCell::default()
        };
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table[5] = Some(0);
        let mut records = [
            PositionTargetRecord {
                next: Some(1),
                flags_0c: RECORD_FLAG_CONTINUES_FEATURE_CHAIN_SLICE,
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord {
                next: Some(2),
                previous: Some(0),
                ..PositionTargetRecord::default()
            },
            PositionTargetRecord {
                previous: Some(1),
                ..PositionTargetRecord::default()
            },
        ];

        assert_eq!(
            detach_tile_feature_chain_slice(&mut tile, &mut word4_table, &mut records, 0),
            Some(MapTileFeatureChainDetachResult {
                slice_tail: 1,
                previous_before_slice: None,
                next_after_slice: Some(2),
                map_tile_feature_table_updated: true,
                map_tile_feature_chain_cleared: false,
            })
        );
        assert_eq!(tile.word4, 5);
        assert_eq!(word4_table[5], Some(2));
        assert_eq!(records[0].previous, None);
        assert_eq!(records[1].next, None);
        assert_eq!(records[2].previous, None);
    }

    #[test]
    fn detach_tile_feature_chain_slice_matches_original_table_mismatch_keeps_tile_word4() {
        let mut tile = TileCell {
            word4: 5,
            ..TileCell::default()
        };
        let mut word4_table = vec![None; TILE_WORD4_TABLE_LEN];
        word4_table[5] = Some(9);
        let mut records = [PositionTargetRecord::default()];

        assert_eq!(
            detach_tile_feature_chain_slice(&mut tile, &mut word4_table, &mut records, 0),
            Some(MapTileFeatureChainDetachResult {
                slice_tail: 0,
                previous_before_slice: None,
                next_after_slice: None,
                map_tile_feature_table_updated: false,
                map_tile_feature_chain_cleared: false,
            })
        );
        assert_eq!(tile.word4, 5);
        assert_eq!(word4_table[5], Some(9));
        assert_eq!(records[0].next, None);
        assert_eq!(records[0].previous, None);
    }

    #[test]
    fn map_tile_empty_object_service_request_matches_original_noop_when_tile_empty_tile_list() {
        let word2_table = vec![Some(9); TILE_WORD2_TABLE_LEN];

        assert_eq!(
            map_tile_empty_object_service_request(TileCell::default(), &word2_table),
            None
        );
    }

    #[test]
    fn map_tile_empty_object_service_request_matches_original_call_order() {
        let mut word2_table = vec![None; TILE_WORD2_TABLE_LEN];
        word2_table[4] = Some(99);

        assert_eq!(
            map_tile_empty_object_service_request(
                TileCell {
                    word2: 4,
                    ..TileCell::default()
                },
                &word2_table,
            ),
            Some(TileWord2ServiceRequest {
                slot: 4,
                target: Some(99),
                calls: [
                    TileWord2ServiceCall::LocalRemoval,
                    TileWord2ServiceCall::ExternalPositionCleanup,
                    TileWord2ServiceCall::ExternalVisualCleanup,
                ],
            })
        );
    }

    #[test]
    fn map_tile_empty_object_service_request_matches_original_calls_with_null_table_target() {
        let word2_table = vec![None; TILE_WORD2_TABLE_LEN];

        assert_eq!(
            map_tile_empty_object_service_request(
                TileCell {
                    word2: 4,
                    ..TileCell::default()
                },
                &word2_table,
            ),
            Some(TileWord2ServiceRequest {
                slot: 4,
                target: None,
                calls: [
                    TileWord2ServiceCall::LocalRemoval,
                    TileWord2ServiceCall::ExternalPositionCleanup,
                    TileWord2ServiceCall::ExternalVisualCleanup,
                ],
            })
        );
    }

    #[test]
    fn prepare_tile_for_random_mutation_matches_original_entry_gate() {
        let position = TracePoint::new(7, 9);

        let mut normal = TileCell {
            word6: 2,
            ..TileCell::default()
        };
        assert!(prepare_tile_for_random_mutation(position, &mut normal));
        assert_eq!(normal.word6, 2);

        let mut converted = TileCell {
            word6: TILE_WORD6_BLOCKED_3,
            ..TileCell::default()
        };
        assert!(prepare_tile_for_random_mutation(position, &mut converted));
        assert_eq!(converted.word6, RANDOM_MUTATION_REPLACED_WORD6);

        let mut blocked = TileCell {
            word6: TILE_WORD6_BLOCKED_8,
            ..TileCell::default()
        };
        assert!(!prepare_tile_for_random_mutation(position, &mut blocked));
        assert_eq!(blocked.word6, TILE_WORD6_BLOCKED_8);

        let mut out_of_bounds = TileCell {
            word6: TILE_WORD6_BLOCKED_3,
            ..TileCell::default()
        };
        assert!(!prepare_tile_for_random_mutation(
            TracePoint::new(0, 9),
            &mut out_of_bounds
        ));
        assert_eq!(out_of_bounds.word6, TILE_WORD6_BLOCKED_3);
    }

    #[test]
    fn random_mutation_object_list_matches_original_reject_pair() {
        let records = [
            ObjectKindRecord {
                next: Some(1),
                byte_12: 4,
                byte_13: 8,
            },
            ObjectKindRecord {
                next: None,
                byte_12: 4,
                byte_13: 9,
            },
            ObjectKindRecord {
                next: None,
                byte_12: 5,
                byte_13: 9,
            },
            ObjectKindRecord {
                next: None,
                byte_12: 4,
                byte_13: 9,
            },
        ];

        assert!(!random_mutation_object_list_allowed(&records, Some(0)));
        assert!(random_mutation_object_list_allowed(&records, Some(2)));
        assert!(random_mutation_object_list_allowed(&records, None));
        assert!(random_mutation_object_list_allowed(&records, Some(99)));
        assert!(object_kind_list_contains(&records, Some(3), 4, 9));
    }

    #[test]
    fn random_mutation_spawn_request_matches_original_deep_depth_gate() {
        assert_eq!(random_mutation_spawn_request(41, 15, 14), None);
        assert_eq!(
            random_mutation_spawn_request(41, 16, 14),
            Some(RandomMutationSpawnRequest {
                arg_06_byte_13: 9,
                arg_08_byte_12: 4,
                arg_0a: -1,
                arg_0c_depth: 41,
                arg_0e: -1,
                arg_10_selector: -1,
            })
        );
    }

    #[test]
    fn random_mutation_spawn_request_matches_original_low_depth_roll_split() {
        assert_eq!(
            random_mutation_spawn_request(5, 1, 14),
            Some(RandomMutationSpawnRequest {
                arg_06_byte_13: 9,
                arg_08_byte_12: 4,
                arg_0a: -1,
                arg_0c_depth: 5,
                arg_0e: -1,
                arg_10_selector: 0,
            })
        );
        assert_eq!(
            random_mutation_spawn_request(5, 1, 15),
            Some(RandomMutationSpawnRequest {
                arg_06_byte_13: 9,
                arg_08_byte_12: 4,
                arg_0a: -1,
                arg_0c_depth: 5,
                arg_0e: -1,
                arg_10_selector: 2,
            })
        );
    }

    #[test]
    fn random_mutation_spawn_request_matches_original_default_selector() {
        assert_eq!(
            random_mutation_spawn_request(6, 1, 1),
            Some(RandomMutationSpawnRequest {
                arg_06_byte_13: 9,
                arg_08_byte_12: 4,
                arg_0a: -1,
                arg_0c_depth: 6,
                arg_0e: -1,
                arg_10_selector: -1,
            })
        );
    }

    #[test]
    fn random_mutation_spawn_request_maps_to_adventure_object_spawn_args() {
        assert_eq!(
            random_mutation_spawn_request(5, 1, 15)
                .expect("mutation should request an adventure object spawn")
                .adventure_object_spawn_request(),
            AdventureObjectSpawnRequest {
                family_selector_arg_06: 9,
                category_index_arg_08: 4,
                variant_index_arg_0a: -1,
                depth_arg_0c: 5,
                effect_word_arg_0e: -1,
                child_group_arg_10: 2,
            }
        );
    }

    #[test]
    fn random_mutation_adventure_object_spawn_request_matches_original_call_profile() {
        assert_eq!(
            random_mutation_adventure_object_spawn_request(41, 15, 14),
            None
        );
        assert_eq!(
            random_mutation_adventure_object_spawn_request(41, 16, 14),
            Some(AdventureObjectSpawnRequest {
                family_selector_arg_06: 9,
                category_index_arg_08: 4,
                variant_index_arg_0a: -1,
                depth_arg_0c: 41,
                effect_word_arg_0e: -1,
                child_group_arg_10: -1,
            })
        );
    }

    #[test]
    fn place_random_mutation_adventure_object_matches_original_spawn_then_positioning() {
        let variants = [SpawnVariantRecord {
            minimum_depth_byte_12: 1,
            byte_14: 7,
            ..SpawnVariantRecord::default()
        }];
        let category = SpawnCategoryRecord {
            sentinel_byte_00: 1,
            variants_05: &variants,
            variant_limit_word_09: 1,
        };
        let categories = [category; 5];
        let mut tile = TileCell {
            word6: TILE_WORD6_BLOCKED_3,
            ..TileCell::default()
        };
        let mut spawned_records = Vec::new();
        let mut spawned_head = None;
        let mut spawn_children = Vec::new();
        let expected_limits = [1, 5];
        let rolls = [1, 4];
        let mut roll_index = 0;

        let outcome = place_random_mutation_adventure_object(
            TracePoint::new(7, 9),
            &mut tile,
            &[],
            None,
            &mut spawned_records,
            &mut spawned_head,
            &mut spawn_children,
            &categories,
            empty_adventure_object_spawn_tables(),
            5,
            1,
            15,
            |limit| {
                assert_eq!(limit, expected_limits[roll_index]);
                let roll = rolls[roll_index];
                roll_index += 1;
                roll
            },
            |_| None,
        )
        .expect("random mutation should spawn and place an adventure object");

        assert_eq!(roll_index, rolls.len());
        assert_eq!(tile.word6, RANDOM_MUTATION_REPLACED_WORD6);
        assert_eq!(spawned_head, Some(0));
        assert!(spawn_children.is_empty());
        assert_eq!(outcome.spawn.selection.category_index, 4);
        assert_eq!(outcome.spawn.selection.variant_index, 0);
        assert_eq!(outcome.spawn.effects.record_index, 0);
        assert_eq!(
            outcome.placement,
            PlacementSideEffect {
                helper: PlacementHelper::AssignRecordToTileObjectChain,
                position: TracePoint::new(7, 9),
            }
        );
        assert_eq!(spawned_records[0].depth_word_08, 5);
        assert_eq!(spawned_records[0].byte_0a, 0x0e);
        assert_eq!(spawned_records[0].byte_0b, 7);
        assert_eq!(spawned_records[0].category_index_byte_12, 4);
        assert_eq!(spawned_records[0].family_selector_byte_13, 9);
        assert_eq!(spawned_records[0].map_x_byte_0d, 7);
        assert_eq!(spawned_records[0].map_y_byte_0e, 9);
    }

    #[test]
    fn place_random_mutation_adventure_object_matches_original_object_list_reject() {
        let mut tile = TileCell {
            word6: TILE_WORD6_BLOCKED_3,
            ..TileCell::default()
        };
        let object_records = [ObjectKindRecord {
            next: None,
            byte_12: RANDOM_MUTATION_SPAWN_BYTE_12 as u8,
            byte_13: RANDOM_MUTATION_SPAWN_BYTE_13 as u8,
        }];
        let mut spawned_records = Vec::new();
        let mut spawned_head = None;
        let mut spawn_children = Vec::new();

        assert_eq!(
            place_random_mutation_adventure_object(
                TracePoint::new(7, 9),
                &mut tile,
                &object_records,
                Some(0),
                &mut spawned_records,
                &mut spawned_head,
                &mut spawn_children,
                &[],
                empty_adventure_object_spawn_tables(),
                5,
                1,
                15,
                |_| panic!("object-list rejection should not roll"),
                |_| panic!("object-list rejection should not allocate descriptors"),
            ),
            None
        );

        assert_eq!(tile.word6, RANDOM_MUTATION_REPLACED_WORD6);
        assert!(spawned_records.is_empty());
        assert_eq!(spawned_head, None);
        assert!(spawn_children.is_empty());
    }

    #[test]
    fn place_random_mutation_adventure_object_matches_original_spawn_abort() {
        let variants = [SpawnVariantRecord {
            minimum_depth_byte_12: 10,
            ..SpawnVariantRecord::default()
        }];
        let category = SpawnCategoryRecord {
            sentinel_byte_00: 1,
            variants_05: &variants,
            variant_limit_word_09: 1,
        };
        let categories = [category; 5];
        let mut tile = TileCell {
            word6: RANDOM_POSITION_TILE_WORD6,
            ..TileCell::default()
        };
        let mut spawned_records = Vec::new();
        let mut spawned_head = None;
        let mut spawn_children = Vec::new();

        assert_eq!(
            place_random_mutation_adventure_object(
                TracePoint::new(7, 9),
                &mut tile,
                &[],
                None,
                &mut spawned_records,
                &mut spawned_head,
                &mut spawn_children,
                &categories,
                empty_adventure_object_spawn_tables(),
                5,
                1,
                15,
                |_| panic!("no eligible spawn variant should not roll"),
                |_| panic!("aborted spawn should not allocate descriptors"),
            ),
            None
        );

        assert_eq!(tile.word6, RANDOM_POSITION_TILE_WORD6);
        assert!(spawned_records.is_empty());
        assert_eq!(spawned_head, None);
        assert!(spawn_children.is_empty());
    }
}
