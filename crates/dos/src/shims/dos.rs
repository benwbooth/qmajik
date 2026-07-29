//! Talking to the operating system.
//!
//! These are named for what they do rather than for the interrupt that does it,
//! which is what lets them outlive the interpreter: when the emulated machine
//! goes away a write is still a write.

use crate::shims::machine::{Flag, Machine, Reg};

/// Where the runtime keeps the handle it opened, as an offset within whatever
/// data the caller had addressable. The original does not load a segment of its
/// own here, so this is read relative to the caller exactly as it is there.
const DATA_HANDLE: u32 = 0x40B;

/// Where the runtime records that a read failed, and what it records.
const FAILURE_NOTE: u32 = 0x2AE;
const READ_FAILED: u16 = 0xFFF4;
/// Seek from the start of the file, and from its end.
const FROM_START: u8 = 0;
const FROM_END: u8 = 2;
/// The error this reports when the file will not open at all, as against one
/// that opens and is unusable.
const CANNOT_OPEN: u16 = 0xFFFD;
/// The largest file this will accept: anything at or above it is refused,
/// because the offsets used to read it are signed words.
const LARGEST_FILE: u16 = 0x7FFF;

/// The standard error handle, which the original writes to as a bare 2.
const STANDARD_ERROR: u16 = 2;

/// Original: MAJIK+0x001A2 (0810:01A2), entered by near call, from 3 sites.
///
/// Write to standard error. The handle is fixed in the code, so this cannot be
/// pointed anywhere else; the count and the buffer come from the caller in CX
/// and DS:DX.
pub fn write_standard_error_abi(m: &mut dyn Machine) {
    let from = m.data() + u32::from(m.reg(Reg::Dx));
    let count = m.reg(Reg::Cx);
    m.dos_write(STANDARD_ERROR, from, count);
}

/// Original: MAJIK+0x002B3 (0810:02B3), entered by near call, from 4 sites.
///
/// Close the handle the runtime is holding. The handle comes from a fixed place
/// in the program's data rather than from the caller, so this closes one
/// particular file and not whichever one is asked for.
pub fn close_data_file_abi(m: &mut dyn Machine) {
    let handle = m.read16(m.data() + DATA_HANDLE);
    // The original loads the request number into AH and the call leaves it
    // there, so the caller sees it. Nothing is known to read it, but leaving it
    // out would be inventing a difference rather than removing one.
    m.set_reg(Reg::Ax, (m.reg(Reg::Ax) & 0x00FF) | (CLOSE_REQUEST << 8));
    m.dos_close(handle);
}

/// The request number the original loads into AH before the call.
const CLOSE_REQUEST: u16 = 0x3E;

/// Original: MAJIK+0x3EF16 (4701:0006), entered by far call.
///
/// Whether a keystroke is waiting.
///
/// The console-status request answers in a single byte -- all ones for yes,
/// zero for no -- and the original then sign-extends it, so "yes" arrives at
/// the caller as -1 rather than 1. A caller testing for equality with one would
/// never see a key.
pub fn key_waiting_abi(m: &mut dyn Machine) {
    let waiting = m.key_waiting();
    m.set_reg(Reg::Ax, if waiting { 0xFFFF } else { 0 });
}

/// The request numbers `bioskey` passes straight to the BIOS.
const READ_KEY: u16 = 0;
const PEEK_KEY: u16 = 1;

/// Original: MAJIK+0x3FDEF (47EE:000F), entered by far call, 38 times from 7
/// sites.
///
/// Turbo C's `bioskey`. Reads a keystroke, or reports whether one is waiting.
///
/// The original brackets the read with saving and restoring the Ctrl-Break
/// vector, installing a handler that does nothing. That is not incidental to
/// the game -- it is what stops Ctrl-Break killing it mid-keystroke -- but it
/// has no effect this side of the boundary: the vector is put back exactly as
/// it was, and nothing between the two ever runs the handler.
///
/// Peeking answers zero when nothing is waiting. Reading has nothing to answer,
/// so it asks to be entered again once a key arrives rather than pretending one
/// did.
pub fn read_bios_key_abi(m: &mut dyn Machine) {
    match m.arg16(0) & 0xFF {
        PEEK_KEY => {
            let waiting = m.key_waiting();
            let key = if waiting { m.take_key_peek() } else { 0 };
            m.set_reg(Reg::Ax, key);
        }
        READ_KEY => {
            if let Some(key) = m.take_key() {
                m.set_reg(Reg::Ax, key);
            }
        }
        // Any other request is the shift-state read, which this program never
        // makes; answering zero is what the original would do with an empty
        // buffer and is at least defined.
        _ => m.set_reg(Reg::Ax, 0),
    }
}

