//! Rules added to turn the recovered shareware scenario into a complete game.
//!
//! The DOS executable remains a checksum-exact historical build. Its data
//! starts a level-20 demonstration on dungeon depth 75, disables stairs, and
//! leaves its victory anchor unobtainable. The native Rust game keeps the
//! translated mechanics but supplies a level-one campaign, working stairs,
//! recoverable quest pieces, an attainable ending, and a gentler population
//! curve. Keeping those deliberate changes here makes the fidelity boundary
//! reviewable instead of disguising them as recovered constants.

use crate::model::{GameInt, QuestItemRole};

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
/// prevents a dropped, destroyed, or missed gem from making a no-save run
/// permanently unwinnable.
pub const fn depth_contains_sapphire(depth: GameInt) -> bool {
    depth >= FIRST_SAPPHIRE_DUNGEON_LEVEL && depth <= LAST_SAPPHIRE_DUNGEON_LEVEL
}

/// Return how many quest Sapphires are legitimately available by `depth`.
///
/// Map regeneration uses this cumulative ceiling to replace a lost quest gem
/// without letting repeated stair travel duplicate the same depth's reward.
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
}
