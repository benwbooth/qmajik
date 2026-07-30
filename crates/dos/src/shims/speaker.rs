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

/// The busy-wait the tone lengths come from, still emulated: calling it runs
/// the original spin under the interpreter, which advances the clock at
/// exactly the emulated rate.
const DELAY: u32 = 0x3_EC82;

fn hold(m: &mut dyn Machine, milliseconds: u16) {
    let target = m.ref_at(m.image(DELAY));
    m.call_with(target, &[milliseconds]);
}

/// NOT INSTALLED, with its trill and warble siblings, for a reason only a
/// human with speakers could find: a ported tone sequence plays out inside a
/// single machine step, so the host samples the speaker once at the end and
/// hears only the final note. Every headless measure calls these exact -- the
/// port writes match to the byte -- and the intro music is silent. They stay
/// emulated, spreading their tones across driver slices as the original does,
/// until the host consumes a timestamped tone stream instead of sampling.
///
/// Original: MAJIK+0x37EF8 (3E35:1CA8), entered by far call.
///
/// Sweep the speaker from one pitch toward another, holding each step, and
/// fall silent at the end. The limit is exclusive and the comparison signed,
/// so a step past the limit ends the sweep exactly as the original's does.
pub fn play_sweep_abi(m: &mut dyn Machine) {
    let mut pitch = m.arg16(0) as i16;
    let limit = m.arg16(1) as i16;
    let held = m.arg16(2);
    let step = m.arg16(3) as i16;
    while pitch < limit {
        start_sound(m, u32::from(pitch as u16));
        hold(m, held);
        pitch = pitch.wrapping_add(step);
    }
    stop_sound(m);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x37F2E (3E35:1CDE), entered by far call.
///
/// Alternate between two pitches so many times, holding each, then fall
/// silent.
pub fn play_trill_abi(m: &mut dyn Machine) {
    let first = m.arg16(0);
    let second = m.arg16(1);
    let held = m.arg16(2);
    let times = m.arg16(3) as i16;
    let mut turn = 0i16;
    while turn < times {
        start_sound(m, u32::from(first));
        hold(m, held);
        start_sound(m, u32::from(second));
        hold(m, held);
        turn += 1;
    }
    stop_sound(m);
    m.set_reg(Reg::Ax, 0);
}
