//! Video-mode detection in the program's own startup.

use crate::machine::{Flag, Machine, Reg};

/// Original: MAJIK+0x023C1 (0810:23C1), entered by near call, 2 instructions.
///
/// Clear the low byte of AX, and with it the carry flag.
///
/// The carry is the part that matters. The one caller follows this with `jae`,
/// which tests carry -- and `xor` always clears it, so that branch is taken
/// every time and the code it skips can never run. Declaring only the register
/// would have left the port free to leave a stale carry behind and send the
/// caller down a path the original never takes.
pub fn clear_low_byte_and_carry_abi(m: &mut dyn Machine) {
    m.set_reg(Reg::Ax, m.reg(Reg::Ax) & 0xFF00);
    m.set_flag(Flag::Carry, false);
    m.set_flag(Flag::Zero, true);
}

/// Original: MAJIK+0x02391 (0810:2391), entered by near call, 7 instructions.
///
/// Classify a video mode, answering in carry.
///
/// The original is a chain of comparisons that falls through to whichever one
/// decides the answer, and it uses `cmc` to invert a comparison rather than
/// spending an instruction on the opposite test -- so reading the carry out of
/// it means following the complement as well as the compares. Carry ends up set
/// for a mode below two or in the range six to seven, which is the set of modes
/// the caller treats differently.
pub fn classify_video_mode(mode: u8) -> bool {
    mode < 2 || (6..8).contains(&mode)
}

pub fn classify_video_mode_abi(m: &mut dyn Machine) {
    let mode = m.reg(Reg::Cx) as u8;
    m.set_flag(Flag::Carry, classify_video_mode(mode));
    // The last comparison the original reaches is against eight, and only the
    // branch that gets there leaves a meaningful zero flag.
    m.set_flag(Flag::Zero, mode == 8);
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn carry_marks_modes_below_two_and_six_to_seven() {
        assert!(classify_video_mode(0));
        assert!(classify_video_mode(1));
        assert!(!classify_video_mode(2));
        assert!(!classify_video_mode(5));
        assert!(classify_video_mode(6));
        assert!(classify_video_mode(7));
        assert!(!classify_video_mode(8));
        assert!(!classify_video_mode(19));
    }
}

/// Original: MAJIK+0x04003 (0810:4003).
///
/// Turbo C's `int86` for the video interrupt: forwards whatever it was given,
/// saving BP around the call because the BIOS may destroy it.
///
/// **Not registered as a port.** It is reached from twelve far call sites and
/// five near ones, and the near ones push CS first to fake a far frame -- so
/// what it returns to depends on how it was entered, and a port has to declare
/// one convention for all of them. Getting that wrong unbalances the stack
/// somewhere other than where the mistake is, which is exactly what happened:
/// the shadow check caught the port returning to a different address entirely.
///
/// Left written but uninstalled until the call sites are classified rather than
/// counted.
#[allow(dead_code)]
pub fn bios_video_call_abi(m: &mut dyn Machine) {
    m.bios_video();
}

/// Original: MAJIK+0x02333 (0810:2333), entered by near call.
///
/// Whether the display is one of the older adapters, answered in carry.
///
/// **Not registered as a port.** The request it makes -- AH=12h, return
/// configuration -- is not implemented by the video handler, which answers with
/// an unhandled stop. An interrupt would surface that; a port calling the
/// handler directly gets no result and carries on with whatever was in the
/// registers, and the shadow check caught it returning to an address made of
/// leftovers. Ports can reach the video BIOS, but only for requests the handler
/// actually serves, and nothing checks that yet.
#[allow(dead_code)]
///
/// It asks the BIOS for its configuration and carries only if *all three*
/// answers are small: the memory size below twelve, the feature bits at most
/// one, and the switch setting at most three. A newer adapter fails any one of
/// them and the carry stays clear, so this is a test for "old", not a test for
/// "known".
pub fn display_is_old_abi(m: &mut dyn Machine) {
    const REQUEST: u16 = 0x1200;
    const RETURN_CONFIGURATION: u16 = 0x10;
    const NEWEST_OLD_MEMORY: u8 = 0xC;
    const NEWEST_OLD_FEATURES: u8 = 1;
    const NEWEST_OLD_SWITCHES: u8 = 3;

    m.set_reg(Reg::Ax, REQUEST);
    m.set_reg(Reg::Bx, 0xFF00 | RETURN_CONFIGURATION);
    m.set_reg(Reg::Cx, 0x000F);
    m.bios_video();

    let memory = m.reg(Reg::Cx) as u8;
    let features = (m.reg(Reg::Bx) >> 8) as u8;
    let switches = m.reg(Reg::Bx) as u8;
    let old = (memory as i8) < NEWEST_OLD_MEMORY as i8
        && (features as i8) <= NEWEST_OLD_FEATURES as i8
        && (switches as i8) <= NEWEST_OLD_SWITCHES as i8;
    m.set_flag(Flag::Carry, old);
}
