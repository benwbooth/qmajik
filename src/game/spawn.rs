use crate::game::rng::roll_sum_with;

pub const SPAWN_DEPTH_MIN: i16 = 1;
pub const SPAWN_DEPTH_MAX: i16 = 0x1e;
pub const SPAWN_AUTO_INDEX: i16 = -1;
pub const SPAWN_RECORD_LINK_CHANGED_FLAG: u16 = 0x0001;
pub const SPAWN_VARIANT_FLAG_PRIMARY_EFFECT: u16 = 0x0200;
pub const SPAWN_VARIANT_FLAG_SUPPRESSES_DEFAULT_RECORD_FLAG: u16 = 0x0400;
pub const SPAWN_VARIANT_FLAG_BYTE_EFFECT: u16 = 0x0800;
pub const SPAWN_VARIANT_WORD_1D_FLAG_PAIRED_RANDOM_EFFECT: u16 = 0x0400;
pub const SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT: u16 = 0x0200;
pub const SPAWN_RECORD_FLAG_PAIRED_RANDOM_EFFECT: u16 = 0x0100;
pub const SPAWN_EFFECT_CODE_PRIMARY: u16 = 0x040a;
pub const SPAWN_EFFECT_CODE_WORD_LIST: u16 = 0x0004;
pub const SPAWN_EFFECT_CODE_BYTE_FLAG: u16 = 0x000a;
pub const SPAWN_EFFECT_CODE_PRIMARY_RANDOM: u16 = 0x009b;
pub const SPAWN_EFFECT_CODE_PAIR_RANDOM_A: u16 = 0x0099;
pub const SPAWN_EFFECT_CODE_PAIR_RANDOM_B: u16 = 0x009a;
pub const SPAWN_EFFECT_CODE_RANDOM_SIGN_MARKER: u16 = 0x0080;
pub const SPAWN_EFFECT_LINK_PRIMARY_RANDOM: u16 = 0x040a;
pub const SPAWN_EFFECT_LINK_PAIR_RANDOM_A: u16 = 0x0408;
pub const SPAWN_EFFECT_LINK_PAIR_RANDOM_B: u16 = 0x0409;
pub const SPAWN_EFFECT_GATE_ROLL_LIMIT: u16 = 0x14;
pub const SPAWN_EFFECT_GATE_ACCEPT_MAX_EXCLUSIVE: u16 = 0x0e;
pub const SPAWN_EFFECT_FINALIZE_MAX_EXCLUSIVE: u16 = 0x0b;
pub const SPAWN_EFFECT_DEPTH_ROLL_THRESHOLD: i16 = 0x03;
pub const SPAWN_SELECTOR_SKIP_MIN: i16 = 0x04;
pub const SPAWN_SELECTOR_SKIP_MAX: i16 = 0x06;
pub const SPAWN_DESCRIPTOR_HIGH_BIT: u16 = 0x8000;
pub const SPAWN_DESCRIPTOR_INDEX_MASK: u16 = 0x7fff;
pub const SPAWN_DESCRIPTOR_APPEND_CONTINUES_FLAG: u16 = 0x0001;
pub const ENCOUNTER_GROUP_LEADER_EFFECT_KIND: u16 = 0x8092;
pub const ENCOUNTER_GROUP_LEADER_EFFECT_CODE: u16 = 0x03f3;
pub const ENCOUNTER_ACTOR_AWAKE_CONTROL_MODE: u16 = 0x0001;
pub const ENCOUNTER_ACTOR_DORMANT_CONTROL_MODE: u16 = 0x0002;
pub const ENCOUNTER_GROUP_LEADER_CONTROL_MODE: u16 = ENCOUNTER_ACTOR_AWAKE_CONTROL_MODE;
pub const ENCOUNTER_ACTOR_GENERATION_DEPTH_MULTIPLIER: i16 = 2;
pub const ENCOUNTER_ACTOR_GENERATION_ATTEMPT_BONUS: i16 = 8;
pub const ENCOUNTER_ACTOR_GENERATION_ATTEMPT_LIMIT: i16 = 0x1e;
pub const ENCOUNTER_ACTOR_GENERATION_RESTRICTED_ATTEMPT_LIMIT: i16 = 0x14;
pub const ENCOUNTER_ACTOR_KIND_ROLL_LIMIT: u16 = 0x16;
pub const ENCOUNTER_INITIAL_ACTOR_KIND_EXCLUDED_A: i16 = 0x01;
pub const ENCOUNTER_INITIAL_ACTOR_KIND_EXCLUDED_B: i16 = 0x11;
pub const ENCOUNTER_ACTOR_POWER_DEPTH_MIN: i16 = 1;
pub const ENCOUNTER_ACTOR_POWER_DEPTH_MAX: i16 = 0x1e;
pub const ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX: i16 = -1;
pub const ENCOUNTER_ACTOR_CONTROL_ROLL_LIMIT: u16 = 0x14;
pub const ENCOUNTER_INITIAL_ACTOR_AWAKE_ROLL_MAX_EXCLUSIVE: u16 = 0x0b;
pub const ENCOUNTER_GROUP_FOLLOWER_AWAKE_ROLL_MAX_EXCLUSIVE: u16 = 0x07;
pub const ENCOUNTER_GROUP_DEPTH_THRESHOLD: i16 = 0x1e;
pub const ENCOUNTER_GROUP_FOLLOWER_LIMIT: i16 = 0x0a;
pub const ENCOUNTER_GROUP_FOLLOWER_POWER_ROLL_LIMIT: u16 = 0x0a;
pub const ENCOUNTER_GROUP_FOLLOWER_POWER_REDUCTION_MAX_EXCLUSIVE: u16 = 0x05;
pub const ENCOUNTER_GROUP_FOLLOWER_POWER_REDUCTION_DIVISOR: i16 = 0x04;
pub const ENCOUNTER_GROUP_COMPLETION_POWER_DIVISOR: i16 = 0x03;
pub const ENCOUNTER_ACTOR_TURN_DELAY_ROLL_LIMIT: u16 = 0x0a;
pub const ENCOUNTER_ACTOR_TURN_DELAY_BONUS: u16 = 0x0001;
pub const ENCOUNTER_ACTOR_CLONE_COUNT_MASK: u16 = 0x0c00;
pub const ENCOUNTER_ACTOR_CLONE_COUNT_SHIFT: u16 = 10;
pub const ENCOUNTER_ACTOR_ALLOCATION_CLEARS_TEMPLATE_FLAG: u8 = 0x04;
pub const ENCOUNTER_ACTOR_ALIGNMENT_SELECTOR_MASK: u16 = 0xf000;
pub const ENCOUNTER_ACTOR_ALIGNMENT_SELECTOR_SHIFT: u16 = 12;
pub const ENCOUNTER_ACTOR_RANDOM_ALIGNMENT_SELECTOR: u8 = 9;
pub const ENCOUNTER_ACTOR_RANDOM_GOOD_OR_EVIL_ALIGNMENT_SELECTOR: u8 = 10;
pub const ENCOUNTER_ACTOR_RANDOM_ALIGNMENT_ROLL_LIMIT: u16 = 9;
pub const ENCOUNTER_ACTOR_UNUSED_ALIGNMENT_COLUMN_ROLL_LIMIT: u16 = 3;
pub const ENCOUNTER_ACTOR_GOOD_OR_EVIL_ALIGNMENT_ROLL_LIMIT: u16 = 10;
pub const ENCOUNTER_ACTOR_GOOD_OR_EVIL_GOOD_ROLL_MAX_EXCLUSIVE: u16 = 6;
pub const ENCOUNTER_ACTOR_LAWFUL_GOOD_ALIGNMENT_INDEX: u8 = 0;
pub const ENCOUNTER_ACTOR_LAWFUL_EVIL_ALIGNMENT_INDEX: u8 = 6;
pub const ENCOUNTER_ACTOR_BYPASS_PASSABILITY_FLAG: u8 = 0x08;
pub const ENCOUNTER_ACTOR_RESTRICTED_DESTINATION_FLAG: u8 = 0x20;
pub const ENCOUNTER_ACTOR_SUBTYPE_MARKER_KIND: u16 = 0x001c;
pub const ENCOUNTER_ACTOR_SCALED_PROFILE_FLAG: u16 = 0x0001;
pub const ENCOUNTER_ACTOR_SCALED_POWER_ROLL_LIMIT: u16 = 4;
pub const ENCOUNTER_ACTOR_FIXED_POWER_ROLL_LIMIT: u16 = 5;
pub const ENCOUNTER_ACTOR_POWER_HIT_DICE_DIVISOR: u8 = 10;
pub const ENCOUNTER_ACTOR_MAGIC_ENERGY_BASE: u16 = 4;
pub const ENCOUNTER_ACTOR_MAGIC_ENERGY_ROLL_LIMIT: u16 = 4;
pub const ENCOUNTER_ACTOR_POWER_EFFECT_SCORE_DIVISOR: u8 = 5;
pub const ENCOUNTER_ACTOR_HAZARD_SCALE_POWER_DIVISOR: u8 = 10;
pub const ENCOUNTER_ACTOR_HAZARD_SCALE_BONUS_DIVISOR: u16 = 4;
pub const ENCOUNTER_ACTOR_KIND_ZERO_EXPERIENCE_POWER_BONUS: u32 = 0xfa;
pub const ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_GATE_TEN: u8 = 10;
pub const ENCOUNTER_ACTOR_KIND_ZERO_RESTRICTED_DESTINATION_ACCESS_GATE: u8 = 16;
pub const ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_GATE_TWENTY: u8 = 20;
pub const ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_GATE_TWENTY_FIVE: u8 = 25;
pub const ENCOUNTER_ACTOR_CAN_ENTER_RESTRICTED_DESTINATION_FLAG: u8 = 0x40;
pub const ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_MARKER_ABOVE_TEN_KIND: u16 = 0x0050;
pub const ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_MARKER_ABOVE_TWENTY_KIND: u16 = 0x0041;
pub const ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_MARKER_ABOVE_TWENTY_FIVE_KIND: u16 = 0x0009;
pub const ENCOUNTER_ACTOR_DEFINITION_EFFECT_BANK_WIDTH: usize = 16;
pub const ENCOUNTER_ACTOR_DEFINITION_RELATED_EFFECT_SLOTS_FLAG: u16 = 0x0004;
pub const ENCOUNTER_ACTOR_DEFINITION_CAN_ENTER_RESTRICTED_SLOT: usize = 3;
pub const ENCOUNTER_ACTOR_DEFINITION_RESTRICTED_DESTINATION_SLOT: usize = 4;
pub const ENCOUNTER_ACTOR_DEFINITION_BYPASS_PASSABILITY_SLOT: usize = 12;
pub const ENCOUNTER_ACTOR_DEFINITION_HIGH_BANK_START_SLOT: usize = 11;
pub const ENCOUNTER_ACTOR_DEFINITION_HIGH_BANK_SKIPPED_SLOT: usize = 12;
pub const ENCOUNTER_ACTOR_DEFINITION_FINAL_BANK_WIDTH: usize = 6;
pub const ENCOUNTER_ACTOR_MOVEMENT_DELAY_POWER_DIVISOR: u8 = 10;
pub const ENCOUNTER_ACTOR_MOVEMENT_DELAY_MIN: u8 = 1;
pub const ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_DEPTH_A: i16 = 0x14;
pub const ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_DEPTH_B: i16 = 0x32;
pub const ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_DEPTH_C: i16 = 0x46;
pub const ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_A_LIMIT: u16 = 3;
pub const ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_A_BONUS: u8 = 3;
pub const ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_B_LIMIT: u16 = 2;
pub const ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_B_BONUS: u8 = 2;
pub const ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_C_LIMIT: u16 = 2;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnCategoryRecord<'a> {
    pub sentinel_byte_00: u8,
    pub variants_05: &'a [SpawnVariantRecord],
    pub variant_limit_word_09: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct SpawnVariantRecord {
    pub word_04_count: i16,
    pub word_06_limit: u16,
    pub word_08_base: u16,
    pub minimum_depth_byte_12: u8,
    pub byte_13: u8,
    pub byte_14: u8,
    pub word_1d_flags: u16,
    pub word_1f_flags: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct EncounterActorVariantRecord {
    pub minimum_depth_byte_15: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct EncounterActorSubtypeRecord {
    pub minimum_depth_byte_04: u8,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct EncounterActorKindRollOutcome {
    pub actor_kind: i16,
    pub rejected_reserved_actor_kinds: Vec<i16>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorSpawnRequest {
    pub actor_kind: i16,
    pub variant_index: i16,
    pub subtype_index: i16,
    pub power_depth: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncounterActorAllocationResolutionError {
    NoEligibleVariant,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorAllocationResolution {
    pub request: EncounterActorSpawnRequest,
    pub defaulted_power_depth_from_current_dungeon_depth: bool,
    pub capped_power_depth: bool,
    pub rolled_actor_kind: Option<i16>,
    pub eligible_variant_count: Option<usize>,
    pub rolled_variant_index: Option<i16>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct EncounterActorAllocationChainNode {
    pub next: Option<usize>,
    pub previous: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorAllocationChainInsertion {
    pub chain_head: usize,
    pub inserted_actor: usize,
    pub old_head_next: Option<usize>,
    pub inserted_actor_became_head: bool,
    pub updated_old_head_next_previous: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorDefinitionIdentityTemplate {
    /// Original actor definition byte `+21`.
    pub template_flags: u8,
    /// Original actor definition byte `+12`.
    pub display_glyph: u8,
    /// Original actor definition word `+30`; high nibble drives alignment.
    pub alignment_selector: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncounterActorAlignmentSelectionSource {
    DefinitionSelector,
    RandomAnyAlignment,
    RandomGoodOrEvilBand,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorAlignmentSelection {
    pub source: EncounterActorAlignmentSelectionSource,
    pub definition_selector: u8,
    pub random_alignment_roll_1_to_9: Option<u16>,
    pub unused_alignment_column_roll_1_to_3: Option<u16>,
    pub unused_alignment_column_index: Option<u8>,
    pub good_or_evil_roll_1_to_10: Option<u16>,
    pub alignment_index: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorIdentityInitialization {
    pub actor_state_flags: u8,
    pub status_marker_head: Option<usize>,
    pub active_target_record: Option<usize>,
    pub actor_kind: u8,
    pub variant_index: u8,
    pub display_glyph: u8,
    pub alignment: EncounterActorAlignmentSelection,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorSubtypeMarkerPlan {
    pub eligible_subtype_count: Option<usize>,
    pub subtype_roll_1_to_count: Option<u16>,
    pub selected_subtype_index: i16,
    pub marker_effect: SpawnEffectSpec,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncounterActorPowerProfile {
    ScaledWithDungeonPower,
    FixedTemplatePower,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorPowerLevelPlan {
    pub profile: EncounterActorPowerProfile,
    pub random_power_roll: Option<u16>,
    pub raw_power_level: u8,
    pub power_level: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorHitPointTemplate {
    /// Original actor definition word `+0c`.
    pub base_hit_points: u16,
    /// Original actor definition word `+08`.
    pub hit_dice_count: u16,
    /// Original actor definition word `+0a`.
    pub hit_die_limit: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorHitPointRollPlan {
    pub scaled_profile: bool,
    pub power_hit_dice_bonus: u16,
    pub hit_dice_count: u16,
    pub max_hit_points: u16,
    pub current_hit_points: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorMagicEnergyRollPlan {
    /// The allocator's resolved power-depth argument, not actor byte `+28`.
    pub resolved_power_depth: i16,
    pub max_magic_energy: u8,
    pub current_magic_energy: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorHazardScaleTemplate {
    /// Original actor definition byte `+13`; body byte `+29`.
    ///
    /// The allocator scales it with the same power-tier formula as the hazard
    /// severity byte. A later gameplay reader has not been recovered yet.
    pub encounter_pressure_base: u8,
    /// Original actor definition byte `+14`; body byte `+2a`.
    ///
    /// Later effect and trap helpers use this byte in damage/severity formulas
    /// and threshold bands.
    pub hazard_effect_severity_base: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorHazardScales {
    pub scaled_profile: bool,
    pub power_tier: u8,
    pub encounter_pressure_bonus: u8,
    pub hazard_effect_severity_bonus: u8,
    pub encounter_pressure_scale: u8,
    pub hazard_effect_severity_scale: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncounterActorExperienceAwardSource {
    TemplateAward,
    KindZeroPowerScaledAward,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorExperienceAwardPlan {
    pub source: EncounterActorExperienceAwardSource,
    pub power_bonus: u32,
    pub experience_award: u32,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncounterActorPowerThresholdStatusMarker {
    AboveTen,
    AboveTwenty,
    AboveTwentyFive,
}

impl EncounterActorPowerThresholdStatusMarker {
    pub const fn effect_kind(self) -> u16 {
        match self {
            Self::AboveTen => ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_MARKER_ABOVE_TEN_KIND,
            Self::AboveTwenty => ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_MARKER_ABOVE_TWENTY_KIND,
            Self::AboveTwentyFive => {
                ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_MARKER_ABOVE_TWENTY_FIVE_KIND
            }
        }
    }

    pub const fn marker_effect(self, power_level: u8) -> SpawnEffectSpec {
        SpawnEffectSpec {
            word_08: self.effect_kind(),
            word_0a: 0,
            word_0e: 0,
            word_10: 0,
            word_12: power_level as u16,
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct EncounterActorPowerThresholdStatusPlan {
    /// Status marker prep calls in the original execution order.
    pub markers_to_prepend: Vec<EncounterActorPowerThresholdStatusMarker>,
    pub sets_restricted_destination_access_flag: bool,
    pub actor_state_flags_after: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorBodyEffectScoreTemplate {
    /// Original actor definition byte `+17`.
    pub physical_capacity_base: u8,
    /// Original actor definition byte `+19`.
    pub combat_power_base: u8,
    /// Original actor definition byte `+1b`.
    pub hit_point_recovery_rate: u8,
    /// Original actor definition byte `+18`.
    pub magic_energy_recovery_rate: u8,
    /// Original actor definition byte `+1a`.
    pub unrecovered_fifth_ability_score_base: u8,
    /// Original actor definition byte `+1c`.
    pub unrecovered_sixth_ability_score_base: u8,
    /// Original actor definition byte `+1d`.
    pub attack_accuracy_base: u8,
    /// Original actor definition byte `+1e`.
    pub damage_base: u8,
    /// Original actor definition byte `+20`.
    pub line_of_sight_base: u8,
    /// Original actor definition byte `+1f`.
    pub damage_absorption_base: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorBodyEffectScores {
    pub scaled_profile: bool,
    pub power_score_bonus: u8,
    pub physical_capacity_base: u8,
    pub combat_power_base: u8,
    pub hit_point_recovery_rate: u8,
    pub magic_energy_recovery_rate: u8,
    pub unrecovered_fifth_ability_score_base: u8,
    pub unrecovered_sixth_ability_score_base: u8,
    pub attack_accuracy_base: u8,
    pub damage_base: u8,
    pub line_of_sight_base: u8,
    pub damage_absorption_base: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorCurrentAbilityScores {
    pub physical_capacity: u8,
    pub combat_power: u8,
    pub hit_point_recovery_rate: u8,
    pub magic_energy_recovery_rate: u8,
    pub unrecovered_fifth_ability_score: u8,
    pub unrecovered_sixth_ability_score: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct EncounterActorDefinitionTraitFlags {
    /// Original actor definition word `+22`.
    pub status_effect_bank_a: u16,
    /// Original actor definition word `+24`.
    pub status_effect_bank_b: u16,
    /// Original actor definition word `+26`; also carries two actor state flags.
    pub status_effect_bank_c: u16,
    /// Original actor definition word `+28`; also carries one actor state flag.
    pub status_effect_bank_d: u16,
    /// Original actor definition word `+2a`.
    pub status_effect_bank_e: u16,
    /// Original actor definition word `+2c`.
    pub status_effect_bank_f: u16,
    /// Original actor definition word `+2e`; also controls related effect slots.
    pub status_effect_bank_g: u16,
    /// Original actor definition word `+30`; high nibble also drives alignment.
    pub status_effect_bank_h: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncounterActorDefinitionStatusEffectBank {
    BankA,
    BankB,
    BankC,
    BankD,
    BankE,
    BankF,
    BankG,
    BankH,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncounterActorStateFlag {
    BypassPassability,
    RestrictedDestination,
    CanEnterRestrictedDestination,
}

impl EncounterActorStateFlag {
    pub const fn mask(self) -> u8 {
        match self {
            Self::BypassPassability => ENCOUNTER_ACTOR_BYPASS_PASSABILITY_FLAG,
            Self::RestrictedDestination => ENCOUNTER_ACTOR_RESTRICTED_DESTINATION_FLAG,
            Self::CanEnterRestrictedDestination => {
                ENCOUNTER_ACTOR_CAN_ENTER_RESTRICTED_DESTINATION_FLAG
            }
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorDefinitionStatusEffectAttachment {
    pub bank: EncounterActorDefinitionStatusEffectBank,
    pub slot_index: usize,
    pub magnitude_word_12: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncounterActorDefinitionTraitSetupAction {
    InitializeRelatedEffectSlots { resolved_power_depth: i16 },
    AttachStatusEffect(EncounterActorDefinitionStatusEffectAttachment),
    SetActorStateFlag(EncounterActorStateFlag),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct EncounterActorDefinitionTraitSetupPlan {
    pub actions: Vec<EncounterActorDefinitionTraitSetupAction>,
    pub actor_state_flags_after: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncounterActorMovementDelaySource {
    FixedTemplate,
    ScaledTemplateMinusPower,
    KindZeroTemplate,
    KindZeroDepthRollA,
    KindZeroDepthRollB,
    KindZeroDepthRollC,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorMovementDelayPlan {
    pub source: EncounterActorMovementDelaySource,
    pub power_reduction: u8,
    pub random_roll: Option<u16>,
    pub movement_turn_delay_base: u8,
    pub current_movement_turn_delay_base: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EncounterActorControlDisposition {
    Awake,
    Dormant,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorControlPlan {
    pub roll_1_to_20: u16,
    pub disposition: EncounterActorControlDisposition,
    pub control_mode: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterSpawnedActorSnapshot {
    pub record_index: usize,
    pub power_level_byte_28: u8,
    pub map_x_byte_2b: u8,
    pub map_y_byte_2c: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterGroupFollowerPowerPlan {
    pub roll_1_to_10: u16,
    pub power_level: i16,
    pub reduced_from_leader_power: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterGroupCompletionCall {
    pub leader_power_level_byte_28: u8,
    pub leader_power_bucket: i16,
    pub leader_map_x_byte_2b: u8,
    pub leader_map_y_byte_2c: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct EncounterActorMapPosition {
    pub x: i16,
    pub y: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorPlacementCall {
    pub actor_record_index: usize,
    pub position: EncounterActorMapPosition,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct EncounterActorListRecord {
    pub next: Option<usize>,
    pub previous: Option<usize>,
    pub scheduled_turn_word_24: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterActorListSpliceOutcome {
    pub actor_head: usize,
    pub chain_tail: usize,
    pub old_encounter_head: Option<usize>,
    pub updated_old_head_previous: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct SpawnChildDefinition {
    pub minimum_depth_word_06: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct SpawnDescriptorRecord {
    pub word_00: u16,
    pub word_02: u16,
    pub word_04: u16,
    pub word_06: u16,
    pub word_08_next: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct SpawnEffectTableRecord {
    pub word_00: u16,
    pub word_08_count: i16,
    pub word_0a_limit: u16,
    pub word_0c_base: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnTableRequest {
    pub category_index_arg_08: i16,
    pub variant_index_arg_0a: i16,
    pub depth_arg_0c: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnTableSelection {
    pub effective_depth: i16,
    pub category_index: usize,
    pub variant_index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct SpawnedRecord {
    pub next: Option<usize>,
    pub previous: Option<usize>,
    pub depth_word_08: i16,
    pub byte_0a: u8,
    pub byte_0b: u8,
    pub byte_0c: u8,
    pub map_x_byte_0d: u8,
    pub map_y_byte_0e: u8,
    pub variant_index_byte_0f: u8,
    pub flags_10: u16,
    pub category_index_byte_12: u8,
    pub family_selector_byte_13: u8,
    pub child_head: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SpawnedRecordCleanupStep {
    CleanupOwnedChildChain { child_head: Option<usize> },
    CleanupSpawnedRecord { record_index: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnedRecordRemovalCleanup {
    pub previous_neighbor_updated: Option<usize>,
    pub next_neighbor_updated: Option<usize>,
    pub cleanup_steps: [SpawnedRecordCleanupStep; 2],
    pub dos_return: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnEffectSpec {
    pub word_08: u16,
    pub word_0a: u16,
    pub word_0e: u16,
    pub word_10: u16,
    pub word_12: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnControlResetPlan {
    pub control_mode: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterGroupLeaderPlan {
    pub leader: EncounterSpawnedActorSnapshot,
    pub remaining_followers: i16,
    pub leader_effect_power_level_byte_28: u8,
    pub control_reset: SpawnControlResetPlan,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EncounterGroupLeaderEffectOutcome {
    pub child_index: usize,
    pub child_effect: SpawnEffectSpec,
    pub control_reset: SpawnControlResetPlan,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnWordListEffect {
    pub byte_0a_add: u8,
    pub effect: SpawnEffectSpec,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnRandomEffectPlan {
    pub record_flag: u16,
    pub effects: [Option<SpawnEffectSpec>; 2],
    pub jump_to_finalization: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct InitialSpawnEffectsResult {
    pub effect_word_index: usize,
    pub allocated_children: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RandomSpawnEffectsResult {
    pub allocated_children: usize,
    pub jump_to_finalization: bool,
    pub skipped_by_selector: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AdventureObjectSpawnTables<'a> {
    pub effect_words: &'a [u16],
    pub effect_table: &'a [SpawnEffectTableRecord],
    pub child_group_words: &'a [u16],
    pub child_definitions: &'a [SpawnChildDefinition],
    pub descriptors: &'a [SpawnDescriptorRecord],
}

impl<'a> AdventureObjectSpawnTables<'a> {
    pub fn shared_tables(self) -> AdventureObjectSharedSpawnTables<'a> {
        AdventureObjectSharedSpawnTables {
            effect_table: self.effect_table,
            child_definitions: self.child_definitions,
            descriptors: self.descriptors,
        }
    }

    pub fn variant_word_lists(self) -> AdventureObjectVariantWordLists<'a> {
        AdventureObjectVariantWordLists {
            effect_words: self.effect_words,
            child_group_words: self.child_group_words,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AdventureObjectSharedSpawnTables<'a> {
    pub effect_table: &'a [SpawnEffectTableRecord],
    pub child_definitions: &'a [SpawnChildDefinition],
    pub descriptors: &'a [SpawnDescriptorRecord],
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AdventureObjectVariantWordLists<'a> {
    pub effect_words: &'a [u16],
    pub child_group_words: &'a [u16],
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AdventureObjectSpawnArgs {
    pub family_selector_arg_06: i16,
    pub effect_word_arg_0e: i16,
    pub child_group_arg_10: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AdventureObjectSpawnRequest {
    pub family_selector_arg_06: i16,
    pub category_index_arg_08: i16,
    pub variant_index_arg_0a: i16,
    pub depth_arg_0c: i16,
    pub effect_word_arg_0e: i16,
    pub child_group_arg_10: i16,
}

/// Recovered service-table flags at descriptor word `+0x2e` for `0f48:2962`
/// (`0x11de2`): bit `0x2` selects the primary equipment branch, `0x8`/`0x10`
/// gate the follow-on `0d01:1f9f` attach helpers.
pub const ACTOR_SERVICE_EQUIPMENT_PRIMARY_FLAG: u16 = 0x0002;
pub const ACTOR_SERVICE_EQUIPMENT_ATTACH_FLAG_8: u16 = 0x0008;
pub const ACTOR_SERVICE_EQUIPMENT_ATTACH_FLAG_10: u16 = 0x0010;

/// Primary equipment-spawn gate of `0x11de2`: continue when service word
/// `+0x2e & 0x2` is set and `one_to(0x14) < 0xb`.
pub fn actor_service_equipment_primary_gate(service_flags_2e: u16, roll_1_to_14: u16) -> bool {
    service_flags_2e & ACTOR_SERVICE_EQUIPMENT_PRIMARY_FLAG != 0 && roll_1_to_14 < 0xb
}

/// Depth-scaled chance used by both equipment branches in `0x11de2`:
/// `one_to(100) < (depth / 5) + 1` (toward-zero idiv).
pub fn actor_service_equipment_depth_chance(depth: i16, roll_1_to_100: u16) -> bool {
    let threshold = (depth / 5).wrapping_add(1);
    (roll_1_to_100 as i16) < threshold
}

/// Planned adventure-object spawn for the primary (`+0x2e & 0x2`) branch of
/// `0x11de2`. Family is always `8`; category is `2` when the depth chance hits,
/// otherwise `5`. Auto variant/effect/child-group (`-1`).
pub fn plan_actor_service_primary_equipment_spawn(
    depth: i16,
    roll_1_to_100: u16,
) -> AdventureObjectSpawnRequest {
    let category = if actor_service_equipment_depth_chance(depth, roll_1_to_100) {
        2
    } else {
        5
    };
    AdventureObjectSpawnRequest {
        family_selector_arg_06: 8,
        category_index_arg_08: category,
        variant_index_arg_0a: -1,
        depth_arg_0c: depth,
        effect_word_arg_0e: -1,
        child_group_arg_10: -1,
    }
}

/// Alternate equipment branch of `0x11de2` (when primary flag clear): first
/// `one_to(100) < 0x33`, then the same depth chance; family is auto (`-1`) and
/// category is `2`/`5` as in the primary branch.
pub fn plan_actor_service_alternate_equipment_spawn(
    depth: i16,
    roll_1_to_100_gate: u16,
    roll_1_to_100_depth: u16,
) -> Option<AdventureObjectSpawnRequest> {
    if roll_1_to_100_gate >= 0x33 {
        return None;
    }
    let category = if actor_service_equipment_depth_chance(depth, roll_1_to_100_depth) {
        2
    } else {
        5
    };
    Some(AdventureObjectSpawnRequest {
        family_selector_arg_06: -1,
        category_index_arg_08: category,
        variant_index_arg_0a: -1,
        depth_arg_0c: depth,
        effect_word_arg_0e: -1,
        child_group_arg_10: -1,
    })
}

/// Follow-on attach magnitude for service flags `0x8` / `0x10` in `0x11de2`:
/// `(depth / 3) + 1` (toward-zero idiv), passed to `0d01:1f9f`.
pub fn plan_actor_service_equipment_attach_magnitude(depth: i16) -> i16 {
    (depth / 3).wrapping_add(1)
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AdventureObjectDescriptorOutcome {
    SkippedBySelector,
    SkippedByRandomFinalizationJump,
    NoEligibleGroup,
    Allocated(SpawnDescriptorChildrenAllocationResult),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AdventureObjectSpawnEffectsOutcome {
    pub record_index: usize,
    pub initial_effects: InitialSpawnEffectsResult,
    pub random_effects: RandomSpawnEffectsResult,
    pub descriptor_effects: AdventureObjectDescriptorOutcome,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AdventureObjectSpawnOutcome {
    pub selection: SpawnTableSelection,
    pub effects: AdventureObjectSpawnEffectsOutcome,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnDescriptorChildSpec {
    pub word_08: u16,
    pub word_0a: u16,
    pub word_0e: u16,
    pub word_10: u16,
    pub word_12: u16,
    pub append_flag: u16,
    pub next_descriptor_index: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnDescriptorChildrenAllocationResult {
    pub allocated_children: usize,
    pub terminal_group_word_index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct SpawnChildRecord {
    pub next: Option<usize>,
    pub previous: Option<usize>,
    pub word_08: u16,
    pub word_0a: u16,
    pub word_0c: u16,
    pub word_0e: u16,
    pub word_10: u16,
    pub word_12: u16,
}

pub const fn clamp_spawn_depth(depth: i16) -> i16 {
    if depth > SPAWN_DEPTH_MAX {
        SPAWN_DEPTH_MAX
    } else if depth < SPAWN_DEPTH_MIN {
        SPAWN_DEPTH_MIN
    } else {
        depth
    }
}

/// Translation of spawn category counter `0xe2ab`: count stride-0xb category
/// records until sentinel byte `+00` is zero.
pub fn spawn_category_count(categories: &[SpawnCategoryRecord<'_>]) -> usize {
    categories
        .iter()
        .take_while(|category| category.sentinel_byte_00 != 0)
        .count()
}

/// Translation of the zero-delimited spawn word-list counter `0xe259`.
/// Counts nonzero words in `words`, treating a lone `0` as a group separator
/// (skipped) and stopping when a `0` begins a group. An empty/null list
/// returns `0`.
pub fn count_spawn_word_list(words: &[u16]) -> usize {
    if words.is_empty() {
        return 0;
    }
    let mut i = 0usize;
    let mut count = 0usize;
    while i < words.len() && words[i] != 0 {
        i += 1;
        count += 1;
        if i < words.len() && words[i] == 0 {
            i += 1;
        }
    }
    count
}

/// Requested spawn count above this is forced to `1` by the multi-spawn helper
/// `0e73c`.
pub const RANDOM_CATEGORY_SPAWN_COUNT_CAP: i16 = 8;

/// One planned spawn from the multi-category helper `0e73c`: category index
/// (`one_to(8) - 1`, accepting `0..=4` or `7`) and variant index
/// (`one_to(category_count) - 1`).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RandomCategorySpawnPick {
    pub category_index: u16,
    pub variant_index: u16,
}

/// Depth-banded spawn threshold of `0xe3be` (also
/// [`crate::game::movement::plan_depth_spawn_threshold`]).
pub fn depth_banded_spawn_threshold(depth: i16) -> i16 {
    crate::game::movement::plan_depth_spawn_threshold(depth)
}

/// One planned spawn from the depth-banded encounter helper `0xe3be`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DepthBandedSpawnPick {
    pub category: u16,
    pub variant_index: u16,
}

/// Translation of the category/variant pick inside `0xe3be` (`0xe424..0xe4d9`).
///
/// When `one_to(100) < threshold`: if `one_to(100) < 0x4b` use category `1`,
/// else if `one_to(100) < 0x33` use `2`, else `3`. Otherwise roll
/// `one_to(6)+2` and use that as category unless it equals `3` (then `1`).
/// Depth `< 6` may override to category `4`/variant `0xd` or category `1`/
/// variant `0x12` when `one_to(0x32) < 3`. Variant is otherwise
/// `one_to(category_count) - 1`. Create/place (`0d01:17b6`) is the boundary.
pub fn plan_depth_banded_spawn_pick(
    depth: i16,
    threshold: i16,
    mut one_to_100: impl FnMut() -> u16,
    mut one_to_6: impl FnMut() -> u16,
    mut one_to_50: impl FnMut() -> u16,
    mut category_count: impl FnMut(u16) -> u16,
    mut one_to_count: impl FnMut(u16) -> u16,
) -> DepthBandedSpawnPick {
    let mut category: u16;
    if (one_to_100() as i16) < threshold {
        if one_to_100() < 0x4b {
            category = 1;
        } else if one_to_100() < 0x33 {
            category = 2;
        } else {
            category = 3;
        }
    } else {
        let rolled = one_to_6().wrapping_add(2);
        category = if rolled == 3 { 1 } else { rolled };
    }

    let mut variant = one_to_count(category_count(category)).wrapping_sub(1);

    if depth < 6 && one_to_50() < 3 {
        category = 4;
        variant = 0xd;
    } else if depth < 6 && one_to_50() < 3 {
        category = 1;
        variant = 0x12;
    }

    DepthBandedSpawnPick {
        category,
        variant_index: variant,
    }
}

/// Iteration limit for the depth-banded encounter loop `0xe3be`:
/// `min((budget << 3) + 0xa, 0x28)`.
pub fn depth_banded_spawn_attempt_limit(budget: i16) -> i16 {
    let raw = (budget << 3).wrapping_add(0xa);
    if raw > 0x28 {
        0x28
    } else {
        raw
    }
}

/// Translation of the spawn-planning core of `0e73c`. Caps `requested_count`
/// at [`RANDOM_CATEGORY_SPAWN_COUNT_CAP`] (values `> 8` become `1`), then for
/// each of `requested_count` iterations rolls a category via `one_to(8) - 1`
/// (rerolling while the result is `5` or `6`), asks `category_count` for that
/// category (`0e2ab`), rolls `one_to(count) - 1` as the variant index, and
/// records the pick. Create/place callees (`0d01:17b6`, `0af5:1e4d`) are
/// boundaries — failed creates simply omit a pick here when
/// `category_count` returns `0` (so `one_to(0)` yields `1` and `variant=0`).
pub fn plan_random_category_spawns(
    requested_count: i16,
    mut roll_1_to_8: impl FnMut() -> u16,
    mut category_count: impl FnMut(u16) -> u16,
    mut roll_1_to_count: impl FnMut(u16) -> u16,
) -> Vec<RandomCategorySpawnPick> {
    let count = if requested_count > RANDOM_CATEGORY_SPAWN_COUNT_CAP {
        1
    } else {
        requested_count.max(0)
    };

    let mut picks = Vec::new();
    let mut i = 0i16;
    while i < count {
        let category = loop {
            let raw = roll_1_to_8().wrapping_sub(1);
            if raw <= 4 || raw == 7 {
                break raw;
            }
        };
        let n = category_count(category);
        let variant = roll_1_to_count(n).wrapping_sub(1);
        picks.push(RandomCategorySpawnPick {
            category_index: category,
            variant_index: variant,
        });
        i = i.wrapping_add(1);
    }
    picks
}

/// Depth budget used when spawning the depth-scaled actor helper `1214b`:
/// if `depth <= 1` use `10`, else `min(depth + 10, 0x1e)`.
pub const SPAWN_DEPTH_BUDGET_FLOOR: i16 = 0xa;
pub const SPAWN_DEPTH_BUDGET_CAP: i16 = 0x1e;

/// Translation of the depth-budget prologue of `1214b`.
pub fn resolve_spawn_depth_budget(depth: i16) -> i16 {
    if depth <= 1 {
        SPAWN_DEPTH_BUDGET_FLOOR
    } else {
        let bumped = depth.wrapping_add(SPAWN_DEPTH_BUDGET_FLOOR);
        if bumped > SPAWN_DEPTH_BUDGET_CAP {
            SPAWN_DEPTH_BUDGET_CAP
        } else {
            bumped
        }
    }
}

/// Roll threshold for the effect-flag prologue of `12324`: `one_to(0x14) < 0xb`
/// → flag `0`, else flag `1`.
pub const EFFECT_FLAG_ROLL_LIMIT: u16 = 0x14;
pub const EFFECT_FLAG_ROLL_THRESHOLD: u16 = 0xb;

/// Translation of the effect-flag roll at the head of `12324`.
pub fn plan_effect_flag_from_roll(roll_1_to_14: u16) -> u16 {
    u16::from(roll_1_to_14 >= EFFECT_FLAG_ROLL_THRESHOLD)
}

/// Early abort threshold for the actor-effect helper `1222f`:
/// `one_to(0x14) < 4` → return `0` without applying the effect.
pub const ACTOR_EFFECT_ABORT_ROLL_LIMIT: u16 = 0x14;
pub const ACTOR_EFFECT_ABORT_THRESHOLD: u16 = 4;

/// Translation of the early abort gate of `1222f`. Returns `true` when the
/// routine should continue past the roll gate.
pub fn actor_effect_roll_continues(roll_1_to_14: u16) -> bool {
    roll_1_to_14 >= ACTOR_EFFECT_ABORT_THRESHOLD
}

pub fn spawn_variant_count_for_depth(
    variants: &[SpawnVariantRecord],
    variant_limit: usize,
    depth: i16,
) -> usize {
    // Typed body of spawn variant counter `0xe22d`: count while
    // `minimum_depth_byte_12 <= depth` and `count < variant_limit`.
    let mut count = 0;
    while count < variant_limit {
        let Some(variant) = variants.get(count) else {
            break;
        };

        if i16::from(variant.minimum_depth_byte_12) > depth {
            break;
        }

        count += 1;
    }

    count
}

pub fn encounter_actor_variant_count_for_depth(
    variants: &[EncounterActorVariantRecord],
    variant_limit: usize,
    depth: i16,
) -> usize {
    let mut count = 0;
    while count < variant_limit {
        let Some(variant) = variants.get(count) else {
            break;
        };

        if i16::from(variant.minimum_depth_byte_15) > depth {
            break;
        }

        count += 1;
    }

    count
}

pub fn encounter_actor_subtype_count_for_depth(
    subtype_indices: &[u16],
    subtype_records: &[EncounterActorSubtypeRecord],
    depth: i16,
) -> usize {
    let mut count = 0;
    while let Some(subtype_index) = subtype_indices
        .get(count)
        .copied()
        .filter(|subtype_index| *subtype_index != 0)
    {
        let Some(subtype) = subtype_records.get(usize::from(subtype_index)) else {
            break;
        };

        if i16::from(subtype.minimum_depth_byte_04) > depth {
            break;
        }

        count += 1;
    }

    count
}

pub fn encounter_actor_generation_attempt_limit(
    dungeon_depth: i16,
    restricted_encounter_count: bool,
) -> i16 {
    let raw_attempts = dungeon_depth
        .wrapping_mul(ENCOUNTER_ACTOR_GENERATION_DEPTH_MULTIPLIER)
        .wrapping_add(ENCOUNTER_ACTOR_GENERATION_ATTEMPT_BONUS);
    let attempts = if raw_attempts > ENCOUNTER_ACTOR_GENERATION_ATTEMPT_LIMIT {
        ENCOUNTER_ACTOR_GENERATION_ATTEMPT_LIMIT
    } else {
        raw_attempts
    };

    if restricted_encounter_count && attempts > ENCOUNTER_ACTOR_GENERATION_RESTRICTED_ATTEMPT_LIMIT
    {
        ENCOUNTER_ACTOR_GENERATION_RESTRICTED_ATTEMPT_LIMIT
    } else {
        attempts
    }
}

/// Setup outcome of the encounter actor generation flow `0xfd1e`.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct EncounterActorGenerationSetup {
    /// Depth budget after `arg*2+8` clamp and optional famine clamp to `0x14`.
    pub seed_budget: i16,
    /// Attempt cap from [`encounter_actor_generation_attempt_limit`].
    pub attempt_limit: i16,
    /// Initial actor-kind roll when `mode == 1` (excludes reserved kinds).
    pub initial_kind: Option<EncounterActorKindRollOutcome>,
}

/// Translation of the setup prologue of encounter generation `0xfd1e`
/// (`0xfd48..0xfda9`): seed/attempt budget (`depth*2+8`, clamp `0x1e`, famine
/// clamp `0x14`) and optional initial kind roll. The allocation/control/
/// placement loop body is composed from the existing `roll_*` / `plan_*` /
/// `resolve_encounter_actor_*` helpers.
pub fn plan_encounter_actor_generation_setup<F>(
    depth_arg: i16,
    mode: i16,
    famine: bool,
    one_to_limit: F,
) -> EncounterActorGenerationSetup
where
    F: FnMut(u16) -> u16,
{
    // `bp-0x1c` is both the seed budget and the loop attempt limit.
    let seed_budget = encounter_actor_generation_attempt_limit(depth_arg, famine);
    let initial_kind = if mode == 1 {
        Some(roll_initial_encounter_actor_kind_excluding_reserved(one_to_limit))
    } else {
        None
    };
    EncounterActorGenerationSetup {
        seed_budget,
        attempt_limit: seed_budget,
        initial_kind,
    }
}

pub fn roll_encounter_actor_kind<F>(one_to_limit: &mut F) -> i16
where
    F: FnMut(u16) -> u16,
{
    one_to_limit(ENCOUNTER_ACTOR_KIND_ROLL_LIMIT).wrapping_sub(1) as i16
}

pub fn roll_initial_encounter_actor_kind_excluding_reserved<F>(
    mut one_to_limit: F,
) -> EncounterActorKindRollOutcome
where
    F: FnMut(u16) -> u16,
{
    let mut rejected_reserved_actor_kinds = Vec::new();

    loop {
        let actor_kind = roll_encounter_actor_kind(&mut one_to_limit);
        if actor_kind == ENCOUNTER_INITIAL_ACTOR_KIND_EXCLUDED_A
            || actor_kind == ENCOUNTER_INITIAL_ACTOR_KIND_EXCLUDED_B
        {
            rejected_reserved_actor_kinds.push(actor_kind);
            continue;
        }

        return EncounterActorKindRollOutcome {
            actor_kind,
            rejected_reserved_actor_kinds,
        };
    }
}

pub const fn encounter_actor_depth_bucket(dungeon_depth: i16) -> i16 {
    dungeon_depth / 3 + 1
}

pub const fn resolve_encounter_actor_power_depth(
    requested_power_depth: i16,
    current_dungeon_depth: i16,
) -> i16 {
    let power_depth = if requested_power_depth < ENCOUNTER_ACTOR_POWER_DEPTH_MIN {
        encounter_actor_depth_bucket(current_dungeon_depth)
    } else {
        requested_power_depth
    };

    if power_depth > ENCOUNTER_ACTOR_POWER_DEPTH_MAX {
        ENCOUNTER_ACTOR_POWER_DEPTH_MAX
    } else {
        power_depth
    }
}

pub fn encounter_actor_variant_index_from_count<F>(
    eligible_variant_count: usize,
    one_to_limit: &mut F,
) -> i16
where
    F: FnMut(u16) -> u16,
{
    if eligible_variant_count == 0 {
        -1
    } else {
        one_to_limit(eligible_variant_count as u16).wrapping_sub(1) as i16
    }
}

pub fn resolve_encounter_actor_allocation_request<F, C>(
    request: EncounterActorSpawnRequest,
    current_dungeon_depth: i16,
    one_to_limit: &mut F,
    eligible_variant_count_for_kind_depth: &mut C,
) -> Result<EncounterActorAllocationResolution, EncounterActorAllocationResolutionError>
where
    F: FnMut(u16) -> u16,
    C: FnMut(i16, i16) -> usize,
{
    let defaulted_power_depth_from_current_dungeon_depth =
        request.power_depth < ENCOUNTER_ACTOR_POWER_DEPTH_MIN;
    let power_depth =
        resolve_encounter_actor_power_depth(request.power_depth, current_dungeon_depth);
    let capped_power_depth = power_depth
        != if defaulted_power_depth_from_current_dungeon_depth {
            encounter_actor_depth_bucket(current_dungeon_depth)
        } else {
            request.power_depth
        };

    let rolled_actor_kind = if request.actor_kind < 0 {
        Some(roll_encounter_actor_kind(one_to_limit))
    } else {
        None
    };
    let actor_kind = rolled_actor_kind.unwrap_or(request.actor_kind);

    let (variant_index, eligible_variant_count, rolled_variant_index) = if request.variant_index < 0
    {
        let eligible_variant_count = eligible_variant_count_for_kind_depth(actor_kind, power_depth);
        if eligible_variant_count == 0 {
            return Err(EncounterActorAllocationResolutionError::NoEligibleVariant);
        }

        let variant_index =
            encounter_actor_variant_index_from_count(eligible_variant_count, one_to_limit);
        (
            variant_index,
            Some(eligible_variant_count),
            Some(variant_index),
        )
    } else {
        (request.variant_index, None, None)
    };

    Ok(EncounterActorAllocationResolution {
        request: EncounterActorSpawnRequest {
            actor_kind,
            variant_index,
            subtype_index: request.subtype_index,
            power_depth,
        },
        defaulted_power_depth_from_current_dungeon_depth,
        capped_power_depth,
        rolled_actor_kind,
        eligible_variant_count,
        rolled_variant_index,
    })
}

pub const fn encounter_actor_allocation_clone_count(definition_flags_word_30: u16) -> usize {
    (((definition_flags_word_30 & ENCOUNTER_ACTOR_CLONE_COUNT_MASK)
        >> ENCOUNTER_ACTOR_CLONE_COUNT_SHIFT) as usize)
        + 1
}

pub fn insert_allocated_encounter_actor_after_chain_head(
    chain: &mut [EncounterActorAllocationChainNode],
    chain_head: &mut Option<usize>,
    inserted_actor: usize,
) -> Option<EncounterActorAllocationChainInsertion> {
    chain.get(inserted_actor)?;

    let Some(head_index) = *chain_head else {
        let actor = chain.get_mut(inserted_actor)?;
        actor.next = None;
        actor.previous = None;
        *chain_head = Some(inserted_actor);
        return Some(EncounterActorAllocationChainInsertion {
            chain_head: inserted_actor,
            inserted_actor,
            old_head_next: None,
            inserted_actor_became_head: true,
            updated_old_head_next_previous: false,
        });
    };

    if head_index == inserted_actor || head_index >= chain.len() {
        return None;
    }

    let old_head_next = chain[head_index].next;
    let actor = chain.get_mut(inserted_actor)?;
    actor.next = old_head_next;
    actor.previous = Some(head_index);

    let updated_old_head_next_previous = if let Some(old_head_next) = old_head_next {
        if let Some(old_next_actor) = chain.get_mut(old_head_next) {
            old_next_actor.previous = Some(inserted_actor);
            true
        } else {
            false
        }
    } else {
        false
    };

    chain[head_index].next = Some(inserted_actor);

    Some(EncounterActorAllocationChainInsertion {
        chain_head: head_index,
        inserted_actor,
        old_head_next,
        inserted_actor_became_head: false,
        updated_old_head_next_previous,
    })
}

pub fn select_encounter_actor_alignment<F>(
    alignment_selector: u16,
    one_to_limit: &mut F,
) -> EncounterActorAlignmentSelection
where
    F: FnMut(u16) -> u16,
{
    let definition_selector = ((alignment_selector & ENCOUNTER_ACTOR_ALIGNMENT_SELECTOR_MASK)
        >> ENCOUNTER_ACTOR_ALIGNMENT_SELECTOR_SHIFT) as u8;

    match definition_selector {
        ENCOUNTER_ACTOR_RANDOM_GOOD_OR_EVIL_ALIGNMENT_SELECTOR => {
            let unused_roll = one_to_limit(ENCOUNTER_ACTOR_UNUSED_ALIGNMENT_COLUMN_ROLL_LIMIT);
            let unused_alignment_column_index = unused_roll.wrapping_sub(1) as u8;
            let good_or_evil_roll = one_to_limit(ENCOUNTER_ACTOR_GOOD_OR_EVIL_ALIGNMENT_ROLL_LIMIT);
            let alignment_index =
                if good_or_evil_roll < ENCOUNTER_ACTOR_GOOD_OR_EVIL_GOOD_ROLL_MAX_EXCLUSIVE {
                    ENCOUNTER_ACTOR_LAWFUL_GOOD_ALIGNMENT_INDEX
                } else {
                    ENCOUNTER_ACTOR_LAWFUL_EVIL_ALIGNMENT_INDEX
                };

            EncounterActorAlignmentSelection {
                source: EncounterActorAlignmentSelectionSource::RandomGoodOrEvilBand,
                definition_selector,
                random_alignment_roll_1_to_9: None,
                unused_alignment_column_roll_1_to_3: Some(unused_roll),
                unused_alignment_column_index: Some(unused_alignment_column_index),
                good_or_evil_roll_1_to_10: Some(good_or_evil_roll),
                alignment_index,
            }
        }
        ENCOUNTER_ACTOR_RANDOM_ALIGNMENT_SELECTOR => {
            let roll = one_to_limit(ENCOUNTER_ACTOR_RANDOM_ALIGNMENT_ROLL_LIMIT);

            EncounterActorAlignmentSelection {
                source: EncounterActorAlignmentSelectionSource::RandomAnyAlignment,
                definition_selector,
                random_alignment_roll_1_to_9: Some(roll),
                unused_alignment_column_roll_1_to_3: None,
                unused_alignment_column_index: None,
                good_or_evil_roll_1_to_10: None,
                alignment_index: roll.wrapping_sub(1) as u8,
            }
        }
        _ => EncounterActorAlignmentSelection {
            source: EncounterActorAlignmentSelectionSource::DefinitionSelector,
            definition_selector,
            random_alignment_roll_1_to_9: None,
            unused_alignment_column_roll_1_to_3: None,
            unused_alignment_column_index: None,
            good_or_evil_roll_1_to_10: None,
            alignment_index: definition_selector,
        },
    }
}

pub fn initialize_encounter_actor_identity<F>(
    definition: EncounterActorDefinitionIdentityTemplate,
    request: EncounterActorSpawnRequest,
    one_to_limit: &mut F,
) -> EncounterActorIdentityInitialization
where
    F: FnMut(u16) -> u16,
{
    EncounterActorIdentityInitialization {
        actor_state_flags: definition.template_flags
            & !ENCOUNTER_ACTOR_ALLOCATION_CLEARS_TEMPLATE_FLAG,
        status_marker_head: None,
        active_target_record: None,
        actor_kind: request.actor_kind as u8,
        variant_index: request.variant_index as u8,
        display_glyph: definition.display_glyph,
        alignment: select_encounter_actor_alignment(definition.alignment_selector, one_to_limit),
    }
}

pub fn plan_encounter_actor_subtype_marker<F>(
    subtype_list_present: bool,
    requested_subtype_index: i16,
    eligible_subtype_count: usize,
    one_to_limit: &mut F,
) -> Option<EncounterActorSubtypeMarkerPlan>
where
    F: FnMut(u16) -> u16,
{
    if !subtype_list_present {
        return None;
    }

    let (eligible_subtype_count, subtype_roll_1_to_count, selected_subtype_index) =
        if requested_subtype_index < 0 {
            if eligible_subtype_count == 0 {
                (Some(0), None, 0)
            } else {
                let roll = one_to_limit(eligible_subtype_count as u16);
                (
                    Some(eligible_subtype_count),
                    Some(roll),
                    roll.wrapping_sub(1) as i16,
                )
            }
        } else {
            (None, None, requested_subtype_index)
        };

    Some(EncounterActorSubtypeMarkerPlan {
        eligible_subtype_count,
        subtype_roll_1_to_count,
        selected_subtype_index,
        marker_effect: encounter_actor_subtype_marker_effect(selected_subtype_index),
    })
}

pub const fn encounter_actor_subtype_marker_effect(selected_subtype_index: i16) -> SpawnEffectSpec {
    SpawnEffectSpec {
        word_08: ENCOUNTER_ACTOR_SUBTYPE_MARKER_KIND,
        word_0a: 0,
        word_0e: 0,
        word_10: 0,
        word_12: selected_subtype_index as u16,
    }
}

pub fn prepend_encounter_actor_status_marker(
    status_marker_head: &mut Option<usize>,
    children: &mut Vec<SpawnChildRecord>,
    marker_effect: SpawnEffectSpec,
) -> usize {
    let new_index = children.len();
    let old_head = *status_marker_head;
    let mut child = spawn_child_from_effect(marker_effect);
    child.next = old_head;
    children.push(child);

    if let Some(old_head_index) = old_head {
        if let Some(old_head_child) = children.get_mut(old_head_index) {
            old_head_child.previous = Some(new_index);
        }
    }

    *status_marker_head = Some(new_index);
    new_index
}

pub const fn encounter_actor_uses_scaled_power_profile(definition_profile_flags: u16) -> bool {
    definition_profile_flags & ENCOUNTER_ACTOR_SCALED_PROFILE_FLAG != 0
}

pub const fn clamp_encounter_actor_power_level(raw_power_level: u8) -> u8 {
    if raw_power_level > ENCOUNTER_ACTOR_POWER_DEPTH_MAX as u8 {
        ENCOUNTER_ACTOR_POWER_DEPTH_MAX as u8
    } else {
        raw_power_level
    }
}

pub fn plan_encounter_actor_power_level<F>(
    scaled_profile: bool,
    actor_kind: u8,
    requested_power_depth: i16,
    fixed_template_power_base: u8,
    one_to_limit: &mut F,
) -> EncounterActorPowerLevelPlan
where
    F: FnMut(u16) -> u16,
{
    let (profile, random_power_roll, raw_power_level) = if scaled_profile {
        if actor_kind == 0 {
            (
                EncounterActorPowerProfile::ScaledWithDungeonPower,
                None,
                requested_power_depth as u8,
            )
        } else {
            let roll = one_to_limit(ENCOUNTER_ACTOR_SCALED_POWER_ROLL_LIMIT);
            (
                EncounterActorPowerProfile::ScaledWithDungeonPower,
                Some(roll),
                (roll as u8)
                    .wrapping_add(requested_power_depth as u8)
                    .wrapping_sub(1),
            )
        }
    } else {
        let roll = one_to_limit(ENCOUNTER_ACTOR_FIXED_POWER_ROLL_LIMIT);
        (
            EncounterActorPowerProfile::FixedTemplatePower,
            Some(roll),
            fixed_template_power_base
                .wrapping_add(roll as u8)
                .wrapping_sub(1),
        )
    };

    EncounterActorPowerLevelPlan {
        profile,
        random_power_roll,
        raw_power_level,
        power_level: clamp_encounter_actor_power_level(raw_power_level),
    }
}

pub fn roll_encounter_actor_hit_points<F>(
    template: EncounterActorHitPointTemplate,
    scaled_profile: bool,
    power_level: u8,
    one_to_limit: &mut F,
) -> EncounterActorHitPointRollPlan
where
    F: FnMut(u16) -> u16,
{
    let power_hit_dice_bonus = if scaled_profile {
        u16::from(power_level / ENCOUNTER_ACTOR_POWER_HIT_DICE_DIVISOR)
    } else {
        0
    };
    let hit_dice_count = template.hit_dice_count.wrapping_add(power_hit_dice_bonus);
    let max_hit_points = roll_sum_with(
        template.base_hit_points,
        hit_dice_count as i16,
        template.hit_die_limit,
        one_to_limit,
    );

    EncounterActorHitPointRollPlan {
        scaled_profile,
        power_hit_dice_bonus,
        hit_dice_count,
        max_hit_points,
        current_hit_points: max_hit_points,
    }
}

pub fn roll_encounter_actor_magic_energy<F>(
    resolved_power_depth: i16,
    one_to_limit: &mut F,
) -> EncounterActorMagicEnergyRollPlan
where
    F: FnMut(u16) -> u16,
{
    let max_magic_energy = roll_sum_with(
        ENCOUNTER_ACTOR_MAGIC_ENERGY_BASE,
        resolved_power_depth,
        ENCOUNTER_ACTOR_MAGIC_ENERGY_ROLL_LIMIT,
        one_to_limit,
    ) as u8;

    EncounterActorMagicEnergyRollPlan {
        resolved_power_depth,
        max_magic_energy,
        current_magic_energy: max_magic_energy,
    }
}

pub const fn scale_encounter_actor_hazard_scales(
    template: EncounterActorHazardScaleTemplate,
    scaled_profile: bool,
    power_level: u8,
) -> EncounterActorHazardScales {
    let power_tier = if scaled_profile {
        power_level / ENCOUNTER_ACTOR_HAZARD_SCALE_POWER_DIVISOR
    } else {
        0
    };
    let encounter_pressure_bonus = (template.encounter_pressure_base as u16 * power_tier as u16)
        / ENCOUNTER_ACTOR_HAZARD_SCALE_BONUS_DIVISOR;
    let hazard_effect_severity_bonus = (template.hazard_effect_severity_base as u16
        * power_tier as u16)
        / ENCOUNTER_ACTOR_HAZARD_SCALE_BONUS_DIVISOR;

    EncounterActorHazardScales {
        scaled_profile,
        power_tier,
        encounter_pressure_bonus: encounter_pressure_bonus as u8,
        hazard_effect_severity_bonus: hazard_effect_severity_bonus as u8,
        encounter_pressure_scale: template
            .encounter_pressure_base
            .wrapping_add(encounter_pressure_bonus as u8),
        hazard_effect_severity_scale: template
            .hazard_effect_severity_base
            .wrapping_add(hazard_effect_severity_bonus as u8),
    }
}

pub const fn plan_encounter_actor_experience_award(
    scaled_profile: bool,
    actor_kind: u8,
    power_level: u8,
    template_experience_award: u32,
) -> EncounterActorExperienceAwardPlan {
    if scaled_profile && actor_kind == 0 {
        let power_bonus =
            (power_level as u32).wrapping_mul(ENCOUNTER_ACTOR_KIND_ZERO_EXPERIENCE_POWER_BONUS);

        EncounterActorExperienceAwardPlan {
            source: EncounterActorExperienceAwardSource::KindZeroPowerScaledAward,
            power_bonus,
            experience_award: template_experience_award.wrapping_add(power_bonus),
        }
    } else {
        EncounterActorExperienceAwardPlan {
            source: EncounterActorExperienceAwardSource::TemplateAward,
            power_bonus: 0,
            experience_award: template_experience_award,
        }
    }
}

pub fn plan_encounter_actor_power_threshold_status(
    scaled_profile: bool,
    actor_kind: u8,
    power_level: u8,
    actor_state_flags: u8,
) -> EncounterActorPowerThresholdStatusPlan {
    let mut markers_to_prepend = Vec::new();
    let mut actor_state_flags_after = actor_state_flags;
    let mut sets_restricted_destination_access_flag = false;

    if scaled_profile && actor_kind == 0 {
        if power_level > ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_GATE_TEN {
            markers_to_prepend.push(EncounterActorPowerThresholdStatusMarker::AboveTen);
        }

        if power_level > ENCOUNTER_ACTOR_KIND_ZERO_RESTRICTED_DESTINATION_ACCESS_GATE {
            sets_restricted_destination_access_flag = true;
            actor_state_flags_after |= ENCOUNTER_ACTOR_CAN_ENTER_RESTRICTED_DESTINATION_FLAG;
        }

        if power_level > ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_GATE_TWENTY {
            markers_to_prepend.push(EncounterActorPowerThresholdStatusMarker::AboveTwenty);
        }

        if power_level > ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_GATE_TWENTY_FIVE {
            markers_to_prepend.push(EncounterActorPowerThresholdStatusMarker::AboveTwentyFive);
        }
    }

    EncounterActorPowerThresholdStatusPlan {
        markers_to_prepend,
        sets_restricted_destination_access_flag,
        actor_state_flags_after,
    }
}

pub const fn scale_encounter_actor_body_effect_scores(
    template: EncounterActorBodyEffectScoreTemplate,
    scaled_profile: bool,
    power_level: u8,
) -> EncounterActorBodyEffectScores {
    let power_score_bonus = if scaled_profile {
        power_level / ENCOUNTER_ACTOR_POWER_EFFECT_SCORE_DIVISOR
    } else {
        0
    };
    let direct_power_bonus = if scaled_profile { power_level } else { 0 };

    EncounterActorBodyEffectScores {
        scaled_profile,
        power_score_bonus,
        physical_capacity_base: template
            .physical_capacity_base
            .wrapping_add(power_score_bonus),
        combat_power_base: template.combat_power_base.wrapping_add(power_score_bonus),
        hit_point_recovery_rate: template
            .hit_point_recovery_rate
            .wrapping_add(power_score_bonus),
        magic_energy_recovery_rate: template
            .magic_energy_recovery_rate
            .wrapping_add(power_score_bonus),
        unrecovered_fifth_ability_score_base: template
            .unrecovered_fifth_ability_score_base
            .wrapping_add(power_score_bonus),
        unrecovered_sixth_ability_score_base: template
            .unrecovered_sixth_ability_score_base
            .wrapping_add(power_score_bonus),
        attack_accuracy_base: template
            .attack_accuracy_base
            .wrapping_add(direct_power_bonus),
        damage_base: template.damage_base.wrapping_add(power_score_bonus),
        line_of_sight_base: template.line_of_sight_base.wrapping_add(direct_power_bonus),
        damage_absorption_base: template.damage_absorption_base,
    }
}

pub const fn initialize_encounter_actor_current_ability_scores(
    body_scores: EncounterActorBodyEffectScores,
) -> EncounterActorCurrentAbilityScores {
    EncounterActorCurrentAbilityScores {
        physical_capacity: body_scores.physical_capacity_base,
        combat_power: body_scores.combat_power_base,
        hit_point_recovery_rate: body_scores.hit_point_recovery_rate,
        magic_energy_recovery_rate: body_scores.magic_energy_recovery_rate,
        unrecovered_fifth_ability_score: body_scores.unrecovered_fifth_ability_score_base,
        unrecovered_sixth_ability_score: body_scores.unrecovered_sixth_ability_score_base,
    }
}

fn push_encounter_actor_definition_bank_attachments(
    actions: &mut Vec<EncounterActorDefinitionTraitSetupAction>,
    bank: EncounterActorDefinitionStatusEffectBank,
    flags: u16,
    start_slot: usize,
    end_slot_exclusive: usize,
    actor_power_level: u8,
) {
    for slot_index in start_slot..end_slot_exclusive {
        let slot_mask = 1u16 << slot_index;
        if flags & slot_mask != 0 {
            actions.push(
                EncounterActorDefinitionTraitSetupAction::AttachStatusEffect(
                    EncounterActorDefinitionStatusEffectAttachment {
                        bank,
                        slot_index,
                        magnitude_word_12: actor_power_level as u16,
                    },
                ),
            );
        }
    }
}

pub fn plan_encounter_actor_definition_trait_setup(
    definition_flags: EncounterActorDefinitionTraitFlags,
    actor_power_level: u8,
    resolved_power_depth: i16,
    actor_state_flags: u8,
) -> EncounterActorDefinitionTraitSetupPlan {
    let mut actions = Vec::new();
    let mut actor_state_flags_after = actor_state_flags;

    if definition_flags.status_effect_bank_g & ENCOUNTER_ACTOR_DEFINITION_RELATED_EFFECT_SLOTS_FLAG
        != 0
    {
        actions.push(
            EncounterActorDefinitionTraitSetupAction::InitializeRelatedEffectSlots {
                resolved_power_depth,
            },
        );
    }

    push_encounter_actor_definition_bank_attachments(
        &mut actions,
        EncounterActorDefinitionStatusEffectBank::BankA,
        definition_flags.status_effect_bank_a,
        0,
        ENCOUNTER_ACTOR_DEFINITION_EFFECT_BANK_WIDTH,
        actor_power_level,
    );
    push_encounter_actor_definition_bank_attachments(
        &mut actions,
        EncounterActorDefinitionStatusEffectBank::BankB,
        definition_flags.status_effect_bank_b,
        0,
        ENCOUNTER_ACTOR_DEFINITION_EFFECT_BANK_WIDTH,
        actor_power_level,
    );

    for slot_index in 0..ENCOUNTER_ACTOR_DEFINITION_EFFECT_BANK_WIDTH {
        let slot_mask = 1u16 << slot_index;
        if definition_flags.status_effect_bank_c & slot_mask == 0 {
            continue;
        }

        let state_flag = match slot_index {
            ENCOUNTER_ACTOR_DEFINITION_CAN_ENTER_RESTRICTED_SLOT => {
                Some(EncounterActorStateFlag::CanEnterRestrictedDestination)
            }
            ENCOUNTER_ACTOR_DEFINITION_RESTRICTED_DESTINATION_SLOT => {
                Some(EncounterActorStateFlag::RestrictedDestination)
            }
            _ => None,
        };

        if let Some(state_flag) = state_flag {
            actor_state_flags_after |= state_flag.mask();
            actions.push(EncounterActorDefinitionTraitSetupAction::SetActorStateFlag(
                state_flag,
            ));
        } else {
            actions.push(
                EncounterActorDefinitionTraitSetupAction::AttachStatusEffect(
                    EncounterActorDefinitionStatusEffectAttachment {
                        bank: EncounterActorDefinitionStatusEffectBank::BankC,
                        slot_index,
                        magnitude_word_12: actor_power_level as u16,
                    },
                ),
            );
        }
    }

    for slot_index in 0..ENCOUNTER_ACTOR_DEFINITION_EFFECT_BANK_WIDTH {
        let slot_mask = 1u16 << slot_index;
        if definition_flags.status_effect_bank_d & slot_mask == 0 {
            continue;
        }

        if slot_index == ENCOUNTER_ACTOR_DEFINITION_BYPASS_PASSABILITY_SLOT {
            let state_flag = EncounterActorStateFlag::BypassPassability;
            actor_state_flags_after |= state_flag.mask();
            actions.push(EncounterActorDefinitionTraitSetupAction::SetActorStateFlag(
                state_flag,
            ));
        } else {
            actions.push(
                EncounterActorDefinitionTraitSetupAction::AttachStatusEffect(
                    EncounterActorDefinitionStatusEffectAttachment {
                        bank: EncounterActorDefinitionStatusEffectBank::BankD,
                        slot_index,
                        magnitude_word_12: actor_power_level as u16,
                    },
                ),
            );
        }
    }

    push_encounter_actor_definition_bank_attachments(
        &mut actions,
        EncounterActorDefinitionStatusEffectBank::BankE,
        definition_flags.status_effect_bank_e,
        0,
        ENCOUNTER_ACTOR_DEFINITION_EFFECT_BANK_WIDTH,
        actor_power_level,
    );
    push_encounter_actor_definition_bank_attachments(
        &mut actions,
        EncounterActorDefinitionStatusEffectBank::BankF,
        definition_flags.status_effect_bank_f,
        0,
        ENCOUNTER_ACTOR_DEFINITION_EFFECT_BANK_WIDTH,
        actor_power_level,
    );

    for slot_index in ENCOUNTER_ACTOR_DEFINITION_HIGH_BANK_START_SLOT
        ..ENCOUNTER_ACTOR_DEFINITION_EFFECT_BANK_WIDTH
    {
        let slot_mask = 1u16 << slot_index;
        if slot_index != ENCOUNTER_ACTOR_DEFINITION_HIGH_BANK_SKIPPED_SLOT
            && definition_flags.status_effect_bank_g & slot_mask != 0
        {
            actions.push(
                EncounterActorDefinitionTraitSetupAction::AttachStatusEffect(
                    EncounterActorDefinitionStatusEffectAttachment {
                        bank: EncounterActorDefinitionStatusEffectBank::BankG,
                        slot_index,
                        magnitude_word_12: actor_power_level as u16,
                    },
                ),
            );
        }
    }

    push_encounter_actor_definition_bank_attachments(
        &mut actions,
        EncounterActorDefinitionStatusEffectBank::BankH,
        definition_flags.status_effect_bank_h,
        0,
        ENCOUNTER_ACTOR_DEFINITION_FINAL_BANK_WIDTH,
        actor_power_level,
    );

    EncounterActorDefinitionTraitSetupPlan {
        actions,
        actor_state_flags_after,
    }
}

pub fn plan_encounter_actor_movement_delay<F>(
    scaled_profile: bool,
    actor_kind: u8,
    power_level: u8,
    current_dungeon_depth: i16,
    template_movement_turn_delay_base: u8,
    one_to_limit: &mut F,
) -> EncounterActorMovementDelayPlan
where
    F: FnMut(u16) -> u16,
{
    let (source, power_reduction, random_roll, movement_turn_delay_base) = if !scaled_profile {
        (
            EncounterActorMovementDelaySource::FixedTemplate,
            0,
            None,
            template_movement_turn_delay_base,
        )
    } else if actor_kind != 0 {
        let power_reduction = power_level / ENCOUNTER_ACTOR_MOVEMENT_DELAY_POWER_DIVISOR;
        let reduced = i16::from(template_movement_turn_delay_base) - i16::from(power_reduction);
        (
            EncounterActorMovementDelaySource::ScaledTemplateMinusPower,
            power_reduction,
            None,
            if reduced < i16::from(ENCOUNTER_ACTOR_MOVEMENT_DELAY_MIN) {
                ENCOUNTER_ACTOR_MOVEMENT_DELAY_MIN
            } else {
                reduced as u8
            },
        )
    } else if current_dungeon_depth < ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_DEPTH_A {
        (
            EncounterActorMovementDelaySource::KindZeroTemplate,
            0,
            None,
            template_movement_turn_delay_base,
        )
    } else if current_dungeon_depth < ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_DEPTH_B {
        let roll = one_to_limit(ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_A_LIMIT);
        (
            EncounterActorMovementDelaySource::KindZeroDepthRollA,
            0,
            Some(roll),
            (roll as u8).wrapping_add(ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_A_BONUS),
        )
    } else if current_dungeon_depth < ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_DEPTH_C {
        let roll = one_to_limit(ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_B_LIMIT);
        (
            EncounterActorMovementDelaySource::KindZeroDepthRollB,
            0,
            Some(roll),
            (roll as u8).wrapping_add(ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_B_BONUS),
        )
    } else {
        let roll = one_to_limit(ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_C_LIMIT);
        (
            EncounterActorMovementDelaySource::KindZeroDepthRollC,
            0,
            Some(roll),
            roll as u8,
        )
    };

    EncounterActorMovementDelayPlan {
        source,
        power_reduction,
        random_roll,
        movement_turn_delay_base,
        current_movement_turn_delay_base: movement_turn_delay_base,
    }
}

pub const fn encounter_actor_spawn_request(
    actor_kind: i16,
    variant_index: i16,
    power_depth: i16,
) -> EncounterActorSpawnRequest {
    EncounterActorSpawnRequest {
        actor_kind,
        variant_index,
        subtype_index: ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX,
        power_depth,
    }
}

pub fn roll_initial_encounter_actor_spawn_request<F>(
    actor_kind: i16,
    eligible_variant_count: usize,
    dungeon_depth: i16,
    one_to_limit: &mut F,
) -> EncounterActorSpawnRequest
where
    F: FnMut(u16) -> u16,
{
    encounter_actor_spawn_request(
        actor_kind,
        encounter_actor_variant_index_from_count(eligible_variant_count, one_to_limit),
        encounter_actor_depth_bucket(dungeon_depth),
    )
}

pub const fn encounter_group_follower_variant_index(eligible_variant_count: usize) -> i16 {
    (eligible_variant_count as i16).wrapping_sub(1)
}

pub const fn encounter_group_follower_spawn_request(
    actor_kind: i16,
    eligible_variant_count: usize,
    follower_power_level: i16,
) -> EncounterActorSpawnRequest {
    encounter_actor_spawn_request(
        actor_kind,
        encounter_group_follower_variant_index(eligible_variant_count),
        follower_power_level,
    )
}

pub const fn encounter_actor_control_plan_from_roll(
    roll_1_to_20: u16,
    awake_roll_max_exclusive: u16,
) -> EncounterActorControlPlan {
    if roll_1_to_20 < awake_roll_max_exclusive {
        EncounterActorControlPlan {
            roll_1_to_20,
            disposition: EncounterActorControlDisposition::Awake,
            control_mode: ENCOUNTER_ACTOR_AWAKE_CONTROL_MODE,
        }
    } else {
        EncounterActorControlPlan {
            roll_1_to_20,
            disposition: EncounterActorControlDisposition::Dormant,
            control_mode: ENCOUNTER_ACTOR_DORMANT_CONTROL_MODE,
        }
    }
}

pub fn roll_initial_encounter_actor_control_plan<F>(
    one_to_limit: &mut F,
) -> EncounterActorControlPlan
where
    F: FnMut(u16) -> u16,
{
    encounter_actor_control_plan_from_roll(
        one_to_limit(ENCOUNTER_ACTOR_CONTROL_ROLL_LIMIT),
        ENCOUNTER_INITIAL_ACTOR_AWAKE_ROLL_MAX_EXCLUSIVE,
    )
}

pub fn roll_encounter_group_follower_control_plan<F>(
    one_to_limit: &mut F,
) -> EncounterActorControlPlan
where
    F: FnMut(u16) -> u16,
{
    encounter_actor_control_plan_from_roll(
        one_to_limit(ENCOUNTER_ACTOR_CONTROL_ROLL_LIMIT),
        ENCOUNTER_GROUP_FOLLOWER_AWAKE_ROLL_MAX_EXCLUSIVE,
    )
}

pub fn roll_encounter_group_start_plan<F>(
    dungeon_depth: i16,
    active_group_followers_remaining: i16,
    leader: EncounterSpawnedActorSnapshot,
    one_to_limit: &mut F,
) -> Option<EncounterGroupLeaderPlan>
where
    F: FnMut(u16) -> u16,
{
    if dungeon_depth <= ENCOUNTER_GROUP_DEPTH_THRESHOLD || active_group_followers_remaining != 0 {
        return None;
    }

    let depth_excess = dungeon_depth.wrapping_sub(ENCOUNTER_GROUP_DEPTH_THRESHOLD);
    if i16::from(leader.power_level_byte_28) <= depth_excess / 2 {
        return None;
    }

    let rolled_followers = one_to_limit(depth_excess as u16).wrapping_add(1) as i16;
    let remaining_followers = if rolled_followers > ENCOUNTER_GROUP_FOLLOWER_LIMIT {
        ENCOUNTER_GROUP_FOLLOWER_LIMIT
    } else {
        rolled_followers
    };

    Some(EncounterGroupLeaderPlan {
        leader,
        remaining_followers,
        leader_effect_power_level_byte_28: leader.power_level_byte_28,
        control_reset: SpawnControlResetPlan {
            control_mode: ENCOUNTER_GROUP_LEADER_CONTROL_MODE,
        },
    })
}

pub fn roll_encounter_group_follower_power_level<F>(
    current_power_level: i16,
    one_to_limit: &mut F,
) -> EncounterGroupFollowerPowerPlan
where
    F: FnMut(u16) -> u16,
{
    let roll_1_to_10 = one_to_limit(ENCOUNTER_GROUP_FOLLOWER_POWER_ROLL_LIMIT);
    let reduced_from_leader_power =
        roll_1_to_10 < ENCOUNTER_GROUP_FOLLOWER_POWER_REDUCTION_MAX_EXCLUSIVE;
    let power_level = if reduced_from_leader_power {
        current_power_level
            .wrapping_sub(current_power_level / ENCOUNTER_GROUP_FOLLOWER_POWER_REDUCTION_DIVISOR)
            .wrapping_add(1)
    } else {
        current_power_level
    };

    EncounterGroupFollowerPowerPlan {
        roll_1_to_10,
        power_level,
        reduced_from_leader_power,
    }
}

pub const fn encounter_group_completion_call(
    leader: EncounterSpawnedActorSnapshot,
) -> EncounterGroupCompletionCall {
    EncounterGroupCompletionCall {
        leader_power_level_byte_28: leader.power_level_byte_28,
        leader_power_bucket: leader.power_level_byte_28 as i16
            / ENCOUNTER_GROUP_COMPLETION_POWER_DIVISOR
            + 1,
        leader_map_x_byte_2b: leader.map_x_byte_2b,
        leader_map_y_byte_2c: leader.map_y_byte_2c,
    }
}

pub const fn encounter_initial_actor_position_seed() -> EncounterActorMapPosition {
    EncounterActorMapPosition { x: 0, y: 0 }
}

pub const fn encounter_group_follower_position_seed(
    leader: EncounterSpawnedActorSnapshot,
) -> EncounterActorMapPosition {
    EncounterActorMapPosition {
        x: leader.map_x_byte_2b as i16,
        y: leader.map_y_byte_2c as i16,
    }
}

pub fn roll_encounter_actor_scheduled_turn<F>(
    current_turn_word_011e: u16,
    one_to_limit: &mut F,
) -> u16
where
    F: FnMut(u16) -> u16,
{
    current_turn_word_011e
        .wrapping_add(one_to_limit(ENCOUNTER_ACTOR_TURN_DELAY_ROLL_LIMIT))
        .wrapping_add(ENCOUNTER_ACTOR_TURN_DELAY_BONUS)
}

pub fn schedule_encounter_actor_turn<F>(
    record: &mut EncounterActorListRecord,
    current_turn_word_011e: u16,
    one_to_limit: &mut F,
) -> u16
where
    F: FnMut(u16) -> u16,
{
    let scheduled_turn = roll_encounter_actor_scheduled_turn(current_turn_word_011e, one_to_limit);
    record.scheduled_turn_word_24 = scheduled_turn;
    scheduled_turn
}

pub const fn encounter_actor_placement_call(
    actor_record_index: usize,
    position: EncounterActorMapPosition,
) -> EncounterActorPlacementCall {
    EncounterActorPlacementCall {
        actor_record_index,
        position,
    }
}

pub fn splice_encounter_actor_chain_at_head(
    records: &mut [EncounterActorListRecord],
    actor_head: usize,
    encounter_head: &mut Option<usize>,
) -> Option<EncounterActorListSpliceOutcome> {
    records.get(actor_head)?;

    let mut chain_tail = actor_head;
    while let Some(next) = records.get(chain_tail)?.next {
        if next >= records.len() {
            break;
        }

        chain_tail = next;
    }

    let old_encounter_head = *encounter_head;
    records[chain_tail].next = old_encounter_head;

    let updated_old_head_previous = if let Some(old_head_index) = old_encounter_head {
        if let Some(old_head_record) = records.get_mut(old_head_index) {
            old_head_record.previous = Some(chain_tail);
            true
        } else {
            false
        }
    } else {
        false
    };

    *encounter_head = Some(actor_head);

    Some(EncounterActorListSpliceOutcome {
        actor_head,
        chain_tail,
        old_encounter_head,
        updated_old_head_previous,
    })
}

/// Recovered empty-tile encounter placement gate of `0f48:2bbc` (`0x1203c`).
///
/// When the map cell's word2 object slot is already occupied the original
/// returns without allocating. Otherwise it calls the encounter allocator
/// `0f48:0c1d` with fixed actor kind `0x16`, auto variant/subtype (`-1`), and
/// auto power depth (`-1`), then schedules/splices/places that actor at
/// `(map_x, map_y)`.
pub const EMPTY_TILE_ENCOUNTER_ACTOR_KIND: i16 = 0x16;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EmptyTileEncounterPlacementPlan {
    pub skipped_occupied_tile: bool,
    pub spawn_request: Option<EncounterActorSpawnRequest>,
    pub placement: Option<EncounterActorPlacementCall>,
}

pub fn plan_empty_tile_encounter_placement(
    map_x: i16,
    map_y: i16,
    tile_word2_object_present: bool,
) -> EmptyTileEncounterPlacementPlan {
    if tile_word2_object_present {
        return EmptyTileEncounterPlacementPlan {
            skipped_occupied_tile: true,
            spawn_request: None,
            placement: None,
        };
    }
    EmptyTileEncounterPlacementPlan {
        skipped_occupied_tile: false,
        spawn_request: Some(EncounterActorSpawnRequest {
            actor_kind: EMPTY_TILE_ENCOUNTER_ACTOR_KIND,
            variant_index: -1,
            subtype_index: -1,
            power_depth: -1,
        }),
        placement: Some(encounter_actor_placement_call(
            0,
            EncounterActorMapPosition {
                x: map_x,
                y: map_y,
            },
        )),
    }
}

/// Soft actor-list capacity used by the encounter fill helper `0x123fb`
/// (`0x32` − current list length).
pub const ENCOUNTER_FILL_ACTOR_LIST_CAPACITY: i16 = 0x32;

/// Recovered fill-count planner from `0f48:2f7b` (`0x123fb`) when the caller
/// passes a negative spawn-count argument.
///
/// The original counts the global actor list (`4057:013f`), computes
/// `remaining = 0x32 - count`, then takes `min(depth / 6, remaining)` with
/// toward-zero idiv. A non-positive result skips the fill loop.
pub fn plan_encounter_fill_count_from_negative_arg(
    depth_arg: i16,
    actor_list_length: i16,
) -> i16 {
    let remaining = ENCOUNTER_FILL_ACTOR_LIST_CAPACITY.wrapping_sub(actor_list_length);
    let from_depth = depth_arg / 6;
    let count = if from_depth < remaining {
        from_depth
    } else {
        remaining
    };
    if count > 0 {
        count
    } else {
        0
    }
}

pub fn resolve_spawn_table_selection(
    categories: &[SpawnCategoryRecord<'_>],
    request: SpawnTableRequest,
    category_roll_1_to_count: u16,
    variant_roll_1_to_count: u16,
) -> Option<SpawnTableSelection> {
    let effective_depth = clamp_spawn_depth(request.depth_arg_0c);

    let category_index = if request.category_index_arg_08 == SPAWN_AUTO_INDEX {
        let count = spawn_category_count(categories);
        let index = usize::from(category_roll_1_to_count.saturating_sub(1));
        if index >= count {
            return None;
        }
        index
    } else {
        nonnegative_index(request.category_index_arg_08)?
    };

    let category = categories.get(category_index)?;
    if category.sentinel_byte_00 == 0 {
        return None;
    }

    let variant_index = if request.variant_index_arg_0a < 0 {
        let count = spawn_variant_count_for_depth(
            category.variants_05,
            category.variant_limit_word_09,
            effective_depth,
        );
        if count < 1 {
            return None;
        }

        let index = usize::from(variant_roll_1_to_count.saturating_sub(1));
        if index >= count {
            return None;
        }
        index
    } else {
        nonnegative_index(request.variant_index_arg_0a)?
    };

    category.variants_05.get(variant_index)?;

    Some(SpawnTableSelection {
        effective_depth,
        category_index,
        variant_index,
    })
}

pub fn initialize_spawned_record(
    family_selector_arg_06: i16,
    selection: SpawnTableSelection,
    variant: SpawnVariantRecord,
) -> SpawnedRecord {
    SpawnedRecord {
        depth_word_08: selection.effective_depth,
        byte_0b: variant.byte_14,
        byte_0c: variant.byte_13,
        variant_index_byte_0f: selection.variant_index as u8,
        category_index_byte_12: selection.category_index as u8,
        family_selector_byte_13: family_selector_arg_06 as u8,
        ..SpawnedRecord::default()
    }
}

pub fn insert_spawned_record_after_head(
    records: &mut Vec<SpawnedRecord>,
    head: &mut Option<usize>,
    mut record: SpawnedRecord,
) -> usize {
    let new_index = records.len();

    if let Some(head_index) = *head {
        if let Some(head_record) = records.get_mut(head_index) {
            head_record.flags_10 |= SPAWN_RECORD_LINK_CHANGED_FLAG;
            let old_next = head_record.next;
            head_record.next = Some(new_index);

            record.previous = Some(head_index);
            record.next = old_next;

            if let Some(next_index) = old_next {
                record.flags_10 |= SPAWN_RECORD_LINK_CHANGED_FLAG;
                if let Some(next_record) = records.get_mut(next_index) {
                    next_record.previous = Some(new_index);
                }
            }
        } else {
            *head = Some(new_index);
        }
    } else {
        *head = Some(new_index);
    }

    records.push(record);
    new_index
}

pub fn unlink_spawned_record_and_plan_cleanup(
    records: &mut [SpawnedRecord],
    record_index: usize,
) -> Option<SpawnedRecordRemovalCleanup> {
    let record = *records.get(record_index)?;
    let previous = record.previous;
    let next = record.next;

    if let Some(previous) = previous {
        records.get(previous)?;
    }
    if let Some(next) = next {
        records.get(next)?;
    }

    if let Some(previous) = previous {
        records[previous].next = next;
    }
    if let Some(next) = next {
        records[next].previous = previous;
    }

    Some(SpawnedRecordRemovalCleanup {
        previous_neighbor_updated: previous,
        next_neighbor_updated: next,
        cleanup_steps: [
            SpawnedRecordCleanupStep::CleanupOwnedChildChain {
                child_head: record.child_head,
            },
            SpawnedRecordCleanupStep::CleanupSpawnedRecord { record_index },
        ],
        dos_return: 0,
    })
}

pub fn allocate_detached_spawn_child(
    children: &mut Vec<SpawnChildRecord>,
    effect: SpawnEffectSpec,
) -> usize {
    let new_index = children.len();
    children.push(spawn_child_from_effect(effect));
    new_index
}

pub fn prepend_spawn_child(
    parent: &mut SpawnedRecord,
    children: &mut Vec<SpawnChildRecord>,
    effect: SpawnEffectSpec,
) -> usize {
    let new_index = children.len();
    let old_head = parent.child_head;
    let mut child = spawn_child_from_effect(effect);
    child.next = old_head;
    children.push(child);

    if let Some(old_head_index) = old_head {
        if let Some(old_head_child) = children.get_mut(old_head_index) {
            old_head_child.previous = Some(new_index);
        }
    }

    parent.child_head = Some(new_index);
    new_index
}

pub fn append_spawn_child(
    child_head: &mut Option<usize>,
    children: &mut [SpawnChildRecord],
    child_index: usize,
    append_flag: u16,
) -> bool {
    let Some(child) = children.get_mut(child_index) else {
        return false;
    };
    child.word_0c |= append_flag;

    let Some(mut tail_index) = *child_head else {
        *child_head = Some(child_index);
        return true;
    };

    loop {
        let Some(tail) = children.get(tail_index) else {
            return false;
        };
        let Some(next_index) = tail.next else {
            break;
        };
        tail_index = next_index;
    }

    children[child_index].previous = Some(tail_index);
    children[tail_index].next = Some(child_index);
    true
}

pub fn primary_spawn_effect(
    variant: SpawnVariantRecord,
    one_to_limit: impl FnMut(u16) -> u16,
) -> Option<SpawnEffectSpec> {
    if variant.word_1f_flags & SPAWN_VARIANT_FLAG_PRIMARY_EFFECT == 0 {
        return None;
    }

    let rolled = roll_sum_with(
        variant.word_08_base,
        variant.word_04_count,
        variant.word_06_limit,
        one_to_limit,
    );

    Some(SpawnEffectSpec {
        word_08: SPAWN_EFFECT_CODE_PRIMARY,
        word_0a: 0,
        word_0e: SPAWN_EFFECT_CODE_PRIMARY,
        word_10: 0,
        word_12: rolled,
    })
}

pub fn resolve_spawn_effect_word_index(arg_0e: i16, words: &[u16], roll_1_to_count: u16) -> usize {
    if arg_0e >= 0 {
        return arg_0e as usize;
    }

    let count = spawn_group_item_count(words);
    if count == 0 {
        0
    } else {
        usize::from(roll_1_to_count.saturating_sub(1))
    }
}

pub fn update_spawned_record_roll_byte(
    record: &mut SpawnedRecord,
    variant: SpawnVariantRecord,
    roll_1_to_record_depth: u16,
) {
    let base = if variant.byte_13 == 0 {
        0x0a
    } else {
        variant.byte_13 / 10 + 2
    };

    record.byte_0a = base.wrapping_add(roll_1_to_record_depth as u8);
}

pub fn spawn_word_list_effect(
    words: &[u16],
    word_index: usize,
    table_records: &[SpawnEffectTableRecord],
    one_to_limit: impl FnMut(u16) -> u16,
) -> Option<SpawnWordListEffect> {
    let table_index = usize::from(*words.get(word_index)?);
    let table_record = *table_records.get(table_index)?;
    let rolled = roll_sum_with(
        table_record.word_0c_base,
        table_record.word_08_count,
        table_record.word_0a_limit,
        one_to_limit,
    );

    Some(SpawnWordListEffect {
        byte_0a_add: rolled as u8,
        effect: SpawnEffectSpec {
            word_08: SPAWN_EFFECT_CODE_WORD_LIST,
            word_0a: 0,
            word_0e: 0,
            word_10: 0,
            word_12: table_record.word_00,
        },
    })
}

pub fn byte_flag_spawn_effect(
    variant: SpawnVariantRecord,
    one_to_limit: impl FnMut(u16) -> u16,
) -> Option<SpawnEffectSpec> {
    if variant.word_1f_flags & SPAWN_VARIANT_FLAG_BYTE_EFFECT == 0 {
        return None;
    }

    let rolled = roll_sum_with(0, (variant.word_1f_flags & 0x00ff) as i16, 4, one_to_limit);

    Some(SpawnEffectSpec {
        word_08: SPAWN_EFFECT_CODE_BYTE_FLAG,
        word_0a: 0,
        word_0e: 0,
        word_10: 0,
        word_12: rolled,
    })
}

pub fn apply_initial_spawn_effects<F>(
    record: &mut SpawnedRecord,
    children: &mut Vec<SpawnChildRecord>,
    variant: SpawnVariantRecord,
    effect_words: &[u16],
    effect_table: &[SpawnEffectTableRecord],
    arg_0e: i16,
    mut one_to_limit: F,
) -> InitialSpawnEffectsResult
where
    F: FnMut(u16) -> u16,
{
    let mut allocated_children = 0;

    if let Some(effect) = primary_spawn_effect(variant, &mut one_to_limit) {
        prepend_spawn_child(record, children, effect);
        allocated_children += 1;
    }

    let effect_word_index = if arg_0e >= 0 {
        arg_0e as usize
    } else {
        let count = spawn_group_item_count(effect_words);
        if count == 0 {
            0
        } else {
            usize::from(one_to_limit(count as u16).saturating_sub(1))
        }
    };

    update_spawned_record_roll_byte(
        record,
        variant,
        one_to_limit(record.depth_word_08.max(0) as u16),
    );

    if let Some(word_list_effect) = spawn_word_list_effect(
        effect_words,
        effect_word_index,
        effect_table,
        &mut one_to_limit,
    ) {
        record.byte_0a = record.byte_0a.wrapping_add(word_list_effect.byte_0a_add);
        prepend_spawn_child(record, children, word_list_effect.effect);
        allocated_children += 1;
    }

    if let Some(effect) = byte_flag_spawn_effect(variant, &mut one_to_limit) {
        prepend_spawn_child(record, children, effect);
        allocated_children += 1;
    }

    if variant_preserves_default_record_flag(variant) {
        record.flags_10 |= 0x0008;
    }

    InitialSpawnEffectsResult {
        effect_word_index,
        allocated_children,
    }
}

pub const fn variant_preserves_default_record_flag(variant: SpawnVariantRecord) -> bool {
    variant.word_1f_flags & SPAWN_VARIANT_FLAG_SUPPRESSES_DEFAULT_RECORD_FLAG == 0
}

pub const fn selector_skips_remaining_spawn_effects(selector_arg_06: i16) -> bool {
    selector_arg_06 >= SPAWN_SELECTOR_SKIP_MIN && selector_arg_06 <= SPAWN_SELECTOR_SKIP_MAX
}

pub fn primary_random_spawn_effect(
    variant: SpawnVariantRecord,
    depth: i16,
    gate_roll_1_to_20: u16,
    magnitude_roll: u16,
    finalize_roll_1_to_20: u16,
) -> Option<SpawnRandomEffectPlan> {
    if variant.word_1f_flags & SPAWN_VARIANT_FLAG_PRIMARY_EFFECT == 0
        || gate_roll_1_to_20 >= SPAWN_EFFECT_GATE_ACCEPT_MAX_EXCLUSIVE
    {
        return None;
    }

    let magnitude = if depth < SPAWN_EFFECT_DEPTH_ROLL_THRESHOLD {
        0
    } else {
        magnitude_roll
    };

    Some(SpawnRandomEffectPlan {
        record_flag: SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT,
        effects: [
            Some(SpawnEffectSpec {
                word_08: SPAWN_EFFECT_CODE_PRIMARY_RANDOM,
                word_0a: 0,
                word_0e: SPAWN_EFFECT_LINK_PRIMARY_RANDOM,
                word_10: 0,
                word_12: magnitude,
            }),
            None,
        ],
        jump_to_finalization: finalize_roll_1_to_20 < SPAWN_EFFECT_FINALIZE_MAX_EXCLUSIVE,
    })
}

pub fn paired_random_spawn_effect(
    variant: SpawnVariantRecord,
    depth: i16,
    gate_roll_1_to_20: u16,
    first_roll_1_to_3: u16,
    second_roll: u16,
    finalize_roll_1_to_20: u16,
) -> Option<SpawnRandomEffectPlan> {
    if variant.word_1d_flags & SPAWN_VARIANT_WORD_1D_FLAG_PAIRED_RANDOM_EFFECT == 0
        || gate_roll_1_to_20 >= SPAWN_EFFECT_GATE_ACCEPT_MAX_EXCLUSIVE
    {
        return None;
    }

    let (first_magnitude, second_magnitude) = if depth < SPAWN_EFFECT_DEPTH_ROLL_THRESHOLD {
        (0, 0)
    } else {
        (
            first_roll_1_to_3.wrapping_add((depth / 3) as u16),
            second_roll,
        )
    };

    Some(SpawnRandomEffectPlan {
        record_flag: SPAWN_RECORD_FLAG_PAIRED_RANDOM_EFFECT,
        effects: [
            Some(SpawnEffectSpec {
                word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_A,
                word_0a: 0,
                word_0e: SPAWN_EFFECT_LINK_PAIR_RANDOM_A,
                word_10: 0,
                word_12: first_magnitude,
            }),
            Some(SpawnEffectSpec {
                word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_B,
                word_0a: 0,
                word_0e: SPAWN_EFFECT_LINK_PAIR_RANDOM_B,
                word_10: 0,
                word_12: second_magnitude,
            }),
        ],
        jump_to_finalization: finalize_roll_1_to_20 < SPAWN_EFFECT_FINALIZE_MAX_EXCLUSIVE,
    })
}

pub fn apply_random_spawn_effects<F>(
    record: &mut SpawnedRecord,
    children: &mut Vec<SpawnChildRecord>,
    variant: SpawnVariantRecord,
    selector_arg_06: i16,
    depth: i16,
    mut one_to_limit: F,
) -> RandomSpawnEffectsResult
where
    F: FnMut(u16) -> u16,
{
    if selector_skips_remaining_spawn_effects(selector_arg_06) {
        return RandomSpawnEffectsResult {
            allocated_children: 0,
            jump_to_finalization: false,
            skipped_by_selector: true,
        };
    }

    let mut allocated_children = 0;

    if variant.word_1f_flags & SPAWN_VARIANT_FLAG_PRIMARY_EFFECT != 0
        && one_to_limit(SPAWN_EFFECT_GATE_ROLL_LIMIT) < SPAWN_EFFECT_GATE_ACCEPT_MAX_EXCLUSIVE
    {
        record.flags_10 |= SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT;
        let magnitude = if depth < SPAWN_EFFECT_DEPTH_ROLL_THRESHOLD {
            0
        } else {
            one_to_limit((depth / 4) as u16)
        };
        prepend_spawn_child(
            record,
            children,
            SpawnEffectSpec {
                word_08: SPAWN_EFFECT_CODE_PRIMARY_RANDOM,
                word_0a: 0,
                word_0e: SPAWN_EFFECT_LINK_PRIMARY_RANDOM,
                word_10: 0,
                word_12: magnitude,
            },
        );
        allocated_children += 1;

        if one_to_limit(SPAWN_EFFECT_GATE_ROLL_LIMIT) < SPAWN_EFFECT_FINALIZE_MAX_EXCLUSIVE {
            return RandomSpawnEffectsResult {
                allocated_children,
                jump_to_finalization: true,
                skipped_by_selector: false,
            };
        }
    }

    if variant.word_1d_flags & SPAWN_VARIANT_WORD_1D_FLAG_PAIRED_RANDOM_EFFECT != 0
        && one_to_limit(SPAWN_EFFECT_GATE_ROLL_LIMIT) < SPAWN_EFFECT_GATE_ACCEPT_MAX_EXCLUSIVE
    {
        record.flags_10 |= SPAWN_RECORD_FLAG_PAIRED_RANDOM_EFFECT;
        let (first_magnitude, second_magnitude) = if depth < SPAWN_EFFECT_DEPTH_ROLL_THRESHOLD {
            (0, 0)
        } else {
            (
                one_to_limit(3).wrapping_add((depth / 3) as u16),
                one_to_limit((depth / 3) as u16),
            )
        };

        prepend_spawn_child(
            record,
            children,
            SpawnEffectSpec {
                word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_A,
                word_0a: 0,
                word_0e: SPAWN_EFFECT_LINK_PAIR_RANDOM_A,
                word_10: 0,
                word_12: first_magnitude,
            },
        );
        prepend_spawn_child(
            record,
            children,
            SpawnEffectSpec {
                word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_B,
                word_0a: 0,
                word_0e: SPAWN_EFFECT_LINK_PAIR_RANDOM_B,
                word_10: 0,
                word_12: second_magnitude,
            },
        );
        allocated_children += 2;

        if one_to_limit(SPAWN_EFFECT_GATE_ROLL_LIMIT) < SPAWN_EFFECT_FINALIZE_MAX_EXCLUSIVE {
            return RandomSpawnEffectsResult {
                allocated_children,
                jump_to_finalization: true,
                skipped_by_selector: false,
            };
        }
    }

    RandomSpawnEffectsResult {
        allocated_children,
        jump_to_finalization: false,
        skipped_by_selector: false,
    }
}

pub fn spawn_group_item_count(words: &[u16]) -> usize {
    let mut index = 0;
    let mut count = 0;

    while words.get(index).copied().unwrap_or(0) != 0 {
        while words.get(index).copied().unwrap_or(0) != 0 {
            count += 1;
            index += 1;
        }

        index += 1;
    }

    count
}

pub fn spawn_child_group_count_for_depth(
    words: &[u16],
    definitions: &[SpawnChildDefinition],
    depth: i16,
) -> usize {
    let mut index = 0;
    let mut count = 0;

    while let Some(first_word) = words.get(index).copied().filter(|word| *word != 0) {
        let Some(definition) = definitions.get(first_word as usize) else {
            break;
        };

        if definition.minimum_depth_word_06 > depth {
            break;
        }

        count += 1;

        while words.get(index).copied().unwrap_or(0) != 0 {
            index += 1;
        }

        index += 1;
    }

    count
}

pub fn spawn_child_group_word_index(words: &[u16], one_based_group: u16) -> usize {
    if one_based_group == 0 {
        return 0;
    }

    let mut index = 0;
    let mut group = 1;

    while words.get(index).copied().unwrap_or(0) != 0 {
        if group == one_based_group {
            return index;
        }

        while words.get(index).copied().unwrap_or(0) != 0 {
            index += 1;
        }

        group += 1;
        index += 1;
    }

    0
}

pub fn resolve_spawn_child_group_word_index(
    arg_10: i16,
    words: &[u16],
    definitions: &[SpawnChildDefinition],
    depth: i16,
    roll_1_to_count: u16,
) -> Option<usize> {
    if arg_10 >= 0 {
        return Some(arg_10 as usize);
    }

    let count = spawn_child_group_count_for_depth(words, definitions, depth);
    if count == 0 {
        None
    } else {
        Some(spawn_child_group_word_index(words, roll_1_to_count))
    }
}

pub fn spawn_descriptor_child_spec(
    descriptor: SpawnDescriptorRecord,
    depth: i16,
    high_bit_extra_word_10: u16,
) -> SpawnDescriptorChildSpec {
    let high_bit_set = descriptor.word_00 & SPAWN_DESCRIPTOR_HIGH_BIT != 0;
    let word_12 = if high_bit_set {
        depth as u16
    } else {
        descriptor.word_06
    };
    let word_10 = if high_bit_set {
        high_bit_extra_word_10
    } else {
        0
    };
    let next_descriptor_index =
        (descriptor.word_08_next != 0).then_some(descriptor.word_08_next as usize);

    SpawnDescriptorChildSpec {
        word_08: descriptor.word_00,
        word_0a: descriptor.word_02,
        word_0e: descriptor.word_04,
        word_10,
        word_12,
        append_flag: if next_descriptor_index.is_some() {
            SPAWN_DESCRIPTOR_APPEND_CONTINUES_FLAG
        } else {
            0
        },
        next_descriptor_index,
    }
}

impl SpawnDescriptorChildSpec {
    pub const fn effect(self) -> SpawnEffectSpec {
        SpawnEffectSpec {
            word_08: self.word_08,
            word_0a: self.word_0a,
            word_0e: self.word_0e,
            word_10: self.word_10,
            word_12: self.word_12,
        }
    }
}

pub const fn spawn_descriptor_status_effect_spec(
    descriptor: SpawnDescriptorRecord,
    magnitude_word_12: u16,
    high_bit_callback_selector: u16,
    high_bit_status_word_10: u16,
) -> SpawnEffectSpec {
    let high_bit_set = descriptor.word_00 & SPAWN_DESCRIPTOR_HIGH_BIT != 0;
    let word_0a = if descriptor.word_02 != 0 {
        descriptor.word_02
    } else if high_bit_set {
        high_bit_callback_selector
    } else {
        0
    };
    let word_10 = if high_bit_set {
        high_bit_status_word_10
    } else {
        0
    };

    SpawnEffectSpec {
        word_08: descriptor.word_00,
        word_0a,
        word_0e: descriptor.word_04,
        word_10,
        word_12: magnitude_word_12,
    }
}

pub fn prepend_spawn_descriptor_status_effect(
    parent: &mut SpawnedRecord,
    children: &mut Vec<SpawnChildRecord>,
    descriptor: SpawnDescriptorRecord,
    magnitude_word_12: u16,
    high_bit_callback_selector: u16,
    high_bit_status_word_10: u16,
) -> usize {
    let effect = spawn_descriptor_status_effect_spec(
        descriptor,
        magnitude_word_12,
        high_bit_callback_selector,
        high_bit_status_word_10,
    );

    prepend_spawn_child(parent, children, effect)
}

pub const fn encounter_group_leader_effect_spec(
    leader_power_level_byte_28: u8,
    callback_selector_word_0a: u16,
    status_word_10: u16,
) -> SpawnEffectSpec {
    SpawnEffectSpec {
        word_08: ENCOUNTER_GROUP_LEADER_EFFECT_KIND,
        word_0a: callback_selector_word_0a,
        word_0e: ENCOUNTER_GROUP_LEADER_EFFECT_CODE,
        word_10: status_word_10,
        word_12: leader_power_level_byte_28 as u16,
    }
}

pub fn attach_encounter_group_leader_effect(
    parent: &mut SpawnedRecord,
    children: &mut Vec<SpawnChildRecord>,
    leader_power_level_byte_28: u8,
    callback_selector_word_0a: u16,
    status_word_10: u16,
) -> EncounterGroupLeaderEffectOutcome {
    let child_effect = encounter_group_leader_effect_spec(
        leader_power_level_byte_28,
        callback_selector_word_0a,
        status_word_10,
    );
    let child_index = prepend_spawn_child(parent, children, child_effect);

    EncounterGroupLeaderEffectOutcome {
        child_index,
        child_effect,
        control_reset: SpawnControlResetPlan {
            control_mode: ENCOUNTER_GROUP_LEADER_CONTROL_MODE,
        },
        dos_return: 0,
    }
}

pub fn allocate_spawn_descriptor_children<F>(
    parent: &mut SpawnedRecord,
    children: &mut Vec<SpawnChildRecord>,
    group_words: &[u16],
    start_word_index: usize,
    descriptors: &[SpawnDescriptorRecord],
    depth: i16,
    mut high_bit_extra_word_10: F,
) -> Option<SpawnDescriptorChildrenAllocationResult>
where
    F: FnMut(usize) -> Option<u16>,
{
    let mut group_word_index = start_word_index;
    let mut allocated_children = 0;

    while let Some(descriptor_word) = group_words
        .get(group_word_index)
        .copied()
        .filter(|word| *word != 0)
    {
        let mut descriptor_index = descriptor_word as usize;

        loop {
            let descriptor = *descriptors.get(descriptor_index)?;
            let high_bit_extra = if descriptor.word_00 & SPAWN_DESCRIPTOR_HIGH_BIT != 0 {
                high_bit_extra_word_10(usize::from(
                    descriptor.word_00 & SPAWN_DESCRIPTOR_INDEX_MASK,
                ))?
            } else {
                0
            };
            let spec = spawn_descriptor_child_spec(descriptor, depth, high_bit_extra);
            let child_index = allocate_detached_spawn_child(children, spec.effect());
            if !append_spawn_child(
                &mut parent.child_head,
                children.as_mut_slice(),
                child_index,
                spec.append_flag,
            ) {
                return None;
            }
            allocated_children += 1;

            let Some(next_descriptor_index) = spec.next_descriptor_index else {
                break;
            };
            descriptor_index = next_descriptor_index;
        }

        group_word_index += 1;
    }

    Some(SpawnDescriptorChildrenAllocationResult {
        allocated_children,
        terminal_group_word_index: group_word_index,
    })
}

pub fn spawn_adventure_object_effects<F, H>(
    records: &mut Vec<SpawnedRecord>,
    record_head: &mut Option<usize>,
    children: &mut Vec<SpawnChildRecord>,
    selection: SpawnTableSelection,
    variant: SpawnVariantRecord,
    args: AdventureObjectSpawnArgs,
    tables: AdventureObjectSpawnTables<'_>,
    mut one_to_limit: F,
    mut high_bit_extra_word_10: H,
) -> Option<AdventureObjectSpawnEffectsOutcome>
where
    F: FnMut(u16) -> u16,
    H: FnMut(usize) -> Option<u16>,
{
    let record = initialize_spawned_record(args.family_selector_arg_06, selection, variant);
    let record_index = insert_spawned_record_after_head(records, record_head, record);

    let initial_effects = {
        let record = records.get_mut(record_index)?;
        apply_initial_spawn_effects(
            record,
            children,
            variant,
            tables.effect_words,
            tables.effect_table,
            args.effect_word_arg_0e,
            &mut one_to_limit,
        )
    };

    let random_effects = {
        let record = records.get_mut(record_index)?;
        apply_random_spawn_effects(
            record,
            children,
            variant,
            args.family_selector_arg_06,
            selection.effective_depth,
            &mut one_to_limit,
        )
    };

    let descriptor_effects = if random_effects.skipped_by_selector {
        AdventureObjectDescriptorOutcome::SkippedBySelector
    } else if random_effects.jump_to_finalization {
        AdventureObjectDescriptorOutcome::SkippedByRandomFinalizationJump
    } else {
        let child_group_word_index = if args.child_group_arg_10 >= 0 {
            Some(args.child_group_arg_10 as usize)
        } else {
            let count = spawn_child_group_count_for_depth(
                tables.child_group_words,
                tables.child_definitions,
                selection.effective_depth,
            );
            if count == 0 {
                None
            } else {
                Some(spawn_child_group_word_index(
                    tables.child_group_words,
                    one_to_limit(count as u16),
                ))
            }
        };

        match child_group_word_index {
            Some(word_index) => {
                let record = records.get_mut(record_index)?;
                let allocation = allocate_spawn_descriptor_children(
                    record,
                    children,
                    tables.child_group_words,
                    word_index,
                    tables.descriptors,
                    selection.effective_depth,
                    &mut high_bit_extra_word_10,
                )?;
                AdventureObjectDescriptorOutcome::Allocated(allocation)
            }
            None => AdventureObjectDescriptorOutcome::NoEligibleGroup,
        }
    };

    let (record_flags, child_head) = {
        let record = records.get(record_index)?;
        (record.flags_10, record.child_head)
    };
    finalize_spawn_random_effect_signs(record_flags, child_head, children);

    Some(AdventureObjectSpawnEffectsOutcome {
        record_index,
        initial_effects,
        random_effects,
        descriptor_effects,
    })
}

pub fn spawn_adventure_object<F, H>(
    records: &mut Vec<SpawnedRecord>,
    record_head: &mut Option<usize>,
    children: &mut Vec<SpawnChildRecord>,
    categories: &[SpawnCategoryRecord<'_>],
    request: AdventureObjectSpawnRequest,
    tables: AdventureObjectSpawnTables<'_>,
    one_to_limit: F,
    high_bit_extra_word_10: H,
) -> Option<AdventureObjectSpawnOutcome>
where
    F: FnMut(u16) -> u16,
    H: FnMut(usize) -> Option<u16>,
{
    let shared_tables = tables.shared_tables();
    let variant_word_lists = tables.variant_word_lists();
    spawn_adventure_object_with_variant_word_lists(
        records,
        record_head,
        children,
        categories,
        request,
        shared_tables,
        move |_, _| variant_word_lists,
        one_to_limit,
        high_bit_extra_word_10,
    )
}

pub fn spawn_adventure_object_with_variant_word_lists<'a, F, H, R>(
    records: &mut Vec<SpawnedRecord>,
    record_head: &mut Option<usize>,
    children: &mut Vec<SpawnChildRecord>,
    categories: &[SpawnCategoryRecord<'_>],
    request: AdventureObjectSpawnRequest,
    shared_tables: AdventureObjectSharedSpawnTables<'a>,
    mut variant_word_lists_for_selection: R,
    mut one_to_limit: F,
    mut high_bit_extra_word_10: H,
) -> Option<AdventureObjectSpawnOutcome>
where
    F: FnMut(u16) -> u16,
    H: FnMut(usize) -> Option<u16>,
    R: FnMut(SpawnTableSelection, SpawnVariantRecord) -> AdventureObjectVariantWordLists<'a>,
{
    let (selection, variant) =
        select_adventure_object_spawn_variant(categories, request, &mut one_to_limit)?;
    let variant_word_lists = variant_word_lists_for_selection(selection, variant);

    let effects = spawn_adventure_object_effects(
        records,
        record_head,
        children,
        selection,
        variant,
        AdventureObjectSpawnArgs {
            family_selector_arg_06: request.family_selector_arg_06,
            effect_word_arg_0e: request.effect_word_arg_0e,
            child_group_arg_10: request.child_group_arg_10,
        },
        AdventureObjectSpawnTables {
            effect_words: variant_word_lists.effect_words,
            effect_table: shared_tables.effect_table,
            child_group_words: variant_word_lists.child_group_words,
            child_definitions: shared_tables.child_definitions,
            descriptors: shared_tables.descriptors,
        },
        &mut one_to_limit,
        &mut high_bit_extra_word_10,
    )?;

    Some(AdventureObjectSpawnOutcome { selection, effects })
}

fn select_adventure_object_spawn_variant<F>(
    categories: &[SpawnCategoryRecord<'_>],
    request: AdventureObjectSpawnRequest,
    one_to_limit: &mut F,
) -> Option<(SpawnTableSelection, SpawnVariantRecord)>
where
    F: FnMut(u16) -> u16,
{
    let effective_depth = clamp_spawn_depth(request.depth_arg_0c);

    let category_index = if request.category_index_arg_08 == SPAWN_AUTO_INDEX {
        let category_count = spawn_category_count(categories);
        if category_count == 0 {
            return None;
        }

        let index = usize::from(one_to_limit(category_count as u16).saturating_sub(1));
        if index >= category_count {
            return None;
        }
        index
    } else {
        nonnegative_index(request.category_index_arg_08)?
    };

    let category = categories.get(category_index)?;
    if category.sentinel_byte_00 == 0 {
        return None;
    }

    let variant_index = if request.variant_index_arg_0a < 0 {
        let variant_count = spawn_variant_count_for_depth(
            category.variants_05,
            category.variant_limit_word_09,
            effective_depth,
        );
        if variant_count < 1 {
            return None;
        }

        let index = usize::from(one_to_limit(variant_count as u16).saturating_sub(1));
        if index >= variant_count {
            return None;
        }
        index
    } else {
        nonnegative_index(request.variant_index_arg_0a)?
    };

    let variant = *category.variants_05.get(variant_index)?;
    let selection = SpawnTableSelection {
        effective_depth,
        category_index,
        variant_index,
    };
    Some((selection, variant))
}

pub fn next_spawn_descriptor_group_word_index(
    words: &[u16],
    current_index: usize,
) -> Option<usize> {
    let next_index = current_index.checked_add(1)?;
    (words.get(next_index).copied().unwrap_or(0) != 0).then_some(next_index)
}

pub fn finalize_spawn_random_effect_signs(
    record_flags: u16,
    child_head: Option<usize>,
    children: &mut [SpawnChildRecord],
) {
    if find_first_spawn_child_by_effect_kind(
        children,
        child_head,
        SPAWN_EFFECT_CODE_RANDOM_SIGN_MARKER,
    )
    .is_none()
    {
        return;
    }

    if record_flags & SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT != 0 {
        negate_first_spawn_child_magnitude(children, child_head, SPAWN_EFFECT_CODE_PRIMARY_RANDOM);
    } else if record_flags & SPAWN_RECORD_FLAG_PAIRED_RANDOM_EFFECT != 0 {
        negate_first_spawn_child_magnitude(children, child_head, SPAWN_EFFECT_CODE_PAIR_RANDOM_A);
        negate_first_spawn_child_magnitude(children, child_head, SPAWN_EFFECT_CODE_PAIR_RANDOM_B);
    }
}

fn nonnegative_index(value: i16) -> Option<usize> {
    usize::try_from(value).ok()
}

fn spawn_child_from_effect(effect: SpawnEffectSpec) -> SpawnChildRecord {
    SpawnChildRecord {
        next: None,
        previous: None,
        word_08: effect.word_08,
        word_0a: effect.word_0a,
        word_0c: 0,
        word_0e: effect.word_0e,
        word_10: effect.word_10,
        word_12: effect.word_12,
    }
}

fn find_first_spawn_child_by_effect_kind(
    children: &[SpawnChildRecord],
    mut cursor: Option<usize>,
    word_08: u16,
) -> Option<usize> {
    while let Some(index) = cursor {
        let child = children.get(index)?;
        if child.word_08 == word_08 {
            return Some(index);
        }

        cursor = child.next;
    }

    None
}

fn negate_first_spawn_child_magnitude(
    children: &mut [SpawnChildRecord],
    child_head: Option<usize>,
    word_08: u16,
) {
    if let Some(index) = find_first_spawn_child_by_effect_kind(children, child_head, word_08) {
        children[index].word_12 = 0u16.wrapping_sub(children[index].word_12);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const VARIANTS: [SpawnVariantRecord; 4] = [
        SpawnVariantRecord {
            word_04_count: 0,
            word_06_limit: 0,
            word_08_base: 0,
            minimum_depth_byte_12: 1,
            byte_13: 0,
            byte_14: 0,
            word_1d_flags: 0,
            word_1f_flags: 0,
        },
        SpawnVariantRecord {
            word_04_count: 0,
            word_06_limit: 0,
            word_08_base: 0,
            minimum_depth_byte_12: 5,
            byte_13: 0,
            byte_14: 0,
            word_1d_flags: 0,
            word_1f_flags: 0,
        },
        SpawnVariantRecord {
            word_04_count: 0,
            word_06_limit: 0,
            word_08_base: 0,
            minimum_depth_byte_12: 10,
            byte_13: 0,
            byte_14: 0,
            word_1d_flags: 0,
            word_1f_flags: 0,
        },
        SpawnVariantRecord {
            word_04_count: 0,
            word_06_limit: 0,
            word_08_base: 0,
            minimum_depth_byte_12: 2,
            byte_13: 0,
            byte_14: 0,
            word_1d_flags: 0,
            word_1f_flags: 0,
        },
    ];

    fn empty_adventure_object_spawn_tables<'a>() -> AdventureObjectSpawnTables<'a> {
        AdventureObjectSpawnTables {
            effect_words: &[],
            effect_table: &[],
            child_group_words: &[],
            child_definitions: &[],
            descriptors: &[],
        }
    }

    #[test]
    fn clamp_spawn_depth_matches_original_entry() {
        assert_eq!(clamp_spawn_depth(-5), 1);
        assert_eq!(clamp_spawn_depth(0), 1);
        assert_eq!(clamp_spawn_depth(1), 1);
        assert_eq!(clamp_spawn_depth(0x1e), 0x1e);
        assert_eq!(clamp_spawn_depth(0x1f), 0x1e);
    }

    #[test]
    fn spawn_category_count_matches_original_sentinel_scan() {
        let categories = [
            SpawnCategoryRecord {
                sentinel_byte_00: 1,
                variants_05: &VARIANTS,
                variant_limit_word_09: 4,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 2,
                variants_05: &VARIANTS,
                variant_limit_word_09: 4,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 0,
                variants_05: &VARIANTS,
                variant_limit_word_09: 4,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 3,
                variants_05: &VARIANTS,
                variant_limit_word_09: 4,
            },
        ];

        assert_eq!(spawn_category_count(&categories), 2);
        assert_eq!(spawn_category_count(&categories[2..]), 0);
    }

    #[test]
    fn count_spawn_word_list_matches_0e259() {
        assert_eq!(count_spawn_word_list(&[]), 0);
        assert_eq!(count_spawn_word_list(&[0]), 0);
        assert_eq!(count_spawn_word_list(&[1, 2, 0, 3, 0]), 3);
        assert_eq!(count_spawn_word_list(&[5, 0, 0]), 1);
        assert_eq!(count_spawn_word_list(&[1, 2, 3]), 3);
    }

    #[test]
    fn spawn_variant_count_for_depth_matches_original_limit_and_threshold() {
        assert_eq!(spawn_variant_count_for_depth(&VARIANTS, 4, 0), 0);
        assert_eq!(spawn_variant_count_for_depth(&VARIANTS, 4, 1), 1);
        assert_eq!(spawn_variant_count_for_depth(&VARIANTS, 4, 5), 2);
        assert_eq!(spawn_variant_count_for_depth(&VARIANTS, 2, 20), 2);
        assert_eq!(spawn_variant_count_for_depth(&VARIANTS, 9, 20), 4);
    }

    #[test]
    fn encounter_actor_variant_count_for_depth_matches_original_limit_and_threshold() {
        let variants = [
            EncounterActorVariantRecord {
                minimum_depth_byte_15: 1,
            },
            EncounterActorVariantRecord {
                minimum_depth_byte_15: 4,
            },
            EncounterActorVariantRecord {
                minimum_depth_byte_15: 9,
            },
            EncounterActorVariantRecord {
                minimum_depth_byte_15: 2,
            },
        ];

        assert_eq!(encounter_actor_variant_count_for_depth(&variants, 4, 0), 0);
        assert_eq!(encounter_actor_variant_count_for_depth(&variants, 4, 1), 1);
        assert_eq!(encounter_actor_variant_count_for_depth(&variants, 4, 4), 2);
        assert_eq!(encounter_actor_variant_count_for_depth(&variants, 2, 20), 2);
        assert_eq!(encounter_actor_variant_count_for_depth(&variants, 9, 20), 4);
    }

    #[test]
    fn encounter_actor_subtype_count_for_depth_matches_original_zero_terminated_depth_scan() {
        let subtype_records = [
            EncounterActorSubtypeRecord {
                minimum_depth_byte_04: 0,
            },
            EncounterActorSubtypeRecord {
                minimum_depth_byte_04: 1,
            },
            EncounterActorSubtypeRecord {
                minimum_depth_byte_04: 5,
            },
            EncounterActorSubtypeRecord {
                minimum_depth_byte_04: 10,
            },
            EncounterActorSubtypeRecord {
                minimum_depth_byte_04: 2,
            },
        ];
        let subtype_indices = [1, 2, 3, 4, 0, 1];

        assert_eq!(
            encounter_actor_subtype_count_for_depth(&subtype_indices, &subtype_records, 0),
            0
        );
        assert_eq!(
            encounter_actor_subtype_count_for_depth(&subtype_indices, &subtype_records, 1),
            1
        );
        assert_eq!(
            encounter_actor_subtype_count_for_depth(&subtype_indices, &subtype_records, 5),
            2
        );
        assert_eq!(
            encounter_actor_subtype_count_for_depth(&subtype_indices, &subtype_records, 30),
            4
        );
        assert_eq!(
            encounter_actor_subtype_count_for_depth(&[0, 1], &subtype_records, 30),
            0
        );
    }

    #[test]
    fn encounter_actor_subtype_count_for_depth_stops_at_missing_safe_rust_definition() {
        let subtype_records = [
            EncounterActorSubtypeRecord {
                minimum_depth_byte_04: 0,
            },
            EncounterActorSubtypeRecord {
                minimum_depth_byte_04: 1,
            },
        ];

        assert_eq!(
            encounter_actor_subtype_count_for_depth(&[1, 7, 0], &subtype_records, 30),
            1
        );
    }

    #[test]
    fn encounter_actor_generation_attempt_limit_matches_original_depth_formula() {
        assert_eq!(encounter_actor_generation_attempt_limit(1, false), 10);
        assert_eq!(encounter_actor_generation_attempt_limit(11, false), 30);
        assert_eq!(encounter_actor_generation_attempt_limit(12, false), 30);
        assert_eq!(encounter_actor_generation_attempt_limit(30, false), 30);

        assert_eq!(encounter_actor_generation_attempt_limit(6, true), 20);
        assert_eq!(encounter_actor_generation_attempt_limit(7, true), 20);
        assert_eq!(encounter_actor_generation_attempt_limit(30, true), 20);

        assert_eq!(encounter_actor_generation_attempt_limit(-5, false), -2);
    }

    #[test]
    fn plan_encounter_actor_generation_setup_matches_0fd1e_prologue() {
        let setup = plan_encounter_actor_generation_setup(5, 0, false, |_| 1);
        assert_eq!(setup.seed_budget, 0x12); // 5*2+8
        assert_eq!(setup.attempt_limit, 0x12);
        assert!(setup.initial_kind.is_none());

        let famine = plan_encounter_actor_generation_setup(20, 0, true, |_| 1);
        assert_eq!(famine.seed_budget, 0x14); // 20*2+8=0x30 → 0x1e → famine 0x14
        assert_eq!(famine.attempt_limit, 0x14);

        let mut rolls = [2u16, 7].into_iter();
        let with_kind = plan_encounter_actor_generation_setup(5, 1, false, |_| {
            rolls.next().unwrap_or(7)
        });
        assert!(with_kind.initial_kind.is_some());
        assert_eq!(with_kind.initial_kind.unwrap().actor_kind, 6); // 7-1
    }

    #[test]
    fn roll_encounter_actor_kind_matches_original_zero_based_roll() {
        let mut limits = Vec::new();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            0x16
        };

        assert_eq!(roll_encounter_actor_kind(&mut one_to_limit), 0x15);
        assert_eq!(limits, [ENCOUNTER_ACTOR_KIND_ROLL_LIMIT]);
    }

    #[test]
    fn roll_initial_encounter_actor_kind_rejects_reserved_kinds() {
        let mut limits = Vec::new();
        let mut rolls = [2, 0x12, 7].into_iter();

        let outcome = roll_initial_encounter_actor_kind_excluding_reserved(|limit| {
            limits.push(limit);
            rolls.next().unwrap()
        });

        assert_eq!(
            outcome,
            EncounterActorKindRollOutcome {
                actor_kind: 6,
                rejected_reserved_actor_kinds: vec![
                    ENCOUNTER_INITIAL_ACTOR_KIND_EXCLUDED_A,
                    ENCOUNTER_INITIAL_ACTOR_KIND_EXCLUDED_B,
                ],
            }
        );
        assert_eq!(
            limits,
            [
                ENCOUNTER_ACTOR_KIND_ROLL_LIMIT,
                ENCOUNTER_ACTOR_KIND_ROLL_LIMIT,
                ENCOUNTER_ACTOR_KIND_ROLL_LIMIT,
            ]
        );
    }

    #[test]
    fn roll_initial_encounter_actor_kind_accepts_nonreserved_kind() {
        let outcome = roll_initial_encounter_actor_kind_excluding_reserved(|limit| {
            assert_eq!(limit, ENCOUNTER_ACTOR_KIND_ROLL_LIMIT);
            1
        });

        assert_eq!(
            outcome,
            EncounterActorKindRollOutcome {
                actor_kind: 0,
                rejected_reserved_actor_kinds: Vec::new(),
            }
        );
    }

    #[test]
    fn encounter_actor_depth_bucket_matches_original_signed_division() {
        assert_eq!(encounter_actor_depth_bucket(1), 1);
        assert_eq!(encounter_actor_depth_bucket(2), 1);
        assert_eq!(encounter_actor_depth_bucket(3), 2);
        assert_eq!(encounter_actor_depth_bucket(30), 11);
        assert_eq!(encounter_actor_depth_bucket(-5), 0);
    }

    #[test]
    fn resolve_encounter_actor_power_depth_matches_allocator_default_and_cap() {
        assert_eq!(resolve_encounter_actor_power_depth(12, 90), 12);
        assert_eq!(resolve_encounter_actor_power_depth(31, 90), 30);
        assert_eq!(resolve_encounter_actor_power_depth(0, 90), 30);
        assert_eq!(resolve_encounter_actor_power_depth(-1, 9), 4);
        assert_eq!(resolve_encounter_actor_power_depth(-5, -5), 0);
    }

    #[test]
    fn resolve_encounter_actor_allocation_request_rolls_auto_kind_and_variant() {
        let mut limits = Vec::new();
        let mut rolls = [6, 3].into_iter();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            rolls.next().unwrap()
        };
        let mut count_calls = Vec::new();
        let mut eligible_variant_count = |actor_kind, power_depth| {
            count_calls.push((actor_kind, power_depth));
            5
        };

        assert_eq!(
            resolve_encounter_actor_allocation_request(
                EncounterActorSpawnRequest {
                    actor_kind: -1,
                    variant_index: -1,
                    subtype_index: ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX,
                    power_depth: 0,
                },
                90,
                &mut one_to_limit,
                &mut eligible_variant_count,
            ),
            Ok(EncounterActorAllocationResolution {
                request: EncounterActorSpawnRequest {
                    actor_kind: 5,
                    variant_index: 2,
                    subtype_index: ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX,
                    power_depth: ENCOUNTER_ACTOR_POWER_DEPTH_MAX,
                },
                defaulted_power_depth_from_current_dungeon_depth: true,
                capped_power_depth: true,
                rolled_actor_kind: Some(5),
                eligible_variant_count: Some(5),
                rolled_variant_index: Some(2),
            })
        );
        assert_eq!(limits, [ENCOUNTER_ACTOR_KIND_ROLL_LIMIT, 5]);
        assert_eq!(count_calls, [(5, ENCOUNTER_ACTOR_POWER_DEPTH_MAX)]);
    }

    #[test]
    fn resolve_encounter_actor_allocation_request_preserves_explicit_kind_variant_and_subtype() {
        let mut no_rng = |_| -> u16 { panic!("explicit allocator request should not roll") };
        let mut no_count =
            |_, _| -> usize { panic!("explicit allocator request should not count variants") };

        assert_eq!(
            resolve_encounter_actor_allocation_request(
                EncounterActorSpawnRequest {
                    actor_kind: 4,
                    variant_index: 2,
                    subtype_index: 9,
                    power_depth: 35,
                },
                12,
                &mut no_rng,
                &mut no_count,
            ),
            Ok(EncounterActorAllocationResolution {
                request: EncounterActorSpawnRequest {
                    actor_kind: 4,
                    variant_index: 2,
                    subtype_index: 9,
                    power_depth: ENCOUNTER_ACTOR_POWER_DEPTH_MAX,
                },
                defaulted_power_depth_from_current_dungeon_depth: false,
                capped_power_depth: true,
                rolled_actor_kind: None,
                eligible_variant_count: None,
                rolled_variant_index: None,
            })
        );
    }

    #[test]
    fn resolve_encounter_actor_allocation_request_returns_null_when_no_variant_is_eligible() {
        let mut no_rng = |_| -> u16 { panic!("zero eligible variants should not roll variant") };
        let mut count_calls = Vec::new();
        let mut eligible_variant_count = |actor_kind, power_depth| {
            count_calls.push((actor_kind, power_depth));
            0
        };

        assert_eq!(
            resolve_encounter_actor_allocation_request(
                EncounterActorSpawnRequest {
                    actor_kind: 4,
                    variant_index: -1,
                    subtype_index: ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX,
                    power_depth: 12,
                },
                90,
                &mut no_rng,
                &mut eligible_variant_count,
            ),
            Err(EncounterActorAllocationResolutionError::NoEligibleVariant)
        );
        assert_eq!(count_calls, [(4, 12)]);
    }

    #[test]
    fn encounter_actor_allocation_clone_count_decodes_definition_flag_bits() {
        assert_eq!(encounter_actor_allocation_clone_count(0x0000), 1);
        assert_eq!(encounter_actor_allocation_clone_count(0x0400), 2);
        assert_eq!(encounter_actor_allocation_clone_count(0x0800), 3);
        assert_eq!(encounter_actor_allocation_clone_count(0x0c00), 4);
        assert_eq!(encounter_actor_allocation_clone_count(0xf3ff), 1);
    }

    #[test]
    fn insert_allocated_encounter_actor_after_chain_head_initializes_first_actor() {
        let mut chain = [EncounterActorAllocationChainNode {
            next: Some(99),
            previous: Some(99),
        }];
        let mut head = None;

        assert_eq!(
            insert_allocated_encounter_actor_after_chain_head(&mut chain, &mut head, 0),
            Some(EncounterActorAllocationChainInsertion {
                chain_head: 0,
                inserted_actor: 0,
                old_head_next: None,
                inserted_actor_became_head: true,
                updated_old_head_next_previous: false,
            })
        );
        assert_eq!(head, Some(0));
        assert_eq!(chain[0], EncounterActorAllocationChainNode::default());
    }

    #[test]
    fn insert_allocated_encounter_actor_after_chain_head_splices_after_existing_head() {
        let mut chain = [
            EncounterActorAllocationChainNode {
                next: Some(1),
                previous: None,
            },
            EncounterActorAllocationChainNode {
                next: None,
                previous: Some(0),
            },
            EncounterActorAllocationChainNode::default(),
        ];
        let mut head = Some(0);

        assert_eq!(
            insert_allocated_encounter_actor_after_chain_head(&mut chain, &mut head, 2),
            Some(EncounterActorAllocationChainInsertion {
                chain_head: 0,
                inserted_actor: 2,
                old_head_next: Some(1),
                inserted_actor_became_head: false,
                updated_old_head_next_previous: true,
            })
        );
        assert_eq!(head, Some(0));
        assert_eq!(chain[0].next, Some(2));
        assert_eq!(
            chain[2],
            EncounterActorAllocationChainNode {
                next: Some(1),
                previous: Some(0),
            }
        );
        assert_eq!(chain[1].previous, Some(2));
    }

    #[test]
    fn insert_allocated_encounter_actor_after_chain_head_ignores_invalid_old_next_safely() {
        let mut chain = [
            EncounterActorAllocationChainNode {
                next: Some(9),
                previous: None,
            },
            EncounterActorAllocationChainNode::default(),
        ];
        let mut head = Some(0);

        assert_eq!(
            insert_allocated_encounter_actor_after_chain_head(&mut chain, &mut head, 1),
            Some(EncounterActorAllocationChainInsertion {
                chain_head: 0,
                inserted_actor: 1,
                old_head_next: Some(9),
                inserted_actor_became_head: false,
                updated_old_head_next_previous: false,
            })
        );
        assert_eq!(chain[0].next, Some(1));
        assert_eq!(
            chain[1],
            EncounterActorAllocationChainNode {
                next: Some(9),
                previous: Some(0),
            }
        );
        let mut invalid_head = Some(9);
        assert_eq!(
            insert_allocated_encounter_actor_after_chain_head(&mut chain, &mut invalid_head, 1),
            None
        );
    }

    #[test]
    fn select_encounter_actor_alignment_uses_definition_selector_without_rolls() {
        let mut limits = Vec::new();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            1
        };

        assert_eq!(
            select_encounter_actor_alignment(0x4000, &mut one_to_limit),
            EncounterActorAlignmentSelection {
                source: EncounterActorAlignmentSelectionSource::DefinitionSelector,
                definition_selector: 4,
                random_alignment_roll_1_to_9: None,
                unused_alignment_column_roll_1_to_3: None,
                unused_alignment_column_index: None,
                good_or_evil_roll_1_to_10: None,
                alignment_index: 4,
            }
        );
        assert_eq!(limits, []);
    }

    #[test]
    fn select_encounter_actor_alignment_randomizes_any_alignment_selector() {
        let mut limits = Vec::new();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            5
        };

        assert_eq!(
            select_encounter_actor_alignment(0x9000, &mut one_to_limit),
            EncounterActorAlignmentSelection {
                source: EncounterActorAlignmentSelectionSource::RandomAnyAlignment,
                definition_selector: ENCOUNTER_ACTOR_RANDOM_ALIGNMENT_SELECTOR,
                random_alignment_roll_1_to_9: Some(5),
                unused_alignment_column_roll_1_to_3: None,
                unused_alignment_column_index: None,
                good_or_evil_roll_1_to_10: None,
                alignment_index: 4,
            }
        );
        assert_eq!(limits, [ENCOUNTER_ACTOR_RANDOM_ALIGNMENT_ROLL_LIMIT]);
    }

    #[test]
    fn select_encounter_actor_alignment_good_or_evil_selector_preserves_call_profile() {
        let mut limits = Vec::new();
        let mut rolls = [2, 5, 3, 6].into_iter();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            rolls.next().unwrap()
        };

        assert_eq!(
            select_encounter_actor_alignment(0xa000, &mut one_to_limit),
            EncounterActorAlignmentSelection {
                source: EncounterActorAlignmentSelectionSource::RandomGoodOrEvilBand,
                definition_selector: ENCOUNTER_ACTOR_RANDOM_GOOD_OR_EVIL_ALIGNMENT_SELECTOR,
                random_alignment_roll_1_to_9: None,
                unused_alignment_column_roll_1_to_3: Some(2),
                unused_alignment_column_index: Some(1),
                good_or_evil_roll_1_to_10: Some(5),
                alignment_index: ENCOUNTER_ACTOR_LAWFUL_GOOD_ALIGNMENT_INDEX,
            }
        );
        assert_eq!(
            select_encounter_actor_alignment(0xa000, &mut one_to_limit),
            EncounterActorAlignmentSelection {
                source: EncounterActorAlignmentSelectionSource::RandomGoodOrEvilBand,
                definition_selector: ENCOUNTER_ACTOR_RANDOM_GOOD_OR_EVIL_ALIGNMENT_SELECTOR,
                random_alignment_roll_1_to_9: None,
                unused_alignment_column_roll_1_to_3: Some(3),
                unused_alignment_column_index: Some(2),
                good_or_evil_roll_1_to_10: Some(6),
                alignment_index: ENCOUNTER_ACTOR_LAWFUL_EVIL_ALIGNMENT_INDEX,
            }
        );
        assert_eq!(
            limits,
            [
                ENCOUNTER_ACTOR_UNUSED_ALIGNMENT_COLUMN_ROLL_LIMIT,
                ENCOUNTER_ACTOR_GOOD_OR_EVIL_ALIGNMENT_ROLL_LIMIT,
                ENCOUNTER_ACTOR_UNUSED_ALIGNMENT_COLUMN_ROLL_LIMIT,
                ENCOUNTER_ACTOR_GOOD_OR_EVIL_ALIGNMENT_ROLL_LIMIT,
            ]
        );
    }

    #[test]
    fn initialize_encounter_actor_identity_copies_definition_and_request_fields() {
        let mut limits = Vec::new();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            1
        };

        assert_eq!(
            initialize_encounter_actor_identity(
                EncounterActorDefinitionIdentityTemplate {
                    template_flags: 0xff,
                    display_glyph: b'D',
                    alignment_selector: 0x8000,
                },
                EncounterActorSpawnRequest {
                    actor_kind: 0x1234,
                    variant_index: 0x0203,
                    subtype_index: 9,
                    power_depth: 12,
                },
                &mut one_to_limit,
            ),
            EncounterActorIdentityInitialization {
                actor_state_flags: 0xfb,
                status_marker_head: None,
                active_target_record: None,
                actor_kind: 0x34,
                variant_index: 0x03,
                display_glyph: b'D',
                alignment: EncounterActorAlignmentSelection {
                    source: EncounterActorAlignmentSelectionSource::DefinitionSelector,
                    definition_selector: 8,
                    random_alignment_roll_1_to_9: None,
                    unused_alignment_column_roll_1_to_3: None,
                    unused_alignment_column_index: None,
                    good_or_evil_roll_1_to_10: None,
                    alignment_index: 8,
                },
            }
        );
        assert_eq!(limits, []);
    }

    #[test]
    fn plan_encounter_actor_subtype_marker_skips_missing_subtype_list() {
        let mut one_to_limit =
            |_| -> u16 { panic!("missing subtype list should not roll subtype marker") };

        assert_eq!(
            plan_encounter_actor_subtype_marker(
                false,
                ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX,
                3,
                &mut one_to_limit,
            ),
            None
        );
    }

    #[test]
    fn plan_encounter_actor_subtype_marker_uses_explicit_subtype_without_count_or_roll() {
        let mut one_to_limit =
            |_| -> u16 { panic!("explicit subtype marker should not roll subtype marker") };

        assert_eq!(
            plan_encounter_actor_subtype_marker(true, 7, 99, &mut one_to_limit),
            Some(EncounterActorSubtypeMarkerPlan {
                eligible_subtype_count: None,
                subtype_roll_1_to_count: None,
                selected_subtype_index: 7,
                marker_effect: SpawnEffectSpec {
                    word_08: ENCOUNTER_ACTOR_SUBTYPE_MARKER_KIND,
                    word_0a: 0,
                    word_0e: 0,
                    word_10: 0,
                    word_12: 7,
                },
            })
        );
    }

    #[test]
    fn plan_encounter_actor_subtype_marker_falls_back_to_zero_when_auto_count_is_empty() {
        let mut one_to_limit =
            |_| -> u16 { panic!("empty subtype count should not roll subtype marker") };

        assert_eq!(
            plan_encounter_actor_subtype_marker(
                true,
                ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX,
                0,
                &mut one_to_limit,
            ),
            Some(EncounterActorSubtypeMarkerPlan {
                eligible_subtype_count: Some(0),
                subtype_roll_1_to_count: None,
                selected_subtype_index: 0,
                marker_effect: encounter_actor_subtype_marker_effect(0),
            })
        );
    }

    #[test]
    fn plan_encounter_actor_subtype_marker_rolls_auto_subtype_index() {
        let mut limits = Vec::new();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            3
        };

        assert_eq!(
            plan_encounter_actor_subtype_marker(
                true,
                ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX,
                5,
                &mut one_to_limit,
            ),
            Some(EncounterActorSubtypeMarkerPlan {
                eligible_subtype_count: Some(5),
                subtype_roll_1_to_count: Some(3),
                selected_subtype_index: 2,
                marker_effect: encounter_actor_subtype_marker_effect(2),
            })
        );
        assert_eq!(limits, [5]);
    }

    #[test]
    fn encounter_actor_subtype_marker_effect_preserves_word_payload_mapping() {
        assert_eq!(
            encounter_actor_subtype_marker_effect(-1),
            SpawnEffectSpec {
                word_08: ENCOUNTER_ACTOR_SUBTYPE_MARKER_KIND,
                word_0a: 0,
                word_0e: 0,
                word_10: 0,
                word_12: 0xffff,
            }
        );
    }

    #[test]
    fn prepend_encounter_actor_status_marker_prepends_and_fixes_old_previous() {
        let mut children = vec![SpawnChildRecord {
            next: None,
            previous: None,
            word_08: 0x9999,
            word_0a: 0,
            word_0c: 0,
            word_0e: 0,
            word_10: 0,
            word_12: 0,
        }];
        let mut status_marker_head = Some(0);

        assert_eq!(
            prepend_encounter_actor_status_marker(
                &mut status_marker_head,
                &mut children,
                encounter_actor_subtype_marker_effect(4),
            ),
            1
        );
        assert_eq!(status_marker_head, Some(1));
        assert_eq!(
            children[1],
            SpawnChildRecord {
                next: Some(0),
                previous: None,
                word_08: ENCOUNTER_ACTOR_SUBTYPE_MARKER_KIND,
                word_0a: 0,
                word_0c: 0,
                word_0e: 0,
                word_10: 0,
                word_12: 4,
            }
        );
        assert_eq!(children[0].previous, Some(1));
    }

    #[test]
    fn encounter_actor_uses_scaled_power_profile_decodes_definition_flag() {
        assert!(encounter_actor_uses_scaled_power_profile(0x0001));
        assert!(encounter_actor_uses_scaled_power_profile(0x8001));
        assert!(!encounter_actor_uses_scaled_power_profile(0x0000));
        assert!(!encounter_actor_uses_scaled_power_profile(0xfffe));
    }

    #[test]
    fn plan_encounter_actor_power_level_rolls_scaled_nonzero_actor_kind() {
        let mut limits = Vec::new();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            4
        };

        assert_eq!(
            plan_encounter_actor_power_level(true, 7, 12, 99, &mut one_to_limit),
            EncounterActorPowerLevelPlan {
                profile: EncounterActorPowerProfile::ScaledWithDungeonPower,
                random_power_roll: Some(4),
                raw_power_level: 15,
                power_level: 15,
            }
        );
        assert_eq!(limits, [ENCOUNTER_ACTOR_SCALED_POWER_ROLL_LIMIT]);
    }

    #[test]
    fn plan_encounter_actor_power_level_uses_requested_power_directly_for_kind_zero() {
        let mut one_to_limit = |_| -> u16 { panic!("kind-zero scaled power path should not roll") };

        assert_eq!(
            plan_encounter_actor_power_level(true, 0, 12, 99, &mut one_to_limit),
            EncounterActorPowerLevelPlan {
                profile: EncounterActorPowerProfile::ScaledWithDungeonPower,
                random_power_roll: None,
                raw_power_level: 12,
                power_level: 12,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_power_level_rolls_fixed_template_power() {
        let mut limits = Vec::new();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            3
        };

        assert_eq!(
            plan_encounter_actor_power_level(false, 0, 99, 8, &mut one_to_limit),
            EncounterActorPowerLevelPlan {
                profile: EncounterActorPowerProfile::FixedTemplatePower,
                random_power_roll: Some(3),
                raw_power_level: 10,
                power_level: 10,
            }
        );
        assert_eq!(limits, [ENCOUNTER_ACTOR_FIXED_POWER_ROLL_LIMIT]);
    }

    #[test]
    fn plan_encounter_actor_power_level_clamps_after_original_byte_arithmetic() {
        let mut scaled_roll = |_| 4;
        assert_eq!(
            plan_encounter_actor_power_level(true, 2, 29, 0, &mut scaled_roll),
            EncounterActorPowerLevelPlan {
                profile: EncounterActorPowerProfile::ScaledWithDungeonPower,
                random_power_roll: Some(4),
                raw_power_level: 32,
                power_level: ENCOUNTER_ACTOR_POWER_DEPTH_MAX as u8,
            }
        );

        let mut fixed_roll = |_| 5;
        assert_eq!(
            plan_encounter_actor_power_level(false, 0, 0, 29, &mut fixed_roll),
            EncounterActorPowerLevelPlan {
                profile: EncounterActorPowerProfile::FixedTemplatePower,
                random_power_roll: Some(5),
                raw_power_level: 33,
                power_level: ENCOUNTER_ACTOR_POWER_DEPTH_MAX as u8,
            }
        );
    }

    #[test]
    fn roll_encounter_actor_hit_points_uses_fixed_template_dice() {
        let mut limits = Vec::new();
        let mut rolls = [3, 4].into_iter();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            rolls.next().unwrap()
        };

        assert_eq!(
            roll_encounter_actor_hit_points(
                EncounterActorHitPointTemplate {
                    base_hit_points: 10,
                    hit_dice_count: 2,
                    hit_die_limit: 6,
                },
                false,
                29,
                &mut one_to_limit,
            ),
            EncounterActorHitPointRollPlan {
                scaled_profile: false,
                power_hit_dice_bonus: 0,
                hit_dice_count: 2,
                max_hit_points: 17,
                current_hit_points: 17,
            }
        );
        assert_eq!(limits, [6, 6]);
    }

    #[test]
    fn roll_encounter_actor_hit_points_adds_scaled_power_tier_to_dice_count() {
        let mut limits = Vec::new();
        let mut rolls = [1, 2, 4].into_iter();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            rolls.next().unwrap()
        };

        assert_eq!(
            roll_encounter_actor_hit_points(
                EncounterActorHitPointTemplate {
                    base_hit_points: 5,
                    hit_dice_count: 1,
                    hit_die_limit: 4,
                },
                true,
                29,
                &mut one_to_limit,
            ),
            EncounterActorHitPointRollPlan {
                scaled_profile: true,
                power_hit_dice_bonus: 2,
                hit_dice_count: 3,
                max_hit_points: 12,
                current_hit_points: 12,
            }
        );
        assert_eq!(limits, [4, 4, 4]);
    }

    #[test]
    fn roll_encounter_actor_hit_points_preserves_roll_sum_zero_limit_and_signed_count() {
        let mut calls = 0;
        let mut one_to_limit = |_| {
            calls += 1;
            99
        };

        assert_eq!(
            roll_encounter_actor_hit_points(
                EncounterActorHitPointTemplate {
                    base_hit_points: 0x1234,
                    hit_dice_count: 0xffff,
                    hit_die_limit: 0,
                },
                true,
                ENCOUNTER_ACTOR_POWER_DEPTH_MAX as u8,
                &mut one_to_limit,
            ),
            EncounterActorHitPointRollPlan {
                scaled_profile: true,
                power_hit_dice_bonus: 3,
                hit_dice_count: 2,
                max_hit_points: 0x1234,
                current_hit_points: 0x1234,
            }
        );
        assert_eq!(calls, 0);
    }

    #[test]
    fn roll_encounter_actor_magic_energy_uses_resolved_power_depth_as_dice_count() {
        let mut limits = Vec::new();
        let mut rolls = [1, 4, 2].into_iter();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            rolls.next().unwrap()
        };

        assert_eq!(
            roll_encounter_actor_magic_energy(3, &mut one_to_limit),
            EncounterActorMagicEnergyRollPlan {
                resolved_power_depth: 3,
                max_magic_energy: 11,
                current_magic_energy: 11,
            }
        );
        assert_eq!(
            limits,
            [
                ENCOUNTER_ACTOR_MAGIC_ENERGY_ROLL_LIMIT,
                ENCOUNTER_ACTOR_MAGIC_ENERGY_ROLL_LIMIT,
                ENCOUNTER_ACTOR_MAGIC_ENERGY_ROLL_LIMIT,
            ]
        );
    }

    #[test]
    fn roll_encounter_actor_magic_energy_preserves_signed_nonpositive_depth_count() {
        let mut calls = 0;
        let mut one_to_limit = |_| {
            calls += 1;
            ENCOUNTER_ACTOR_MAGIC_ENERGY_ROLL_LIMIT
        };

        assert_eq!(
            roll_encounter_actor_magic_energy(-1, &mut one_to_limit),
            EncounterActorMagicEnergyRollPlan {
                resolved_power_depth: -1,
                max_magic_energy: ENCOUNTER_ACTOR_MAGIC_ENERGY_BASE as u8,
                current_magic_energy: ENCOUNTER_ACTOR_MAGIC_ENERGY_BASE as u8,
            }
        );
        assert_eq!(calls, 0);
    }

    #[test]
    fn roll_encounter_actor_magic_energy_preserves_low_byte_of_roll_sum() {
        let mut one_to_limit = |_| ENCOUNTER_ACTOR_MAGIC_ENERGY_ROLL_LIMIT;

        assert_eq!(
            roll_encounter_actor_magic_energy(0xff, &mut one_to_limit),
            EncounterActorMagicEnergyRollPlan {
                resolved_power_depth: 0xff,
                max_magic_energy: 0,
                current_magic_energy: 0,
            }
        );
    }

    const fn hazard_scale_template() -> EncounterActorHazardScaleTemplate {
        EncounterActorHazardScaleTemplate {
            encounter_pressure_base: 40,
            hazard_effect_severity_base: 80,
        }
    }

    #[test]
    fn scale_encounter_actor_hazard_scales_copies_fixed_profile_template() {
        assert_eq!(
            scale_encounter_actor_hazard_scales(hazard_scale_template(), false, 30),
            EncounterActorHazardScales {
                scaled_profile: false,
                power_tier: 0,
                encounter_pressure_bonus: 0,
                hazard_effect_severity_bonus: 0,
                encounter_pressure_scale: 40,
                hazard_effect_severity_scale: 80,
            }
        );
    }

    #[test]
    fn scale_encounter_actor_hazard_scales_applies_scaled_power_tier_bonus() {
        assert_eq!(
            scale_encounter_actor_hazard_scales(hazard_scale_template(), true, 29),
            EncounterActorHazardScales {
                scaled_profile: true,
                power_tier: 2,
                encounter_pressure_bonus: 20,
                hazard_effect_severity_bonus: 40,
                encounter_pressure_scale: 60,
                hazard_effect_severity_scale: 120,
            }
        );
    }

    #[test]
    fn scale_encounter_actor_hazard_scales_preserves_low_byte_wrapping() {
        let template = EncounterActorHazardScaleTemplate {
            encounter_pressure_base: 0xff,
            hazard_effect_severity_base: 0xfe,
        };

        assert_eq!(
            scale_encounter_actor_hazard_scales(template, true, 30),
            EncounterActorHazardScales {
                scaled_profile: true,
                power_tier: 3,
                encounter_pressure_bonus: 0xbf,
                hazard_effect_severity_bonus: 0xbe,
                encounter_pressure_scale: 0xbe,
                hazard_effect_severity_scale: 0xbc,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_experience_award_copies_fixed_profile_template() {
        assert_eq!(
            plan_encounter_actor_experience_award(false, 0, 30, 12_345),
            EncounterActorExperienceAwardPlan {
                source: EncounterActorExperienceAwardSource::TemplateAward,
                power_bonus: 0,
                experience_award: 12_345,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_experience_award_copies_scaled_nonzero_kind_template() {
        assert_eq!(
            plan_encounter_actor_experience_award(true, 7, 30, 12_345),
            EncounterActorExperienceAwardPlan {
                source: EncounterActorExperienceAwardSource::TemplateAward,
                power_bonus: 0,
                experience_award: 12_345,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_experience_award_scales_kind_zero_by_power() {
        assert_eq!(
            plan_encounter_actor_experience_award(true, 0, 29, 1_000),
            EncounterActorExperienceAwardPlan {
                source: EncounterActorExperienceAwardSource::KindZeroPowerScaledAward,
                power_bonus: 7_250,
                experience_award: 8_250,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_experience_award_preserves_original_dword_wrapping() {
        assert_eq!(
            plan_encounter_actor_experience_award(true, 0, 1, u32::MAX - 5),
            EncounterActorExperienceAwardPlan {
                source: EncounterActorExperienceAwardSource::KindZeroPowerScaledAward,
                power_bonus: ENCOUNTER_ACTOR_KIND_ZERO_EXPERIENCE_POWER_BONUS,
                experience_award: 244,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_power_threshold_status_skips_fixed_or_nonzero_kind() {
        assert_eq!(
            plan_encounter_actor_power_threshold_status(false, 0, 26, 0x12),
            EncounterActorPowerThresholdStatusPlan {
                markers_to_prepend: Vec::new(),
                sets_restricted_destination_access_flag: false,
                actor_state_flags_after: 0x12,
            }
        );
        assert_eq!(
            plan_encounter_actor_power_threshold_status(true, 7, 26, 0x34),
            EncounterActorPowerThresholdStatusPlan {
                markers_to_prepend: Vec::new(),
                sets_restricted_destination_access_flag: false,
                actor_state_flags_after: 0x34,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_power_threshold_status_uses_strict_power_gates() {
        assert_eq!(
            plan_encounter_actor_power_threshold_status(true, 0, 10, 0),
            EncounterActorPowerThresholdStatusPlan {
                markers_to_prepend: Vec::new(),
                sets_restricted_destination_access_flag: false,
                actor_state_flags_after: 0,
            }
        );
        assert_eq!(
            plan_encounter_actor_power_threshold_status(true, 0, 16, 0),
            EncounterActorPowerThresholdStatusPlan {
                markers_to_prepend: vec![EncounterActorPowerThresholdStatusMarker::AboveTen],
                sets_restricted_destination_access_flag: false,
                actor_state_flags_after: 0,
            }
        );
        assert_eq!(
            plan_encounter_actor_power_threshold_status(true, 0, 20, 0x01),
            EncounterActorPowerThresholdStatusPlan {
                markers_to_prepend: vec![EncounterActorPowerThresholdStatusMarker::AboveTen],
                sets_restricted_destination_access_flag: true,
                actor_state_flags_after: 0x01
                    | ENCOUNTER_ACTOR_CAN_ENTER_RESTRICTED_DESTINATION_FLAG,
            }
        );
        assert_eq!(
            plan_encounter_actor_power_threshold_status(true, 0, 25, 0),
            EncounterActorPowerThresholdStatusPlan {
                markers_to_prepend: vec![
                    EncounterActorPowerThresholdStatusMarker::AboveTen,
                    EncounterActorPowerThresholdStatusMarker::AboveTwenty,
                ],
                sets_restricted_destination_access_flag: true,
                actor_state_flags_after: ENCOUNTER_ACTOR_CAN_ENTER_RESTRICTED_DESTINATION_FLAG,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_power_threshold_status_records_all_marker_prepend_calls() {
        assert_eq!(
            plan_encounter_actor_power_threshold_status(
                true,
                0,
                26,
                ENCOUNTER_ACTOR_CAN_ENTER_RESTRICTED_DESTINATION_FLAG
            ),
            EncounterActorPowerThresholdStatusPlan {
                markers_to_prepend: vec![
                    EncounterActorPowerThresholdStatusMarker::AboveTen,
                    EncounterActorPowerThresholdStatusMarker::AboveTwenty,
                    EncounterActorPowerThresholdStatusMarker::AboveTwentyFive,
                ],
                sets_restricted_destination_access_flag: true,
                actor_state_flags_after: ENCOUNTER_ACTOR_CAN_ENTER_RESTRICTED_DESTINATION_FLAG,
            }
        );
    }

    #[test]
    fn encounter_actor_power_threshold_status_marker_effects_preserve_payload_mapping() {
        assert_eq!(
            EncounterActorPowerThresholdStatusMarker::AboveTen.marker_effect(26),
            SpawnEffectSpec {
                word_08: ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_MARKER_ABOVE_TEN_KIND,
                word_0a: 0,
                word_0e: 0,
                word_10: 0,
                word_12: 26,
            }
        );
        assert_eq!(
            EncounterActorPowerThresholdStatusMarker::AboveTwenty.marker_effect(26),
            SpawnEffectSpec {
                word_08: ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_MARKER_ABOVE_TWENTY_KIND,
                word_0a: 0,
                word_0e: 0,
                word_10: 0,
                word_12: 26,
            }
        );
        assert_eq!(
            EncounterActorPowerThresholdStatusMarker::AboveTwentyFive.marker_effect(26),
            SpawnEffectSpec {
                word_08: ENCOUNTER_ACTOR_KIND_ZERO_POWER_STATUS_MARKER_ABOVE_TWENTY_FIVE_KIND,
                word_0a: 0,
                word_0e: 0,
                word_10: 0,
                word_12: 26,
            }
        );
    }

    const fn body_effect_score_template() -> EncounterActorBodyEffectScoreTemplate {
        EncounterActorBodyEffectScoreTemplate {
            physical_capacity_base: 10,
            combat_power_base: 20,
            hit_point_recovery_rate: 30,
            magic_energy_recovery_rate: 40,
            unrecovered_fifth_ability_score_base: 45,
            unrecovered_sixth_ability_score_base: 55,
            attack_accuracy_base: 50,
            damage_base: 60,
            line_of_sight_base: 70,
            damage_absorption_base: 80,
        }
    }

    #[test]
    fn scale_encounter_actor_body_effect_scores_copies_fixed_profile_template() {
        assert_eq!(
            scale_encounter_actor_body_effect_scores(body_effect_score_template(), false, 29),
            EncounterActorBodyEffectScores {
                scaled_profile: false,
                power_score_bonus: 0,
                physical_capacity_base: 10,
                combat_power_base: 20,
                hit_point_recovery_rate: 30,
                magic_energy_recovery_rate: 40,
                unrecovered_fifth_ability_score_base: 45,
                unrecovered_sixth_ability_score_base: 55,
                attack_accuracy_base: 50,
                damage_base: 60,
                line_of_sight_base: 70,
                damage_absorption_base: 80,
            }
        );
    }

    #[test]
    fn scale_encounter_actor_body_effect_scores_applies_scaled_power_bonuses() {
        assert_eq!(
            scale_encounter_actor_body_effect_scores(body_effect_score_template(), true, 29),
            EncounterActorBodyEffectScores {
                scaled_profile: true,
                power_score_bonus: 5,
                physical_capacity_base: 15,
                combat_power_base: 25,
                hit_point_recovery_rate: 35,
                magic_energy_recovery_rate: 45,
                unrecovered_fifth_ability_score_base: 50,
                unrecovered_sixth_ability_score_base: 60,
                attack_accuracy_base: 79,
                damage_base: 65,
                line_of_sight_base: 99,
                damage_absorption_base: 80,
            }
        );
    }

    #[test]
    fn scale_encounter_actor_body_effect_scores_preserves_original_byte_wrapping() {
        let template = EncounterActorBodyEffectScoreTemplate {
            physical_capacity_base: 0xfe,
            combat_power_base: 0xff,
            hit_point_recovery_rate: 0xfd,
            magic_energy_recovery_rate: 0xfc,
            unrecovered_fifth_ability_score_base: 0xfa,
            unrecovered_sixth_ability_score_base: 0xf9,
            attack_accuracy_base: 0xf0,
            damage_base: 0xfb,
            line_of_sight_base: 0xef,
            damage_absorption_base: 0xee,
        };

        assert_eq!(
            scale_encounter_actor_body_effect_scores(template, true, 30),
            EncounterActorBodyEffectScores {
                scaled_profile: true,
                power_score_bonus: 6,
                physical_capacity_base: 4,
                combat_power_base: 5,
                hit_point_recovery_rate: 3,
                magic_energy_recovery_rate: 2,
                unrecovered_fifth_ability_score_base: 0,
                unrecovered_sixth_ability_score_base: 0xff,
                attack_accuracy_base: 0x0e,
                damage_base: 1,
                line_of_sight_base: 0x0d,
                damage_absorption_base: 0xee,
            }
        );
    }

    #[test]
    fn initialize_encounter_actor_current_ability_scores_mirrors_base_score_bytes() {
        let body_scores = EncounterActorBodyEffectScores {
            scaled_profile: true,
            power_score_bonus: 5,
            physical_capacity_base: 11,
            combat_power_base: 22,
            hit_point_recovery_rate: 33,
            magic_energy_recovery_rate: 44,
            unrecovered_fifth_ability_score_base: 55,
            unrecovered_sixth_ability_score_base: 66,
            attack_accuracy_base: 77,
            damage_base: 88,
            line_of_sight_base: 99,
            damage_absorption_base: 111,
        };

        assert_eq!(
            initialize_encounter_actor_current_ability_scores(body_scores),
            EncounterActorCurrentAbilityScores {
                physical_capacity: 11,
                combat_power: 22,
                hit_point_recovery_rate: 33,
                magic_energy_recovery_rate: 44,
                unrecovered_fifth_ability_score: 55,
                unrecovered_sixth_ability_score: 66,
            }
        );
    }

    fn status_attachment(
        bank: EncounterActorDefinitionStatusEffectBank,
        slot_index: usize,
        magnitude_word_12: u16,
    ) -> EncounterActorDefinitionTraitSetupAction {
        EncounterActorDefinitionTraitSetupAction::AttachStatusEffect(
            EncounterActorDefinitionStatusEffectAttachment {
                bank,
                slot_index,
                magnitude_word_12,
            },
        )
    }

    #[test]
    fn plan_encounter_actor_definition_trait_setup_skips_empty_flags() {
        assert_eq!(
            plan_encounter_actor_definition_trait_setup(
                EncounterActorDefinitionTraitFlags::default(),
                26,
                14,
                0x12,
            ),
            EncounterActorDefinitionTraitSetupPlan {
                actions: Vec::new(),
                actor_state_flags_after: 0x12,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_definition_trait_setup_preserves_original_bank_order() {
        assert_eq!(
            plan_encounter_actor_definition_trait_setup(
                EncounterActorDefinitionTraitFlags {
                    status_effect_bank_a: 0x8001,
                    status_effect_bank_b: 0x0002,
                    status_effect_bank_c: 0x0004,
                    status_effect_bank_d: 0x0001,
                    status_effect_bank_e: 0x0020,
                    status_effect_bank_f: 0x0010,
                    status_effect_bank_g: 0x8000,
                    status_effect_bank_h: 0x0002,
                },
                26,
                14,
                0,
            ),
            EncounterActorDefinitionTraitSetupPlan {
                actions: vec![
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankA, 0, 26),
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankA, 15, 26),
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankB, 1, 26),
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankC, 2, 26),
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankD, 0, 26),
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankE, 5, 26),
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankF, 4, 26),
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankG, 15, 26),
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankH, 1, 26),
                ],
                actor_state_flags_after: 0,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_definition_trait_setup_records_related_effect_slot_initialization() {
        assert_eq!(
            plan_encounter_actor_definition_trait_setup(
                EncounterActorDefinitionTraitFlags {
                    status_effect_bank_g: ENCOUNTER_ACTOR_DEFINITION_RELATED_EFFECT_SLOTS_FLAG,
                    ..EncounterActorDefinitionTraitFlags::default()
                },
                26,
                -1,
                0,
            ),
            EncounterActorDefinitionTraitSetupPlan {
                actions: vec![
                    EncounterActorDefinitionTraitSetupAction::InitializeRelatedEffectSlots {
                        resolved_power_depth: -1,
                    },
                ],
                actor_state_flags_after: 0,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_definition_trait_setup_converts_special_slots_to_actor_flags() {
        let plan = plan_encounter_actor_definition_trait_setup(
            EncounterActorDefinitionTraitFlags {
                status_effect_bank_c: (1 << ENCOUNTER_ACTOR_DEFINITION_CAN_ENTER_RESTRICTED_SLOT)
                    | (1 << ENCOUNTER_ACTOR_DEFINITION_RESTRICTED_DESTINATION_SLOT)
                    | 0x0001,
                status_effect_bank_d: (1 << ENCOUNTER_ACTOR_DEFINITION_BYPASS_PASSABILITY_SLOT)
                    | 0x0002,
                ..EncounterActorDefinitionTraitFlags::default()
            },
            26,
            14,
            ENCOUNTER_ACTOR_CAN_ENTER_RESTRICTED_DESTINATION_FLAG,
        );

        assert_eq!(
            plan.actions,
            vec![
                status_attachment(EncounterActorDefinitionStatusEffectBank::BankC, 0, 26),
                EncounterActorDefinitionTraitSetupAction::SetActorStateFlag(
                    EncounterActorStateFlag::CanEnterRestrictedDestination,
                ),
                EncounterActorDefinitionTraitSetupAction::SetActorStateFlag(
                    EncounterActorStateFlag::RestrictedDestination,
                ),
                status_attachment(EncounterActorDefinitionStatusEffectBank::BankD, 1, 26),
                EncounterActorDefinitionTraitSetupAction::SetActorStateFlag(
                    EncounterActorStateFlag::BypassPassability,
                ),
            ]
        );
        assert_eq!(
            plan.actor_state_flags_after,
            ENCOUNTER_ACTOR_CAN_ENTER_RESTRICTED_DESTINATION_FLAG
                | ENCOUNTER_ACTOR_RESTRICTED_DESTINATION_FLAG
                | ENCOUNTER_ACTOR_BYPASS_PASSABILITY_FLAG
        );
    }

    #[test]
    fn plan_encounter_actor_definition_trait_setup_matches_high_and_final_bank_bounds() {
        assert_eq!(
            plan_encounter_actor_definition_trait_setup(
                EncounterActorDefinitionTraitFlags {
                    status_effect_bank_g: (1 << 10) | (1 << 11) | (1 << 12) | (1 << 13),
                    status_effect_bank_h: (1 << 0) | (1 << 5) | (1 << 6),
                    ..EncounterActorDefinitionTraitFlags::default()
                },
                30,
                18,
                0,
            ),
            EncounterActorDefinitionTraitSetupPlan {
                actions: vec![
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankG, 11, 30),
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankG, 13, 30),
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankH, 0, 30),
                    status_attachment(EncounterActorDefinitionStatusEffectBank::BankH, 5, 30),
                ],
                actor_state_flags_after: 0,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_movement_delay_copies_fixed_template() {
        let mut one_to_limit =
            |_| -> u16 { panic!("fixed profile movement delay should not roll") };

        assert_eq!(
            plan_encounter_actor_movement_delay(false, 0, 30, 99, 12, &mut one_to_limit),
            EncounterActorMovementDelayPlan {
                source: EncounterActorMovementDelaySource::FixedTemplate,
                power_reduction: 0,
                random_roll: None,
                movement_turn_delay_base: 12,
                current_movement_turn_delay_base: 12,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_movement_delay_reduces_scaled_nonzero_kind_by_power_tier() {
        let mut one_to_limit =
            |_| -> u16 { panic!("nonzero actor-kind movement delay should not roll") };

        assert_eq!(
            plan_encounter_actor_movement_delay(true, 7, 29, 99, 12, &mut one_to_limit),
            EncounterActorMovementDelayPlan {
                source: EncounterActorMovementDelaySource::ScaledTemplateMinusPower,
                power_reduction: 2,
                random_roll: None,
                movement_turn_delay_base: 10,
                current_movement_turn_delay_base: 10,
            }
        );
        assert_eq!(
            plan_encounter_actor_movement_delay(true, 7, 30, 99, 2, &mut one_to_limit),
            EncounterActorMovementDelayPlan {
                source: EncounterActorMovementDelaySource::ScaledTemplateMinusPower,
                power_reduction: 3,
                random_roll: None,
                movement_turn_delay_base: ENCOUNTER_ACTOR_MOVEMENT_DELAY_MIN,
                current_movement_turn_delay_base: ENCOUNTER_ACTOR_MOVEMENT_DELAY_MIN,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_movement_delay_kind_zero_uses_template_before_depth_threshold() {
        let mut one_to_limit =
            |_| -> u16 { panic!("shallow kind-zero movement delay should not roll") };

        assert_eq!(
            plan_encounter_actor_movement_delay(true, 0, 29, 19, 12, &mut one_to_limit),
            EncounterActorMovementDelayPlan {
                source: EncounterActorMovementDelaySource::KindZeroTemplate,
                power_reduction: 0,
                random_roll: None,
                movement_turn_delay_base: 12,
                current_movement_turn_delay_base: 12,
            }
        );
    }

    #[test]
    fn plan_encounter_actor_movement_delay_kind_zero_depth_rolls_match_original_thresholds() {
        let mut limits = Vec::new();
        let mut rolls = [2, 1, 2].into_iter();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            rolls.next().unwrap()
        };

        assert_eq!(
            plan_encounter_actor_movement_delay(true, 0, 29, 20, 12, &mut one_to_limit),
            EncounterActorMovementDelayPlan {
                source: EncounterActorMovementDelaySource::KindZeroDepthRollA,
                power_reduction: 0,
                random_roll: Some(2),
                movement_turn_delay_base: 5,
                current_movement_turn_delay_base: 5,
            }
        );
        assert_eq!(
            plan_encounter_actor_movement_delay(true, 0, 29, 50, 12, &mut one_to_limit),
            EncounterActorMovementDelayPlan {
                source: EncounterActorMovementDelaySource::KindZeroDepthRollB,
                power_reduction: 0,
                random_roll: Some(1),
                movement_turn_delay_base: 3,
                current_movement_turn_delay_base: 3,
            }
        );
        assert_eq!(
            plan_encounter_actor_movement_delay(true, 0, 29, 70, 12, &mut one_to_limit),
            EncounterActorMovementDelayPlan {
                source: EncounterActorMovementDelaySource::KindZeroDepthRollC,
                power_reduction: 0,
                random_roll: Some(2),
                movement_turn_delay_base: 2,
                current_movement_turn_delay_base: 2,
            }
        );
        assert_eq!(
            limits,
            [
                ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_A_LIMIT,
                ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_B_LIMIT,
                ENCOUNTER_ACTOR_KIND_ZERO_MOVEMENT_ROLL_C_LIMIT,
            ]
        );
    }

    #[test]
    fn encounter_actor_variant_index_from_count_matches_original_roll_or_sentinel() {
        let mut limits = Vec::new();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            3
        };

        assert_eq!(
            encounter_actor_variant_index_from_count(5, &mut one_to_limit),
            2
        );
        assert_eq!(
            encounter_actor_variant_index_from_count(0, &mut one_to_limit),
            -1
        );
        assert_eq!(limits, [5]);
    }

    #[test]
    fn roll_initial_encounter_actor_spawn_request_matches_original_call_profile() {
        let mut limits = Vec::new();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            4
        };

        assert_eq!(
            roll_initial_encounter_actor_spawn_request(7, 6, 30, &mut one_to_limit),
            EncounterActorSpawnRequest {
                actor_kind: 7,
                variant_index: 3,
                subtype_index: ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX,
                power_depth: 11,
            }
        );
        assert_eq!(
            roll_initial_encounter_actor_spawn_request(7, 0, 30, &mut one_to_limit),
            EncounterActorSpawnRequest {
                actor_kind: 7,
                variant_index: -1,
                subtype_index: ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX,
                power_depth: 11,
            }
        );
        assert_eq!(limits, [6]);
    }

    #[test]
    fn encounter_group_follower_spawn_request_uses_last_eligible_variant() {
        assert_eq!(
            encounter_group_follower_spawn_request(4, 3, 18),
            EncounterActorSpawnRequest {
                actor_kind: 4,
                variant_index: 2,
                subtype_index: ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX,
                power_depth: 18,
            }
        );
        assert_eq!(
            encounter_group_follower_spawn_request(4, 0, 18),
            EncounterActorSpawnRequest {
                actor_kind: 4,
                variant_index: -1,
                subtype_index: ENCOUNTER_ACTOR_AUTO_SUBTYPE_INDEX,
                power_depth: 18,
            }
        );
    }

    #[test]
    fn encounter_actor_control_rolls_match_initial_and_follower_thresholds() {
        let mut limits = Vec::new();
        let mut rolls = [10, 11, 6, 7].into_iter();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            rolls.next().unwrap()
        };

        assert_eq!(
            roll_initial_encounter_actor_control_plan(&mut one_to_limit),
            EncounterActorControlPlan {
                roll_1_to_20: 10,
                disposition: EncounterActorControlDisposition::Awake,
                control_mode: ENCOUNTER_ACTOR_AWAKE_CONTROL_MODE,
            }
        );
        assert_eq!(
            roll_initial_encounter_actor_control_plan(&mut one_to_limit),
            EncounterActorControlPlan {
                roll_1_to_20: 11,
                disposition: EncounterActorControlDisposition::Dormant,
                control_mode: ENCOUNTER_ACTOR_DORMANT_CONTROL_MODE,
            }
        );
        assert_eq!(
            roll_encounter_group_follower_control_plan(&mut one_to_limit),
            EncounterActorControlPlan {
                roll_1_to_20: 6,
                disposition: EncounterActorControlDisposition::Awake,
                control_mode: ENCOUNTER_ACTOR_AWAKE_CONTROL_MODE,
            }
        );
        assert_eq!(
            roll_encounter_group_follower_control_plan(&mut one_to_limit),
            EncounterActorControlPlan {
                roll_1_to_20: 7,
                disposition: EncounterActorControlDisposition::Dormant,
                control_mode: ENCOUNTER_ACTOR_DORMANT_CONTROL_MODE,
            }
        );
        assert_eq!(
            limits,
            [
                ENCOUNTER_ACTOR_CONTROL_ROLL_LIMIT,
                ENCOUNTER_ACTOR_CONTROL_ROLL_LIMIT,
                ENCOUNTER_ACTOR_CONTROL_ROLL_LIMIT,
                ENCOUNTER_ACTOR_CONTROL_ROLL_LIMIT,
            ]
        );
    }

    #[test]
    fn encounter_group_start_plan_matches_original_deep_depth_gate_and_clamp() {
        let leader = EncounterSpawnedActorSnapshot {
            record_index: 4,
            power_level_byte_28: 11,
            map_x_byte_2b: 12,
            map_y_byte_2c: 19,
        };
        let mut no_rng = |_| -> u16 { panic!("group start gate should not roll") };

        assert_eq!(
            roll_encounter_group_start_plan(30, 0, leader, &mut no_rng),
            None
        );
        assert_eq!(
            roll_encounter_group_start_plan(50, 2, leader, &mut no_rng),
            None
        );
        assert_eq!(
            roll_encounter_group_start_plan(
                50,
                0,
                EncounterSpawnedActorSnapshot {
                    power_level_byte_28: 10,
                    ..leader
                },
                &mut no_rng,
            ),
            None
        );

        let mut limits = Vec::new();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            20
        };

        assert_eq!(
            roll_encounter_group_start_plan(50, 0, leader, &mut one_to_limit),
            Some(EncounterGroupLeaderPlan {
                leader,
                remaining_followers: ENCOUNTER_GROUP_FOLLOWER_LIMIT,
                leader_effect_power_level_byte_28: leader.power_level_byte_28,
                control_reset: SpawnControlResetPlan {
                    control_mode: ENCOUNTER_GROUP_LEADER_CONTROL_MODE,
                },
            })
        );
        assert_eq!(limits, [20]);
    }

    #[test]
    fn encounter_group_follower_power_plan_matches_original_reduction_roll() {
        let mut limits = Vec::new();
        let mut rolls = [4, 5, 4].into_iter();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            rolls.next().unwrap()
        };

        assert_eq!(
            roll_encounter_group_follower_power_level(20, &mut one_to_limit),
            EncounterGroupFollowerPowerPlan {
                roll_1_to_10: 4,
                power_level: 16,
                reduced_from_leader_power: true,
            }
        );
        assert_eq!(
            roll_encounter_group_follower_power_level(20, &mut one_to_limit),
            EncounterGroupFollowerPowerPlan {
                roll_1_to_10: 5,
                power_level: 20,
                reduced_from_leader_power: false,
            }
        );
        assert_eq!(
            roll_encounter_group_follower_power_level(1, &mut one_to_limit),
            EncounterGroupFollowerPowerPlan {
                roll_1_to_10: 4,
                power_level: 2,
                reduced_from_leader_power: true,
            }
        );
        assert_eq!(
            limits,
            [
                ENCOUNTER_GROUP_FOLLOWER_POWER_ROLL_LIMIT,
                ENCOUNTER_GROUP_FOLLOWER_POWER_ROLL_LIMIT,
                ENCOUNTER_GROUP_FOLLOWER_POWER_ROLL_LIMIT,
            ]
        );
    }

    #[test]
    fn encounter_group_completion_call_uses_leader_power_and_position() {
        assert_eq!(
            encounter_group_completion_call(EncounterSpawnedActorSnapshot {
                record_index: 4,
                power_level_byte_28: 20,
                map_x_byte_2b: 12,
                map_y_byte_2c: 19,
            }),
            EncounterGroupCompletionCall {
                leader_power_level_byte_28: 20,
                leader_power_bucket: 7,
                leader_map_x_byte_2b: 12,
                leader_map_y_byte_2c: 19,
            }
        );
    }

    #[test]
    fn encounter_actor_position_seeds_match_initial_and_group_follower_paths() {
        let leader = EncounterSpawnedActorSnapshot {
            record_index: 4,
            power_level_byte_28: 20,
            map_x_byte_2b: 12,
            map_y_byte_2c: 19,
        };

        assert_eq!(
            encounter_initial_actor_position_seed(),
            EncounterActorMapPosition { x: 0, y: 0 }
        );
        assert_eq!(
            encounter_group_follower_position_seed(leader),
            EncounterActorMapPosition { x: 12, y: 19 }
        );
    }

    #[test]
    fn schedule_encounter_actor_turn_matches_original_turn_word_update() {
        let mut limits = Vec::new();
        let mut one_to_limit = |limit| {
            limits.push(limit);
            4
        };
        let mut record = EncounterActorListRecord::default();

        assert_eq!(
            schedule_encounter_actor_turn(&mut record, 100, &mut one_to_limit),
            105
        );
        assert_eq!(record.scheduled_turn_word_24, 105);
        assert_eq!(limits, [ENCOUNTER_ACTOR_TURN_DELAY_ROLL_LIMIT]);

        let mut wrapping_roll = |_| 10;
        assert_eq!(
            roll_encounter_actor_scheduled_turn(0xfffe, &mut wrapping_roll),
            9
        );
    }

    #[test]
    fn encounter_actor_placement_call_matches_original_call_profile() {
        assert_eq!(
            encounter_actor_placement_call(7, EncounterActorMapPosition { x: 12, y: 19 }),
            EncounterActorPlacementCall {
                actor_record_index: 7,
                position: EncounterActorMapPosition { x: 12, y: 19 },
            }
        );
    }

    #[test]
    fn splice_encounter_actor_chain_at_head_matches_original_global_head_splice() {
        let mut records = [
            EncounterActorListRecord {
                next: Some(2),
                previous: None,
                scheduled_turn_word_24: 0,
            },
            EncounterActorListRecord {
                next: None,
                previous: None,
                scheduled_turn_word_24: 0,
            },
            EncounterActorListRecord {
                next: None,
                previous: Some(0),
                scheduled_turn_word_24: 0,
            },
        ];
        let mut encounter_head = Some(1);

        assert_eq!(
            splice_encounter_actor_chain_at_head(&mut records, 0, &mut encounter_head),
            Some(EncounterActorListSpliceOutcome {
                actor_head: 0,
                chain_tail: 2,
                old_encounter_head: Some(1),
                updated_old_head_previous: true,
            })
        );
        assert_eq!(encounter_head, Some(0));
        assert_eq!(records[0].next, Some(2));
        assert_eq!(records[2].next, Some(1));
        assert_eq!(records[1].previous, Some(2));
    }

    #[test]
    fn splice_encounter_actor_chain_at_head_handles_empty_or_invalid_heads_safely() {
        let mut records = [EncounterActorListRecord::default()];
        let mut encounter_head = None;

        assert_eq!(
            splice_encounter_actor_chain_at_head(&mut records, 0, &mut encounter_head),
            Some(EncounterActorListSpliceOutcome {
                actor_head: 0,
                chain_tail: 0,
                old_encounter_head: None,
                updated_old_head_previous: false,
            })
        );
        assert_eq!(encounter_head, Some(0));
        assert_eq!(records[0].next, None);

        let mut invalid_head = Some(0);
        assert_eq!(
            splice_encounter_actor_chain_at_head(&mut records, 9, &mut invalid_head),
            None
        );
        assert_eq!(invalid_head, Some(0));
    }

    #[test]
    fn plan_empty_tile_encounter_placement_matches_1203c() {
        let skipped = plan_empty_tile_encounter_placement(3, 4, true);
        assert!(skipped.skipped_occupied_tile);
        assert!(skipped.spawn_request.is_none());

        let plan = plan_empty_tile_encounter_placement(3, 4, false);
        assert!(!plan.skipped_occupied_tile);
        assert_eq!(
            plan.spawn_request,
            Some(EncounterActorSpawnRequest {
                actor_kind: EMPTY_TILE_ENCOUNTER_ACTOR_KIND,
                variant_index: -1,
                subtype_index: -1,
                power_depth: -1,
            })
        );
        assert_eq!(
            plan.placement,
            Some(EncounterActorPlacementCall {
                actor_record_index: 0,
                position: EncounterActorMapPosition { x: 3, y: 4 },
            })
        );
    }

    #[test]
    fn plan_encounter_fill_count_from_negative_arg_matches_123fb() {
        assert_eq!(plan_encounter_fill_count_from_negative_arg(30, 0), 5);
        assert_eq!(plan_encounter_fill_count_from_negative_arg(30, 0x2e), 4);
        assert_eq!(plan_encounter_fill_count_from_negative_arg(5, 0), 0);
        assert_eq!(plan_encounter_fill_count_from_negative_arg(12, 0x32), 0);
    }

    #[test]
    fn resolve_spawn_table_selection_matches_original_auto_indices() {
        let categories = [
            SpawnCategoryRecord {
                sentinel_byte_00: 1,
                variants_05: &VARIANTS,
                variant_limit_word_09: 3,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 0,
                variants_05: &[],
                variant_limit_word_09: 0,
            },
        ];

        assert_eq!(
            resolve_spawn_table_selection(
                &categories,
                SpawnTableRequest {
                    category_index_arg_08: SPAWN_AUTO_INDEX,
                    variant_index_arg_0a: SPAWN_AUTO_INDEX,
                    depth_arg_0c: 40,
                },
                1,
                2,
            ),
            Some(SpawnTableSelection {
                effective_depth: 0x1e,
                category_index: 0,
                variant_index: 1,
            })
        );
    }

    #[test]
    fn resolve_spawn_table_selection_aborts_when_auto_variant_count_is_empty() {
        const LATE_VARIANTS: [SpawnVariantRecord; 1] = [SpawnVariantRecord {
            word_04_count: 0,
            word_06_limit: 0,
            word_08_base: 0,
            minimum_depth_byte_12: 5,
            byte_13: 0,
            byte_14: 0,
            word_1d_flags: 0,
            word_1f_flags: 0,
        }];
        let categories = [SpawnCategoryRecord {
            sentinel_byte_00: 1,
            variants_05: &LATE_VARIANTS,
            variant_limit_word_09: 1,
        }];

        assert_eq!(
            resolve_spawn_table_selection(
                &categories,
                SpawnTableRequest {
                    category_index_arg_08: 0,
                    variant_index_arg_0a: SPAWN_AUTO_INDEX,
                    depth_arg_0c: 0,
                },
                1,
                1,
            ),
            None
        );
    }

    #[test]
    fn initialize_spawned_record_matches_original_field_copies() {
        assert_eq!(
            initialize_spawned_record(
                9,
                SpawnTableSelection {
                    effective_depth: 12,
                    category_index: 2,
                    variant_index: 3,
                },
                SpawnVariantRecord {
                    word_04_count: 0,
                    word_06_limit: 0,
                    word_08_base: 0,
                    minimum_depth_byte_12: 1,
                    byte_13: 0x34,
                    byte_14: 0x56,
                    word_1d_flags: 0,
                    word_1f_flags: 0,
                },
            ),
            SpawnedRecord {
                next: None,
                previous: None,
                depth_word_08: 12,
                byte_0a: 0,
                byte_0b: 0x56,
                byte_0c: 0x34,
                map_x_byte_0d: 0,
                map_y_byte_0e: 0,
                variant_index_byte_0f: 3,
                flags_10: 0,
                category_index_byte_12: 2,
                family_selector_byte_13: 9,
                child_head: None,
            }
        );
    }

    #[test]
    fn insert_spawned_record_after_head_matches_original_first_record() {
        let mut records = Vec::new();
        let mut head = None;

        assert_eq!(
            insert_spawned_record_after_head(&mut records, &mut head, SpawnedRecord::default()),
            0
        );

        assert_eq!(head, Some(0));
        assert_eq!(records[0].next, None);
        assert_eq!(records[0].previous, None);
        assert_eq!(records[0].flags_10, 0);
    }

    #[test]
    fn insert_spawned_record_after_head_matches_original_head_insertion() {
        let mut records = Vec::new();
        let mut head = None;

        insert_spawned_record_after_head(&mut records, &mut head, SpawnedRecord::default());
        insert_spawned_record_after_head(&mut records, &mut head, SpawnedRecord::default());
        insert_spawned_record_after_head(&mut records, &mut head, SpawnedRecord::default());

        assert_eq!(head, Some(0));
        assert_eq!(records[0].next, Some(2));
        assert_eq!(records[0].previous, None);
        assert_eq!(records[0].flags_10, SPAWN_RECORD_LINK_CHANGED_FLAG);

        assert_eq!(records[2].next, Some(1));
        assert_eq!(records[2].previous, Some(0));
        assert_eq!(records[2].flags_10, SPAWN_RECORD_LINK_CHANGED_FLAG);

        assert_eq!(records[1].next, None);
        assert_eq!(records[1].previous, Some(2));
        assert_eq!(records[1].flags_10, 0);
    }

    #[test]
    fn unlink_spawned_record_plans_child_then_record_cleanup() {
        let mut records = [
            SpawnedRecord {
                next: Some(1),
                ..SpawnedRecord::default()
            },
            SpawnedRecord {
                next: Some(2),
                previous: Some(0),
                child_head: Some(7),
                ..SpawnedRecord::default()
            },
            SpawnedRecord {
                previous: Some(1),
                ..SpawnedRecord::default()
            },
        ];

        assert_eq!(
            unlink_spawned_record_and_plan_cleanup(&mut records, 1),
            Some(SpawnedRecordRemovalCleanup {
                previous_neighbor_updated: Some(0),
                next_neighbor_updated: Some(2),
                cleanup_steps: [
                    SpawnedRecordCleanupStep::CleanupOwnedChildChain {
                        child_head: Some(7),
                    },
                    SpawnedRecordCleanupStep::CleanupSpawnedRecord { record_index: 1 },
                ],
                dos_return: 0,
            })
        );

        assert_eq!(records[0].next, Some(2));
        assert_eq!(records[2].previous, Some(0));
        assert_eq!(records[1].previous, Some(0));
        assert_eq!(records[1].next, Some(2));
    }

    #[test]
    fn unlink_spawned_record_handles_head_and_tail_neighbors() {
        let mut head_records = [
            SpawnedRecord {
                next: Some(1),
                child_head: Some(4),
                ..SpawnedRecord::default()
            },
            SpawnedRecord {
                previous: Some(0),
                ..SpawnedRecord::default()
            },
        ];

        let head_cleanup = unlink_spawned_record_and_plan_cleanup(&mut head_records, 0).unwrap();
        assert_eq!(head_cleanup.previous_neighbor_updated, None);
        assert_eq!(head_cleanup.next_neighbor_updated, Some(1));
        assert_eq!(head_records[1].previous, None);

        let mut tail_records = [
            SpawnedRecord {
                next: Some(1),
                ..SpawnedRecord::default()
            },
            SpawnedRecord {
                previous: Some(0),
                ..SpawnedRecord::default()
            },
        ];

        let tail_cleanup = unlink_spawned_record_and_plan_cleanup(&mut tail_records, 1).unwrap();
        assert_eq!(tail_cleanup.previous_neighbor_updated, Some(0));
        assert_eq!(tail_cleanup.next_neighbor_updated, None);
        assert_eq!(tail_records[0].next, None);
    }

    #[test]
    fn unlink_spawned_record_rejects_invalid_neighbor_without_mutation() {
        let mut records = [
            SpawnedRecord {
                next: Some(1),
                ..SpawnedRecord::default()
            },
            SpawnedRecord {
                next: Some(99),
                previous: Some(0),
                ..SpawnedRecord::default()
            },
        ];
        let original = records;

        assert_eq!(
            unlink_spawned_record_and_plan_cleanup(&mut records, 1),
            None
        );
        assert_eq!(records, original);
        assert_eq!(
            unlink_spawned_record_and_plan_cleanup(&mut records, 99),
            None
        );
        assert_eq!(records, original);
    }

    #[test]
    fn allocate_generic_spawn_child_matches_original_field_mapping() {
        let mut children = Vec::new();

        assert_eq!(
            allocate_detached_spawn_child(
                &mut children,
                SpawnEffectSpec {
                    word_08: 0x1111,
                    word_0a: 0x2222,
                    word_0e: 0x3333,
                    word_10: 0x4444,
                    word_12: 0x5555,
                },
            ),
            0
        );

        assert_eq!(
            children[0],
            SpawnChildRecord {
                next: None,
                previous: None,
                word_08: 0x1111,
                word_0a: 0x2222,
                word_0c: 0,
                word_0e: 0x3333,
                word_10: 0x4444,
                word_12: 0x5555,
            }
        );
    }

    #[test]
    fn append_spawn_child_matches_original_empty_head() {
        let mut children = vec![SpawnChildRecord {
            word_0c: 0x0040,
            word_08: 0x1111,
            ..SpawnChildRecord::default()
        }];
        let mut child_head = None;

        assert!(append_spawn_child(
            &mut child_head,
            &mut children,
            0,
            0x0001,
        ));

        assert_eq!(child_head, Some(0));
        assert_eq!(children[0].word_0c, 0x0041);
        assert_eq!(children[0].next, None);
        assert_eq!(children[0].previous, None);
    }

    #[test]
    fn append_spawn_child_matches_original_nonempty_tail_append() {
        let mut children = vec![
            SpawnChildRecord {
                next: Some(1),
                previous: None,
                word_08: 0x1000,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: None,
                previous: Some(0),
                word_08: 0x2000,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: None,
                previous: None,
                word_08: 0x3000,
                word_0c: 0x0004,
                ..SpawnChildRecord::default()
            },
        ];
        let mut child_head = Some(0);

        assert!(append_spawn_child(
            &mut child_head,
            &mut children,
            2,
            0x0001,
        ));

        assert_eq!(child_head, Some(0));
        assert_eq!(children[0].next, Some(1));
        assert_eq!(children[1].next, Some(2));
        assert_eq!(children[2].next, None);
        assert_eq!(children[2].previous, Some(1));
        assert_eq!(children[2].word_0c, 0x0005);
    }

    #[test]
    fn append_spawn_child_matches_original_rejects_invalid_child_index() {
        let mut children = Vec::new();
        let mut child_head = None;

        assert!(!append_spawn_child(&mut child_head, &mut children, 0, 1,));
        assert_eq!(child_head, None);
    }

    #[test]
    fn allocate_spawn_child_matches_original_empty_parent_child_list() {
        let mut parent = SpawnedRecord::default();
        let mut children = Vec::new();

        assert_eq!(
            prepend_spawn_child(
                &mut parent,
                &mut children,
                SpawnEffectSpec {
                    word_08: 0x1111,
                    word_0a: 0x2222,
                    word_0e: 0x3333,
                    word_10: 0x4444,
                    word_12: 0x5555,
                },
            ),
            0
        );

        assert_eq!(parent.child_head, Some(0));
        assert_eq!(
            children[0],
            SpawnChildRecord {
                next: None,
                previous: None,
                word_08: 0x1111,
                word_0a: 0x2222,
                word_0c: 0,
                word_0e: 0x3333,
                word_10: 0x4444,
                word_12: 0x5555,
            }
        );
    }

    #[test]
    fn allocate_spawn_child_matches_original_prepends_and_fixes_old_previous() {
        let mut parent = SpawnedRecord {
            child_head: Some(0),
            ..SpawnedRecord::default()
        };
        let mut children = vec![SpawnChildRecord {
            next: None,
            previous: None,
            word_08: 0xaaaa,
            word_0a: 0xbbbb,
            word_0c: 0xcccc,
            word_0e: 0xdddd,
            word_10: 0xeeee,
            word_12: 0xffff,
        }];

        assert_eq!(
            prepend_spawn_child(
                &mut parent,
                &mut children,
                SpawnEffectSpec {
                    word_08: 0x0004,
                    word_0a: 0x0005,
                    word_0e: 0x0006,
                    word_10: 0x0007,
                    word_12: 0x0008,
                },
            ),
            1
        );

        assert_eq!(parent.child_head, Some(1));
        assert_eq!(children[1].next, Some(0));
        assert_eq!(children[1].previous, None);
        assert_eq!(children[0].previous, Some(1));
        assert_eq!(children[0].next, None);
    }

    #[test]
    fn allocate_spawn_child_matches_original_preserves_existing_child_chain() {
        let mut parent = SpawnedRecord {
            child_head: Some(0),
            ..SpawnedRecord::default()
        };
        let mut children = vec![
            SpawnChildRecord {
                next: Some(1),
                previous: None,
                word_08: 0x1000,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: None,
                previous: Some(0),
                word_08: 0x2000,
                ..SpawnChildRecord::default()
            },
        ];

        let new_index = prepend_spawn_child(
            &mut parent,
            &mut children,
            SpawnEffectSpec {
                word_08: 0x3000,
                word_0a: 0,
                word_0e: 0,
                word_10: 0,
                word_12: 0,
            },
        );

        assert_eq!(new_index, 2);
        assert_eq!(parent.child_head, Some(2));
        assert_eq!(children[2].next, Some(0));
        assert_eq!(children[0].previous, Some(2));
        assert_eq!(children[0].next, Some(1));
        assert_eq!(children[1].previous, Some(0));
        assert_eq!(children[1].next, None);
    }

    #[test]
    fn primary_spawn_effect_matches_original_primary_effect_child() {
        assert_eq!(
            primary_spawn_effect(SpawnVariantRecord::default(), |_| 99),
            None
        );

        let rolls = [3, 4];
        let mut index = 0;
        let effect = primary_spawn_effect(
            SpawnVariantRecord {
                word_04_count: 2,
                word_06_limit: 6,
                word_08_base: 10,
                word_1f_flags: SPAWN_VARIANT_FLAG_PRIMARY_EFFECT,
                ..SpawnVariantRecord::default()
            },
            |limit| {
                assert_eq!(limit, 6);
                let roll = rolls[index];
                index += 1;
                roll
            },
        );

        assert_eq!(
            effect,
            Some(SpawnEffectSpec {
                word_08: SPAWN_EFFECT_CODE_PRIMARY,
                word_0a: 0,
                word_0e: SPAWN_EFFECT_CODE_PRIMARY,
                word_10: 0,
                word_12: 17,
            })
        );
        assert_eq!(index, 2);
    }

    #[test]
    fn resolve_spawn_effect_word_index_matches_original_effect_argument_resolution() {
        let words = [7, 8, 0, 9, 0, 0];

        assert_eq!(resolve_spawn_effect_word_index(3, &words, 1), 3);
        assert_eq!(resolve_spawn_effect_word_index(-1, &words, 2), 1);
        assert_eq!(resolve_spawn_effect_word_index(-1, &[0], 1), 0);
        assert_eq!(resolve_spawn_effect_word_index(-1, &[], 1), 0);
    }

    #[test]
    fn update_spawned_record_roll_byte_matches_original_base_plus_roll() {
        let mut record = SpawnedRecord {
            depth_word_08: 12,
            ..SpawnedRecord::default()
        };

        update_spawned_record_roll_byte(&mut record, SpawnVariantRecord::default(), 5);
        assert_eq!(record.byte_0a, 0x0f);

        update_spawned_record_roll_byte(
            &mut record,
            SpawnVariantRecord {
                byte_13: 34,
                ..SpawnVariantRecord::default()
            },
            7,
        );
        assert_eq!(record.byte_0a, 12);
    }

    #[test]
    fn spawn_word_list_effect_matches_original_variant_list_child() {
        let words = [4, 2, 0];
        let table = [
            SpawnEffectTableRecord::default(),
            SpawnEffectTableRecord::default(),
            SpawnEffectTableRecord {
                word_00: 0x1234,
                word_08_count: 2,
                word_0a_limit: 4,
                word_0c_base: 5,
            },
        ];
        let rolls = [3, 2];
        let mut index = 0;

        let effect = spawn_word_list_effect(&words, 1, &table, |limit| {
            assert_eq!(limit, 4);
            let roll = rolls[index];
            index += 1;
            roll
        });

        assert_eq!(
            effect,
            Some(SpawnWordListEffect {
                byte_0a_add: 10,
                effect: SpawnEffectSpec {
                    word_08: SPAWN_EFFECT_CODE_WORD_LIST,
                    word_0a: 0,
                    word_0e: 0,
                    word_10: 0,
                    word_12: 0x1234,
                },
            })
        );
        assert_eq!(index, 2);
        assert_eq!(spawn_word_list_effect(&words, 99, &table, |_| 1), None);
    }

    #[test]
    fn byte_flag_spawn_effect_matches_original_byte_effect_child() {
        assert_eq!(
            byte_flag_spawn_effect(SpawnVariantRecord::default(), |_| 99),
            None
        );

        let rolls = [1, 2, 3];
        let mut index = 0;
        let effect = byte_flag_spawn_effect(
            SpawnVariantRecord {
                word_1f_flags: SPAWN_VARIANT_FLAG_BYTE_EFFECT | 3,
                ..SpawnVariantRecord::default()
            },
            |limit| {
                assert_eq!(limit, 4);
                let roll = rolls[index];
                index += 1;
                roll
            },
        );

        assert_eq!(
            effect,
            Some(SpawnEffectSpec {
                word_08: SPAWN_EFFECT_CODE_BYTE_FLAG,
                word_0a: 0,
                word_0e: 0,
                word_10: 0,
                word_12: 6,
            })
        );
        assert_eq!(index, 3);
    }

    #[test]
    fn variant_preserves_default_record_flag_matches_original_default_record_flag_gate() {
        assert!(variant_preserves_default_record_flag(
            SpawnVariantRecord::default()
        ));
        assert!(!variant_preserves_default_record_flag(SpawnVariantRecord {
            word_1f_flags: SPAWN_VARIANT_FLAG_SUPPRESSES_DEFAULT_RECORD_FLAG,
            ..SpawnVariantRecord::default()
        }));
    }

    #[test]
    fn apply_initial_spawn_effects_matches_original_full_effect_path() {
        let mut record = SpawnedRecord {
            depth_word_08: 6,
            ..SpawnedRecord::default()
        };
        let mut children = Vec::new();
        let variant = SpawnVariantRecord {
            word_04_count: 1,
            word_06_limit: 10,
            word_08_base: 5,
            byte_13: 20,
            word_1f_flags: SPAWN_VARIANT_FLAG_PRIMARY_EFFECT
                | SPAWN_VARIANT_FLAG_BYTE_EFFECT
                | 0x0002,
            ..SpawnVariantRecord::default()
        };
        let effect_table = [
            SpawnEffectTableRecord::default(),
            SpawnEffectTableRecord {
                word_00: 0x1234,
                word_08_count: 1,
                word_0a_limit: 5,
                word_0c_base: 7,
            },
        ];
        let expected_limits = [10, 1, 6, 5, 4, 4];
        let rolls = [3, 1, 2, 4, 1, 2];
        let mut roll_index = 0;

        assert_eq!(
            apply_initial_spawn_effects(
                &mut record,
                &mut children,
                variant,
                &[1, 0],
                &effect_table,
                -1,
                |limit| {
                    assert_eq!(limit, expected_limits[roll_index]);
                    let roll = rolls[roll_index];
                    roll_index += 1;
                    roll
                },
            ),
            InitialSpawnEffectsResult {
                effect_word_index: 0,
                allocated_children: 3,
            }
        );

        assert_eq!(roll_index, rolls.len());
        assert_eq!(record.byte_0a, 17);
        assert_eq!(record.flags_10, 0x0008);
        assert_eq!(record.child_head, Some(2));

        assert_eq!(children[2].next, Some(1));
        assert_eq!(children[2].previous, None);
        assert_eq!(children[2].word_08, SPAWN_EFFECT_CODE_BYTE_FLAG);
        assert_eq!(children[2].word_12, 3);

        assert_eq!(children[1].next, Some(0));
        assert_eq!(children[1].previous, Some(2));
        assert_eq!(children[1].word_08, SPAWN_EFFECT_CODE_WORD_LIST);
        assert_eq!(children[1].word_12, 0x1234);

        assert_eq!(children[0].next, None);
        assert_eq!(children[0].previous, Some(1));
        assert_eq!(children[0].word_08, SPAWN_EFFECT_CODE_PRIMARY);
        assert_eq!(children[0].word_0e, SPAWN_EFFECT_CODE_PRIMARY);
        assert_eq!(children[0].word_12, 8);
    }

    #[test]
    fn apply_initial_spawn_effects_matches_original_empty_word_list_and_flag_skip() {
        let mut record = SpawnedRecord {
            depth_word_08: 5,
            flags_10: 0x0100,
            ..SpawnedRecord::default()
        };
        let mut children = Vec::new();
        let mut roll_count = 0;

        assert_eq!(
            apply_initial_spawn_effects(
                &mut record,
                &mut children,
                SpawnVariantRecord {
                    word_1f_flags: SPAWN_VARIANT_FLAG_SUPPRESSES_DEFAULT_RECORD_FLAG,
                    ..SpawnVariantRecord::default()
                },
                &[],
                &[],
                -1,
                |limit| {
                    roll_count += 1;
                    assert_eq!(limit, 5);
                    3
                },
            ),
            InitialSpawnEffectsResult {
                effect_word_index: 0,
                allocated_children: 0,
            }
        );

        assert_eq!(roll_count, 1);
        assert_eq!(record.byte_0a, 13);
        assert_eq!(record.flags_10, 0x0100);
        assert_eq!(record.child_head, None);
        assert!(children.is_empty());
    }

    #[test]
    fn selector_skips_remaining_spawn_effects_matches_original_selector_gate() {
        assert!(!selector_skips_remaining_spawn_effects(3));
        assert!(selector_skips_remaining_spawn_effects(4));
        assert!(selector_skips_remaining_spawn_effects(5));
        assert!(selector_skips_remaining_spawn_effects(6));
        assert!(!selector_skips_remaining_spawn_effects(7));
    }

    #[test]
    fn apply_random_spawn_effects_matches_original_selector_skip() {
        let mut record = SpawnedRecord {
            flags_10: 0x0040,
            ..SpawnedRecord::default()
        };
        let mut children = Vec::new();

        assert_eq!(
            apply_random_spawn_effects(
                &mut record,
                &mut children,
                SpawnVariantRecord {
                    word_1f_flags: SPAWN_VARIANT_FLAG_PRIMARY_EFFECT,
                    word_1d_flags: SPAWN_VARIANT_WORD_1D_FLAG_PAIRED_RANDOM_EFFECT,
                    ..SpawnVariantRecord::default()
                },
                5,
                9,
                |_| panic!("selector skip should not roll"),
            ),
            RandomSpawnEffectsResult {
                allocated_children: 0,
                jump_to_finalization: false,
                skipped_by_selector: true,
            }
        );

        assert_eq!(record.flags_10, 0x0040);
        assert!(children.is_empty());
    }

    #[test]
    fn apply_random_spawn_effects_matches_original_primary_jump() {
        let mut record = SpawnedRecord::default();
        let mut children = Vec::new();
        let expected_limits = [
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
            2,
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
        ];
        let rolls = [13, 2, 10];
        let mut roll_index = 0;

        assert_eq!(
            apply_random_spawn_effects(
                &mut record,
                &mut children,
                SpawnVariantRecord {
                    word_1f_flags: SPAWN_VARIANT_FLAG_PRIMARY_EFFECT,
                    word_1d_flags: SPAWN_VARIANT_WORD_1D_FLAG_PAIRED_RANDOM_EFFECT,
                    ..SpawnVariantRecord::default()
                },
                3,
                8,
                |limit| {
                    assert_eq!(limit, expected_limits[roll_index]);
                    let roll = rolls[roll_index];
                    roll_index += 1;
                    roll
                },
            ),
            RandomSpawnEffectsResult {
                allocated_children: 1,
                jump_to_finalization: true,
                skipped_by_selector: false,
            }
        );

        assert_eq!(roll_index, rolls.len());
        assert_eq!(record.flags_10, SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT);
        assert_eq!(record.child_head, Some(0));
        assert_eq!(children[0].word_08, SPAWN_EFFECT_CODE_PRIMARY_RANDOM);
        assert_eq!(children[0].word_0e, SPAWN_EFFECT_LINK_PRIMARY_RANDOM);
        assert_eq!(children[0].word_12, 2);
    }

    #[test]
    fn apply_random_spawn_effects_matches_original_paired_after_primary_gate_failure() {
        let mut record = SpawnedRecord::default();
        let mut children = Vec::new();
        let expected_limits = [
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
            3,
            3,
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
        ];
        let rolls = [14, 13, 2, 1, 11];
        let mut roll_index = 0;

        assert_eq!(
            apply_random_spawn_effects(
                &mut record,
                &mut children,
                SpawnVariantRecord {
                    word_1f_flags: SPAWN_VARIANT_FLAG_PRIMARY_EFFECT,
                    word_1d_flags: SPAWN_VARIANT_WORD_1D_FLAG_PAIRED_RANDOM_EFFECT,
                    ..SpawnVariantRecord::default()
                },
                3,
                9,
                |limit| {
                    assert_eq!(limit, expected_limits[roll_index]);
                    let roll = rolls[roll_index];
                    roll_index += 1;
                    roll
                },
            ),
            RandomSpawnEffectsResult {
                allocated_children: 2,
                jump_to_finalization: false,
                skipped_by_selector: false,
            }
        );

        assert_eq!(roll_index, rolls.len());
        assert_eq!(record.flags_10, SPAWN_RECORD_FLAG_PAIRED_RANDOM_EFFECT);
        assert_eq!(record.child_head, Some(1));
        assert_eq!(children[1].next, Some(0));
        assert_eq!(children[1].word_08, SPAWN_EFFECT_CODE_PAIR_RANDOM_B);
        assert_eq!(children[1].word_0e, SPAWN_EFFECT_LINK_PAIR_RANDOM_B);
        assert_eq!(children[1].word_12, 1);
        assert_eq!(children[0].previous, Some(1));
        assert_eq!(children[0].word_08, SPAWN_EFFECT_CODE_PAIR_RANDOM_A);
        assert_eq!(children[0].word_0e, SPAWN_EFFECT_LINK_PAIR_RANDOM_A);
        assert_eq!(children[0].word_12, 5);
    }

    #[test]
    fn apply_random_spawn_effects_matches_original_primary_then_paired() {
        let mut record = SpawnedRecord::default();
        let mut children = Vec::new();
        let expected_limits = [
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
            3,
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
            3,
            4,
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
        ];
        let rolls = [13, 3, 11, 13, 2, 3, 10];
        let mut roll_index = 0;

        assert_eq!(
            apply_random_spawn_effects(
                &mut record,
                &mut children,
                SpawnVariantRecord {
                    word_1f_flags: SPAWN_VARIANT_FLAG_PRIMARY_EFFECT,
                    word_1d_flags: SPAWN_VARIANT_WORD_1D_FLAG_PAIRED_RANDOM_EFFECT,
                    ..SpawnVariantRecord::default()
                },
                3,
                12,
                |limit| {
                    assert_eq!(limit, expected_limits[roll_index]);
                    let roll = rolls[roll_index];
                    roll_index += 1;
                    roll
                },
            ),
            RandomSpawnEffectsResult {
                allocated_children: 3,
                jump_to_finalization: true,
                skipped_by_selector: false,
            }
        );

        assert_eq!(roll_index, rolls.len());
        assert_eq!(
            record.flags_10,
            SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT | SPAWN_RECORD_FLAG_PAIRED_RANDOM_EFFECT
        );
        assert_eq!(record.child_head, Some(2));
        assert_eq!(children[2].word_08, SPAWN_EFFECT_CODE_PAIR_RANDOM_B);
        assert_eq!(children[2].word_12, 3);
        assert_eq!(children[2].next, Some(1));
        assert_eq!(children[1].word_08, SPAWN_EFFECT_CODE_PAIR_RANDOM_A);
        assert_eq!(children[1].word_12, 6);
        assert_eq!(children[1].next, Some(0));
        assert_eq!(children[0].word_08, SPAWN_EFFECT_CODE_PRIMARY_RANDOM);
        assert_eq!(children[0].word_12, 3);
        assert_eq!(children[0].next, None);
    }

    #[test]
    fn apply_random_spawn_effects_matches_original_low_depth_paired_magnitudes() {
        let mut record = SpawnedRecord::default();
        let mut children = Vec::new();
        let expected_limits = [SPAWN_EFFECT_GATE_ROLL_LIMIT, SPAWN_EFFECT_GATE_ROLL_LIMIT];
        let rolls = [13, 10];
        let mut roll_index = 0;

        assert_eq!(
            apply_random_spawn_effects(
                &mut record,
                &mut children,
                SpawnVariantRecord {
                    word_1d_flags: SPAWN_VARIANT_WORD_1D_FLAG_PAIRED_RANDOM_EFFECT,
                    ..SpawnVariantRecord::default()
                },
                3,
                2,
                |limit| {
                    assert_eq!(limit, expected_limits[roll_index]);
                    let roll = rolls[roll_index];
                    roll_index += 1;
                    roll
                },
            ),
            RandomSpawnEffectsResult {
                allocated_children: 2,
                jump_to_finalization: true,
                skipped_by_selector: false,
            }
        );

        assert_eq!(roll_index, rolls.len());
        assert_eq!(record.flags_10, SPAWN_RECORD_FLAG_PAIRED_RANDOM_EFFECT);
        assert_eq!(children[0].word_12, 0);
        assert_eq!(children[1].word_12, 0);
    }

    #[test]
    fn primary_random_spawn_effect_matches_original_primary_random_branch() {
        let variant = SpawnVariantRecord {
            word_1f_flags: SPAWN_VARIANT_FLAG_PRIMARY_EFFECT,
            ..SpawnVariantRecord::default()
        };

        assert_eq!(
            primary_random_spawn_effect(SpawnVariantRecord::default(), 6, 1, 2, 1),
            None
        );
        assert_eq!(primary_random_spawn_effect(variant, 6, 14, 2, 1), None);
        assert_eq!(
            primary_random_spawn_effect(variant, 2, 13, 99, 11),
            Some(SpawnRandomEffectPlan {
                record_flag: SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT,
                effects: [
                    Some(SpawnEffectSpec {
                        word_08: SPAWN_EFFECT_CODE_PRIMARY_RANDOM,
                        word_0a: 0,
                        word_0e: SPAWN_EFFECT_LINK_PRIMARY_RANDOM,
                        word_10: 0,
                        word_12: 0,
                    }),
                    None,
                ],
                jump_to_finalization: false,
            })
        );
        assert_eq!(
            primary_random_spawn_effect(variant, 8, 13, 2, 10),
            Some(SpawnRandomEffectPlan {
                record_flag: SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT,
                effects: [
                    Some(SpawnEffectSpec {
                        word_08: SPAWN_EFFECT_CODE_PRIMARY_RANDOM,
                        word_0a: 0,
                        word_0e: SPAWN_EFFECT_LINK_PRIMARY_RANDOM,
                        word_10: 0,
                        word_12: 2,
                    }),
                    None,
                ],
                jump_to_finalization: true,
            })
        );
    }

    #[test]
    fn paired_random_spawn_effect_matches_original_paired_random_branch() {
        let variant = SpawnVariantRecord {
            word_1d_flags: SPAWN_VARIANT_WORD_1D_FLAG_PAIRED_RANDOM_EFFECT,
            ..SpawnVariantRecord::default()
        };

        assert_eq!(
            paired_random_spawn_effect(SpawnVariantRecord::default(), 9, 1, 1, 1, 1),
            None
        );
        assert_eq!(paired_random_spawn_effect(variant, 9, 14, 1, 1, 1), None);
        assert_eq!(
            paired_random_spawn_effect(variant, 2, 13, 99, 88, 11),
            Some(SpawnRandomEffectPlan {
                record_flag: SPAWN_RECORD_FLAG_PAIRED_RANDOM_EFFECT,
                effects: [
                    Some(SpawnEffectSpec {
                        word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_A,
                        word_0a: 0,
                        word_0e: SPAWN_EFFECT_LINK_PAIR_RANDOM_A,
                        word_10: 0,
                        word_12: 0,
                    }),
                    Some(SpawnEffectSpec {
                        word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_B,
                        word_0a: 0,
                        word_0e: SPAWN_EFFECT_LINK_PAIR_RANDOM_B,
                        word_10: 0,
                        word_12: 0,
                    }),
                ],
                jump_to_finalization: false,
            })
        );
        assert_eq!(
            paired_random_spawn_effect(variant, 9, 13, 2, 3, 10),
            Some(SpawnRandomEffectPlan {
                record_flag: SPAWN_RECORD_FLAG_PAIRED_RANDOM_EFFECT,
                effects: [
                    Some(SpawnEffectSpec {
                        word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_A,
                        word_0a: 0,
                        word_0e: SPAWN_EFFECT_LINK_PAIR_RANDOM_A,
                        word_10: 0,
                        word_12: 5,
                    }),
                    Some(SpawnEffectSpec {
                        word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_B,
                        word_0a: 0,
                        word_0e: SPAWN_EFFECT_LINK_PAIR_RANDOM_B,
                        word_10: 0,
                        word_12: 3,
                    }),
                ],
                jump_to_finalization: true,
            })
        );
    }

    #[test]
    fn spawn_group_item_count_matches_original_zero_delimited_scan() {
        assert_eq!(spawn_group_item_count(&[]), 0);
        assert_eq!(spawn_group_item_count(&[0]), 0);
        assert_eq!(spawn_group_item_count(&[7, 8, 0, 9, 0, 0, 10]), 3);
        assert_eq!(spawn_group_item_count(&[7, 8]), 2);
    }

    #[test]
    fn spawn_child_group_count_for_depth_matches_original_depth_scan() {
        let definitions = [
            SpawnChildDefinition {
                minimum_depth_word_06: 0,
            },
            SpawnChildDefinition {
                minimum_depth_word_06: 1,
            },
            SpawnChildDefinition {
                minimum_depth_word_06: 3,
            },
            SpawnChildDefinition {
                minimum_depth_word_06: 10,
            },
        ];
        let words = [1, 2, 0, 3, 0, 0];

        assert_eq!(spawn_child_group_count_for_depth(&[], &definitions, 10), 0);
        assert_eq!(spawn_child_group_count_for_depth(&[0], &definitions, 10), 0);
        assert_eq!(
            spawn_child_group_count_for_depth(&words, &definitions, 0),
            0
        );
        assert_eq!(
            spawn_child_group_count_for_depth(&words, &definitions, 5),
            1
        );
        assert_eq!(
            spawn_child_group_count_for_depth(&words, &definitions, 10),
            2
        );
    }

    #[test]
    fn spawn_child_group_word_index_matches_original_group_scan() {
        let words = [11, 12, 0, 13, 0, 14, 15, 16, 0, 0];

        assert_eq!(spawn_child_group_word_index(&words, 0), 0);
        assert_eq!(spawn_child_group_word_index(&words, 1), 0);
        assert_eq!(spawn_child_group_word_index(&words, 2), 3);
        assert_eq!(spawn_child_group_word_index(&words, 3), 5);
        assert_eq!(spawn_child_group_word_index(&words, 4), 0);
        assert_eq!(spawn_child_group_word_index(&[], 1), 0);
    }

    #[test]
    fn resolve_spawn_child_group_word_index_matches_original_child_group_argument_resolution() {
        let definitions = [
            SpawnChildDefinition {
                minimum_depth_word_06: 0,
            },
            SpawnChildDefinition {
                minimum_depth_word_06: 1,
            },
            SpawnChildDefinition {
                minimum_depth_word_06: 3,
            },
        ];
        let words = [1, 0, 2, 0, 0];

        assert_eq!(
            resolve_spawn_child_group_word_index(4, &words, &definitions, 1, 1),
            Some(4)
        );
        assert_eq!(
            resolve_spawn_child_group_word_index(-1, &words, &definitions, 2, 2),
            Some(2)
        );
        assert_eq!(
            resolve_spawn_child_group_word_index(-1, &words, &definitions, 0, 1),
            None
        );
        assert_eq!(
            resolve_spawn_child_group_word_index(-1, &[0], &definitions, 10, 1),
            None
        );
    }

    #[test]
    fn spawn_descriptor_child_spec_matches_original_descriptor_allocation_args() {
        assert_eq!(
            spawn_descriptor_child_spec(
                SpawnDescriptorRecord {
                    word_00: 0x1234,
                    word_02: 0x0022,
                    word_04: 0x0044,
                    word_06: 0x0066,
                    word_08_next: 0,
                },
                7,
                0x9999,
            ),
            SpawnDescriptorChildSpec {
                word_08: 0x1234,
                word_0a: 0x0022,
                word_0e: 0x0044,
                word_10: 0,
                word_12: 0x0066,
                append_flag: 0,
                next_descriptor_index: None,
            }
        );
    }

    #[test]
    fn spawn_descriptor_child_spec_matches_original_high_bit_descriptor_args() {
        assert_eq!(
            spawn_descriptor_child_spec(
                SpawnDescriptorRecord {
                    word_00: SPAWN_DESCRIPTOR_HIGH_BIT | 0x0002,
                    word_02: 0x0022,
                    word_04: 0x0044,
                    word_06: 0x0066,
                    word_08_next: 4,
                },
                7,
                0x5555,
            ),
            SpawnDescriptorChildSpec {
                word_08: SPAWN_DESCRIPTOR_HIGH_BIT | 0x0002,
                word_0a: 0x0022,
                word_0e: 0x0044,
                word_10: 0x5555,
                word_12: 7,
                append_flag: SPAWN_DESCRIPTOR_APPEND_CONTINUES_FLAG,
                next_descriptor_index: Some(4),
            }
        );
        assert_eq!(
            (SPAWN_DESCRIPTOR_HIGH_BIT | 0x0002) & SPAWN_DESCRIPTOR_INDEX_MASK,
            2
        );
    }

    #[test]
    fn spawn_descriptor_child_spec_effect_matches_allocated_child_payload() {
        assert_eq!(
            spawn_descriptor_child_spec(
                SpawnDescriptorRecord {
                    word_00: 0x1234,
                    word_02: 0x0022,
                    word_04: 0x0044,
                    word_06: 0x0066,
                    word_08_next: 0,
                },
                7,
                0x9999,
            )
            .effect(),
            SpawnEffectSpec {
                word_08: 0x1234,
                word_0a: 0x0022,
                word_0e: 0x0044,
                word_10: 0,
                word_12: 0x0066,
            }
        );
    }

    #[test]
    fn spawn_descriptor_status_effect_spec_uses_descriptor_callback_when_present() {
        assert_eq!(
            spawn_descriptor_status_effect_spec(
                SpawnDescriptorRecord {
                    word_00: 0x1234,
                    word_02: 0x0022,
                    word_04: 0x0044,
                    word_06: 0x0066,
                    word_08_next: 0x0088,
                },
                0x5555,
                0x00aa,
                0x00bb,
            ),
            SpawnEffectSpec {
                word_08: 0x1234,
                word_0a: 0x0022,
                word_0e: 0x0044,
                word_10: 0,
                word_12: 0x5555,
            }
        );
    }

    #[test]
    fn spawn_descriptor_status_effect_spec_uses_high_bit_fallback_status_words() {
        assert_eq!(
            spawn_descriptor_status_effect_spec(
                SpawnDescriptorRecord {
                    word_00: SPAWN_DESCRIPTOR_HIGH_BIT | 0x0007,
                    word_02: 0,
                    word_04: 0x040a,
                    word_06: 0x0066,
                    word_08_next: 0,
                },
                0x0028,
                0x00aa,
                0x00bb,
            ),
            SpawnEffectSpec {
                word_08: SPAWN_DESCRIPTOR_HIGH_BIT | 0x0007,
                word_0a: 0x00aa,
                word_0e: 0x040a,
                word_10: 0x00bb,
                word_12: 0x0028,
            }
        );
        assert_eq!(
            (SPAWN_DESCRIPTOR_HIGH_BIT | 0x0007) & SPAWN_DESCRIPTOR_INDEX_MASK,
            7
        );
    }

    #[test]
    fn prepend_spawn_descriptor_status_effect_prepends_to_existing_status_chain() {
        let mut parent = SpawnedRecord {
            child_head: Some(0),
            ..SpawnedRecord::default()
        };
        let mut children = vec![SpawnChildRecord {
            word_08: 0x040a,
            word_0e: 0x040a,
            word_12: 7,
            ..SpawnChildRecord::default()
        }];

        let new_index = prepend_spawn_descriptor_status_effect(
            &mut parent,
            &mut children,
            SpawnDescriptorRecord {
                word_00: SPAWN_DESCRIPTOR_HIGH_BIT | 0x0007,
                word_02: 0,
                word_04: 0x040a,
                word_06: 0x0066,
                word_08_next: 0,
            },
            0x0028,
            0x00aa,
            0x00bb,
        );

        assert_eq!(new_index, 1);
        assert_eq!(parent.child_head, Some(1));
        assert_eq!(children[1].next, Some(0));
        assert_eq!(children[1].previous, None);
        assert_eq!(children[0].previous, Some(1));
        assert_eq!(children[0].next, None);
        assert_eq!(
            children[1],
            SpawnChildRecord {
                next: Some(0),
                previous: None,
                word_08: SPAWN_DESCRIPTOR_HIGH_BIT | 0x0007,
                word_0a: 0x00aa,
                word_0c: 0,
                word_0e: 0x040a,
                word_10: 0x00bb,
                word_12: 0x0028,
            }
        );
    }

    #[test]
    fn encounter_group_leader_effect_spec_matches_original_fixed_child_fields() {
        assert_eq!(
            encounter_group_leader_effect_spec(0x28, 0x00aa, 0x00bb),
            SpawnEffectSpec {
                word_08: ENCOUNTER_GROUP_LEADER_EFFECT_KIND,
                word_0a: 0x00aa,
                word_0e: ENCOUNTER_GROUP_LEADER_EFFECT_CODE,
                word_10: 0x00bb,
                word_12: 0x0028,
            }
        );
    }

    #[test]
    fn attach_encounter_group_leader_effect_prepends_child_and_plans_control_reset() {
        let mut parent = SpawnedRecord {
            child_head: Some(0),
            ..SpawnedRecord::default()
        };
        let mut children = vec![SpawnChildRecord {
            word_08: 0x040a,
            word_0e: 0x040a,
            word_12: 7,
            ..SpawnChildRecord::default()
        }];

        let outcome =
            attach_encounter_group_leader_effect(&mut parent, &mut children, 0x28, 0x00aa, 0x00bb);

        assert_eq!(
            outcome,
            EncounterGroupLeaderEffectOutcome {
                child_index: 1,
                child_effect: SpawnEffectSpec {
                    word_08: ENCOUNTER_GROUP_LEADER_EFFECT_KIND,
                    word_0a: 0x00aa,
                    word_0e: ENCOUNTER_GROUP_LEADER_EFFECT_CODE,
                    word_10: 0x00bb,
                    word_12: 0x0028,
                },
                control_reset: SpawnControlResetPlan {
                    control_mode: ENCOUNTER_GROUP_LEADER_CONTROL_MODE,
                },
                dos_return: 0,
            }
        );
        assert_eq!(parent.child_head, Some(1));
        assert_eq!(children[1].next, Some(0));
        assert_eq!(children[1].previous, None);
        assert_eq!(children[0].previous, Some(1));
        assert_eq!(children[0].next, None);
        assert_eq!(
            children[1],
            SpawnChildRecord {
                next: Some(0),
                previous: None,
                word_08: ENCOUNTER_GROUP_LEADER_EFFECT_KIND,
                word_0a: 0x00aa,
                word_0c: 0,
                word_0e: ENCOUNTER_GROUP_LEADER_EFFECT_CODE,
                word_10: 0x00bb,
                word_12: 0x0028,
            }
        );
    }

    #[test]
    fn allocate_spawn_descriptor_children_matches_original_single_descriptor() {
        let mut parent = SpawnedRecord::default();
        let mut children = Vec::new();
        let descriptors = [
            SpawnDescriptorRecord::default(),
            SpawnDescriptorRecord::default(),
            SpawnDescriptorRecord {
                word_00: 0x1234,
                word_02: 0x0022,
                word_04: 0x0044,
                word_06: 0x0066,
                word_08_next: 0,
            },
        ];

        assert_eq!(
            allocate_spawn_descriptor_children(
                &mut parent,
                &mut children,
                &[2, 0],
                0,
                &descriptors,
                7,
                |_| panic!("non-high-bit descriptors should not consult extra table"),
            ),
            Some(SpawnDescriptorChildrenAllocationResult {
                allocated_children: 1,
                terminal_group_word_index: 1,
            })
        );

        assert_eq!(parent.child_head, Some(0));
        assert_eq!(
            children[0],
            SpawnChildRecord {
                next: None,
                previous: None,
                word_08: 0x1234,
                word_0a: 0x0022,
                word_0c: 0,
                word_0e: 0x0044,
                word_10: 0,
                word_12: 0x0066,
            }
        );
    }

    #[test]
    fn allocate_spawn_descriptor_children_matches_original_descriptor_chain_and_high_bit() {
        let mut parent = SpawnedRecord::default();
        let mut children = Vec::new();
        let descriptors = [
            SpawnDescriptorRecord::default(),
            SpawnDescriptorRecord {
                word_00: SPAWN_DESCRIPTOR_HIGH_BIT | 0x0002,
                word_02: 0x00aa,
                word_04: 0x00bb,
                word_06: 0x00cc,
                word_08_next: 3,
            },
            SpawnDescriptorRecord::default(),
            SpawnDescriptorRecord {
                word_00: 0x2222,
                word_02: 0x0033,
                word_04: 0x0044,
                word_06: 0x0055,
                word_08_next: 0,
            },
        ];

        assert_eq!(
            allocate_spawn_descriptor_children(
                &mut parent,
                &mut children,
                &[1, 0],
                0,
                &descriptors,
                9,
                |index| (index == 2).then_some(0x5555),
            ),
            Some(SpawnDescriptorChildrenAllocationResult {
                allocated_children: 2,
                terminal_group_word_index: 1,
            })
        );

        assert_eq!(parent.child_head, Some(0));
        assert_eq!(children[0].next, Some(1));
        assert_eq!(children[0].previous, None);
        assert_eq!(children[0].word_08, SPAWN_DESCRIPTOR_HIGH_BIT | 0x0002);
        assert_eq!(children[0].word_0a, 0x00aa);
        assert_eq!(children[0].word_0c, SPAWN_DESCRIPTOR_APPEND_CONTINUES_FLAG);
        assert_eq!(children[0].word_0e, 0x00bb);
        assert_eq!(children[0].word_10, 0x5555);
        assert_eq!(children[0].word_12, 9);

        assert_eq!(children[1].next, None);
        assert_eq!(children[1].previous, Some(0));
        assert_eq!(children[1].word_08, 0x2222);
        assert_eq!(children[1].word_0c, 0);
        assert_eq!(children[1].word_10, 0);
        assert_eq!(children[1].word_12, 0x0055);
    }

    #[test]
    fn allocate_spawn_descriptor_children_matches_original_group_word_loop() {
        let mut parent = SpawnedRecord {
            child_head: Some(0),
            ..SpawnedRecord::default()
        };
        let mut children = vec![SpawnChildRecord {
            word_08: 0x1000,
            ..SpawnChildRecord::default()
        }];
        let descriptors = [
            SpawnDescriptorRecord::default(),
            SpawnDescriptorRecord {
                word_00: 0x2000,
                word_06: 0x2006,
                ..SpawnDescriptorRecord::default()
            },
            SpawnDescriptorRecord {
                word_00: 0x3000,
                word_06: 0x3006,
                ..SpawnDescriptorRecord::default()
            },
        ];

        assert_eq!(
            allocate_spawn_descriptor_children(
                &mut parent,
                &mut children,
                &[1, 2, 0],
                0,
                &descriptors,
                7,
                |_| None,
            ),
            Some(SpawnDescriptorChildrenAllocationResult {
                allocated_children: 2,
                terminal_group_word_index: 2,
            })
        );

        assert_eq!(parent.child_head, Some(0));
        assert_eq!(children[0].next, Some(1));
        assert_eq!(children[1].previous, Some(0));
        assert_eq!(children[1].next, Some(2));
        assert_eq!(children[1].word_08, 0x2000);
        assert_eq!(children[2].previous, Some(1));
        assert_eq!(children[2].next, None);
        assert_eq!(children[2].word_08, 0x3000);
    }

    #[test]
    fn spawn_adventure_object_effects_matches_original_selector_skip_path() {
        let mut records = Vec::new();
        let mut record_head = None;
        let mut children = Vec::new();

        let outcome = spawn_adventure_object_effects(
            &mut records,
            &mut record_head,
            &mut children,
            SpawnTableSelection {
                effective_depth: 5,
                category_index: 1,
                variant_index: 2,
            },
            SpawnVariantRecord {
                byte_13: 20,
                byte_14: 7,
                ..SpawnVariantRecord::default()
            },
            AdventureObjectSpawnArgs {
                family_selector_arg_06: 5,
                effect_word_arg_0e: 0,
                child_group_arg_10: 0,
            },
            empty_adventure_object_spawn_tables(),
            |limit| {
                assert_eq!(limit, 5);
                2
            },
            |_| panic!("selector skip should not allocate descriptor children"),
        )
        .expect("selected adventure object should spawn");

        assert_eq!(
            outcome,
            AdventureObjectSpawnEffectsOutcome {
                record_index: 0,
                initial_effects: InitialSpawnEffectsResult {
                    effect_word_index: 0,
                    allocated_children: 0,
                },
                random_effects: RandomSpawnEffectsResult {
                    allocated_children: 0,
                    jump_to_finalization: false,
                    skipped_by_selector: true,
                },
                descriptor_effects: AdventureObjectDescriptorOutcome::SkippedBySelector,
            }
        );
        assert_eq!(record_head, Some(0));
        assert_eq!(records[0].byte_0a, 6);
        assert_eq!(records[0].byte_0b, 7);
        assert_eq!(records[0].byte_0c, 20);
        assert_eq!(records[0].flags_10, 0x0008);
        assert!(children.is_empty());
    }

    #[test]
    fn spawn_adventure_object_effects_matches_original_random_finalization_jump_path() {
        let mut records = Vec::new();
        let mut record_head = None;
        let mut children = Vec::new();
        let expected_limits = [
            8,
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
            2,
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
        ];
        let rolls = [4, 13, 2, 10];
        let mut roll_index = 0;

        let outcome = spawn_adventure_object_effects(
            &mut records,
            &mut record_head,
            &mut children,
            SpawnTableSelection {
                effective_depth: 8,
                category_index: 0,
                variant_index: 0,
            },
            SpawnVariantRecord {
                word_1f_flags: SPAWN_VARIANT_FLAG_PRIMARY_EFFECT,
                ..SpawnVariantRecord::default()
            },
            AdventureObjectSpawnArgs {
                family_selector_arg_06: 3,
                effect_word_arg_0e: 0,
                child_group_arg_10: 0,
            },
            empty_adventure_object_spawn_tables(),
            |limit| {
                assert_eq!(limit, expected_limits[roll_index]);
                let roll = rolls[roll_index];
                roll_index += 1;
                roll
            },
            |_| panic!("random finalization jump should skip descriptor children"),
        )
        .expect("selected adventure object should spawn");

        assert_eq!(roll_index, rolls.len());
        assert_eq!(
            outcome.descriptor_effects,
            AdventureObjectDescriptorOutcome::SkippedByRandomFinalizationJump
        );
        assert_eq!(
            outcome.random_effects,
            RandomSpawnEffectsResult {
                allocated_children: 1,
                jump_to_finalization: true,
                skipped_by_selector: false,
            }
        );
        assert_eq!(
            records[0].flags_10,
            SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT | 0x0008
        );
        assert_eq!(records[0].child_head, Some(1));
        assert_eq!(children[1].word_08, SPAWN_EFFECT_CODE_PRIMARY_RANDOM);
        assert_eq!(children[1].word_12, 2);
        assert_eq!(children[1].next, Some(0));
        assert_eq!(children[0].word_08, SPAWN_EFFECT_CODE_PRIMARY);
    }

    #[test]
    fn spawn_adventure_object_effects_matches_original_descriptor_then_sign_finalization() {
        let mut records = Vec::new();
        let mut record_head = None;
        let mut children = Vec::new();
        let child_group_words = [1, 0];
        let descriptors = [
            SpawnDescriptorRecord::default(),
            SpawnDescriptorRecord {
                word_00: SPAWN_EFFECT_CODE_RANDOM_SIGN_MARKER,
                ..SpawnDescriptorRecord::default()
            },
        ];
        let expected_limits = [
            8,
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
            2,
            SPAWN_EFFECT_GATE_ROLL_LIMIT,
        ];
        let rolls = [5, 13, 2, 11];
        let mut roll_index = 0;

        let outcome = spawn_adventure_object_effects(
            &mut records,
            &mut record_head,
            &mut children,
            SpawnTableSelection {
                effective_depth: 8,
                category_index: 0,
                variant_index: 0,
            },
            SpawnVariantRecord {
                word_1f_flags: SPAWN_VARIANT_FLAG_PRIMARY_EFFECT,
                ..SpawnVariantRecord::default()
            },
            AdventureObjectSpawnArgs {
                family_selector_arg_06: 3,
                effect_word_arg_0e: 0,
                child_group_arg_10: 0,
            },
            AdventureObjectSpawnTables {
                child_group_words: &child_group_words,
                descriptors: &descriptors,
                ..empty_adventure_object_spawn_tables()
            },
            |limit| {
                assert_eq!(limit, expected_limits[roll_index]);
                let roll = rolls[roll_index];
                roll_index += 1;
                roll
            },
            |_| None,
        )
        .expect("selected adventure object should spawn");

        assert_eq!(roll_index, rolls.len());
        assert_eq!(
            outcome.descriptor_effects,
            AdventureObjectDescriptorOutcome::Allocated(SpawnDescriptorChildrenAllocationResult {
                allocated_children: 1,
                terminal_group_word_index: 1,
            })
        );
        assert_eq!(records[0].child_head, Some(1));
        assert_eq!(children[1].word_08, SPAWN_EFFECT_CODE_PRIMARY_RANDOM);
        assert_eq!(children[1].word_12, 0xfffe);
        assert_eq!(children[1].next, Some(0));
        assert_eq!(children[0].next, Some(2));
        assert_eq!(children[2].previous, Some(0));
        assert_eq!(children[2].word_08, SPAWN_EFFECT_CODE_RANDOM_SIGN_MARKER);
    }

    #[test]
    fn spawn_adventure_object_effects_matches_original_no_eligible_child_group() {
        let mut records = Vec::new();
        let mut record_head = None;
        let mut children = Vec::new();
        let child_group_words = [1, 0, 0];
        let definitions = [
            SpawnChildDefinition::default(),
            SpawnChildDefinition {
                minimum_depth_word_06: 10,
            },
        ];

        let outcome = spawn_adventure_object_effects(
            &mut records,
            &mut record_head,
            &mut children,
            SpawnTableSelection {
                effective_depth: 5,
                category_index: 0,
                variant_index: 0,
            },
            SpawnVariantRecord::default(),
            AdventureObjectSpawnArgs {
                family_selector_arg_06: 3,
                effect_word_arg_0e: 0,
                child_group_arg_10: -1,
            },
            AdventureObjectSpawnTables {
                child_group_words: &child_group_words,
                child_definitions: &definitions,
                ..empty_adventure_object_spawn_tables()
            },
            |limit| {
                assert_eq!(limit, 5);
                1
            },
            |_| panic!("ineligible child group should not allocate descriptor children"),
        )
        .expect("selected adventure object should spawn");

        assert_eq!(
            outcome.descriptor_effects,
            AdventureObjectDescriptorOutcome::NoEligibleGroup
        );
        assert_eq!(records[0].flags_10, 0x0008);
        assert!(children.is_empty());
    }

    #[test]
    fn spawn_adventure_object_matches_original_explicit_table_indices() {
        let mut records = Vec::new();
        let mut record_head = None;
        let mut children = Vec::new();
        let variants = [SpawnVariantRecord {
            byte_13: 10,
            byte_14: 4,
            ..SpawnVariantRecord::default()
        }];
        let categories = [
            SpawnCategoryRecord {
                sentinel_byte_00: 1,
                variants_05: &variants,
                variant_limit_word_09: 1,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 0,
                variants_05: &[],
                variant_limit_word_09: 0,
            },
        ];

        let outcome = spawn_adventure_object(
            &mut records,
            &mut record_head,
            &mut children,
            &categories,
            AdventureObjectSpawnRequest {
                family_selector_arg_06: 5,
                category_index_arg_08: 0,
                variant_index_arg_0a: 0,
                depth_arg_0c: 9,
                effect_word_arg_0e: 0,
                child_group_arg_10: 0,
            },
            empty_adventure_object_spawn_tables(),
            |limit| {
                assert_eq!(limit, 9);
                3
            },
            |_| panic!("selector skip should not allocate descriptor children"),
        )
        .expect("explicit adventure object spawn should succeed");

        assert_eq!(
            outcome.selection,
            SpawnTableSelection {
                effective_depth: 9,
                category_index: 0,
                variant_index: 0,
            }
        );
        assert_eq!(
            outcome.effects.descriptor_effects,
            AdventureObjectDescriptorOutcome::SkippedBySelector
        );
        assert_eq!(record_head, Some(0));
        assert_eq!(records[0].depth_word_08, 9);
        assert_eq!(records[0].byte_0a, 6);
        assert_eq!(records[0].byte_0b, 4);
        assert_eq!(records[0].byte_0c, 10);
        assert_eq!(records[0].category_index_byte_12, 0);
        assert_eq!(records[0].variant_index_byte_0f, 0);
        assert!(children.is_empty());
    }

    #[test]
    fn spawn_adventure_object_matches_original_auto_category_and_variant_rolls() {
        let mut records = Vec::new();
        let mut record_head = None;
        let mut children = Vec::new();
        let category_0_variants = [SpawnVariantRecord {
            minimum_depth_byte_12: 1,
            byte_14: 3,
            ..SpawnVariantRecord::default()
        }];
        let category_1_variants = [
            SpawnVariantRecord {
                minimum_depth_byte_12: 1,
                byte_14: 7,
                ..SpawnVariantRecord::default()
            },
            SpawnVariantRecord {
                minimum_depth_byte_12: 5,
                byte_14: 9,
                ..SpawnVariantRecord::default()
            },
            SpawnVariantRecord {
                minimum_depth_byte_12: 9,
                byte_14: 11,
                ..SpawnVariantRecord::default()
            },
        ];
        let categories = [
            SpawnCategoryRecord {
                sentinel_byte_00: 1,
                variants_05: &category_0_variants,
                variant_limit_word_09: 1,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 2,
                variants_05: &category_1_variants,
                variant_limit_word_09: 3,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 0,
                variants_05: &[],
                variant_limit_word_09: 0,
            },
        ];
        let expected_limits = [2, 2, 5];
        let rolls = [2, 2, 4];
        let mut roll_index = 0;

        let outcome = spawn_adventure_object(
            &mut records,
            &mut record_head,
            &mut children,
            &categories,
            AdventureObjectSpawnRequest {
                family_selector_arg_06: 5,
                category_index_arg_08: SPAWN_AUTO_INDEX,
                variant_index_arg_0a: SPAWN_AUTO_INDEX,
                depth_arg_0c: 5,
                effect_word_arg_0e: 0,
                child_group_arg_10: 0,
            },
            empty_adventure_object_spawn_tables(),
            |limit| {
                assert_eq!(limit, expected_limits[roll_index]);
                let roll = rolls[roll_index];
                roll_index += 1;
                roll
            },
            |_| panic!("selector skip should not allocate descriptor children"),
        )
        .expect("automatic adventure object spawn should succeed");

        assert_eq!(roll_index, rolls.len());
        assert_eq!(
            outcome.selection,
            SpawnTableSelection {
                effective_depth: 5,
                category_index: 1,
                variant_index: 1,
            }
        );
        assert_eq!(records[0].byte_0a, 0x0e);
        assert_eq!(records[0].byte_0b, 9);
        assert_eq!(records[0].category_index_byte_12, 1);
        assert_eq!(records[0].variant_index_byte_0f, 1);
        assert!(children.is_empty());
    }

    #[test]
    fn spawn_adventure_object_with_variant_word_lists_uses_selected_variant_lists() {
        let mut records = Vec::new();
        let mut record_head = None;
        let mut children = Vec::new();
        let variants = [
            SpawnVariantRecord {
                minimum_depth_byte_12: 1,
                byte_13: 10,
                byte_14: 4,
                ..SpawnVariantRecord::default()
            },
            SpawnVariantRecord {
                minimum_depth_byte_12: 1,
                byte_13: 20,
                byte_14: 7,
                ..SpawnVariantRecord::default()
            },
        ];
        let categories = [
            SpawnCategoryRecord {
                sentinel_byte_00: 1,
                variants_05: &variants,
                variant_limit_word_09: 2,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 0,
                variants_05: &[],
                variant_limit_word_09: 0,
            },
        ];
        let first_variant_effect_words = [1, 0];
        let second_variant_effect_words = [2, 0];
        let effect_table = [
            SpawnEffectTableRecord::default(),
            SpawnEffectTableRecord {
                word_00: 0x1111,
                ..SpawnEffectTableRecord::default()
            },
            SpawnEffectTableRecord {
                word_00: 0x2222,
                ..SpawnEffectTableRecord::default()
            },
        ];
        let expected_limits = [2, 1, 5];
        let rolls = [2, 1, 3];
        let mut roll_index = 0;

        let outcome = spawn_adventure_object_with_variant_word_lists(
            &mut records,
            &mut record_head,
            &mut children,
            &categories,
            AdventureObjectSpawnRequest {
                family_selector_arg_06: 2,
                category_index_arg_08: 0,
                variant_index_arg_0a: SPAWN_AUTO_INDEX,
                depth_arg_0c: 5,
                effect_word_arg_0e: SPAWN_AUTO_INDEX,
                child_group_arg_10: 0,
            },
            AdventureObjectSharedSpawnTables {
                effect_table: &effect_table,
                child_definitions: &[],
                descriptors: &[],
            },
            |selection, _variant| {
                assert_eq!(selection.category_index, 0);
                match selection.variant_index {
                    0 => AdventureObjectVariantWordLists {
                        effect_words: &first_variant_effect_words,
                        child_group_words: &[],
                    },
                    1 => AdventureObjectVariantWordLists {
                        effect_words: &second_variant_effect_words,
                        child_group_words: &[],
                    },
                    _ => panic!("unexpected variant selection"),
                }
            },
            |limit| {
                assert_eq!(limit, expected_limits[roll_index]);
                let roll = rolls[roll_index];
                roll_index += 1;
                roll
            },
            |_| panic!("empty descriptor table should not be consulted"),
        )
        .expect("auto-selected adventure object should spawn");

        assert_eq!(roll_index, rolls.len());
        assert_eq!(
            outcome.selection,
            SpawnTableSelection {
                effective_depth: 5,
                category_index: 0,
                variant_index: 1,
            }
        );
        assert_eq!(records[0].byte_0a, 7);
        assert_eq!(records[0].byte_0b, 7);
        assert_eq!(records[0].child_head, Some(0));
        assert_eq!(children[0].word_08, SPAWN_EFFECT_CODE_WORD_LIST);
        assert_eq!(children[0].word_12, 0x2222);
    }

    #[test]
    fn spawn_adventure_object_matches_original_aborts_when_no_variant_is_eligible() {
        let mut records = Vec::new();
        let mut record_head = None;
        let mut children = Vec::new();
        let variants = [SpawnVariantRecord {
            minimum_depth_byte_12: 10,
            ..SpawnVariantRecord::default()
        }];
        let categories = [SpawnCategoryRecord {
            sentinel_byte_00: 1,
            variants_05: &variants,
            variant_limit_word_09: 1,
        }];
        let mut roll_count = 0;

        assert_eq!(
            spawn_adventure_object(
                &mut records,
                &mut record_head,
                &mut children,
                &categories,
                AdventureObjectSpawnRequest {
                    family_selector_arg_06: 5,
                    category_index_arg_08: SPAWN_AUTO_INDEX,
                    variant_index_arg_0a: SPAWN_AUTO_INDEX,
                    depth_arg_0c: 5,
                    effect_word_arg_0e: 0,
                    child_group_arg_10: 0,
                },
                empty_adventure_object_spawn_tables(),
                |limit| {
                    assert_eq!(limit, 1);
                    roll_count += 1;
                    1
                },
                |_| panic!("aborted adventure object spawn should not allocate descriptors"),
            ),
            None
        );

        assert_eq!(roll_count, 1);
        assert!(records.is_empty());
        assert_eq!(record_head, None);
        assert!(children.is_empty());
    }

    #[test]
    fn next_spawn_descriptor_group_word_index_matches_original_group_loop() {
        let words = [5, 6, 0, 7, 0];

        assert_eq!(next_spawn_descriptor_group_word_index(&words, 0), Some(1));
        assert_eq!(next_spawn_descriptor_group_word_index(&words, 1), None);
        assert_eq!(next_spawn_descriptor_group_word_index(&words, 2), Some(3));
        assert_eq!(next_spawn_descriptor_group_word_index(&words, 4), None);
        assert_eq!(next_spawn_descriptor_group_word_index(&[], 0), None);
    }

    #[test]
    fn finalize_spawn_random_effect_signs_matches_original_primary_branch() {
        let mut children = [
            SpawnChildRecord {
                next: Some(2),
                word_08: SPAWN_EFFECT_CODE_RANDOM_SIGN_MARKER,
                word_12: 0,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                word_08: SPAWN_EFFECT_CODE_PRIMARY_RANDOM,
                word_12: 7,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: Some(1),
                previous: Some(0),
                word_08: SPAWN_EFFECT_CODE_PRIMARY_RANDOM,
                word_12: 5,
                ..SpawnChildRecord::default()
            },
        ];

        finalize_spawn_random_effect_signs(
            SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT,
            Some(0),
            &mut children,
        );

        assert_eq!(children[2].word_12, 0xfffb);
        assert_eq!(children[1].word_12, 7);
    }

    #[test]
    fn finalize_spawn_random_effect_signs_requires_marker_child() {
        let mut children = [SpawnChildRecord {
            word_08: SPAWN_EFFECT_CODE_PRIMARY_RANDOM,
            word_12: 5,
            ..SpawnChildRecord::default()
        }];

        finalize_spawn_random_effect_signs(
            SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT,
            Some(0),
            &mut children,
        );

        assert_eq!(children[0].word_12, 5);
    }

    #[test]
    fn finalize_spawn_random_effect_signs_matches_original_paired_branch() {
        let mut children = [
            SpawnChildRecord {
                next: Some(1),
                word_08: SPAWN_EFFECT_CODE_RANDOM_SIGN_MARKER,
                word_12: 0,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: Some(2),
                previous: Some(0),
                word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_A,
                word_12: 5,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: Some(3),
                previous: Some(1),
                word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_B,
                word_12: 7,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                previous: Some(2),
                word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_A,
                word_12: 9,
                ..SpawnChildRecord::default()
            },
        ];

        finalize_spawn_random_effect_signs(
            SPAWN_RECORD_FLAG_PAIRED_RANDOM_EFFECT,
            Some(0),
            &mut children,
        );

        assert_eq!(children[1].word_12, 0xfffb);
        assert_eq!(children[2].word_12, 0xfff9);
        assert_eq!(children[3].word_12, 9);
    }

    #[test]
    fn finalize_spawn_random_effect_signs_prioritizes_primary_flag() {
        let mut children = [
            SpawnChildRecord {
                next: Some(1),
                word_08: SPAWN_EFFECT_CODE_RANDOM_SIGN_MARKER,
                word_12: 0,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                next: Some(2),
                previous: Some(0),
                word_08: SPAWN_EFFECT_CODE_PAIR_RANDOM_A,
                word_12: 5,
                ..SpawnChildRecord::default()
            },
            SpawnChildRecord {
                previous: Some(1),
                word_08: SPAWN_EFFECT_CODE_PRIMARY_RANDOM,
                word_12: 7,
                ..SpawnChildRecord::default()
            },
        ];

        finalize_spawn_random_effect_signs(
            SPAWN_RECORD_FLAG_PRIMARY_RANDOM_EFFECT | SPAWN_RECORD_FLAG_PAIRED_RANDOM_EFFECT,
            Some(0),
            &mut children,
        );

        assert_eq!(children[1].word_12, 5);
        assert_eq!(children[2].word_12, 0xfff9);
    }

    #[test]
    fn resolve_spawn_table_selection_uses_explicit_variant_index_without_depth_count() {
        let categories = [SpawnCategoryRecord {
            sentinel_byte_00: 1,
            variants_05: &VARIANTS,
            variant_limit_word_09: 1,
        }];

        assert_eq!(
            resolve_spawn_table_selection(
                &categories,
                SpawnTableRequest {
                    category_index_arg_08: 0,
                    variant_index_arg_0a: 2,
                    depth_arg_0c: 1,
                },
                1,
                1,
            ),
            Some(SpawnTableSelection {
                effective_depth: 1,
                category_index: 0,
                variant_index: 2,
            })
        );
    }

    #[test]
    fn resolve_spawn_table_selection_rejects_invalid_safe_indices() {
        let categories = [SpawnCategoryRecord {
            sentinel_byte_00: 1,
            variants_05: &VARIANTS,
            variant_limit_word_09: 4,
        }];

        assert_eq!(
            resolve_spawn_table_selection(
                &categories,
                SpawnTableRequest {
                    category_index_arg_08: 1,
                    variant_index_arg_0a: 0,
                    depth_arg_0c: 1,
                },
                1,
                1,
            ),
            None
        );
        assert_eq!(
            resolve_spawn_table_selection(
                &categories,
                SpawnTableRequest {
                    category_index_arg_08: 0,
                    variant_index_arg_0a: 4,
                    depth_arg_0c: 1,
                },
                1,
                1,
            ),
            None
        );
    }

    #[test]
    fn plan_random_category_spawns_caps_count_and_filters_categories() {
        // one_to(8)-1 rejects 5 and 6 (rolls 6 and 7); roll 3 -> category 2.
        let mut eights = [6u16, 7, 3].into_iter();
        let mut counts_calls = 0;
        let picks = plan_random_category_spawns(
            9, // >8 -> forced to 1
            || eights.next().unwrap(),
            |cat| {
                counts_calls += 1;
                assert_eq!(cat, 2);
                4
            },
            |n| {
                assert_eq!(n, 4);
                2
            },
        );
        assert_eq!(counts_calls, 1);
        assert_eq!(
            picks,
            vec![RandomCategorySpawnPick {
                category_index: 2,
                variant_index: 1, // 2-1
            }]
        );
    }

    #[test]
    fn depth_banded_spawn_threshold_and_attempt_limit_match_0e3be() {
        assert_eq!(depth_banded_spawn_threshold(4), 0xf);
        assert_eq!(depth_banded_spawn_threshold(10), 0x1e);
        assert_eq!(depth_banded_spawn_threshold(20), 0x32);
        assert_eq!(depth_banded_spawn_threshold(30), 0x4b);
        assert_eq!(depth_banded_spawn_attempt_limit(0), 0xa);
        assert_eq!(depth_banded_spawn_attempt_limit(1), 0x12);
        assert_eq!(depth_banded_spawn_attempt_limit(4), 0x28); // clamped
    }

    #[test]
    fn plan_depth_banded_spawn_pick_uses_threshold_branch() {
        // one_to(100) < threshold → second roll < 0x4b → category 1.
        let mut hundreds = [10u16, 20].into_iter();
        let pick = plan_depth_banded_spawn_pick(
            10, // depth >= 6 → no override
            0x1e,
            || hundreds.next().unwrap(),
            || panic!("one_to(6) unused"),
            || panic!("one_to(50) unused"),
            |cat| {
                assert_eq!(cat, 1);
                5
            },
            |n| {
                assert_eq!(n, 5);
                3
            },
        );
        assert_eq!(
            pick,
            DepthBandedSpawnPick {
                category: 1,
                variant_index: 2
            }
        );
    }

    #[test]
    fn resolve_spawn_depth_budget_matches_1214b() {
        assert_eq!(resolve_spawn_depth_budget(0), 0xa);
        assert_eq!(resolve_spawn_depth_budget(1), 0xa);
        assert_eq!(resolve_spawn_depth_budget(2), 0xc);
        assert_eq!(resolve_spawn_depth_budget(0x14), 0x1e);
        assert_eq!(resolve_spawn_depth_budget(0x20), 0x1e);
    }

    #[test]
    fn plan_effect_flag_from_roll_matches_12324() {
        assert_eq!(plan_effect_flag_from_roll(1), 0);
        assert_eq!(plan_effect_flag_from_roll(0xa), 0);
        assert_eq!(plan_effect_flag_from_roll(0xb), 1);
        assert_eq!(plan_effect_flag_from_roll(0x14), 1);
    }

    #[test]
    fn actor_effect_roll_continues_matches_1222f() {
        assert!(!actor_effect_roll_continues(1));
        assert!(!actor_effect_roll_continues(3));
        assert!(actor_effect_roll_continues(4));
        assert!(actor_effect_roll_continues(0x14));
    }

    #[test]
    fn actor_service_equipment_primary_gate_matches_11de2() {
        assert!(!actor_service_equipment_primary_gate(0, 1));
        assert!(!actor_service_equipment_primary_gate(0x2, 0xb));
        assert!(actor_service_equipment_primary_gate(0x2, 0xa));
    }

    #[test]
    fn plan_actor_service_primary_equipment_spawn_matches_11de2() {
        assert_eq!(
            plan_actor_service_primary_equipment_spawn(10, 1),
            AdventureObjectSpawnRequest {
                family_selector_arg_06: 8,
                category_index_arg_08: 2,
                variant_index_arg_0a: -1,
                depth_arg_0c: 10,
                effect_word_arg_0e: -1,
                child_group_arg_10: -1,
            }
        );
        assert_eq!(
            plan_actor_service_primary_equipment_spawn(10, 3).category_index_arg_08,
            5
        );
    }

    #[test]
    fn plan_actor_service_alternate_equipment_spawn_matches_11de2() {
        assert!(plan_actor_service_alternate_equipment_spawn(10, 0x33, 1).is_none());
        let plan = plan_actor_service_alternate_equipment_spawn(10, 0x32, 1)
            .expect("gate roll < 0x33");
        assert_eq!(plan.family_selector_arg_06, -1);
        assert_eq!(plan.category_index_arg_08, 2);
        assert_eq!(
            plan_actor_service_equipment_attach_magnitude(10),
            4
        );
        assert_eq!(plan_actor_service_equipment_attach_magnitude(2), 1);
    }
}
