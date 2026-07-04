pub const ACTOR_ADVANCEMENT_THRESHOLD_LINEAR_STEP: u32 = 0x0004_0000;
pub const ACTOR_ADVANCEMENT_POWER_CAP: u8 = 0x1e;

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

/// Recovered from `0f48:1724`.
///
/// The original actor advancement helper starts from the actor-kind threshold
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

#[cfg(test)]
mod tests {
    use super::*;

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
}
