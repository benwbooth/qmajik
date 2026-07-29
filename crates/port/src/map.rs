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

/// Where the grid's base pointer is stored, as an offset into the load image.
pub const GRID_POINTER: u32 = 0x4_0678;
/// Bytes per grid row, and per entry, as the original's multiply and shifts
/// spell them. Fifty entries to a row.
pub const ROW_STRIDE: u16 = 400;
pub const ENTRY_STRIDE: u32 = 8;
/// The word within an entry that the marker below writes.
const ENTRY_STATE: u32 = 6;

/// Original: MAJIK+0x0B980 (1305:0A30), entered by far call, 2,006 times from
/// 4 sites.
///
/// Mark one grid entry, writing the state the original writes as a bare
/// constant. It returns zero regardless, so the callers that read the result
/// are reading a value that never varies.
pub fn mark_grid_entry_abi(m: &mut dyn Machine) {
    const MARKED: u16 = 2;

    let (row, column) = (m.arg16(0), m.arg16(1));
    // The original multiplies into DX:AX and keeps only AX, so a row far enough
    // down wraps rather than reaching past the grid. Reproduced deliberately:
    // it is the addressing the rest of the game agrees with.
    let offset = u32::from(row.wrapping_mul(ROW_STRIDE)) + u32::from(column) * ENTRY_STRIDE;

    if let Some(grid) = m.read_pointer(m.image(GRID_POINTER)) {
        m.write16(grid + offset + ENTRY_STATE, MARKED);
    }
    m.set_reg(Reg::Ax, 0);
}
