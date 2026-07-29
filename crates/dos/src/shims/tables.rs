//! Counting entries in the game's tables.
//!
//! Each of these walks a table with a fixed stride until it meets a stopping
//! condition, and returns how many entries it passed. The original steps a far
//! pointer along by adding to its offset half; here the walk is an index, which
//! is the same arithmetic without the pointer.

use crate::shims::machine::{signed, Machine, Reg};

/// Where the collected list is written, as a load-image offset, and how wide
/// one slot is: a reference and a word.
const COLLECTED: u32 = 0x4_9314;
const COLLECTED_STRIDE: u32 = 6;
const COLLECTED_MARK: u32 = 4;
/// How many will fit. The slot past the last is cleared as a terminator, so the
/// table must hold one more than this.
const MOST_COLLECTED: u16 = 20;

/// Where the list to walk hangs off the thing handed in, and the two fields
/// each record is judged by.
const HOLDER_LIST: u32 = 8;
const RECORD_STATUS: u32 = 8;
const RECORD_QUALITIES: u32 = 0x10;
/// A record is eligible only with this bit set.
const STATUS_ELIGIBLE: u16 = 0x8000;

/// Where the tables of records live, as a load-image offset, and the stride of
/// the table that is indexed by a caller's number.
const INDEXED_TABLES: u32 = 0x4_4C67;
const INDEXED_TABLE_STRIDE: u32 = 4;

/// Strides of the three tables walked here, as the original's additions spell
/// them.
const RANKED_ENTRY_STRIDE: u32 = 0x21;
const SHORT_ENTRY_STRIDE: u32 = 0xB;
const PAIR_STRIDE: u32 = 2;

/// The byte within a ranked entry holding its rank.
const ENTRY_RANK: u32 = 0x12;

/// A second family of tables: one descriptor per kind, each naming a table of
/// entries and how many of them there are.
const KIND_TABLES: u32 = 0x4_8E94;
const KIND_TABLE_STRIDE: u32 = 12;
/// Within a kind descriptor: the entries, then how many there are.
const KIND_ENTRIES: u32 = 0;
const KIND_COUNT: u32 = 4;
/// Stride of those entries, and the byte within one holding its rank.
const KIND_ENTRY_STRIDE: u32 = 0x32;
const KIND_ENTRY_RANK: u32 = 0x15;
/// Where an entry keeps the table hanging off it. There are two of them.
const ENTRY_TABLE: u32 = 0x15;
const ENTRY_GROUPED_TABLE: u32 = 0x19;

/// Descriptors, looked up by the numbers a grouped table holds.
const DESCRIPTORS: u32 = 0x4_1156;
const DESCRIPTOR_STRIDE: u32 = 10;
/// The word within a descriptor holding its rank.
const DESCRIPTOR_RANK: u32 = 6;

/// Step to the end of the group the cursor is in, and past its terminator.
///
/// A grouped table is runs of words separated by single zeros. The original
/// spells this out at each use; it is the same three instructions every time.
fn skip_group(m: &dyn Machine, cursor: &mut u32) {
    while m.read16(*cursor) != 0 {
        *cursor += PAIR_STRIDE;
    }
    *cursor += PAIR_STRIDE;
}

/// Original: MAJIK+0x0E22D (1511:121D), entered by far call, 122 times.
///
/// Count entries whose rank is within the given limit, stopping at a maximum.
///
/// Both tests are signed and they differ: the rank is compared with `jg`, so an
/// entry exactly at the limit still counts, while the maximum is compared with
/// `jl`, so the count stops *before* reaching it. The table is not required to
/// end -- the maximum is the only thing that guarantees the walk terminates.
///
/// It also leaves the caller's pointer argument advanced to where it stopped,
/// which is not incidental: the original walks that stack slot rather than a
/// register, and a caller could read it back.
pub fn count_entries_within_rank_abi(m: &mut dyn Machine) {
    let Some(table) = m.pointer_arg(0) else {
        m.set_reg(Reg::Ax, 0);
        return;
    };
    let limit = signed(m.arg16(2));
    let most = signed(m.arg16(3));

    let mut counted: i16 = 0;
    loop {
        let at = table + (counted as u32).wrapping_mul(RANKED_ENTRY_STRIDE);
        let rank = i16::from(m.read8(at + ENTRY_RANK));
        if rank > limit || counted >= most {
            break;
        }
        counted += 1;
    }
    // The original steps the caller's own copy of the pointer, so it is left
    // pointing at the entry the walk stopped on.
    m.advance_pointer_arg(0, (counted as u32).wrapping_mul(RANKED_ENTRY_STRIDE));
    m.set_reg(Reg::Ax, counted as u16);
}