/// What an extended key's scan code is offset by, so it cannot be mistaken for
/// a character.
const EXTENDED_KEY_BASE: u16 = 0x100;

/// Original: MAJIK+0x072E4 (0C2D:3114), entered by far call, 31 times from 16
/// sites.
///
/// Wait for a keystroke and reduce it to one number.
///
/// The BIOS hands back a character and a scan code together. A key with a
/// character is reported as that character; one without -- the arrows, the
/// function keys -- is reported as its scan code raised past the character
/// range, so a single number can carry either without ambiguity.
///
/// Like the read beneath it, this asks to be entered again rather than
/// pretending a key arrived.
pub fn read_key_abi(m: &mut dyn Machine) {
    let Some(key) = m.take_key() else {
        return;
    };
    let character = key & 0x00FF;
    let decoded = if character != 0 {
        character
    } else {
        (key >> 8).wrapping_add(EXTENDED_KEY_BASE)
    };
    m.set_reg(Reg::Ax, decoded);
}

/// Original: MAJIK+0x00303 (0810:0303), entered by near call, from 2 sites.
///
/// Read a stretch of the data file, from a given place.
///
/// Answers nought for success and one for failure, which is the opposite way
/// round from most of this program. On failure it *closes the file* and leaves
/// a note behind -- so a caller that ignores the answer and tries again will
/// be reading from a handle that is no longer open, and the second failure will
/// look like the first.
///
/// A short read is not a failure here. The count is not checked at all, so
/// reading past the end succeeds quietly with less than was asked for.
pub fn read_data_file_abi(m: &mut dyn Machine) {
    let handle = m.read16(m.data() + DATA_HANDLE);
    let offset = i32::from(m.arg16(3));
    let count = m.arg16(2);

    m.dos_seek(handle, offset, FROM_START);
    let failed = if m.flag(Flag::Carry) {
        true
    } else {
        let into = m.pointer_arg(0).unwrap_or(0);
        m.dos_read(handle, into, count);
        m.flag(Flag::Carry)
    };

    if failed {
        m.set_reg(Reg::Ax, (m.reg(Reg::Ax) & 0x00FF) | (CLOSE_REQUEST << 8));
        m.dos_close(handle);
        let note = m.data() + FAILURE_NOTE;
        m.write16(note, READ_FAILED);
        m.set_reg(Reg::Ax, 1);
    } else {
        m.set_reg(Reg::Ax, 0);
    }
}

/// Original: MAJIK+0x3ED38 (46E3:0008), entered by far call.
///
/// Fill in the date: the year in the first word, the month and day packed into
/// the second.
///
/// The day of the week the request also answers is discarded, so a caller
/// wanting it has to ask again.
pub fn read_date_abi(m: &mut dyn Machine) {
    let (year, month, day, _weekday) = m.dos_date();
    let into = m.ref_arg(0);
    let at = m.bytes_of(into);
    m.write16(at, year);
    m.write16(at + 2, (u16::from(month) << 8) | u16::from(day));
}

/// Original: MAJIK+0x3ED55 (46E3:0025), entered by far call.
///
/// Fill in the time, packed two fields to a word: hours with minutes, seconds
/// with hundredths.
pub fn read_time_abi(m: &mut dyn Machine) {
    let (hour, minute, second, hundredths) = m.dos_time();
    let into = m.ref_arg(0);
    let at = m.bytes_of(into);
    m.write16(at, (u16::from(hour) << 8) | u16::from(minute));
    m.write16(at + 2, (u16::from(second) << 8) | u16::from(hundredths));
}

