use crate::game::sound::{OriginalSoundEffect, ACTOR_ADVANCEMENT_SOUND_SELECTOR};

pub const ACTOR_ADVANCEMENT_THRESHOLD_LINEAR_STEP: u32 = 0x0004_0000;
pub const ACTOR_ADVANCEMENT_POWER_CAP: u8 = 0x1e;
pub const ACTOR_ADVANCEMENT_RANDOM_GAIN_DIVISOR: u16 = 3;
pub const ACTOR_ADVANCEMENT_MANA_GAIN_BONUS: u8 = 2;
pub const ACTOR_ADVANCEMENT_HIT_POINT_GAIN_BONUS: u16 = 3;
pub const ACTOR_ADVANCEMENT_ABILITY_GAIN_ROLL_LIMIT: u16 = 0x14;
pub const ACTOR_ADVANCEMENT_COMMON_ABILITY_GAIN_ROLL_MAX_EXCLUSIVE: u16 = 6;
pub const ACTOR_ADVANCEMENT_STURDINESS_SECONDARY_ROLL_MAX_EXCLUSIVE: u16 = 3;
pub const ACTOR_ADVANCEMENT_DOS_RETURN: i16 = 0;
/// Actor byte `+26` indexes this threshold-seed table at `45d5:353a`.
pub const ACTOR_ADVANCEMENT_BASE_THRESHOLDS: [u32; 22] = [
    1, 20, 35, 45, 45, 45, 50, 35, 35, 35, 10, 20, 25, 45, 25, 45, 10, 10, 10, 10, 50, 50,
];

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorAdvancementGate {
    NeedsMoreExperience,
    AtPowerCap,
    Advances,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorAdvancementPowerGatePlan {
    pub experience_threshold: u32,
    pub gate: ActorAdvancementGate,
    pub power_after: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorAdvancementManaSource {
    Intelligence,
    Wisdom,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorAdvancementAbility {
    Strength,
    Intelligence,
    Wisdom,
    Dexterity,
    Constitution,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorAdvancementLevelUpMessage {
    HigherLevel,
    MoreMana,
    Stronger,
    Smarter,
    Wiser,
    Nimbler,
    MoreHitPoints,
    Sturdier,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorAdvancementBodyState {
    /// Original body byte `+00`; base score is body byte `+06`.
    pub current_strength: u8,
    pub base_strength: u8,
    /// Original body byte `+01`; base score is body byte `+07`.
    pub current_dexterity: u8,
    pub base_dexterity: u8,
    /// Original body byte `+02`; base score is body byte `+08`.
    pub current_constitution: u8,
    pub base_constitution: u8,
    /// Original body byte `+03`; base score is body byte `+09`.
    pub current_intelligence: u8,
    pub base_intelligence: u8,
    /// Original body byte `+04`; base score is body byte `+0a`.
    pub current_wisdom: u8,
    pub base_wisdom: u8,
    /// Original body byte `+12`.
    pub max_magic_energy: u8,
    /// Original body word `+0e`.
    pub max_hit_points: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorAdvancementAbilityRoll {
    pub ability: ActorAdvancementAbility,
    pub roll_1_to_20: u16,
    pub success_roll_max_exclusive: u16,
    pub increased: bool,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ActorAdvancementGrowthOutcome {
    pub sound_effect: OriginalSoundEffect,
    pub messages: Vec<ActorAdvancementLevelUpMessage>,
    pub mana_source: ActorAdvancementManaSource,
    pub mana_roll_1_to_source_score: u16,
    pub mana_gain: u8,
    pub hit_point_roll_1_to_constitution: u16,
    pub hit_point_gain: u16,
    pub ability_rolls: Vec<ActorAdvancementAbilityRoll>,
    pub refresh_current_actor_display: bool,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ActorAdvancementState {
    /// Original actor byte `+26`.
    pub actor_archetype: u8,
    /// Original actor byte `+28`.
    pub current_power: u8,
    /// Original actor body longword `+14/+16`.
    pub experience: u32,
    pub body: ActorAdvancementBodyState,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorAdvancementExitReason {
    NeedsMoreExperience,
    AtPowerCap,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ActorAdvancementStepOutcome {
    pub power_before: u8,
    pub gate: ActorAdvancementPowerGatePlan,
    pub growth: ActorAdvancementGrowthOutcome,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ActorAdvancementRunOutcome {
    pub steps: Vec<ActorAdvancementStepOutcome>,
    pub final_gate: ActorAdvancementPowerGatePlan,
    pub exit_reason: ActorAdvancementExitReason,
    pub dos_return: i16,
}

pub const fn actor_advancement_base_threshold(actor_archetype: u8) -> Option<u32> {
    let index = actor_archetype as usize;
    if index < ACTOR_ADVANCEMENT_BASE_THRESHOLDS.len() {
        Some(ACTOR_ADVANCEMENT_BASE_THRESHOLDS[index])
    } else {
        None
    }
}

/// Recovered from `0f48:1724`.
///
/// The original actor advancement helper starts from the actor-archetype threshold
/// table, doubles it while it is below the linear step, then adds that linear
/// step for later power ranks. Actor powers are initialized in the valid game
/// range `1..=30`; power zero is treated as rank one here instead of mirroring
/// the impossible 16-bit underflow path.
pub fn actor_advancement_experience_threshold(base_threshold: u32, current_power: u8) -> u32 {
    let mut threshold = base_threshold;

    for _ in 0..current_power.saturating_sub(1) {
        threshold = if threshold < ACTOR_ADVANCEMENT_THRESHOLD_LINEAR_STEP {
            threshold.wrapping_mul(2)
        } else {
            threshold.wrapping_add(ACTOR_ADVANCEMENT_THRESHOLD_LINEAR_STEP)
        };
    }

    threshold
}

/// Recovered from the first advancement gate at `0f48:1724`.
///
/// The DOS routine checks experience before the power cap. An actor at the cap
/// but below the next threshold therefore reports the experience gate rather
/// than the cap gate.
pub fn plan_actor_advancement_power_gate(
    base_threshold: u32,
    current_power: u8,
    experience: u32,
) -> ActorAdvancementPowerGatePlan {
    let experience_threshold =
        actor_advancement_experience_threshold(base_threshold, current_power);

    let (gate, power_after) = if experience < experience_threshold {
        (ActorAdvancementGate::NeedsMoreExperience, current_power)
    } else if current_power >= ACTOR_ADVANCEMENT_POWER_CAP {
        (ActorAdvancementGate::AtPowerCap, current_power)
    } else {
        (
            ActorAdvancementGate::Advances,
            current_power.wrapping_add(1),
        )
    };

    ActorAdvancementPowerGatePlan {
        experience_threshold,
        gate,
        power_after,
    }
}

/// Recovered from the growth side effects at `0f48:1724`.
///
/// `actor_archetype` is actor byte `+26`, the same index used for the
/// advancement threshold table. The visible strings identify these stat gains
/// as strength, intelligence, wisdom, dexterity, and sturdiness/constitution.
pub fn apply_actor_advancement_growth<F>(
    actor_archetype: u8,
    body: &mut ActorAdvancementBodyState,
    one_to_limit: &mut F,
) -> ActorAdvancementGrowthOutcome
where
    F: FnMut(u16) -> u16,
{
    let mut messages = vec![
        ActorAdvancementLevelUpMessage::HigherLevel,
        ActorAdvancementLevelUpMessage::MoreMana,
    ];

    let mana_source = actor_advancement_mana_source(actor_archetype);
    let mana_score = match mana_source {
        ActorAdvancementManaSource::Intelligence => body.current_intelligence,
        ActorAdvancementManaSource::Wisdom => body.current_wisdom,
    };
    let mana_roll_1_to_source_score = one_to_limit(u16::from(mana_score));
    let mana_gain = actor_advancement_mana_gain(mana_roll_1_to_source_score);
    body.max_magic_energy = body.max_magic_energy.wrapping_add(mana_gain);

    let mut ability_rolls = Vec::new();
    roll_and_maybe_increase_ability(
        actor_advancement_strength_growth_archetype(actor_archetype),
        ActorAdvancementAbility::Strength,
        ACTOR_ADVANCEMENT_COMMON_ABILITY_GAIN_ROLL_MAX_EXCLUSIVE,
        body,
        one_to_limit,
        &mut ability_rolls,
        &mut messages,
    );
    roll_and_maybe_increase_ability(
        actor_advancement_intelligence_growth_archetype(actor_archetype),
        ActorAdvancementAbility::Intelligence,
        ACTOR_ADVANCEMENT_COMMON_ABILITY_GAIN_ROLL_MAX_EXCLUSIVE,
        body,
        one_to_limit,
        &mut ability_rolls,
        &mut messages,
    );
    roll_and_maybe_increase_ability(
        actor_advancement_wisdom_growth_archetype(actor_archetype),
        ActorAdvancementAbility::Wisdom,
        ACTOR_ADVANCEMENT_COMMON_ABILITY_GAIN_ROLL_MAX_EXCLUSIVE,
        body,
        one_to_limit,
        &mut ability_rolls,
        &mut messages,
    );
    roll_and_maybe_increase_ability(
        actor_advancement_dexterity_growth_archetype(actor_archetype),
        ActorAdvancementAbility::Dexterity,
        ACTOR_ADVANCEMENT_COMMON_ABILITY_GAIN_ROLL_MAX_EXCLUSIVE,
        body,
        one_to_limit,
        &mut ability_rolls,
        &mut messages,
    );

    let hit_point_roll_1_to_constitution = one_to_limit(u16::from(body.current_constitution));
    let hit_point_gain = actor_advancement_hit_point_gain(hit_point_roll_1_to_constitution);
    body.max_hit_points = body.max_hit_points.wrapping_add(hit_point_gain);
    messages.push(ActorAdvancementLevelUpMessage::MoreHitPoints);

    let sturdiness_roll_max_exclusive =
        actor_advancement_constitution_roll_max_exclusive(actor_archetype);
    roll_and_maybe_increase_ability(
        true,
        ActorAdvancementAbility::Constitution,
        sturdiness_roll_max_exclusive,
        body,
        one_to_limit,
        &mut ability_rolls,
        &mut messages,
    );

    ActorAdvancementGrowthOutcome {
        sound_effect: OriginalSoundEffect::from_selector(ACTOR_ADVANCEMENT_SOUND_SELECTOR)
            .expect("selector 8 is the recovered actor advancement PC speaker effect"),
        messages,
        mana_source,
        mana_roll_1_to_source_score,
        mana_gain,
        hit_point_roll_1_to_constitution,
        hit_point_gain,
        ability_rolls,
        refresh_current_actor_display: true,
    }
}

/// Recovered from the outer loop at `0f48:1724`.
///
/// The DOS routine loops back after every successful level-up and rechecks the
/// same archetype threshold table with the newly incremented power byte.
pub fn apply_actor_advancement_until_blocked<F>(
    base_threshold: u32,
    state: &mut ActorAdvancementState,
    one_to_limit: &mut F,
) -> ActorAdvancementRunOutcome
where
    F: FnMut(u16) -> u16,
{
    let mut steps = Vec::new();

    loop {
        let gate = plan_actor_advancement_power_gate(
            base_threshold,
            state.current_power,
            state.experience,
        );

        match gate.gate {
            ActorAdvancementGate::NeedsMoreExperience => {
                return ActorAdvancementRunOutcome {
                    steps,
                    final_gate: gate,
                    exit_reason: ActorAdvancementExitReason::NeedsMoreExperience,
                    dos_return: ACTOR_ADVANCEMENT_DOS_RETURN,
                };
            }
            ActorAdvancementGate::AtPowerCap => {
                return ActorAdvancementRunOutcome {
                    steps,
                    final_gate: gate,
                    exit_reason: ActorAdvancementExitReason::AtPowerCap,
                    dos_return: ACTOR_ADVANCEMENT_DOS_RETURN,
                };
            }
            ActorAdvancementGate::Advances => {
                let power_before = state.current_power;
                state.current_power = gate.power_after;
                let growth = apply_actor_advancement_growth(
                    state.actor_archetype,
                    &mut state.body,
                    one_to_limit,
                );
                steps.push(ActorAdvancementStepOutcome {
                    power_before,
                    gate,
                    growth,
                });
            }
        }
    }
}

pub const fn actor_advancement_mana_source(actor_archetype: u8) -> ActorAdvancementManaSource {
    if actor_advancement_wisdom_growth_archetype(actor_archetype) {
        ActorAdvancementManaSource::Wisdom
    } else {
        ActorAdvancementManaSource::Intelligence
    }
}

pub const fn actor_advancement_mana_gain(roll_1_to_source_score: u16) -> u8 {
    ((roll_1_to_source_score / ACTOR_ADVANCEMENT_RANDOM_GAIN_DIVISOR) as u8)
        .wrapping_add(ACTOR_ADVANCEMENT_MANA_GAIN_BONUS)
}

pub const fn actor_advancement_hit_point_gain(roll_1_to_constitution: u16) -> u16 {
    (roll_1_to_constitution / ACTOR_ADVANCEMENT_RANDOM_GAIN_DIVISOR)
        .wrapping_add(ACTOR_ADVANCEMENT_HIT_POINT_GAIN_BONUS)
}

pub const fn actor_advancement_constitution_roll_max_exclusive(actor_archetype: u8) -> u16 {
    if actor_advancement_strength_growth_archetype(actor_archetype) {
        ACTOR_ADVANCEMENT_COMMON_ABILITY_GAIN_ROLL_MAX_EXCLUSIVE
    } else {
        ACTOR_ADVANCEMENT_STURDINESS_SECONDARY_ROLL_MAX_EXCLUSIVE
    }
}

pub const fn actor_advancement_strength_growth_archetype(actor_archetype: u8) -> bool {
    matches!(
        actor_archetype,
        0x01 | 0x15 | 0x04 | 0x05 | 0x03 | 0x0d | 0x0f | 0x06
    )
}

pub const fn actor_advancement_intelligence_growth_archetype(actor_archetype: u8) -> bool {
    matches!(
        actor_archetype,
        0x02 | 0x07 | 0x08 | 0x09 | 0x03 | 0x15 | 0x14
    )
}

pub const fn actor_advancement_wisdom_growth_archetype(actor_archetype: u8) -> bool {
    matches!(actor_archetype, 0x0c | 0x0e | 0x0f | 0x06 | 0x14)
}

pub const fn actor_advancement_dexterity_growth_archetype(actor_archetype: u8) -> bool {
    matches!(actor_archetype, 0x06 | 0x0b | 0x05 | 0x0d)
}

fn roll_and_maybe_increase_ability<F>(
    should_roll: bool,
    ability: ActorAdvancementAbility,
    success_roll_max_exclusive: u16,
    body: &mut ActorAdvancementBodyState,
    one_to_limit: &mut F,
    ability_rolls: &mut Vec<ActorAdvancementAbilityRoll>,
    messages: &mut Vec<ActorAdvancementLevelUpMessage>,
) where
    F: FnMut(u16) -> u16,
{
    if !should_roll {
        return;
    }

    let roll_1_to_20 = one_to_limit(ACTOR_ADVANCEMENT_ABILITY_GAIN_ROLL_LIMIT);
    let increased = roll_1_to_20 < success_roll_max_exclusive;

    if increased {
        increase_actor_advancement_ability(body, ability);
        messages.push(actor_advancement_ability_message(ability));
    }

    ability_rolls.push(ActorAdvancementAbilityRoll {
        ability,
        roll_1_to_20,
        success_roll_max_exclusive,
        increased,
    });
}

fn increase_actor_advancement_ability(
    body: &mut ActorAdvancementBodyState,
    ability: ActorAdvancementAbility,
) {
    match ability {
        ActorAdvancementAbility::Strength => {
            body.current_strength = body.current_strength.wrapping_add(1);
            body.base_strength = body.base_strength.wrapping_add(1);
        }
        ActorAdvancementAbility::Intelligence => {
            body.current_intelligence = body.current_intelligence.wrapping_add(1);
            body.base_intelligence = body.base_intelligence.wrapping_add(1);
        }
        ActorAdvancementAbility::Wisdom => {
            body.current_wisdom = body.current_wisdom.wrapping_add(1);
            body.base_wisdom = body.base_wisdom.wrapping_add(1);
        }
        ActorAdvancementAbility::Dexterity => {
            body.current_dexterity = body.current_dexterity.wrapping_add(1);
            body.base_dexterity = body.base_dexterity.wrapping_add(1);
        }
        ActorAdvancementAbility::Constitution => {
            body.current_constitution = body.current_constitution.wrapping_add(1);
            body.base_constitution = body.base_constitution.wrapping_add(1);
        }
    }
}

const fn actor_advancement_ability_message(
    ability: ActorAdvancementAbility,
) -> ActorAdvancementLevelUpMessage {
    match ability {
        ActorAdvancementAbility::Strength => ActorAdvancementLevelUpMessage::Stronger,
        ActorAdvancementAbility::Intelligence => ActorAdvancementLevelUpMessage::Smarter,
        ActorAdvancementAbility::Wisdom => ActorAdvancementLevelUpMessage::Wiser,
        ActorAdvancementAbility::Dexterity => ActorAdvancementLevelUpMessage::Nimbler,
        ActorAdvancementAbility::Constitution => ActorAdvancementLevelUpMessage::Sturdier,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn sample_body() -> ActorAdvancementBodyState {
        ActorAdvancementBodyState {
            current_strength: 10,
            base_strength: 20,
            current_dexterity: 11,
            base_dexterity: 21,
            current_constitution: 12,
            base_constitution: 22,
            current_intelligence: 13,
            base_intelligence: 23,
            current_wisdom: 14,
            base_wisdom: 24,
            max_magic_energy: 5,
            max_hit_points: 1000,
        }
    }

    #[test]
    fn actor_advancement_base_threshold_table_matches_recovered_archetypes() {
        assert_eq!(actor_advancement_base_threshold(0), Some(1));
        assert_eq!(actor_advancement_base_threshold(1), Some(20));
        assert_eq!(actor_advancement_base_threshold(12), Some(25));
        assert_eq!(actor_advancement_base_threshold(20), Some(50));
        assert_eq!(actor_advancement_base_threshold(21), Some(50));
        assert_eq!(actor_advancement_base_threshold(22), None);
    }

    #[test]
    fn actor_advancement_threshold_doubles_then_uses_linear_steps() {
        let base_threshold = 0x0002_0000;

        assert_eq!(
            actor_advancement_experience_threshold(base_threshold, 1),
            0x0002_0000
        );
        assert_eq!(
            actor_advancement_experience_threshold(base_threshold, 2),
            0x0004_0000
        );
        assert_eq!(
            actor_advancement_experience_threshold(base_threshold, 3),
            0x0008_0000
        );
        assert_eq!(
            actor_advancement_experience_threshold(base_threshold, 4),
            0x000c_0000
        );
    }

    #[test]
    fn actor_advancement_threshold_wraps_like_original_dword_math() {
        assert_eq!(
            actor_advancement_experience_threshold(0xf000_0000, 3),
            0xf008_0000
        );
    }

    #[test]
    fn actor_advancement_gate_waits_for_threshold_experience() {
        assert_eq!(
            plan_actor_advancement_power_gate(0x0002_0000, 3, 0x0007_ffff),
            ActorAdvancementPowerGatePlan {
                experience_threshold: 0x0008_0000,
                gate: ActorAdvancementGate::NeedsMoreExperience,
                power_after: 3,
            }
        );
    }

    #[test]
    fn actor_advancement_gate_advances_at_threshold_below_cap() {
        assert_eq!(
            plan_actor_advancement_power_gate(0x0002_0000, 3, 0x0008_0000),
            ActorAdvancementPowerGatePlan {
                experience_threshold: 0x0008_0000,
                gate: ActorAdvancementGate::Advances,
                power_after: 4,
            }
        );
    }

    #[test]
    fn actor_advancement_gate_keeps_capped_actor_from_advancing() {
        assert_eq!(
            plan_actor_advancement_power_gate(0x0002_0000, ACTOR_ADVANCEMENT_POWER_CAP, u32::MAX),
            ActorAdvancementPowerGatePlan {
                experience_threshold: 0x0074_0000,
                gate: ActorAdvancementGate::AtPowerCap,
                power_after: ACTOR_ADVANCEMENT_POWER_CAP,
            }
        );
    }

    #[test]
    fn actor_advancement_gate_preserves_original_experience_before_cap_order() {
        assert_eq!(
            plan_actor_advancement_power_gate(0x0002_0000, ACTOR_ADVANCEMENT_POWER_CAP, 0),
            ActorAdvancementPowerGatePlan {
                experience_threshold: 0x0074_0000,
                gate: ActorAdvancementGate::NeedsMoreExperience,
                power_after: ACTOR_ADVANCEMENT_POWER_CAP,
            }
        );
    }

    #[test]
    fn actor_advancement_growth_uses_wisdom_mana_and_original_roll_order() {
        let mut body = sample_body();
        let mut calls = Vec::new();
        let rolls = [9, 5, 4, 5, 10, 2];
        let mut index = 0;

        let outcome = apply_actor_advancement_growth(0x06, &mut body, &mut |limit| {
            calls.push(limit);
            let roll = rolls[index];
            index += 1;
            roll
        });

        assert_eq!(
            calls,
            vec![
                14,
                ACTOR_ADVANCEMENT_ABILITY_GAIN_ROLL_LIMIT,
                ACTOR_ADVANCEMENT_ABILITY_GAIN_ROLL_LIMIT,
                ACTOR_ADVANCEMENT_ABILITY_GAIN_ROLL_LIMIT,
                12,
                ACTOR_ADVANCEMENT_ABILITY_GAIN_ROLL_LIMIT,
            ]
        );
        assert_eq!(outcome.sound_effect, OriginalSoundEffect::ShortRisingSweep);
        assert_eq!(outcome.mana_source, ActorAdvancementManaSource::Wisdom);
        assert_eq!(outcome.mana_roll_1_to_source_score, 9);
        assert_eq!(outcome.mana_gain, 5);
        assert_eq!(outcome.hit_point_roll_1_to_constitution, 10);
        assert_eq!(outcome.hit_point_gain, 6);
        assert_eq!(
            outcome.messages,
            vec![
                ActorAdvancementLevelUpMessage::HigherLevel,
                ActorAdvancementLevelUpMessage::MoreMana,
                ActorAdvancementLevelUpMessage::Stronger,
                ActorAdvancementLevelUpMessage::Wiser,
                ActorAdvancementLevelUpMessage::Nimbler,
                ActorAdvancementLevelUpMessage::MoreHitPoints,
                ActorAdvancementLevelUpMessage::Sturdier,
            ]
        );
        assert_eq!(
            outcome.ability_rolls,
            vec![
                ActorAdvancementAbilityRoll {
                    ability: ActorAdvancementAbility::Strength,
                    roll_1_to_20: 5,
                    success_roll_max_exclusive:
                        ACTOR_ADVANCEMENT_COMMON_ABILITY_GAIN_ROLL_MAX_EXCLUSIVE,
                    increased: true,
                },
                ActorAdvancementAbilityRoll {
                    ability: ActorAdvancementAbility::Wisdom,
                    roll_1_to_20: 4,
                    success_roll_max_exclusive:
                        ACTOR_ADVANCEMENT_COMMON_ABILITY_GAIN_ROLL_MAX_EXCLUSIVE,
                    increased: true,
                },
                ActorAdvancementAbilityRoll {
                    ability: ActorAdvancementAbility::Dexterity,
                    roll_1_to_20: 5,
                    success_roll_max_exclusive:
                        ACTOR_ADVANCEMENT_COMMON_ABILITY_GAIN_ROLL_MAX_EXCLUSIVE,
                    increased: true,
                },
                ActorAdvancementAbilityRoll {
                    ability: ActorAdvancementAbility::Constitution,
                    roll_1_to_20: 2,
                    success_roll_max_exclusive:
                        ACTOR_ADVANCEMENT_COMMON_ABILITY_GAIN_ROLL_MAX_EXCLUSIVE,
                    increased: true,
                },
            ]
        );
        assert!(outcome.refresh_current_actor_display);
        assert_eq!(
            body,
            ActorAdvancementBodyState {
                current_strength: 11,
                base_strength: 21,
                current_dexterity: 12,
                base_dexterity: 22,
                current_constitution: 13,
                base_constitution: 23,
                current_intelligence: 13,
                base_intelligence: 23,
                current_wisdom: 15,
                base_wisdom: 25,
                max_magic_energy: 10,
                max_hit_points: 1006,
            }
        );
    }

    #[test]
    fn actor_advancement_growth_uses_intelligence_mana_and_smarter_gate() {
        let mut body = sample_body();
        let mut calls = Vec::new();
        let rolls = [12, 5, 10, 2];
        let mut index = 0;

        let outcome = apply_actor_advancement_growth(0x02, &mut body, &mut |limit| {
            calls.push(limit);
            let roll = rolls[index];
            index += 1;
            roll
        });

        assert_eq!(
            calls,
            vec![
                13,
                ACTOR_ADVANCEMENT_ABILITY_GAIN_ROLL_LIMIT,
                12,
                ACTOR_ADVANCEMENT_ABILITY_GAIN_ROLL_LIMIT,
            ]
        );
        assert_eq!(
            outcome.mana_source,
            ActorAdvancementManaSource::Intelligence
        );
        assert_eq!(body.current_intelligence, 14);
        assert_eq!(body.base_intelligence, 24);
        assert_eq!(
            outcome.messages,
            vec![
                ActorAdvancementLevelUpMessage::HigherLevel,
                ActorAdvancementLevelUpMessage::MoreMana,
                ActorAdvancementLevelUpMessage::Smarter,
                ActorAdvancementLevelUpMessage::MoreHitPoints,
                ActorAdvancementLevelUpMessage::Sturdier,
            ]
        );
        assert_eq!(
            outcome.ability_rolls,
            vec![
                ActorAdvancementAbilityRoll {
                    ability: ActorAdvancementAbility::Intelligence,
                    roll_1_to_20: 5,
                    success_roll_max_exclusive:
                        ACTOR_ADVANCEMENT_COMMON_ABILITY_GAIN_ROLL_MAX_EXCLUSIVE,
                    increased: true,
                },
                ActorAdvancementAbilityRoll {
                    ability: ActorAdvancementAbility::Constitution,
                    roll_1_to_20: 2,
                    success_roll_max_exclusive:
                        ACTOR_ADVANCEMENT_STURDINESS_SECONDARY_ROLL_MAX_EXCLUSIVE,
                    increased: true,
                },
            ]
        );
    }

    #[test]
    fn actor_advancement_growth_skips_unmatched_ability_gates() {
        let mut body = sample_body();
        let mut calls = Vec::new();
        let rolls = [3, 6, 3];
        let mut index = 0;

        let outcome = apply_actor_advancement_growth(0x00, &mut body, &mut |limit| {
            calls.push(limit);
            let roll = rolls[index];
            index += 1;
            roll
        });

        assert_eq!(
            calls,
            vec![13, 12, ACTOR_ADVANCEMENT_ABILITY_GAIN_ROLL_LIMIT,]
        );
        assert_eq!(
            outcome.messages,
            vec![
                ActorAdvancementLevelUpMessage::HigherLevel,
                ActorAdvancementLevelUpMessage::MoreMana,
                ActorAdvancementLevelUpMessage::MoreHitPoints,
            ]
        );
        assert_eq!(
            outcome.ability_rolls,
            vec![ActorAdvancementAbilityRoll {
                ability: ActorAdvancementAbility::Constitution,
                roll_1_to_20: 3,
                success_roll_max_exclusive:
                    ACTOR_ADVANCEMENT_STURDINESS_SECONDARY_ROLL_MAX_EXCLUSIVE,
                increased: false,
            }]
        );
        assert_eq!(body.current_strength, 10);
        assert_eq!(body.current_constitution, 12);
    }

    #[test]
    fn actor_advancement_growth_uses_wrapping_body_math() {
        let mut body = ActorAdvancementBodyState {
            current_strength: 0xff,
            base_strength: 0xff,
            current_dexterity: 0,
            base_dexterity: 0,
            current_constitution: 30,
            base_constitution: 0xff,
            current_intelligence: 30,
            base_intelligence: 0,
            current_wisdom: 0,
            base_wisdom: 0,
            max_magic_energy: 250,
            max_hit_points: 0xfffe,
        };
        let rolls = [30, 5, 30, 2];
        let mut index = 0;

        let outcome = apply_actor_advancement_growth(0x01, &mut body, &mut |_| {
            let roll = rolls[index];
            index += 1;
            roll
        });

        assert_eq!(outcome.mana_gain, 12);
        assert_eq!(outcome.hit_point_gain, 13);
        assert_eq!(body.max_magic_energy, 6);
        assert_eq!(body.max_hit_points, 11);
        assert_eq!(body.current_strength, 0);
        assert_eq!(body.base_strength, 0);
        assert_eq!(body.current_constitution, 31);
        assert_eq!(body.base_constitution, 0);
    }

    #[test]
    fn actor_advancement_run_stops_without_growth_when_experience_is_low() {
        let mut state = ActorAdvancementState {
            actor_archetype: 0,
            current_power: 2,
            experience: 0x1fff,
            body: sample_body(),
        };

        let outcome = apply_actor_advancement_until_blocked(0x1000, &mut state, &mut |_| {
            panic!("low experience should not roll growth")
        });

        assert_eq!(state.current_power, 2);
        assert_eq!(state.body, sample_body());
        assert_eq!(
            outcome,
            ActorAdvancementRunOutcome {
                steps: Vec::new(),
                final_gate: ActorAdvancementPowerGatePlan {
                    experience_threshold: 0x2000,
                    gate: ActorAdvancementGate::NeedsMoreExperience,
                    power_after: 2,
                },
                exit_reason: ActorAdvancementExitReason::NeedsMoreExperience,
                dos_return: ACTOR_ADVANCEMENT_DOS_RETURN,
            }
        );
    }

    #[test]
    fn actor_advancement_run_repeats_until_next_threshold_blocks() {
        let mut state = ActorAdvancementState {
            actor_archetype: 0,
            current_power: 1,
            experience: 0x2fff,
            body: sample_body(),
        };
        let rolls = [3, 6, 3, 3, 6, 3];
        let mut index = 0;

        let outcome = apply_actor_advancement_until_blocked(0x1000, &mut state, &mut |_| {
            let roll = rolls[index];
            index += 1;
            roll
        });

        assert_eq!(state.current_power, 3);
        assert_eq!(state.body.max_magic_energy, 11);
        assert_eq!(state.body.max_hit_points, 1010);
        assert_eq!(state.body.current_constitution, 12);
        assert_eq!(outcome.steps.len(), 2);
        assert_eq!(outcome.steps[0].power_before, 1);
        assert_eq!(outcome.steps[0].gate.power_after, 2);
        assert_eq!(outcome.steps[1].power_before, 2);
        assert_eq!(outcome.steps[1].gate.power_after, 3);
        assert_eq!(
            outcome.final_gate,
            ActorAdvancementPowerGatePlan {
                experience_threshold: 0x4000,
                gate: ActorAdvancementGate::NeedsMoreExperience,
                power_after: 3,
            }
        );
        assert_eq!(
            outcome.exit_reason,
            ActorAdvancementExitReason::NeedsMoreExperience
        );
        assert_eq!(outcome.dos_return, ACTOR_ADVANCEMENT_DOS_RETURN);
    }

    #[test]
    fn actor_advancement_run_stops_at_power_cap_after_final_growth() {
        let mut state = ActorAdvancementState {
            actor_archetype: 0,
            current_power: ACTOR_ADVANCEMENT_POWER_CAP - 1,
            experience: u32::MAX,
            body: sample_body(),
        };
        let rolls = [3, 6, 3];
        let mut index = 0;

        let outcome = apply_actor_advancement_until_blocked(0x0004_0000, &mut state, &mut |_| {
            let roll = rolls[index];
            index += 1;
            roll
        });

        assert_eq!(state.current_power, ACTOR_ADVANCEMENT_POWER_CAP);
        assert_eq!(outcome.steps.len(), 1);
        assert_eq!(outcome.final_gate.gate, ActorAdvancementGate::AtPowerCap);
        assert_eq!(outcome.final_gate.power_after, ACTOR_ADVANCEMENT_POWER_CAP);
        assert_eq!(outcome.exit_reason, ActorAdvancementExitReason::AtPowerCap);
    }
}
