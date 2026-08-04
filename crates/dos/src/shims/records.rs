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

use crate::shims::machine::{signed, Flag, Machine, Ref, Reg};
use crate::shims::map::{ENTRY_STRIDE, GRID_POINTER, ROW_STRIDE};

/// The word in a grid entry naming which record list belongs to it.
const ENTRY_LIST: u32 = 4;
/// Where the table of record lists is stored, as a load-image offset. Indexed
/// by the entry's list number, four bytes to an element.
const RECORD_LISTS: u32 = 0x4_0AD2;
const RECORD_LIST_STRIDE: u16 = 4;

/// Record layout. The next pointer is first, which is why walking the list is
/// a plain dereference in the original.
pub const RECORD_NEXT: u32 = 0;
const RECORD_KIND: u32 = 8;
const RECORD_MAGNITUDE: u32 = 0x12;
/// A second identifier, searched by its own function.
const RECORD_TAG: u32 = 0xE;
/// The backward link, and a word of flags callers set as they attach a record.
const RECORD_PREVIOUS: u32 = 4;
const RECORD_FLAGS: u32 = 0xC;
/// A byte of state bits, three of which are mutually exclusive.
const RECORD_STATE: u32 = 0x2D;

/// The free list, and how many records are on it. Load-image offsets.
const FREE_LIST: u32 = 0x5_1578;
const FREE_COUNT: u32 = 0x5_13CE;
/// The list whose records may point at one being reclaimed, holding it back.
const HOLDERS: u32 = 0x4_06A1;

/// One of the three sweeps: which list is being emptied, which is filling, and
/// which field of a holder pins a record in place.
///
/// The original is three copies of the same hundred instructions with these
/// five numbers changed. They are the whole difference between them.
struct Sweep {
    from: u32,
    from_count: u32,
    into: u32,
    into_count: u32,
    held_by: u32,
}

const SWEEPS: [(&str, Sweep); 3] = [
    (
        "free",
        Sweep {
            from: 0x5_1578,
            from_count: 0x5_13CE,
            into: 0x5_156E,
            into_count: 0x5_1588,
            held_by: 0xE,
        },
    ),
    (
        "second",
        Sweep {
            from: 0x5_1584,
            from_count: 0x5_1566,
            into: 0x5_1580,
            into_count: 0x5_158C,
            held_by: 0x16,
        },
    ),
    (
        "third",
        Sweep {
            from: 0x5_157C,
            from_count: 0x5_1562,
            into: 0x5_1572,
            into_count: 0x5_158A,
            held_by: 0x12,
        },
    ),
];
/// The flag value marking a record as free. The original writes it as a bare
/// number and compares against the same one.
const FLAG_FREE: u16 = 0x80;

/// Walk a record list from `head`, yielding each record in turn.
///
/// The original open-codes this walk in every function that needs it, keeping
/// the cursor in two stack words because a far pointer does not fit in a
/// register pair it can spare. Here the walk is written once.
fn walk(m: &dyn Machine, head: Ref) -> impl Iterator<Item = Ref> + '_ {
    let mut cursor = head;
    std::iter::from_fn(move || {
        let record = cursor.non_null()?;
        cursor = m.read_ref(m.bytes_of(record) + RECORD_NEXT);
        Some(record)
    })
}

/// The record list a position carries, by which table it hangs off.
pub fn position_record_list(m: &dyn Machine, row: u16, column: u16) -> Option<Ref> {
    list_at(m, row, column, ENTRY_LIST, RECORD_LISTS)
}

/// The creature standing on a position.
pub fn position_creature(m: &dyn Machine, row: u16, column: u16) -> Option<Ref> {
    list_at(m, row, column, ENTRY_CREATURE, CREATURE_LISTS)
}

/// The objects lying on a position.
pub fn position_object_list(m: &dyn Machine, row: u16, column: u16) -> Option<Ref> {
    list_at(m, row, column, ENTRY_OWNER_LIST, OWNER_LISTS)
}

/// Which entry of a grid position names its creature, and where those lists are.
const ENTRY_CREATURE: u32 = 2;
const CREATURE_LISTS: u32 = 0x4_0ACE;

fn list_at(m: &dyn Machine, row: u16, column: u16, field: u32, table: u32) -> Option<Ref> {
    let entry = entry_at(m, row, column)?;
    let which = m.read16(entry + field);
    let lists = m.read_pointer(m.image(table))?;
    m.read_ref(lists + u32::from(which.wrapping_mul(RECORD_LIST_STRIDE)))
        .non_null()
}

/// The two searches, callable from a port rather than through the ABI.
pub fn find_record_by_tag_from(m: &dyn Machine, head: Ref, wanted: u16) -> Option<Ref> {
    find_by(m, head, RECORD_TAG, wanted)
}

pub fn find_record_by_kind_from(m: &dyn Machine, head: Ref, wanted: u16) -> Option<Ref> {
    find_by(m, head, RECORD_KIND, wanted)
}

/// Find the first record in a list whose field at `field` equals `wanted`.
fn find_by(m: &dyn Machine, head: Ref, field: u32, wanted: u16) -> Option<Ref> {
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
    m.set_ref_result(found.unwrap_or_else(|| m.null_ref()));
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
    m.set_ref_result(found.unwrap_or_else(|| m.null_ref()));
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
    total = total.wrapping_add(port::dice::base_difficulty(level));
    m.set_reg(Reg::Ax, total);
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

    // The original sets the flags without checking, so a null record here
    // writes to address zero exactly as it does.
    let at = m.bytes_of(record) + RECORD_FLAGS;
    let already = m.read16(at);
    m.write16(at, already | flags);

    let head_at = m.bytes_of(slot);
    match m.read_ref(head_at).non_null() {
        // Nothing in the list yet: the record becomes the head, and gets no
        // backward link because there is nothing behind it.
        None => m.write_ref(head_at, record),
        Some(head) => {
            if let Some(tail) = walk(m, head).last() {
                m.write_ref(m.bytes_of(record) + RECORD_PREVIOUS, tail);
                m.write_ref(m.bytes_of(tail) + RECORD_NEXT, record);
            }
        }
    }
    m.set_reg(Reg::Ax, 0);
}

/// The three mutually exclusive state bits, and the modes that select them.
///
/// They are exclusive by construction rather than by declaration: each mode
/// sets its own bit and clears the other two. Nothing stops a record having
/// none of them, which is what a mode outside these three leaves.
const STATE_BITS: [(u16, u8); 3] = [(1, 0b001), (2, 0b010), (4, 0b100)];