/// The interrupts whose handlers are saved, and where each is put. All four are
/// processor faults -- divide error, overflow, bounds, invalid opcode -- which
/// is what makes this a save of the *fault* handlers and not of anything the
/// program uses deliberately.
const SAVED_FAULTS: [(u8, u32); 4] = [(0, 0x5B), (4, 0x5F), (5, 0x63), (6, 0x67)];

/// Where this program's own divide-error handler sits, as a load-image offset.
const DIVIDE_HANDLER: u16 = 0x11B;

/// Original: MAJIK+0x00125 (0810:0125), entered by near call.
///
/// Save the fault handlers and take over the divide error.
///
/// All four are saved but only the divide error is replaced, so the other three
/// are kept to be put back rather than because anything intends to change them.
/// A divide by zero in this program therefore reaches its own handler while an
/// overflow still reaches the operating system's.
pub fn install_fault_handler_abi(m: &mut dyn Machine) {
    let base = m.data();
    for (vector, slot) in SAVED_FAULTS {
        let handler = m.dos_vector(vector);
        m.write_ref(base + slot, handler);
    }
    let own = m.ref_within(0, DIVIDE_HANDLER);
    m.dos_set_vector(0, own);
}

/// Ticks in a day, as the original spells it across two words.
const TICKS_IN_A_DAY: u32 = 0x0018_00B0;
/// Where the midnight flag is accumulated, and where the base the elapsed time
/// is measured from is kept. Load-image offsets.
const MIDNIGHT_SEEN: u32 = 0x5_33FC;
const ELAPSED_BASE: u32 = 0x3_FEB3;

/// Original: MAJIK+0x3EC3A (46D3:000A), entered by far call, twice.
///
/// How long since the base the program recorded when it started.
///
/// The midnight flag is *added* to a running byte rather than tested, and that
/// byte is then tested against nought -- so once midnight has passed the day is
/// added on every later call, not only the one that saw the flag. That is what
/// makes the elapsed time keep increasing across midnight instead of falling
/// back, and it is why the flag has to be accumulated rather than acted on.
///
/// Only one day is ever added, so a run lasting two would report the second as
/// though it were the first.
pub fn elapsed_ticks_abi(m: &mut dyn Machine) {
    let (ticks, past_midnight) = m.timer_ticks();

    let seen_at = m.image(MIDNIGHT_SEEN);
    let seen = m.read8(seen_at).wrapping_add(u8::from(past_midnight));
    m.write8(seen_at, seen);

    let now = if seen != 0 {
        ticks.wrapping_add(TICKS_IN_A_DAY)
    } else {
        ticks
    };

    let base_at = m.image(ELAPSED_BASE);
    let base = u32::from(m.read16(base_at)) | (u32::from(m.read16(base_at + 2)) << 16);
    let elapsed = now.wrapping_sub(base);

    m.set_reg(Reg::Ax, elapsed as u16);
    m.set_reg(Reg::Dx, (elapsed >> 16) as u16);
}

/// Original: MAJIK+0x002BC (0810:02BC), entered by near call.
///
/// Open the data file and report its size.
///
/// Four separate things are refused, and only the first is distinguished: a
/// file that will not open answers a fixed code, while one that is empty, or
/// longer than a signed word can index, or whose length has any high bits at
/// all, answers *whatever error code the caller passed in*. So the caller
/// chooses what its own failure looks like, and cannot tell those three apart.
///
/// Every refusal after the open also closes the file, so a caller that retries
/// is opening it again rather than reusing a handle.
pub fn open_data_file_abi(m: &mut dyn Machine) {
    let caller_error = m.arg16(0);
    let name_at = m.bytes_of(m.ref_arg(3));
    let name = m.read_string(name_at);
    let into = m.bytes_of(m.ref_arg(1));
    let answer = open_and_size(m, &name, into, caller_error);
    m.set_reg(Reg::Ax, answer);
}

