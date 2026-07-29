//! The records hung off each grid position.
//!
//! Each grid entry names a list, and each list holds records describing what is
//! at that position. The original walks the list through far pointers stored in
//! each record; here the walk is over linear addresses, so it reads as the list
//! traversal it is.
//!
//! The field offsets are facts about the layout, taken from the instructions
//! that read them. The *meanings* are inferences and are labelled as such: a
//! record kind is compared against a bare number, and nothing in the code says
//! what that number stands for.

use crate::machine::{signed, Machine, Reg};
use crate::map::{ENTRY_STRIDE, GRID_POINTER, ROW_STRIDE};

/// The word in a grid entry naming which record list belongs to it.
const ENTRY_LIST: u32 = 4;
/// Where the table of record lists is stored, as a load-image offset. Indexed
/// by the entry's list number, four bytes to an element.
const RECORD_LISTS: u32 = 0x4_0AD2;
const RECORD_LIST_STRIDE: u16 = 4;

/// Record layout. The next pointer is first, which is why walking the list is
/// a plain dereference in the original.
const RECORD_NEXT: u32 = 0;
const RECORD_KIND: u32 = 8;
const RECORD_MAGNITUDE: u32 = 0x12;

/// The kind this search is looking for. What it denotes has not been
/// established -- only that exactly one kind contributes here.
const KIND_CONTRIBUTES_TO_DIFFICULTY: u16 = 0x25;

/// The player's level, as a load-image offset.
const PLAYER_LEVEL: u32 = 0x4_0690;

/// Original: MAJIK+0x23760 (29C3:1C30), entered by far call, 1,287 times from
/// 4 sites.
///
/// The difficulty of a position: a base that falls as the player's level rises,
/// plus whatever a record at that position contributes.
///
/// The bands are the original's own comparisons and are inclusive at the top of
/// each range, because it tests with `jge` and takes the *next* band when the
/// level reaches the bound. The base falling with level is what makes this a
/// difficulty rather than a bonus.
///
/// Only the first matching record counts: the original leaves the loop as soon
/// as it finds one, so a position holding two of the same kind is worth no more
/// than a position holding one.
pub fn difficulty_at_position_abi(m: &mut dyn Machine) {
    let (row, column) = (m.arg16(0), m.arg16(1));
    let mut total = contribution_at(m, row, column);

    let level = signed(m.read16(m.image(PLAYER_LEVEL)));
    total = total.wrapping_add(base_difficulty(level));
    m.set_reg(Reg::Ax, total);
}

/// The base difficulty for a level, from the original's threshold ladder.
pub fn base_difficulty(level: i16) -> u16 {
    match level {
        ..=6 => 100,
        7..=11 => 75,
        12..=16 => 50,
        _ => 25,
    }
}

/// What the records at a position add to its difficulty.
fn contribution_at(m: &mut dyn Machine, row: u16, column: u16) -> u16 {
    let Some(grid) = m.read_pointer(m.image(GRID_POINTER)) else {
        return 0;
    };
    let entry = grid + u32::from(row.wrapping_mul(ROW_STRIDE)) + u32::from(column) * ENTRY_STRIDE;
    let list = m.read16(entry + ENTRY_LIST);

    let Some(lists) = m.read_pointer(m.image(RECORD_LISTS)) else {
        return 0;
    };
    let mut record = m.read_pointer(lists + u32::from(list.wrapping_mul(RECORD_LIST_STRIDE)));
    while let Some(at) = record {
        if m.read16(at + RECORD_KIND) == KIND_CONTRIBUTES_TO_DIFFICULTY {
            return m.read16(at + RECORD_MAGNITUDE);
        }
        record = m.read_pointer(at + RECORD_NEXT);
    }
    0
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn the_base_falls_as_the_level_rises() {
        assert_eq!(base_difficulty(1), 100);
        assert_eq!(base_difficulty(6), 100);
        // The original tests with jge, so reaching the bound moves to the next
        // band rather than staying in the current one.
        assert_eq!(base_difficulty(7), 75);
        assert_eq!(base_difficulty(11), 75);
        assert_eq!(base_difficulty(12), 50);
        assert_eq!(base_difficulty(16), 50);
        assert_eq!(base_difficulty(17), 25);
        assert_eq!(base_difficulty(99), 25);
    }

    #[test]
    fn a_level_below_the_first_band_still_gets_its_base() {
        // The comparisons are signed, so a level of zero is in the first band
        // rather than wrapping into the last.
        assert_eq!(base_difficulty(0), 100);
        assert_eq!(base_difficulty(-1), 100);
    }
}
