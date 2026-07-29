//! The dungeon map.

use crate::machine::{signed, Machine, Reg};

/// Playable width of the map, from the bounds the original enforces.
///
/// Coordinates are one-based: the original rejects zero as out of bounds
/// rather than treating it as the first column.
pub const MAP_WIDTH: i16 = 98;
pub const MAP_HEIGHT: i16 = 48;

/// Original: MAJIK+0x09854, entered by far call, 2,743 times from 24 sites.
///
/// Whether a coordinate lies on the map. The original compares signed, so a
/// negative coordinate is below the minimum rather than a large positive one,
/// which matters because callers do pass negatives when stepping off an edge.
pub fn position_in_bounds(x: i16, y: i16) -> bool {
    (1..=MAP_WIDTH).contains(&x) && (1..=MAP_HEIGHT).contains(&y)
}

/// The original is entered by far call with both coordinates on the stack.
pub fn position_in_bounds_abi(m: &mut dyn Machine) {
    let inside = position_in_bounds(signed(m.arg16(0)), signed(m.arg16(1)));
    m.set_reg(Reg::Ax, u16::from(inside));
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn corners_are_inside_and_the_edges_just_outside_are_not() {
        assert!(position_in_bounds(1, 1));
        assert!(position_in_bounds(98, 48));
        assert!(!position_in_bounds(0, 1));
        assert!(!position_in_bounds(1, 0));
        assert!(!position_in_bounds(99, 48));
        assert!(!position_in_bounds(98, 49));
    }

    #[test]
    fn negatives_are_outside_rather_than_wrapping() {
        // The original's comparisons are signed, so this is not the same as
        // treating the coordinate as unsigned and finding it enormous.
        assert!(!position_in_bounds(-1, 5));
        assert!(!position_in_bounds(5, -1));
    }
}