/// Original: MAJIK+0x33709 (3761:41F9), entered by far call, from 34 sites.
///
/// Put a record into one of three states.
///
/// An unrecognised mode leaves the record completely alone -- the original
/// jumps straight to the exit rather than falling into any of the clears -- so
/// this cannot be used to clear the state, only to change it.
///
/// Always answers zero.
pub fn set_record_state_abi(m: &mut dyn Machine) {
    let record = m.ref_arg(0);
    let mode = m.arg16(2);

    if let Some((_, bit)) = STATE_BITS.iter().find(|(when, _)| *when == mode) {
        let at = m.bytes_of(record) + RECORD_STATE;
        let state = m.read8(at);
        let others = STATE_BITS.iter().map(|(_, b)| b).fold(0, |a, b| a | b) & !bit;
        m.write8(at, (state | bit) & !others);
    }
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x21CFB (29C3:01CB), entered by far call, from 23 sites.
///
/// Link a record into a list directly after another one.
///
/// The list is doubly linked, so four links change -- but only three when the
/// record goes on the end, because there is nothing after it whose backward
/// link needs fixing. Always answers zero.
pub fn insert_record_after_abi(m: &mut dyn Machine) {
    let after = m.ref_arg(0);
    let record = m.ref_arg(2);

    // Neither pointer is checked. When the list position is null the original
    // reads and writes address zero, and the port does the same rather than
    // quietly declining to -- it is the original's behaviour, not a mistake to
    // be corrected on its behalf.
    let (after_at, record_at) = (m.bytes_of(after), m.bytes_of(record));
    let following = m.read_ref(after_at + RECORD_NEXT);

    m.write_ref(record_at + RECORD_PREVIOUS, after);
    m.write_ref(record_at + RECORD_NEXT, following);
    // Only the record after it is checked, because only that link is optional.
    if let Some(following) = following.non_null() {
        m.write_ref(m.bytes_of(following) + RECORD_PREVIOUS, record);
    }
    m.write_ref(after_at + RECORD_NEXT, record);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x33F57 (3B8F:0767), entered by far call, from 21 sites.
///
/// Return a whole list of records to the free list.
///
/// Each record is pushed on the front, so the free list ends up holding them in
/// reverse. The guard is checked only once, against the first record: if that
/// one is already free the function does nothing, but a list whose *later*
/// records are already free is freed again regardless, and the count rises for
/// each. Whether that can happen is a property of the callers, not of this.
///
/// The original keeps its cursor in the caller's argument slot, so the argument
/// is left null once the walk finishes.
/// Where a list of records goes when it is released, and what marks a record as
/// released. `nested` names a sub-list to release first, where there is one.
struct Release {
    flag: u32,
    onto: u32,
    count: u32,
    nested: Option<u32>,
}

/// Release every record on a list, marking each and pushing it onto another.
///
/// The guard is checked once, against the first record only: if that one is
/// already marked the function does nothing, but a list whose *later* records
/// are already marked is released again regardless and the count rises for
/// each. Whether that can happen is a property of the callers.
///
/// The original keeps its cursor in the caller's argument slot, so the argument
/// is left null once the walk finishes.
fn release_from(m: &mut dyn Machine, release: &Release, head: Ref, into_arg: Option<u16>) {
    if m.read16(m.bytes_of(head) + release.flag) == FLAG_FREE {
        return;
    }

    let mut cursor = head;
    while let Some(record) = cursor.non_null() {
        let at = m.bytes_of(record);
        let next = m.read_ref(at + RECORD_NEXT);

        // A record owning its own list releases that first, so the whole tree
        // goes back and not just its root, and the reference is cleared so
        // nothing is left pointing at records that have returned.
        if let Some(nested) = release.nested {
            let inner = m.read_ref(at + nested);
            release_from(m, &SIMPLE_RELEASE, inner, None);
            m.write_ref(at + nested, m.null_ref());
        }

        m.write16(at + release.flag, FLAG_FREE);
        let onto = m.image(release.onto);
        push_front(m, onto, record);
        m.write_ref(at + RECORD_PREVIOUS, m.null_ref());

        let counted = m.read16(m.image(release.count)).wrapping_add(1);
        m.write16(m.image(release.count), counted);

        cursor = next;
        if let Some(index) = into_arg {
            m.write_ref_arg(index, cursor);
        }
    }
}

/// Release every record on a list, marking each and pushing it onto another.
///
/// The guard is checked once, against the first record only: if that one is
/// already marked the function does nothing, but a list whose *later* records
/// are already marked is released again regardless and the count rises for
/// each. Whether that can happen is a property of the callers.
///
/// The original keeps its cursor in the caller's argument slot, so the argument
/// is left null once the walk finishes.
fn release_list(m: &mut dyn Machine, release: &Release) {
    let head = m.ref_arg(0);
    release_from(m, release, head, Some(0));
    m.set_reg(Reg::Ax, 0);
}

const SIMPLE_RELEASE: Release = Release {
    flag: RECORD_FLAGS,
    onto: FREE_LIST,
    count: FREE_COUNT,
    nested: None,
};

/// Original: MAJIK+0x33EAE (3B8F:06BE), entered by far call, 21 times from 10
/// sites.
///
/// Release a list of the records that own sub-lists, freeing each sub-list on
/// the way. The marker and the destination differ from the simple release, and
/// the sub-list reference is cleared once released so nothing points at records
/// that have gone back.
const OWNER_RELEASE: Release = Release {
    flag: 0x10,
    onto: 0x5_157C,
    count: 0x5_1562,
    nested: Some(0x14),
};

pub fn free_record_list_abi(m: &mut dyn Machine) {
    release_list(m, &SIMPLE_RELEASE);
}

pub fn free_owner_list_abi(m: &mut dyn Machine) {
    release_list(m, &OWNER_RELEASE);
}

/// Unlink a record from the doubly-linked list whose head is at `head_at`.
///
/// The original special-cases the head because a record at the front has no
/// predecessor to fix up, and takes the general path otherwise -- where it
/// dereferences the backward link without checking it. A record wrongly in the
/// middle of a list with no predecessor would therefore write to address zero,
/// which the port reproduces rather than guarding.
fn unlink(m: &mut dyn Machine, head_at: u32, record: Ref) {
    let at = m.bytes_of(record);
    let next = m.read_ref(at + RECORD_NEXT);

    if m.read_ref(head_at) == record {
        m.write_ref(head_at, next);
        if let Some(next) = next.non_null() {
            m.write_ref(m.bytes_of(next) + RECORD_PREVIOUS, m.null_ref());
        }
        return;
    }

    let previous = m.read_ref(at + RECORD_PREVIOUS);
    if let Some(next) = next.non_null() {
        m.write_ref(m.bytes_of(next) + RECORD_PREVIOUS, previous);
    }
    m.write_ref(m.bytes_of(previous) + RECORD_NEXT, next);
}

/// Push a record onto the front of the list whose head is at `head_at`.
fn push_front(m: &mut dyn Machine, head_at: u32, record: Ref) {
    let head = m.read_ref(head_at);
    m.write_ref(m.bytes_of(record) + RECORD_NEXT, head);
    if let Some(head) = head.non_null() {
        m.write_ref(m.bytes_of(head) + RECORD_PREVIOUS, record);
    }
    m.write_ref(head_at, record);
}

/// Original: MAJIK+0x34233 (3B8F:0A43), entered by far call, 858 times from 2
/// sites.
///
/// Move every free record that nothing still refers to onto the reclaimed list.
///
/// It sweeps the whole free list rather than stopping at the first record it
/// can take, so one call reclaims all of them. A record is held back if any
/// record on the holders list points at it -- and the search is by identity,
/// comparing the stored pointer against the record's own address, so a holder
/// pointing at a *copy* would not hold the original back.
///
/// The two counts move together with the lists, which is what makes them
/// trustworthy as a measure of how many records are in play.
fn reclaim(m: &mut dyn Machine, sweep: &Sweep) {
    let mut cursor = m.read_ref(m.image(sweep.from));

    while let Some(record) = cursor.non_null() {
        // Read the successor before unlinking, because unlinking overwrites it.
        let next = m.read_ref(m.bytes_of(record) + RECORD_NEXT);

        let held = walk(m, m.read_ref(m.image(HOLDERS)))
            .any(|holder| m.read_ref(m.bytes_of(holder) + sweep.held_by) == record);

        if !held {
            let from = m.image(sweep.from);
            unlink(m, from, record);
            let left = m.read16(m.image(sweep.from_count)).wrapping_sub(1);
            m.write16(m.image(sweep.from_count), left);

            let into = m.image(sweep.into);
            push_front(m, into, record);
            let taken = m.read16(m.image(sweep.into_count)).wrapping_add(1);
            m.write16(m.image(sweep.into_count), taken);
        }
        cursor = next;
    }
    m.set_reg(Reg::Ax, 0);
}

pub fn reclaim_free_records_abi(m: &mut dyn Machine) {
    reclaim(m, &SWEEPS[0].1);
}

/// Original: MAJIK+0x33FDB (3B8F:07EB), entered by far call, 35 times.
pub fn reclaim_second_list_abi(m: &mut dyn Machine) {
    reclaim(m, &SWEEPS[1].1);
}

/// Original: MAJIK+0x34107 (3B8F:0917), entered by far call, 106 times.
pub fn reclaim_third_list_abi(m: &mut dyn Machine) {
    reclaim(m, &SWEEPS[2].1);
}

/// The fields a newly prepared record is given, in the order the original
/// writes them. The arguments do not arrive in field order, which is why this
/// is a list rather than a run of assignments.
const PREPARED_FIELDS: [(u16, u32); 5] = [(2, 8), (3, 0x10), (4, 0x12), (5, 0xE), (6, 0xA)];

/// Original: MAJIK+0x07AB3 (0F5E:05D3), entered by far call, 12 times.
///
/// Prepare a record: set its five fields and clear both links.
///
/// Clearing the links is what makes the record safe to hand to the list
/// functions -- a prepared record belongs to no list until something attaches
/// it. Always answers zero.
pub fn prepare_record_abi(m: &mut dyn Machine) {
    let record = m.ref_arg(0);
    let at = m.bytes_of(record);

    for (argument, field) in PREPARED_FIELDS {
        let value = m.arg16(argument);
        m.write16(at + field, value);
    }
    m.write_ref(at + RECORD_NEXT, m.null_ref());
    m.write_ref(at + RECORD_PREVIOUS, m.null_ref());
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x06923 (0C2D:2753), entered by far call, 3 times.
///
/// Put a record on the front of the holders list -- the list the reclaimers
/// consult before taking a record back.
///
/// A null record is declined rather than linked, which is the only one of these
/// list functions that checks. So a record reaches the holders list only if it
/// exists, while the others will happily link nothing.
pub fn hold_record_abi(m: &mut dyn Machine) {
    let record = m.ref_arg(0);
    if let Some(record) = record.non_null() {
        let holders = m.image(HOLDERS);
        m.write_ref(m.bytes_of(record) + RECORD_PREVIOUS, m.null_ref());
        push_front(m, holders, record);
    }
    m.set_reg(Reg::Ax, 0);
}

/// The other table of record lists, and the word in a grid entry that indexes
/// it. Distinct from the one the difficulty calculation reads.
const OWNER_LISTS: u32 = 0x4_0ACA;
const OWNER_LIST_STRIDE: u16 = 4;
const ENTRY_OWNER_LIST: u32 = 0;

/// Original: MAJIK+0x0C382 (1305:1432), entered by far call, from 3 sites.
///
/// Empty a grid position of its records.
///
/// A position with no list is left alone; nothing is cleared and nothing is
/// counted. Where there is one, the whole list is released -- with its
/// sub-lists -- and then *both* the table slot and the entry's index are
/// cleared. Clearing only one of them would leave the other naming records that
/// have gone back to the free list.
/// Where a grid entry lives, as a linear address.
fn entry_at(m: &dyn Machine, row: u16, column: u16) -> Option<u32> {
    let grid = m.read_pointer(m.image(crate::shims::map::GRID_POINTER))?;
    Some(
        grid + u32::from(row.wrapping_mul(crate::shims::map::ROW_STRIDE))
            + u32::from(column) * crate::shims::map::ENTRY_STRIDE,
    )
}

/// The slot in the owner table a grid entry names, if it names one.
fn owner_slot(m: &dyn Machine, entry: u32) -> Option<u32> {
    let list = m.read16(entry + ENTRY_OWNER_LIST);
    let lists = m.read_pointer(m.image(OWNER_LISTS))?;
    Some(lists + u32::from(list.wrapping_mul(OWNER_LIST_STRIDE)))
}

fn clear_position_records(m: &mut dyn Machine, row: u16, column: u16) {
    let Some(entry) = entry_at(m, row, column) else {
        return;
    };
    if m.read16(entry + ENTRY_OWNER_LIST) == 0 {
        return;
    }
    if let Some(slot) = owner_slot(m, entry) {
        let head = m.read_ref(slot);
        release_from(m, &OWNER_RELEASE, head, None);
        m.write_ref(slot, m.null_ref());
    }
    m.write16(entry + ENTRY_OWNER_LIST, 0);
}

pub fn clear_position_records_abi(m: &mut dyn Machine) {
    let (row, column) = (m.arg16(0), m.arg16(1));
    clear_position_records(m, row, column);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x0BA4E (1305:0AFE), entered by far call, 5,789 times from
/// 12 sites -- the busiest thing left in the binary.
///
/// Change what occupies a grid position, releasing whatever was there.
///
/// The test for "was there anything" is on the *list* rather than on the
/// entry's index: a position naming an empty list keeps its records cleared
/// without being cleared again. That distinction matters because the clear also
/// zeroes the index, so testing the index would make the two disagree about
/// whether a position is occupied.
pub fn set_position_kind_abi(m: &mut dyn Machine) {
    let (row, column, kind) = (m.arg16(0), m.arg16(1), m.arg16(2));
    set_position_kind(m, row, column, kind);
    m.set_reg(Reg::Ax, 0);
}

/// Write a position's kind without releasing anything.
///
/// Distinct from [`set_position_kind`], which empties the position first. The
/// sweep that marks plain positions uses this: it is changing what the ground
/// is, not what is standing on it.
pub fn set_position_kind_directly(m: &mut dyn Machine, row: u16, column: u16, kind: u16) {
    if let Some(entry) = entry_at(m, row, column) {
        m.write16(entry + crate::shims::map::ENTRY_KIND, kind);
    }
}

/// The kind a grid position currently holds.
pub fn kind_of_position(m: &dyn Machine, row: u16, column: u16) -> u16 {
    entry_at(m, row, column)
        .map(|entry| m.read16(entry + crate::shims::map::ENTRY_KIND))
        .unwrap_or(0)
}

pub fn set_position_kind(m: &mut dyn Machine, row: u16, column: u16, kind: u16) {
    if let Some(entry) = entry_at(m, row, column) {
        let occupied = owner_slot(m, entry).is_some_and(|slot| !m.read_ref(slot).is_null());
        if occupied {
            clear_position_records(m, row, column);
        }
        // Re-read: releasing the records may have moved what the entry says.
        if let Some(entry) = entry_at(m, row, column) {
            m.write16(entry + crate::shims::map::ENTRY_KIND, kind);
        }
    }
}

/// Kinds this reset treats specially. A position already marked keeps its mark;
/// anything else becomes the plain kind.
const KIND_MARKED: u16 = 2;
const KIND_PLAIN: u16 = 6;

/// Original: MAJIK+0x0B9B3 (1305:0A63), entered by far call, 1,631 times from
/// 9 sites.
///
/// Empty a position and return it to its plain state, unless it is marked.
///
/// The mark survives: a position of the marked kind keeps it, and only its
/// records are released. Everything else becomes plain. So the mark outlives
/// whatever was standing on the square, which is what makes it a property of
/// the map rather than of its occupant.
pub fn reset_position_abi(m: &mut dyn Machine) {
    let (row, column) = (m.arg16(0), m.arg16(1));
    reset_position(m, row, column);
    m.set_reg(Reg::Ax, 0);
}

pub fn reset_position(m: &mut dyn Machine, row: u16, column: u16) {
    if let Some(entry) = entry_at(m, row, column) {
        let occupied = owner_slot(m, entry).is_some_and(|slot| !m.read_ref(slot).is_null());
        if occupied {
            clear_position_records(m, row, column);
        }
        if let Some(entry) = entry_at(m, row, column) {
            if m.read16(entry + crate::shims::map::ENTRY_KIND) != KIND_MARKED {
                m.write16(entry + crate::shims::map::ENTRY_KIND, KIND_PLAIN);
            }
        }
    }
}

/// The grid's own extent, as this check spells it. Note these are one larger
/// than the bounds [`crate::shims::map::position_in_bounds`] enforces: that one
/// describes where the player may stand, this one where the array reaches.
const LAST_ROW: i16 = 99;
const LAST_COLUMN: i16 = 49;

/// Kinds nothing may be placed on.
const KINDS_BLOCKING_PLACEMENT: [u16; 2] = [3, 8];
/// A word in the entry which, when set, reserves the position.
const ENTRY_RESERVED: u32 = 2;
/// A record of this kind anywhere beneath the position blocks placement too.
const KIND_BLOCKS_PLACEMENT: u16 = 0x45C;
/// Where a record keeps the list hanging beneath it.
const RECORD_CONTENTS: u32 = 0x14;

/// Original: MAJIK+0x0CABA (1305:1B6A), entered by far call, 460 times from 12
/// sites.
///
/// Whether a position is free to be occupied.
///
/// Four things can refuse it, and the order is the original's: outside the
/// grid, a blocking kind, a reserved entry, or a blocking record somewhere
/// beneath. The last is the only one that costs a search -- everything on the
/// position is examined, and each record's own contents searched for the
/// blocking kind -- which is why the cheap tests come first.
///
/// A position holding records but none of the blocking kind is free. Occupancy
/// alone does not refuse it.
pub fn position_is_free_abi(m: &mut dyn Machine) {
    let (row, column) = (signed(m.arg16(0)), signed(m.arg16(1)));

    let free = (|| {
        if !(1..=LAST_ROW).contains(&row) || !(1..=LAST_COLUMN).contains(&column) {
            return false;
        }
        let Some(entry) = entry_at(m, row as u16, column as u16) else {
            return false;
        };
        if KINDS_BLOCKING_PLACEMENT.contains(&m.read16(entry + crate::shims::map::ENTRY_KIND)) {
            return false;
        }
        if m.read16(entry + ENTRY_RESERVED) != 0 {
            return false;
        }
        if m.read16(entry + ENTRY_OWNER_LIST) == 0 {
            return true;
        }
        let Some(slot) = owner_slot(m, entry) else {
            return true;
        };
        let head = m.read_ref(slot);
        !walk(m, head).any(|record| {
            let contents = m.read_ref(m.bytes_of(record) + RECORD_CONTENTS);
            find_by(m, contents, RECORD_KIND, KIND_BLOCKS_PLACEMENT).is_some()
        })
    })();

    m.set_reg(Reg::Ax, u16::from(free));
}

/// Whether anything beneath the position, through either list system, carries
/// the blocking kind.
fn blocked_beneath(m: &dyn Machine, entry: u32) -> bool {
    // The owner list: each record on it has its own contents to search.
    if m.read16(entry + ENTRY_OWNER_LIST) != 0 {
        if let Some(slot) = owner_slot(m, entry) {
            let head = m.read_ref(slot);
            if walk(m, head).any(|record| {
                let contents = m.read_ref(m.bytes_of(record) + RECORD_CONTENTS);
                find_by(m, contents, RECORD_KIND, KIND_BLOCKS_PLACEMENT).is_some()
            }) {
                return true;
            }
        }
    }

    // The other list system, searched directly rather than per record.
    let list = m.read16(entry + ENTRY_LIST);
    if list == 0 {
        return false;
    }
    let Some(lists) = m.read_pointer(m.image(RECORD_LISTS)) else {
        return false;
    };
    let head = m.read_ref(lists + u32::from(list.wrapping_mul(RECORD_LIST_STRIDE)));
    if head.is_null() {
        return false;
    }
    find_by(m, head, RECORD_KIND, KIND_BLOCKS_PLACEMENT).is_some()
}

/// Original: MAJIK+0x0CC06 (1305:1CB6), entered by far call, 1,104 times from
/// 4 sites.
///
/// Whether a position is clear of anything that blocks.
///
/// The same question as [`position_is_free_abi`] asked of both list systems
/// rather than one, and without the reserved-entry test. The two are not
/// redundant: a reserved position is refused by that one and admitted by this,
/// so the pair distinguishes "nothing is in the way" from "nothing is in the
/// way and nobody has claimed it".
pub fn position_has_no_blocker_abi(m: &mut dyn Machine) {
    let (row, column) = (signed(m.arg16(0)), signed(m.arg16(1)));

    let clear = (|| {
        if !(1..=LAST_ROW).contains(&row) || !(1..=LAST_COLUMN).contains(&column) {
            return false;
        }
        let Some(entry) = entry_at(m, row as u16, column as u16) else {
            return false;
        };
        if KINDS_BLOCKING_PLACEMENT.contains(&m.read16(entry + crate::shims::map::ENTRY_KIND)) {
            return false;
        }
        !blocked_beneath(m, entry)
    })();

    m.set_reg(Reg::Ax, u16::from(clear));
}

/// Original: MAJIK+0x360D6 (3D09:1146), entered by far call, twice.
///
/// Put a record on the front of a list, the list named by a slot the caller
/// passes rather than by a fixed address.
///
/// The same shape as the other pushes, and the only one that takes its list as
/// an argument -- which is why it exists separately rather than being one of
/// them with a different constant.
///
/// The new record's backward link is cleared before anything else, so a record
/// that was in another list does not keep pointing into it.
pub fn push_onto_list_abi(m: &mut dyn Machine) {
    let slot = m.ref_arg(0);
    let record = m.ref_arg(2);
    let (slot_at, record_at) = (m.bytes_of(slot), m.bytes_of(record));

    let head = m.read_ref(slot_at);
    m.write_ref(record_at + RECORD_NEXT, head);
    m.write_ref(record_at + RECORD_PREVIOUS, m.null_ref());
    if let Some(head) = head.non_null() {
        m.write_ref(m.bytes_of(head) + RECORD_PREVIOUS, record);
    }
    m.write_ref(slot_at, record);
    m.set_reg(Reg::Ax, 0);
}

/// Where the handler table sits, as a load-image offset, and how wide an entry
/// is. Indexed by the handler number a record carries.
const HANDLERS: u32 = 0x4_E121;
const HANDLER_STRIDE: u32 = 4;
/// A record's handler number, and where its own list hangs.
const RECORD_HANDLER: u32 = 0xA;
const HOLDER_EFFECTS: u32 = 8;

/// Original: MAJIK+0x2DFF6 (33E6:2296), entered by far call, 214 times from 26
/// sites.
///
/// Total up the effects of one kind, running each one that has a handler.
///
/// A record with a handler *replaces* the running total with whatever the
/// handler answers, rather than adding to it -- so one handled effect discards
/// everything totalled before it. A record without a handler adds its magnitude
/// in the ordinary way. Which of those happens depends on a field, so the order
/// records sit in decides the answer.
///
/// The handler is called with the holder, the record itself and the running
/// total, and may be a ported function or still an emulated one -- the dispatch
/// does not know which, which is what lets a half-finished port call itself.
pub fn total_effects_abi(m: &mut dyn Machine) {
    let holder = m.ref_arg(0);
    let wanted = m.arg16(2);
    let mut total = m.arg16(3);

    let mut cursor = m.read_ref(m.bytes_of(holder) + HOLDER_EFFECTS);
    while let Some(record) = cursor.non_null() {
        let at = m.bytes_of(record);
        if m.read16(at + RECORD_TAG) == wanted {
            let handler = m.read16(at + RECORD_HANDLER);
            if handler == 0 {
                total = total.wrapping_add(m.read16(at + RECORD_MAGNITUDE));
            } else {
                let slot = m.image(HANDLERS) + u32::from(handler) * HANDLER_STRIDE;
                let target = m.read_ref(slot);
                let holder_raw = holder.raw();
                let record_raw = record.raw();
                total = m.call_with(
                    target,
                    &[
                        holder_raw as u16,
                        (holder_raw >> 16) as u16,
                        record_raw as u16,
                        (record_raw >> 16) as u16,
                        total,
                    ],
                );
            }
        }
        cursor = m.read_ref(at + RECORD_NEXT);
    }
    m.set_reg(Reg::Ax, total);
}

/// Where a holder keeps the kind it is an instance of, and the two traits a
/// kind supplies as single bytes.
const HOLDER_KIND: u32 = 0x14;
const KIND_PACE: u32 = 0x19;
const KIND_STEALTH: u32 = 0x1A;
/// The effect kinds that modify each of those.
const EFFECT_PACE: u16 = 0x418;
const EFFECT_STEALTH: u16 = 0x410;
/// The hero, as a pointer the game keeps in one place. Traits are floored
/// differently for whoever this points at.
const HERO: u32 = 0x4_06B3;
/// Where the effect totaller sits. Ports reach it the way the original does --
/// through the machine -- so it does not matter to the caller whether it is
/// ported yet.
const TOTAL_EFFECTS: u32 = 0x2_DFF6;

/// Total the effects of one kind on top of a starting value.
fn total_effects_of(m: &mut dyn Machine, holder: Ref, wanted: u16, from: u16) -> i16 {
    let target = m.ref_at(m.image(TOTAL_EFFECTS));
    let raw = holder.raw();
    m.call_with(target, &[raw as u16, (raw >> 16) as u16, wanted, from]) as i16
}

/// Read one of the single-byte traits a holder inherits from its kind.
fn kind_trait(m: &mut dyn Machine, holder: Ref, field: u32) -> u16 {
    let kind = m.read_ref(m.bytes_of(holder) + HOLDER_KIND);
    u16::from(m.read8(m.bytes_of(kind) + field))
}

/// Original: MAJIK+0x2DF97 (33E6:2237), entered by far call, from 41 sites.
///
/// How far something moves in a turn: its kind's pace, adjusted by whatever is
/// affecting it, and never less than 1 -- or less than 2 for the hero, who is
/// never slowed to a crawl the way anything else can be.
///
/// Read as pace because of that floor and because the callers are the movement
/// paths; the arithmetic is certain, the name is the reading of it.
pub fn pace_after_effects_abi(m: &mut dyn Machine) {
    let holder = m.ref_arg(0);
    let base = kind_trait(m, holder, KIND_PACE);
    let paced = total_effects_of(m, holder, EFFECT_PACE, base);

    let hero = m.read_ref(m.image(HERO));
    let answer = if hero == holder && paced < 2 {
        2
    } else if paced > 0 {
        paced
    } else {
        1
    };
    m.set_reg(Reg::Ax, answer as u16);
}

/// Original: MAJIK+0x34F95 (3D09:0005), entered by far call, from 3 sites.
///
/// How hard something is to notice: its kind's stealth, adjusted by whatever is
/// affecting it, and floored nowhere -- unlike pace, this one may reach zero.
///
/// Read as stealth because its one measured caller takes `100 - answer` as the
/// chance of a roll succeeding, and only after checking that the two are within
/// twelve squares of each other on both axes.
pub fn stealth_after_effects_abi(m: &mut dyn Machine) {
    let holder = m.ref_arg(0);
    let base = kind_trait(m, holder, KIND_STEALTH);
    let hidden = total_effects_of(m, holder, EFFECT_STEALTH, base);
    m.set_reg(Reg::Ax, hidden as u16);
}

/// Bit of the creature flags byte (offset 0x2D) marking the creature whose
/// moves the turn loop banks rather than deciding for it: the decision-maker
/// at MAJIK+0x1182F declines any creature carrying it before doing anything
/// else.
const MOVES_BANKED: u8 = 2;
/// Where a creature keeps what it has fixed on, as a far pointer; empty means
/// it has yet to notice anything.
const CREATURE_QUARRY: u32 = 0x10;
/// The turn credit a banked creature accumulates instead of acting.
const STORED_MOVES: u32 = 0x24;
/// MAJIK+0x04C8B, at its true segment split: sizes up the distance to the hero
/// and decides whether this creature fixes on them. Run whenever the creature
/// has no quarry, and unconditionally for a banked one.
const SENSE_HERO_BLOCK: u32 = 0x0_41D0;
const SENSE_HERO_OFFSET: u16 = 0x0ABB;
/// MAJIK+0x1182F (1758:23AF), the creature's own decision-making. It contains
/// a jump table, so it must be entered at its true segment split -- a rebased
/// CS would send the switch into the weeds.
const DECIDE_BLOCK: u32 = 0x0_F480;
const DECIDE_OFFSET: u16 = 0x23AF;
/// Where the pace query sits, reached through the machine like every callee.
const PACE_AFTER_EFFECTS: u32 = 0x2_DF97;

/// Original: MAJIK+0x055F9 (0C2D:1429), entered by far call, from 1 site.
///
/// One creature's turn, as the turn loop hands them out.
///
/// A creature whose moves are banked does not act here: the hero-distance
/// check still runs, its pace for the turn is added to its stored moves, and
/// the answer is nought. Anything else decides for itself -- after the same
/// hero-distance check if it has no quarry yet -- and its decision is the
/// answer.
pub fn creature_turn_abi(m: &mut dyn Machine) {
    let creature = m.ref_arg(0);
    let at = m.bytes_of(creature);
    let raw = creature.raw();
    let arguments = [raw as u16, (raw >> 16) as u16];

    if m.read8(at + CREATURE_FLAGS) & MOVES_BANKED != 0 {
        let sense = m.ref_within(SENSE_HERO_BLOCK, SENSE_HERO_OFFSET);
        m.call_with(sense, &arguments);
        let target = m.ref_at(m.image(PACE_AFTER_EFFECTS));
        let pace = m.call_with(target, &arguments);
        let banked = m.read16(at + STORED_MOVES).wrapping_add(pace);
        m.write16(at + STORED_MOVES, banked);
        // Nine instructions to the branch, fifteen through both calls and the
        // banking, four out. Declared after the calls: a nested ported call
        // consumes any price declared before it.
        m.set_cost(9 + 15 + 4);
        return m.set_reg(Reg::Ax, 0);
    }

    // The same nine in, four to test the quarry, seven through the decision
    // and out -- plus the six around the sense call when it happens.
    let mut cost: u64 = 9 + 4 + 7 + 4;
    if m.read_ref(at + CREATURE_QUARRY).is_null() {
        let sense = m.ref_within(SENSE_HERO_BLOCK, SENSE_HERO_OFFSET);
        m.call_with(sense, &arguments);
        cost += 6;
    }
    let decide = m.ref_within(DECIDE_BLOCK, DECIDE_OFFSET);
    let answer = m.call_with(decide, &arguments);
    m.set_cost(cost);
    m.set_reg(Reg::Ax, answer);
}

/// The bestiary: the creature factory's own data block (segment 4DE5). At
/// `KIND_POINTERS` sit twelve-byte entries, one per creature kind, each
/// opening with a far pointer to that kind's variant templates, fifty bytes
/// apiece; the eight `GRANT_TABLES` follow, sixteen six-byte entries each,
/// one table per flag word of a template.
const BESTIARY_BLOCK: u32 = 0x4_5D50;
const KIND_POINTERS: u16 = 0x3144;
const KIND_POINTER_STRIDE: u16 = 0xC;
const TEMPLATE_STRIDE: u16 = 0x32;
const GRANT_TABLES: [u16; 8] = [
    0x3252, 0x32B2, 0x3312, 0x3372, 0x33D2, 0x3432, 0x3492, 0x34F2,
];
const GRANT_ENTRY_STRIDE: u16 = 6;
const GRANT_BITS: u16 = 16;

/// A template's fields, as the factory reads them. The trailing word carries
/// three things at once: its top nibble is the creature's rank, bits ten and
/// eleven how many extra copies spawn together, and its low six bits are the
/// eighth grant-flag word. The traits word likewise doubles: bit 0 scales
/// stats with level, bit 2 grants equipment, and its bits eleven up (bar
/// twelve) are the seventh grant-flag word.
const TPL_NUMBERS: u32 = 0x4;
const TPL_HIT_COUNT: u32 = 0x8;
const TPL_HIT_FACES: u32 = 0xA;
const TPL_HIT_BASE: u32 = 0xC;
const TPL_EXPERIENCE: u32 = 0xE;
const TPL_GLYPH: u32 = 0x12;
const TPL_ARMOUR: u32 = 0x13;
const TPL_SHIELD: u32 = 0x14;
const TPL_LEVEL: u32 = 0x15;
const TPL_PACE: u32 = 0x16;
const TPL_STAT_FIRST: u32 = 0x17;
const TPL_STAT_SECOND: u32 = 0x19;
const TPL_STAT_THIRD: u32 = 0x1B;
const TPL_STAT_FOURTH: u32 = 0x18;
const TPL_STAT_FIFTH: u32 = 0x1A;
const TPL_STAT_SIXTH: u32 = 0x1C;
const TPL_STAT_SEVENTH: u32 = 0x1D;
const TPL_STAT_EIGHTH: u32 = 0x1E;
const TPL_STEALTH_BASE: u32 = 0x20;
const TPL_STAT_NINTH: u32 = 0x1F;
const TPL_MODES: u32 = 0x21;
const TPL_GRANTS: u32 = 0x22;
const TPL_TRAITS: u32 = 0x2E;
const TPL_FLAGS: u32 = 0x30;
const TRAIT_LEVELLED: u16 = 1;
const TRAIT_EQUIPPED: u16 = 4;
const FLAG_EXTRAS_MASK: u16 = 0xC00;
const FLAG_EXTRAS_SHIFT: u16 = 10;
const FLAG_RANK_MASK: u16 = 0xF000;
const FLAG_RANK_SHIFT: u16 = 12;
/// The mode bit cleared off every fresh creature, and the state bits levels
/// and grant loops may set.
const MODE_CLEARED: u8 = 0x04;
const STATE_AT_SIXTEEN: u8 = 0x40;
const STATE_GRANT_HIGH: u8 = 0x20;
const STATE_GRANT_LOW: u8 = 0x08;

/// The fresh creature's fields the factory fills.
const CREATURE_KIND_INDEX: u32 = 0x27;
const CREATURE_VARIANT: u32 = 0x26;
const CREATURE_GLYPH: u32 = 0x2E;
const CREATURE_RANK: u32 = 0x2F;
const CREATURE_LEVEL: u32 = 0x28;
const CREATURE_ARMOUR: u32 = 0x29;
const CREATURE_SHIELD: u32 = 0x2A;
const CREATURE_MODES2: u32 = 0x30;
/// And its kind record's, the fifty-odd bytes hanging at `HOLDER_KIND`.
const KIND_HITS: u32 = 0xE;
const KIND_HITS_MOST: u32 = 0x10;
const KIND_EXPERIENCE: u32 = 0x14;
const KIND_PACE_NOW: u32 = 0x18;
const KIND_MORALE: u32 = 0x12;
const KIND_MORALE_MOST: u32 = 0x13;
/// The six working stats sit at 6..=0xB and are copied down to 0..=5; three
/// more sit past them, and one before.
const KIND_STAT_BASE: u32 = 6;
const KIND_STAT_COPY: u32 = 0;
const KIND_STATS: u32 = 6;
const KIND_STAT_SEVENTH: u32 = 0xC;
const KIND_STAT_EIGHTH: u32 = 0xD;
const KIND_STAT_NINTH: u32 = 0x1B;

/// Level bounds and derivations.
const LEVEL_MOST: i16 = 0x1E;
const KINDS_ROLLED: u16 = 0x16;
const LEVEL_PER_PLAYER: i16 = 3;
const LEVEL_TENTH: i16 = 10;
const LEVEL_FIFTH: i16 = 5;
const HIT_QUARTER: i16 = 4;
const LEVEL_ROLL_FACES: u16 = 4;
const LEVEL_ROLL_FACES_B: u16 = 5;
/// The wandering rank rolls, and the two ranks that roll instead of copying.
const RANK_WANDERS: u8 = 0xA;
const RANK_ROLLED: u8 = 9;
const WANDER_FACES: u16 = 3;
const WANDER_SPLIT_FACES: u16 = 0xA;
const WANDER_SPLIT_AT: i16 = 6;
const WANDER_HIGH_RANK: u8 = 6;
/// The numbered-effect kind hung on a fresh creature, and the three
/// level-threshold effects with their thresholds.
const NUMBERED_EFFECT: u16 = 0x1C;
const EFFECT_PAST_TEN: u16 = 0x50;
const EFFECT_PAST_TWENTY: u16 = 0x41;
const EFFECT_PAST_TWENTYFIVE: u16 = 9;
const PAST_TEN: u8 = 0xA;
const PAST_SIXTEEN: u8 = 0x10;
const PAST_TWENTY: u8 = 0x14;
const PAST_TWENTYFIVE: u8 = 0x19;
/// Experience grows by this per level for the levelled kinds.
const EXPERIENCE_PER_LEVEL: u16 = 0xFA;
/// The player-level bands that decide a levelled hero-kind's pace.
const PACE_BAND_COPIED: i16 = 0x14;
const PACE_BAND_MIDDLE: i16 = 0x32;
const PACE_BAND_HIGH: i16 = 0x46;
const PACE_MIDDLE_FACES: u16 = 3;
const PACE_MIDDLE_EXTRA: u8 = 3;
const PACE_HIGH_FACES: u16 = 2;
const PACE_HIGH_EXTRA: u8 = 2;
/// The morale pool: four-sided dice, one per level, on a base of four.
const MORALE_BASE: u16 = 4;
const MORALE_FACES: u16 = 4;
/// Grant loop seven starts at bit eleven and skips bit twelve; loop eight
/// stops after bit five. Two grant bits set state instead of granting.
const GRANTS7_FIRST_BIT: u16 = 0xB;
const GRANTS7_SKIPPED_BIT: u16 = 0xC;
const GRANTS8_BITS: u16 = 6;
const GRANT3_HIGH_BIT: u16 = 3;
const GRANT3_LOW_BIT: u16 = 4;
const GRANT4_STATE_BIT: u16 = 0xC;

/// What the factory calls that is still emulated, each at its true split:
/// the shell maker that answers a blank creature with its kind record hung
/// on, the equipment-array maker, the outfitter that fills it, and the
/// granter run once per set flag bit.
const MAKE_SHELL_BLOCK: u32 = 0x3_37F0;
const MAKE_SHELL_OFFSET: u16 = 0x00D1;
const MAKE_SLOTS_BLOCK: u32 = 0x3_37F0;
const MAKE_SLOTS_OFFSET: u16 = 0x0424;
const OUTFIT_BLOCK: u32 = 0x0_F480;
const OUTFIT_OFFSET: u16 = 0x2962;
const GRANT_BLOCK: u32 = 0x0_F480;
const GRANT_OFFSET: u16 = 0x042B;
/// And what it calls that is ported, reached through the machine like
/// everything else.
const ROLL_DIE_AT: u32 = 0x0_7A53;
const ROLL_POOL_AT: u32 = 0x0_5923;
const COUNT_KIND_ENTRIES_AT: u32 = 0x0_FA7F;
const COUNT_NUMBERED_AT: u32 = 0x0_FAD1;
const LINK_EFFECT_AT: u32 = 0x0_66F1;

/// Original: MAJIK+0x1009D (1758:0C1D), entered by far call, from 10 sites.
///
/// The creature factory: make a creature -- or a band of them, when the
/// template asks for extra copies -- and answer the first one made.
///
/// Every negative argument is filled in by rolling and written back to the
/// caller's slot: the level from the player's (a third of it plus one,
/// capped at thirty), the kind from a d22, the variant from however many the
/// kind offers at that level -- and none offered returns nothing at all. The
/// chosen effect number rolls once and is reused by every extra copy.
///
/// Each copy gets a blank shell from the shell maker, is chained to the
/// first, and is filled from the template: rank (two ranks roll theirs),
/// hit dice, armour, pace, stats -- scaled by level for the levelled kinds,
/// copied straight otherwise -- morale, equipment when the traits ask, and
/// one granted effect per set bit across the eight grant-flag words.
pub fn make_creatures_abi(m: &mut dyn Machine) {
    // The cost ledger. Ten instructions reach the level test.
    let mut cost: u64 = 10;

    // A level below one derives from the player's; either way it is capped.
    let mut level = signed(m.arg16(3));
    if level < 1 {
        cost += 8;
        level = signed(m.read16(m.image(PLAYER_LEVEL))) / LEVEL_PER_PLAYER + 1;
    } else {
        cost += 1;
    }
    m.write_arg16(3, level as u16);
    cost += 3;
    if level > LEVEL_MOST {
        cost += 2;
        level = LEVEL_MOST;
    } else {
        cost += 1;
    }
    m.write_arg16(3, level as u16);

    // A negative kind rolls one of the twenty-two.
    cost += 3;
    let mut kind = signed(m.arg16(0));
    if kind < 0 {
        cost += 6;
        kind = call_at(m, ROLL_DIE_AT, &[KINDS_ROLLED]) as i16 - 1;
        m.write_arg16(0, kind as u16);
    }

    // The kind's template array, and a variant within it -- rolled from the
    // count within rank when the caller left it negative, with none at all
    // answering nothing.
    cost += 9;
    let templates = m.read_ref(
        m.image(BESTIARY_BLOCK)
            + u32::from(
                KIND_POINTERS.wrapping_add((kind as u16).wrapping_mul(KIND_POINTER_STRIDE)),
            ),
    );
    let mut variant = signed(m.arg16(1));
    if variant < 0 {
        cost += 9;
        let offered = call_at(m, COUNT_KIND_ENTRIES_AT, &[kind as u16, level as u16]);
        if offered == 0 {
            cost += 3 + 6;
            m.set_cost(cost);
            return m.set_ref_result(m.null_ref());
        }
        cost += 6;
        variant = call_at(m, ROLL_DIE_AT, &[offered]) as i16 - 1;
        m.write_arg16(1, variant as u16);
    }

    // Twenty instructions fetch the template, zero the chain heads, read how
    // many extra copies spawn, and hop to the loop test.
    cost += 20;
    let template = m.ref_plus(templates, (variant as u16).wrapping_mul(TEMPLATE_STRIDE));
    let tat = m.bytes_of(template);
    let tpl_flags = m.read16(tat + TPL_FLAGS);
    let mut extras = signed((tpl_flags & FLAG_EXTRAS_MASK) >> FLAG_EXTRAS_SHIFT);
    let mut first = m.null_ref();

    loop {
        // The loop test: two instructions out, three around again.
        if extras < 0 {
            cost += 2 + 2 + 6;
            break;
        }
        cost += 3;
        extras -= 1;

        // A blank shell, chained to the first -- the first zeroes its own
        // links and holder words, a later copy is threaded in right after
        // the first, its forward neighbour's back-link written without a
        // null test exactly as the original writes it.
        cost += 6;
        let shell = m.ref_within(MAKE_SHELL_BLOCK, MAKE_SHELL_OFFSET);
        m.call_with(shell, &[]);
        let fresh = m.ref_in(Reg::Dx, Reg::Ax);
        let fat = m.bytes_of(fresh);
        if first.is_null() {
            cost += 10;
            first = fresh;
            m.write16(fat + RECORD_TAG, 0);
            m.write16(fat + RECORD_FLAGS, 0);
            m.write_ref(fat + RECORD_NEXT, m.null_ref());
            m.write_ref(fat + RECORD_PREVIOUS, m.null_ref());
        } else {
            cost += 19;
            let neighbour = m.read_ref(m.bytes_of(first));
            m.write_ref(fat, neighbour);
            m.write_ref(fat + RECORD_PREVIOUS, first);
            m.write_ref(m.bytes_of(neighbour) + RECORD_PREVIOUS, fresh);
            m.write_ref(m.bytes_of(first), fresh);
        }

        // Twenty-five instructions copy the plain fields and reach the rank
        // test.
        cost += 25;
        let modes = m.read8(tat + TPL_MODES) & !MODE_CLEARED;
        m.write8(fat + CREATURE_MODES2, modes);
        m.write_ref(fat + HOLDER_EFFECTS, m.null_ref());
        m.write8(fat + CREATURE_KIND_INDEX, kind as u8);
        m.write8(fat + CREATURE_VARIANT, variant as u8);
        m.write_ref(fat + CREATURE_QUARRY, m.null_ref());
        m.write8(fat + CREATURE_GLYPH, m.read8(tat + TPL_GLYPH));

        let rank = ((tpl_flags & FLAG_RANK_MASK) >> FLAG_RANK_SHIFT) as u8;
        if rank == RANK_WANDERS {
            // The first roll is kept only in a dead slot; the second decides
            // between the two wandering ranks. Twelve instructions to the
            // split, three either side of it.
            cost += 12 + 3;
            call_at(m, ROLL_DIE_AT, &[WANDER_FACES]);
            let split = call_at(m, ROLL_DIE_AT, &[WANDER_SPLIT_FACES]);
            let wander = if signed(split) < WANDER_SPLIT_AT {
                0
            } else {
                WANDER_HIGH_RANK
            };
            m.write8(fat + CREATURE_RANK, wander);
        } else if rank == RANK_ROLLED {
            cost += 2 + 7;
            let rolled = call_at(m, ROLL_DIE_AT, &[u16::from(RANK_ROLLED)]);
            m.write8(fat + CREATURE_RANK, (rolled as u8).wrapping_add(0xFF));
        } else {
            cost += 2 + 4;
            m.write8(fat + CREATURE_RANK, rank);
        }

        // A template with an effect list hangs a numbered effect on the
        // creature, its number rolled once from what the level offers.
        cost += 4;
        let f = fresh.raw();
        if !m.read_ref(tat + TPL_NUMBERS).is_null() {
            cost += 2;
            let mut number = signed(m.arg16(2));
            if number < 0 {
                cost += 9;
                let t = template.raw();
                let offered = call_at(
                    m,
                    COUNT_NUMBERED_AT,
                    &[t as u16, (t >> 16) as u16, level as u16],
                );
                if offered == 0 {
                    cost += 3;
                    number = 0;
                } else {
                    cost += 5;
                    number = call_at(m, ROLL_DIE_AT, &[offered]) as i16 - 1;
                }
                m.write_arg16(2, number as u16);
            }
            cost += 11;
            call_at(
                m,
                LINK_EFFECT_AT,
                &[
                    f as u16,
                    (f >> 16) as u16,
                    NUMBERED_EFFECT,
                    0,
                    number as u16,
                    0,
                    0,
                ],
            );
        }

        // The stats, by whether this kind levels.
        cost += 4;
        let traits = m.read16(tat + TPL_TRAITS);
        let kat = m.bytes_of(m.read_ref(fat + HOLDER_KIND));
        if traits & TRAIT_LEVELLED != 0 {
            // The creature's own level: rolled around the asked one for the
            // ordinary kinds, exactly it for kind nought; capped either way.
            cost += 3;
            let mut own = if kind as u8 != 0 {
                cost += 9;
                (call_at(m, ROLL_DIE_AT, &[LEVEL_ROLL_FACES]) as u8)
                    .wrapping_add(level as u8)
                    .wrapping_add(0xFF)
            } else {
                cost += 3;
                level as u8
            };
            cost += 3 + 2;
            if own > LEVEL_MOST as u8 {
                own = LEVEL_MOST as u8;
            }
            cost += 2;
            m.write8(fat + CREATURE_LEVEL, own);

            // Armour and shield: the template's, plus a quarter of itself
            // per ten levels -- the original's exact idiv-and-mul shape.
            cost += 21 + 21;
            let tenth = signed(u16::from(own)) / LEVEL_TENTH;
            for (from, into) in [(TPL_ARMOUR, CREATURE_ARMOUR), (TPL_SHIELD, CREATURE_SHIELD)] {
                let base = u16::from(m.read8(tat + from));
                let grown = base.wrapping_mul(tenth as u16);
                let quarter = (i32::from(grown as i16) / i32::from(HIT_QUARTER)) as i16;
                m.write8(
                    fat + into,
                    (quarter as u8).wrapping_add(m.read8(tat + from)),
                );
            }

            // Hits: the pool, with one extra die per ten levels.
            cost += 18;
            let dice = m.read16(tat + TPL_HIT_COUNT).wrapping_add(tenth as u16);
            let base = m.read16(tat + TPL_HIT_BASE);
            let faces = m.read16(tat + TPL_HIT_FACES);
            let hits = call_at(m, ROLL_POOL_AT, &[base, dice, faces]);
            cost += 19;
            m.write16(kat + KIND_HITS, hits);
            m.write16(kat + KIND_HITS_MOST, m.read16(kat + KIND_HITS));
            let experience = m.read_ref(tat + TPL_EXPERIENCE).raw();
            m.write16(kat + KIND_EXPERIENCE, experience as u16);
            m.write16(kat + KIND_EXPERIENCE + 2, (experience >> 16) as u16);

            if kind as u8 != 0 {
                // Pace falls by one per ten levels, floored at one.
                cost += 16;
                let paced = signed(u16::from(m.read8(tat + TPL_PACE))) - tenth;
                cost += if paced < 1 { 2 } else { 1 };
                let pace = if paced < 1 { 1 } else { paced as u8 };
                cost += 4;
                m.write8(kat + KIND_PACE, pace);
            } else {
                // Kind nought is the hero's own: experience grows with
                // level, thresholds add effects and state, and pace comes
                // from the player's level band.
                cost += 27;
                let grown = experience.wrapping_add(i32::from(
                    u16::from(own).wrapping_mul(EXPERIENCE_PER_LEVEL) as i16,
                ) as u32);
                m.write16(kat + KIND_EXPERIENCE, grown as u16);
                m.write16(kat + KIND_EXPERIENCE + 2, (grown >> 16) as u16);

                if own > PAST_TEN {
                    cost += 14;
                    call_at(
                        m,
                        LINK_EFFECT_AT,
                        &[
                            f as u16,
                            (f >> 16) as u16,
                            EFFECT_PAST_TEN,
                            0,
                            u16::from(own),
                            0,
                            0,
                        ],
                    );
                }
                cost += 3;
                if own > PAST_SIXTEEN {
                    cost += 1;
                    let state = m.read8(fat + RECORD_STATE);
                    m.write8(fat + RECORD_STATE, state | STATE_AT_SIXTEEN);
                }
                cost += 3;
                if own > PAST_TWENTY {
                    cost += 14;
                    call_at(
                        m,
                        LINK_EFFECT_AT,
                        &[
                            f as u16,
                            (f >> 16) as u16,
                            EFFECT_PAST_TWENTY,
                            0,
                            u16::from(own),
                            0,
                            0,
                        ],
                    );
                }
                cost += 3;
                if own > PAST_TWENTYFIVE {
                    cost += 14;
                    call_at(
                        m,
                        LINK_EFFECT_AT,
                        &[
                            f as u16,
                            (f >> 16) as u16,
                            EFFECT_PAST_TWENTYFIVE,
                            0,
                            u16::from(own),
                            0,
                            0,
                        ],
                    );
                }

                cost += 4;
                let player = signed(m.read16(m.image(PLAYER_LEVEL)));
                let pace = if player < PACE_BAND_COPIED {
                    cost += 6;
                    m.read8(tat + TPL_PACE)
                } else {
                    cost += 4;
                    if player < PACE_BAND_MIDDLE {
                        cost += 9;
                        (call_at(m, ROLL_DIE_AT, &[PACE_MIDDLE_FACES]) as u8)
                            .wrapping_add(PACE_MIDDLE_EXTRA)
                    } else {
                        cost += 4;
                        if player < PACE_BAND_HIGH {
                            cost += 9;
                            (call_at(m, ROLL_DIE_AT, &[PACE_HIGH_FACES]) as u8)
                                .wrapping_add(PACE_HIGH_EXTRA)
                        } else {
                            cost += 7;
                            call_at(m, ROLL_DIE_AT, &[PACE_HIGH_FACES]) as u8
                        }
                    }
                };
                m.write8(kat + KIND_PACE, pace);
            }

            // Pace now starts full; stealth and the nine stats follow, six
            // of them growing by a fifth of the level, three by all of it.
            cost += 6 + 6 + 5 + 90 + 6 + 15 + 1;
            m.write8(kat + KIND_PACE_NOW, m.read8(kat + KIND_PACE));
            m.write8(
                kat + KIND_STEALTH,
                m.read8(tat + TPL_STEALTH_BASE).wrapping_add(own),
            );
            m.write8(kat + KIND_STAT_NINTH, m.read8(tat + TPL_STAT_NINTH));
            let fifth = (signed(u16::from(own)) / LEVEL_FIFTH) as u8;
            for (from, into) in [
                (TPL_STAT_FIRST, KIND_STAT_BASE),
                (TPL_STAT_SECOND, KIND_STAT_BASE + 1),
                (TPL_STAT_THIRD, KIND_STAT_BASE + 2),
                (TPL_STAT_FOURTH, KIND_STAT_BASE + 3),
                (TPL_STAT_FIFTH, KIND_STAT_BASE + 4),
                (TPL_STAT_SIXTH, KIND_STAT_BASE + 5),
            ] {
                m.write8(kat + into, m.read8(tat + from).wrapping_add(fifth));
            }
            m.write8(
                kat + KIND_STAT_SEVENTH,
                m.read8(tat + TPL_STAT_SEVENTH).wrapping_add(own),
            );
            m.write8(
                kat + KIND_STAT_EIGHTH,
                m.read8(tat + TPL_STAT_EIGHTH).wrapping_add(fifth),
            );
        } else {
            // The unlevelled kinds: one roll widens the template's level,
            // everything else copies straight across. A fixed one hundred
            // and six instructions, the level clamp costing two either way.
            cost += 1 + 106;
            let mut own = (call_at(m, ROLL_DIE_AT, &[LEVEL_ROLL_FACES_B]) as u8)
                .wrapping_add(m.read8(tat + TPL_LEVEL))
                .wrapping_add(0xFF);
            if own > LEVEL_MOST as u8 {
                own = LEVEL_MOST as u8;
            }
            m.write8(fat + CREATURE_LEVEL, own);
            m.write8(fat + CREATURE_ARMOUR, m.read8(tat + TPL_ARMOUR));
            m.write8(fat + CREATURE_SHIELD, m.read8(tat + TPL_SHIELD));
            let base = m.read16(tat + TPL_HIT_BASE);
            let dice = m.read16(tat + TPL_HIT_COUNT);
            let faces = m.read16(tat + TPL_HIT_FACES);
            let hits = call_at(m, ROLL_POOL_AT, &[base, dice, faces]);
            m.write16(kat + KIND_HITS, hits);
            m.write16(kat + KIND_HITS_MOST, m.read16(kat + KIND_HITS));
            let experience = m.read_ref(tat + TPL_EXPERIENCE).raw();
            m.write16(kat + KIND_EXPERIENCE, experience as u16);
            m.write16(kat + KIND_EXPERIENCE + 2, (experience >> 16) as u16);
            m.write8(kat + KIND_PACE, m.read8(tat + TPL_PACE));
            m.write8(kat + KIND_PACE_NOW, m.read8(kat + KIND_PACE));
            m.write8(kat + KIND_STEALTH, m.read8(tat + TPL_STEALTH_BASE));
            m.write8(kat + KIND_STAT_NINTH, m.read8(tat + TPL_STAT_NINTH));
            for (from, into) in [
                (TPL_STAT_FIRST, KIND_STAT_BASE),
                (TPL_STAT_SECOND, KIND_STAT_BASE + 1),
                (TPL_STAT_THIRD, KIND_STAT_BASE + 2),
                (TPL_STAT_FOURTH, KIND_STAT_BASE + 3),
                (TPL_STAT_FIFTH, KIND_STAT_BASE + 4),
                (TPL_STAT_SIXTH, KIND_STAT_BASE + 5),
                (TPL_STAT_SEVENTH, KIND_STAT_SEVENTH),
                (TPL_STAT_EIGHTH, KIND_STAT_EIGHTH),
            ] {
                m.write8(kat + into, m.read8(tat + from));
            }
        }

        // The six working stats copy down to the front of the kind record,
        // and morale rolls one four-sided die per asked level on a base of
        // four -- the asked level, not the creature's own.
        cost += 36 + 15;
        for stat in 0..KIND_STATS {
            m.write8(
                kat + KIND_STAT_COPY + stat,
                m.read8(kat + KIND_STAT_BASE + stat),
            );
        }
        let asked = m.arg16(3);
        let morale = call_at(m, ROLL_POOL_AT, &[MORALE_BASE, asked, MORALE_FACES]);
        m.write8(kat + KIND_MORALE, morale as u8);
        m.write8(kat + KIND_MORALE_MOST, m.read8(kat + KIND_MORALE));

        // Equipment, when the traits ask: an empty slot array is made and
        // the outfitter fills it.
        cost += 3;
        if traits & TRAIT_EQUIPPED != 0 {
            cost += 9;
            let slots = m.ref_within(MAKE_SLOTS_BLOCK, MAKE_SLOTS_OFFSET);
            m.call_with(slots, &[]);
            let made = m.ref_in(Reg::Dx, Reg::Ax);
            m.write_ref(fat + HOLDER_SLOTS, made);
            let outfit = m.ref_within(OUTFIT_BLOCK, OUTFIT_OFFSET);
            m.call_with(outfit, &[f as u16, (f >> 16) as u16, m.arg16(3)]);
        }

        // The eight grant loops: sixteen bits a word, one granted effect per
        // set bit, at the creature's own level. Loop three's bits three and
        // four and loop four's bit twelve set state instead; loop seven
        // starts at bit eleven and skips twelve; loop eight stops after
        // five. The ledger prices every tested bit and every taken branch.
        let own_level = u16::from(m.read8(fat + CREATURE_LEVEL));
        for (table, grants) in GRANT_TABLES.iter().enumerate() {
            let word = m.read16(tat + TPL_GRANTS + (table as u32) * 2);
            let (first_bit, last_bit) = match table {
                6 => (GRANTS7_FIRST_BIT, GRANT_BITS),
                7 => (0, GRANTS8_BITS),
                _ => (0, GRANT_BITS),
            };
            cost += 5;
            for bit in first_bit..last_bit {
                cost += 4;
                if table == 6 {
                    cost += 2;
                    if bit == GRANTS7_SKIPPED_BIT {
                        continue;
                    }
                }
                cost += 3;
                if word & (1 << bit) == 0 {
                    continue;
                }
                match (table, bit) {
                    (2, GRANT3_HIGH_BIT) => {
                        cost += 5;
                        let state = m.read8(fat + RECORD_STATE);
                        m.write8(fat + RECORD_STATE, state | STATE_AT_SIXTEEN);
                    }
                    (2, GRANT3_LOW_BIT) => {
                        cost += 7;
                        let state = m.read8(fat + RECORD_STATE);
                        m.write8(fat + RECORD_STATE, state | STATE_GRANT_HIGH);
                    }
                    (3, GRANT4_STATE_BIT) => {
                        cost += 4;
                        let state = m.read8(fat + RECORD_STATE);
                        m.write8(fat + RECORD_STATE, state | STATE_GRANT_LOW);
                    }
                    (2, _) => {
                        cost += 4 + 17;
                        grant(m, fresh, *grants, bit, own_level);
                    }
                    (3, _) => {
                        cost += 2 + 17 + 1;
                        grant(m, fresh, *grants, bit, own_level);
                    }
                    _ => {
                        cost += 17;
                        grant(m, fresh, *grants, bit, own_level);
                    }
                }
            }
        }
        cost += 1;
    }

    m.set_cost(cost);
    m.set_ref_result(first);
}

/// One granted effect: the emulated granter, handed the creature, the
/// six-byte grant entry -- spelled in the bestiary's own segment, as the
/// original spells it -- and a level.
fn grant(m: &mut dyn Machine, creature: Ref, table: u16, bit: u16, level: u16) {
    let entry = m.ref_within(
        BESTIARY_BLOCK,
        table.wrapping_add(bit.wrapping_mul(GRANT_ENTRY_STRIDE)),
    );
    let e = entry.raw();
    let c = creature.raw();
    let target = m.ref_within(GRANT_BLOCK, GRANT_OFFSET);
    m.call_with(
        target,
        &[
            c as u16,
            (c >> 16) as u16,
            e as u16,
            (e >> 16) as u16,
            level,
        ],
    );
}

/// How many creatures stock a fresh level: twice the level plus eight,
/// capped at thirty -- at twenty when the map builder marked the level (the
/// word at 48AF:0046, which mapgen zeroes at MAJIK+0x09E8A and sets at
/// MAJIK+0x0A68D on a d40 under four past level ten).
const STOCK_BASE: i16 = 8;
const STOCK_MOST: i16 = 0x1E;
const STOCK_MOST_MARKED: i16 = 0x14;
const MARKED_LEVEL: u32 = 0x4_0A36;
/// A one-kind level's opening roll refuses these two of the twenty-two.
const KIND_REFUSED_FIRST: i16 = 1;
const KIND_REFUSED_SECOND: i16 = 0x11;
/// A fresh spawn wakes on a d20 under eleven and sleeps otherwise; a band
/// follower wakes only under seven. The modes are set_record_state's first
/// two: hunting and asleep (map.rs reads the same pair off the flags byte).
const WAKE_ROLL_FACES: u16 = 0x14;
const WAKES_UNDER: i16 = 0xB;
const FOLLOWER_WAKES_UNDER: i16 = 7;
const MODE_HUNTING: u16 = 1;
const MODE_ASLEEP: u16 = 2;
/// Bands appear past level thirty: a spawn whose own level beats half the
/// excess leads up to ten followers, and a follower's level is shaved by a
/// quarter (plus one) on a d10 under five -- the shave sticking for the rest
/// of the band.
const BANDS_PAST: i16 = 0x1E;
const BAND_MOST: i16 = 0xA;
const FOLLOWER_SHAVE_FACES: u16 = 0xA;
const FOLLOWER_SHAVED_UNDER: i16 = 5;
const FOLLOWER_SHAVE: i16 = 4;
/// Stored moves start a d10 plus one past the clock.
const STORED_MOVES_FACES: u16 = 0xA;
/// The factory rolls what a negative argument leaves open.
const LEFT_TO_ROLL: u16 = 0xFFFF;
/// What the spawner calls that is ported -- the factory above, the state
/// setter, the placer and the settler in map.rs -- and what is still
/// emulated, each at its true segment split: the leader marker (1758:0539)
/// that hangs a leadership record on a creature, and the hoard dropper
/// (1511:172C) that scatters treasure at the leader's square.
const MAKE_CREATURES_AT: u32 = 0x1_009D;
const SET_MODE_AT: u32 = 0x3_3709;
const PLACE_CREATURE_AT: u32 = 0x0_CEC3;
const SETTLE_AT: u32 = 0x0_FB23;
const MARK_LEADER_BLOCK: u32 = 0x0_F480;
const MARK_LEADER_OFFSET: u16 = 0x0539;
const DROP_HOARD_BLOCK: u32 = 0x0_D010;
const DROP_HOARD_OFFSET: u16 = 0x172C;

/// Original: MAJIK+0x0FD1E (1758:089E), entered by far call, from 1 site.
///
/// Stock a fresh level with creatures.
///
/// Twice the level plus eight spawn, at most thirty (twenty on a marked
/// level). The caller asks for a one-kind level -- the kind rolled once up
/// front, refusing two -- or a mixed one, rolling per spawn; nothing else is
/// ever passed, and any other flag would have the original read a kind it
/// never wrote. Each spawn rolls a variant within a third of the level plus
/// one, wakes on a d20 under eleven, and lands on a random free square. A
/// make that answers nothing retries the slot.
///
/// Past level thirty a spawn whose level beats half the excess leads a band:
/// it is woken, marked, and followed by up to ten more of its kind at its
/// level, each settling onto a square by the leader -- and the last follower
/// drops a hoard there, a third of the leader's level plus one pieces. A
/// follower's failed make abandons the band and retries the slot.
///
/// Every creature made -- with whatever copies its template chained to it --
/// is pushed onto the head of the alive list, its stored moves seeded a d10
/// plus one past the clock.
pub fn spawn_level_creatures_abi(m: &mut dyn Machine) {
    let level = signed(m.arg16(0));
    let one_kind = m.arg16(1);

    // The instruction ledger, kept to the listing's regions and declared
    // once at the end: a nested ported call consumes any earlier price.
    // Twenty-five instructions reach the stock clamp.
    let mut cost: u64 = 25;
    let mut stock = level.wrapping_mul(2).wrapping_add(STOCK_BASE);
    if stock > STOCK_MOST {
        cost += 3;
        stock = STOCK_MOST;
    } else {
        cost += 2;
    }
    cost += 4;
    if m.read16(m.image(MARKED_LEVEL)) != 0 {
        if stock > STOCK_MOST_MARKED {
            cost += 5;
            stock = STOCK_MOST_MARKED;
        } else {
            cost += 4;
        }
    }

    cost += 4;
    let mut kind: i16 = 0;
    if one_kind == 1 {
        loop {
            kind = signed(call_at(m, ROLL_DIE_AT, &[KINDS_ROLLED])) - 1;
            // A refused first kind bails at the first test; the second and
            // an accepted kind both run through both.
            if kind == KIND_REFUSED_FIRST {
                cost += 8;
            } else if kind == KIND_REFUSED_SECOND {
                cost += 10;
            } else {
                cost += 10;
                break;
            }
        }
    }
    cost += 2;

    // The two coordinate words the settler and the placer read and write
    // through pointers, as the original keeps them in its frame.
    let row_slot = m.scratch(4);
    let column_slot = m.ref_plus(row_slot, 2);

    let mut leader = m.null_ref();
    let mut band_level: i16 = 0;
    let mut following: i16 = 0;

    let mut spawned: i16 = 0;
    while spawned < stock {
        // The loop test, coming back around.
        cost += 4;

        let creature;
        if following == 0 {
            // An ordinary spawn: coordinates zeroed, the kind rolled here on
            // a mixed level, a variant rolled within a third of the level
            // plus one.
            cost += 9;
            m.write16(m.bytes_of(row_slot), 0);
            m.write16(m.bytes_of(column_slot), 0);
            if one_kind == 0 {
                cost += 6;
                kind = signed(call_at(m, ROLL_DIE_AT, &[KINDS_ROLLED])) - 1;
            }
            cost += 14;
            let rank = level / LEVEL_PER_PLAYER + 1;
            let offered = call_at(m, COUNT_KIND_ENTRIES_AT, &[kind as u16, rank as u16]);
            let variant = if offered != 0 {
                cost += 6;
                signed(call_at(m, ROLL_DIE_AT, &[offered])) - 1
            } else {
                cost += 1;
                -1
            };
            cost += 16;
            let factory = m.ref_at(m.image(MAKE_CREATURES_AT));
            m.call_with(
                factory,
                &[kind as u16, variant as u16, LEFT_TO_ROLL, rank as u16],
            );
            creature = m.ref_in(Reg::Dx, Reg::Ax);
            if creature.is_null() {
                cost += 4;
                continue;
            }
            let c = creature.raw();

            cost += 6;
            if signed(call_at(m, ROLL_DIE_AT, &[WAKE_ROLL_FACES])) < WAKES_UNDER {
                cost += 7;
                call_at(m, SET_MODE_AT, &[c as u16, (c >> 16) as u16, MODE_HUNTING]);
            } else {
                cost += 6;
                call_at(m, SET_MODE_AT, &[c as u16, (c >> 16) as u16, MODE_ASLEEP]);
            }

            cost += 2;
            if level <= BANDS_PAST {
                cost += 1;
            } else {
                // Two instructions re-test a band already running -- it never
                // is on this path -- then twelve weigh the spawn against half
                // the excess.
                cost += 2 + 12;
                let own = i16::from(m.read8(m.bytes_of(creature) + CREATURE_LEVEL));
                if own <= (level - BANDS_PAST) / 2 {
                    cost += 1;
                } else {
                    cost += 9;
                    let mut band =
                        signed(call_at(m, ROLL_DIE_AT, &[(level - BANDS_PAST) as u16])) + 1;
                    if band > BAND_MOST {
                        cost += 2;
                        band = BAND_MOST;
                    } else {
                        cost += 1;
                    }
                    cost += 20;
                    following = band;
                    band_level = own;
                    leader = creature;
                    call_at(m, SET_MODE_AT, &[c as u16, (c >> 16) as u16, MODE_HUNTING]);
                    let mark = m.ref_within(MARK_LEADER_BLOCK, MARK_LEADER_OFFSET);
                    m.call_with(mark, &[c as u16, (c >> 16) as u16]);
                }
            }
        } else {
            // A follower: the band's kind at the band's level, the level
            // sometimes shaved. The variant is the within-rank count less
            // one, taken without a roll -- unlike the ordinary spawn's.
            cost += 3 + 6;
            if signed(call_at(m, ROLL_DIE_AT, &[FOLLOWER_SHAVE_FACES])) < FOLLOWER_SHAVED_UNDER {
                cost += 8;
                band_level = band_level - band_level / FOLLOWER_SHAVE + 1;
            }
            cost += 21;
            let offered = call_at(m, COUNT_KIND_ENTRIES_AT, &[kind as u16, band_level as u16]);
            let variant = offered.wrapping_sub(1);
            let factory = m.ref_at(m.image(MAKE_CREATURES_AT));
            m.call_with(
                factory,
                &[kind as u16, variant, LEFT_TO_ROLL, band_level as u16],
            );
            creature = m.ref_in(Reg::Dx, Reg::Ax);
            if creature.is_null() {
                // Five instructions abandon the band, one uncounts the slot.
                cost += 5 + 1;
                following = 0;
                leader = m.null_ref();
                continue;
            }
            let c = creature.raw();

            cost += 6;
            if signed(call_at(m, ROLL_DIE_AT, &[WAKE_ROLL_FACES])) < FOLLOWER_WAKES_UNDER {
                cost += 7;
                call_at(m, SET_MODE_AT, &[c as u16, (c >> 16) as u16, MODE_HUNTING]);
            } else {
                cost += 6;
                call_at(m, SET_MODE_AT, &[c as u16, (c >> 16) as u16, MODE_ASLEEP]);
            }

            cost += 3;
            following -= 1;
            if following == 0 {
                cost += 20;
                let lat = m.bytes_of(leader);
                let hoard_level = i16::from(m.read8(lat + CREATURE_LEVEL));
                let pieces = hoard_level / LEVEL_PER_PLAYER + 1;
                let row = u16::from(m.read8(lat + STANDS_ROW));
                let column = u16::from(m.read8(lat + STANDS_COLUMN));
                let drop = m.ref_within(DROP_HOARD_BLOCK, DROP_HOARD_OFFSET);
                m.call_with(drop, &[hoard_level as u16, pieces as u16, row, column]);
            }

            // Settle onto a square by the leader, the leader's spot read
            // afresh after any hoard.
            cost += 17;
            let lat = m.bytes_of(leader);
            m.write16(m.bytes_of(row_slot), u16::from(m.read8(lat + STANDS_ROW)));
            m.write16(
                m.bytes_of(column_slot),
                u16::from(m.read8(lat + STANDS_COLUMN)),
            );
            let settle = m.ref_at(m.image(SETTLE_AT));
            let (r, o) = (row_slot.raw(), column_slot.raw());
            m.call_with(
                settle,
                &[r as u16, (r >> 16) as u16, o as u16, (o >> 16) as u16],
            );
        }

        // The shared tail: stored moves seeded past the clock, onto the map,
        // and the whole chain pushed onto the alive list's head.
        cost += 25;
        let seeded = call_at(m, ROLL_DIE_AT, &[STORED_MOVES_FACES])
            .wrapping_add(m.read16(m.image(GAME_CLOCK)))
            .wrapping_add(1);
        m.write16(m.bytes_of(creature) + STORED_MOVES, seeded);
        let c = creature.raw();
        let row = m.read16(m.bytes_of(row_slot));
        let column = m.read16(m.bytes_of(column_slot));
        call_at(
            m,
            PLACE_CREATURE_AT,
            &[row, column, c as u16, (c >> 16) as u16],
        );

        // Four instructions test the chain's first link, eight more per
        // record walked past.
        cost += 4;
        let mut tail = creature;
        loop {
            let next = m.read_ref(m.bytes_of(tail) + RECORD_NEXT);
            if next.is_null() {
                break;
            }
            cost += 8;
            tail = next;
        }
        cost += 12;
        let head = m.read_ref(m.image(CREATURES_ALIVE));
        m.write_ref(m.bytes_of(tail) + RECORD_NEXT, head);
        if !head.is_null() {
            cost += 6;
            m.write_ref(m.bytes_of(head) + RECORD_PREVIOUS, tail);
        }
        cost += 7;
        m.write_ref(m.image(CREATURES_ALIVE), creature);

        spawned += 1;
    }

    // The exhausted test, and the exit.
    cost += 3 + 7;
    m.set_cost(cost);
    m.set_reg(Reg::Ax, 0);
}

/// How many items stock a fresh level: eight per level plus ten asked for,
/// but never more than forty-one made -- the counter itself is capped.
const ITEM_SPAWNS_PER_LEVEL: i16 = 8;
const ITEM_SPAWNS_BASE: i16 = 10;
const ITEM_SPAWN_CAP: i16 = 0x28;
/// The class pick: a d100 against a split that rises with the dungeon level.
/// Under it, a second d100 sends three of four to class one and the rest to
/// a d100 between classes two and three; over it, a d6 plus two -- with
/// three folded to one, so three is only ever reached the first way.
const PERCENT_FACES: u16 = 0x64;
const SPLIT_RISES_AT: [(i16, i16); 3] = [(5, 0xF), (0xF, 0x1E), (0x1E, 0x32)];
const SPLIT_DEEPEST: i16 = 0x4B;
const RARE_OVER: i16 = 0x4B;
const RARE_LOW_UNDER: i16 = 0x33;
const CLASS_COMMON: u16 = 1;
const CLASS_RARE_LOW: u16 = 2;
const CLASS_RARE_HIGH: u16 = 3;
const CLASS_DIE_FACES: u16 = 6;
const CLASS_DIE_SHIFT: u16 = 2;
const CLASS_FOLDED: u16 = 3;
/// The class whose items never join a pile.
const CLASS_NEVER_PILED: u16 = 8;
/// Two rare early-dungeon overrides, each three in fifty below level six:
/// the first sends class four's kind thirteen, the second -- only rolled
/// when the first missed -- class one's kind eighteen.
const EARLY_UNDER_LEVEL: i16 = 6;
const EARLY_FACES: u16 = 0x32;
const EARLY_UNDER: i16 = 3;
const EARLY_FIRST_CLASS: u16 = 4;
const EARLY_FIRST_KIND: u16 = 0xD;
const EARLY_SECOND_CLASS: u16 = 1;
const EARLY_SECOND_KIND: u16 = 0x12;
/// The made item's level: a d8, plus three fifths of the dungeon level,
/// less four.
const ITEM_LEVEL_FACES: u16 = 8;
const ITEM_LEVEL_NUMERATOR: u16 = 3;
const ITEM_LEVEL_DIVISOR: i16 = 5;
const ITEM_LEVEL_LESS: i16 = 4;
/// A lone item is guarded on a d100 under the dungeon level: an effect
/// record of this kind and tag goes at the head of its effect list, its
/// magnitude the common guard on a d20 under eleven and the rare one
/// otherwise.
const GUARD_KIND: u16 = 0x55;
const GUARD_TAG: u16 = 0x413;
const GUARD_SPLIT_UNDER: i16 = 0xB;
const GUARD_COMMON: u16 = 0xFA;
const GUARD_RARE: u16 = 0xDB;
/// The descriptor-flag bit that lets a variant anchor a pile, the item flag
/// stamped on every later arrival folded into one, the pile's size (a d4
/// plus a fifth of the asked level, less one), and where an item keeps the
/// square it lies on (the placer's THING_ROW/THING_COLUMN, 0x0CD9D).
const ANCHORS_A_PILE: u16 = 0x8000;
const ITEM_IN_PILE: u16 = 0x10;
const PILE_FACES: u16 = 4;
const PILE_PER_LEVELS: i16 = 5;
const ITEM_ROW: u32 = 0xD;
const ITEM_COLUMN: u32 = 0xE;
/// What the item spawner calls; all of it is ported, and all of it is
/// reached through the machine like everything else.
const MANUFACTURE_ITEM_AT: u32 = 0x0_E7C6;
const COUNT_TABLE_ENTRIES_AT: u32 = 0x0_E2AB;
const PLACE_ON_MAP_AT: u32 = 0x0_CD9D;
const MAKE_RECORD_AT: u32 = 0x2_1C29;
const INSERT_RECORD_AFTER_AT: u32 = 0x2_1CFB;

/// Original: MAJIK+0x0E3BE (1511:13AE), entered by far call, from 1 site.
///
/// Stock a fresh level with items.
///
/// Eight per level plus ten are asked for, at most forty-one made. Each spawn
/// picks a class from the split above, rolls a kind within it (the two early
/// overrides sometimes intervene), and has the factory make it at a d8 plus
/// three fifths of the level, less four. A factory refusal retries the slot.
///
/// A lone item may be guarded, and is placed on a random acceptable square;
/// if its variant anchors a pile, the next several spawns -- a d4 plus a
/// fifth of the level, less one -- are considered for it. An arrival joins
/// the pile only when its appearance byte is below the anchor's, its own
/// variant does not anchor piles, and its class is not eight: it is spliced
/// into the anchor's list right after it, takes the anchor's square, and is
/// never separately placed. Anything else is placed alone -- without the
/// guard roll, which only lone spawns outside a pile make.
pub fn spawn_level_items_abi(m: &mut dyn Machine) {
    let asked = signed(m.arg16(0));

    // The ledger, declared once at the end. Fifteen instructions reach the
    // split ladder; each rung of the ladder prices its own tests and jump.
    let mut cost: u64 = 15;
    let level = signed(m.read16(m.image(PLAYER_LEVEL)));
    let (split, rung) = if level < SPLIT_RISES_AT[0].0 {
        (SPLIT_RISES_AT[0].1, 2)
    } else if level < SPLIT_RISES_AT[1].0 {
        (SPLIT_RISES_AT[1].1, 6)
    } else if level < SPLIT_RISES_AT[2].0 {
        (SPLIT_RISES_AT[2].1, 10)
    } else {
        (SPLIT_DEEPEST, 9)
    };
    cost += rung;

    // Two instructions start the loop; the test costs eight around and seven
    // out, and the exit itself seven.
    cost += 2;
    let mut anchor = m.null_ref();
    let mut room_in_pile: i16 = 0;
    let mut spawned: i16 = 0;
    loop {
        let wanted = asked
            .wrapping_mul(ITEM_SPAWNS_PER_LEVEL)
            .wrapping_add(ITEM_SPAWNS_BASE);
        if wanted <= spawned {
            cost += 7;
            break;
        }
        cost += 8;

        // The hard cap on the counter, jump included when it fires.
        cost += 2;
        if spawned > ITEM_SPAWN_CAP {
            cost += 1;
            break;
        }

        // The class pick.
        cost += 6;
        let mut class;
        if signed(call_at(m, ROLL_DIE_AT, &[PERCENT_FACES])) < split {
            cost += 6;
            if signed(call_at(m, ROLL_DIE_AT, &[PERCENT_FACES])) < RARE_OVER {
                cost += 2;
                class = CLASS_COMMON;
            } else {
                cost += 6 + 2;
                class = if signed(call_at(m, ROLL_DIE_AT, &[PERCENT_FACES])) < RARE_LOW_UNDER {
                    CLASS_RARE_LOW
                } else {
                    CLASS_RARE_HIGH
                };
            }
        } else {
            cost += 9;
            let die = call_at(m, ROLL_DIE_AT, &[CLASS_DIE_FACES]).wrapping_add(CLASS_DIE_SHIFT);
            if die == CLASS_FOLDED {
                cost += 2;
                class = CLASS_COMMON;
            } else {
                cost += 1;
                class = die;
            }
        }

        // A kind within the class.
        cost += 9;
        let offered = call_at(m, COUNT_TABLE_ENTRIES_AT, &[class]);
        let mut kind = call_at(m, ROLL_DIE_AT, &[offered]).wrapping_sub(1);

        // The early overrides, the second only rolled when the first missed.
        let mut overridden = false;
        cost += 4;
        if level < EARLY_UNDER_LEVEL {
            cost += 6;
            if signed(call_at(m, ROLL_DIE_AT, &[EARLY_FACES])) < EARLY_UNDER {
                cost += 3;
                class = EARLY_FIRST_CLASS;
                kind = EARLY_FIRST_KIND;
                overridden = true;
            }
        }
        if !overridden {
            cost += 4;
            if level < EARLY_UNDER_LEVEL {
                cost += 6;
                if signed(call_at(m, ROLL_DIE_AT, &[EARLY_FACES])) < EARLY_UNDER {
                    cost += 2;
                    class = EARLY_SECOND_CLASS;
                    kind = EARLY_SECOND_KIND;
                }
            }
        }

        // The factory, at a level derived with sixteen-bit arithmetic: the
        // product wraps before the signed division, as `mul` then `idiv` has
        // it. A refusal uncounts the slot and tries again.
        cost += 28;
        let die = call_at(m, ROLL_DIE_AT, &[ITEM_LEVEL_FACES]);
        let grown = asked.wrapping_mul(ITEM_LEVEL_NUMERATOR as i16) / ITEM_LEVEL_DIVISOR;
        let item_level = signed(die)
            .wrapping_add(grown)
            .wrapping_sub(ITEM_LEVEL_LESS);
        call_at(
            m,
            MANUFACTURE_ITEM_AT,
            &[
                class,
                kind,
                ROLLED_WHEN_MINUS_ONE,
                item_level as u16,
                ROLLED_WHEN_MINUS_ONE,
                ROLLED_WHEN_MINUS_ONE,
            ],
        );
        let item = m.ref_in(Reg::Dx, Reg::Ax);
        if item.is_null() {
            cost += 3;
            continue;
        }
        let at = m.bytes_of(item);

        cost += 3;
        if !anchor.is_null() {
            // A pile is open: fetch the arrival's variant descriptor through
            // its own class, kind and variant bytes, as the original does.
            cost += 37;
            let table = m.read_ref(
                m.image(CLASS_TABLES)
                    + u32::from(u16::from(m.read8(at + ITEM_CLASS)).wrapping_mul(4)),
            );
            let kind_entry = m.bytes_of(m.ref_plus(
                table,
                u16::from(m.read8(at + ITEM_KIND)).wrapping_mul(KIND_ENTRY_BYTES),
            ));
            let variants = m.read_ref(kind_entry + KIND_VARIANTS);
            let descriptor = m.bytes_of(m.ref_plus(
                variants,
                u16::from(m.read8(at + ITEM_VARIANT)).wrapping_mul(VARIANT_BYTES),
            ));

            let joins =
                if m.read8(at + ITEM_APPEARANCE) >= m.read8(m.bytes_of(anchor) + ITEM_APPEARANCE) {
                    cost += 1;
                    false
                } else {
                    cost += 3;
                    if m.read16(descriptor + DESCRIPTOR_FLAGS) & ANCHORS_A_PILE != 0 {
                        cost += 1;
                        false
                    } else {
                        cost += 2;
                        if class == CLASS_NEVER_PILED {
                            cost += 1;
                            false
                        } else {
                            true
                        }
                    }
                };

            if joins {
                // Splice the arrival in right after the anchor, on the
                // anchor's own square.
                cost += 23;
                room_in_pile -= 1;
                let anchor_at = m.bytes_of(anchor);
                m.write8(at + ITEM_ROW, m.read8(anchor_at + ITEM_ROW));
                m.write8(at + ITEM_COLUMN, m.read8(anchor_at + ITEM_COLUMN));
                m.write_ref(at + RECORD_PREVIOUS, anchor);
                let following = m.read_ref(anchor_at + RECORD_NEXT);
                m.write_ref(at + RECORD_NEXT, following);
                m.write16(at + ITEM_FLAGS, m.read16(at + ITEM_FLAGS) | ITEM_IN_PILE);
                if !following.is_null() {
                    cost += 6;
                    m.write_ref(m.bytes_of(following) + RECORD_PREVIOUS, item);
                }
                cost += 7;
                m.write_ref(anchor_at + RECORD_NEXT, item);
                if room_in_pile != 0 {
                    cost += 1 + 4;
                } else {
                    cost += 3;
                    anchor = m.null_ref();
                }
                cost += 1;
                spawned += 1;
                continue;
            }
            // Refused: placed alone below, without the guard roll.
        } else {
            // No pile open: a lone spawn may be guarded.
            cost += 1 + 8;
            if signed(call_at(m, ROLL_DIE_AT, &[PERCENT_FACES])) < level {
                cost += 6;
                let split_roll = signed(call_at(m, ROLL_DIE_AT, &[D20]));
                let magnitude = if split_roll < GUARD_SPLIT_UNDER {
                    cost += 2;
                    GUARD_COMMON
                } else {
                    cost += 1;
                    GUARD_RARE
                };
                cost += 20;
                call_at(m, MAKE_RECORD_AT, &[GUARD_KIND, 0, magnitude, GUARD_TAG, 0]);
                let guard = m.ref_in(Reg::Dx, Reg::Ax);
                let g = guard.raw();
                let head = m.read_ref(at + ITEM_EFFECTS).raw();
                call_at(
                    m,
                    INSERT_RECORD_AFTER_AT,
                    &[head as u16, (head >> 16) as u16, g as u16, (g >> 16) as u16],
                );
            }
        }

        // Place the item on a rolled acceptable square.
        cost += 7;
        let raw = item.raw();
        call_at(m, PLACE_ON_MAP_AT, &[0, 0, raw as u16, (raw >> 16) as u16]);

        cost += 3;
        if !anchor.is_null() {
            cost += 1;
        } else {
            // May this one anchor a pile? Its descriptor is fetched afresh.
            cost += 34;
            let table = m.read_ref(
                m.image(CLASS_TABLES)
                    + u32::from(u16::from(m.read8(at + ITEM_CLASS)).wrapping_mul(4)),
            );
            let kind_entry = m.bytes_of(m.ref_plus(
                table,
                u16::from(m.read8(at + ITEM_KIND)).wrapping_mul(KIND_ENTRY_BYTES),
            ));
            let variants = m.read_ref(kind_entry + KIND_VARIANTS);
            let descriptor = m.bytes_of(m.ref_plus(
                variants,
                u16::from(m.read8(at + ITEM_VARIANT)).wrapping_mul(VARIANT_BYTES),
            ));
            if m.read16(descriptor + DESCRIPTOR_FLAGS) & ANCHORS_A_PILE != 0 {
                cost += 15;
                let die = call_at(m, ROLL_DIE_AT, &[PILE_FACES]);
                let room = signed(die)
                    .wrapping_add(asked / PILE_PER_LEVELS)
                    .wrapping_sub(1);
                room_in_pile = room;
                if room != 0 {
                    cost += 3;
                    anchor = item;
                }
            }
        }

        cost += 1;
        spawned += 1;
    }

    // The exit.
    cost += 7;
    m.set_cost(cost);
    m.set_reg(Reg::Ax, 0);
}

/// The allocator every record comes from, which answers a far pointer.
const TAKE_RECORD: u32 = 0x3_37FB;
/// The field this constructor fills that nothing else has needed yet.
const RECORD_STRENGTH: u32 = 0x10;
/// Both links, as far pointers, cleared together.
const RECORD_NEXT_LINK: u32 = 0;

/// Original: MAJIK+0x21C29 (29C3:00F9), entered by far call, from 41 sites.
///
/// Take a fresh record and fill it in.
///
/// Five fields are given and both links are cleared, so the record starts
/// detached: whoever asked for it decides which list it joins. Nothing else is
/// touched, so a record carries whatever the allocator left in the rest of it --
/// which is why callers that need more than these five set them themselves.
pub fn make_record_abi(m: &mut dyn Machine) {
    let kind = m.arg16(0);
    let strength = m.arg16(1);
    let magnitude = m.arg16(2);
    let tag = m.arg16(3);
    let handler = m.arg16(4);

    let target = m.ref_at(m.image(TAKE_RECORD));
    let taken = m.call_with(target, &[]);
    // The allocator answers in two halves and the high one is still where it
    // left it, which is also how this function returns its own answer.
    let record = m.ref_in(Reg::Dx, Reg::Ax);
    let at = m.bytes_of(record);

    m.write16(at + RECORD_KIND, kind);
    m.write16(at + RECORD_STRENGTH, strength);
    m.write16(at + RECORD_MAGNITUDE, magnitude);
    m.write16(at + RECORD_TAG, tag);
    m.write16(at + RECORD_HANDLER, handler);
    for link in [RECORD_NEXT_LINK, RECORD_PREVIOUS] {
        m.write16(at + link, 0);
        m.write16(at + link + 2, 0);
    }
    m.set_reg(Reg::Ax, taken);
}

/// The pool records come from: a list of ones handed back, how many are on it,
/// and how many have ever been made. A second, separate free list lives at
/// 0x51578 and belongs to something else -- these are not the same pool.
const SPARE_RECORDS: u32 = 0x5_156E;
const SPARE_RECORD_COUNT: u32 = 0x5_1588;
const RECORDS_EVER_MADE: u32 = 0x5_13D0;
/// The message about running out, as an offset in the same segment the list is.
const POOL_EXHAUSTED: u16 = 0x1DE;
const POOL_SEGMENT: u32 = 0x5_13B0;
/// Refilling the free list, taking fresh bytes, and giving up -- each entered
/// at its true segment split; the refill and the giver-up live in segments
/// whose innards assume the linker's own bases.
const REFILL_BLOCK: u32 = 0x3_37F0;
const REFILL_OFFSET: u16 = 0xA43;
const TAKE_BYTES_BLOCK: u32 = 0x1_BBC0;
const TAKE_BYTES_OFFSET: u16 = 0x1433;
const GIVE_UP_BLOCK2: u32 = 0x0_74E0;
const GIVE_UP_OFFSET2: u16 = 0x61E;
/// A record is twenty bytes, and every one of its ten words is cleared.
const SPARE_BYTES: u16 = 0x14;
/// Its two links: what comes next, and what came before.
const SPARE_NEXT: u32 = 0;
const SPARE_PREVIOUS: u32 = 4;

/// Original: MAJIK+0x337FB (3B8F:000B), entered by far call, from 7 sites.
///
/// The port that taught the harness two lessons. It verified clean per call
/// and still derailed the session twice over: the free-list path forgot to
/// make the taken record the result (every isolated probe had happened to
/// exercise the fresh path), and charging a constant cost for a function
/// whose paths differ in length drifted the clock ~48 instructions per call
/// -- enough that a timer read inside map generation landed on the other
/// side of a tick and the game seeded itself a different dungeon. Hence the
/// exact per-path prices below, and the exit registers: ES:BX carry the
/// record and CX the popped size argument, which emulated callers may read.
///
/// Take a record from the pool, or make a new one.
///
/// A record handed back goes on a free list and is preferred to fresh memory, so
/// a long game does not grow without limit. Only when the list is empty *and*
/// refilling it does not help are twenty new bytes taken, and those are never
/// given back -- the allocator underneath has no way to.
///
/// Running out is not fatal here. It reports the fact and carries on to clear the
/// record it did not get, which writes twenty bytes to address zero. That is the
/// original's behaviour and not an oversight in this port: the game has never run
/// out, so the path has never mattered.
pub fn take_record_abi(m: &mut dyn Machine) {
    // The exact instruction price of each path, counted from the listing:
    // nine instructions to the first branch, nineteen from the merge point
    // through the return, and each path's own between. Charged exactly
    // because this runs hundreds of times during map generation, where any
    // constant's error accumulates into clock drift the game can observe.
    let mut cost: u64 = 9 + 19;
    let list = m.image(SPARE_RECORDS);
    if m.read_ref(list).raw() == m.null_ref().raw() {
        let target = m.ref_within(REFILL_BLOCK, REFILL_OFFSET);
        m.call_with(target, &[]);
        cost += 4;
    }

    let taken = m.read_ref(list);
    let record = if taken.raw() != m.null_ref().raw() {
        cost += 11;
        // Unhook it, and cut the back-link of whatever is now first.
        let next = m.read_ref(m.bytes_of(taken) + SPARE_NEXT);
        m.write_ref(list, next);
        if next.raw() != m.null_ref().raw() {
            let at = m.bytes_of(next);
            m.write16(at + SPARE_PREVIOUS, 0);
            m.write16(at + SPARE_PREVIOUS + 2, 0);
            cost += 2;
        }
        let left = m.read16(m.image(SPARE_RECORD_COUNT)).wrapping_sub(1);
        m.write16(m.image(SPARE_RECORD_COUNT), left);
        // The original's last flag-setter on this path is that decrement.
        m.set_flag(Flag::Zero, left == 0);
        m.set_flag(Flag::Carry, false);
        taken
    } else {
        cost += 8;
        let target = m.ref_within(TAKE_BYTES_BLOCK, TAKE_BYTES_OFFSET);
        let low = m.call_with(target, &[SPARE_BYTES]);
        let high = m.reg(Reg::Dx);
        if low | high == 0 {
            let message = m.ref_within(POOL_SEGMENT, POOL_EXHAUSTED);
            let raw = message.raw();
            let target = m.ref_within(GIVE_UP_BLOCK2, GIVE_UP_OFFSET2);
            m.call_with(target, &[raw as u16, (raw >> 16) as u16]);
            cost += 7;
        } else {
            let made = m.read16(m.image(RECORDS_EVER_MADE)).wrapping_add(1);
            m.write16(m.image(RECORDS_EVER_MADE), made);
            // The original's last flag-setter here is that increment.
            m.set_flag(Flag::Zero, made == 0);
            cost += 1;
        }
        m.set_flag(Flag::Carry, false);
        // The caller-side `pop cx` that removes the size argument.
        m.set_reg(Reg::Cx, SPARE_BYTES);
        m.set_reg(Reg::Ax, low);
        m.set_reg(Reg::Dx, high);
        m.ref_in(Reg::Dx, Reg::Ax)
    };
    m.set_cost(cost);

    // Whichever way it was obtained, every word of it is cleared -- through
    // ES:BX in the original, which its callers are free to read afterwards.
    let at = m.bytes_of(record);
    for word in 0..SPARE_BYTES / 2 {
        m.write16(at + u32::from(word) * 2, 0);
    }
    m.set_buffer(record);
    m.set_ref_result(record);
}

/// The owner-record pool: records handed back through the third sweep, how
/// many are on that list, and how many owner records have ever been made.
/// The list and its count are the third sweep's destination pair -- this
/// allocator is who that sweep refills.
const SPARE_OWNERS: u32 = 0x5_1572;
const SPARE_OWNER_COUNT: u32 = 0x5_158A;
const OWNER_RECORDS_EVER_MADE: u32 = 0x5_1564;
/// The message about running out of these, in the pool's own segment.
const OWNER_POOL_EXHAUSTED: u16 = 0x1FB;
/// The third sweep, entered at its true offset within the refill block.
const REFILL_THIRD_OFFSET: u16 = 0x917;
/// An owner record is twenty-four bytes, every one of them cleared -- the
/// original mixes word and byte stores but leaves no byte untouched.
const OWNER_BYTES: u16 = 0x18;

/// Original: MAJIK+0x33B32 (3B8F:0342), entered by far call, from 2 sites.
///
/// Take an owner record -- the kind that lies on a grid position and owns the
/// sub-list at its 0x14 -- from its pool, or make a new one.
///
/// The same shape as [`take_record_abi`] with every load-bearing constant its
/// own: this pool's records are the ones [`free_owner_list_abi`] releases and
/// the third sweep reclaims, twenty-four bytes rather than twenty, with their
/// own counts and their own running-out message. Ported from its own listing
/// rather than by analogy, per the sibling trap.
///
/// Running out is not fatal here either: the fact is reported and the clear
/// proceeds against the record it did not get, exactly as the original's does.
pub fn take_owner_record_abi(m: &mut dyn Machine) {
    // The exact instruction price of each path, counted from the listing:
    // nine instructions to the first branch, twenty-five from the merge point
    // through the return (three loads, sixteen clearing stores, six to exit),
    // and each path's own between.
    let mut cost: u64 = 9 + 25;
    let list = m.image(SPARE_OWNERS);
    if m.read_ref(list).raw() == m.null_ref().raw() {
        let target = m.ref_within(REFILL_BLOCK, REFILL_THIRD_OFFSET);
        m.call_with(target, &[]);
        cost += 4;
    }

    let taken = m.read_ref(list);
    let record = if taken.raw() != m.null_ref().raw() {
        cost += 11;
        // Unhook it, and cut the back-link of whatever is now first.
        let next = m.read_ref(m.bytes_of(taken) + SPARE_NEXT);
        m.write_ref(list, next);
        if next.raw() != m.null_ref().raw() {
            let at = m.bytes_of(next);
            m.write16(at + SPARE_PREVIOUS, 0);
            m.write16(at + SPARE_PREVIOUS + 2, 0);
            cost += 2;
        }
        let left = m.read16(m.image(SPARE_OWNER_COUNT)).wrapping_sub(1);
        m.write16(m.image(SPARE_OWNER_COUNT), left);
        // The original's last flag-setter on this path is that decrement.
        m.set_flag(Flag::Zero, left == 0);
        m.set_flag(Flag::Carry, false);
        taken
    } else {
        cost += 8;
        let target = m.ref_within(TAKE_BYTES_BLOCK, TAKE_BYTES_OFFSET);
        let low = m.call_with(target, &[OWNER_BYTES]);
        let high = m.reg(Reg::Dx);
        if low | high == 0 {
            let message = m.ref_within(POOL_SEGMENT, OWNER_POOL_EXHAUSTED);
            let raw = message.raw();
            let target = m.ref_within(GIVE_UP_BLOCK2, GIVE_UP_OFFSET2);
            m.call_with(target, &[raw as u16, (raw >> 16) as u16]);
            cost += 7;
        } else {
            let made = m.read16(m.image(OWNER_RECORDS_EVER_MADE)).wrapping_add(1);
            m.write16(m.image(OWNER_RECORDS_EVER_MADE), made);
            // The original's last flag-setter here is that increment.
            m.set_flag(Flag::Zero, made == 0);
            cost += 1;
        }
        m.set_flag(Flag::Carry, false);
        // The caller-side `pop cx` that removes the size argument.
        m.set_reg(Reg::Cx, OWNER_BYTES);
        m.set_reg(Reg::Ax, low);
        m.set_reg(Reg::Dx, high);
        m.ref_in(Reg::Dx, Reg::Ax)
    };
    m.set_cost(cost);

    // Whichever way it was obtained, every byte of it is cleared -- through
    // ES:BX in the original, which its callers are free to read afterwards.
    let at = m.bytes_of(record);
    for word in 0..OWNER_BYTES / 2 {
        m.write16(at + u32::from(word) * 2, 0);
    }
    m.set_buffer(record);
    m.set_ref_result(record);
}

/// The creature-record pool: records handed back through the second sweep,
/// how many are on that list, and how many creature records have ever been
/// made. The list and its count are the second sweep's destination pair.
const SPARE_CREATURES: u32 = 0x5_1580;
const SPARE_CREATURE_COUNT: u32 = 0x5_158C;
const CREATURE_RECORDS_EVER_MADE: u32 = 0x5_1568;
/// The two running-out messages, in the pool's own segment: one for the
/// record, one for the stats block hung off it.
const CREATURE_POOL_EXHAUSTED: u16 = 0x1E9;
const STATS_POOL_EXHAUSTED: u16 = 0x1F2;
/// The second sweep, entered at its true offset within the refill block.
const REFILL_SECOND_OFFSET: u16 = 0x7EB;
/// A creature record is forty-nine bytes, and carries at its 0x14 a far
/// pointer to its own twenty-eight-byte block -- read as the creature's stats
/// because the trait reads (pace at 0x19, stealth at 0x1A) land inside it.
const CREATURE_BYTES: u16 = 0x31;
const STATS_BYTES: u16 = 0x1C;
const CREATURE_STATS: u32 = 0x14;
/// The fields cleared on a taken creature record, exactly as the original
/// lists them. What is *not* here is load-bearing: the stats pointer at
/// 0x14/0x16 survives, so a reused record keeps its stats block, and the
/// bytes at 0x27 and 0x2A are never touched, so a reused record keeps
/// whatever its previous owner left in them.
const CREATURE_CLEARED_WORDS: [u32; 17] = [
    0x2, 0x0, 0x6, 0x4, 0xA, 0x8, 0x24, 0xE, 0xC, 0x12, 0x10, 0x1A, 0x18, 0x1E, 0x1C, 0x22, 0x20,
];
const CREATURE_CLEARED_BYTES: [u32; 9] = [0x26, 0x28, 0x29, 0x2E, 0x2B, 0x2C, 0x2D, 0x2F, 0x30];

/// Original: MAJIK+0x338C1 (3B8F:00D1), entered by far call.
///
/// Take a creature record from its pool, or make a new one along with the
/// stats block it carries.
///
/// The third sibling of [`take_record_abi`], again ported from its own
/// listing: this one draws on the second sweep's pool, and a fresh record
/// costs *two* allocations -- forty-nine bytes for the record and twenty-eight
/// for the stats block hung at its 0x14 -- each with its own running-out
/// message. A reused record keeps the stats block it already has, which is
/// why the clear leaves the pointer alone.
///
/// Both the record and its stats block are cleared on every path, the record
/// selectively (two bytes and the stats pointer survive) and the stats block
/// entirely. The original leaves ES:BX pointing at the *stats block*, not the
/// record -- its last access walks through the pointer -- so that is what the
/// buffer pair carries out.
///
/// Running out is reported and carried on from, as the pool's siblings do.
/// The original would then clear through an uninitialised stack local; the
/// port stands the null record in for that garbage, which matters only on a
/// path the game has never taken.
pub fn take_creature_record_abi(m: &mut dyn Machine) {
    // The exact instruction price of each path, counted from the listing:
    // nine instructions to the first branch, one hundred and two from the
    // merge point through the return (one load, twenty-six record stores,
    // sixty-nine stats-block instructions, six to exit), and each path's own
    // between.
    let mut cost: u64 = 9 + 102;
    let list = m.image(SPARE_CREATURES);
    if m.read_ref(list).raw() == m.null_ref().raw() {
        let target = m.ref_within(REFILL_BLOCK, REFILL_SECOND_OFFSET);
        m.call_with(target, &[]);
        cost += 4;
    }

    let taken = m.read_ref(list);
    let record = if taken.raw() != m.null_ref().raw() {
        cost += 14;
        // Unhook it, and cut the back-link of whatever is now first.
        let next = m.read_ref(m.bytes_of(taken) + SPARE_NEXT);
        m.write_ref(list, next);
        if next.raw() != m.null_ref().raw() {
            let at = m.bytes_of(next);
            m.write16(at + SPARE_PREVIOUS, 0);
            m.write16(at + SPARE_PREVIOUS + 2, 0);
            cost += 2;
        }
        let left = m.read16(m.image(SPARE_CREATURE_COUNT)).wrapping_sub(1);
        m.write16(m.image(SPARE_CREATURE_COUNT), left);
        // The original's last flag-setter on this path is that decrement.
        m.set_flag(Flag::Zero, left == 0);
        m.set_flag(Flag::Carry, false);
        taken
    } else {
        cost += 8;
        let target = m.ref_within(TAKE_BYTES_BLOCK, TAKE_BYTES_OFFSET);
        let low = m.call_with(target, &[CREATURE_BYTES]);
        let high = m.reg(Reg::Dx);
        // The caller-side `pop cx` that removes the size argument. On the
        // fresh path a second allocation follows and overwrites this.
        m.set_reg(Reg::Cx, CREATURE_BYTES);
        if low | high == 0 {
            let message = m.ref_within(POOL_SEGMENT, CREATURE_POOL_EXHAUSTED);
            let raw = message.raw();
            let target = m.ref_within(GIVE_UP_BLOCK2, GIVE_UP_OFFSET2);
            m.call_with(target, &[raw as u16, (raw >> 16) as u16]);
            cost += 7;
        } else {
            cost += 8;
            let target = m.ref_within(TAKE_BYTES_BLOCK, TAKE_BYTES_OFFSET);
            let stats_low = m.call_with(target, &[STATS_BYTES]);
            let stats_high = m.reg(Reg::Dx);
            m.set_reg(Reg::Cx, STATS_BYTES);
            if stats_low | stats_high == 0 {
                let message = m.ref_within(POOL_SEGMENT, STATS_POOL_EXHAUSTED);
                let raw = message.raw();
                let target = m.ref_within(GIVE_UP_BLOCK2, GIVE_UP_OFFSET2);
                m.call_with(target, &[raw as u16, (raw >> 16) as u16]);
                cost += 6;
            }
            // Hang the stats block -- or the null it did not get -- on the
            // record, and count the record made. Both halves are written
            // exactly as the allocator answered them; the record reference is
            // rebuilt the same way, through the register pair.
            m.set_reg(Reg::Ax, low);
            m.set_reg(Reg::Dx, high);
            let fresh = m.ref_in(Reg::Dx, Reg::Ax);
            let at = m.bytes_of(fresh);
            m.write16(at + CREATURE_STATS, stats_low);
            m.write16(at + CREATURE_STATS + 2, stats_high);
            let made = m
                .read16(m.image(CREATURE_RECORDS_EVER_MADE))
                .wrapping_add(1);
            m.write16(m.image(CREATURE_RECORDS_EVER_MADE), made);
            // The original's last flag-setter here is that increment.
            m.set_flag(Flag::Zero, made == 0);
            cost += 8;
        }
        m.set_flag(Flag::Carry, false);
        m.set_reg(Reg::Ax, low);
        m.set_reg(Reg::Dx, high);
        m.ref_in(Reg::Dx, Reg::Ax)
    };
    m.set_cost(cost);

    // The record's own fields, in the original's order; then the stats block
    // through the pointer the clear preserved, every byte of it. The original
    // finishes with ES:BX on the stats block, which is what callers may read.
    let at = m.bytes_of(record);
    for field in CREATURE_CLEARED_WORDS {
        m.write16(at + field, 0);
    }
    for field in CREATURE_CLEARED_BYTES {
        m.write8(at + field, 0);
    }
    let stats = m.read_ref(at + CREATURE_STATS);
    let stats_at = m.bytes_of(stats);
    for word in 0..STATS_BYTES / 2 {
        m.write16(stats_at + u32::from(word) * 2, 0);
    }
    m.set_buffer(stats);
    m.set_ref_result(record);
}

/// Where a holder keeps its equipment: a far pointer to an array of sixteen
/// slot pointers, null where a slot is empty.
const HOLDER_SLOTS: u32 = 0x1C;
const SLOT_COUNT: u16 = 16;
const SLOT_POINTER_BYTES: u16 = 4;
/// The three bytes that place an item in the descriptor tables: which class
/// table, which kind within it (eleven bytes each), and which variant within
/// the kind's own table (thirty-three bytes each), reached through the pointer
/// five bytes into the kind entry.
const ITEM_CLASS: u32 = 0x13;
const ITEM_KIND: u32 = 0x12;
const ITEM_VARIANT: u32 = 0xF;
const CLASS_TABLES: u32 = 0x4_4C67;
const KIND_ENTRY_BYTES: u16 = 11;
const KIND_VARIANTS: u32 = 5;
const VARIANT_BYTES: u16 = 33;
/// Two words of a variant's descriptor: the categories it belongs to, and the
/// flag that lists it even when it is inside something else.
const DESCRIPTOR_CATEGORIES: u32 = 0x1D;
const DESCRIPTOR_FLAGS: u32 = 0x1F;
const LISTED_WHEN_CONTAINED: u16 = 0x4000;
/// The captions, in the same block the name list lives in: one per slot, and a
/// fixed one for anything listed from inside a container.
const CAPTION_BLOCK: u32 = 0x4_A140;
const SLOT_CAPTIONS: u32 = 0x72;
const CONTAINED_CAPTION: u16 = 0x1898;
/// Building one display name.
const REMEMBER_NAME: u32 = 0x1_287B;

/// Original: MAJIK+0x1704A (1A8B:489A), entered by far call, from 3 sites.
///
/// Build the list of what a holder is carrying, one display name per line.
///
/// Each of the sixteen slots contributes its item under that slot's own caption
/// -- worn, wielded, and so on -- filtered by category when the caller passes a
/// mask, unfiltered when it passes zero. Whatever the item heads is walked too:
/// a thing inside a container is listed under a fixed caption instead of a
/// slot's, and only if its descriptor says contained things of its sort show.
///
/// This is what the line builder at `REMEMBER_NAME` exists for: the "names" it
/// assembles are the lines of this list.
pub fn list_carried_items_abi(m: &mut dyn Machine) {
    let holder = m.ref_arg(0);
    let filter = m.arg16(2);

    let slots = m.read_ref(m.bytes_of(holder) + HOLDER_SLOTS);
    if slots.raw() == m.null_ref().raw() {
        return m.set_reg(Reg::Ax, 0);
    }
    for slot in 0..SLOT_COUNT {
        let entry = m.ref_plus(slots, slot.wrapping_mul(SLOT_POINTER_BYTES));
        let item = m.read_ref(m.bytes_of(entry));
        if item.raw() == m.null_ref().raw() {
            continue;
        }

        let wanted = filter == 0 || {
            let descriptor = item_descriptor(m, item);
            m.read16(m.bytes_of(descriptor) + DESCRIPTOR_CATEGORIES) & filter != 0
        };
        if wanted {
            let caption = m.read_ref(m.image(CAPTION_BLOCK) + SLOT_CAPTIONS + u32::from(slot) * 4);
            add_line(m, item, caption);
        }

        let mut contained = m.read_ref(m.bytes_of(item));
        while contained.raw() != m.null_ref().raw() {
            let descriptor = item_descriptor(m, contained);
            if m.read16(m.bytes_of(descriptor) + DESCRIPTOR_FLAGS) & LISTED_WHEN_CONTAINED != 0 {
                let caption = m.ref_within(CAPTION_BLOCK, CONTAINED_CAPTION);
                add_line(m, contained, caption);
            }
            contained = m.read_ref(m.bytes_of(contained));
        }
    }
    m.set_reg(Reg::Ax, 0);
}

/// An item's descriptor: class table, then kind, then variant, with each offset
/// added in sixteen bits the way the original's pointer arithmetic is.
fn item_descriptor(m: &mut dyn Machine, item: Ref) -> Ref {
    let at = m.bytes_of(item);
    let class = u32::from(m.read8(at + ITEM_CLASS));
    let kinds = m.read_ref(m.image(CLASS_TABLES) + class * 4);
    let kind = m.ref_plus(
        kinds,
        u16::from(m.read8(at + ITEM_KIND)).wrapping_mul(KIND_ENTRY_BYTES),
    );
    let variants = m.read_ref(m.bytes_of(kind) + KIND_VARIANTS);
    m.ref_plus(
        variants,
        u16::from(m.read8(at + ITEM_VARIANT)).wrapping_mul(VARIANT_BYTES),
    )
}

/// One line of the list: this item, under this caption.
fn add_line(m: &mut dyn Machine, item: Ref, caption: Ref) {
    let (i, c) = (item.raw(), caption.raw());
    let target = m.ref_at(m.image(REMEMBER_NAME));
    m.call_with(
        target,
        &[i as u16, (i >> 16) as u16, c as u16, (c >> 16) as u16],
    );
}

/// The flag bits the chain walk reads: bit one marks a record the skip cursor
/// steps over, and a successor whose flags are exactly this is never entered
/// from its predecessor.
const SKIPPED_IN_SCAN: u16 = 1;
const NEVER_ENTERED: u16 = 0x80;

/// Original: MAJIK+0x07321 (0C2D:3151), entered by far call, from 9 sites.
///
/// Walk a record chain running the handlers of one tag, and say whether any
/// answered.
///
/// Before each record's handler runs, the walk fixes where it will go next: the
/// direct successor, or -- when that successor is missing or flagged as never
/// entered -- a skip cursor that has already stepped over the following run of
/// skip-flagged records and one more. Fixing the successor first is what makes
/// the walk survive a handler that deletes the record it was called on.
///
/// A record with the wanted tag and a handler has the handler run with the
/// caller's argument and the record itself; the first nonzero answer ends the
/// walk with a yes, and a chain walked to its end answers no.
pub fn any_effect_handles_abi(m: &mut dyn Machine) {
    let mut current = m.ref_arg(0);
    let wanted = m.arg16(2);
    let argument = m.ref_arg(3);

    while current.raw() != m.null_ref().raw() {
        let at = m.bytes_of(current);
        let next = m.read_ref(at);
        let mut skip = next;
        while skip.raw() != m.null_ref().raw()
            && m.read16(m.bytes_of(skip) + RECORD_FLAGS) & SKIPPED_IN_SCAN != 0
        {
            skip = m.read_ref(m.bytes_of(skip));
        }
        if skip.raw() != m.null_ref().raw() {
            skip = m.read_ref(m.bytes_of(skip));
        }

        if m.read16(at + RECORD_TAG) == wanted {
            let handler = m.read16(at + RECORD_HANDLER);
            if handler != 0 {
                let slot = m.image(HANDLERS) + u32::from(handler) * HANDLER_STRIDE;
                let target = m.read_ref(slot);
                let (a, c) = (argument.raw(), current.raw());
                let answered = m.call_with(
                    target,
                    &[a as u16, (a >> 16) as u16, c as u16, (c >> 16) as u16],
                );
                if answered != 0 {
                    return m.set_reg(Reg::Ax, 1);
                }
            }
        }

        current = if next.raw() != m.null_ref().raw()
            && m.read16(m.bytes_of(next) + RECORD_FLAGS) != NEVER_ENTERED
        {
            next
        } else {
            skip
        };
        // The original keeps its cursor in its own argument slots, and those
        // sit in the caller's frame where the comparison can see them -- so the
        // walk's final position, null included, is part of the behaviour.
        let raw = current.raw();
        m.write_arg16(0, raw as u16);
        m.write_arg16(1, (raw >> 16) as u16);
    }
    m.set_reg(Reg::Ax, 0);
}

/// An item's own flags word and where its effects chain hangs.
const ITEM_FLAGS: u32 = 0x10;
const ITEM_EFFECTS: u32 = 0x14;
/// The descriptor flag that stops a tag propagating past the first item.
const EFFECTS_STOP_HERE: u16 = 0x8000;
/// The chain dispatcher this leans on.
const ANY_EFFECT_HANDLES: u32 = 0x0_7321;

/// Original: MAJIK+0x073F3 (0C2D:3223), entered by far call, from 12 sites.
///
/// Run one tag's handlers over an item and along its linked successors, and
/// answer what the *last* dispatch answered -- the results are not gathered,
/// each overwrites the one before.
///
/// Each item contributes the chain hanging off it, dispatched with the item
/// itself as the handlers' argument. The walk carries on only while the item's
/// flags have bit one set and are not exactly 0x80, and not at all past the
/// first item when its descriptor says effects stop here -- a gate read once,
/// from the first item, whatever the walk moves on to.
///
/// The original keeps its item cursor in its own argument slots and writes
/// every advance back there, the final null included -- caller-visible stack,
/// like the dispatcher below it. A walk that never advances writes nothing,
/// which is why this went unseen until a session reached a chain of two.
pub fn run_tag_through_items_abi(m: &mut dyn Machine) {
    // The exact instruction price of each stretch, counted from the listing:
    // eleven to the null test, thirty-eight more through the stop-flag lookup
    // and into the loop test, ten per call made, the checks and the advance
    // priced as taken, and the shared exit. The walker beneath charges
    // itself.
    const TO_NULL_TEST: u64 = 11;
    const NULL_EXIT: u64 = 2 + 6;
    const HEAD: u64 = 35 + 3 + 3;
    const STOP_FLAG_SET: u64 = 2;
    const CALL_BLOCK: u64 = 10;
    const FIRST_CHECK: u64 = 3;
    const LATER_CHECK: u64 = 2;
    const ADVANCE: u64 = 3;
    const LOOP_TEST: u64 = 3;
    const EXIT: u64 = 7;

    let mut item = m.ref_arg(0);
    let tag = m.arg16(2);
    let mut cost = TO_NULL_TEST;
    if item.raw() == m.null_ref().raw() {
        m.set_cost(cost + NULL_EXIT);
        return m.set_reg(Reg::Ax, 0);
    }
    let descriptor = item_descriptor(m, item);
    let stops_here = m.read16(m.bytes_of(descriptor) + DESCRIPTOR_FLAGS) & EFFECTS_STOP_HERE != 0;
    cost += HEAD + if stops_here { STOP_FLAG_SET } else { 0 };

    let mut answer;
    loop {
        let at = m.bytes_of(item);
        let chain = m.read_ref(at + ITEM_EFFECTS).raw();
        let owner = item.raw();
        let target = m.ref_at(m.image(ANY_EFFECT_HANDLES));
        cost += CALL_BLOCK;
        answer = m.call_with(
            target,
            &[
                chain as u16,
                (chain >> 16) as u16,
                tag,
                owner as u16,
                (owner >> 16) as u16,
            ],
        );
        let flags = m.read16(at + ITEM_FLAGS);
        cost += FIRST_CHECK;
        if flags == NEVER_ENTERED {
            break;
        }
        cost += LATER_CHECK;
        if stops_here {
            break;
        }
        cost += LATER_CHECK;
        if flags & SKIPPED_IN_SCAN == 0 {
            break;
        }
        item = m.read_ref(at);
        // The walk's cursor lives in the caller's own argument slot: the
        // original stores every advance there, including the null that ends
        // the walk, and callers may read where it stopped. Leaving the slot
        // behind passed clean for weeks because the golden dungeon never
        // grows an item chain that advances -- the seed sweep found dungeons
        // that do.
        m.write_ref_arg(0, item);
        cost += ADVANCE + LOOP_TEST;
        if item.raw() == m.null_ref().raw() {
            break;
        }
    }
    m.set_cost(cost + EXIT);
    m.set_reg(Reg::Ax, answer);
}

/// Filling in a fresh effect record, reached through the machine.
const INIT_EFFECT: u32 = 0x0_7AB3;

/// Original: MAJIK+0x066F1 (0C2D:2521), entered by far call, from 25 sites.
///
/// Make a new effect, fill it in, and link it at the head of a holder's
/// effects list. Answers the new record.
///
/// The five words after the holder go to the filler untouched -- what they mean
/// is its business. The linking is the ordinary doubly-linked head insert: the
/// new record's next is the old head, the old head's previous is the new
/// record when there was one, and the holder points at the new record.
pub fn link_new_effect_abi(m: &mut dyn Machine) {
    let holder = m.ref_arg(0);

    let target = m.ref_at(m.image(TAKE_RECORD));
    m.call_with(target, &[]);
    let fresh = m.ref_in(Reg::Dx, Reg::Ax);
    let raw = fresh.raw();
    let arguments = [
        raw as u16,
        (raw >> 16) as u16,
        m.arg16(2),
        m.arg16(3),
        m.arg16(4),
        m.arg16(5),
        m.arg16(6),
    ];
    let target = m.ref_at(m.image(INIT_EFFECT));
    m.call_with(target, &arguments);

    let list = m.bytes_of(holder) + HOLDER_EFFECTS;
    let head = m.read_ref(list);
    let at = m.bytes_of(fresh);
    m.write16(at, head.raw() as u16);
    m.write16(at + 2, (head.raw() >> 16) as u16);
    if head.raw() != m.null_ref().raw() {
        let back = m.bytes_of(head) + RECORD_PREVIOUS;
        m.write16(back, raw as u16);
        m.write16(back + 2, (raw >> 16) as u16);
    }
    m.write16(list, raw as u16);
    m.write16(list + 2, (raw >> 16) as u16);
    m.set_ref_result(fresh);
}

/// The event queue: a fresh entry, the clock its delay counts from, and the
/// routine that files it in time order.
const NEW_EVENT: u32 = 0x0_6979;
const ENQUEUE_EVENT: u32 = 0x0_6923;
const GAME_CLOCK: u32 = 0x4_068E;

/// Original: MAJIK+0x068AE (0C2D:26DE), entered by far call, from 21 sites.
///
/// Schedule an event: a fresh entry is stamped with the time it falls due --
/// the game clock plus the caller's delay -- given its kind, three far-pointer
/// payloads and two bare words, and filed into the queue.
pub fn schedule_event_abi(m: &mut dyn Machine) {
    let target = m.ref_at(m.image(NEW_EVENT));
    m.call_with(target, &[]);
    let event = m.ref_in(Reg::Dx, Reg::Ax);
    let at = m.bytes_of(event);

    let due = m.read16(m.image(GAME_CLOCK)).wrapping_add(m.arg16(7));
    m.write16(at + 0x8, due);
    m.write16(at + 0xA, m.arg16(0));
    m.write16(at + 0xC, m.arg16(8));
    m.write16(at + 0xE, m.arg16(5));
    m.write16(at + 0x10, m.arg16(6));
    m.write16(at + 0x12, m.arg16(3));
    m.write16(at + 0x14, m.arg16(4));
    m.write16(at + 0x16, m.arg16(1));
    m.write16(at + 0x18, m.arg16(2));
    m.write16(at + 0x1A, m.arg16(9));

    let raw = event.raw();
    let target = m.ref_at(m.image(ENQUEUE_EVENT));
    m.call_with(target, &[raw as u16, (raw >> 16) as u16]);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x074BE (0C2D:32EE), entered by far call, from 3 sites.
///
/// Run one tag's handlers over a holder's own effects list, with the holder as
/// the handlers' argument. Whatever they answer is thrown away -- the callers
/// only want the side effects.
pub fn run_tag_through_holder_abi(m: &mut dyn Machine) {
    let holder = m.ref_arg(0);
    let tag = m.arg16(2);
    let chain = m.read_ref(m.bytes_of(holder) + HOLDER_EFFECTS).raw();
    let owner = holder.raw();
    let target = m.ref_at(m.image(ANY_EFFECT_HANDLES));
    m.call_with(
        target,
        &[
            chain as u16,
            (chain >> 16) as u16,
            tag,
            owner as u16,
            (owner >> 16) as u16,
        ],
    );
    m.set_reg(Reg::Ax, 0);
}

/// The event queue's head, and where an entry keeps its kind.
const EVENT_QUEUE: u32 = 0x4_06A1;
const EVENT_KIND: u32 = 0xC;
/// Scheduling an entry, and the level that sets the periods.
const SCHEDULE_EVENT: u32 = 0x0_68AE;
const CURRENT_LEVEL: u32 = 0x4_0690;

/// Original: MAJIK+0x3AC8B (42D8:000B), entered by far call.
///
/// Keep the timed events alive. If no event of kind 0x9B is queued, one is
/// scheduled with a period of 0x2BC less three per dungeon level -- the deeper
/// the game, the sooner it fires. Past level fifty an event of kind 0xAD is
/// also scheduled, unconditionally and on a faster clock, 0x140 less three per
/// level. The period is passed twice: once as the delay and once in the
/// entry's own field, which is how the event reschedules itself.
pub fn ensure_timed_events_abi(m: &mut dyn Machine) {
    let mut cursor = m.read_ref(m.image(EVENT_QUEUE));
    while cursor.raw() != m.null_ref().raw() {
        if m.read16(m.bytes_of(cursor) + EVENT_KIND) == 0x9B {
            return m.set_reg(Reg::Ax, 0);
        }
        cursor = m.read_ref(m.bytes_of(cursor));
    }

    let level = m.read16(m.image(CURRENT_LEVEL));
    let shorter = level.wrapping_mul(3);
    let period = 0x2BC_u16.wrapping_sub(shorter);
    let target = m.ref_at(m.image(SCHEDULE_EVENT));
    m.call_with(target, &[period, 0, 0, 0, 0, 0, 0, period, 0x9B, 0]);

    if (level as i16) > 0x32 {
        let period = 0x140_u16.wrapping_sub(shorter);
        let target = m.ref_at(m.image(SCHEDULE_EVENT));
        m.call_with(target, &[period, 0, 0, 0, 0, 0, 0, period, 0xAD, 0]);
    }
    m.set_reg(Reg::Ax, 0);
}

/// The master variant table the hero's timed effects index, and the fields the
/// expiry reads: a flags word, the mask cleared off the hero, and the text of
/// what the effect made them ("stronger", say).
const EXPIRY_VARIANTS: u32 = 0x4_CA50;
const EXPIRY_VARIANT_BYTES: u16 = 0x21;
const EXPIRY_FLAGS: u32 = 9;
const EXPIRY_CLEAR_MASK: u32 = 0x17;
const EXPIRY_GONE_TEXT: u32 = 0x1B;
const CLEARS_2D: u16 = 0x4000;
const CLEARS_30: u16 = 0x8000;
const REDRAWS_CREATURES: u16 = 0x200;
const EXTRA_HERO_WORK: u16 = 0x400;
/// The record kind carrying a timed hero effect.
const HERO_EFFECT: u16 = 0x49;
/// "you are no longer as " and the scratch it is assembled in.
const NO_LONGER_BLOCK: u32 = 0x4_0570;
const NO_LONGER: u16 = 0x465;
const EXPIRY_TEXT_BLOCK: u32 = 0x4_F0F0;
const EXPIRY_TEXT: u16 = 6;
/// What the expiry leans on.
const COPY_TO: u32 = 0x1_D058;
const APPEND_TO: u32 = 0x1_D08A;
const SHOW: u32 = 0x0_77EB;
const CREATURES_ALIVE: u32 = 0x4_06AF;
const TERRAIN: u32 = 0x4_06AB;
const EXTRA_HERO_HELPER: u32 = 0x0_6BB4;
const FREE_RECORD: u32 = 0x3_3F57;
const REFRESH_PANEL: u32 = 0x3_874A;
/// The creature bytes the masks clear, and where a creature stands.
const CREATURE_FLAGS: u32 = 0x2D;
const CREATURE_MODES: u32 = 0x30;
const STANDS_ROW: u32 = 0x2B;
const STANDS_COLUMN: u32 = 0x2C;

/// Original: MAJIK+0x06BF2 (0C2D:2A22), entered by far call, from 34 sites.
///
/// Expire a timed effect on a creature.
///
/// For the hero, each record in the effect's run -- the records chained after
/// it whose flags carry the skip bit -- takes its variant's marks off: the
/// mask comes off the flag bytes the variant names, "you are no longer as ..."
/// is assembled and shown when the variant has a word for it, every living
/// creature's square is marked changed when the effect touched how things
/// look, and one variant flag asks for extra hero work. Then the first record
/// alone is unlinked from the doubly-linked chain, given back to the pool, and
/// the hero's panel is refreshed.
///
/// The walk keeps its cursor in the argument slots, as the original does, so
/// the caller's frame shows where it stopped.
pub fn expire_effect_abi(m: &mut dyn Machine) {
    let creature = m.ref_arg(0);
    let cat = m.bytes_of(creature);
    let first = m.ref_arg(2);
    if m.read8(cat + CREATURE_FLAGS) & 0x80 != 0
        || first.raw() == m.null_ref().raw()
        || m.read16(m.bytes_of(first) + RECORD_FLAGS) == NEVER_ENTERED
    {
        return m.set_reg(Reg::Ax, 1);
    }

    let hero = m.read_ref(m.image(HERO)).raw();
    let mut cursor = first;
    loop {
        let at = m.bytes_of(cursor);
        if creature.raw() == hero && m.read16(at + RECORD_KIND) == HERO_EFFECT {
            let variant = m.image(EXPIRY_VARIANTS)
                + u32::from(m.read16(at + 0x12).wrapping_mul(EXPIRY_VARIANT_BYTES));
            let flags = m.read16(variant + EXPIRY_FLAGS);
            if flags & CLEARS_2D != 0 {
                let mask = !m.read8(variant + EXPIRY_CLEAR_MASK);
                let held = m.read8(cat + CREATURE_FLAGS);
                m.write8(cat + CREATURE_FLAGS, held & mask);
            }
            if flags & CLEARS_30 != 0 {
                let mask = !m.read8(variant + EXPIRY_CLEAR_MASK);
                let held = m.read8(cat + CREATURE_MODES);
                m.write8(cat + CREATURE_MODES, held & mask);
            }
            let words = m.read_ref(variant + EXPIRY_GONE_TEXT);
            if words.raw() != m.null_ref().raw() {
                let text = m.ref_within(EXPIRY_TEXT_BLOCK, EXPIRY_TEXT);
                let prefix = m.ref_within(NO_LONGER_BLOCK, NO_LONGER);
                let (t, p) = (text.raw(), prefix.raw());
                call_at(
                    m,
                    COPY_TO,
                    &[t as u16, (t >> 16) as u16, p as u16, (p >> 16) as u16],
                );
                let w = words.raw();
                call_at(
                    m,
                    APPEND_TO,
                    &[t as u16, (t >> 16) as u16, w as u16, (w >> 16) as u16],
                );
                let t = text.raw();
                call_at(m, SHOW, &[t as u16, (t >> 16) as u16]);
            }
            if flags & REDRAWS_CREATURES != 0 {
                let terrain = m.read_ref(m.image(TERRAIN));
                let mut alive = m.read_ref(m.image(CREATURES_ALIVE));
                while alive.raw() != m.null_ref().raw() {
                    let stands = m.bytes_of(alive);
                    let offset = u16::from(m.read8(stands + STANDS_ROW))
                        .wrapping_mul(0x64)
                        .wrapping_add(u16::from(m.read8(stands + STANDS_COLUMN)).wrapping_mul(2))
                        .wrapping_add(1);
                    let square = m.bytes_of(m.ref_plus(terrain, offset));
                    let held = m.read8(square);
                    m.write8(square, held | 1);
                    alive = m.read_ref(stands);
                }
            }
            if flags & EXTRA_HERO_WORK != 0 {
                call_at(m, EXTRA_HERO_HELPER, &[]);
            }
        }

        if m.read16(at + RECORD_FLAGS) & SKIPPED_IN_SCAN == 0 {
            break;
        }
        let next = m.read_ref(at);
        let raw = next.raw();
        m.write_arg16(2, raw as u16);
        m.write_arg16(3, (raw >> 16) as u16);
        if raw == m.null_ref().raw() {
            break;
        }
        cursor = next;
    }

    // Unlink the first record alone, hand it back, and freshen the panel.
    let fat = m.bytes_of(first);
    let previous = m.read_ref(fat + RECORD_PREVIOUS);
    let next = m.read_ref(fat);
    if previous.raw() != m.null_ref().raw() {
        let at = m.bytes_of(previous);
        m.write16(at, next.raw() as u16);
        m.write16(at + 2, (next.raw() >> 16) as u16);
    }
    if next.raw() != m.null_ref().raw() {
        let at = m.bytes_of(next) + RECORD_PREVIOUS;
        m.write16(at, previous.raw() as u16);
        m.write16(at + 2, (previous.raw() >> 16) as u16);
    }
    let list = cat + HOLDER_EFFECTS;
    if m.read_ref(list).raw() == first.raw() {
        m.write16(list, next.raw() as u16);
        m.write16(list + 2, (next.raw() >> 16) as u16);
    }
    m.write16(fat, 0);
    m.write16(fat + 2, 0);
    m.write16(fat + RECORD_PREVIOUS, 0);
    m.write16(fat + RECORD_PREVIOUS + 2, 0);
    let gone = first.raw();
    call_at(m, FREE_RECORD, &[gone as u16, (gone >> 16) as u16]);

    if creature.raw() == hero {
        let c = creature.raw();
        call_at(m, REFRESH_PANEL, &[c as u16, (c >> 16) as u16]);
    }
    m.set_reg(Reg::Ax, 0);
}

fn call_at(m: &mut dyn Machine, at: u32, arguments: &[u16]) -> u16 {
    let target = m.ref_at(m.image(at));
    m.call_with(target, arguments)
}

/// Original: MAJIK+0x0E18A (1511:117A), entered by far call, from 12 sites.
///
/// Make a fresh effect and hang it at the head of an item's effect chain,
/// answering the new record.
///
/// Five bare words fill the record -- kind, a strength word, magnitude, tag,
/// handler -- its run flag is cleared, and the head insert is the ordinary
/// doubly-linked one on the chain at the item's effects slot.
pub fn attach_item_effect_abi(m: &mut dyn Machine) {
    let item = m.ref_arg(0);

    let target = m.ref_at(m.image(TAKE_RECORD));
    m.call_with(target, &[]);
    let fresh = m.ref_in(Reg::Dx, Reg::Ax);
    let at = m.bytes_of(fresh);

    m.write16(at + 0x8, m.arg16(2));
    m.write16(at + 0x12, m.arg16(4));
    m.write16(at + 0xE, m.arg16(5));
    m.write16(at + 0xA, m.arg16(6));
    m.write16(at + 0x10, m.arg16(3));
    m.write16(at + 0xC, 0);

    let list = m.bytes_of(item) + ITEM_EFFECTS;
    let head = m.read_ref(list);
    m.write16(at, head.raw() as u16);
    m.write16(at + 2, (head.raw() >> 16) as u16);
    m.write16(at + RECORD_PREVIOUS, 0);
    m.write16(at + RECORD_PREVIOUS + 2, 0);
    let raw = fresh.raw();
    if head.raw() != m.null_ref().raw() {
        let back = m.bytes_of(head) + RECORD_PREVIOUS;
        m.write16(back, raw as u16);
        m.write16(back + 2, (raw >> 16) as u16);
    }
    m.write16(list, raw as u16);
    m.write16(list + 2, (raw >> 16) as u16);
    m.set_ref_result(fresh);
}

/// Everything the item factory calls, spelled as the original spells it: the
/// block each callee's segment starts at, and the offset the call names.
/// The factory's own segment (1511) holds the near helpers it reaches with
/// `push cs; call`, which gives them a far frame without a far call.
const FACTORY_BLOCK: u32 = 0x0_D010;
/// `call 0x117A` -> MAJIK+0x0E18A, attach_item_effect.
const ATTACH_EFFECT: u16 = 0x117A;
/// `call 0x129B` -> MAJIK+0x0E2AB, count_table_entries.
const COUNT_KINDS: u16 = 0x129B;
/// `call 0x121D` -> MAJIK+0x0E22D, count_entries_within_rank.
const COUNT_RANKED_VARIANTS: u16 = 0x121D;
/// `call 0x1249` -> MAJIK+0x0E259, count_paired_entries.
const COUNT_ENCHANTMENTS: u16 = 0x1249;
/// `call 0x12D3` -> MAJIK+0x0E2E3, count_groups_within_rank.
const COUNT_PROPERTY_GROUPS: u16 = 0x12D3;
/// `call 0x134D` -> MAJIK+0x0E35D, position_of_group.
const PROPERTY_GROUP_POSITION: u16 = 0x134D;
/// `lcall 0x1511, 0x1E0B` -> MAJIK+0x0EE1B, append_record.
const APPEND_RECORD: u16 = 0x1E0B;
/// Segment 0C2D, holding the dice pool and the kind search.
const DICE_BLOCK: u32 = 0x0_41D0;
/// `lcall 0xC2D, 0x1753` -> MAJIK+0x05923, roll_dice_pool.
const ROLL_DICE_POOL: u16 = 0x1753;
/// `lcall 0xC2D, 0x2648` -> MAJIK+0x06818, find_record_by_kind.
const FIND_BY_KIND: u16 = 0x2648;
/// `lcall 0xF5E, 0x573` -> MAJIK+0x07A53, roll_die. The segment is the one
/// [`GIVE_UP_BLOCK2`] names.
const ROLL_DIE: u16 = 0x573;
/// `lcall 0x3B8F, 0x342` -> MAJIK+0x33B32, the record-list allocator, in the
/// segment [`REFILL_BLOCK`] names.
const LIST_ALLOCATOR: u16 = 0x342;
/// `lcall 0x29C3, 0xF9` -> MAJIK+0x21C29, make_record.
const MAKE_RECORD_BLOCK: u32 = 0x2_1B30;
const MAKE_RECORD: u16 = 0xF9;

/// The factory's data segment (`mov ax, 0x48BE`), as an image offset. The
/// class tables at [`CLASS_TABLES`] sit 0x4187 into it.
const FACTORY_DATA: u32 = 0x4_0AE0;
/// A kind entry's word of rank flags, nine bytes in (the factory reads it at
/// 0x0E847 and hands it to the variant counter).
const KIND_RANK_FLAGS: u32 = 9;

/// The fields of a variant descriptor the factory reads, past the two words
/// already named ([`DESCRIPTOR_CATEGORIES`], [`DESCRIPTOR_FLAGS`]): the three
/// dice words an armoured variant rolls (base, count, faces as roll_dice_pool
/// takes them), the two bytes every fresh item copies, and the two lists.
const DESCRIPTOR_ARMOUR_COUNT: u32 = 4;
const DESCRIPTOR_ARMOUR_FACES: u32 = 6;
const DESCRIPTOR_ARMOUR_BASE: u32 = 8;
/// The byte the quality derives from -- zero means the plain default -- and
/// its neighbour, copied beside it into the item.
const DESCRIPTOR_GRADE: u32 = 0x13;
const DESCRIPTOR_APPEARANCE: u32 = 0x14;
/// Far pointer to the variant's enchantment slots (words), or null.
const DESCRIPTOR_ENCHANTMENTS: u32 = 0x15;
/// Far pointer to the variant's property slots (words); a zero word ends them.
const DESCRIPTOR_PROPERTIES: u32 = 0x19;

/// Item record fields the factory fills: the clamped level, the quality byte,
/// and the two descriptor bytes stored beside it.
const ITEM_LEVEL: u32 = 8;
const ITEM_QUALITY: u32 = 0xA;
const ITEM_APPEARANCE: u32 = 0xB;
const ITEM_GRADE: u32 = 0xC;

/// Descriptor flag bits (the word at +0x1F): armour dice present -- the same
/// bit later admits the curse roll -- quantity dice present, and the bit
/// whose *absence* sets item flag eight.
const HAS_ARMOUR_DICE: u16 = 0x200;
const HAS_QUANTITY_DICE: u16 = 0x800;
const WITHHOLDS_FLAG_EIGHT: u16 = 0x400;
/// The bit of the paired word (+0x1D) that admits the blessing roll.
const MAY_BE_BLESSED: u16 = 0x400;
/// Item flag bits the factory sets. What eight means has not been read from
/// a consumer; cursed and blessed are the readings the inversion tail gives
/// 0x200 and 0x100.
const ITEM_FLAG_EIGHT: u16 = 8;
const ITEM_CURSED: u16 = 0x200;
const ITEM_BLESSED: u16 = 0x100;

/// The effect kinds the factory attaches, and the tags it files them under.
const EFFECT_ARMOUR: u16 = 0x40A;
const TAG_ARMOUR: u16 = 0x40A;
const EFFECT_ENCHANTMENT: u16 = 4;
const EFFECT_QUANTITY: u16 = 0xA;
const EFFECT_POWER: u16 = 0x9B;
const EFFECT_TO_HIT: u16 = 0x99;
const EFFECT_DAMAGE: u16 = 0x9A;
const TAG_TO_HIT: u16 = 0x408;
const TAG_DAMAGE: u16 = 0x409;
/// The contents kind whose presence makes the inversion tail fire.
const KIND_INVERSION_MARK: u16 = 0x80;

/// An enchantment entry: sixteen bytes each, [`ENCHANTMENTS_START`] into the
/// factory's data segment (image 0x40AEA), indexed by the word a variant's
/// slot names. A magnitude word, then dice in the pool's base/count/faces.
const ENCHANTMENTS_START: u16 = 0xA;
const ENCHANTMENT_BYTES: u16 = 16;
const ENCHANTMENT_MAGNITUDE: u32 = 0;
const ENCHANTMENT_COUNT: u32 = 8;
const ENCHANTMENT_FACES: u32 = 0xA;
const ENCHANTMENT_BASE: u32 = 0xC;

/// A property entry: ten bytes each, [`PROPERTIES_START`] into the factory's
/// data segment (image 0x41156), indexed by a slot word. The first word is
/// the record kind, its top bit meaning the magnitude is the item's LEVEL and
/// the low bits name a master-table variant; the next two words land in the
/// record's handler and tag fields; then a plain magnitude, then the index of
/// a chained entry, zero for none.
const PROPERTIES_START: u16 = 0x676;
const PROPERTY_BYTES: u16 = 10;
const PROPERTY_INTO_HANDLER: u32 = 2;
const PROPERTY_INTO_TAG: u32 = 4;
const PROPERTY_MAGNITUDE: u32 = 6;
const PROPERTY_CHAIN: u32 = 8;
const PROPERTY_NAMES_VARIANT: u16 = 0x8000;
/// The word a named master-table variant (at [`EXPIRY_VARIANTS`], 0x21 bytes
/// each) lends the property record's strength field.
const MASTER_STRENGTH: u16 = 0xB;

/// The factory's own numbers: the level bounds, the level thresholds and
/// divisors of the magic rolls, the d20 and its two cut-offs, the quality
/// arithmetic, and the class band that skips the magic block entirely.
const LEVEL_FLOOR: i16 = 1;
const LEVEL_CEILING: i16 = 0x1E;
const ROLLED_WHEN_MINUS_ONE: u16 = 0xFFFF;
const MAGIC_NEEDS_LEVEL: i16 = 3;
const POWER_LEVEL_DIVISOR: i16 = 4;
const BONUS_LEVEL_DIVISOR: i16 = 3;
const D20: u16 = 0x14;
const ALIGNS_UNDER: i16 = 0xE;
const STOPS_UNDER: i16 = 0xB;
const GRADE_PER_QUALITY: u16 = 10;
const QUALITY_ABOVE_GRADE: u8 = 2;
const DEFAULT_QUALITY: u8 = 0xA;
const QUANTITY_FACES: u16 = 4;
const FIRST_MAGICLESS_CLASS: i16 = 4;
const LAST_MAGICLESS_CLASS: i16 = 6;

/// Call one of the factory's helpers at its true segment split.
fn call_split(m: &mut dyn Machine, block: u32, offset: u16, arguments: &[u16]) -> u16 {
    let target = m.ref_within(block, offset);
    m.call_with(target, arguments)
}

/// Attach one factory effect: strength and handler are nought in all six of
/// the factory's attach sites, so only what varies is passed.
fn attach_factory_effect(m: &mut dyn Machine, item: Ref, kind: u16, magnitude: u16, tag: u16) {
    let raw = item.raw();
    call_split(
        m,
        FACTORY_BLOCK,
        ATTACH_EFFECT,
        &[raw as u16, (raw >> 16) as u16, kind, 0, magnitude, tag, 0],
    );
}

/// Flip a found record's magnitude, as the original's `mul 0xFFFF` does.
fn negate_magnitude(m: &mut dyn Machine, record: Ref) {
    let at = m.bytes_of(record) + RECORD_MAGNITUDE;
    let value = m.read16(at);
    m.write16(at, value.wrapping_neg());
}

/// Find the contents record of one kind under an item, through the machine.
fn find_contents_by_kind(m: &mut dyn Machine, item_at: u32, kind: u16) -> Ref {
    let contents = m.read_ref(item_at + RECORD_CONTENTS).raw();
    call_split(
        m,
        DICE_BLOCK,
        FIND_BY_KIND,
        &[contents as u16, (contents >> 16) as u16, kind],
    );
    m.ref_in(Reg::Dx, Reg::Ax)
}

/// A property entry's linear address. The offset arithmetic is sixteen-bit,
/// as `mov bx, 0x676; add bx, ax` makes it.
fn property_entry(m: &dyn Machine, index: u16) -> u32 {
    let offset = PROPERTIES_START.wrapping_add(index.wrapping_mul(PROPERTY_BYTES));
    m.image(FACTORY_DATA) + u32::from(offset)
}

/// Original: MAJIK+0x0E7C6 (1511:17B6), entered by far call, 597 instructions,
/// 16 callers.
///
/// The item factory. Given a class, a kind (or minus one to roll one), a
/// variant (or a negative to roll one) and a level clamped into 1..=0x1E, it
/// allocates a record, stamps it with what it is, rolls and attaches its
/// effects -- armour, an enchantment when the variant has a table of them,
/// quantity, and for the magic-capable classes a possible curse or blessing
/// with to-hit and damage bonuses -- then builds the chosen property list
/// into the item's contents chain. A cursed item holding the inversion mark
/// gets its power magnitude negated; a blessed one its to-hit and damage.
/// Answers the item in DX:AX, or null when the kind has no variant in rank.
///
/// The rolled kind, variant, enchantment slot and property slot are written
/// back into the caller's argument slots, as the original leaves them.
///
/// Despite the backward jump at 0x0ED3A, the build loop's body runs at most
/// once: its control pointer is zeroed at 0x0ED28 before the only path back,
/// so the continuation-record linking at 0x0E8B4 is unreachable. It is
/// transcribed anyway, faithfully to the listing. (The decode notes read this
/// as a loop over continuation records; the listing says otherwise.)
///
/// Every path charges its exact instruction price: the constants below are
/// the listing's basic-block lengths, accumulated in the order the blocks
/// run. RNG order is load-bearing and is exactly the listing's, including the
/// discarded rolls.
pub fn manufacture_item_abi(m: &mut dyn Machine) {
    // MAJIK+0x0E7C6..0x0E7DA: the frame, and the level ceiling test.
    let mut cost: u64 = 11;

    let class = m.arg16(0);
    let mut kind = m.arg16(1);
    let mut variant = m.arg16(2);

    let mut level = signed(m.arg16(3));
    if level > LEVEL_CEILING {
        cost += 2;
        level = LEVEL_CEILING;
    } else {
        cost += 1;
    }
    cost += 3;
    if level < LEVEL_FLOOR {
        cost += 2;
        level = LEVEL_FLOOR;
    } else {
        cost += 1;
    }
    cost += 1;
    let level_word = level as u16;

    // 0x0E7F3: the class's kind table.
    cost += 8;
    let kinds = m.read_ref(m.image(CLASS_TABLES) + u32::from(class.wrapping_mul(4)));

    // 0x0E80A: a kind of minus one exactly rolls one.
    if kind == ROLLED_WHEN_MINUS_ONE {
        cost += 9;
        let choices = call_split(m, FACTORY_BLOCK, COUNT_KINDS, &[class]);
        let rolled = call_split(m, GIVE_UP_BLOCK2, ROLL_DIE, &[choices]);
        kind = rolled.wrapping_sub(1);
        m.write_arg16(1, kind);
    }

    // 0x0E81D: the kind's variants, through the eleven-byte kind entry.
    cost += 10;
    let kind_entry = m.bytes_of(m.ref_plus(kinds, kind.wrapping_mul(KIND_ENTRY_BYTES)));
    let variants = m.read_ref(kind_entry + KIND_VARIANTS);

    // 0x0E834: a negative variant rolls one of those in rank for the level.
    if signed(variant) < 0 {
        cost += 17;
        let rank_flags = m.read16(kind_entry + KIND_RANK_FLAGS);
        let v = variants.raw();
        let eligible = call_split(
            m,
            FACTORY_BLOCK,
            COUNT_RANKED_VARIANTS,
            &[v as u16, (v >> 16) as u16, level_word, rank_flags],
        );
        if signed(eligible) < 1 {
            // 0x0E864: nothing eligible answers null, through the epilogue.
            cost += 3 + 6;
            m.set_ref_result(m.null_ref());
            m.set_cost(cost);
            return;
        }
        cost += 5;
        let rolled = call_split(m, GIVE_UP_BLOCK2, ROLL_DIE, &[eligible]);
        variant = rolled.wrapping_sub(1);
        m.write_arg16(2, variant);
    }

    // 0x0E876: the variant's descriptor, 0x21 bytes to an entry.
    cost += 10;
    let descriptor = m.ref_plus(variants, variant.wrapping_mul(VARIANT_BYTES));

    let mut item = m.null_ref();
    let mut record = m.null_ref();

    if descriptor.is_null() {
        // 0x0ED32 with both halves nought: straight to the tail -- where the
        // original then reads an uninitialised stack slot as the record. It
        // can only happen when a kind names no variants, which no measured
        // session has done; null stands in for the garbage.
        cost += 3;
    } else {
        cost += 4;
        // 0x0E896: the body of the build loop, run exactly once (see above).
        let direct_exit = 'body: {
            cost += 6;
            call_split(m, REFILL_BLOCK, LIST_ALLOCATOR, &[]);
            record = m.ref_in(Reg::Dx, Reg::Ax);

            if item.is_null() {
                cost += 4;
                item = record;
            } else {
                // 0x0E8B4: link a continuation record onto the chain.
                // Unreachable (the head was nulled seven instructions ago and
                // the body cannot run twice); kept as the listing has it.
                cost += 16;
                let iat = m.bytes_of(item);
                m.write16(
                    iat + ITEM_FLAGS,
                    m.read16(iat + ITEM_FLAGS) | SKIPPED_IN_SCAN,
                );
                let rat = m.bytes_of(record);
                m.write_ref(rat + RECORD_PREVIOUS, item);
                let following = m.read_ref(iat + RECORD_NEXT);
                m.write_ref(rat + RECORD_NEXT, following);
                if !following.is_null() {
                    cost += 7;
                    m.write16(
                        rat + ITEM_FLAGS,
                        m.read16(rat + ITEM_FLAGS) | SKIPPED_IN_SCAN,
                    );
                    m.write_ref(m.bytes_of(following) + RECORD_PREVIOUS, record);
                }
                cost += 5;
                m.write_ref(iat + RECORD_NEXT, record);
            }

            // 0x0E912: stamp the record with what it is.
            cost += 16;
            let rat = m.bytes_of(record);
            let dat = m.bytes_of(descriptor);
            m.write16(rat + ITEM_LEVEL, level_word);
            m.write8(rat + ITEM_APPEARANCE, m.read8(dat + DESCRIPTOR_APPEARANCE));
            m.write8(rat + ITEM_GRADE, m.read8(dat + DESCRIPTOR_GRADE));
            m.write8(rat + ITEM_VARIANT, variant as u8);
            m.write8(rat + ITEM_CLASS, class as u8);
            m.write8(rat + ITEM_KIND, kind as u8);

            // 0x0E94A: an armoured variant rolls its dice.
            cost += 3;
            if m.read16(dat + DESCRIPTOR_FLAGS) & HAS_ARMOUR_DICE != 0 {
                cost += 20;
                let dice = [
                    m.read16(dat + DESCRIPTOR_ARMOUR_BASE),
                    m.read16(dat + DESCRIPTOR_ARMOUR_COUNT),
                    m.read16(dat + DESCRIPTOR_ARMOUR_FACES),
                ];
                let rolled = call_split(m, DICE_BLOCK, ROLL_DICE_POOL, &dice);
                attach_factory_effect(m, record, EFFECT_ARMOUR, rolled, TAG_ARMOUR);
            }

            // 0x0E98A: a negative fifth argument rolls an enchantment slot,
            // doubled because the slots are word pairs.
            cost += 2;
            let mut enchant_slot = m.arg16(4);
            if signed(enchant_slot) < 0 {
                cost += 9;
                let d = descriptor.raw();
                let pairs = call_split(
                    m,
                    FACTORY_BLOCK,
                    COUNT_ENCHANTMENTS,
                    &[d as u16, (d >> 16) as u16, level_word],
                );
                enchant_slot = if pairs != 0 {
                    cost += 6;
                    let rolled = call_split(m, GIVE_UP_BLOCK2, ROLL_DIE, &[pairs]);
                    rolled.wrapping_sub(1).wrapping_mul(2)
                } else {
                    cost += 1;
                    0
                };
                cost += 1;
                m.write_arg16(4, enchant_slot);
            }

            // 0x0E9B5: the quality byte, from the grade or the default, plus
            // a roll of the stamped level.
            cost += 3;
            let grade = m.read8(dat + DESCRIPTOR_GRADE);
            if grade != 0 {
                cost += 9;
                let quality = (u16::from(grade) / GRADE_PER_QUALITY) as u8;
                m.write8(
                    rat + ITEM_QUALITY,
                    quality.wrapping_add(QUALITY_ABOVE_GRADE),
                );
            } else {
                cost += 2;
                m.write8(rat + ITEM_QUALITY, DEFAULT_QUALITY);
            }
            cost += 6;
            let stamped = m.read16(rat + ITEM_LEVEL);
            let rolled = call_split(m, GIVE_UP_BLOCK2, ROLL_DIE, &[stamped]);
            m.write8(
                rat + ITEM_QUALITY,
                m.read8(rat + ITEM_QUALITY).wrapping_add(rolled as u8),
            );

            // 0x0E9F2: the enchantment named by the chosen slot.
            cost += 4;
            let enchantments = m.read_ref(dat + DESCRIPTOR_ENCHANTMENTS);
            if !enchantments.is_null() {
                cost += 36;
                let slot = m.bytes_of(m.ref_plus(enchantments, enchant_slot.wrapping_mul(2)));
                let index = m.read16(slot);
                let offset = ENCHANTMENTS_START.wrapping_add(index.wrapping_mul(ENCHANTMENT_BYTES));
                let entry = m.image(FACTORY_DATA) + u32::from(offset);
                let dice = [
                    m.read16(entry + ENCHANTMENT_BASE),
                    m.read16(entry + ENCHANTMENT_COUNT),
                    m.read16(entry + ENCHANTMENT_FACES),
                ];
                let rolled = call_split(m, DICE_BLOCK, ROLL_DICE_POOL, &dice);
                m.write8(
                    rat + ITEM_QUALITY,
                    m.read8(rat + ITEM_QUALITY).wrapping_add(rolled as u8),
                );
                let magnitude = m.read16(entry + ENCHANTMENT_MAGNITUDE);
                attach_factory_effect(m, record, EFFECT_ENCHANTMENT, magnitude, 0);
            }

            // 0x0EA60: quantity dice, the count being the flag word's low byte.
            cost += 3;
            if m.read16(dat + DESCRIPTOR_FLAGS) & HAS_QUANTITY_DICE != 0 {
                cost += 22;
                let count = m.read16(dat + DESCRIPTOR_FLAGS) & 0xFF;
                let rolled = call_split(m, DICE_BLOCK, ROLL_DICE_POOL, &[0, count, QUANTITY_FACES]);
                attach_factory_effect(m, record, EFFECT_QUANTITY, rolled, 0);
            }

            // 0x0EA9E: flag eight goes on unless the descriptor withholds it.
            cost += 3;
            if m.read16(dat + DESCRIPTOR_FLAGS) & WITHHOLDS_FLAG_EIGHT == 0 {
                cost += 2;
                m.write16(
                    rat + ITEM_FLAGS,
                    m.read16(rat + ITEM_FLAGS) | ITEM_FLAG_EIGHT,
                );
            }

            // 0x0EAB2: classes four to six skip the whole magic block.
            let sclass = signed(class);
            if sclass < FIRST_MAGICLESS_CLASS {
                cost += 2;
            } else if sclass > LAST_MAGICLESS_CLASS {
                cost += 4;
            } else {
                cost += 5;
                break 'body false;
            }

            // 0x0EAC1: the curse roll, behind the same bit as the armour dice.
            cost += 3;
            if m.read16(dat + DESCRIPTOR_FLAGS) & HAS_ARMOUR_DICE != 0 {
                cost += 6;
                let d20 = call_split(m, GIVE_UP_BLOCK2, ROLL_DIE, &[D20]);
                if signed(d20) < ALIGNS_UNDER {
                    cost += 4;
                    m.write16(rat + ITEM_FLAGS, m.read16(rat + ITEM_FLAGS) | ITEM_CURSED);
                    let magnitude = if level < MAGIC_NEEDS_LEVEL {
                        cost += 2;
                        0
                    } else {
                        cost += 8;
                        call_split(
                            m,
                            GIVE_UP_BLOCK2,
                            ROLL_DIE,
                            &[(level / POWER_LEVEL_DIVISOR) as u16],
                        )
                    };
                    cost += 14;
                    attach_factory_effect(m, record, EFFECT_POWER, magnitude, TAG_ARMOUR);
                    cost += 6;
                    let d20 = call_split(m, GIVE_UP_BLOCK2, ROLL_DIE, &[D20]);
                    if signed(d20) < STOPS_UNDER {
                        cost += 1;
                        break 'body true;
                    }
                }
            }

            // 0x0EB2C: the blessing roll, behind the paired flag word.
            cost += 3;
            if m.read16(dat + DESCRIPTOR_CATEGORIES) & MAY_BE_BLESSED == 0 {
                cost += 1;
            } else {
                cost += 6;
                let d20 = call_split(m, GIVE_UP_BLOCK2, ROLL_DIE, &[D20]);
                if signed(d20) >= ALIGNS_UNDER {
                    cost += 1;
                } else {
                    cost += 4;
                    m.write16(rat + ITEM_FLAGS, m.read16(rat + ITEM_FLAGS) | ITEM_BLESSED);
                    let magnitude = if level < MAGIC_NEEDS_LEVEL {
                        cost += 2;
                        0
                    } else {
                        cost += 11;
                        let rolled =
                            call_split(m, GIVE_UP_BLOCK2, ROLL_DIE, &[BONUS_LEVEL_DIVISOR as u16]);
                        rolled
                            .wrapping_add((level / BONUS_LEVEL_DIVISOR) as u16)
                            .wrapping_mul(2)
                    };
                    cost += 14;
                    attach_factory_effect(m, record, EFFECT_TO_HIT, magnitude, TAG_TO_HIT);
                    cost += 2;
                    let magnitude = if level < MAGIC_NEEDS_LEVEL {
                        cost += 2;
                        0
                    } else {
                        cost += 8;
                        call_split(
                            m,
                            GIVE_UP_BLOCK2,
                            ROLL_DIE,
                            &[(level / BONUS_LEVEL_DIVISOR) as u16],
                        )
                    };
                    cost += 14;
                    attach_factory_effect(m, record, EFFECT_DAMAGE, magnitude, TAG_DAMAGE);
                    cost += 6;
                    let d20 = call_split(m, GIVE_UP_BLOCK2, ROLL_DIE, &[D20]);
                    if signed(d20) < STOPS_UNDER {
                        cost += 1;
                        break 'body true;
                    }
                }
            }

            // 0x0EBDA: a negative sixth argument rolls a property slot.
            cost += 2;
            let mut property_slot = m.arg16(5);
            if signed(property_slot) < 0 {
                cost += 9;
                let d = descriptor.raw();
                let groups = call_split(
                    m,
                    FACTORY_BLOCK,
                    COUNT_PROPERTY_GROUPS,
                    &[d as u16, (d >> 16) as u16, level_word],
                );
                if groups == 0 {
                    cost += 1;
                    break 'body true;
                }
                cost += 11;
                let rolled = call_split(m, GIVE_UP_BLOCK2, ROLL_DIE, &[groups]);
                property_slot = call_split(
                    m,
                    FACTORY_BLOCK,
                    PROPERTY_GROUP_POSITION,
                    &[d as u16, (d >> 16) as u16, rolled],
                );
                m.write_arg16(5, property_slot);
            }

            // 0x0EC11: walk the property slots from the chosen one, making a
            // record for each entry -- and each entry chained after it -- and
            // hanging them on the item's contents.
            cost += 9;
            let properties = m.read_ref(dat + DESCRIPTOR_PROPERTIES);
            let mut cursor = m.ref_plus(properties, property_slot.wrapping_mul(2));
            loop {
                let index = m.read16(m.bytes_of(cursor));
                if index == 0 {
                    cost += 3;
                    break;
                }
                // The walk test and jump, the entry lookup, its liveness test.
                cost += 4 + 11 + 4;
                let mut entry = property_entry(m, index);
                loop {
                    cost += 8;
                    let word = m.read16(entry);
                    let names_variant = word & PROPERTY_NAMES_VARIANT != 0;
                    let into_handler = m.read16(entry + PROPERTY_INTO_HANDLER);
                    let into_tag = m.read16(entry + PROPERTY_INTO_TAG);
                    cost += 2;
                    let magnitude = if names_variant {
                        level_word
                    } else {
                        m.read16(entry + PROPERTY_MAGNITUDE)
                    };
                    cost += 3;
                    let strength = if names_variant {
                        cost += 10;
                        let master = (word & !PROPERTY_NAMES_VARIANT)
                            .wrapping_mul(EXPIRY_VARIANT_BYTES)
                            .wrapping_add(MASTER_STRENGTH);
                        m.read16(m.image(EXPIRY_VARIANTS) + u32::from(master))
                    } else {
                        cost += 1;
                        0
                    };
                    cost += 7;
                    call_split(
                        m,
                        MAKE_RECORD_BLOCK,
                        MAKE_RECORD,
                        &[word, strength, magnitude, into_tag, into_handler],
                    );
                    let fresh = m.ref_in(Reg::Dx, Reg::Ax).raw();

                    cost += 3;
                    let chain = m.read16(entry + PROPERTY_CHAIN);
                    let slot = m.ref_plus(record, RECORD_CONTENTS as u16).raw();
                    let chained = u16::from(chain != 0);
                    let arguments = [
                        slot as u16,
                        (slot >> 16) as u16,
                        fresh as u16,
                        (fresh >> 16) as u16,
                        chained,
                    ];
                    if chain != 0 {
                        cost += 22 + 4;
                        call_split(m, FACTORY_BLOCK, APPEND_RECORD, &arguments);
                        entry = property_entry(m, chain);
                    } else {
                        cost += 13 + 3;
                        call_split(m, FACTORY_BLOCK, APPEND_RECORD, &arguments);
                        break;
                    }
                }
                cost += 1;
                cursor = m.ref_plus(cursor, 2);
            }
            break 'body false;
        };

        if !direct_exit {
            // 0x0ED28: the spent control pointer is zeroed, and the loop test
            // sees it.
            cost += 2 + 3;
        }
    }

    // 0x0ED3D: the inversion tail, reading the last record built.
    cost += 3;
    let rat = m.bytes_of(record);
    let flags = m.read16(rat + ITEM_FLAGS);
    if flags & ITEM_CURSED != 0 {
        cost += 8;
        let mark = find_contents_by_kind(m, rat, KIND_INVERSION_MARK);
        if mark.is_null() {
            cost += 1;
        } else {
            cost += 10;
            let power = find_contents_by_kind(m, rat, EFFECT_POWER);
            cost += 3;
            if !power.is_null() {
                cost += 5;
                negate_magnitude(m, power);
            }
        }
    } else {
        cost += 3;
        if flags & ITEM_BLESSED == 0 {
            cost += 1;
        } else {
            cost += 8;
            let mark = find_contents_by_kind(m, rat, KIND_INVERSION_MARK);
            if !mark.is_null() {
                cost += 11;
                let to_hit = find_contents_by_kind(m, rat, EFFECT_TO_HIT);
                if !to_hit.is_null() {
                    cost += 5;
                    negate_magnitude(m, to_hit);
                }
                cost += 9;
                let damage = find_contents_by_kind(m, rat, EFFECT_DAMAGE);
                cost += 3;
                if !damage.is_null() {
                    cost += 5;
                    negate_magnitude(m, damage);
                }
            }
        }
    }

    // 0x0EE0E: the item into DX:AX, and the epilogue.
    cost += 2 + 6;
    m.set_ref_result(item);
    m.set_cost(cost);
}

/// A template effect's kind word: the top bit says the low fifteen bits index
/// the master variant table (the one the expiry reads at `EXPIRY_VARIANTS`),
/// whose entry then supplies the effect's defaults -- a strength word and a
/// handler word.
const KIND_INDEXES_VARIANTS: u16 = 0x8000;
const VARIANT_STRENGTH: u32 = 0xB;
const VARIANT_HANDLER: u32 = 0xD;
/// The three words of a template: kind, a handler that wins when non-zero, and
/// the tag. Callers keep tables of these, six bytes apart.
const TEMPLATE_KIND: u32 = 0;
const TEMPLATE_HANDLER: u32 = 2;
const TEMPLATE_TAG: u32 = 4;

/// Original: MAJIK+0x0F8AB (1758:042B), entered by far call, from 4 sites.
///
/// Make an effect from a three-word template and hang it at the head of a
/// holder's effect chain, with the magnitude passed separately. The callers
/// walk species tables of such templates, so this runs hundreds of times as
/// creatures are made.
///
/// The template's handler word wins when it is non-zero. Otherwise a kind
/// with its top bit set brings its variant's own handler, and a plain kind
/// leaves the handler as the allocator cleared it. The strength is the
/// variant's for a top-bit kind and explicitly zero for a plain one, and the
/// head insert is the ordinary doubly-linked one. Always answers zero.
pub fn attach_effect_from_template_abi(m: &mut dyn Machine) {
    // The exact instruction price of the path taken, counted from the
    // listing: twenty-two from entry through the first branch, and each
    // branch's own below.
    let mut cost: u64 = 22;
    let holder = m.ref_arg(0);
    let template = m.ref_arg(2);
    let magnitude = m.arg16(4);

    let target = m.ref_at(m.image(TAKE_RECORD));
    m.call_with(target, &[]);
    let fresh = m.ref_in(Reg::Dx, Reg::Ax);
    let at = m.bytes_of(fresh);
    let given = m.bytes_of(template);

    let kind = m.read16(given + TEMPLATE_KIND);
    m.write16(at + RECORD_KIND, kind);
    m.write16(at + RECORD_MAGNITUDE, magnitude);
    m.write16(at + RECORD_TAG, m.read16(given + TEMPLATE_TAG));

    // The variant the kind names, the offset folded in sixteen bits as the
    // original's multiply is.
    let variant = m.image(EXPIRY_VARIANTS)
        + u32::from((kind & !KIND_INDEXES_VARIANTS).wrapping_mul(EXPIRY_VARIANT_BYTES));
    let handler = m.read16(given + TEMPLATE_HANDLER);
    if handler != 0 {
        m.write16(at + RECORD_HANDLER, handler);
        cost += 4;
    } else if kind & KIND_INDEXES_VARIANTS != 0 {
        m.write16(at + RECORD_HANDLER, m.read16(variant + VARIANT_HANDLER));
        cost += 3 + 10;
    } else {
        cost += 3;
    }
    if kind & KIND_INDEXES_VARIANTS != 0 {
        m.write16(at + RECORD_STRENGTH, m.read16(variant + VARIANT_STRENGTH));
        cost += 3 + 11;
    } else {
        m.write16(at + RECORD_STRENGTH, 0);
        cost += 3 + 2;
    }
    m.write16(at + RECORD_FLAGS, 0);

    // The doubly-linked head insert on the holder's chain, and the exit.
    let list = m.bytes_of(holder) + HOLDER_EFFECTS;
    let head = m.read_ref(list);
    m.write_ref(at, head);
    m.write16(at + RECORD_PREVIOUS, 0);
    m.write16(at + RECORD_PREVIOUS + 2, 0);
    cost += 14;
    if head.raw() != m.null_ref().raw() {
        m.write_ref(m.bytes_of(head) + RECORD_PREVIOUS, fresh);
        cost += 6;
    }
    m.write_ref(list, fresh);
    cost += 10;

    m.set_cost(cost);
    m.set_reg(Reg::Ax, 0);
}