/// Original: MAJIK+0x0E259 (1511:1249), entered by far call, 122 times.
///
/// Count the entries in the table hanging off an entry.
///
/// The table is words, and a zero word ends it -- but the walk skips one word
/// past a zero and looks again, so a single zero is a separator rather than a
/// terminator and only a run of them stops the count. An entry with no table at
/// all counts as none.
pub fn count_paired_entries_abi(m: &mut dyn Machine) {
    let Some(entry) = m.pointer_arg(0) else {
        m.set_reg(Reg::Ax, 0);
        return;
    };
    let Some(mut cursor) = m.read_pointer(entry + ENTRY_TABLE) else {
        m.set_reg(Reg::Ax, 0);
        return;
    };

    let mut counted: u16 = 0;
    while m.read16(cursor) != 0 {
        cursor += PAIR_STRIDE;
        counted += 1;
        if m.read16(cursor) == 0 {
            cursor += PAIR_STRIDE;
        }
    }
    m.set_reg(Reg::Ax, counted);
}

/// Original: MAJIK+0x0E2AB (1511:129B), entered by far call, 64 times from 3
/// sites.
///
/// Count the entries in the numbered table, which ends at the first entry whose
/// leading byte is zero.
pub fn count_table_entries_abi(m: &mut dyn Machine) {
    let which = u32::from(m.arg16(0));
    let Some(table) =
        m.read_pointer(m.image(INDEXED_TABLES) + which.wrapping_mul(INDEXED_TABLE_STRIDE))
    else {
        m.set_reg(Reg::Ax, 0);
        return;
    };

    let mut counted: u16 = 0;
    while m.read8(table + u32::from(counted).wrapping_mul(SHORT_ENTRY_STRIDE)) != 0 {
        counted += 1;
    }
    m.set_reg(Reg::Ax, counted);
}

/// Original: MAJIK+0x0E2E3 (1511:12D3), entered by far call, 108 times.
///
/// Count the groups whose first entry ranks within the limit.
///
/// Only the first word of each group is looked at -- the rest are skipped
/// without being examined -- so a group is judged entirely by what it starts
/// with. And the walk *stops* at the first group that ranks too high rather
/// than skipping it, so this is a count of the leading run, not of all
/// qualifying groups. A group that would qualify but sits behind one that does
/// not is never reached.
pub fn count_groups_within_rank_abi(m: &mut dyn Machine) {
    let counted = (|| {
        let entry = m.pointer_arg(0)?;
        let mut cursor = m.read_pointer(entry + ENTRY_GROUPED_TABLE)?;
        let limit = signed(m.arg16(2));

        let mut counted: u16 = 0;
        while m.read16(cursor) != 0 {
            let descriptor = m.image(DESCRIPTORS) + u32::from(m.read16(cursor)) * DESCRIPTOR_STRIDE;
            if signed(m.read16(descriptor + DESCRIPTOR_RANK)) > limit {
                break;
            }
            counted += 1;
            skip_group(m, &mut cursor);
        }
        Some(counted)
    })()
    .unwrap_or(0);
    m.set_reg(Reg::Ax, counted);
}

/// Original: MAJIK+0x0E35D (1511:134D), entered by far call, 90 times.
///
/// Where the numbered group starts, counted in words from the beginning of the
/// table.
///
/// Groups are numbered from one. The terminator between groups is counted as a
/// word, so the answer is a position in the table as stored rather than a count
/// of the entries before it. A number past the end answers zero, which is
/// indistinguishable from the first group -- the original offers no way to tell
/// those apart, and neither does this.
pub fn position_of_group_abi(m: &mut dyn Machine) {
    let position = (|| {
        let entry = m.pointer_arg(0)?;
        let mut cursor = m.read_pointer(entry + ENTRY_GROUPED_TABLE)?;
        let wanted = m.arg16(2);

        let mut position: u16 = 0;
        let mut group: u16 = 1;
        while m.read16(cursor) != 0 {
            if group == wanted {
                return Some(position);
            }
            while m.read16(cursor) != 0 {
                position += 1;
                cursor += PAIR_STRIDE;
            }
            // The terminator counts too.
            position += 1;
            group += 1;
            cursor += PAIR_STRIDE;
        }
        Some(0)
    })()
    .unwrap_or(0);
    m.set_reg(Reg::Ax, position);
}

