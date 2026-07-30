//! Runtime-library routines Turbo C linked into the program.
//!
//! Several of these exist only because the original had to address memory in
//! segments. Written against flat memory they collapse to almost nothing --
//! see [`far_pointers_equal`] -- which is the clearest evidence that porting
//! is not the same as transliterating.
//!
//! These are not game logic, but they run constantly and they are the simplest
//! things in the binary, which makes them the right place to prove the
//! porting mechanism before anything subtle depends on it.

use crate::shims::machine::{signed, Flag, Machine, Ref, Reg};

/// Original: MAJIK+0x03F66, entered by far call, 14,854 times from 5 sites in
/// a short session.
///
/// Turbo C's 32-bit multiply helper. The original receives one operand in
/// DX:AX and the other in CX:BX, and works in three 16-bit partial products
/// because an 8086 has no wider multiply: the two cross terms only contribute
/// to the upper half, so their own upper halves are discarded and the whole
/// thing is a truncating 32-bit multiply.

/// The original takes one operand in DX:AX and the other in CX:BX.
pub fn long_multiply_abi(m: &mut dyn Machine) {
    let a = (u32::from(m.reg(Reg::Dx)) << 16) | u32::from(m.reg(Reg::Ax));
    let b = (u32::from(m.reg(Reg::Cx)) << 16) | u32::from(m.reg(Reg::Bx));
    let result = port::runtime::long_multiply(a, b);
    m.set_reg(Reg::Ax, result as u16);
    m.set_reg(Reg::Dx, (result >> 16) as u16);
}

/// Where the seed lives, as an offset into the load image.
///
/// The original reaches it through a segment the linker fixed up; naming it by
/// its place in the file says the same thing without a segment.
const RANDOM_SEED: u32 = 0x5_3400;

/// The program's own static data, as an offset into the load image.
///
/// The original reaches it by loading a segment the linker fixed up; that
/// segment resolves to this offset, so naming the offset says the same thing
/// without a segment ever appearing.
pub const PROGRAM_DATA: u32 = 0x3_FE30;

/// A word the runtime hands back to whoever asks for it next, then forgets.
/// What it holds has not been identified yet -- the two functions below are
/// named for what they do to it, not for a meaning that has not been earned.
const PENDING_WORD: u32 = 0x2AE;
const PENDING_READY: u32 = 0x291;
const PENDING_SOURCE: u32 = 0x298;

/// Original: MAJIK+0x03F45 (0810:3F45), entered by far call, 907 times from
/// 10 sites.
///
/// Compare two pointers, answering in carry and zero as `cmp` would.
///
/// This is the routine that most repays being ported rather than
/// transliterated. The original cannot simply compare, because the same byte
/// has many segment-and-offset spellings, so it normalises both -- carrying
/// the top twelve bits of each offset into the segment and keeping the low
/// four -- and compares in two halves, segment first. Against flat memory
/// there is nothing to normalise and the whole routine is one comparison of
/// two integers, which gives the same carry and zero because the kept nibble
/// is always smaller than the weight of the segment step.
///
/// It answers in *both* flags, not just zero: of the fifteen call sites, eight
/// follow it with `jne` and three with `je`, but four use `ja`, `jb` or `jae`,
/// which read carry. A port that set only the zero flag left those four
/// branching on a stale carry, and the program died in its own startup.
pub fn compare_pointers_abi(m: &mut dyn Machine) {
    let a = ((u32::from(m.reg(Reg::Dx)) << 4).wrapping_add(u32::from(m.reg(Reg::Ax)))) & 0xF_FFFF;
    let b = ((u32::from(m.reg(Reg::Cx)) << 4).wrapping_add(u32::from(m.reg(Reg::Bx)))) & 0xF_FFFF;
    m.set_flag(Flag::Carry, a < b);
    m.set_flag(Flag::Zero, a == b);
}

/// The multiplier and increment of Borland's linear congruential generator,
/// as they appear as immediates in the original.
const RANDOM_MULTIPLIER: u32 = 0x015A_4E35;
const RANDOM_INCREMENT: u32 = 1;

/// Original: MAJIK+0x03F00E, entered by far call, 14,850 times from 21 sites.
///
/// `rand`. Advances the stored seed and returns its upper half with the sign
/// bit masked off, which is what gives the documented range of 0 to 32767.
/// The original reaches its seed through a fixed data segment and calls
/// [`long_multiply`] to do the arithmetic.
///
/// Returns the new seed alongside the value, so the caller decides where the
/// seed lives rather than this function reaching for it.

/// Advance the stored seed and hand back the next value.
///
/// Anything that wants a random number goes through here, so that the seed is
/// advanced exactly once per draw however the caller reached it. The game seeds
/// itself from the clock and then depends on the sequence, so an extra or
/// missing draw does not merely change a number -- it changes the dungeon.
pub fn draw_random(m: &mut dyn Machine) -> (u32, u16) {
    let at = m.image(RANDOM_SEED);
    let seed = u32::from(m.read16(at)) | (u32::from(m.read16(at + 2)) << 16);
    let (next, value) = port::runtime::next_random(seed);
    m.write16(at, next as u16);
    m.write16(at + 2, (next >> 16) as u16);
    (next, value)
}

pub fn next_random_abi(m: &mut dyn Machine) {
    let (next, value) = draw_random(m);
    m.set_reg(Reg::Ax, value);
    m.set_reg(Reg::Dx, (next >> 16) as u16);
}

/// Original: MAJIK+0x3EFF6 (470F:0006), entered by far call, 12 instructions.
///
/// `srand`. Stores the seed [`next_random`] then advances, clearing its upper
/// half -- so the sequence from a given seed starts where the documented one
/// does.
pub fn seed_random_abi(m: &mut dyn Machine) {
    let at = m.image(RANDOM_SEED);
    m.write16(at, m.arg16(0));
    m.write16(at + 2, 0);
}

/// Original: MAJIK+0x004CD (0810:04CD), entered by far call, 10 instructions.
///
/// Take the pending word and clear it, returning what was there. Reading it is
/// what consumes it, so two reads in a row do not see the same value twice.
pub fn take_pending_word_abi(m: &mut dyn Machine) {
    let at = m.image(PROGRAM_DATA + PENDING_WORD);
    let pending = m.read16(at);
    m.write16(at, 0);
    m.set_reg(Reg::Ax, pending);
}

/// Original: MAJIK+0x00FAE (0810:0FAE), entered by far call, 11 instructions,
/// 4 times from 4 sites.
///
/// Report the pending word's source, marking it exhausted if nothing is ready.
/// The marker the original writes and returns is the same all-ones value, which
/// is why it appears twice here rather than being two separate constants.
pub fn pending_word_source_abi(m: &mut dyn Machine) {
    const EXHAUSTED: u16 = 0xFFFF;

    let ready = m.read8(m.image(PROGRAM_DATA + PENDING_READY)) != 0;
    let value = if ready {
        m.read16(m.image(PROGRAM_DATA + PENDING_SOURCE))
    } else {
        let at = m.image(PROGRAM_DATA + PENDING_WORD);
        m.write16(at, EXHAUSTED);
        EXHAUSTED
    };
    m.set_reg(Reg::Ax, value);
}

/// Read a 32-bit argument, which arrives as two words with the low half first.
fn long_arg(m: &dyn Machine, index: u16) -> u32 {
    u32::from(m.arg16(index)) | (u32::from(m.arg16(index + 1)) << 16)
}

/// Return a 32-bit value the way the convention does, in DX:AX.
fn set_long(m: &mut dyn Machine, value: u32) {
    m.set_reg(Reg::Ax, value as u16);
    m.set_reg(Reg::Dx, (value >> 16) as u16);
}

/// Original: MAJIK+0x0411D (0810:411D), entered by far call, 6,142 times.
///
/// Turbo C's signed 32-bit remainder. The hottest thing in the binary that is
/// not the random number generator.
///
/// The original is a thirty-instruction shift-and-subtract loop: an 8086 can
/// divide 32 bits by 16 but not 32 by 32, so it makes both operands positive,
/// remembers what it did, divides one bit at a time through a double-width
/// shift register, and then puts the sign back. All of that is a consequence of
/// the register width, and none of it survives being written against a machine
/// that can divide -- which is the whole argument for porting rather than
/// transliterating.
///
/// The sign rule is the part that is not merely arithmetic: the remainder takes
/// the sign of the *dividend*, never the divisor, which is what the original
/// arranges by negating the result only when the dividend was negative. Rust's
/// `%` truncates toward zero and so agrees.
pub fn long_remainder_abi(m: &mut dyn Machine) {
    let dividend = long_arg(m, 0) as i32;
    let divisor = long_arg(m, 2) as i32;
    // Dividing by zero traps on the hardware, and overflowing the one case that
    // has no positive counterpart traps too. Neither has occurred in any run;
    // leaving the result at zero is at least defined.
    let remainder = port::runtime::long_remainder(dividend, divisor);
    set_long(m, remainder as u32);
}

