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

use crate::machine::{signed, Machine, Ref, Reg};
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
/// A second identifier, searched by its own function.
const RECORD_TAG: u32 = 0xE;
/// The backward link, and a word of flags callers set as they attach a record.
const RECORD_PREVIOUS: u32 = 4;
const RECORD_FLAGS: u32 = 0xC;

/// Walk a record list from `head`, yielding each record in turn.
///
/// The original open-codes this walk in every function that needs it, keeping
/// the cursor in two stack words because a far pointer does not fit in a
/// register pair it can spare. Here the walk is written once.
fn walk(m: &dyn Machine, head: Option<Ref>) -> impl Iterator<Item = Ref> + '_ {
    let mut cursor = head;
    std::iter::from_fn(move || {
        let record = cursor?;
        cursor = m.read_ref(m.bytes_of(record) + RECORD_NEXT);
        Some(record)
    })
}

/// Find the first record in a list whose field at `field` equals `wanted`.
fn find_by(m: &dyn Machine, head: Option<Ref>, field: u32, wanted: u16) -> Option<Ref> {
    walk(m, head).find(|record| m.read16(m.bytes_of(*record) + field) == wanted)
}

/// Original: MAJIK+0x06818 (0C2D:2648), entered by far call, from 96 sites --
/// the most called-from function in the binary.
///
/// Find the record in a list carrying the given kind.
pub fn find_record_by_kind_abi(m: &mut dyn Machine) {
    let head = m.ref_arg(0);
    let wanted = m.arg16(2);
    let found = find_by(m, head, RECORD_KIND, wanted);
    m.set_ref_result(found);
}

/// Original: MAJIK+0x06863 (0C2D:2693), entered by far call, 302 times from 10
/// sites.
///
/// The same search against the other identifier. The original is a second copy
/// of the same twenty-odd instructions with one offset changed, which is what
/// happens when the walk cannot be factored out; here the two share it.
pub fn find_record_by_tag_abi(m: &mut dyn Machine) {
    let head = m.ref_arg(0);
    let wanted = m.arg16(2);
    let found = find_by(m, head, RECORD_TAG, wanted);
    m.set_ref_result(found);
}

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
fn contribution_at(m: &dyn Machine, row: u16, column: u16) -> u16 {
    let Some(grid) = m.read_pointer(m.image(GRID_POINTER)) else {
        return 0;
    };
    let entry = grid + u32::from(row.wrapping_mul(ROW_STRIDE)) + u32::from(column) * ENTRY_STRIDE;
    let list = m.read16(entry + ENTRY_LIST);

    let Some(lists) = m.read_pointer(m.image(RECORD_LISTS)) else {
        return 0;
    };
    let head = m.read_ref(lists + u32::from(list.wrapping_mul(RECORD_LIST_STRIDE)));
    find_by(m, head, RECORD_KIND, KIND_CONTRIBUTES_TO_DIFFICULTY)
        .map(|record| m.read16(m.bytes_of(record) + RECORD_MAGNITUDE))
        .unwrap_or(0)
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

/// Original: MAJIK+0x0EE1B (1511:1E0B), entered by far call, 344 times from 7
/// sites.
///
/// Attach a record to the end of a list, setting the given flags on it.
///
/// The flags go on before anything else and regardless of where the record
/// lands, which matters because the empty-list path does not touch them again.
/// The list is singly linked forwards and the new record also gets a backward
/// link to what was the tail -- but the first record in a list never gets one,
/// because nothing precedes it and the empty-list path only writes the head.
///
/// Always answers zero. The callers that read the result are reading a constant.
pub fn append_record_abi(m: &mut dyn Machine) {
    let slot = m.ref_arg(0);
    let record = m.ref_arg(2);
    let flags = m.arg16(4);

    if let Some(record) = record {
        let at = m.bytes_of(record) + RECORD_FLAGS;
        let already = m.read16(at);
        m.write16(at, already | flags);
    }

    if let Some(slot) = slot {
        let head_at = m.bytes_of(slot);
        match m.read_ref(head_at) {
            // Nothing in the list yet: the record becomes the head, and gets no
            // backward link because there is nothing behind it.
            None => m.write_ref(head_at, record),
            Some(head) => {
                if let Some(tail) = walk(m, Some(head)).last() {
                    if let Some(record) = record {
                        m.write_ref(m.bytes_of(record) + RECORD_PREVIOUS, Some(tail));
                    }
                    m.write_ref(m.bytes_of(tail) + RECORD_NEXT, record);
                }
            }
        }
    }
    m.set_reg(Reg::Ax, 0);
}