/// Open a named file and record its size, answering nought or an error code.
pub fn open_and_size(m: &mut dyn Machine, name: &str, into: u32, caller_error: u16) -> u16 {
    m.dos_open_named(name, false);
    if m.flag(Flag::Carry) {
        return CANNOT_OPEN;
    }
    let handle = m.reg(Reg::Ax);
    m.write16(m.data() + DATA_HANDLE, handle);

    m.dos_seek(handle, 0, FROM_END);
    let size = m.reg(Reg::Ax);
    let high = m.reg(Reg::Dx);
    let usable = !m.flag(Flag::Carry) && size != 0 && high == 0 && size <= LARGEST_FILE;

    if !usable {
        m.set_reg(Reg::Ax, (m.reg(Reg::Ax) & 0x00FF) | (CLOSE_REQUEST << 8));
        m.dos_close(handle);
        return caller_error;
    }
    m.write16(into, size);
    0
}

/// Original: MAJIK+0x008DA (0810:08DA), entered by near call, from 2 sites.
///
/// Open a data file, trying it with a directory in front of the name and then
/// without.
///
/// The fallback is unconditional -- any failure of the first attempt leads to
/// the second, not just a missing file -- so a file that exists in the
/// directory but is empty or too large sends the search to the bare name and
/// reports on *that* instead. The first failure is discarded entirely.
///
/// The size is cleared before either attempt, so a caller that ignores the
/// answer sees nought rather than whatever was there.
pub fn open_with_or_without_directory_abi(m: &mut dyn Machine) {
    let caller_error = m.arg16(0);
    let into = m.bytes_of(m.ref_arg(1));
    m.write16(into, 0);

    let name = m.read_string(m.bytes_of(m.ref_arg(3)));
    let directory = m.read_string(m.bytes_of(m.ref_arg(5)));

    let note_at = m.data() + FAILURE_NOTE;
    let with = open_and_size(m, &format!("{directory}{name}"), into, caller_error);
    m.write16(note_at, with);
    if with == 0 {
        m.set_reg(Reg::Ax, 0);
        return;
    }

    let without = open_and_size(m, &name, into, caller_error);
    m.write16(note_at, without);
    m.set_reg(Reg::Ax, u16::from(without != 0));
}

/// Where the table of environment strings is kept, as a load-image offset, and
/// how wide one entry is.
const ENVIRONMENT: u32 = 0x3_FEA1;
const ENVIRONMENT_STRIDE: u32 = 4;

/// Original: MAJIK+0x3ED72 (46E7:0002), entered by far call.
///
/// `getenv`: find a named environment string and answer a pointer to its value.
///
/// Three separate things answer null and none is distinguished: no name given,
/// an empty name, and no match. So a caller cannot tell "you asked for nothing"
/// from "there is no such setting".
///
/// The match requires the name to be followed by an equals sign, so a setting
/// whose name merely *starts* with what was asked for is passed over -- asking
/// for PATH does not find PATHEXT. The answer points past the equals sign, at
/// the value rather than at the whole string.
pub fn find_environment_abi(m: &mut dyn Machine) {
    let wanted = m.ref_arg(0);
    let found = (|| {
        if wanted.is_null() {
            return None;
        }
        let name = m.read_string(m.bytes_of(wanted));
        if name.is_empty() {
            return None;
        }
        let mut cursor = m.read_pointer(m.image(ENVIRONMENT))?;
        loop {
            let entry = m.read_ref(cursor).non_null()?;
            let at = m.bytes_of(entry);
            // An empty string ends the table as surely as a null pointer does.
            if m.read8(at) == 0 {
                return None;
            }
            let text = m.read_string(at);
            if text.len() > name.len()
                && text.starts_with(&name)
                && text.as_bytes()[name.len()] == b'='
            {
                return Some(m.ref_plus(entry, name.len() as u16 + 1));
            }
            cursor += ENVIRONMENT_STRIDE;
        }
    })();
    let answer = found.unwrap_or_else(|| m.null_ref());
    m.set_ref_result(answer);
}