/// Move a pointer by a signed distance, as the two helpers below both do.
///
/// Against flat memory this is addition. The original cannot simply add,
/// because the offset is sixteen bits and the distance is thirty-two, so it
/// carries the overflow into the segment by hand, folds in the distance's high
/// half, and then renormalises so that only four bits are left in the offset.
/// None of that is arithmetic about the data -- it is arithmetic about how a
/// pointer is written down, which is the machine's business and not the port's.
fn move_pointer(m: &mut dyn Machine, distance: i32) {
    let base = m.ref_in(Reg::Dx, Reg::Ax);
    let moved = m.ref_at(m.bytes_of(base).wrapping_add(distance as u32));
    m.set_ref_result(moved);
}

/// The signed distance the pointer helpers take, in CX:BX.
fn pointer_distance(m: &dyn Machine) -> i32 {
    ((u32::from(m.reg(Reg::Cx)) << 16) | u32::from(m.reg(Reg::Bx))) as i32
}

/// Original: MAJIK+0x03EEA (0810:3EEA), entered by far call, 227 times from 5
/// sites.
///
/// Add a signed distance to a pointer. A negative distance is negated and sent
/// down the subtracting path, which is why the two helpers share a body.
pub fn advance_pointer_abi(m: &mut dyn Machine) {
    let distance = pointer_distance(m);
    move_pointer(m, distance);
}

/// Original: MAJIK+0x03F17 (0810:3F17), the subtracting entry to the same body.
///
/// Not registered as a port: nothing in the binary calls this entry. Turbo C
/// emits the pair whether or not both halves are used, and this program only
/// ever adds. Kept because the two entries are one routine and separating them
/// would make the surviving half look arbitrary.
#[allow(dead_code)]
pub fn retreat_pointer_abi(m: &mut dyn Machine) {
    let distance = pointer_distance(m).wrapping_neg();
    move_pointer(m, distance);
}

/// The radices the conversion accepts. Outside this it writes an empty string
/// rather than refusing, so a caller cannot tell a bad radix from an empty
/// number.
const SMALLEST_RADIX: u16 = 2;
const LARGEST_RADIX: u16 = 36;

/// Original: MAJIK+0x3D8AC (459A:000C), entered by far call, 9 times from 2
/// sites.
///
/// Turbo C's `ltoa`: a 32-bit number written out in a given radix.
///
/// The letter for digits past nine is not fixed -- the caller passes the
/// character to start from, so the same routine writes both lower and upper
/// case. The sign is also the caller's choice: it is only written when the
/// caller asks for a signed conversion *and* the value is negative, so the same
/// routine covers `ltoa` and `ultoa`.
///
/// Zero produces "0" rather than nothing, because the original divides once
/// before testing.
pub fn number_to_string_abi(m: &mut dyn Machine) {
    let letter_base = m.arg16(0) as u8;
    let signed_conversion = m.arg16(1) & 0xFF != 0;
    let radix = m.arg16(2);
    let destination = m.ref_arg(3);
    let value = u32::from(m.arg16(5)) | (u32::from(m.arg16(6)) << 16);

    let mut at = m.bytes_of(destination);
    if (SMALLEST_RADIX..=LARGEST_RADIX).contains(&radix) {
        let mut remaining = value;
        if signed_conversion && (value as i32) < 0 {
            m.write8(at, b'-');
            at += 1;
            remaining = (value as i32).wrapping_neg() as u32;
        }

        // Digits come out least significant first, so they are collected and
        // then written backwards -- which is what the original does with a
        // scratch buffer on its own stack.
        let mut digits = Vec::new();
        loop {
            digits.push((remaining % u32::from(radix)) as u8);
            remaining /= u32::from(radix);
            if remaining == 0 {
                break;
            }
        }
        for digit in digits.iter().rev() {
            let character = if *digit < 10 {
                b'0' + digit
            } else {
                letter_base + (digit - 10)
            };
            m.write8(at, character);
            at += 1;
        }
    }
    m.write8(at, 0);
    m.set_ref_result(destination);
}

/// The word deciding whether the table below exists at all, the index into it,
/// and where it starts within the program's data.
const TABLE_STATE: u32 = 0x2C1;
const TABLE_INDEX: u32 = 0x296;
const TABLE_START: u16 = 0x309;
const TABLE_STRIDE: u16 = 0x1A;
/// The one state in which the table is there to point at.
const STATE_READY: u16 = 3;

/// Original: MAJIK+0x0123F (0810:123F), entered by far call, 5 times from 3
/// sites.
///
/// A pointer to the current entry of the runtime's table, or null when there
/// is none.
///
/// Null is returned for every state but one, so a caller that does not check
/// will dereference nothing far more often than it will find something.
pub fn current_table_entry_abi(m: &mut dyn Machine) {
    let ready = m.read16(m.image(PROGRAM_DATA + TABLE_STATE)) == STATE_READY;
    let entry = if ready {
        let index = m.read16(m.image(PROGRAM_DATA + TABLE_INDEX));
        m.ref_within(
            PROGRAM_DATA,
            index.wrapping_mul(TABLE_STRIDE).wrapping_add(TABLE_START),
        )
    } else {
        m.null_ref()
    };
    m.set_ref_result(entry);
}

/// Where the current drawing position is kept. Named from what writes it: the
/// move below records exactly these two words after drawing.
pub const CURRENT_X: u32 = 0x2BD;
pub const CURRENT_Y: u32 = 0x2BF;

/// Original: MAJIK+0x0120B (0810:120B), entered by far call, twice from 3
/// sites.
///
/// Read the current drawing position's first coordinate.
///
/// The pair of these looks like it returns a pointer between them, and it does
/// not: they are two coordinates, pushed as separate arguments by the one
/// caller that uses both. What writes them is the move, which records the point
/// after asking the driver to go there.
pub fn read_current_x_abi(m: &mut dyn Machine) {
    let value = m.read16(m.image(PROGRAM_DATA + CURRENT_X));
    m.set_reg(Reg::Ax, value);
}

/// Original: MAJIK+0x01216 (0810:1216), entered by far call, twice from 3
/// sites.
pub fn read_current_y_abi(m: &mut dyn Machine) {
    let value = m.read16(m.image(PROGRAM_DATA + CURRENT_Y));
    m.set_reg(Reg::Ax, value);
}

/// Original: MAJIK+0x041B7 (0810:41B7), entered by far call, 4 times from 3
/// sites.
///
/// Copy a block of bytes.
///
/// The count arrives in CX rather than on the stack, which is why the two
/// pointers are the only arguments removed on the way out. The original copies
/// words and then the odd byte -- an 8086 economy with no meaning here -- and
/// leaves CX at nought, which is the only register a caller could notice.
pub fn copy_bytes_abi(m: &mut dyn Machine) {
    let count = u32::from(m.reg(Reg::Cx));
    if let (Some(from), Some(to)) = (m.pointer_arg(0), m.pointer_arg(2)) {
        for i in 0..count {
            let byte = m.read8(from + i);
            m.write8(to + i, byte);
        }
    }
    m.set_reg(Reg::Cx, 0);
}

/// Original: MAJIK+0x0033C (0810:033C), entered by near call, from 2 sites.
///
/// Copy a block of bytes, destination first.
///
/// The third copy in this program and the third argument order: this one takes
/// destination, source, count on the stack, where one takes its count in CX
/// and another takes source first. They are separate routines that happen to do
/// the same thing, and treating any two as the same would swap a copy.
///
/// The caller removes the arguments here, unlike the other two.
pub fn copy_block_abi(m: &mut dyn Machine) {
    let count = u32::from(m.arg16(4));
    if let (Some(to), Some(from)) = (m.pointer_arg(0), m.pointer_arg(2)) {
        for i in 0..count {
            let byte = m.read8(from + i);
            m.write8(to + i, byte);
        }
    }
}

/// The block this fetch copies out, and how much of it.
const FETCHED_BLOCK: u32 = 0x2C7;
const FETCHED_BYTES: u32 = 10;

