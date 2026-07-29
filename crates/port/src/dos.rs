//! Talking to the operating system.
//!
//! These are named for what they do rather than for the interrupt that does it,
//! which is what lets them outlive the interpreter: when the emulated machine
//! goes away a write is still a write.

use crate::machine::{Machine, Reg};

/// Where the runtime keeps the handle it opened, as an offset within whatever
/// data the caller had addressable. The original does not load a segment of its
/// own here, so this is read relative to the caller exactly as it is there.
const DATA_HANDLE: u32 = 0x40B;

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
