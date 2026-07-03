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
pub const MELEE_DEFENDER_FLAG_30_PENALTY_BIT: u8 = 0x10;
pub const MELEE_DEFENDER_FLAG_30_HIT_PENALTY: i16 = 10;
pub const MELEE_DEFENDER_CONTROL_RESET_FLAG_2D: u8 = 0x02;
pub const MELEE_DEFENDER_CONTROL_RESET_MODE: u16 = 1;
pub const MELEE_DEFENDER_CONTROL_RESET_DELAY_DIVISOR: i16 = 2;
pub const MELEE_DEFENDER_CONTROL_RESET_DELAY_BONUS: i16 = 1;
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

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct MeleeHitAttemptOutcome {
    pub attack_sound_selector: u16,
    pub hit_chance: MeleeHitChanceBreakdown,
    pub roll_1_to_100: u16,
    pub hit: bool,
    pub defender_target_update: MeleeDefenderTargetUpdate,
    pub defender_control_reset: Option<MeleeDefenderControlReset>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct MeleeHitAttemptContext {
    pub attacker_record_index: usize,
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
    pub defender_avoidance_effect_magnitude: Option<i16>,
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
        defender_target_update,
        defender_control_reset,
        dos_return: if hit { 1 } else { 0 },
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
    let item_to_capacity_ratio = item_delay_weight_for_ratio / physical_capacity_score;
    let mut adjusted_divisor = base_divisor;

    if item_to_capacity_ratio == 0 {
        adjusted_divisor = adjusted_divisor.wrapping_add(1);
    }
    if item_to_capacity_ratio == 2 {
        adjusted_divisor = adjusted_divisor.wrapping_sub(1);
    }
    if item_to_capacity_ratio > 2 {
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
        item_to_capacity_ratio,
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
            defender_avoidance_effect_magnitude: None,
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