/// Original: MAJIK+0x01133 (0810:1133), entered by far call, 4 times.
///
/// Hand out a copy of the runtime's ten-byte block.
///
/// A copy and not a pointer, so the caller cannot change what it was shown.
/// The length is fixed in the code rather than passed, which is what makes this
/// a fetch of one particular thing rather than a general copy.
pub fn fetch_block_abi(m: &mut dyn Machine) {
    let from = m.image(PROGRAM_DATA + FETCHED_BLOCK);
    if let Some(to) = m.pointer_arg(0) {
        for i in 0..FETCHED_BYTES {
            let byte = m.read8(from + i);
            m.write8(to + i, byte);
        }
    }
    // The original reaches the copy through the shared helper, which leaves the
    // count register at nought.
    m.set_reg(Reg::Cx, 0);
}

/// Original: MAJIK+0x0056F (0810:056F), entered by near call, from 2 sites.
///
/// Shuffle a block down so it starts on a paragraph boundary.
///
/// **Not registered as a port, and not yet understood.** It passes the
/// shadow-differential check on the one call a session makes -- every register,
/// the whole memory delta, 30 of 30 instructions walked -- and still sends the
/// game into 640x350 where the original reaches 640x480. So the port is wrong
/// in a way one call cannot show, or the effect is in something the check does
/// not compare.
///
/// This is the first port to pass the per-call check and fail the aggregate
/// one, which is exactly what the drift check exists to catch and the reason it
/// now reports the display mode. Installing it would have been a silent
/// downgrade of the whole game to a lesser video mode.
#[allow(dead_code)]
///
/// This exists only because memory here is addressed in paragraphs: a block
/// handed out at an odd offset is moved down to the boundary below it so the
/// caller can name it by block number alone. Against flat memory there would be
/// nothing to do.
///
/// The caller's free-space count is reduced by however far the block moved,
/// which is the part that matters beyond the copy: the space between the old
/// start and the new one is not reclaimed, it is written off.
///
/// A block already on a boundary is left entirely alone -- not copied to
/// itself, which would be harmless, but skipped, which is why nothing here
/// depends on the copy being safe overlapping.
pub fn align_block_abi(m: &mut dyn Machine) {
    let count = u32::from(m.arg16(0));
    let requested = m.arg16(3);

    // Not checked for null: the original dereferences whatever it was given.
    let free_at = m.bytes_of(m.ref_arg(1));
    let total = requested.wrapping_add(m.read16(free_at));
    let past_boundary = total & 0xF;

    // The caller loses whatever the move consumed.
    let free = m.read16(free_at).wrapping_sub(past_boundary);
    m.write16(free_at, free);

    if past_boundary != 0 {
        let base = m.segment_arg_base(4) + u32::from(total >> 4) * 16;
        for i in 0..count {
            let byte = m.read8(base + u32::from(past_boundary) + i);
            m.write8(base + i, byte);
        }
    }
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x011C6 (0810:11C6), entered by far call, 107 times from 43
/// sites -- more call sites than almost anything else.
///
/// Move to a point: ask the driver to go there, then record where it is.
///
/// The record happens *after* the driver call and unconditionally, so the
/// remembered position is where the move was aimed rather than where the driver
/// managed to go. A driver that clipped the point still leaves the full one
/// recorded.
pub fn move_to_abi(m: &mut dyn Machine) {
    let (x, y) = (m.arg16(0), m.arg16(1));
    move_to(m, x, y);
}

pub fn move_to(m: &mut dyn Machine, x: u16, y: u16) {
    crate::shims::driver::dispatch_values(m, 8, &[(Reg::Ax, x), (Reg::Bx, y)]);
    m.write16(m.image(PROGRAM_DATA + CURRENT_X), x);
    m.write16(m.image(PROGRAM_DATA + CURRENT_Y), y);
}

/// Withdrawn twice before the fault was found, and the fault names a blind
/// spot worth knowing: the comparison treats ES, BX, CX and DX as scratch,
/// because compiled callers do -- but this helper's caller is the driver
/// loader, which is assembly and reads them after the return. The original
/// leaves ES on the buffer, BX on the pointer, DX on the boundary segment and
/// CX counted to nothing, and until the port did the same the loader read a
/// buffer segment that was never set and the game died before the title.
///
/// Original: MAJIK+0x0056F (0810:056F), entered by near call, and pops its own
/// ten bytes of arguments.
///
/// Pull a running offset back to a paragraph boundary, moving whatever is past
/// it down to the start.
///
/// The caller keeps its offset in a variable rather than passing it by value,
/// because this rewrites it: the offset is advanced by `step`, then rounded
/// down to a paragraph. Whatever the rounding discarded is how far into the
/// paragraph the live bytes now sit, so `count` of them are copied down to
/// offset zero and the next read starts on the boundary. When the sum already
/// lands on one there is nothing discarded and nothing to copy.
pub fn realign_buffer_abi(m: &mut dyn Machine) {
    /// A paragraph, which is the granularity a segment can address.
    const PARAGRAPH: u16 = 0x10;
    const WITHIN_PARAGRAPH: u16 = PARAGRAPH - 1;
    /// One megabyte, which is as far as an address reaches.
    const ADDRESSABLE: u32 = 0xF_FFFF;

    let count = m.arg16(0);
    let offset_slot = m.ref_arg(1);
    let step = m.arg16(3);
    let segment = m.arg16(4);

    let slot = m.bytes_of(offset_slot);
    let held = m.read16(slot);
    let running = held.wrapping_add(step);
    let past_boundary = running & WITHIN_PARAGRAPH;
    m.write16(slot, held.wrapping_sub(past_boundary));
    let boundary = segment.wrapping_add(running / PARAGRAPH);

    if past_boundary != 0 {
        let base = (u32::from(boundary) << 4) & ADDRESSABLE;
        for byte in 0..u32::from(count) {
            let moved = m.read8(base + u32::from(past_boundary) + byte);
            m.write8(base + byte, moved);
        }
    }

    // The caller is the driver loader, which is assembly rather than compiled
    // code, so nothing says it treats the scratch registers as scratch. Leave
    // every one exactly as the original leaves it: BX and ES from the pointer
    // argument, DX the boundary segment, ES moved onto the boundary -- and CX
    // counted down to nothing -- only when the copy ran.
    let pointer = offset_slot.raw();
    if past_boundary != 0 {
        m.set_buffer(m.ref_at(((u32::from(boundary) << 4) & ADDRESSABLE) | 0));
        m.set_reg(Reg::Bx, pointer as u16);
        m.set_reg(Reg::Cx, 0);
    } else {
        m.set_buffer(offset_slot);
        m.set_reg(Reg::Bx, pointer as u16);
    }
    m.set_reg(Reg::Dx, boundary);
    m.set_reg(Reg::Ax, 0);
}

/// Cumulative days at the start of each month, counted for a leap year, which
/// is why a common year has a day taken off past February.
const MONTH_STARTS: u32 = 0x5_3410;
/// Days in a common year, and the year the count starts from.
const YEAR_DAYS: u16 = 365;
const EPOCH_YEAR: u16 = 1970;
/// The epoch fell on a Thursday, which is the fourth day.
const EPOCH_WEEKDAY: u16 = 4;
const WEEK: u16 = 7;
/// Years from 1900 to the epoch, which is the form the leap test wants.
const SINCE_1900: u16 = 70;
/// The months daylight saving starts and ends in, and the last year the start
/// was reckoned differently.
const STARTS_IN: u16 = 4;
const ENDS_IN: u16 = 10;
const OLD_RULE_UNTIL: i16 = 0x10;
const OLD_RULE_SHIFT: u16 = 7;
/// The transitions happen at two in the morning going in and one coming out.
const GOING_IN: u8 = 2;
const COMING_OUT: u8 = 1;

/// UNCHECKED. The one call the session makes it is not compared -- it lands in
/// the bucket the harness cannot run twice -- so nothing below has been agreed
/// with the original. It is written from a complete decode and no more.
///
/// Original: MAJIK+0x3FBEF (47AC:022F), entered by far call, leaf.
///
/// Whether a moment falls inside daylight saving.
///
/// Anything between May and September is inside it and anything outside April
/// to October is not, so only the two transition months need the date working
/// out. For those, the last Sunday of the month is found by counting days from
/// the epoch, and the hour decides which side of the changeover the moment
/// sits: two in the morning going in, one coming out.
///
/// The month may be given, or given as zero to be worked out from the day of
/// the year. Either way the day ends up counted from the start of the year,
/// through a table that counts February as twenty-nine -- which is why a
/// common year has a day taken off it.
pub fn in_daylight_saving_abi(m: &mut dyn Machine) {
    let year = m.arg16(0);
    let mut month = m.arg16(1);
    let mut day = m.arg16(2);
    let hour = m.arg16(3) as u8;
    let leap = (year.wrapping_add(SINCE_1900)) & 3 == 0;
    let month_start =
        |m: &mut dyn Machine, which: u16| m.read16(m.image(MONTH_STARTS) + u32::from(which) * 2);

    if month == 0 {
        // Given a day of the year: walk the table until the month contains it.
        if day >= 0x3B && leap {
            day -= 1;
        }
        month = 0;
        while month_start(m, month) <= day {
            month += 1;
        }
    } else {
        // Given a month: fold it back into a day of the year.
        if month < 3 || !leap {
            day = day.wrapping_sub(1);
        }
        day = day.wrapping_add(month_start(m, month - 1));
        m.write_arg16(2, day);
    }

    if month < STARTS_IN || month > ENDS_IN {
        return m.set_reg(Reg::Ax, 0);
    }
    if month != STARTS_IN && month != ENDS_IN {
        return m.set_reg(Reg::Ax, 1);
    }

    // The changeover day, as a day of the year. Before 1986 the clocks went
    // forward a week later than they do now.
    let mut changeover = if (year as i16) > OLD_RULE_UNTIL || month != STARTS_IN {
        month_start(m, month)
    } else {
        month_start(m, month - 1).wrapping_add(OLD_RULE_SHIFT)
    };
    if (year.wrapping_add(EPOCH_YEAR)) & 3 != 0 {
        changeover = changeover.wrapping_sub(1);
    }
    // Which weekday that lands on, kept to sixteen bits exactly as the original
    // keeps it -- it clears the high half of the multiply before dividing.
    let leap_days = ((year.wrapping_add(1)) as i16 >> 2) as u16;
    let counted = YEAR_DAYS
        .wrapping_mul(year)
        .wrapping_add(leap_days.wrapping_add(changeover))
        .wrapping_add(EPOCH_WEEKDAY);
    changeover = changeover.wrapping_sub(counted % WEEK);

    let inside = if month == STARTS_IN {
        day > changeover || (day == changeover && hour >= GOING_IN)
    } else {
        day < changeover || (day == changeover && hour <= COMING_OUT)
    };
    m.set_reg(Reg::Ax, u16::from(inside));
}

/// The block bytes are handed out of: where the next one starts and how many
/// are left in it.
const BLOCK_ARENA: u32 = 0x4_C590;
const BLOCK_NEXT: u32 = 0;
const BLOCK_LEFT: u32 = 4;
/// How much is asked for at a time when the block runs out.
const BLOCK_BYTES: u16 = 0x1000;
/// Where the message about running out of memory lives, within the same
/// segment the block pointer does.
const NO_MEMORY_MESSAGE: u16 = 0x303;
/// Asking the heap for a block, and giving up -- both entered at their true
/// segment splits, because the heap code reaches its innards through stored
/// offsets that assume the linker's own segment.
const ALLOCATE_BLOCK_SEG: u32 = 0x3_C390;
const ALLOCATE_OFFSET: u16 = 0x22D;
const GIVE_UP_BLOCK: u32 = 0x0_74E0;
const GIVE_UP_OFFSET: u16 = 0x61E;

/// WITHDRAWN a third time -- not installed. Alone it runs the whole script
/// cleanly, so its arithmetic is right; with the full set installed the session
/// still dies early even after the scroller recursion it once triggered was
/// removed, so it interacts badly with some other port and the pair-recursion
/// story was incomplete. The next attempt should bisect the partner with
/// culprit's exclusion mode and then instrument the interaction, not reason
/// about it.
///
/// The first withdrawal said it destroys the stack. The port came back with SP at 0xF256 against the
/// original's 0x0F80, SS at 0x002B against 0x5B55, and returned into nowhere;
/// the session fell from 23,314 compared calls to 1,433. The answer it gave was
/// a pointer with a zero segment, so the block pointer it read was never valid
/// -- either the arena is not at image 0x4C590, or one of the two calls it makes
/// does not take its arguments the way this assumes.
///
/// The reading of the algorithm below is probably right and is worth keeping.
///
/// Ruled out, so as not to be tried twice: the allocator at [`ALLOCATE`] *is* a
/// far function and it *does* take a single long in two words -- it opens
/// `push bp; mov bp, sp` and tests `[bp+6] | [bp+8]` for zero, which is exactly
/// what this passes. The call into it is right, the out-of-space test is
/// unsigned in both, and the two halves of the answer are stored the way the
/// original stores them, offset then segment.
///
/// So the fault is somewhere this reading did not reach. What is left to suspect
/// is the arena address itself -- image `0x4C590`, from `DS = 0x5469` -- which is
/// the one number here that nothing else in the port corroborates. Reading those
/// six bytes during a live run would settle it in a minute and was not possible
/// in the session that wrote this.
///
/// Original: MAJIK+0x1CFF3 (23CC:1433), entered by far call, from 5 sites.
///
/// Hand out bytes from a block, taking a new block when this one runs short.
///
/// Nothing is ever given back -- there is no matching free, and the block is
/// only ever bumped forward. Everything allocated this way lasts as long as the
/// program does, which is why asking for four thousand and ninety-seven bytes
/// wastes the four thousand and ninety-six still left in the old block: the
/// remainder is simply abandoned.
///
/// Only the offset is bumped, not the segment, so a single block cannot straddle
/// a segment boundary -- which holds because a block is a sixteenth of the way
/// a segment reaches.
///
/// An odd size is rounded up so everything handed out stays on an even address.
pub fn take_from_block_abi(m: &mut dyn Machine) {
    let mut wanted = m.arg16(0);
    if wanted & 1 != 0 {
        wanted += 1;
    }
    let arena = m.image(BLOCK_ARENA);

    if wanted > m.read16(arena + BLOCK_LEFT) {
        let target = m.ref_within(ALLOCATE_BLOCK_SEG, ALLOCATE_OFFSET);
        let low = m.call_with(target, &[BLOCK_BYTES, 0]);
        let high = m.reg(Reg::Dx);
        m.write16(arena + BLOCK_NEXT, low);
        m.write16(arena + BLOCK_NEXT + 2, high);
        if low | high == 0 {
            let message = m.ref_within(BLOCK_ARENA, NO_MEMORY_MESSAGE);
            let raw = message.raw();
            let target = m.ref_within(GIVE_UP_BLOCK, GIVE_UP_OFFSET);
            m.call_with(target, &[raw as u16, (raw >> 16) as u16]);
        }
        m.write16(arena + BLOCK_LEFT, BLOCK_BYTES);
    }

    // Answered before the bump: the caller gets where its bytes start.
    let given = m.read_ref(arena + BLOCK_NEXT);
    let bumped = m.read16(arena + BLOCK_NEXT).wrapping_add(wanted);
    m.write16(arena + BLOCK_NEXT, bumped);
    let left = m.read16(arena + BLOCK_LEFT).wrapping_sub(wanted);
    m.write16(arena + BLOCK_LEFT, left);
    m.set_ref_result(given);
}

/// Where `delay` keeps its calibrated loops-per-millisecond: the first word
/// of its own code segment (46D8:0000).
const DELAY_LOOPS: u32 = 0x3_EC80;
/// Its segment base, and the calibration routine at 46D8:005D that spins to a
/// timer-tick edge and stores the loop rate.
const DELAY_BLOCK: u32 = 0x3_EC80;
const CALIBRATE_OFFSET: u16 = 0x5D;
/// The BIOS tick count low word, read directly from the BIOS data area.
const BDA_TICK_COUNT: u32 = 0x46C;
/// What delay charges per elapsed tick: 0x37 milliseconds, not the exact
/// 54.925 -- the original's own approximation.
const DELAY_MS_PER_TICK: u16 = 0x37;
/// The spin: twelve instructions to the calibrated test, four more to enter
/// the loop, nine out through the return, and each millisecond costs the
/// two-instruction loop harness twice plus three per calibrated inner loop.
const DELAY_ENTRY: u64 = 12;
const DELAY_SPIN_TEST: u64 = 4;
const DELAY_EXIT: u64 = 9;
const DELAY_PER_MS_HARNESS: u64 = 4;
const DELAY_PER_LOOP: u64 = 3;
/// The measurement block: from the tick read through the branch after the
/// multiply, then two more when the spin is still owed milliseconds.
const DELAY_MEASURE: u64 = 10;
const DELAY_MEASURE_RESUME: u64 = 2;

/// WITHDRAWN -- not installed. The port is 16% of remaining emulated
/// execution and the arithmetic below is right, but delay is reentrant with
/// the game's own timer handler and the measurement proved it: the INT8
/// vector plays title music and calls delay(55) DURING delay(1)'s first-call
/// calibration. The nested call, charged instantly by this port, consumes a
/// tick's worth of clock in one step, so the calibration's loop-counting
/// window measures a different loops-per-millisecond than the emulated
/// reference (which real-spins inside the handler), and every later charge
/// diverges from there -- lockstep broke by millions of instructions while
/// both runs were "correct" on their own terms. A future port must take the
/// calibration and the tick handler as one unit, or pin cs:[0] to the
/// reference's measured value; neither is worth the night it would cost.
///
/// Original: MAJIK+0x3EC82 (46D8:0002), entered by far call, from 6 sites.
///
/// `delay(milliseconds)`: measure loops-per-tick once, then spin
/// loops-per-millisecond times per millisecond owed, charged exactly.
pub fn delay_abi(m: &mut dyn Machine) {
    let wait = m.arg16(0);
    let mut cost = DELAY_ENTRY + DELAY_EXIT;
    let mut loops = m.read16(m.image(DELAY_LOOPS));
    let mut owed = wait;

    if loops == 0 {
        let before = m.read16(BDA_TICK_COUNT);
        m.call_near_with(m.ref_within(DELAY_BLOCK, CALIBRATE_OFFSET), &[]);
        let delta = m.read16(BDA_TICK_COUNT).wrapping_sub(before);
        let consumed = DELAY_MS_PER_TICK.wrapping_mul(delta);
        let product = u32::from(DELAY_MS_PER_TICK) * u32::from(delta);
        loops = m.read16(m.image(DELAY_LOOPS));
        cost += DELAY_MEASURE;
        m.set_reg(Reg::Dx, (product >> 16) as u16);
        if wait <= consumed {
            // The measurement alone covered the request.
            m.set_reg(Reg::Ax, loops);
            m.set_reg(Reg::Bx, delta);
            m.set_flag(Flag::Carry, wait < consumed);
            m.set_flag(Flag::Zero, wait == consumed);
            m.set_cost(cost);
            return;
        }
        owed = wait.wrapping_sub(consumed);
        cost += DELAY_MEASURE_RESUME;
    }

    cost += DELAY_SPIN_TEST;
    if owed > 0 {
        cost += u64::from(owed) * (DELAY_PER_MS_HARNESS + DELAY_PER_LOOP * u64::from(loops));
        // The spin polls a byte that never changes, so it ends on an equal
        // comparison; an empty request ends on the loop-rate test instead.
        m.set_flag(Flag::Zero, true);
    } else {
        m.set_flag(Flag::Zero, loops == 0);
    }
    m.set_flag(Flag::Carry, false);
    m.set_reg(Reg::Ax, loops);
    m.set_buffer(crate::shims::machine::Ref::from_raw(0));
    m.set_reg(Reg::Cx, 0);
    m.set_cost(cost);
}

/// The runtime's per-handle flag words. The originals reach them as
/// `0x5B41:[handle*2 + 0xE]`; rebased, that segment starts at image 0x5_3310
/// and the array 0xE past it. The handle is scaled in a 16-bit register, so
/// the offset wraps as the register would.
const HANDLE_FLAGS_SEGMENT: u32 = 0x5_3310;
const HANDLE_FLAGS_START: u16 = 0xE;
/// The handle was opened in binary mode, so bytes pass through untranslated.
/// The same bit `O_BINARY` sets at open.
const BINARY_MODE: u16 = 0x8000;
/// A Ctrl-Z has been read on this handle: it is at its logical end, and every
/// read answers nothing until a seek clears the bit -- the seek itself does
/// the clearing, at MAJIK+0x3D885.
const SEEN_CTRL_Z: u16 = 0x0200;
/// The two characters text mode treats specially: the logical end of the
/// file, and the half of a line ending that is dropped.
const CTRL_Z: u8 = 0x1A;
const CARRIAGE_RETURN: u8 = 0x0D;

/// The flag word for one handle.
fn handle_flags_at(m: &dyn Machine, handle: u16) -> u32 {
    m.image(HANDLE_FLAGS_SEGMENT)
        + u32::from(handle.wrapping_mul(2).wrapping_add(HANDLE_FLAGS_START))
}

/// The error funnel at 443C:0006 (MAJIK+0x3C2C6): records the failed
/// request's code for `errno` and answers all-ones. It removes its own
/// argument, so a caller pushes and does not clean up.
const IO_ERROR_BLOCK: u32 = 0x3_C2C0;
const IO_ERROR_OFFSET: u16 = 0x0006;

/// Original: MAJIK+0x3D626 (4572:0006), entered by far call, 20 instructions,
/// from 3 sites.
///
/// `_read`: pass a read request straight to the operating system.
///
/// No translation and no bookkeeping -- the handle, the buffer and the count
/// go to the system exactly as given, and the answer is however many bytes
/// arrived. A short read is the end of the file, not an error; only a refused
/// request -- a bad handle, mostly -- takes the error path, which records the
/// code for `errno` and answers all-ones.
pub fn read_handle_abi(m: &mut dyn Machine) {
    // The exact instruction price of each path, counted from the listing:
    // thirteen from entry through the branch after the request, then four to
    // return plainly or six around the error funnel -- whose own instructions
    // retire as it runs.
    const TO_BRANCH: u64 = 13;
    const PLAIN_EXIT: u64 = 4;
    const ERROR_EXIT: u64 = 6;

    let handle = m.arg16(0);
    // Not checked for null: the original hands the system whatever pointer it
    // was given.
    let into = m.pointer_arg(1).unwrap_or(0);
    let count = m.arg16(3);

    m.dos_read(handle, into, count);
    if m.flag(Flag::Carry) {
        let code = m.reg(Reg::Ax);
        let target = m.ref_within(IO_ERROR_BLOCK, IO_ERROR_OFFSET);
        let answer = m.call_leaving_arguments(target, &[code]);
        m.set_reg(Reg::Ax, answer);
        m.set_cost(TO_BRANCH + ERROR_EXIT);
    } else {
        m.set_cost(TO_BRANCH + PLAIN_EXIT);
    }
}

/// The read beneath the translating one, and the seek it pushes back with:
/// `_read` at 4572:0006 and `lseek` at 4597:0002, each entered at its true
/// segment split.
const READ_HANDLE_BLOCK: u32 = 0x3_D620;
const READ_HANDLE_OFFSET: u16 = 0x0006;
const LSEEK_BLOCK: u32 = 0x3_D870;
const LSEEK_OFFSET: u16 = 0x0002;
/// The push-back is measured from the *end* of the file, not from where the
/// read stopped: text mode assumes a Ctrl-Z is the last thing in the file, so
/// the two come to the same place.
const FROM_END: u16 = 2;

/// Original: MAJIK+0x3D548 (4564:0008), entered by far call, 97 instructions,
/// from 4 sites.
///
/// `read`: read from a handle, folding line endings on a text-mode handle.
///
/// A binary handle passes straight through. A text handle has its buffer
/// squeezed in place: every carriage return is dropped, so the pair becomes a
/// bare newline, and a Ctrl-Z is the logical end of the file -- everything
/// from it on is pushed back with a seek and the handle is flagged so later
/// reads answer nothing. Two edges fall out of the squeezing. A read whose
/// last byte is a carriage return has to fetch one more byte for the dropped
/// return's partner -- fetched into dead stack and stored *whether or not the
/// fetch produced anything*, so a file that ends mid-pair hands the caller a
/// byte from nowhere. And a buffer that was nothing but carriage returns has
/// answered none of what was asked, so the whole read runs again.
pub fn read_folding_newlines_abi(m: &mut dyn Machine) {
    // The exact instruction price of each stretch of the listing, counted
    // per path because this runs hundreds of times a session. Everything
    // reached through a call charges itself.
    const TO_COUNT_CHECK: u64 = 12; // entry through the first branch
    const RETURN_ZERO: u64 = 2; // xor and jump
    const FLAG_CHECK: u64 = 6; // load and test the handle's flags
    const CALL_READ: u64 = 11; // pushes, the call, and testing its answer
    const RETURN_COUNT: u64 = 2; // reload the answer and jump
    const BINARY_CHECK: u64 = 6; // load and test the flags again
    const SCAN_SETUP: u64 = 5; // cursors in, direction cleared
    const KEPT_CHAR: u64 = 7; // load, two compares, store, loop
    const DROPPED_CR: u64 = 6; // load, two compares, loop
    const SCAN_EXIT: u64 = 1; // the jump out when the count runs out
    const TRAILING_CR: u64 = 15; // the one-byte fetch for the dropped pair
    const INTO_CTRL_Z: u64 = 3; // load, compare, jump
    const PUSH_BACK: u64 = 16; // the seek call and the flag it leaves
    const AFTER_SCAN: u64 = 2; // was anything kept
    const RETRY: u64 = 1; // the jump back for an all-returns buffer
    const KEPT_EXIT: u64 = 1; // the jump to the counting exit
    const COUNT_KEPT: u64 = 3; // kept bytes into the answer, and out
    const EXIT: u64 = 6; // restore and return

    let handle = m.arg16(0);
    let buffer = m.ref_arg(1);
    let count = m.arg16(3);
    let flags_at = handle_flags_at(m, handle);

    let mut cost = TO_COUNT_CHECK;
    // A count of nought or of all-ones is answered with nothing read, as is a
    // handle already past its Ctrl-Z.
    if count.wrapping_add(1) < 2 {
        m.set_reg(Reg::Ax, 0);
        return m.set_cost(cost + RETURN_ZERO + EXIT);
    }
    cost += FLAG_CHECK;
    if m.read16(flags_at) & SEEN_CTRL_Z != 0 {
        m.set_reg(Reg::Ax, 0);
        return m.set_cost(cost + RETURN_ZERO + EXIT);
    }

    let raw = buffer.raw();
    let read_target = m.ref_within(READ_HANDLE_BLOCK, READ_HANDLE_OFFSET);
    loop {
        cost += CALL_READ;
        let n = m.call_with(read_target, &[handle, raw as u16, (raw >> 16) as u16, count]);
        // Nothing, or a failure: answered as it stands, untranslated.
        if n.wrapping_add(1) < 2 {
            m.set_reg(Reg::Ax, n);
            return m.set_cost(cost + RETURN_COUNT + EXIT);
        }
        cost += BINARY_CHECK;
        if m.read16(flags_at) & BINARY_MODE != 0 {
            m.set_reg(Reg::Ax, n);
            return m.set_cost(cost + RETURN_COUNT + EXIT);
        }

        // Squeeze the buffer in place. The cursors are sixteen-bit offsets
        // within one segment in the original, so they step as such here.
        cost += SCAN_SETUP;
        let mut kept: u16 = 0;
        let mut index: u16 = 0;
        while index < n {
            let byte = m.read8(m.bytes_of(m.ref_plus(buffer, index)));
            // What the original's countdown holds while looking at this byte.
            let remaining = n - index;
            index = index.wrapping_add(1);

            if byte == CTRL_Z {
                cost += INTO_CTRL_Z + PUSH_BACK;
                // Push back the Ctrl-Z and everything after it, flag the
                // handle, and answer what was kept. The seek clears the flag
                // itself, so the order -- seek, then flag -- matters.
                let back = remaining.wrapping_neg();
                let target = m.ref_within(LSEEK_BLOCK, LSEEK_OFFSET);
                m.call_with(target, &[handle, back, 0xFFFF, FROM_END]);
                let flags = m.read16(flags_at);
                m.write16(flags_at, flags | SEEN_CTRL_Z);
                m.set_reg(Reg::Ax, kept);
                return m.set_cost(cost + COUNT_KEPT + EXIT);
            }
            if byte == CARRIAGE_RETURN {
                cost += DROPPED_CR;
                if index == n {
                    // The dropped return was the last byte, so its partner
                    // has not arrived yet: fetch one byte and keep it. The
                    // fetch's answer is not checked -- a file ending on the
                    // return stores whatever the dead byte held, exactly as
                    // the original stores its uninitialised stack byte.
                    cost += TRAILING_CR;
                    let partner = m.scratch(1);
                    let praw = partner.raw();
                    m.call_with(
                        read_target,
                        &[handle, praw as u16, (praw >> 16) as u16, 1],
                    );
                    let fetched = m.read8(m.bytes_of(partner));
                    m.write8(m.bytes_of(m.ref_plus(buffer, kept)), fetched);
                    kept = kept.wrapping_add(1);
                }
                continue;
            }
            cost += KEPT_CHAR;
            m.write8(m.bytes_of(m.ref_plus(buffer, kept)), byte);
            kept = kept.wrapping_add(1);
            if index == n {
                cost += SCAN_EXIT;
            }
        }

        cost += AFTER_SCAN;
        if kept != 0 {
            m.set_reg(Reg::Ax, kept);
            return m.set_cost(cost + KEPT_EXIT + COUNT_KEPT + EXIT);
        }
        // Everything was carriage returns: none of what was asked for has
        // been answered, so the whole read runs again.
        cost += RETRY;
    }
}

// --- The C heap ------------------------------------------------------------
//
// Four routines that are one machine: `malloc` walks a free list and, when
// nothing on it fits, grows the heap at its top; growing takes bytes from the
// break; and the break can only move as far as the program's own DOS memory
// block reaches, so moving it resizes that block. Everything below was ported
// from its own listing -- the heap's starter at MAJIK+0x3C550 looks like a
// twin of the grower at 0x3C4DB and is not (it sets both ends of the block
// list and no back-link), so it stays emulated and un-consolidated.

/// The heap's bookkeeping, reached through a data segment the linker fixed up
/// (DS = 0x5B17 at load), as an offset into the load image.
const HEAP_DATA: u32 = 0x5_3070;
/// The first block ever made -- null until the heap exists at all, which is
/// what tells the allocator to start the heap rather than grow it.
const HEAP_FIRST_BLOCK: u32 = HEAP_DATA + 0x0E;
/// The block at the top of the heap, which a fresh extension chains behind.
const HEAP_TOP_BLOCK: u32 = HEAP_DATA + 0x12;
/// The head of the circular free list, null while nothing has been freed.
const HEAP_FIRST_FREE: u32 = HEAP_DATA + 0x16;

/// A heap block: a four-byte length whose lowest bit means "in use", the
/// block behind it, and -- only while free -- the next free block. The
/// caller's bytes start past the eight-byte header.
const BLOCK_LENGTH: u32 = 0;
const BLOCK_BEHIND: u32 = 4;
const BLOCK_NEXT_FREE: u32 = 0xC;
const BLOCK_HEADER: u16 = 8;
const BLOCK_IN_USE: u32 = 1;

/// What the allocator adds before rounding a request down to a paragraph
/// multiple: the eight-byte header plus fifteen, so the result is the
/// smallest paragraph multiple holding header and request both.
const REQUEST_ROUNDING: u32 = 0x17;
const PARAGRAPH_MULTIPLE: u32 = 0xFFFF_FFF0;
/// A free block this much longer than the request is split rather than taken
/// whole: enough for the requested block and a leftover worth keeping.
const WORTH_SPLITTING: u32 = 0x30;

/// The heap's own routines, entered at their true segment splits (CS = 0x4449
/// at load): unhooking a free block from the list, splitting one, growing the
/// heap, and starting it.
const HEAP_CODE_BLOCK: u32 = 0x3_C390;
const UNHOOK_FREE_OFFSET: u16 = 0x25;
const SPLIT_FREE_OFFSET: u16 = 0x94;
const HEAP_GROW_OFFSET: u16 = 0x14B;
const HEAP_START_OFFSET: u16 = 0x1C0;
/// Moving the break lives in its own segment (CS = 0x447D at load), and the
/// DOS resize request in another (CS = 0x449B).
const BREAK_CODE_BLOCK: u32 = 0x3_C6D0;
const MOVE_BREAK_OFFSET: u16 = 0x131;
const RESIZE_CODE_BLOCK: u32 = 0x3_C8B0;
const DOS_RESIZE_OFFSET: u16 = 0x3;
/// The runtime's pointer helpers live in the load segment itself (0x810).
const RUNTIME_BLOCK: u32 = 0;
const COMPARE_POINTERS_OFFSET: u16 = 0x3F45;
const ADVANCE_POINTER_OFFSET: u16 = 0x3EEA;

/// Both halves of a failed answer, which is how the break routines say no.
const BREAK_FAILED: u16 = 0xFFFF;

/// Compare two pointers the way the originals do: through the runtime's
/// comparison routine, so the call is charged exactly what the original's
/// call is charged whichever implementation answers it. The pair returned is
/// (below, equal), which is what the flags say afterwards.
fn pointers_compared(m: &mut dyn Machine, left: Ref, right: Ref) -> (bool, bool) {
    let (left, right) = (left.raw(), right.raw());
    m.set_reg(Reg::Dx, (left >> 16) as u16);
    m.set_reg(Reg::Ax, left as u16);
    m.set_reg(Reg::Cx, (right >> 16) as u16);
    m.set_reg(Reg::Bx, right as u16);
    let target = m.ref_within(RUNTIME_BLOCK, COMPARE_POINTERS_OFFSET);
    m.call_with(target, &[]);
    (m.flag(Flag::Carry), m.flag(Flag::Zero))
}

/// Read and write the four-byte lengths the heap keeps, low half first.
fn read_length(m: &dyn Machine, at: u32) -> u32 {
    u32::from(m.read16(at)) | (u32::from(m.read16(at + 2)) << 16)
}

fn write_length(m: &mut dyn Machine, at: u32, value: u32) {
    m.write16(at, value as u16);
    m.write16(at + 2, (value >> 16) as u16);
}

/// The tail the allocator shares between "nothing is free" and "nothing
/// fits": grow the heap at its top and answer whatever that answers.
fn grown_at_the_top(m: &mut dyn Machine, size: [u16; 2], cost: u64) {
    let target = m.ref_within(HEAP_CODE_BLOCK, HEAP_GROW_OFFSET);
    m.call_with(target, &[size[0], size[1]]);
    let answer = m.ref_in(Reg::Dx, Reg::Ax);
    m.set_ref_result(answer);
    // Seven instructions around the call, four for the shared return.
    m.set_cost(cost + 11);
}

/// Original: MAJIK+0x3C5BD (4449:022D), entered by far call, from 8 sites,
/// a couple of hundred times a session.
///
/// `malloc`. Nothing asked for answers null. Otherwise the request is rounded
/// up to a paragraph multiple with its header and the free list is walked
/// once around: a block big enough to leave a worthwhile leftover is split, a
/// block merely big enough is unhooked and marked in use, and a full circle
/// back to the head -- or no free list at all -- grows the heap at its top
/// instead. The very first request ever starts the heap rather than growing
/// it.
///
/// The rounded size is written back into the argument slots, because that is
/// where the original keeps it and the caller's stack is live memory.
pub fn heap_allocate_abi(m: &mut dyn Machine) {
    // The exact instruction price of the path taken, counted from the
    // listing: nine instructions reach the nothing-asked test, and each
    // branch below adds its own. Declared per path because the walk makes
    // the total depend on what the free list holds.
    let mut cost: u64 = 9;
    let requested = long_arg(m, 0);
    if requested == 0 {
        m.set_ref_result(m.null_ref());
        // The null answer and the shared return: three and four.
        m.set_cost(cost + 7);
        return;
    }

    let rounded = requested.wrapping_add(REQUEST_ROUNDING) & PARAGRAPH_MULTIPLE;
    m.write_arg16(0, rounded as u16);
    m.write_arg16(1, (rounded >> 16) as u16);
    let size = [rounded as u16, (rounded >> 16) as u16];

    // Fourteen more round the size, store it, and compare the first block.
    cost += 14;
    let first = m.read_ref(m.image(HEAP_FIRST_BLOCK));
    let null = m.null_ref();
    let (_, no_heap_yet) = pointers_compared(m, first, null);
    if no_heap_yet {
        let target = m.ref_within(HEAP_CODE_BLOCK, HEAP_START_OFFSET);
        m.call_with(target, &size);
        m.set_ref_result(m.ref_in(Reg::Dx, Reg::Ax));
        // Seven around the call, four for the shared return.
        m.set_cost(cost + 11);
        return;
    }

    // Eight more read the free list's head and test it.
    cost += 8;
    let head = m.read_ref(m.image(HEAP_FIRST_FREE));
    let (_, nothing_free) = pointers_compared(m, head, null);
    if nothing_free {
        // One more jumps to the growing path.
        return grown_at_the_top(m, size, cost + 1);
    }

    let mut current = head;
    loop {
        let at = m.bytes_of(current);
        let length = read_length(m, at + BLOCK_LENGTH);

        // Splittable? The original compares in halves, and the halves cost
        // differently: nine instructions when the high half already says no,
        // ten when it already says yes, twelve when the low half decides.
        let padded = rounded.wrapping_add(WORTH_SPLITTING);
        let split = match ((length >> 16) as u16).cmp(&((padded >> 16) as u16)) {
            std::cmp::Ordering::Less => {
                cost += 9;
                false
            }
            std::cmp::Ordering::Greater => {
                cost += 10;
                true
            }
            std::cmp::Ordering::Equal => {
                cost += 12;
                (length as u16) >= (padded as u16)
            }
        };
        if split {
            let target = m.ref_within(HEAP_CODE_BLOCK, SPLIT_FREE_OFFSET);
            let raw = current.raw();
            m.call_with(target, &[raw as u16, (raw >> 16) as u16, size[0], size[1]]);
            m.set_ref_result(m.ref_in(Reg::Dx, Reg::Ax));
            // Eight around the call, four for the shared return.
            m.set_cost(cost + 12);
            return;
        }

        // Merely big enough? Same shape: five, six, or eight instructions.
        let fits = match ((length >> 16) as u16).cmp(&((rounded >> 16) as u16)) {
            std::cmp::Ordering::Less => {
                cost += 5;
                false
            }
            std::cmp::Ordering::Greater => {
                cost += 6;
                true
            }
            std::cmp::Ordering::Equal => {
                cost += 8;
                (length as u16) >= (rounded as u16)
            }
        };
        if fits {
            let target = m.ref_within(HEAP_CODE_BLOCK, UNHOOK_FREE_OFFSET);
            let raw = current.raw();
            m.call_with(target, &[raw as u16, (raw >> 16) as u16]);
            // Marked in use after the unhooking, in the original's order.
            let at = m.bytes_of(current);
            let length = read_length(m, at + BLOCK_LENGTH);
            write_length(m, at + BLOCK_LENGTH, length.wrapping_add(BLOCK_IN_USE));
            m.set_ref_result(m.ref_plus(current, BLOCK_HEADER));
            // Six around the call, seven to mark and answer, four to return.
            m.set_cost(cost + 17);
            return;
        }

        // Step to the next free block; a full circle means nothing fits.
        let next = m.read_ref(m.bytes_of(current) + BLOCK_NEXT_FREE);
        let head = m.read_ref(m.image(HEAP_FIRST_FREE));
        let (_, wrapped) = pointers_compared(m, next, head);
        current = next;
        if wrapped {
            // Ten stepped and compared before taking the growing path.
            return grown_at_the_top(m, size, cost + 10);
        }
        // Eleven when the walk goes round again.
        cost += 11;
    }
}

/// Original: MAJIK+0x3C4DB (4449:014B), entered by a near call behind a
/// pushed CS, 43 instructions, one caller (the allocator).
///
/// Grow the heap: take `size` more bytes from the break and make them the new
/// topmost block -- length marked in use, chained behind the block that held
/// the top before it. Answers the bytes past the header, or null when the
/// break cannot move that far.
///
/// Not the same routine as the heap's starter at MAJIK+0x3C550, though the
/// two open identically: the starter sets both ends of the block list and no
/// back-link. Each is its own function; the starter stays emulated.
pub fn heap_grow_abi(m: &mut dyn Machine) {
    let size = long_arg(m, 0);
    let target = m.ref_within(BREAK_CODE_BLOCK, MOVE_BREAK_OFFSET);
    let low = m.call_with(target, &[size as u16, (size >> 16) as u16]);
    let high = m.reg(Reg::Dx);
    if high == BREAK_FAILED && low == BREAK_FAILED {
        m.set_ref_result(m.null_ref());
        // Seventeen instructions through both halves of the failure test,
        // three for the null answer, four for the shared return.
        m.set_cost(24);
        return;
    }

    let block = m.ref_in(Reg::Dx, Reg::Ax);
    let at = m.bytes_of(block);
    let behind = m.read_ref(m.image(HEAP_TOP_BLOCK));
    m.write_ref(at + BLOCK_BEHIND, behind);
    write_length(m, at + BLOCK_LENGTH, size.wrapping_add(BLOCK_IN_USE));
    m.write_ref(m.image(HEAP_TOP_BLOCK), block);
    m.set_ref_result(m.ref_plus(block, BLOCK_HEADER));
    // Fifteen instructions to the first failure test -- seventeen when its
    // high half matched and the low half had to decide -- then nineteen to
    // chain the block and four to return.
    m.set_cost(if high == BREAK_FAILED { 40 } else { 38 });
}

/// The break's bookkeeping (DS = 0x5B18 at load) keeps one word: the DOS
/// block's size in kilobyte steps, which is the granularity resizing works
/// at.
const BREAK_DATA: u32 = 0x5_3080;
const HEAP_KILOBYTE_STEPS: u32 = BREAK_DATA + 0x0A;
/// Kept within the program's own data: the segment DOS gave the program, and
/// the three pointers fencing the heap -- its bottom, the current break, and
/// the ceiling the break may not pass.
const PROGRAM_BLOCK_SEGMENT: u32 = 0x7B;
const HEAP_BOTTOM: u32 = 0x87;
const BREAK_LEVEL: u32 = 0x8B;
const HEAP_CEILING: u32 = 0x8F;
/// A kilobyte step is sixty-four paragraphs.
const KILOBYTE_PARAGRAPHS: u16 = 0x40;
const KILOBYTE_SHIFT: u32 = 6;
/// How DOS's resize wrapper says it worked; anything else is the most
/// paragraphs the block could reach.
const DOS_RESIZE_WORKED: u16 = 0xFFFF;
/// The break may not move by more than a megabyte, which is as far as an
/// address reaches -- checked against the distance's high word.
const MEGABYTE_HIGH_WORD: i16 = 0x10;

/// Original: MAJIK+0x3C6D3 (447D:0003), entered by near call, from 2 sites,
/// and pops its own four bytes of arguments.
///
/// Resize the program's DOS memory block to reach a new break, in kilobyte
/// steps. A break already within the current size just gets recorded. A
/// request past the ceiling is quietly clamped to it. When DOS refuses even
/// that, the most it offered becomes the new ceiling and the answer is
/// nought; otherwise the step count and the break are recorded and the
/// answer is one.
///
/// The core is shared with [`move_break_abi`], whose original reaches this
/// routine by a near call it removes its own arguments from -- a shape
/// [`Machine::call_with`] cannot make -- so the port calls the core directly
/// and charges the same price the hook would have.
pub fn resize_program_block_abi(m: &mut dyn Machine) {
    let new_break = m.ref_arg(0);
    let (answer, cost) = resize_program_block(m, new_break);
    m.set_reg(Reg::Ax, answer);
    m.set_cost(cost);
}

/// The resize itself, answering (what goes in AX, the exact instruction price
/// of the path taken).
fn resize_program_block(m: &mut dyn Machine, new_break: Ref) -> (u16, u64) {
    let break_segment = (new_break.raw() >> 16) as u16;
    let base = m.read16(m.image(PROGRAM_DATA + PROGRAM_BLOCK_SEGMENT));
    // The break arrives normalised, its offset within a paragraph, so one
    // paragraph past its segment covers the offset too.
    let wanted = break_segment.wrapping_add(1).wrapping_sub(base);
    let steps = wanted.wrapping_add(KILOBYTE_PARAGRAPHS - 1) >> KILOBYTE_SHIFT;

    // Nineteen instructions reach the already-that-size test.
    if steps == m.read16(m.image(HEAP_KILOBYTE_STEPS)) {
        m.write_ref(m.image(PROGRAM_DATA + BREAK_LEVEL), new_break);
        // Eight record the break and answer, five return.
        return (1, 32);
    }

    // Eleven more turn the steps back into paragraphs and test the ceiling.
    let mut cost: u64 = 19 + 11;
    let mut paragraphs = steps.wrapping_shl(KILOBYTE_SHIFT);
    let ceiling_segment = m.read16(m.image(PROGRAM_DATA + HEAP_CEILING) + 2);
    if base.wrapping_add(paragraphs) > ceiling_segment {
        paragraphs = ceiling_segment.wrapping_sub(base);
        // Four instructions clamp the request to the ceiling.
        cost += 4;
    }

    let target = m.ref_within(RESIZE_CODE_BLOCK, DOS_RESIZE_OFFSET);
    let answer = m.call_with(target, &[base, paragraphs]);
    // Ten instructions around the DOS request and its result test.
    cost += 10;
    if answer == DOS_RESIZE_WORKED {
        m.write16(m.image(HEAP_KILOBYTE_STEPS), paragraphs >> KILOBYTE_SHIFT);
        m.write_ref(m.image(PROGRAM_DATA + BREAK_LEVEL), new_break);
        // Twelve record size and break and answer one, five return.
        (1, cost + 17)
    } else {
        // DOS answered with the most paragraphs it can give, which becomes
        // the ceiling -- spelled segment:0000, as the original spells it.
        let most = base.wrapping_add(answer);
        let at = m.image(PROGRAM_DATA + HEAP_CEILING);
        m.write16(at, 0);
        m.write16(at + 2, most);
        // Thirteen record the ceiling and answer nought, five return.
        (0, cost + 18)
    }
}

/// What the break routines leave in both halves when they cannot.
fn break_refused(m: &mut dyn Machine) {
    m.set_reg(Reg::Dx, BREAK_FAILED);
    m.set_reg(Reg::Ax, BREAK_FAILED);
}

/// Original: MAJIK+0x3C801 (447D:0131), entered by far call, from 2 sites
/// (the heap's grower and its starter).
///
/// `sbrk`. Move the break by a signed distance and answer where it was. The
/// distance may not exceed a megabyte; the moved break may not fall below the
/// heap's bottom nor rise above its ceiling; and the program's DOS block has
/// to stretch to reach it. Any of those failing answers all-ones in both
/// halves, and the break stays put unless the resize succeeded.
pub fn move_break_abi(m: &mut dyn Machine) {
    let low = m.arg16(0);
    let high = m.arg16(1);

    // The megabyte guard's price depends on which half decides: eight
    // instructions when the high word settles it, eleven when the low word
    // has to; refusal costs sixteen or eighteen the same way.
    let prefix: u64 = if signed(high) < MEGABYTE_HIGH_WORD {
        8
    } else if signed(high) > MEGABYTE_HIGH_WORD {
        break_refused(m);
        m.set_cost(16);
        return;
    } else if low == 0 {
        11
    } else {
        break_refused(m);
        m.set_cost(18);
        return;
    };

    // Where the break would land, moved by the runtime's own pointer walk so
    // the answer keeps the runtime's spelling.
    let held = m.read_ref(m.image(PROGRAM_DATA + BREAK_LEVEL));
    let raw = held.raw();
    m.set_reg(Reg::Dx, (raw >> 16) as u16);
    m.set_reg(Reg::Ax, raw as u16);
    m.set_reg(Reg::Cx, high);
    m.set_reg(Reg::Bx, low);
    let advance = m.ref_within(RUNTIME_BLOCK, ADVANCE_POINTER_OFFSET);
    m.call_with(advance, &[]);
    let moved = m.ref_in(Reg::Dx, Reg::Ax);

    // Seventeen instructions reach the bottom fence.
    let bottom = m.read_ref(m.image(PROGRAM_DATA + HEAP_BOTTOM));
    let (below, equal) = pointers_compared(m, bottom, moved);
    if !below && !equal {
        break_refused(m);
        // Three refuse, four return.
        m.set_cost(prefix + 24);
        return;
    }

    // Eight more reach the ceiling fence.
    let ceiling = m.read_ref(m.image(PROGRAM_DATA + HEAP_CEILING));
    let (below, _) = pointers_compared(m, ceiling, moved);
    if below {
        break_refused(m);
        m.set_cost(prefix + 32);
        return;
    }

    // The old break is the answer, read before the resize records the new
    // one. Ten more instructions reach the resize's result test, and seven
    // finish either way -- so the whole agreeing path is forty-two plus the
    // resize itself, charged exactly what its own hook charges.
    let held = m.read_ref(m.image(PROGRAM_DATA + BREAK_LEVEL));
    let (worked, resize_cost) = resize_program_block(m, moved);
    if worked == 0 {
        break_refused(m);
        m.set_cost(prefix + 42 + resize_cost);
        return;
    }
    m.set_ref_result(held);
    m.set_cost(prefix + 42 + resize_cost);
}
