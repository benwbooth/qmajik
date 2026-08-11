//! Rules added to turn the recovered shareware scenario into a complete game.
//!
//! The DOS executable remains a checksum-exact historical build. Its data
//! starts a level-20 demonstration on dungeon depth 75, disables stairs, and
//! leaves its victory anchor unobtainable. The native Rust game keeps the
//! translated mechanics but supplies a level-one campaign, working stairs,
//! recoverable quest pieces, an attainable ending, and selectable population
//! curves. New quests default to the recovered population and regeneration
//! formulas; easier curves remain explicit opt-in choices. Keeping those
//! deliberate changes here makes the fidelity boundary reviewable instead of
//! disguising them as recovered constants.

use crate::model::{Difficulty, GameInt, QuestItemRole};

/// Generation and aggression values controlled by campaign difficulty.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct PopulationRules {
    /// Numerator of the dungeon-depth multiplier in the population target.
    pub level_multiplier_numerator: GameInt,
    /// Denominator of the dungeon-depth multiplier in the population target.
    pub level_multiplier_denominator: GameInt,
    /// Creatures added before applying the depth multiplier.
    pub base_actors: GameInt,
    /// Normal maximum population.
    pub normal_limit: GameInt,
    /// Maximum on levels using the reduced/scattered population mode.
    pub reduced_limit: GameInt,
    /// Number of faces in the initial awake-and-hunting roll.
    pub hunting_roll_faces: GameInt,
    /// One-based results below this value begin awake and hunting.
    pub hunting_threshold: GameInt,
    /// Divisor converting dungeon depth into generated creature rank.
    pub generation_level_divisor: GameInt,
    /// First depth after which same-species monster bands may appear.
    pub band_depth_start: GameInt,
    /// One-based d20 results below this value make band followers hunt.
    pub follower_hunting_threshold: GameInt,
}

/// Return the complete creature-generation preset for one difficulty.
pub const fn population_rules(difficulty: Difficulty) -> PopulationRules {
    match difficulty {
        Difficulty::Story => PopulationRules {
            level_multiplier_numerator: 1,
            level_multiplier_denominator: 1,
            base_actors: 5,
            normal_limit: 24,
            reduced_limit: 16,
            hunting_roll_faces: 20,
            hunting_threshold: 7,
            generation_level_divisor: 4,
            band_depth_start: 18,
            follower_hunting_threshold: 5,
        },
        Difficulty::Balanced => PopulationRules {
            level_multiplier_numerator: 7,
            level_multiplier_denominator: 4,
            base_actors: 8,
            normal_limit: 29,
            reduced_limit: 19,
            hunting_roll_faces: 40,
            hunting_threshold: 20,
            generation_level_divisor: 3,
            band_depth_start: 27,
            follower_hunting_threshold: 7,
        },
        Difficulty::Original => PopulationRules {
            level_multiplier_numerator: 2,
            level_multiplier_denominator: 1,
            base_actors: 8,
            normal_limit: 30,
            reduced_limit: 20,
            hunting_roll_faces: 20,
            hunting_threshold: 11,
            generation_level_divisor: 3,
            band_depth_start: 30,
            follower_hunting_threshold: 7,
        },
    }
}

/// One-based d10 threshold used for hero HP and mana regeneration.
pub const fn hero_regeneration_threshold(difficulty: Difficulty) -> GameInt {
    match difficulty {
        Difficulty::Story => 3,
        Difficulty::Balanced | Difficulty::Original => 2,
    }
}

/// First playable dungeon depth.
pub const STARTING_DUNGEON_LEVEL: GameInt = 1;
/// Character level assigned to a newly created hero.
pub const STARTING_HERO_LEVEL: GameInt = 1;
/// Experience total assigned to a newly created hero.
pub const STARTING_HERO_EXPERIENCE: u32 = 0;

/// Lowest base generation rank rolled for starting equipment.
pub const STARTING_ITEM_MINIMUM_LEVEL: GameInt = 1;
/// Number of equally likely base ranks (one through three).
///
/// Item families whose first catalog definition has a higher rank use that
/// family minimum instead; this prevents inventing low-rank variants that do
/// not exist in the recovered catalog.
pub const STARTING_ITEM_LEVEL_CHOICES: GameInt = 3;

/// First depth that receives one recoverable quest sapphire.
pub const FIRST_SAPPHIRE_DUNGEON_LEVEL: GameInt = 2;
/// Number of sapphires required by the recovered victory predicate.
pub const REQUIRED_SAPPHIRE_COUNT: usize = 13;
/// Last depth that receives one recoverable quest sapphire.
pub const LAST_SAPPHIRE_DUNGEON_LEVEL: GameInt =
    FIRST_SAPPHIRE_DUNGEON_LEVEL + REQUIRED_SAPPHIRE_COUNT as GameInt - 1;

