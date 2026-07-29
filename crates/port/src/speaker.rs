//! Driving the PC speaker.
//!
//! The speaker is one bit of hardware reached through two ports: timer channel
//! two divides the system clock to set the pitch, and the low two bits of the
//! keyboard controller's port B gate its output. There is no other way to make
//! a sound on this machine, so these ports are the whole interface.

use crate::machine::Machine;

/// Keyboard controller port B. Its low two bits gate the speaker: one enables
/// the timer's output, the other drives the cone.
const PORT_B: u16 = 0x61;
const SPEAKER_GATE: u8 = 0b11;

/// Original: MAJIK+0x3F498 (4756:0038), entered by far call, 8 times from 4
/// sites.
///
/// Turbo C's `nosound`. Closes the gate and leaves the timer alone, so the
/// pitch that was programmed stays programmed and only stops being heard.
pub fn stop_sound_abi(m: &mut dyn Machine) {
    let gates = m.port_in(PORT_B);
    m.port_out(PORT_B, gates & !SPEAKER_GATE);
}
