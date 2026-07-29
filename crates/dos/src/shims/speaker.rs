//! Driving the PC speaker.
//!
//! The speaker is one bit of hardware reached through two ports: timer channel
//! two divides the system clock to set the pitch, and the low two bits of the
//! keyboard controller's port B gate its output. There is no other way to make
//! a sound on this machine, so these ports are the whole interface.

use crate::shims::machine::{Machine, Reg};

/// Timer channel two's data port, and the command port that configures it.
const TIMER_CHANNEL_2: u16 = 0x42;
const TIMER_COMMAND: u16 = 0x43;
/// Channel two, both divisor bytes low first, square-wave mode. The value the
/// original writes verbatim.
const CHANNEL_2_SQUARE_WAVE: u8 = 0xB6;

/// The timer's input clock. The divisor written to channel two divides this to
/// give the pitch, so the whole of `sound` is this number over the frequency.
const TIMER_CLOCK: u32 = 0x0012_34DD;

/// Keyboard controller port B. Its low two bits gate the speaker: one enables
/// the timer's output, the other drives the cone.
const PORT_B: u16 = 0x61;
const SPEAKER_GATE: u8 = 0b11;

/// Original: MAJIK+0x3F498 (4756:0038), entered by far call, 8 times from 4
/// sites.
///
/// Turbo C's `nosound`. Closes the gate and leaves the timer alone, so the
/// pitch that was programmed stays programmed and only stops being heard.
pub fn stop_sound(m: &mut dyn Machine) {
    let gates = m.port_in(PORT_B);
    m.port_out(PORT_B, gates & !SPEAKER_GATE);
}

pub fn stop_sound_abi(m: &mut dyn Machine) {
    stop_sound(m);
}

/// Original: MAJIK+0x3F465 (4756:0005), entered by far call, 1,077 times from
/// 4 sites.
///
/// Turbo C's `sound`. Programs the pitch and opens the gate.
///
/// Frequencies of eighteen hertz and below are ignored outright. That is not a
/// judgement about hearing: the divisor is the clock over the frequency, and
/// below nineteen it no longer fits in the sixteen bits the timer takes, so the
/// original compares against the high half of the clock first and returns
/// rather than letting the divide overflow.
///
/// The gate is only opened, and the mode only rewritten, when the speaker was
/// silent. A tone that is already sounding just has its divisor replaced, which
/// is what lets the game slide from one pitch to another without a click.
pub fn start_sound_abi(m: &mut dyn Machine) {
    let frequency = u32::from(m.arg16(0));
    start_sound(m, frequency);
}

pub fn start_sound(m: &mut dyn Machine, frequency: u32) {
    if frequency <= TIMER_CLOCK >> 16 {
        return;
    }
    let divisor = (TIMER_CLOCK / frequency) as u16;

    let gates = m.port_in(PORT_B);
    if gates & SPEAKER_GATE == 0 {
        m.port_out(PORT_B, gates | SPEAKER_GATE);
        m.port_out(TIMER_COMMAND, CHANNEL_2_SQUARE_WAVE);
    }
    m.port_out(TIMER_CHANNEL_2, divisor as u8);
    m.port_out(TIMER_CHANNEL_2, (divisor >> 8) as u8);
}

/// Where the effect loop reads its tick length, as a load-image offset.
const EFFECT_TICK: u32 = 0x5_195C;

/// Original: MAJIK+0x37EB6 (3E35:1C66), entered by far call.
///
/// Play a warble: a tone that jumps to a new random pitch each step.
///
/// The pitch is a fresh draw each time, taken modulo the spread, added to the
/// base and then shifted down by half the spread -- so it wanders either side
/// of the base rather than above it. Every step costs a draw, which is why a
/// long effect moves the generator further than a short one and changes what
/// comes after it.
///
/// How many steps is the requested length divided by a tick read from the
/// game's own state, so the same effect is shorter on a machine that thinks its
/// ticks are longer. The comparison is unsigned and the count is computed
/// before each step rather than once, though nothing changes it in between.
pub fn play_warble_abi(m: &mut dyn Machine) {
    let base = m.arg16(0);
    let spread = m.arg16(1);
    let length = m.arg16(2);

    let mut step: u16 = 0;
    loop {
        let tick = m.read16(m.image(EFFECT_TICK));
        if tick == 0 || length / tick <= step {
            break;
        }
        let (_, drawn) = crate::shims::turbo_c::draw_random(m);
        let pitch = (drawn % spread.max(1))
            .wrapping_add(base)
            .wrapping_sub(spread >> 1);
        start_sound(m, u32::from(pitch));
        step += 1;
    }
    stop_sound(m);
    m.set_reg(Reg::Ax, 0);
}
