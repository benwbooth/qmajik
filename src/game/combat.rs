pub const MELEE_ATTACK_ATTEMPT_SOUND_SELECTOR: u16 = 4;
pub const MELEE_TO_HIT_EFFECT_CODE: u16 = 0x0408;
pub const MELEE_COMBAT_POWER_EFFECT_CODE: u16 = 0x041e;
pub const MELEE_DEFENDER_STATUS_HIT_MODIFIER_EFFECT_CODE: u16 = 0x0411;
pub const MELEE_DEFENDER_AVOIDANCE_EFFECT_CODE: u16 = 0x008f;
pub const MELEE_DEFENDER_SECONDARY_VULNERABILITY_EFFECT_CODE: u16 = 0x004a;
pub const MELEE_DEFENDER_PRIMARY_VULNERABILITY_EFFECT_CODE: u16 = 0x004b;
pub const MELEE_EQUIPPED_ATTACK_ITEM_DESCRIPTOR_FLAG: u16 = 0x0100;
pub const MELEE_VULNERABLE_DEFENDER_HIT_THRESHOLD: i16 = 0x5b;
pub const MELEE_HIT_THRESHOLD_MIN: i16 = 6;
pub const MELEE_HIT_THRESHOLD_MAX: i16 = 95;
pub const MELEE_HIT_ROLL_LIMIT: u16 = 100;
pub const MELEE_UNSEEN_TARGET_HIT_BONUS: i16 = 20;
pub const MELEE_HIT_TEXT_APPENDS_EXCLAMATION: bool = true;
pub const MELEE_DEFENDER_FLAG_30_PENALTY_BIT: u8 = 0x10;
pub const MELEE_DEFENDER_FLAG_30_HIT_PENALTY: i16 = 10;
pub const MELEE_DEFENDER_CONTROL_RESET_FLAG_2D: u8 = 0x02;
pub const MELEE_DEFENDER_CONTROL_RESET_MODE: u16 = 1;
pub const MELEE_DEFENDER_CONTROL_RESET_DELAY_DIVISOR: i16 = 2;
pub const MELEE_DEFENDER_CONTROL_RESET_DELAY_BONUS: i16 = 1;
pub const MELEE_DAMAGE_PHYSICAL_CAPACITY_EFFECT_CODE: u16 = 0x0406;
pub const MELEE_DAMAGE_ATTACK_DAMAGE_EFFECT_CODE: u16 = 0x0409;
pub const MELEE_DAMAGE_BASE_STRENGTH_OFFSET: i16 = 18;
pub const MELEE_DAMAGE_BASE_STRENGTH_DIVISOR: i16 = 2;
pub const MELEE_DAMAGE_DEFENDER_BASE_PROTECTION_EFFECT_CODE: u16 = 0x001d;
pub const MELEE_DAMAGE_NON_CURRENT_DEFENDER_PROTECTION_MULTIPLIER: i16 = 3;
pub const MELEE_DAMAGE_DEFENDER_ABSORPTION_EFFECT_CODE: u16 = 0x040a;
pub const MELEE_DAMAGE_PROTECTION_PERCENT_MAX: i16 = 90;
pub const MELEE_DAMAGE_PROTECTION_PERCENT_DIVISOR: i16 = 100;
pub const CONNECTED_MELEE_WEAPON_POISON_CORROSION_EFFECT_CODE: u16 = 0x004c;
pub const CONNECTED_MELEE_WEAPON_CORROSION_SOUND_SELECTOR: u16 = 19;
pub const CONNECTED_MELEE_WEAPON_DESCRIPTOR_DAMAGE_FLAG: u16 =
    MELEE_EQUIPPED_ATTACK_ITEM_DESCRIPTOR_FLAG;
pub const CONNECTED_MELEE_WEAPON_HIT_EFFECT_CODE: u16 = 0x0402;
pub const CONNECTED_MELEE_HIT_EFFECT_RESOLVER_WEAPON_MARKER_EFFECT_CODE: u16 = 0x0004;
pub const CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MAJOR_DEFENDER_EFFECT_CODE: u16 = 0x009c;
pub const CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MODERATE_DEFENDER_EFFECT_CODE: u16 = 0x009f;
pub const CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MINOR_DEFENDER_EFFECT_CODE: u16 = 0x00a0;
pub const CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MAJOR_WEAPON_MARKER_WORD: u16 = 0x0036;
pub const CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MODERATE_WEAPON_MARKER_WORD: u16 = 0x002e;
pub const CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MINOR_WEAPON_MARKER_WORD: u16 = 0x0024;
pub const CONNECTED_MELEE_HIT_EFFECT_RESOLVER_FOLLOWUP_ROLL_LIMIT: u16 = 20;
pub const CONNECTED_MELEE_HIT_EFFECT_RESOLVER_FOLLOWUP_ROLL_MAX_EXCLUSIVE: u16 = 3;
pub const CONNECTED_MELEE_DEFENDER_HIT_EFFECT_CODE: u16 = 0x0405;
pub const CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE: u16 = 0x008e;
pub const CONNECTED_MELEE_PROTECTIVE_ITEM_COMBAT_POWER_EFFECT_CODE: u16 =
    MELEE_COMBAT_POWER_EFFECT_CODE;
pub const CONNECTED_MELEE_PROTECTIVE_ITEM_DEFLECTION_ROLL_LIMIT: u16 = 100;
pub const CONNECTED_MELEE_PROTECTIVE_ITEM_DAMAGE_FLOOR: i16 = 1;
pub const CONNECTED_MELEE_PROTECTIVE_ITEM_DURABILITY_DIVISOR: i16 = 4;
pub const CONNECTED_MELEE_SECONDARY_WEAPON_FOLLOWUP_CAPACITY_MIN_EXCLUSIVE: i16 = 18;
pub const CONNECTED_MELEE_SECONDARY_WEAPON_ALLOWED_ATTACKER_KINDS: [u8; 8] =
    [1, 21, 4, 5, 3, 13, 15, 6];
pub const CONNECTED_MELEE_SECONDARY_WEAPON_HIT_SOUND_SELECTOR: u16 = 1;
pub const CONNECTED_MELEE_WOUND_NO_REPORT_RATIO: i16 = 1;
pub const CONNECTED_MELEE_WOUND_BADLY_DAMAGED_RATIO: i16 = 2;
pub const CONNECTED_MELEE_WOUND_WOUNDED_RATIO: i16 = 3;
pub const CONNECTED_MELEE_WOUND_SERIOUSLY_WOUNDED_RATIO: i16 = 4;
pub const CONNECTED_MELEE_WOUND_SEVERELY_INJURED_MIN_RATIO: i16 = 5;
pub const CONNECTED_MELEE_PAIN_SCREAM_ROLL_LIMIT: u16 = 20;
pub const CONNECTED_MELEE_PAIN_SCREAM_ROLL_MAX_EXCLUSIVE: u16 = 3;
pub const CONNECTED_MELEE_CONSUMED_ON_HIT_STATUS_EFFECT_CODE: u16 = 0x001a;
pub const CONNECTED_MELEE_DISABLED_ACTOR_FLAG: u8 = 0x80;
pub const CONNECTED_MELEE_SKIP_WAKE_AND_CONTROL_FLAG: u8 = 0x01;
pub const CONNECTED_MELEE_WAKE_MESSAGE_FLAG: u8 = 0x02;
pub const CONNECTED_MELEE_SPELLCAST_INTERRUPT_MESSAGE_FLAG: u8 = 0x04;
pub const CONNECTED_MELEE_NO_TARGET_REACTION_CLEAR_FLAG: u8 = 0x01;
pub const ATTACK_TURN_DELAY_COMBAT_POWER_EFFECT_CODE: u16 = MELEE_COMBAT_POWER_EFFECT_CODE;
pub const ATTACK_TURN_DELAY_PHYSICAL_CAPACITY_EFFECT_CODE: u16 = 0x0406;
pub const ATTACK_TURN_DELAY_TIER_TWO_MIN_SCORE: i16 = 11;
pub const ATTACK_TURN_DELAY_TIER_THREE_MIN_SCORE: i16 = 18;
pub const ATTACK_TURN_DELAY_TIER_FOUR_MIN_SCORE: i16 = 25;
pub const ATTACK_TURN_DELAY_TIER_FIVE_MIN_SCORE: i16 = 32;
pub const ATTACK_TURN_DELAY_DEFAULT_ITEM_WEIGHT: u8 = 10;
pub const ATTACK_TURN_DELAY_MIN_DIVISOR: i16 = 1;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MeleeDefenderVulnerability {
    PrimaryEffect,
    SecondaryEffect,
}