/// Original: MAJIK+0x0FA7F (1758:05FF), entered by far call, 32 times from 4
/// sites.
///
/// Count the entries of a kind whose rank is within the limit.
///
/// The same shape as [`count_entries_within_rank`], but the bound comes from
/// the kind's own descriptor rather than the caller, and it is re-read on every
/// pass -- the original recomputes the descriptor address each time round the
/// loop rather than holding it. That only matters if something could change it
/// mid-walk, which nothing here does, so the port reads it once.
pub fn count_kind_entries_within_rank_abi(m: &mut dyn Machine) {
    let kind = u32::from(m.arg16(0));
    let limit = signed(m.arg16(1));
    let descriptor = m.image(KIND_TABLES) + kind.wrapping_mul(KIND_TABLE_STRIDE);

    let counted = match m.read_pointer(descriptor + KIND_ENTRIES) {
        None => 0,
        Some(entries) => {
            let most = signed(m.read16(descriptor + KIND_COUNT));
            let mut counted: i16 = 0;
            loop {
                let at = entries + (counted as u32).wrapping_mul(KIND_ENTRY_STRIDE);
                if i16::from(m.read8(at + KIND_ENTRY_RANK)) > limit || most <= counted {
                    break;
                }
                counted += 1;
            }
            counted as u16
        }
    };
    m.set_reg(Reg::Ax, counted);
}

/// Original: MAJIK+0x0D5D1 (1511:05C1), entered by far call, 31 times from 6
/// sites.
///
/// Clear a run of bytes.
///
/// The count is signed and tested before the first write, so a count of zero or
/// less clears nothing rather than wrapping into a very long run. The caller's
/// pointer is left past the end of what was cleared.
pub fn clear_bytes_abi(m: &mut dyn Machine) {
    let count = signed(m.arg16(2));
    if let Some(at) = m.pointer_arg(0) {
        for i in 0..count.max(0) {
            m.write8(at + i as u32, 0);
        }
    }
    m.advance_pointer_arg(0, count.max(0) as u32);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x11D39 (1758:28B9), entered by far call, 4 times.
///
/// Gather the eligible records into a numbered table, and answer how many.
///
/// Two tests, and they differ. The status is a single bit -- set or not. The
/// qualities are a mask and the record must carry *all* of them: the original
/// ands them together and compares against the request, so a record with some
/// of the asked-for qualities is refused exactly like one with none.
///
/// At most twenty are taken. The slot after the last is cleared, so a reader
/// can stop at the blank without being told the count -- and that blank is
/// written even when the table is full, which is why it holds twenty-one.
pub fn collect_eligible_records_abi(m: &mut dyn Machine) {
    let holder = m.ref_arg(0);
    let wanted = m.arg16(2);

    let mut collected: u16 = 0;
    let mut cursor = m.read_ref(m.bytes_of(holder) + HOLDER_LIST);

    while let Some(record) = cursor.non_null() {
        if collected >= MOST_COLLECTED {
            break;
        }
        let at = m.bytes_of(record);
        let eligible = m.read16(at + RECORD_STATUS) & STATUS_ELIGIBLE != 0
            && m.read16(at + RECORD_QUALITIES) & wanted == wanted;

        if eligible {
            let slot = m.image(COLLECTED) + u32::from(collected) * COLLECTED_STRIDE;
            m.write_ref(slot, record);
            m.write16(slot + COLLECTED_MARK, 0);
            collected += 1;
        }
        cursor = m.read_ref(at + 0);
    }

    // The blank that ends the table.
    let slot = m.image(COLLECTED) + u32::from(collected) * COLLECTED_STRIDE;
    m.write_ref(slot, m.null_ref());
    m.write16(slot + COLLECTED_MARK, 0);

    m.set_reg(Reg::Ax, collected);
}

/// A third family of descriptors, five bytes each with the rank last.
const SHORT_DESCRIPTORS: u32 = 0x4_5D50;
const SHORT_DESCRIPTOR_STRIDE: u32 = 5;
const SHORT_DESCRIPTOR_RANK: u32 = 4;
/// Where the table of numbers hangs off the thing handed in.
const HOLDER_NUMBERS: u32 = 4;

/// Original: MAJIK+0x0FAD1 (1758:0651), entered by far call, twice from 3
/// sites.
///
/// Count the leading entries whose descriptor ranks within the limit.
///
/// The table holds numbers, not descriptors: each is multiplied out into a
/// descriptor to find its rank. Two things end the count -- a zero entry, or
/// the first rank above the limit -- and neither is distinguished in the
/// answer, so a caller cannot tell a short table from a table that got too
/// expensive.
pub fn count_numbered_within_rank_abi(m: &mut dyn Machine) {
    let counted = (|| {
        let holder = m.pointer_arg(0)?;
        let mut cursor = m.read_pointer(holder + HOLDER_NUMBERS)?;
        let limit = signed(m.arg16(2));

        let mut counted: u16 = 0;
        loop {
            let number = m.read16(cursor);
            if number == 0 {
                break;
            }
            let descriptor =
                m.image(SHORT_DESCRIPTORS) + u32::from(number) * SHORT_DESCRIPTOR_STRIDE;
            let rank = i16::from(m.read8(descriptor + SHORT_DESCRIPTOR_RANK));
            if rank > limit {
                break;
            }
            cursor += PAIR_STRIDE;
            counted += 1;
        }
        Some(counted)
    })()
    .unwrap_or(0);
    m.set_reg(Reg::Ax, counted);
}
