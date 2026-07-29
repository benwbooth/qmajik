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