impl MeleeDefenderVulnerability {
    pub const fn effect_code(self) -> u16 {
        match self {
            Self::PrimaryEffect => MELEE_DEFENDER_PRIMARY_VULNERABILITY_EFFECT_CODE,
            Self::SecondaryEffect => MELEE_DEFENDER_SECONDARY_VULNERABILITY_EFFECT_CODE,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EquippedAttackItemSlot {
    PrimaryHand,
    SecondaryHand,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EquippedAttackItem {
    pub record_index: usize,
    pub descriptor_has_attack_bonus_flag: bool,
    pub attack_bonus: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct MeleeAttackLoadout {
    pub primary_hand: Option<EquippedAttackItem>,
    pub secondary_hand: Option<EquippedAttackItem>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AttackTurnDelayItem {
    pub record_index: usize,
    pub delay_weight: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct AttackTurnDelayLoadout {
    pub primary_hand: Option<AttackTurnDelayItem>,
    pub secondary_hand: Option<AttackTurnDelayItem>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AttackTurnDelaySelectedItem {
    pub slot: EquippedAttackItemSlot,
    pub record_index: usize,
    pub raw_delay_weight: u8,
    pub normalized_delay_weight: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AttackTurnDelayDivisorOutcome {
    pub combat_power_score: i16,
    pub base_divisor: i16,
    pub selected_item: Option<AttackTurnDelaySelectedItem>,
    pub item_delay_weight_for_ratio: i16,
    pub physical_capacity_score: i16,
    pub item_to_capacity_ratio: i16,
    pub adjusted_divisor: i16,
    pub final_divisor: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EquippedAttackItemContribution {
    pub slot: EquippedAttackItemSlot,
    pub record_index: usize,
    pub attack_bonus: i16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct MeleeHitChanceBreakdown {
    pub defender_vulnerability: Option<MeleeDefenderVulnerability>,
    pub attacker_to_hit_score: i16,
    pub equipped_item_contributions: Vec<EquippedAttackItemContribution>,
    pub equipped_item_attack_bonus: i16,
    pub attacker_combat_power_score: i16,
    pub defender_combat_power_score: i16,
    pub defender_status_hit_modifier_score: i16,
    pub unseen_target_bonus: i16,
    pub defender_avoidance_penalty: i16,
    pub defender_flag_30_penalty: i16,
    pub unclamped_hit_threshold: i16,
    pub clamped_hit_threshold: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MeleeDefenderTargetUpdate {
    pub active_target_record_index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MeleeDefenderControlReset {
    pub mode: u16,
    pub base_movement_turn_delay_cost: i16,
    pub applied_turn_delay: i16,
    pub accumulated_turn_delay: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MeleeHitAttemptTextAction {
    Hit,
    TryToHit,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MeleeHitAttemptTextTarget {
    VisibleMonsterName,
    GenericMonster,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MeleeHitAttemptTextPlan {
    pub action: MeleeHitAttemptTextAction,
    pub target: MeleeHitAttemptTextTarget,
    pub appends_exclamation: bool,
    pub flushes_to_display: bool,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct MeleeHitAttemptOutcome {
    pub attack_sound_selector: u16,
    pub hit_chance: MeleeHitChanceBreakdown,
    pub roll_1_to_100: u16,
    pub hit: bool,
    pub current_actor_text: Option<MeleeHitAttemptTextPlan>,
    pub defender_target_update: MeleeDefenderTargetUpdate,
    pub defender_control_reset: Option<MeleeDefenderControlReset>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct MeleeHitAttemptContext {
    pub attacker_record_index: usize,
    pub attacker_is_current_actor: bool,
    pub defender_flags_2d: u8,
    pub defender_flags_30: u8,
    pub defender_turn_delay: u16,
    pub defender_vulnerability: Option<MeleeDefenderVulnerability>,
    pub attacker_to_hit_score: i16,
    pub attack_loadout: MeleeAttackLoadout,
    pub attacker_combat_power_score: i16,
    pub defender_combat_power_score: i16,
    pub defender_status_hit_modifier_score: i16,
    pub combatants_visible_to_each_other: bool,
    pub defender_visible_to_current_actor: bool,
    pub defender_avoidance_effect_magnitude: Option<i16>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeHitDamageContext {
    pub attacker_physical_capacity_score: i16,
    pub attacker_damage_score: i16,
    pub equipped_item_damage_bonus: i16,
    pub defender_base_protection_score: i16,
    pub defender_is_current_actor: bool,
    pub defender_absorption_score: i16,
    pub defender_hit_points_before: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeHitDamageBreakdown {
    pub attacker_physical_capacity_score: i16,
    pub strength_damage_bonus: i16,
    pub attacker_damage_score: i16,
    pub equipped_item_damage_bonus: i16,
    pub incoming_damage_score: i16,
    pub defender_base_protection_score: i16,
    pub non_current_defender_protection_bonus_applied: bool,
    pub capped_base_protection_percent: i16,
    pub defender_absorption_score: i16,
    pub final_protection_percent: i16,
    pub protection_low_word_product: u16,
    pub damage_reduction: i16,
    pub applied_damage: i16,
    pub defender_hit_points_before: i16,
    pub defender_hit_points_after: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleePreProtectionDamagePlan {
    pub attacker_physical_capacity_score: i16,
    pub strength_damage_bonus: i16,
    pub attacker_damage_score: i16,
    pub equipped_item_damage_bonus: i16,
    pub incoming_damage_score: i16,
    pub defender_base_protection_score: i16,
    pub non_current_defender_protection_bonus_applied: bool,
    pub capped_base_protection_percent: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleePostAdjustmentProtectionContext {
    pub running_damage_before_protection: i16,
    pub capped_base_protection_percent_before_absorption: i16,
    pub defender_absorption_score: i16,
    pub defender_hit_points_before: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleePostAdjustmentProtectionPlan {
    pub checked_absorption_effect_code: u16,
    pub damage_before_protection: i16,
    pub capped_base_protection_percent_before_absorption: i16,
    pub defender_absorption_score: i16,
    pub final_protection_percent: i16,
    pub protection_low_word_product: u16,
    pub damage_reduction: i16,
    pub applied_damage: i16,
    pub defender_hit_points_before: i16,
    pub defender_hit_points_after: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeWeaponCorrosionContext {
    pub attacker_is_current_actor: bool,
    pub weapon_slot: EquippedAttackItemSlot,
    pub weapon_has_poison_corrosion_effect: bool,
    pub weapon_durability: u8,
    pub secondary_hand_references_same_weapon: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeWeaponCorrosionPlan {
    pub checked_effect_code: u16,
    pub sound_selector: Option<u16>,
    pub emits_poison_corrosion_message: bool,
    pub weapon_durability_after: u8,
    pub weapon_crumbles: bool,
    pub clears_primary_hand: bool,
    pub clears_secondary_hand: bool,
    pub clears_weapon_state_bytes: bool,
    pub runs_destroyed_weapon_cleanup: bool,
    pub emits_weapon_crumbles_message: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConnectedMeleeWeaponHitEffectDecision {
    Applied,
    SkippedMissingSecondaryDescriptorDamage,
    SkippedMissedSecondaryHitAttempt,
    ExitedAfterWeaponHitEffectDisabledDefender,
    ExitedAfterHitEffectResolverDisabledDefender,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleePrimaryWeaponHitEffectContext {
    pub running_damage_before: i16,
    pub weapon_descriptor_has_damage_flag: bool,
    pub descriptor_damage_roll: i16,
    pub defender_disabled_after_weapon_hit_effect: bool,
    pub hit_effect_resolver_damage: i16,
    pub defender_disabled_after_hit_effect_resolver: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeSecondaryWeaponHitEffectContext {
    pub running_damage_before: i16,
    pub primary_weapon_descriptor_damage_contributed: bool,
    pub weapon_descriptor_has_damage_flag: bool,
    pub descriptor_damage_roll: i16,
    pub secondary_hit_attempt_hits: bool,
    pub defender_disabled_after_weapon_hit_effect: bool,
    pub hit_effect_resolver_damage: i16,
    pub defender_disabled_after_hit_effect_resolver: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeWeaponHitEffectPlan {
    pub weapon_slot: EquippedAttackItemSlot,
    pub decision: ConnectedMeleeWeaponHitEffectDecision,
    pub checked_descriptor_damage_flag: u16,
    pub descriptor_damage_roll: Option<i16>,
    pub damage_after_descriptor: i16,
    pub marks_primary_descriptor_damage_contributed: bool,
    pub rechecks_secondary_hit_attempt: bool,
    pub secondary_hit_attempt_hit: Option<bool>,
    pub sound_selector: Option<u16>,
    pub applies_weapon_hit_effect: bool,
    pub weapon_hit_effect_code: Option<u16>,
    pub exits_after_weapon_hit_effect_disabled_defender: bool,
    pub calls_hit_effect_resolver: bool,
    pub hit_effect_resolver_damage: Option<i16>,
    pub damage_after_hit_effects: i16,
    pub exits_after_hit_effect_resolver_disabled_defender: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConnectedMeleeWeaponInjuryTier {
    Major,
    Moderate,
    Minor,
}

impl ConnectedMeleeWeaponInjuryTier {
    pub const fn defender_reaction_effect_code(self) -> u16 {
        match self {
            Self::Major => CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MAJOR_DEFENDER_EFFECT_CODE,
            Self::Moderate => CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MODERATE_DEFENDER_EFFECT_CODE,
            Self::Minor => CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MINOR_DEFENDER_EFFECT_CODE,
        }
    }

    pub const fn expected_weapon_marker_word(self) -> u16 {
        match self {
            Self::Major => CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MAJOR_WEAPON_MARKER_WORD,
            Self::Moderate => CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MODERATE_WEAPON_MARKER_WORD,
            Self::Minor => CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MINOR_WEAPON_MARKER_WORD,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeWeaponInjuryTierEvidence {
    pub defender_has_reaction_effect: bool,
    pub weapon_has_marker_effect: bool,
    pub weapon_marker_word_12: Option<u16>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeHitEffectResolverContext {
    pub running_damage_before: i16,
    pub major_injury: ConnectedMeleeWeaponInjuryTierEvidence,
    pub moderate_injury: ConnectedMeleeWeaponInjuryTierEvidence,
    pub minor_injury: ConnectedMeleeWeaponInjuryTierEvidence,
    pub followup_roll_1_to_20: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeWeaponInjuryTierCheck {
    pub tier: ConnectedMeleeWeaponInjuryTier,
    pub defender_reaction_effect_code: u16,
    pub defender_reaction_effect_present: bool,
    pub checked_weapon_marker_effect_code: Option<u16>,
    pub weapon_marker_effect_present: Option<bool>,
    pub weapon_marker_word_12: Option<u16>,
    pub expected_weapon_marker_word_12: Option<u16>,
    pub matched: bool,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ConnectedMeleeHitEffectResolverPlan {
    pub checked_tiers: Vec<ConnectedMeleeWeaponInjuryTierCheck>,
    pub selected_tier: Option<ConnectedMeleeWeaponInjuryTier>,
    pub emits_defender_name_message: bool,
    pub emits_selected_tier_message: Option<ConnectedMeleeWeaponInjuryTier>,
    pub flushes_display: bool,
    pub followup_roll_1_to_20: Option<u16>,
    pub creates_followup_effect_child: bool,
    pub calls_followup_effect_attachment: bool,
    pub calls_followup_effect_service: bool,
    pub damage_after_resolver: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeDefenderHitEffectContext {
    pub running_damage_before: i16,
    pub defender_hit_effect_callback_selector: Option<u16>,
    pub damage_adjustment_result: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeDefenderHitEffectPlan {
    pub checked_effect_code: u16,
    pub callback_selector: Option<u16>,
    pub dispatches_callback: bool,
    pub damage_before_adjustment: i16,
    pub calls_damage_adjustment: bool,
    pub damage_after_adjustment: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConnectedMeleeProtectiveItemDamageAdjustmentDecision {
    UnchangedMissingEquipmentLoadout,
    UnchangedMissingProtectiveItem,
    UnchangedBlockedByProtectiveItemEffect,
    UnchangedFailedDeflectionRoll,
    ReducedToOneByStrongDeflection,
    ReducedByPartialDeflection,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeProtectiveItemDamageAdjustmentContext {
    pub running_damage_before: i16,
    pub defender_has_equipment_loadout: bool,
    pub defender_protective_item_present: bool,
    pub protective_item_has_blocking_effect: bool,
    pub defender_combat_power_score: i16,
    pub deflection_roll_1_to_100: u16,
    pub defender_is_current_actor: bool,
    pub strong_deflection_roll_1_to_100: u16,
    pub partial_deflection_damage_roll: i16,
    pub protective_item_durability_before: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeProtectiveItemDamageAdjustmentPlan {
    pub decision: ConnectedMeleeProtectiveItemDamageAdjustmentDecision,
    pub checked_blocking_effect_code: Option<u16>,
    pub checked_combat_power_effect_code: Option<u16>,
    pub defender_combat_power_score: Option<i16>,
    pub deflection_roll_1_to_100: Option<u16>,
    pub emits_current_defender_start_message: bool,
    pub emits_non_current_defender_start_message: bool,
    pub strong_deflection_roll_1_to_100: Option<u16>,
    pub emits_strong_deflection_message: bool,
    pub partial_deflection_damage_roll: Option<i16>,
    pub emits_partial_deflection_message: bool,
    pub durability_reduction: Option<i16>,
    pub protective_item_durability_after_reduction: Option<u8>,
    pub emits_deflection_end_message: bool,
    pub flushes_display_after_deflection: bool,
    pub protective_item_breaks: bool,
    pub emits_current_defender_break_message: bool,
    pub creates_blocking_effect_child: bool,
    pub attached_blocking_effect_code: Option<u16>,
    pub protective_item_durability_after_break_reset: Option<u8>,
    pub damage_after_adjustment: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConnectedMeleeSecondaryWeaponFollowupDecision {
    Allowed,
    NoSecondaryWeapon,
    SecondaryWeaponMatchesPrimary,
    SecondaryWeaponBlockedForAttacker,
    AttackerCapacityTooLow,
    AttackerKindCannotUseSecondWeapon,
}

impl ConnectedMeleeSecondaryWeaponFollowupDecision {
    pub const fn allowed(self) -> bool {
        matches!(self, Self::Allowed)
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeSecondaryWeaponFollowupContext {
    pub primary_weapon_descriptor_damage_contributed: bool,
    /// Original attacker record byte +27 is nonzero.
    pub attacker_secondary_weapon_blocked: bool,
    pub attacker_physical_capacity_score: i16,
    /// Original attacker record byte +26; exact actor taxonomy is still pending.
    pub attacker_kind: u8,
    pub secondary_weapon_present: bool,
    pub secondary_weapon_matches_primary: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeSecondaryWeaponFollowupGate {
    pub decision: ConnectedMeleeSecondaryWeaponFollowupDecision,
    pub primary_weapon_restrictions_applied: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConnectedMeleeWoundSeverity {
    MortallyInjured,
    BadlyDamaged,
    Wounded,
    SeriouslyWounded,
    SeverelyInjured,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConnectedMeleeWoundSubject {
    CurrentActor,
    VisibleMonster,
    HiddenMonster,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeWoundReport {
    pub subject: ConnectedMeleeWoundSubject,
    pub severity: ConnectedMeleeWoundSeverity,
    pub flushes_to_display: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeWoundReportContext {
    pub attacker_is_current_actor: bool,
    pub defender_is_current_actor: bool,
    pub defender_visible_to_current_actor: bool,
    pub applied_damage: i16,
    pub defender_hit_points_after: i16,
    pub defender_max_hit_points: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeWoundReportPlan {
    pub current_attacker_damage_report: Option<i16>,
    pub flushes_current_attacker_damage_report: bool,
    pub wound_ratio: i16,
    pub defender_wound_report: Option<ConnectedMeleeWoundReport>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeAftermathContext {
    pub defender_is_current_actor: bool,
    pub defender_has_active_target: bool,
    pub defender_visible_to_current_actor: bool,
    pub defender_hit_points_after: i16,
    /// Original actor record byte +2d.
    pub defender_state_flags: u8,
    /// Original actor record byte +30.
    pub defender_reaction_flags: u8,
    pub defender_has_consumed_on_hit_status_effect: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConnectedMeleeAftermathPlan {
    pub refreshes_current_defender_display: bool,
    pub pain_scream_roll_1_to_20: Option<u16>,
    pub emits_pain_scream: bool,
    pub refreshes_pain_scream_display: bool,
    pub calls_death_cleanup: bool,
    pub exits_after_disabled_actor_flag: bool,
    pub checked_consumed_on_hit_status_effect_code: Option<u16>,
    pub removes_consumed_on_hit_status_effect: bool,
    pub exits_after_skip_wake_control_flag: bool,
    pub clears_no_target_reaction_flag: bool,
    pub defender_reaction_flags_after: u8,
    pub emits_spellcast_interrupted: bool,
    pub emits_wake_message: bool,
    pub resets_defender_control: bool,
    pub defender_control_mode: Option<u16>,
    pub dos_return: i16,
}

pub fn resolve_melee_hit_attempt<R, C>(
    context: MeleeHitAttemptContext,
    mut roll_1_to_100: R,
    mut defender_movement_turn_delay_cost: C,
) -> MeleeHitAttemptOutcome
where
    R: FnMut() -> u16,
    C: FnMut() -> i16,
{
    let hit_chance = melee_hit_chance_breakdown(&context);
    let roll_1_to_100 = roll_1_to_100();
    let hit = (roll_1_to_100 as i16) < hit_chance.clamped_hit_threshold;
    let current_actor_text = plan_melee_hit_attempt_text(
        context.attacker_is_current_actor,
        hit,
        context.defender_visible_to_current_actor,
    );
    let defender_target_update = MeleeDefenderTargetUpdate {
        active_target_record_index: context.attacker_record_index,
    };
    let defender_control_reset =
        if context.defender_flags_2d & MELEE_DEFENDER_CONTROL_RESET_FLAG_2D != 0 {
            let base_movement_turn_delay_cost = defender_movement_turn_delay_cost();
            let applied_turn_delay = (base_movement_turn_delay_cost
                / MELEE_DEFENDER_CONTROL_RESET_DELAY_DIVISOR)
                .wrapping_add(MELEE_DEFENDER_CONTROL_RESET_DELAY_BONUS);
            Some(MeleeDefenderControlReset {
                mode: MELEE_DEFENDER_CONTROL_RESET_MODE,
                base_movement_turn_delay_cost,
                applied_turn_delay,
                accumulated_turn_delay: context
                    .defender_turn_delay
                    .wrapping_add(applied_turn_delay as u16),
            })
        } else {
            None
        };

    MeleeHitAttemptOutcome {
        attack_sound_selector: MELEE_ATTACK_ATTEMPT_SOUND_SELECTOR,
        hit_chance,
        roll_1_to_100,
        hit,
        current_actor_text,
        defender_target_update,
        defender_control_reset,
        dos_return: if hit { 1 } else { 0 },
    }
}

pub fn plan_connected_melee_wound_report(
    context: ConnectedMeleeWoundReportContext,
) -> ConnectedMeleeWoundReportPlan {
    let current_attacker_damage_report = context
        .attacker_is_current_actor
        .then_some(context.applied_damage);
    let wound_ratio = connected_melee_wound_ratio(
        context.defender_max_hit_points,
        context.defender_hit_points_after,
    );
    let defender_wound_report =
        connected_melee_wound_severity(wound_ratio).map(|severity| ConnectedMeleeWoundReport {
            subject: if context.defender_is_current_actor {
                ConnectedMeleeWoundSubject::CurrentActor
            } else if context.defender_visible_to_current_actor {
                ConnectedMeleeWoundSubject::VisibleMonster
            } else {
                ConnectedMeleeWoundSubject::HiddenMonster
            },
            severity,
            flushes_to_display: context.defender_is_current_actor
                || context.defender_visible_to_current_actor,
        });

    ConnectedMeleeWoundReportPlan {
        current_attacker_damage_report,
        flushes_current_attacker_damage_report: current_attacker_damage_report.is_some(),
        wound_ratio,
        defender_wound_report,
    }
}

pub fn plan_connected_melee_aftermath<R>(
    context: ConnectedMeleeAftermathContext,
    mut roll_1_to_20: R,
) -> ConnectedMeleeAftermathPlan
where
    R: FnMut() -> u16,
{
    let mut plan = ConnectedMeleeAftermathPlan {
        refreshes_current_defender_display: false,
        pain_scream_roll_1_to_20: None,
        emits_pain_scream: false,
        refreshes_pain_scream_display: false,
        calls_death_cleanup: context.defender_hit_points_after < 0,
        exits_after_disabled_actor_flag: false,
        checked_consumed_on_hit_status_effect_code: None,
        removes_consumed_on_hit_status_effect: false,
        exits_after_skip_wake_control_flag: false,
        clears_no_target_reaction_flag: false,
        defender_reaction_flags_after: context.defender_reaction_flags,
        emits_spellcast_interrupted: false,
        emits_wake_message: false,
        resets_defender_control: false,
        defender_control_mode: None,
        dos_return: 1,
    };

    if context.defender_is_current_actor {
        plan.refreshes_current_defender_display = true;
    } else if !context.defender_has_active_target {
        let pain_scream_roll = roll_1_to_20();
        plan.pain_scream_roll_1_to_20 = Some(pain_scream_roll);
        if pain_scream_roll < CONNECTED_MELEE_PAIN_SCREAM_ROLL_MAX_EXCLUSIVE {
            plan.emits_pain_scream = true;
            plan.refreshes_pain_scream_display = true;
        }
    }

    if context.defender_state_flags & CONNECTED_MELEE_DISABLED_ACTOR_FLAG != 0 {
        plan.exits_after_disabled_actor_flag = true;
        return plan;
    }

    plan.checked_consumed_on_hit_status_effect_code =
        Some(CONNECTED_MELEE_CONSUMED_ON_HIT_STATUS_EFFECT_CODE);
    plan.removes_consumed_on_hit_status_effect = context.defender_has_consumed_on_hit_status_effect;

    if context.defender_is_current_actor || context.defender_has_active_target {
        if context.defender_state_flags & CONNECTED_MELEE_SKIP_WAKE_AND_CONTROL_FLAG != 0 {
            plan.exits_after_skip_wake_control_flag = true;
            return plan;
        }

        if context.defender_visible_to_current_actor {
            if context.defender_state_flags & CONNECTED_MELEE_SPELLCAST_INTERRUPT_MESSAGE_FLAG != 0
            {
                plan.emits_spellcast_interrupted = true;
            } else {
                plan.emits_wake_message = true;
            }
        }
    } else {
        plan.clears_no_target_reaction_flag = true;
        plan.defender_reaction_flags_after &= !CONNECTED_MELEE_NO_TARGET_REACTION_CLEAR_FLAG;

        if context.defender_state_flags & CONNECTED_MELEE_WAKE_MESSAGE_FLAG != 0
            && context.defender_visible_to_current_actor
        {
            plan.emits_wake_message = true;
        }
    }

    plan.resets_defender_control = true;
    plan.defender_control_mode = Some(MELEE_DEFENDER_CONTROL_RESET_MODE);
    plan
}

pub fn resolve_connected_melee_hit_damage(
    context: ConnectedMeleeHitDamageContext,
) -> ConnectedMeleeHitDamageBreakdown {
    let pre_protection = plan_connected_melee_pre_protection_damage(context);
    let post_adjustment_protection = resolve_connected_melee_post_adjustment_protection(
        ConnectedMeleePostAdjustmentProtectionContext {
            running_damage_before_protection: pre_protection.incoming_damage_score,
            capped_base_protection_percent_before_absorption: pre_protection
                .capped_base_protection_percent,
            defender_absorption_score: context.defender_absorption_score,
            defender_hit_points_before: context.defender_hit_points_before,
        },
    );

    connected_melee_hit_damage_breakdown_from_plans(
        context,
        pre_protection,
        post_adjustment_protection,
    )
}

pub fn plan_connected_melee_pre_protection_damage(
    context: ConnectedMeleeHitDamageContext,
) -> ConnectedMeleePreProtectionDamagePlan {
    let strength_damage_bonus =
        melee_strength_damage_bonus(context.attacker_physical_capacity_score);
    let incoming_damage_score = strength_damage_bonus
        .wrapping_add(context.attacker_damage_score)
        .wrapping_add(context.equipped_item_damage_bonus);
    let non_current_defender_protection_bonus_applied = !context.defender_is_current_actor;
    let base_protection_percent = if non_current_defender_protection_bonus_applied {
        context
            .defender_base_protection_score
            .wrapping_mul(MELEE_DAMAGE_NON_CURRENT_DEFENDER_PROTECTION_MULTIPLIER)
    } else {
        context.defender_base_protection_score
    };
    let capped_base_protection_percent = cap_melee_damage_protection(base_protection_percent);

    ConnectedMeleePreProtectionDamagePlan {
        attacker_physical_capacity_score: context.attacker_physical_capacity_score,
        strength_damage_bonus,
        attacker_damage_score: context.attacker_damage_score,
        equipped_item_damage_bonus: context.equipped_item_damage_bonus,
        incoming_damage_score,
        defender_base_protection_score: context.defender_base_protection_score,
        non_current_defender_protection_bonus_applied,
        capped_base_protection_percent,
    }
}

pub fn resolve_connected_melee_post_adjustment_protection(
    context: ConnectedMeleePostAdjustmentProtectionContext,
) -> ConnectedMeleePostAdjustmentProtectionPlan {
    let final_protection_percent = cap_melee_damage_protection(
        context
            .capped_base_protection_percent_before_absorption
            .wrapping_add(context.defender_absorption_score),
    );
    let protection_low_word_product = (context.running_damage_before_protection as u16)
        .wrapping_mul(final_protection_percent as u16);
    let damage_reduction =
        (protection_low_word_product as i16) / MELEE_DAMAGE_PROTECTION_PERCENT_DIVISOR;
    let reduced_damage = context
        .running_damage_before_protection
        .wrapping_sub(damage_reduction);
    let applied_damage = if reduced_damage < 0 {
        0
    } else {
        reduced_damage
    };
    let defender_hit_points_after = context
        .defender_hit_points_before
        .wrapping_sub(applied_damage);

    ConnectedMeleePostAdjustmentProtectionPlan {
        checked_absorption_effect_code: MELEE_DAMAGE_DEFENDER_ABSORPTION_EFFECT_CODE,
        damage_before_protection: context.running_damage_before_protection,
        capped_base_protection_percent_before_absorption: context
            .capped_base_protection_percent_before_absorption,
        defender_absorption_score: context.defender_absorption_score,
        final_protection_percent,
        protection_low_word_product,
        damage_reduction,
        applied_damage,
        defender_hit_points_before: context.defender_hit_points_before,
        defender_hit_points_after,
    }
}

pub fn connected_melee_hit_damage_breakdown_from_plans(
    context: ConnectedMeleeHitDamageContext,
    pre_protection: ConnectedMeleePreProtectionDamagePlan,
    post_adjustment_protection: ConnectedMeleePostAdjustmentProtectionPlan,
) -> ConnectedMeleeHitDamageBreakdown {
    ConnectedMeleeHitDamageBreakdown {
        attacker_physical_capacity_score: pre_protection.attacker_physical_capacity_score,
        strength_damage_bonus: pre_protection.strength_damage_bonus,
        attacker_damage_score: pre_protection.attacker_damage_score,
        equipped_item_damage_bonus: pre_protection.equipped_item_damage_bonus,
        incoming_damage_score: pre_protection.incoming_damage_score,
        defender_base_protection_score: pre_protection.defender_base_protection_score,
        non_current_defender_protection_bonus_applied: pre_protection
            .non_current_defender_protection_bonus_applied,
        capped_base_protection_percent: pre_protection.capped_base_protection_percent,
        defender_absorption_score: context.defender_absorption_score,
        final_protection_percent: post_adjustment_protection.final_protection_percent,
        protection_low_word_product: post_adjustment_protection.protection_low_word_product,
        damage_reduction: post_adjustment_protection.damage_reduction,
        applied_damage: post_adjustment_protection.applied_damage,
        defender_hit_points_before: context.defender_hit_points_before,
        defender_hit_points_after: post_adjustment_protection.defender_hit_points_after,
    }
}

pub const fn plan_connected_melee_weapon_corrosion(
    context: ConnectedMeleeWeaponCorrosionContext,
) -> ConnectedMeleeWeaponCorrosionPlan {
    if !context.weapon_has_poison_corrosion_effect {
        return ConnectedMeleeWeaponCorrosionPlan {
            checked_effect_code: CONNECTED_MELEE_WEAPON_POISON_CORROSION_EFFECT_CODE,
            sound_selector: None,
            emits_poison_corrosion_message: false,
            weapon_durability_after: context.weapon_durability,
            weapon_crumbles: false,
            clears_primary_hand: false,
            clears_secondary_hand: false,
            clears_weapon_state_bytes: false,
            runs_destroyed_weapon_cleanup: false,
            emits_weapon_crumbles_message: false,
        };
    }

    let weapon_durability_after = context.weapon_durability.wrapping_sub(1);
    let weapon_crumbles = weapon_durability_after == 0;
    let clears_primary_hand =
        weapon_crumbles && matches!(context.weapon_slot, EquippedAttackItemSlot::PrimaryHand);
    let clears_secondary_hand = weapon_crumbles
        && (matches!(context.weapon_slot, EquippedAttackItemSlot::SecondaryHand)
            || context.secondary_hand_references_same_weapon);

    ConnectedMeleeWeaponCorrosionPlan {
        checked_effect_code: CONNECTED_MELEE_WEAPON_POISON_CORROSION_EFFECT_CODE,
        sound_selector: Some(CONNECTED_MELEE_WEAPON_CORROSION_SOUND_SELECTOR),
        emits_poison_corrosion_message: context.attacker_is_current_actor,
        weapon_durability_after,
        weapon_crumbles,
        clears_primary_hand,
        clears_secondary_hand,
        clears_weapon_state_bytes: weapon_crumbles,
        runs_destroyed_weapon_cleanup: weapon_crumbles,
        emits_weapon_crumbles_message: context.attacker_is_current_actor && weapon_crumbles,
    }
}

pub fn plan_connected_melee_defender_hit_effects(
    context: ConnectedMeleeDefenderHitEffectContext,
) -> ConnectedMeleeDefenderHitEffectPlan {
    ConnectedMeleeDefenderHitEffectPlan {
        checked_effect_code: CONNECTED_MELEE_DEFENDER_HIT_EFFECT_CODE,
        callback_selector: context.defender_hit_effect_callback_selector,
        dispatches_callback: context.defender_hit_effect_callback_selector.is_some(),
        damage_before_adjustment: context.running_damage_before,
        calls_damage_adjustment: true,
        damage_after_adjustment: context.damage_adjustment_result,
    }
}

pub fn plan_connected_melee_hit_effect_resolver(
    context: ConnectedMeleeHitEffectResolverContext,
) -> ConnectedMeleeHitEffectResolverPlan {
    let mut checked_tiers = Vec::new();
    let mut selected_tier = None;

    for tier in [
        ConnectedMeleeWeaponInjuryTier::Major,
        ConnectedMeleeWeaponInjuryTier::Moderate,
        ConnectedMeleeWeaponInjuryTier::Minor,
    ] {
        let evidence = context.injury_tier_evidence(tier);
        let checks_weapon_marker = evidence.defender_has_reaction_effect;
        let weapon_marker_word_matches = evidence.weapon_has_marker_effect
            && evidence.weapon_marker_word_12 == Some(tier.expected_weapon_marker_word());
        let matched = checks_weapon_marker && weapon_marker_word_matches;

        checked_tiers.push(ConnectedMeleeWeaponInjuryTierCheck {
            tier,
            defender_reaction_effect_code: tier.defender_reaction_effect_code(),
            defender_reaction_effect_present: evidence.defender_has_reaction_effect,
            checked_weapon_marker_effect_code: checks_weapon_marker
                .then_some(CONNECTED_MELEE_HIT_EFFECT_RESOLVER_WEAPON_MARKER_EFFECT_CODE),
            weapon_marker_effect_present: checks_weapon_marker
                .then_some(evidence.weapon_has_marker_effect),
            weapon_marker_word_12: checks_weapon_marker
                .then_some(evidence.weapon_marker_word_12)
                .flatten(),
            expected_weapon_marker_word_12: checks_weapon_marker
                .then_some(tier.expected_weapon_marker_word()),
            matched,
        });

        if matched && context.running_damage_before != 0 {
            selected_tier = Some(tier);
            break;
        }
        if matched {
            break;
        }
    }

    let followup_roll_1_to_20 = selected_tier.map(|_| context.followup_roll_1_to_20);
    let creates_followup_effect_child = followup_roll_1_to_20
        .map(|roll| roll < CONNECTED_MELEE_HIT_EFFECT_RESOLVER_FOLLOWUP_ROLL_MAX_EXCLUSIVE)
        .unwrap_or(false);

    ConnectedMeleeHitEffectResolverPlan {
        checked_tiers,
        selected_tier,
        emits_defender_name_message: selected_tier.is_some(),
        emits_selected_tier_message: selected_tier,
        flushes_display: selected_tier.is_some(),
        followup_roll_1_to_20,
        creates_followup_effect_child,
        calls_followup_effect_attachment: creates_followup_effect_child,
        calls_followup_effect_service: creates_followup_effect_child,
        damage_after_resolver: context.running_damage_before,
    }
}

pub fn plan_connected_melee_protective_item_damage_adjustment(
    context: ConnectedMeleeProtectiveItemDamageAdjustmentContext,
) -> ConnectedMeleeProtectiveItemDamageAdjustmentPlan {
    if !context.defender_has_equipment_loadout {
        return unchanged_connected_melee_protective_item_damage_adjustment(
            context.running_damage_before,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::UnchangedMissingEquipmentLoadout,
            None,
            None,
            None,
        );
    }

    if !context.defender_protective_item_present {
        return unchanged_connected_melee_protective_item_damage_adjustment(
            context.running_damage_before,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::UnchangedMissingProtectiveItem,
            None,
            None,
            None,
        );
    }

    if context.protective_item_has_blocking_effect {
        return unchanged_connected_melee_protective_item_damage_adjustment(
            context.running_damage_before,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::UnchangedBlockedByProtectiveItemEffect,
            Some(CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE),
            None,
            None,
        );
    }

    if (context.deflection_roll_1_to_100 as i16) >= context.defender_combat_power_score {
        return unchanged_connected_melee_protective_item_damage_adjustment(
            context.running_damage_before,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::UnchangedFailedDeflectionRoll,
            Some(CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE),
            Some(context.defender_combat_power_score),
            Some(context.deflection_roll_1_to_100),
        );
    }

    let strong_deflection =
        (context.strong_deflection_roll_1_to_100 as i16) < context.defender_combat_power_score;
    let (decision, damage_after_adjustment, durability_reduction, partial_deflection_damage_roll) =
        if strong_deflection {
            (
                ConnectedMeleeProtectiveItemDamageAdjustmentDecision::ReducedToOneByStrongDeflection,
                CONNECTED_MELEE_PROTECTIVE_ITEM_DAMAGE_FLOOR,
                context.running_damage_before
                    / CONNECTED_MELEE_PROTECTIVE_ITEM_DURABILITY_DIVISOR,
                None,
            )
        } else {
            let absorbed_damage = context
                .running_damage_before
                .wrapping_sub(context.partial_deflection_damage_roll);
            let candidate_damage = context.running_damage_before.wrapping_sub(absorbed_damage);
            (
                ConnectedMeleeProtectiveItemDamageAdjustmentDecision::ReducedByPartialDeflection,
                if candidate_damage <= 0 {
                    CONNECTED_MELEE_PROTECTIVE_ITEM_DAMAGE_FLOOR
                } else {
                    candidate_damage
                },
                absorbed_damage / CONNECTED_MELEE_PROTECTIVE_ITEM_DURABILITY_DIVISOR,
                Some(context.partial_deflection_damage_roll),
            )
        };
    let protective_item_durability_after_reduction = subtract_protective_item_durability_byte(
        context.protective_item_durability_before,
        durability_reduction,
    );
    let protective_item_breaks = protective_item_durability_after_reduction == 0;

    ConnectedMeleeProtectiveItemDamageAdjustmentPlan {
        decision,
        checked_blocking_effect_code: Some(CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE),
        checked_combat_power_effect_code: Some(
            CONNECTED_MELEE_PROTECTIVE_ITEM_COMBAT_POWER_EFFECT_CODE,
        ),
        defender_combat_power_score: Some(context.defender_combat_power_score),
        deflection_roll_1_to_100: Some(context.deflection_roll_1_to_100),
        emits_current_defender_start_message: context.defender_is_current_actor,
        emits_non_current_defender_start_message: !context.defender_is_current_actor,
        strong_deflection_roll_1_to_100: Some(context.strong_deflection_roll_1_to_100),
        emits_strong_deflection_message: strong_deflection,
        partial_deflection_damage_roll,
        emits_partial_deflection_message: !strong_deflection,
        durability_reduction: Some(durability_reduction),
        protective_item_durability_after_reduction: Some(
            protective_item_durability_after_reduction,
        ),
        emits_deflection_end_message: true,
        flushes_display_after_deflection: true,
        protective_item_breaks,
        emits_current_defender_break_message: protective_item_breaks
            && context.defender_is_current_actor,
        creates_blocking_effect_child: protective_item_breaks,
        attached_blocking_effect_code: protective_item_breaks
            .then_some(CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE),
        protective_item_durability_after_break_reset: protective_item_breaks.then_some(1),
        damage_after_adjustment,
    }
}

pub fn plan_connected_melee_primary_weapon_hit_effects(
    context: ConnectedMeleePrimaryWeaponHitEffectContext,
) -> ConnectedMeleeWeaponHitEffectPlan {
    let descriptor_damage_roll = context
        .weapon_descriptor_has_damage_flag
        .then_some(context.descriptor_damage_roll);
    let damage_after_descriptor = descriptor_damage_roll
        .map(|damage_roll| context.running_damage_before.wrapping_add(damage_roll))
        .unwrap_or(context.running_damage_before);

    plan_connected_melee_weapon_hit_effects_after_descriptor(
        EquippedAttackItemSlot::PrimaryHand,
        damage_after_descriptor,
        descriptor_damage_roll,
        context.weapon_descriptor_has_damage_flag,
        false,
        None,
        None,
        context.defender_disabled_after_weapon_hit_effect,
        context.hit_effect_resolver_damage,
        context.defender_disabled_after_hit_effect_resolver,
    )
}

pub fn plan_connected_melee_secondary_weapon_hit_effects(
    context: ConnectedMeleeSecondaryWeaponHitEffectContext,
) -> ConnectedMeleeWeaponHitEffectPlan {
    if !context.weapon_descriptor_has_damage_flag {
        return skipped_connected_melee_secondary_weapon_hit_effects(
            context.running_damage_before,
            ConnectedMeleeWeaponHitEffectDecision::SkippedMissingSecondaryDescriptorDamage,
            false,
            None,
            None,
        );
    }

    let rechecks_secondary_hit_attempt = context.primary_weapon_descriptor_damage_contributed;
    let secondary_hit_attempt_hit =
        rechecks_secondary_hit_attempt.then_some(context.secondary_hit_attempt_hits);

    if secondary_hit_attempt_hit == Some(false) {
        return skipped_connected_melee_secondary_weapon_hit_effects(
            context.running_damage_before,
            ConnectedMeleeWeaponHitEffectDecision::SkippedMissedSecondaryHitAttempt,
            rechecks_secondary_hit_attempt,
            secondary_hit_attempt_hit,
            None,
        );
    }

    let sound_selector = secondary_hit_attempt_hit
        .is_some()
        .then_some(CONNECTED_MELEE_SECONDARY_WEAPON_HIT_SOUND_SELECTOR);
    let damage_after_descriptor = context
        .running_damage_before
        .wrapping_add(context.descriptor_damage_roll);

    plan_connected_melee_weapon_hit_effects_after_descriptor(
        EquippedAttackItemSlot::SecondaryHand,
        damage_after_descriptor,
        Some(context.descriptor_damage_roll),
        false,
        rechecks_secondary_hit_attempt,
        secondary_hit_attempt_hit,
        sound_selector,
        context.defender_disabled_after_weapon_hit_effect,
        context.hit_effect_resolver_damage,
        context.defender_disabled_after_hit_effect_resolver,
    )
}

pub const fn plan_connected_melee_secondary_weapon_followup_gate(
    context: ConnectedMeleeSecondaryWeaponFollowupContext,
) -> ConnectedMeleeSecondaryWeaponFollowupGate {
    let primary_weapon_restrictions_applied = context.primary_weapon_descriptor_damage_contributed;

    if primary_weapon_restrictions_applied {
        if context.attacker_secondary_weapon_blocked {
            return ConnectedMeleeSecondaryWeaponFollowupGate {
                decision:
                    ConnectedMeleeSecondaryWeaponFollowupDecision::SecondaryWeaponBlockedForAttacker,
                primary_weapon_restrictions_applied,
            };
        }

        if context.attacker_physical_capacity_score
            <= CONNECTED_MELEE_SECONDARY_WEAPON_FOLLOWUP_CAPACITY_MIN_EXCLUSIVE
        {
            return ConnectedMeleeSecondaryWeaponFollowupGate {
                decision: ConnectedMeleeSecondaryWeaponFollowupDecision::AttackerCapacityTooLow,
                primary_weapon_restrictions_applied,
            };
        }

        if !connected_melee_attacker_kind_allows_secondary_weapon_followup(context.attacker_kind) {
            return ConnectedMeleeSecondaryWeaponFollowupGate {
                decision:
                    ConnectedMeleeSecondaryWeaponFollowupDecision::AttackerKindCannotUseSecondWeapon,
                primary_weapon_restrictions_applied,
            };
        }
    }

    if !context.secondary_weapon_present {
        return ConnectedMeleeSecondaryWeaponFollowupGate {
            decision: ConnectedMeleeSecondaryWeaponFollowupDecision::NoSecondaryWeapon,
            primary_weapon_restrictions_applied,
        };
    }

    if context.secondary_weapon_matches_primary {
        return ConnectedMeleeSecondaryWeaponFollowupGate {
            decision: ConnectedMeleeSecondaryWeaponFollowupDecision::SecondaryWeaponMatchesPrimary,
            primary_weapon_restrictions_applied,
        };
    }

    ConnectedMeleeSecondaryWeaponFollowupGate {
        decision: ConnectedMeleeSecondaryWeaponFollowupDecision::Allowed,
        primary_weapon_restrictions_applied,
    }
}

pub const fn connected_melee_attacker_kind_allows_secondary_weapon_followup(
    attacker_kind: u8,
) -> bool {
    matches!(attacker_kind, 1 | 21 | 4 | 5 | 3 | 13 | 15 | 6)
}

fn plan_connected_melee_weapon_hit_effects_after_descriptor(
    weapon_slot: EquippedAttackItemSlot,
    damage_after_descriptor: i16,
    descriptor_damage_roll: Option<i16>,
    marks_primary_descriptor_damage_contributed: bool,
    rechecks_secondary_hit_attempt: bool,
    secondary_hit_attempt_hit: Option<bool>,
    sound_selector: Option<u16>,
    defender_disabled_after_weapon_hit_effect: bool,
    hit_effect_resolver_damage: i16,
    defender_disabled_after_hit_effect_resolver: bool,
) -> ConnectedMeleeWeaponHitEffectPlan {
    if defender_disabled_after_weapon_hit_effect {
        return ConnectedMeleeWeaponHitEffectPlan {
            weapon_slot,
            decision:
                ConnectedMeleeWeaponHitEffectDecision::ExitedAfterWeaponHitEffectDisabledDefender,
            checked_descriptor_damage_flag: CONNECTED_MELEE_WEAPON_DESCRIPTOR_DAMAGE_FLAG,
            descriptor_damage_roll,
            damage_after_descriptor,
            marks_primary_descriptor_damage_contributed,
            rechecks_secondary_hit_attempt,
            secondary_hit_attempt_hit,
            sound_selector,
            applies_weapon_hit_effect: true,
            weapon_hit_effect_code: Some(CONNECTED_MELEE_WEAPON_HIT_EFFECT_CODE),
            exits_after_weapon_hit_effect_disabled_defender: true,
            calls_hit_effect_resolver: false,
            hit_effect_resolver_damage: None,
            damage_after_hit_effects: damage_after_descriptor,
            exits_after_hit_effect_resolver_disabled_defender: false,
        };
    }

    ConnectedMeleeWeaponHitEffectPlan {
        weapon_slot,
        decision: if defender_disabled_after_hit_effect_resolver {
            ConnectedMeleeWeaponHitEffectDecision::ExitedAfterHitEffectResolverDisabledDefender
        } else {
            ConnectedMeleeWeaponHitEffectDecision::Applied
        },
        checked_descriptor_damage_flag: CONNECTED_MELEE_WEAPON_DESCRIPTOR_DAMAGE_FLAG,
        descriptor_damage_roll,
        damage_after_descriptor,
        marks_primary_descriptor_damage_contributed,
        rechecks_secondary_hit_attempt,
        secondary_hit_attempt_hit,
        sound_selector,
        applies_weapon_hit_effect: true,
        weapon_hit_effect_code: Some(CONNECTED_MELEE_WEAPON_HIT_EFFECT_CODE),
        exits_after_weapon_hit_effect_disabled_defender: false,
        calls_hit_effect_resolver: true,
        hit_effect_resolver_damage: Some(hit_effect_resolver_damage),
        damage_after_hit_effects: hit_effect_resolver_damage,
        exits_after_hit_effect_resolver_disabled_defender:
            defender_disabled_after_hit_effect_resolver,
    }
}

fn skipped_connected_melee_secondary_weapon_hit_effects(
    running_damage_before: i16,
    decision: ConnectedMeleeWeaponHitEffectDecision,
    rechecks_secondary_hit_attempt: bool,
    secondary_hit_attempt_hit: Option<bool>,
    sound_selector: Option<u16>,
) -> ConnectedMeleeWeaponHitEffectPlan {
    ConnectedMeleeWeaponHitEffectPlan {
        weapon_slot: EquippedAttackItemSlot::SecondaryHand,
        decision,
        checked_descriptor_damage_flag: CONNECTED_MELEE_WEAPON_DESCRIPTOR_DAMAGE_FLAG,
        descriptor_damage_roll: None,
        damage_after_descriptor: running_damage_before,
        marks_primary_descriptor_damage_contributed: false,
        rechecks_secondary_hit_attempt,
        secondary_hit_attempt_hit,
        sound_selector,
        applies_weapon_hit_effect: false,
        weapon_hit_effect_code: None,
        exits_after_weapon_hit_effect_disabled_defender: false,
        calls_hit_effect_resolver: false,
        hit_effect_resolver_damage: None,
        damage_after_hit_effects: running_damage_before,
        exits_after_hit_effect_resolver_disabled_defender: false,
    }
}

fn unchanged_connected_melee_protective_item_damage_adjustment(
    running_damage_before: i16,
    decision: ConnectedMeleeProtectiveItemDamageAdjustmentDecision,
    checked_blocking_effect_code: Option<u16>,
    defender_combat_power_score: Option<i16>,
    deflection_roll_1_to_100: Option<u16>,
) -> ConnectedMeleeProtectiveItemDamageAdjustmentPlan {
    ConnectedMeleeProtectiveItemDamageAdjustmentPlan {
        decision,
        checked_blocking_effect_code,
        checked_combat_power_effect_code: defender_combat_power_score
            .map(|_| CONNECTED_MELEE_PROTECTIVE_ITEM_COMBAT_POWER_EFFECT_CODE),
        defender_combat_power_score,
        deflection_roll_1_to_100,
        emits_current_defender_start_message: false,
        emits_non_current_defender_start_message: false,
        strong_deflection_roll_1_to_100: None,
        emits_strong_deflection_message: false,
        partial_deflection_damage_roll: None,
        emits_partial_deflection_message: false,
        durability_reduction: None,
        protective_item_durability_after_reduction: None,
        emits_deflection_end_message: false,
        flushes_display_after_deflection: false,
        protective_item_breaks: false,
        emits_current_defender_break_message: false,
        creates_blocking_effect_child: false,
        attached_blocking_effect_code: None,
        protective_item_durability_after_break_reset: None,
        damage_after_adjustment: running_damage_before,
    }
}

fn subtract_protective_item_durability_byte(durability: u8, reduction: i16) -> u8 {
    durability.wrapping_sub(reduction as u8)
}

impl ConnectedMeleeHitEffectResolverContext {
    const fn injury_tier_evidence(
        &self,
        tier: ConnectedMeleeWeaponInjuryTier,
    ) -> ConnectedMeleeWeaponInjuryTierEvidence {
        match tier {
            ConnectedMeleeWeaponInjuryTier::Major => self.major_injury,
            ConnectedMeleeWeaponInjuryTier::Moderate => self.moderate_injury,
            ConnectedMeleeWeaponInjuryTier::Minor => self.minor_injury,
        }
    }
}

pub const fn connected_melee_wound_ratio(
    defender_max_hit_points: i16,
    defender_hit_points_after: i16,
) -> i16 {
    if defender_hit_points_after <= 0 {
        0
    } else {
        defender_max_hit_points / defender_hit_points_after
    }
}

pub const fn connected_melee_wound_severity(
    wound_ratio: i16,
) -> Option<ConnectedMeleeWoundSeverity> {
    if wound_ratio == 0 {
        Some(ConnectedMeleeWoundSeverity::MortallyInjured)
    } else if wound_ratio <= CONNECTED_MELEE_WOUND_NO_REPORT_RATIO {
        None
    } else if wound_ratio == CONNECTED_MELEE_WOUND_BADLY_DAMAGED_RATIO {
        Some(ConnectedMeleeWoundSeverity::BadlyDamaged)
    } else if wound_ratio == CONNECTED_MELEE_WOUND_WOUNDED_RATIO {
        Some(ConnectedMeleeWoundSeverity::Wounded)
    } else if wound_ratio == CONNECTED_MELEE_WOUND_SERIOUSLY_WOUNDED_RATIO {
        Some(ConnectedMeleeWoundSeverity::SeriouslyWounded)
    } else {
        Some(ConnectedMeleeWoundSeverity::SeverelyInjured)
    }
}

pub const fn melee_strength_damage_bonus(physical_capacity_score: i16) -> i16 {
    let bonus = physical_capacity_score.wrapping_sub(MELEE_DAMAGE_BASE_STRENGTH_OFFSET)
        / MELEE_DAMAGE_BASE_STRENGTH_DIVISOR;
    if bonus < 0 {
        0
    } else {
        bonus
    }
}

pub const fn cap_melee_damage_protection(protection_percent: i16) -> i16 {
    if protection_percent > MELEE_DAMAGE_PROTECTION_PERCENT_MAX {
        MELEE_DAMAGE_PROTECTION_PERCENT_MAX
    } else {
        protection_percent
    }
}

pub fn resolve_attack_turn_delay_divisor(
    combat_power_score: i16,
    physical_capacity_score: i16,
    loadout: AttackTurnDelayLoadout,
) -> AttackTurnDelayDivisorOutcome {
    assert_ne!(
        physical_capacity_score, 0,
        "original attack turn-delay divisor capacity score must not be zero"
    );

    let base_divisor = attack_turn_delay_base_divisor(combat_power_score);
    let selected_item = selected_attack_turn_delay_item(loadout);
    let item_delay_weight_for_ratio = selected_item
        .map(|item| i16::from(item.normalized_delay_weight))
        .unwrap_or(0);
    // The original (`0x3547A`) tests THREE ratios, and the first is asymmetric:
    // the `== 0 → +1` branch divides DOUBLE the item weight (`shl ax,1` at
    // 0x3558E), while the `== 2 → -1` and `> 2 → min` branches use the plain
    // weight. (Differential-fuzz-verified against the original.)
    let doubled_ratio = item_delay_weight_for_ratio.wrapping_mul(2) / physical_capacity_score;
    let plain_ratio = item_delay_weight_for_ratio / physical_capacity_score;
    let mut adjusted_divisor = base_divisor;

    if doubled_ratio == 0 {
        adjusted_divisor = adjusted_divisor.wrapping_add(1);
    }
    if plain_ratio == 2 {
        adjusted_divisor = adjusted_divisor.wrapping_sub(1);
    }
    if plain_ratio > 2 {
        adjusted_divisor = ATTACK_TURN_DELAY_MIN_DIVISOR;
    }

    let final_divisor = if adjusted_divisor <= 0 {
        ATTACK_TURN_DELAY_MIN_DIVISOR
    } else {
        adjusted_divisor
    };

    AttackTurnDelayDivisorOutcome {
        combat_power_score,
        base_divisor,
        selected_item,
        item_delay_weight_for_ratio,
        physical_capacity_score,
        item_to_capacity_ratio: plain_ratio,
        adjusted_divisor,
        final_divisor,
    }
}

pub const fn attack_turn_delay_base_divisor(combat_power_score: i16) -> i16 {
    if combat_power_score < ATTACK_TURN_DELAY_TIER_TWO_MIN_SCORE {
        1
    } else if combat_power_score < ATTACK_TURN_DELAY_TIER_THREE_MIN_SCORE {
        2
    } else if combat_power_score < ATTACK_TURN_DELAY_TIER_FOUR_MIN_SCORE {
        3
    } else if combat_power_score < ATTACK_TURN_DELAY_TIER_FIVE_MIN_SCORE {
        4
    } else {
        5
    }
}

pub const fn selected_attack_turn_delay_item(
    loadout: AttackTurnDelayLoadout,
) -> Option<AttackTurnDelaySelectedItem> {
    let mut selected = match loadout.primary_hand {
        Some(item) => Some(AttackTurnDelaySelectedItem {
            slot: EquippedAttackItemSlot::PrimaryHand,
            record_index: item.record_index,
            raw_delay_weight: item.delay_weight,
            normalized_delay_weight: normalize_attack_item_delay_weight(item.delay_weight),
        }),
        None => None,
    };

    if let Some(item) = loadout.secondary_hand {
        let duplicates_primary = match loadout.primary_hand {
            Some(primary) => primary.record_index == item.record_index,
            None => false,
        };
        if !duplicates_primary {
            selected = Some(AttackTurnDelaySelectedItem {
                slot: EquippedAttackItemSlot::SecondaryHand,
                record_index: item.record_index,
                raw_delay_weight: item.delay_weight,
                normalized_delay_weight: normalize_attack_item_delay_weight(item.delay_weight),
            });
        }
    }

    selected
}

pub const fn normalize_attack_item_delay_weight(delay_weight: u8) -> u8 {
    if delay_weight == 0 {
        ATTACK_TURN_DELAY_DEFAULT_ITEM_WEIGHT
    } else {
        delay_weight
    }
}

pub fn melee_hit_chance_breakdown(context: &MeleeHitAttemptContext) -> MeleeHitChanceBreakdown {
    let equipped_item_contributions = equipped_attack_item_contributions(context.attack_loadout);
    let equipped_item_attack_bonus = equipped_item_contributions
        .iter()
        .fold(0i16, |total, contribution| {
            total.wrapping_add(contribution.attack_bonus)
        });
    let unseen_target_bonus = if context.combatants_visible_to_each_other {
        0
    } else {
        MELEE_UNSEEN_TARGET_HIT_BONUS
    };
    let defender_avoidance_penalty = context.defender_avoidance_effect_magnitude.unwrap_or(0);
    let defender_flag_30_penalty =
        if context.defender_flags_30 & MELEE_DEFENDER_FLAG_30_PENALTY_BIT != 0 {
            MELEE_DEFENDER_FLAG_30_HIT_PENALTY
        } else {
            0
        };

    let unclamped_hit_threshold = if context.defender_vulnerability.is_some() {
        MELEE_VULNERABLE_DEFENDER_HIT_THRESHOLD
    } else {
        context
            .attacker_to_hit_score
            .wrapping_add(equipped_item_attack_bonus)
            .wrapping_add(context.attacker_combat_power_score)
            .wrapping_sub(context.defender_combat_power_score)
            .wrapping_add(context.defender_status_hit_modifier_score)
            .wrapping_add(unseen_target_bonus)
            .wrapping_sub(defender_avoidance_penalty)
            .wrapping_sub(defender_flag_30_penalty)
    };

    MeleeHitChanceBreakdown {
        defender_vulnerability: context.defender_vulnerability,
        attacker_to_hit_score: context.attacker_to_hit_score,
        equipped_item_contributions,
        equipped_item_attack_bonus,
        attacker_combat_power_score: context.attacker_combat_power_score,
        defender_combat_power_score: context.defender_combat_power_score,
        defender_status_hit_modifier_score: context.defender_status_hit_modifier_score,
        unseen_target_bonus,
        defender_avoidance_penalty,
        defender_flag_30_penalty,
        unclamped_hit_threshold,
        clamped_hit_threshold: clamp_melee_hit_threshold(unclamped_hit_threshold),
    }
}

pub fn equipped_attack_item_contributions(
    loadout: MeleeAttackLoadout,
) -> Vec<EquippedAttackItemContribution> {
    let mut contributions = Vec::new();
    if let Some(item) = loadout.primary_hand {
        push_equipped_attack_item_contribution(
            &mut contributions,
            EquippedAttackItemSlot::PrimaryHand,
            item,
        );
    }

    if let Some(item) = loadout.secondary_hand {
        let duplicate_primary = matches!(
            loadout.primary_hand,
            Some(primary) if primary.record_index == item.record_index
        );
        if !duplicate_primary {
            push_equipped_attack_item_contribution(
                &mut contributions,
                EquippedAttackItemSlot::SecondaryHand,
                item,
            );
        }
    }

    contributions
}

pub const fn plan_melee_hit_attempt_text(
    attacker_is_current_actor: bool,
    hit: bool,
    defender_visible_to_current_actor: bool,
) -> Option<MeleeHitAttemptTextPlan> {
    if !attacker_is_current_actor {
        return None;
    }

    Some(MeleeHitAttemptTextPlan {
        action: if hit {
            MeleeHitAttemptTextAction::Hit
        } else {
            MeleeHitAttemptTextAction::TryToHit
        },
        target: if defender_visible_to_current_actor {
            MeleeHitAttemptTextTarget::VisibleMonsterName
        } else {
            MeleeHitAttemptTextTarget::GenericMonster
        },
        appends_exclamation: MELEE_HIT_TEXT_APPENDS_EXCLAMATION,
        flushes_to_display: true,
    })
}

fn push_equipped_attack_item_contribution(
    contributions: &mut Vec<EquippedAttackItemContribution>,
    slot: EquippedAttackItemSlot,
    item: EquippedAttackItem,
) {
    if item.descriptor_has_attack_bonus_flag {
        contributions.push(EquippedAttackItemContribution {
            slot,
            record_index: item.record_index,
            attack_bonus: item.attack_bonus,
        });
    }
}

pub const fn clamp_melee_hit_threshold(hit_threshold: i16) -> i16 {
    if hit_threshold <= MELEE_HIT_THRESHOLD_MIN - 1 {
        MELEE_HIT_THRESHOLD_MIN
    } else if hit_threshold > MELEE_HIT_THRESHOLD_MAX {
        MELEE_HIT_THRESHOLD_MAX
    } else {
        hit_threshold
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn melee_context() -> MeleeHitAttemptContext {
        MeleeHitAttemptContext {
            attacker_record_index: 12,
            attacker_is_current_actor: false,
            defender_flags_2d: 0,
            defender_flags_30: 0,
            defender_turn_delay: 20,
            defender_vulnerability: None,
            attacker_to_hit_score: 50,
            attack_loadout: MeleeAttackLoadout::default(),
            attacker_combat_power_score: 0,
            defender_combat_power_score: 0,
            defender_status_hit_modifier_score: 0,
            combatants_visible_to_each_other: true,
            defender_visible_to_current_actor: true,
            defender_avoidance_effect_magnitude: None,
        }
    }

    fn aftermath_context() -> ConnectedMeleeAftermathContext {
        ConnectedMeleeAftermathContext {
            defender_is_current_actor: false,
            defender_has_active_target: false,
            defender_visible_to_current_actor: true,
            defender_hit_points_after: 12,
            defender_state_flags: 0,
            defender_reaction_flags: CONNECTED_MELEE_NO_TARGET_REACTION_CLEAR_FLAG | 0x10,
            defender_has_consumed_on_hit_status_effect: false,
        }
    }

    fn weapon_corrosion_context() -> ConnectedMeleeWeaponCorrosionContext {
        ConnectedMeleeWeaponCorrosionContext {
            attacker_is_current_actor: true,
            weapon_slot: EquippedAttackItemSlot::PrimaryHand,
            weapon_has_poison_corrosion_effect: true,
            weapon_durability: 2,
            secondary_hand_references_same_weapon: false,
        }
    }

    fn primary_weapon_hit_effect_context() -> ConnectedMeleePrimaryWeaponHitEffectContext {
        ConnectedMeleePrimaryWeaponHitEffectContext {
            running_damage_before: 10,
            weapon_descriptor_has_damage_flag: true,
            descriptor_damage_roll: 4,
            defender_disabled_after_weapon_hit_effect: false,
            hit_effect_resolver_damage: 17,
            defender_disabled_after_hit_effect_resolver: false,
        }
    }

    fn secondary_weapon_hit_effect_context() -> ConnectedMeleeSecondaryWeaponHitEffectContext {
        ConnectedMeleeSecondaryWeaponHitEffectContext {
            running_damage_before: 10,
            primary_weapon_descriptor_damage_contributed: true,
            weapon_descriptor_has_damage_flag: true,
            descriptor_damage_roll: 4,
            secondary_hit_attempt_hits: true,
            defender_disabled_after_weapon_hit_effect: false,
            hit_effect_resolver_damage: 17,
            defender_disabled_after_hit_effect_resolver: false,
        }
    }

    fn injury_tier_evidence(
        defender_has_reaction_effect: bool,
        weapon_has_marker_effect: bool,
        weapon_marker_word_12: Option<u16>,
    ) -> ConnectedMeleeWeaponInjuryTierEvidence {
        ConnectedMeleeWeaponInjuryTierEvidence {
            defender_has_reaction_effect,
            weapon_has_marker_effect,
            weapon_marker_word_12,
        }
    }

    fn hit_effect_resolver_context() -> ConnectedMeleeHitEffectResolverContext {
        ConnectedMeleeHitEffectResolverContext {
            running_damage_before: 13,
            major_injury: injury_tier_evidence(false, false, None),
            moderate_injury: injury_tier_evidence(false, false, None),
            minor_injury: injury_tier_evidence(false, false, None),
            followup_roll_1_to_20: 3,
        }
    }

    fn defender_hit_effect_context() -> ConnectedMeleeDefenderHitEffectContext {
        ConnectedMeleeDefenderHitEffectContext {
            running_damage_before: 12,
            defender_hit_effect_callback_selector: Some(7),
            damage_adjustment_result: 9,
        }
    }

    fn protection_context() -> ConnectedMeleeProtectiveItemDamageAdjustmentContext {
        ConnectedMeleeProtectiveItemDamageAdjustmentContext {
            running_damage_before: 20,
            defender_has_equipment_loadout: true,
            defender_protective_item_present: true,
            protective_item_has_blocking_effect: false,
            defender_combat_power_score: 50,
            deflection_roll_1_to_100: 49,
            defender_is_current_actor: true,
            strong_deflection_roll_1_to_100: 49,
            partial_deflection_damage_roll: 7,
            protective_item_durability_before: 10,
        }
    }

    fn secondary_weapon_followup_context() -> ConnectedMeleeSecondaryWeaponFollowupContext {
        ConnectedMeleeSecondaryWeaponFollowupContext {
            primary_weapon_descriptor_damage_contributed: true,
            attacker_secondary_weapon_blocked: false,
            attacker_physical_capacity_score: 19,
            attacker_kind: 1,
            secondary_weapon_present: true,
            secondary_weapon_matches_primary: false,
        }
    }

    #[test]
    fn melee_hit_threshold_clamps_and_roll_must_be_strictly_below_threshold() {
        let mut low = melee_context();
        low.attacker_to_hit_score = 0;

        let low_hit = resolve_melee_hit_attempt(low.clone(), || 5, || unreachable!());
        assert_eq!(
            low_hit.hit_chance.clamped_hit_threshold,
            MELEE_HIT_THRESHOLD_MIN
        );
        assert!(low_hit.hit);

        let low_miss = resolve_melee_hit_attempt(low, || 6, || unreachable!());
        assert_eq!(
            low_miss.hit_chance.clamped_hit_threshold,
            MELEE_HIT_THRESHOLD_MIN
        );
        assert!(!low_miss.hit);

        let mut high = melee_context();
        high.attacker_to_hit_score = 120;

        let high_hit = resolve_melee_hit_attempt(high.clone(), || 94, || unreachable!());
        assert_eq!(
            high_hit.hit_chance.clamped_hit_threshold,
            MELEE_HIT_THRESHOLD_MAX
        );
        assert!(high_hit.hit);

        let high_miss = resolve_melee_hit_attempt(high, || 95, || unreachable!());
        assert_eq!(
            high_miss.hit_chance.clamped_hit_threshold,
            MELEE_HIT_THRESHOLD_MAX
        );
        assert!(!high_miss.hit);
    }

    #[test]
    fn melee_vulnerable_defender_status_uses_original_high_threshold_path() {
        let mut context = melee_context();
        context.defender_vulnerability = Some(MeleeDefenderVulnerability::PrimaryEffect);
        context.attacker_to_hit_score = -50;

        let outcome = resolve_melee_hit_attempt(context, || 90, || unreachable!());

        assert_eq!(
            outcome.hit_chance.unclamped_hit_threshold,
            MELEE_VULNERABLE_DEFENDER_HIT_THRESHOLD
        );
        assert_eq!(
            outcome.hit_chance.clamped_hit_threshold,
            MELEE_VULNERABLE_DEFENDER_HIT_THRESHOLD
        );
        assert!(outcome.hit);
    }

    #[test]
    fn melee_hit_attempt_current_actor_text_reports_hit_against_visible_monster() {
        let mut context = melee_context();
        context.attacker_is_current_actor = true;
        context.defender_visible_to_current_actor = true;

        let outcome = resolve_melee_hit_attempt(context, || 5, || unreachable!());

        assert!(outcome.hit);
        assert_eq!(
            outcome.current_actor_text,
            Some(MeleeHitAttemptTextPlan {
                action: MeleeHitAttemptTextAction::Hit,
                target: MeleeHitAttemptTextTarget::VisibleMonsterName,
                appends_exclamation: true,
                flushes_to_display: true,
            })
        );
    }

    #[test]
    fn melee_hit_attempt_current_actor_text_reports_miss_against_hidden_monster() {
        let mut context = melee_context();
        context.attacker_is_current_actor = true;
        context.attacker_to_hit_score = MELEE_HIT_THRESHOLD_MIN;
        context.defender_visible_to_current_actor = false;

        let outcome = resolve_melee_hit_attempt(
            context,
            || MELEE_HIT_THRESHOLD_MIN as u16,
            || unreachable!(),
        );

        assert!(!outcome.hit);
        assert_eq!(
            outcome.current_actor_text,
            Some(MeleeHitAttemptTextPlan {
                action: MeleeHitAttemptTextAction::TryToHit,
                target: MeleeHitAttemptTextTarget::GenericMonster,
                appends_exclamation: true,
                flushes_to_display: true,
            })
        );
    }

    #[test]
    fn melee_hit_attempt_non_current_attacker_does_not_emit_player_text() {
        let outcome = resolve_melee_hit_attempt(melee_context(), || 5, || unreachable!());

        assert!(outcome.hit);
        assert_eq!(outcome.current_actor_text, None);
    }

    #[test]
    fn melee_equipped_attack_items_contribute_once_per_distinct_held_record() {
        let primary = EquippedAttackItem {
            record_index: 3,
            descriptor_has_attack_bonus_flag: true,
            attack_bonus: 7,
        };
        let duplicate_second_hand = EquippedAttackItem {
            record_index: 3,
            descriptor_has_attack_bonus_flag: true,
            attack_bonus: 11,
        };
        let distinct_second_hand = EquippedAttackItem {
            record_index: 4,
            descriptor_has_attack_bonus_flag: true,
            attack_bonus: 11,
        };

        let duplicate_contributions = equipped_attack_item_contributions(MeleeAttackLoadout {
            primary_hand: Some(primary),
            secondary_hand: Some(duplicate_second_hand),
        });
        assert_eq!(
            duplicate_contributions,
            vec![EquippedAttackItemContribution {
                slot: EquippedAttackItemSlot::PrimaryHand,
                record_index: 3,
                attack_bonus: 7,
            }]
        );

        let distinct_contributions = equipped_attack_item_contributions(MeleeAttackLoadout {
            primary_hand: Some(primary),
            secondary_hand: Some(distinct_second_hand),
        });
        assert_eq!(
            distinct_contributions,
            vec![
                EquippedAttackItemContribution {
                    slot: EquippedAttackItemSlot::PrimaryHand,
                    record_index: 3,
                    attack_bonus: 7,
                },
                EquippedAttackItemContribution {
                    slot: EquippedAttackItemSlot::SecondaryHand,
                    record_index: 4,
                    attack_bonus: 11,
                },
            ]
        );

        let mut context = melee_context();
        context.attack_loadout = MeleeAttackLoadout {
            primary_hand: Some(EquippedAttackItem {
                record_index: 5,
                descriptor_has_attack_bonus_flag: true,
                attack_bonus: i16::MAX,
            }),
            secondary_hand: Some(EquippedAttackItem {
                record_index: 6,
                descriptor_has_attack_bonus_flag: true,
                attack_bonus: 1,
            }),
        };

        assert_eq!(
            melee_hit_chance_breakdown(&context).equipped_item_attack_bonus,
            i16::MIN
        );
    }

    #[test]
    fn melee_hit_breakdown_applies_power_visibility_avoidance_and_flag_modifiers() {
        let mut context = melee_context();
        context.attack_loadout = MeleeAttackLoadout {
            primary_hand: Some(EquippedAttackItem {
                record_index: 3,
                descriptor_has_attack_bonus_flag: true,
                attack_bonus: 7,
            }),
            secondary_hand: None,
        };
        context.attacker_combat_power_score = 5;
        context.defender_combat_power_score = 8;
        context.defender_status_hit_modifier_score = 3;
        context.combatants_visible_to_each_other = false;
        context.defender_avoidance_effect_magnitude = Some(4);
        context.defender_flags_30 = MELEE_DEFENDER_FLAG_30_PENALTY_BIT;

        let breakdown = melee_hit_chance_breakdown(&context);

        assert_eq!(breakdown.equipped_item_attack_bonus, 7);
        assert_eq!(breakdown.unseen_target_bonus, MELEE_UNSEEN_TARGET_HIT_BONUS);
        assert_eq!(breakdown.defender_avoidance_penalty, 4);
        assert_eq!(
            breakdown.defender_flag_30_penalty,
            MELEE_DEFENDER_FLAG_30_HIT_PENALTY
        );
        assert_eq!(breakdown.unclamped_hit_threshold, 63);
        assert_eq!(breakdown.clamped_hit_threshold, 63);
    }

    #[test]
    fn melee_strength_damage_bonus_matches_original_signed_offset_floor() {
        assert_eq!(melee_strength_damage_bonus(15), 0);
        assert_eq!(melee_strength_damage_bonus(17), 0);
        assert_eq!(melee_strength_damage_bonus(18), 0);
        assert_eq!(melee_strength_damage_bonus(19), 0);
        assert_eq!(melee_strength_damage_bonus(20), 1);
        assert_eq!(melee_strength_damage_bonus(25), 3);
    }

    #[test]
    fn connected_melee_post_adjustment_protection_adds_absorption_and_caps() {
        let plan = resolve_connected_melee_post_adjustment_protection(
            ConnectedMeleePostAdjustmentProtectionContext {
                running_damage_before_protection: 25,
                capped_base_protection_percent_before_absorption: 80,
                defender_absorption_score: 20,
                defender_hit_points_before: 30,
            },
        );

        assert_eq!(
            plan,
            ConnectedMeleePostAdjustmentProtectionPlan {
                checked_absorption_effect_code: MELEE_DAMAGE_DEFENDER_ABSORPTION_EFFECT_CODE,
                damage_before_protection: 25,
                capped_base_protection_percent_before_absorption: 80,
                defender_absorption_score: 20,
                final_protection_percent: MELEE_DAMAGE_PROTECTION_PERCENT_MAX,
                protection_low_word_product: 2250,
                damage_reduction: 22,
                applied_damage: 3,
                defender_hit_points_before: 30,
                defender_hit_points_after: 27,
            }
        );
    }

    #[test]
    fn connected_melee_post_adjustment_protection_preserves_low_word_product_and_hp_wrapping() {
        let plan = resolve_connected_melee_post_adjustment_protection(
            ConnectedMeleePostAdjustmentProtectionContext {
                running_damage_before_protection: 0x4000,
                capped_base_protection_percent_before_absorption: 4,
                defender_absorption_score: 0,
                defender_hit_points_before: -32000,
            },
        );

        assert_eq!(plan.final_protection_percent, 4);
        assert_eq!(plan.protection_low_word_product, 0);
        assert_eq!(plan.damage_reduction, 0);
        assert_eq!(plan.applied_damage, 0x4000);
        assert_eq!(plan.defender_hit_points_after, 17152);
    }

    #[test]
    fn connected_melee_post_adjustment_protection_floors_negative_damage_to_zero() {
        let plan = resolve_connected_melee_post_adjustment_protection(
            ConnectedMeleePostAdjustmentProtectionContext {
                running_damage_before_protection: -5,
                capped_base_protection_percent_before_absorption: 0,
                defender_absorption_score: 0,
                defender_hit_points_before: 12,
            },
        );

        assert_eq!(plan.protection_low_word_product, 0);
        assert_eq!(plan.damage_reduction, 0);
        assert_eq!(plan.applied_damage, 0);
        assert_eq!(plan.defender_hit_points_after, 12);
    }

    #[test]
    fn connected_melee_hit_damage_applies_non_current_defender_protection_cap() {
        let outcome = resolve_connected_melee_hit_damage(ConnectedMeleeHitDamageContext {
            attacker_physical_capacity_score: 28,
            attacker_damage_score: 10,
            equipped_item_damage_bonus: 5,
            defender_base_protection_score: 40,
            defender_is_current_actor: false,
            defender_absorption_score: 5,
            defender_hit_points_before: 30,
        });

        assert_eq!(
            outcome,
            ConnectedMeleeHitDamageBreakdown {
                attacker_physical_capacity_score: 28,
                strength_damage_bonus: 5,
                attacker_damage_score: 10,
                equipped_item_damage_bonus: 5,
                incoming_damage_score: 20,
                defender_base_protection_score: 40,
                non_current_defender_protection_bonus_applied: true,
                capped_base_protection_percent: MELEE_DAMAGE_PROTECTION_PERCENT_MAX,
                defender_absorption_score: 5,
                final_protection_percent: MELEE_DAMAGE_PROTECTION_PERCENT_MAX,
                protection_low_word_product: 1800,
                damage_reduction: 18,
                applied_damage: 2,
                defender_hit_points_before: 30,
                defender_hit_points_after: 28,
            }
        );
    }

    #[test]
    fn connected_melee_pre_protection_damage_exposes_adjustment_input() {
        let plan = plan_connected_melee_pre_protection_damage(ConnectedMeleeHitDamageContext {
            attacker_physical_capacity_score: 28,
            attacker_damage_score: 10,
            equipped_item_damage_bonus: 5,
            defender_base_protection_score: 40,
            defender_is_current_actor: false,
            defender_absorption_score: 5,
            defender_hit_points_before: 30,
        });

        assert_eq!(
            plan,
            ConnectedMeleePreProtectionDamagePlan {
                attacker_physical_capacity_score: 28,
                strength_damage_bonus: 5,
                attacker_damage_score: 10,
                equipped_item_damage_bonus: 5,
                incoming_damage_score: 20,
                defender_base_protection_score: 40,
                non_current_defender_protection_bonus_applied: true,
                capped_base_protection_percent: MELEE_DAMAGE_PROTECTION_PERCENT_MAX,
            }
        );
    }

    #[test]
    fn connected_melee_hit_damage_uses_current_defender_absorption_without_multiplier() {
        let outcome = resolve_connected_melee_hit_damage(ConnectedMeleeHitDamageContext {
            attacker_physical_capacity_score: 28,
            attacker_damage_score: 8,
            equipped_item_damage_bonus: 12,
            defender_base_protection_score: 10,
            defender_is_current_actor: true,
            defender_absorption_score: 20,
            defender_hit_points_before: 25,
        });

        assert_eq!(outcome.incoming_damage_score, 25);
        assert!(!outcome.non_current_defender_protection_bonus_applied);
        assert_eq!(outcome.capped_base_protection_percent, 10);
        assert_eq!(outcome.final_protection_percent, 30);
        assert_eq!(outcome.protection_low_word_product, 750);
        assert_eq!(outcome.damage_reduction, 7);
        assert_eq!(outcome.applied_damage, 18);
        assert_eq!(outcome.defender_hit_points_after, 7);
    }

    #[test]
    fn connected_melee_hit_damage_preserves_low_word_percentage_and_hp_wrapping() {
        let outcome = resolve_connected_melee_hit_damage(ConnectedMeleeHitDamageContext {
            attacker_physical_capacity_score: 18,
            attacker_damage_score: 0x4000,
            equipped_item_damage_bonus: 0,
            defender_base_protection_score: 4,
            defender_is_current_actor: true,
            defender_absorption_score: 0,
            defender_hit_points_before: -32000,
        });

        assert_eq!(outcome.incoming_damage_score, 0x4000);
        assert_eq!(outcome.protection_low_word_product, 0);
        assert_eq!(outcome.damage_reduction, 0);
        assert_eq!(outcome.applied_damage, 0x4000);
        assert_eq!(outcome.defender_hit_points_after, 17152);
    }

    #[test]
    fn connected_melee_weapon_corrosion_skips_weapon_without_poison_effect() {
        let mut context = weapon_corrosion_context();
        context.weapon_has_poison_corrosion_effect = false;
        context.weapon_durability = 7;

        let plan = plan_connected_melee_weapon_corrosion(context);

        assert_eq!(
            plan,
            ConnectedMeleeWeaponCorrosionPlan {
                checked_effect_code: CONNECTED_MELEE_WEAPON_POISON_CORROSION_EFFECT_CODE,
                sound_selector: None,
                emits_poison_corrosion_message: false,
                weapon_durability_after: 7,
                weapon_crumbles: false,
                clears_primary_hand: false,
                clears_secondary_hand: false,
                clears_weapon_state_bytes: false,
                runs_destroyed_weapon_cleanup: false,
                emits_weapon_crumbles_message: false,
            }
        );
    }

    #[test]
    fn connected_melee_weapon_corrosion_decrements_and_reports_current_actor_weapon() {
        let plan = plan_connected_melee_weapon_corrosion(weapon_corrosion_context());

        assert_eq!(
            plan,
            ConnectedMeleeWeaponCorrosionPlan {
                checked_effect_code: CONNECTED_MELEE_WEAPON_POISON_CORROSION_EFFECT_CODE,
                sound_selector: Some(CONNECTED_MELEE_WEAPON_CORROSION_SOUND_SELECTOR),
                emits_poison_corrosion_message: true,
                weapon_durability_after: 1,
                weapon_crumbles: false,
                clears_primary_hand: false,
                clears_secondary_hand: false,
                clears_weapon_state_bytes: false,
                runs_destroyed_weapon_cleanup: false,
                emits_weapon_crumbles_message: false,
            }
        );
    }

    #[test]
    fn connected_melee_weapon_corrosion_crumbles_primary_and_paired_secondary_weapon() {
        let mut context = weapon_corrosion_context();
        context.weapon_durability = 1;
        context.secondary_hand_references_same_weapon = true;

        let plan = plan_connected_melee_weapon_corrosion(context);

        assert!(plan.weapon_crumbles);
        assert_eq!(plan.weapon_durability_after, 0);
        assert!(plan.clears_primary_hand);
        assert!(plan.clears_secondary_hand);
        assert!(plan.clears_weapon_state_bytes);
        assert!(plan.runs_destroyed_weapon_cleanup);
        assert!(plan.emits_weapon_crumbles_message);
    }

    #[test]
    fn connected_melee_weapon_corrosion_secondary_weapon_crumbles_silently_for_non_current_actor() {
        let mut context = weapon_corrosion_context();
        context.attacker_is_current_actor = false;
        context.weapon_slot = EquippedAttackItemSlot::SecondaryHand;
        context.weapon_durability = 1;

        let plan = plan_connected_melee_weapon_corrosion(context);

        assert_eq!(
            plan.sound_selector,
            Some(CONNECTED_MELEE_WEAPON_CORROSION_SOUND_SELECTOR)
        );
        assert!(!plan.emits_poison_corrosion_message);
        assert!(!plan.clears_primary_hand);
        assert!(plan.clears_secondary_hand);
        assert!(!plan.emits_weapon_crumbles_message);
    }

    #[test]
    fn connected_melee_weapon_corrosion_zero_durability_wraps_without_crumbling() {
        let mut context = weapon_corrosion_context();
        context.weapon_durability = 0;

        let plan = plan_connected_melee_weapon_corrosion(context);

        assert_eq!(plan.weapon_durability_after, u8::MAX);
        assert!(!plan.weapon_crumbles);
        assert!(!plan.clears_primary_hand);
        assert!(!plan.runs_destroyed_weapon_cleanup);
    }

    #[test]
    fn connected_melee_primary_weapon_hit_effects_apply_without_descriptor_damage() {
        let mut context = primary_weapon_hit_effect_context();
        context.weapon_descriptor_has_damage_flag = false;
        context.descriptor_damage_roll = 99;

        let plan = plan_connected_melee_primary_weapon_hit_effects(context);

        assert_eq!(plan.weapon_slot, EquippedAttackItemSlot::PrimaryHand);
        assert_eq!(
            plan.decision,
            ConnectedMeleeWeaponHitEffectDecision::Applied
        );
        assert_eq!(
            plan.checked_descriptor_damage_flag,
            CONNECTED_MELEE_WEAPON_DESCRIPTOR_DAMAGE_FLAG
        );
        assert_eq!(plan.descriptor_damage_roll, None);
        assert_eq!(plan.damage_after_descriptor, context.running_damage_before);
        assert!(!plan.marks_primary_descriptor_damage_contributed);
        assert!(plan.applies_weapon_hit_effect);
        assert_eq!(
            plan.weapon_hit_effect_code,
            Some(CONNECTED_MELEE_WEAPON_HIT_EFFECT_CODE)
        );
        assert!(plan.calls_hit_effect_resolver);
        assert_eq!(
            plan.hit_effect_resolver_damage,
            Some(context.hit_effect_resolver_damage)
        );
        assert_eq!(
            plan.damage_after_hit_effects,
            context.hit_effect_resolver_damage
        );
    }

    #[test]
    fn connected_melee_primary_weapon_hit_effects_mark_descriptor_damage_and_wrap_add() {
        let mut context = primary_weapon_hit_effect_context();
        context.running_damage_before = i16::MAX;
        context.descriptor_damage_roll = 2;
        context.hit_effect_resolver_damage = -12;

        let plan = plan_connected_melee_primary_weapon_hit_effects(context);

        assert_eq!(plan.descriptor_damage_roll, Some(2));
        assert_eq!(plan.damage_after_descriptor, i16::MIN + 1);
        assert!(plan.marks_primary_descriptor_damage_contributed);
        assert_eq!(plan.damage_after_hit_effects, -12);
    }

    #[test]
    fn connected_melee_primary_weapon_hit_effects_exit_when_item_effect_disables_defender() {
        let mut context = primary_weapon_hit_effect_context();
        context.defender_disabled_after_weapon_hit_effect = true;
        context.hit_effect_resolver_damage = 99;

        let plan = plan_connected_melee_primary_weapon_hit_effects(context);

        assert_eq!(
            plan.decision,
            ConnectedMeleeWeaponHitEffectDecision::ExitedAfterWeaponHitEffectDisabledDefender
        );
        assert!(plan.applies_weapon_hit_effect);
        assert!(plan.exits_after_weapon_hit_effect_disabled_defender);
        assert!(!plan.calls_hit_effect_resolver);
        assert_eq!(plan.hit_effect_resolver_damage, None);
        assert_eq!(plan.damage_after_hit_effects, 14);
    }

    #[test]
    fn connected_melee_secondary_weapon_hit_effects_skip_when_descriptor_damage_missing() {
        let mut context = secondary_weapon_hit_effect_context();
        context.weapon_descriptor_has_damage_flag = false;

        let plan = plan_connected_melee_secondary_weapon_hit_effects(context);

        assert_eq!(plan.weapon_slot, EquippedAttackItemSlot::SecondaryHand);
        assert_eq!(
            plan.decision,
            ConnectedMeleeWeaponHitEffectDecision::SkippedMissingSecondaryDescriptorDamage
        );
        assert_eq!(plan.descriptor_damage_roll, None);
        assert_eq!(plan.damage_after_descriptor, context.running_damage_before);
        assert!(!plan.applies_weapon_hit_effect);
        assert!(!plan.calls_hit_effect_resolver);
        assert_eq!(plan.damage_after_hit_effects, context.running_damage_before);
    }

    #[test]
    fn connected_melee_secondary_weapon_hit_effects_skip_when_required_reroll_misses() {
        let mut context = secondary_weapon_hit_effect_context();
        context.secondary_hit_attempt_hits = false;

        let plan = plan_connected_melee_secondary_weapon_hit_effects(context);

        assert_eq!(
            plan.decision,
            ConnectedMeleeWeaponHitEffectDecision::SkippedMissedSecondaryHitAttempt
        );
        assert!(plan.rechecks_secondary_hit_attempt);
        assert_eq!(plan.secondary_hit_attempt_hit, Some(false));
        assert_eq!(plan.sound_selector, None);
        assert!(!plan.applies_weapon_hit_effect);
        assert_eq!(plan.damage_after_hit_effects, context.running_damage_before);
    }

    #[test]
    fn connected_melee_secondary_weapon_hit_effects_play_sound_after_required_reroll_hits() {
        let context = secondary_weapon_hit_effect_context();

        let plan = plan_connected_melee_secondary_weapon_hit_effects(context);

        assert_eq!(
            plan.decision,
            ConnectedMeleeWeaponHitEffectDecision::Applied
        );
        assert!(plan.rechecks_secondary_hit_attempt);
        assert_eq!(plan.secondary_hit_attempt_hit, Some(true));
        assert_eq!(
            plan.sound_selector,
            Some(CONNECTED_MELEE_SECONDARY_WEAPON_HIT_SOUND_SELECTOR)
        );
        assert_eq!(
            plan.descriptor_damage_roll,
            Some(context.descriptor_damage_roll)
        );
        assert_eq!(plan.damage_after_descriptor, 14);
        assert_eq!(
            plan.weapon_hit_effect_code,
            Some(CONNECTED_MELEE_WEAPON_HIT_EFFECT_CODE)
        );
        assert!(plan.calls_hit_effect_resolver);
        assert_eq!(
            plan.damage_after_hit_effects,
            context.hit_effect_resolver_damage
        );
    }

    #[test]
    fn connected_melee_secondary_weapon_hit_effects_skip_reroll_when_primary_did_not_contribute() {
        let mut context = secondary_weapon_hit_effect_context();
        context.primary_weapon_descriptor_damage_contributed = false;
        context.secondary_hit_attempt_hits = false;

        let plan = plan_connected_melee_secondary_weapon_hit_effects(context);

        assert_eq!(
            plan.decision,
            ConnectedMeleeWeaponHitEffectDecision::Applied
        );
        assert!(!plan.rechecks_secondary_hit_attempt);
        assert_eq!(plan.secondary_hit_attempt_hit, None);
        assert_eq!(plan.sound_selector, None);
        assert!(plan.applies_weapon_hit_effect);
        assert!(plan.calls_hit_effect_resolver);
    }

    #[test]
    fn connected_melee_secondary_weapon_hit_effects_exit_when_resolver_disables_defender() {
        let mut context = secondary_weapon_hit_effect_context();
        context.defender_disabled_after_hit_effect_resolver = true;

        let plan = plan_connected_melee_secondary_weapon_hit_effects(context);

        assert_eq!(
            plan.decision,
            ConnectedMeleeWeaponHitEffectDecision::ExitedAfterHitEffectResolverDisabledDefender
        );
        assert!(plan.calls_hit_effect_resolver);
        assert!(plan.exits_after_hit_effect_resolver_disabled_defender);
        assert_eq!(
            plan.damage_after_hit_effects,
            context.hit_effect_resolver_damage
        );
    }

    #[test]
    fn connected_melee_hit_effect_resolver_tier_codes_match_recovered_table() {
        assert_eq!(
            ConnectedMeleeWeaponInjuryTier::Major.defender_reaction_effect_code(),
            CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MAJOR_DEFENDER_EFFECT_CODE
        );
        assert_eq!(
            ConnectedMeleeWeaponInjuryTier::Major.expected_weapon_marker_word(),
            CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MAJOR_WEAPON_MARKER_WORD
        );
        assert_eq!(
            ConnectedMeleeWeaponInjuryTier::Moderate.defender_reaction_effect_code(),
            CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MODERATE_DEFENDER_EFFECT_CODE
        );
        assert_eq!(
            ConnectedMeleeWeaponInjuryTier::Moderate.expected_weapon_marker_word(),
            CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MODERATE_WEAPON_MARKER_WORD
        );
        assert_eq!(
            ConnectedMeleeWeaponInjuryTier::Minor.defender_reaction_effect_code(),
            CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MINOR_DEFENDER_EFFECT_CODE
        );
        assert_eq!(
            ConnectedMeleeWeaponInjuryTier::Minor.expected_weapon_marker_word(),
            CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MINOR_WEAPON_MARKER_WORD
        );
    }

    #[test]
    fn connected_melee_hit_effect_resolver_returns_damage_when_no_tier_matches() {
        let context = hit_effect_resolver_context();

        let plan = plan_connected_melee_hit_effect_resolver(context);

        assert_eq!(plan.selected_tier, None);
        assert_eq!(plan.checked_tiers.len(), 3);
        assert!(plan
            .checked_tiers
            .iter()
            .all(|tier_check| !tier_check.defender_reaction_effect_present));
        assert!(plan.checked_tiers.iter().all(|tier_check| {
            tier_check.checked_weapon_marker_effect_code.is_none()
                && tier_check.weapon_marker_effect_present.is_none()
        }));
        assert!(!plan.emits_defender_name_message);
        assert_eq!(plan.emits_selected_tier_message, None);
        assert!(!plan.flushes_display);
        assert_eq!(plan.followup_roll_1_to_20, None);
        assert_eq!(plan.damage_after_resolver, context.running_damage_before);
    }

    #[test]
    fn connected_melee_hit_effect_resolver_checks_weapon_marker_only_after_defender_effect() {
        let mut context = hit_effect_resolver_context();
        context.major_injury = injury_tier_evidence(true, false, None);

        let plan = plan_connected_melee_hit_effect_resolver(context);
        let major_check = plan.checked_tiers[0];
        let moderate_check = plan.checked_tiers[1];

        assert_eq!(major_check.tier, ConnectedMeleeWeaponInjuryTier::Major);
        assert_eq!(
            major_check.checked_weapon_marker_effect_code,
            Some(CONNECTED_MELEE_HIT_EFFECT_RESOLVER_WEAPON_MARKER_EFFECT_CODE)
        );
        assert_eq!(major_check.weapon_marker_effect_present, Some(false));
        assert_eq!(major_check.expected_weapon_marker_word_12, Some(0x0036));
        assert!(!major_check.matched);

        assert_eq!(
            moderate_check.tier,
            ConnectedMeleeWeaponInjuryTier::Moderate
        );
        assert_eq!(moderate_check.checked_weapon_marker_effect_code, None);
        assert_eq!(moderate_check.weapon_marker_effect_present, None);
        assert_eq!(moderate_check.expected_weapon_marker_word_12, None);
    }

    #[test]
    fn connected_melee_hit_effect_resolver_rejects_wrong_weapon_marker_word() {
        let mut context = hit_effect_resolver_context();
        context.major_injury = injury_tier_evidence(true, true, Some(0xffff));

        let plan = plan_connected_melee_hit_effect_resolver(context);
        let major_check = plan.checked_tiers[0];

        assert_eq!(plan.selected_tier, None);
        assert_eq!(major_check.weapon_marker_word_12, Some(0xffff));
        assert_eq!(
            major_check.expected_weapon_marker_word_12,
            Some(CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MAJOR_WEAPON_MARKER_WORD)
        );
        assert!(!major_check.matched);
    }

    #[test]
    fn connected_melee_hit_effect_resolver_preserves_original_tier_priority() {
        let mut context = hit_effect_resolver_context();
        context.major_injury = injury_tier_evidence(
            true,
            true,
            Some(CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MAJOR_WEAPON_MARKER_WORD),
        );
        context.moderate_injury = injury_tier_evidence(
            true,
            true,
            Some(CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MODERATE_WEAPON_MARKER_WORD),
        );

        let plan = plan_connected_melee_hit_effect_resolver(context);

        assert_eq!(
            plan.selected_tier,
            Some(ConnectedMeleeWeaponInjuryTier::Major)
        );
        assert_eq!(plan.checked_tiers.len(), 1);
        assert!(plan.checked_tiers[0].matched);
        assert!(plan.emits_defender_name_message);
        assert_eq!(
            plan.emits_selected_tier_message,
            Some(ConnectedMeleeWeaponInjuryTier::Major)
        );
        assert!(plan.flushes_display);
        assert_eq!(plan.followup_roll_1_to_20, Some(3));
        assert_eq!(plan.damage_after_resolver, context.running_damage_before);
    }

    #[test]
    fn connected_melee_hit_effect_resolver_zero_damage_match_returns_without_text_or_roll() {
        let mut context = hit_effect_resolver_context();
        context.running_damage_before = 0;
        context.major_injury = injury_tier_evidence(
            true,
            true,
            Some(CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MAJOR_WEAPON_MARKER_WORD),
        );
        context.moderate_injury = injury_tier_evidence(
            true,
            true,
            Some(CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MODERATE_WEAPON_MARKER_WORD),
        );

        let plan = plan_connected_melee_hit_effect_resolver(context);

        assert_eq!(plan.selected_tier, None);
        assert_eq!(plan.checked_tiers.len(), 1);
        assert!(plan.checked_tiers[0].matched);
        assert!(!plan.emits_defender_name_message);
        assert_eq!(plan.emits_selected_tier_message, None);
        assert!(!plan.flushes_display);
        assert_eq!(plan.followup_roll_1_to_20, None);
        assert!(!plan.creates_followup_effect_child);
        assert_eq!(plan.damage_after_resolver, 0);
    }

    #[test]
    fn connected_melee_hit_effect_resolver_selects_later_tier_after_earlier_miss() {
        let mut context = hit_effect_resolver_context();
        context.major_injury = injury_tier_evidence(true, true, Some(0xffff));
        context.moderate_injury = injury_tier_evidence(
            true,
            true,
            Some(CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MODERATE_WEAPON_MARKER_WORD),
        );

        let plan = plan_connected_melee_hit_effect_resolver(context);

        assert_eq!(
            plan.selected_tier,
            Some(ConnectedMeleeWeaponInjuryTier::Moderate)
        );
        assert_eq!(plan.checked_tiers.len(), 2);
        assert!(!plan.checked_tiers[0].matched);
        assert!(plan.checked_tiers[1].matched);
    }

    #[test]
    fn connected_melee_hit_effect_resolver_followup_roll_must_be_below_three() {
        let mut context = hit_effect_resolver_context();
        context.minor_injury = injury_tier_evidence(
            true,
            true,
            Some(CONNECTED_MELEE_HIT_EFFECT_RESOLVER_MINOR_WEAPON_MARKER_WORD),
        );

        let miss = plan_connected_melee_hit_effect_resolver(context);

        assert_eq!(
            miss.selected_tier,
            Some(ConnectedMeleeWeaponInjuryTier::Minor)
        );
        assert_eq!(miss.followup_roll_1_to_20, Some(3));
        assert!(!miss.creates_followup_effect_child);
        assert!(!miss.calls_followup_effect_attachment);
        assert!(!miss.calls_followup_effect_service);

        context.followup_roll_1_to_20 = 2;
        let hit = plan_connected_melee_hit_effect_resolver(context);

        assert_eq!(hit.followup_roll_1_to_20, Some(2));
        assert!(hit.creates_followup_effect_child);
        assert!(hit.calls_followup_effect_attachment);
        assert!(hit.calls_followup_effect_service);
    }

    #[test]
    fn connected_melee_defender_hit_effects_skip_callback_when_effect_is_missing() {
        let mut context = defender_hit_effect_context();
        context.defender_hit_effect_callback_selector = None;

        let plan = plan_connected_melee_defender_hit_effects(context);

        assert_eq!(
            plan,
            ConnectedMeleeDefenderHitEffectPlan {
                checked_effect_code: CONNECTED_MELEE_DEFENDER_HIT_EFFECT_CODE,
                callback_selector: None,
                dispatches_callback: false,
                damage_before_adjustment: context.running_damage_before,
                calls_damage_adjustment: true,
                damage_after_adjustment: context.damage_adjustment_result,
            }
        );
    }

    #[test]
    fn connected_melee_defender_hit_effects_dispatch_even_zero_callback_selector() {
        let mut context = defender_hit_effect_context();
        context.defender_hit_effect_callback_selector = Some(0);

        let plan = plan_connected_melee_defender_hit_effects(context);

        assert_eq!(plan.callback_selector, Some(0));
        assert!(plan.dispatches_callback);
        assert!(plan.calls_damage_adjustment);
    }

    #[test]
    fn connected_melee_defender_hit_effects_replace_damage_with_adjustment_result() {
        let mut context = defender_hit_effect_context();
        context.running_damage_before = 40;
        context.damage_adjustment_result = -3;

        let plan = plan_connected_melee_defender_hit_effects(context);

        assert_eq!(plan.callback_selector, Some(7));
        assert!(plan.dispatches_callback);
        assert_eq!(plan.damage_before_adjustment, 40);
        assert_eq!(plan.damage_after_adjustment, -3);
    }

    #[test]
    fn connected_melee_protective_item_adjustment_skips_missing_equipment_loadout() {
        let mut context = protection_context();
        context.defender_has_equipment_loadout = false;

        let plan = plan_connected_melee_protective_item_damage_adjustment(context);

        assert_eq!(
            plan.decision,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::UnchangedMissingEquipmentLoadout
        );
        assert_eq!(plan.checked_blocking_effect_code, None);
        assert_eq!(plan.checked_combat_power_effect_code, None);
        assert_eq!(plan.deflection_roll_1_to_100, None);
        assert_eq!(plan.damage_after_adjustment, context.running_damage_before);
    }

    #[test]
    fn connected_melee_protective_item_adjustment_skips_missing_protective_item() {
        let mut context = protection_context();
        context.defender_protective_item_present = false;

        let plan = plan_connected_melee_protective_item_damage_adjustment(context);

        assert_eq!(
            plan.decision,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::UnchangedMissingProtectiveItem
        );
        assert_eq!(plan.checked_blocking_effect_code, None);
        assert_eq!(plan.defender_combat_power_score, None);
        assert_eq!(plan.damage_after_adjustment, context.running_damage_before);
    }

    #[test]
    fn connected_melee_protective_item_adjustment_skips_blocking_effect() {
        let mut context = protection_context();
        context.protective_item_has_blocking_effect = true;

        let plan = plan_connected_melee_protective_item_damage_adjustment(context);

        assert_eq!(
            plan.decision,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::UnchangedBlockedByProtectiveItemEffect
        );
        assert_eq!(
            plan.checked_blocking_effect_code,
            Some(CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE)
        );
        assert_eq!(plan.checked_combat_power_effect_code, None);
        assert_eq!(plan.deflection_roll_1_to_100, None);
        assert_eq!(plan.damage_after_adjustment, context.running_damage_before);
    }

    #[test]
    fn connected_melee_protective_item_adjustment_requires_strict_deflection_roll() {
        let mut context = protection_context();
        context.deflection_roll_1_to_100 = context.defender_combat_power_score as u16;

        let miss = plan_connected_melee_protective_item_damage_adjustment(context);

        assert_eq!(
            miss.decision,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::UnchangedFailedDeflectionRoll
        );
        assert_eq!(
            miss.checked_combat_power_effect_code,
            Some(CONNECTED_MELEE_PROTECTIVE_ITEM_COMBAT_POWER_EFFECT_CODE)
        );
        assert_eq!(miss.defender_combat_power_score, Some(50));
        assert_eq!(miss.deflection_roll_1_to_100, Some(50));
        assert_eq!(miss.damage_after_adjustment, context.running_damage_before);

        context.deflection_roll_1_to_100 = 49;
        let hit = plan_connected_melee_protective_item_damage_adjustment(context);

        assert_ne!(
            hit.decision,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::UnchangedFailedDeflectionRoll
        );
        assert_eq!(hit.deflection_roll_1_to_100, Some(49));
    }

    #[test]
    fn connected_melee_protective_item_adjustment_strong_deflection_reduces_to_one() {
        let plan = plan_connected_melee_protective_item_damage_adjustment(protection_context());

        assert_eq!(
            plan.decision,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::ReducedToOneByStrongDeflection
        );
        assert!(plan.emits_current_defender_start_message);
        assert!(!plan.emits_non_current_defender_start_message);
        assert_eq!(plan.strong_deflection_roll_1_to_100, Some(49));
        assert!(plan.emits_strong_deflection_message);
        assert_eq!(plan.partial_deflection_damage_roll, None);
        assert_eq!(plan.durability_reduction, Some(5));
        assert_eq!(plan.protective_item_durability_after_reduction, Some(5));
        assert!(plan.emits_deflection_end_message);
        assert!(plan.flushes_display_after_deflection);
        assert!(!plan.protective_item_breaks);
        assert_eq!(
            plan.damage_after_adjustment,
            CONNECTED_MELEE_PROTECTIVE_ITEM_DAMAGE_FLOOR
        );
    }

    #[test]
    fn connected_melee_protective_item_adjustment_partial_deflection_uses_damage_roll() {
        let mut context = protection_context();
        context.defender_is_current_actor = false;
        context.strong_deflection_roll_1_to_100 = context.defender_combat_power_score as u16;

        let plan = plan_connected_melee_protective_item_damage_adjustment(context);

        assert_eq!(
            plan.decision,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::ReducedByPartialDeflection
        );
        assert!(!plan.emits_current_defender_start_message);
        assert!(plan.emits_non_current_defender_start_message);
        assert_eq!(plan.strong_deflection_roll_1_to_100, Some(50));
        assert!(!plan.emits_strong_deflection_message);
        assert_eq!(plan.partial_deflection_damage_roll, Some(7));
        assert!(plan.emits_partial_deflection_message);
        assert_eq!(plan.durability_reduction, Some(3));
        assert_eq!(plan.protective_item_durability_after_reduction, Some(7));
        assert_eq!(plan.damage_after_adjustment, 7);
    }

    #[test]
    fn connected_melee_protective_item_adjustment_floors_partial_damage_to_one() {
        let mut context = protection_context();
        context.strong_deflection_roll_1_to_100 = context.defender_combat_power_score as u16;
        context.partial_deflection_damage_roll = 0;

        let plan = plan_connected_melee_protective_item_damage_adjustment(context);

        assert_eq!(
            plan.decision,
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::ReducedByPartialDeflection
        );
        assert_eq!(plan.partial_deflection_damage_roll, Some(0));
        assert_eq!(
            plan.damage_after_adjustment,
            CONNECTED_MELEE_PROTECTIVE_ITEM_DAMAGE_FLOOR
        );
    }

    #[test]
    fn connected_melee_protective_item_adjustment_exact_zero_durability_breaks_item() {
        let mut context = protection_context();
        context.protective_item_durability_before = 5;

        let plan = plan_connected_melee_protective_item_damage_adjustment(context);

        assert_eq!(plan.protective_item_durability_after_reduction, Some(0));
        assert!(plan.protective_item_breaks);
        assert!(plan.emits_current_defender_break_message);
        assert!(plan.creates_blocking_effect_child);
        assert_eq!(
            plan.attached_blocking_effect_code,
            Some(CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE)
        );
        assert_eq!(plan.protective_item_durability_after_break_reset, Some(1));
    }

    #[test]
    fn connected_melee_protective_item_adjustment_wrapped_durability_does_not_break() {
        let mut context = protection_context();
        context.protective_item_durability_before = 2;

        let plan = plan_connected_melee_protective_item_damage_adjustment(context);

        assert_eq!(
            plan.protective_item_durability_after_reduction,
            Some(u8::MAX - 2)
        );
        assert!(!plan.protective_item_breaks);
        assert!(!plan.creates_blocking_effect_child);
        assert_eq!(plan.protective_item_durability_after_break_reset, None);
    }

    #[test]
    fn connected_melee_secondary_weapon_followup_allows_distinct_secondary_weapon() {
        let gate = plan_connected_melee_secondary_weapon_followup_gate(
            secondary_weapon_followup_context(),
        );

        assert_eq!(
            gate,
            ConnectedMeleeSecondaryWeaponFollowupGate {
                decision: ConnectedMeleeSecondaryWeaponFollowupDecision::Allowed,
                primary_weapon_restrictions_applied: true,
            }
        );
        assert!(gate.decision.allowed());
    }

    #[test]
    fn secondary_weapon_followup_skips_restrictions_when_primary_did_not_contribute() {
        let mut context = secondary_weapon_followup_context();
        context.primary_weapon_descriptor_damage_contributed = false;
        context.attacker_secondary_weapon_blocked = true;
        context.attacker_physical_capacity_score = 1;
        context.attacker_kind = 0xff;

        let gate = plan_connected_melee_secondary_weapon_followup_gate(context);

        assert_eq!(
            gate,
            ConnectedMeleeSecondaryWeaponFollowupGate {
                decision: ConnectedMeleeSecondaryWeaponFollowupDecision::Allowed,
                primary_weapon_restrictions_applied: false,
            }
        );
    }

    #[test]
    fn secondary_weapon_followup_requires_weapon_after_skipped_restrictions() {
        let mut context = secondary_weapon_followup_context();
        context.primary_weapon_descriptor_damage_contributed = false;
        context.secondary_weapon_present = false;

        let gate = plan_connected_melee_secondary_weapon_followup_gate(context);

        assert_eq!(
            gate.decision,
            ConnectedMeleeSecondaryWeaponFollowupDecision::NoSecondaryWeapon
        );
        assert!(!gate.primary_weapon_restrictions_applied);
    }

    #[test]
    fn connected_melee_secondary_weapon_followup_rejects_blocked_attacker_before_weapon_presence() {
        let mut context = secondary_weapon_followup_context();
        context.attacker_secondary_weapon_blocked = true;
        context.secondary_weapon_present = false;

        let gate = plan_connected_melee_secondary_weapon_followup_gate(context);

        assert_eq!(
            gate.decision,
            ConnectedMeleeSecondaryWeaponFollowupDecision::SecondaryWeaponBlockedForAttacker
        );
        assert!(gate.primary_weapon_restrictions_applied);
    }

    #[test]
    fn connected_melee_secondary_weapon_followup_requires_capacity_above_original_threshold() {
        let mut context = secondary_weapon_followup_context();
        context.attacker_physical_capacity_score =
            CONNECTED_MELEE_SECONDARY_WEAPON_FOLLOWUP_CAPACITY_MIN_EXCLUSIVE;

        let gate = plan_connected_melee_secondary_weapon_followup_gate(context);

        assert_eq!(
            gate.decision,
            ConnectedMeleeSecondaryWeaponFollowupDecision::AttackerCapacityTooLow
        );

        context.attacker_physical_capacity_score =
            CONNECTED_MELEE_SECONDARY_WEAPON_FOLLOWUP_CAPACITY_MIN_EXCLUSIVE + 1;
        let gate = plan_connected_melee_secondary_weapon_followup_gate(context);

        assert_eq!(
            gate.decision,
            ConnectedMeleeSecondaryWeaponFollowupDecision::Allowed
        );
    }

    #[test]
    fn connected_melee_secondary_weapon_followup_uses_recovered_attacker_kinds() {
        for attacker_kind in CONNECTED_MELEE_SECONDARY_WEAPON_ALLOWED_ATTACKER_KINDS {
            assert!(connected_melee_attacker_kind_allows_secondary_weapon_followup(attacker_kind));
        }

        let mut context = secondary_weapon_followup_context();
        context.attacker_kind = 0xff;

        let gate = plan_connected_melee_secondary_weapon_followup_gate(context);

        assert_eq!(
            gate.decision,
            ConnectedMeleeSecondaryWeaponFollowupDecision::AttackerKindCannotUseSecondWeapon
        );
    }

    #[test]
    fn connected_melee_secondary_weapon_followup_rejects_duplicate_secondary_weapon() {
        let mut context = secondary_weapon_followup_context();
        context.secondary_weapon_matches_primary = true;

        let gate = plan_connected_melee_secondary_weapon_followup_gate(context);

        assert_eq!(
            gate.decision,
            ConnectedMeleeSecondaryWeaponFollowupDecision::SecondaryWeaponMatchesPrimary
        );
        assert!(!gate.decision.allowed());
    }

    #[test]
    fn connected_melee_wound_ratio_matches_original_positive_hp_division() {
        assert_eq!(connected_melee_wound_ratio(40, 40), 1);
        assert_eq!(connected_melee_wound_ratio(40, 20), 2);
        assert_eq!(connected_melee_wound_ratio(40, 13), 3);
        assert_eq!(connected_melee_wound_ratio(40, 10), 4);
        assert_eq!(connected_melee_wound_ratio(40, 8), 5);
        assert_eq!(connected_melee_wound_ratio(40, 0), 0);
        assert_eq!(connected_melee_wound_ratio(40, -1), 0);
    }

    #[test]
    fn connected_melee_wound_severity_skips_original_slightly_hurt_slot() {
        assert_eq!(
            connected_melee_wound_severity(0),
            Some(ConnectedMeleeWoundSeverity::MortallyInjured)
        );
        assert_eq!(connected_melee_wound_severity(1), None);
        assert_eq!(
            connected_melee_wound_severity(2),
            Some(ConnectedMeleeWoundSeverity::BadlyDamaged)
        );
        assert_eq!(
            connected_melee_wound_severity(3),
            Some(ConnectedMeleeWoundSeverity::Wounded)
        );
        assert_eq!(
            connected_melee_wound_severity(4),
            Some(ConnectedMeleeWoundSeverity::SeriouslyWounded)
        );
        assert_eq!(
            connected_melee_wound_severity(5),
            Some(ConnectedMeleeWoundSeverity::SeverelyInjured)
        );
        assert_eq!(
            connected_melee_wound_severity(12),
            Some(ConnectedMeleeWoundSeverity::SeverelyInjured)
        );
        assert_eq!(connected_melee_wound_severity(-1), None);
    }

    #[test]
    fn connected_melee_wound_report_includes_current_attacker_damage_line() {
        let plan = plan_connected_melee_wound_report(ConnectedMeleeWoundReportContext {
            attacker_is_current_actor: true,
            defender_is_current_actor: false,
            defender_visible_to_current_actor: true,
            applied_damage: 7,
            defender_hit_points_after: 20,
            defender_max_hit_points: 40,
        });

        assert_eq!(plan.current_attacker_damage_report, Some(7));
        assert!(plan.flushes_current_attacker_damage_report);
        assert_eq!(plan.wound_ratio, 2);
        assert_eq!(
            plan.defender_wound_report,
            Some(ConnectedMeleeWoundReport {
                subject: ConnectedMeleeWoundSubject::VisibleMonster,
                severity: ConnectedMeleeWoundSeverity::BadlyDamaged,
                flushes_to_display: true,
            })
        );
    }

    #[test]
    fn connected_melee_wound_report_suppresses_ratio_one_injury_text() {
        let plan = plan_connected_melee_wound_report(ConnectedMeleeWoundReportContext {
            attacker_is_current_actor: false,
            defender_is_current_actor: false,
            defender_visible_to_current_actor: true,
            applied_damage: 1,
            defender_hit_points_after: 30,
            defender_max_hit_points: 40,
        });

        assert_eq!(plan.current_attacker_damage_report, None);
        assert!(!plan.flushes_current_attacker_damage_report);
        assert_eq!(plan.wound_ratio, 1);
        assert_eq!(plan.defender_wound_report, None);
    }

    #[test]
    fn connected_melee_wound_report_handles_current_and_hidden_defenders() {
        let current_defender =
            plan_connected_melee_wound_report(ConnectedMeleeWoundReportContext {
                attacker_is_current_actor: false,
                defender_is_current_actor: true,
                defender_visible_to_current_actor: false,
                applied_damage: 12,
                defender_hit_points_after: 0,
                defender_max_hit_points: 40,
            });
        assert_eq!(
            current_defender.defender_wound_report,
            Some(ConnectedMeleeWoundReport {
                subject: ConnectedMeleeWoundSubject::CurrentActor,
                severity: ConnectedMeleeWoundSeverity::MortallyInjured,
                flushes_to_display: true,
            })
        );

        let hidden_defender = plan_connected_melee_wound_report(ConnectedMeleeWoundReportContext {
            attacker_is_current_actor: false,
            defender_is_current_actor: false,
            defender_visible_to_current_actor: false,
            applied_damage: 12,
            defender_hit_points_after: 10,
            defender_max_hit_points: 40,
        });
        assert_eq!(
            hidden_defender.defender_wound_report,
            Some(ConnectedMeleeWoundReport {
                subject: ConnectedMeleeWoundSubject::HiddenMonster,
                severity: ConnectedMeleeWoundSeverity::SeriouslyWounded,
                flushes_to_display: false,
            })
        );
    }

    #[test]
    fn connected_melee_aftermath_refreshes_current_defender_and_can_skip_wake_control() {
        let mut context = aftermath_context();
        context.defender_is_current_actor = true;
        context.defender_has_active_target = false;
        context.defender_state_flags = CONNECTED_MELEE_SKIP_WAKE_AND_CONTROL_FLAG;
        context.defender_has_consumed_on_hit_status_effect = true;
        let mut roll_calls = 0;

        let plan = plan_connected_melee_aftermath(context, || {
            roll_calls += 1;
            1
        });

        assert_eq!(roll_calls, 0);
        assert!(plan.refreshes_current_defender_display);
        assert_eq!(plan.pain_scream_roll_1_to_20, None);
        assert_eq!(
            plan.checked_consumed_on_hit_status_effect_code,
            Some(CONNECTED_MELEE_CONSUMED_ON_HIT_STATUS_EFFECT_CODE)
        );
        assert!(plan.removes_consumed_on_hit_status_effect);
        assert!(plan.exits_after_skip_wake_control_flag);
        assert!(!plan.emits_wake_message);
        assert!(!plan.resets_defender_control);
        assert_eq!(plan.dos_return, 1);
    }

    #[test]
    fn connected_melee_aftermath_low_pain_roll_screams_and_wakes_visible_untargeted_defender() {
        let mut context = aftermath_context();
        context.defender_state_flags = CONNECTED_MELEE_WAKE_MESSAGE_FLAG;
        context.defender_reaction_flags = CONNECTED_MELEE_NO_TARGET_REACTION_CLEAR_FLAG | 0x10;
        let mut roll_calls = 0;

        let plan = plan_connected_melee_aftermath(context, || {
            roll_calls += 1;
            CONNECTED_MELEE_PAIN_SCREAM_ROLL_MAX_EXCLUSIVE - 1
        });

        assert_eq!(roll_calls, 1);
        assert_eq!(
            plan.pain_scream_roll_1_to_20,
            Some(CONNECTED_MELEE_PAIN_SCREAM_ROLL_MAX_EXCLUSIVE - 1)
        );
        assert!(plan.emits_pain_scream);
        assert!(plan.refreshes_pain_scream_display);
        assert!(plan.clears_no_target_reaction_flag);
        assert_eq!(plan.defender_reaction_flags_after, 0x10);
        assert!(plan.emits_wake_message);
        assert!(!plan.emits_spellcast_interrupted);
        assert!(plan.resets_defender_control);
        assert_eq!(
            plan.defender_control_mode,
            Some(MELEE_DEFENDER_CONTROL_RESET_MODE)
        );
    }

    #[test]
    fn connected_melee_aftermath_targeted_spellcast_interrupts_without_pain_roll() {
        let mut context = aftermath_context();
        context.defender_has_active_target = true;
        context.defender_state_flags = CONNECTED_MELEE_SPELLCAST_INTERRUPT_MESSAGE_FLAG;
        let mut roll_calls = 0;

        let plan = plan_connected_melee_aftermath(context, || {
            roll_calls += 1;
            1
        });

        assert_eq!(roll_calls, 0);
        assert_eq!(plan.pain_scream_roll_1_to_20, None);
        assert!(!plan.clears_no_target_reaction_flag);
        assert!(plan.emits_spellcast_interrupted);
        assert!(!plan.emits_wake_message);
        assert!(plan.resets_defender_control);
    }

    #[test]
    fn connected_melee_aftermath_disabled_actor_exits_after_death_check() {
        let mut context = aftermath_context();
        context.defender_hit_points_after = -1;
        context.defender_state_flags =
            CONNECTED_MELEE_DISABLED_ACTOR_FLAG | CONNECTED_MELEE_WAKE_MESSAGE_FLAG;
        context.defender_has_consumed_on_hit_status_effect = true;

        let plan = plan_connected_melee_aftermath(context, || {
            CONNECTED_MELEE_PAIN_SCREAM_ROLL_MAX_EXCLUSIVE
        });

        assert!(plan.calls_death_cleanup);
        assert!(plan.exits_after_disabled_actor_flag);
        assert_eq!(plan.checked_consumed_on_hit_status_effect_code, None);
        assert!(!plan.removes_consumed_on_hit_status_effect);
        assert!(!plan.clears_no_target_reaction_flag);
        assert!(!plan.emits_wake_message);
        assert!(!plan.resets_defender_control);
    }

    #[test]
    fn connected_melee_aftermath_high_pain_roll_still_removes_status_and_resets_control() {
        let mut context = aftermath_context();
        context.defender_has_consumed_on_hit_status_effect = true;
        context.defender_visible_to_current_actor = false;

        let plan = plan_connected_melee_aftermath(context, || {
            CONNECTED_MELEE_PAIN_SCREAM_ROLL_MAX_EXCLUSIVE
        });

        assert_eq!(
            plan.pain_scream_roll_1_to_20,
            Some(CONNECTED_MELEE_PAIN_SCREAM_ROLL_MAX_EXCLUSIVE)
        );
        assert!(!plan.emits_pain_scream);
        assert_eq!(
            plan.checked_consumed_on_hit_status_effect_code,
            Some(CONNECTED_MELEE_CONSUMED_ON_HIT_STATUS_EFFECT_CODE)
        );
        assert!(plan.removes_consumed_on_hit_status_effect);
        assert!(plan.clears_no_target_reaction_flag);
        assert!(!plan.emits_wake_message);
        assert!(plan.resets_defender_control);
    }

    #[test]
    fn attack_turn_delay_base_divisor_matches_combat_power_tiers() {
        assert_eq!(attack_turn_delay_base_divisor(10), 1);
        assert_eq!(attack_turn_delay_base_divisor(11), 2);
        assert_eq!(attack_turn_delay_base_divisor(17), 2);
        assert_eq!(attack_turn_delay_base_divisor(18), 3);
        assert_eq!(attack_turn_delay_base_divisor(24), 3);
        assert_eq!(attack_turn_delay_base_divisor(25), 4);
        assert_eq!(attack_turn_delay_base_divisor(31), 4);
        assert_eq!(attack_turn_delay_base_divisor(32), 5);
    }

    #[test]
    fn attack_turn_delay_selects_secondary_hand_only_when_distinct() {
        let primary = AttackTurnDelayItem {
            record_index: 3,
            delay_weight: 4,
        };

        assert_eq!(
            selected_attack_turn_delay_item(AttackTurnDelayLoadout {
                primary_hand: Some(primary),
                secondary_hand: Some(AttackTurnDelayItem {
                    record_index: 3,
                    delay_weight: 8,
                }),
            }),
            Some(AttackTurnDelaySelectedItem {
                slot: EquippedAttackItemSlot::PrimaryHand,
                record_index: 3,
                raw_delay_weight: 4,
                normalized_delay_weight: 4,
            })
        );

        assert_eq!(
            selected_attack_turn_delay_item(AttackTurnDelayLoadout {
                primary_hand: Some(primary),
                secondary_hand: Some(AttackTurnDelayItem {
                    record_index: 4,
                    delay_weight: 0,
                }),
            }),
            Some(AttackTurnDelaySelectedItem {
                slot: EquippedAttackItemSlot::SecondaryHand,
                record_index: 4,
                raw_delay_weight: 0,
                normalized_delay_weight: ATTACK_TURN_DELAY_DEFAULT_ITEM_WEIGHT,
            })
        );

        assert_eq!(
            selected_attack_turn_delay_item(AttackTurnDelayLoadout {
                primary_hand: None,
                secondary_hand: Some(AttackTurnDelayItem {
                    record_index: 5,
                    delay_weight: 6,
                }),
            }),
            Some(AttackTurnDelaySelectedItem {
                slot: EquippedAttackItemSlot::SecondaryHand,
                record_index: 5,
                raw_delay_weight: 6,
                normalized_delay_weight: 6,
            })
        );
    }

    #[test]
    fn attack_turn_delay_divisor_adjusts_for_item_weight_to_capacity_ratio() {
        assert_eq!(
            resolve_attack_turn_delay_divisor(18, 10, AttackTurnDelayLoadout::default()),
            AttackTurnDelayDivisorOutcome {
                combat_power_score: 18,
                base_divisor: 3,
                selected_item: None,
                item_delay_weight_for_ratio: 0,
                physical_capacity_score: 10,
                item_to_capacity_ratio: 0,
                adjusted_divisor: 4,
                final_divisor: 4,
            }
        );

        let ratio_one = resolve_attack_turn_delay_divisor(
            18,
            10,
            AttackTurnDelayLoadout {
                primary_hand: Some(AttackTurnDelayItem {
                    record_index: 3,
                    delay_weight: 10,
                }),
                secondary_hand: None,
            },
        );
        assert_eq!(ratio_one.item_to_capacity_ratio, 1);
        assert_eq!(ratio_one.final_divisor, 3);

        let ratio_two = resolve_attack_turn_delay_divisor(
            18,
            5,
            AttackTurnDelayLoadout {
                primary_hand: Some(AttackTurnDelayItem {
                    record_index: 3,
                    delay_weight: 10,
                }),
                secondary_hand: None,
            },
        );
        assert_eq!(ratio_two.item_to_capacity_ratio, 2);
        assert_eq!(ratio_two.final_divisor, 2);

        let heavy_item = resolve_attack_turn_delay_divisor(
            32,
            3,
            AttackTurnDelayLoadout {
                primary_hand: Some(AttackTurnDelayItem {
                    record_index: 3,
                    delay_weight: 10,
                }),
                secondary_hand: None,
            },
        );
        assert_eq!(heavy_item.item_to_capacity_ratio, 3);
        assert_eq!(heavy_item.final_divisor, ATTACK_TURN_DELAY_MIN_DIVISOR);
    }

    #[test]
    fn attack_turn_delay_divisor_preserves_original_final_floor() {
        let outcome = resolve_attack_turn_delay_divisor(
            0,
            5,
            AttackTurnDelayLoadout {
                primary_hand: Some(AttackTurnDelayItem {
                    record_index: 3,
                    delay_weight: 10,
                }),
                secondary_hand: None,
            },
        );

        assert_eq!(outcome.base_divisor, 1);
        assert_eq!(outcome.item_to_capacity_ratio, 2);
        assert_eq!(outcome.adjusted_divisor, 0);
        assert_eq!(outcome.final_divisor, ATTACK_TURN_DELAY_MIN_DIVISOR);
    }

    #[test]
    fn melee_attempt_updates_defender_target_and_optionally_resets_control_delay() {
        let mut context = melee_context();
        context.defender_flags_2d = MELEE_DEFENDER_CONTROL_RESET_FLAG_2D;
        context.defender_turn_delay = 20;
        let mut delay_calls = 0;

        let outcome = resolve_melee_hit_attempt(
            context,
            || 99,
            || {
                delay_calls += 1;
                9
            },
        );

        assert_eq!(
            outcome.defender_target_update,
            MeleeDefenderTargetUpdate {
                active_target_record_index: 12,
            }
        );
        assert_eq!(
            outcome.defender_control_reset,
            Some(MeleeDefenderControlReset {
                mode: MELEE_DEFENDER_CONTROL_RESET_MODE,
                base_movement_turn_delay_cost: 9,
                applied_turn_delay: 5,
                accumulated_turn_delay: 25,
            })
        );
        assert_eq!(delay_calls, 1);

        let mut no_reset_calls = 0;
        let outcome = resolve_melee_hit_attempt(
            melee_context(),
            || 99,
            || {
                no_reset_calls += 1;
                9
            },
        );
        assert_eq!(outcome.defender_control_reset, None);
        assert_eq!(no_reset_calls, 0);
    }
}

/// The bare-handed damage path (`337f:0ea3` -> `0x4b4e`), closed against
/// eleven oracle points: the same subtract-form arithmetic as the equipped
/// path with di = min(90, min(90, protection*3 for a non-current defender)
/// + absorption); every score floors at 3 through the scorer.
pub fn resolve_unarmed_melee_hit_damage(
    incoming_damage_score: i16,
    defender_protection_score: i16,
    defender_absorption_score: i16,
    defender_is_current_actor: bool,
) -> i16 {
    let prot = defender_protection_score.max(3);
    let absorb = defender_absorption_score.max(3);
    let tripled = if defender_is_current_actor {
        prot
    } else {
        prot.wrapping_mul(3)
    };
    let di = cap_melee_damage_protection(cap_melee_damage_protection(tripled) + absorb);
    let reduction = (incoming_damage_score as i32 * di as i32 / 100) as i16;
    (incoming_damage_score - reduction).max(0)
}

#[cfg(test)]
mod oracle_damage_points {
    use super::*;

    /// The eleven oracle points from the `337f:0ea3` bare-handed branch
    /// (`0x4b4e`), all fitting the closed unarmed formula exactly.
    /// The probes ran with a non-current defender and absent absorption
    /// (score floor 3) except where the matrix varies them.
    #[test]
    fn unarmed_damage_matches_the_oracle_points() {
        // (damage score, protection mag, absorption mag, expected)
        let cases: [(i16, i16, i16, i16); 10] = [
            (10, 0, 0, 9),
            (20, 0, 0, 18),
            (10, 10, 0, 7),
            (10, 25, 0, 3),
            (10, 40, 0, 1),
            (30, 50, 0, 3),
            (20, 10, 0, 14),
            (20, 0, 10, 17),
            (20, 0, 30, 13),
            (20, 30, 30, 2),
        ];
        for (dmg_score, protection, absorption, expected) in cases {
            let damage = resolve_unarmed_melee_hit_damage(dmg_score, protection, absorption, false);
            assert_eq!(
                damage, expected,
                "dmg {dmg_score} prot {protection} absorb {absorption}"
            );
        }
    }
}