/// Maximum number of ordinary fastened items following an anchor.
pub const ORDINARY_FASTENER_CAPACITY: usize = 7;
/// The touchstone must hold every quest sapphire at once.
pub const TOUCHSTONE_FASTENER_CAPACITY: usize = REQUIRED_SAPPHIRE_COUNT;

/// Return whether generating `depth` should place a recoverable sapphire.
///
/// Revisiting a quest depth generates its sapphire again. That recovery rule
/// prevents a dropped, destroyed, or missed gem from making the current quest
/// permanently unwinnable, including when the mistake is already in a save.
pub const fn depth_contains_sapphire(depth: GameInt) -> bool {
    depth >= FIRST_SAPPHIRE_DUNGEON_LEVEL && depth <= LAST_SAPPHIRE_DUNGEON_LEVEL
}

/// Return how many quest Sapphires are legitimately available by `depth`.
///
/// First-time floor generation uses this cumulative ceiling so later quest
/// depths add exactly one new gem without duplicating rewards already held on
/// an active or parked floor.
pub const fn unlocked_sapphire_count(depth: GameInt) -> usize {
    if depth < FIRST_SAPPHIRE_DUNGEON_LEVEL {
        0
    } else if depth >= LAST_SAPPHIRE_DUNGEON_LEVEL {
        REQUIRED_SAPPHIRE_COUNT
    } else {
        (depth - FIRST_SAPPHIRE_DUNGEON_LEVEL + 1) as usize
    }
}

/// Return how many followers an equipment anchor may carry.
pub const fn fastener_capacity(role: QuestItemRole) -> usize {
    match role {
        QuestItemRole::None => ORDINARY_FASTENER_CAPACITY,
        QuestItemRole::Touchstone => TOUCHSTONE_FASTENER_CAPACITY,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn thirteen_consecutive_depths_supply_the_quest() {
        let depths: Vec<_> = (STARTING_DUNGEON_LEVEL..=LAST_SAPPHIRE_DUNGEON_LEVEL)
            .filter(|depth| depth_contains_sapphire(*depth))
            .collect();
        assert_eq!(depths.len(), REQUIRED_SAPPHIRE_COUNT);
        assert_eq!(depths.first().copied(), Some(FIRST_SAPPHIRE_DUNGEON_LEVEL));
        assert_eq!(depths.last().copied(), Some(LAST_SAPPHIRE_DUNGEON_LEVEL));
        assert_eq!(unlocked_sapphire_count(STARTING_DUNGEON_LEVEL), 0);
        assert_eq!(unlocked_sapphire_count(FIRST_SAPPHIRE_DUNGEON_LEVEL), 1);
        assert_eq!(unlocked_sapphire_count(LAST_SAPPHIRE_DUNGEON_LEVEL), 13);
        assert_eq!(
            unlocked_sapphire_count(LAST_SAPPHIRE_DUNGEON_LEVEL + 20),
            13
        );
    }

    #[test]
    fn original_difficulty_preserves_recovered_balance_constants() {
        assert_eq!(
            population_rules(Difficulty::Original),
            PopulationRules {
                level_multiplier_numerator: 2,
                level_multiplier_denominator: 1,
                base_actors: 8,
                normal_limit: 30,
                reduced_limit: 20,
                hunting_roll_faces: 20,
                hunting_threshold: 11,
                generation_level_divisor: 3,
                band_depth_start: 30,
                follower_hunting_threshold: 7,
            }
        );
        assert_eq!(hero_regeneration_threshold(Difficulty::Original), 2);
    }

    #[test]
    fn full_campaign_defaults_to_original_balance_with_a_fresh_hero() {
        assert_eq!(Difficulty::default(), Difficulty::Original);
        assert_eq!(STARTING_DUNGEON_LEVEL, 1);
        assert_eq!(STARTING_HERO_LEVEL, 1);
        assert_eq!(STARTING_HERO_EXPERIENCE, 0);
    }

    #[test]
    fn balanced_population_curve_stays_between_story_and_original() {
        for depth in 1..=30 {
            let target = |difficulty| {
                let rules = population_rules(difficulty);
                (depth * rules.level_multiplier_numerator / rules.level_multiplier_denominator
                    + rules.base_actors)
                    .min(rules.normal_limit)
            };
            assert!(target(Difficulty::Story) < target(Difficulty::Balanced));
            assert!(target(Difficulty::Balanced) < target(Difficulty::Original));
        }
    }
}
