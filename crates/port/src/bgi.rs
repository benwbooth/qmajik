//! Helpers from the graphics library linked into the program.
//!
//! These are not game logic, but the game reaches them constantly and they are
//! entered by near call with their arguments already in registers, which makes
//! them a useful counterweight to the Turbo C routines: if the shim only ever
//! handled stack arguments and a result in AX it would fit half the binary.
//!
//! They read their state out of the data segment their caller had loaded, at
//! fixed offsets. The offsets are named here from what the code does with
//! them; where a name is a guess rather than a deduction, it says so.

use crate::machine::{signed, Flag, Machine, Reg};

/// Viewport origin, added to a coordinate to place it on the screen.
const VIEWPORT_LEFT: u32 = 0x84;
const VIEWPORT_TOP: u32 = 0x86;

/// The clipping rectangle, in screen coordinates.
const CLIP_LEFT: u32 = 0x88;
const CLIP_TOP: u32 = 0x8A;
const CLIP_RIGHT: u32 = 0x8C;
const CLIP_BOTTOM: u32 = 0x8E;
/// Non-zero disables clipping, so everything counts as visible.
const CLIPPING_OFF: u32 = 0x92;

/// Text settings, read by the two baseline helpers.
const TEXT_DIRECTION: u32 = 0x1381;
const TEXT_VERTICAL_JUSTIFY: u32 = 0x1382;
const TEXT_HORIZONTAL_JUSTIFY: u32 = 0x1383;
const CHARACTER_SIZE: u32 = 0x1384;
const LINE_HEIGHT: u32 = 0x1386;
const CHARACTER_HEIGHT: u32 = 0x138C;

/// Horizontal justification, as the original's comparisons spell it.
const CENTRED: u8 = 1;
const RIGHT_JUSTIFIED: u8 = 2;

/// Original: MAJIK+0x025AC (0A55:015C), entered by near call, 3 instructions,
/// 872 times from 4 sites.
///
/// Move a point from viewport coordinates to screen coordinates. The original
/// takes the point in AX and BX and adds the viewport origin to each.
pub fn offset_by_viewport_abi(m: &mut dyn Machine) {
    let base = m.data();
    let x = m.reg(Reg::Ax).wrapping_add(m.read16(base + VIEWPORT_LEFT));
    let y = m.reg(Reg::Bx).wrapping_add(m.read16(base + VIEWPORT_TOP));
    m.set_reg(Reg::Ax, x);
    m.set_reg(Reg::Bx, y);
}

/// Original: MAJIK+0x037AD (0A55:135D), entered by near call, 14 instructions,
/// 335 times from 2 sites.
///
/// Whether a point is inside the clipping rectangle, answered in carry.
///
/// The original mixes signed and unsigned comparisons, and the mixture is not
/// an accident to be tidied away: the two upper bounds are tested with `ja`
/// and the two lower bounds with `jl`. A coordinate above the right edge is
/// therefore rejected as a large unsigned number, while a negative coordinate
/// is rejected as a small signed one -- so a point at x = -1 is outside by the
/// left test, not accidentally inside by the right one.
pub fn clip_point_visible(x: u16, y: u16, clip: ClipRectangle, clipping_off: bool) -> bool {
    if clipping_off {
        return true;
    }
    if x > clip.right || y > clip.bottom {
        return false;
    }
    if signed(x) < signed(clip.left) || signed(y) < signed(clip.top) {
        return false;
    }
    true
}

/// The clipping rectangle, as the two comparisons need it.
#[derive(Clone, Copy, Debug)]
pub struct ClipRectangle {
    pub left: u16,
    pub top: u16,
    pub right: u16,
    pub bottom: u16,
}

pub fn clip_point_visible_abi(m: &mut dyn Machine) {
    let base = m.data();
    let clip = ClipRectangle {
        left: m.read16(base + CLIP_LEFT),
        top: m.read16(base + CLIP_TOP),
        right: m.read16(base + CLIP_RIGHT),
        bottom: m.read16(base + CLIP_BOTTOM),
    };
    let visible = clip_point_visible(
        m.reg(Reg::Ax),
        m.reg(Reg::Bx),
        clip,
        m.read8(base + CLIPPING_OFF) != 0,
    );
    m.set_flag(Flag::Carry, visible);
}

/// Original: MAJIK+0x0395B (0A55:150B), entered by near call, 14 instructions,
/// 28 times from 1 site.
///
/// Shift a text baseline vertically for the current justification, by
/// subtracting from BX.
///
/// The height it works from depends on the writing direction: horizontal text
/// uses the line height directly, vertical text uses the character height
/// times the character size. Centred text then takes half that, less one.
pub fn text_baseline_offset_abi(m: &mut dyn Machine) {
    let base = m.data();
    let mut height = m.read16(base + LINE_HEIGHT);
    let vertical_justify = m.read8(base + TEXT_VERTICAL_JUSTIFY);

    if m.read8(base + TEXT_DIRECTION) != 1 {
        // Bottom-justified horizontal text sits on the baseline already.
        if vertical_justify == 0 {
            m.set_reg(Reg::Ax, height);
            return;
        }
        height = u16::from(m.read8(base + CHARACTER_HEIGHT))
            .wrapping_mul(m.read16(base + CHARACTER_SIZE));
    }
    let shift = if vertical_justify == 1 {
        (height >> 1).wrapping_sub(1)
    } else {
        height
    };
    m.set_reg(Reg::Ax, shift);
    m.set_reg(Reg::Bx, m.reg(Reg::Bx).wrapping_sub(shift));
}

/// Original: MAJIK+0x03982 (0A55:1532), entered by near call, 13 instructions,
/// 28 times from 1 site.
///
/// The same shift for horizontal justification.
///
/// The width comes from the writing direction exactly as the baseline helper's
/// height does, but the justification is then applied whichever direction the
/// text runs -- the two tests are sequential in the original, not nested. Only
/// right-justified text is left alone, because the caller has already placed
/// it; centred text moves back half the width and left-justified text all of
/// it.
pub fn text_horizontal_offset_abi(m: &mut dyn Machine) {
    let base = m.data();
    let mut width = m.read16(base + LINE_HEIGHT);
    if m.read8(base + TEXT_DIRECTION) == 1 {
        width = u16::from(m.read8(base + CHARACTER_HEIGHT))
            .wrapping_mul(m.read16(base + CHARACTER_SIZE));
    }

    if m.read8(base + TEXT_HORIZONTAL_JUSTIFY) == RIGHT_JUSTIFIED {
        m.set_reg(Reg::Ax, width);
        return;
    }
    let shift = if m.read8(base + TEXT_HORIZONTAL_JUSTIFY) == CENTRED {
        width >> 1
    } else {
        width
    };
    m.set_reg(Reg::Ax, shift);
    m.set_reg(Reg::Bx, m.reg(Reg::Bx).wrapping_sub(shift));
}

#[cfg(test)]
mod tests {
    use super::*;

    const CLIP: ClipRectangle = ClipRectangle {
        left: 0,
        top: 0,
        right: 639,
        bottom: 479,
    };

    #[test]
    fn points_inside_the_rectangle_are_visible() {
        assert!(clip_point_visible(0, 0, CLIP, false));
        assert!(clip_point_visible(639, 479, CLIP, false));
        assert!(!clip_point_visible(640, 0, CLIP, false));
        assert!(!clip_point_visible(0, 480, CLIP, false));
    }

    #[test]
    fn negative_coordinates_fail_the_signed_lower_bound() {
        // The upper bounds are unsigned, so 0xFFFF passes `x > right` only
        // because it does not -- it is caught by the signed lower bound
        // instead. Getting this backwards would let points off the left edge
        // draw at the far right.
        assert!(!clip_point_visible(0xFFFF, 10, CLIP, false));
        assert!(!clip_point_visible(10, 0xFFFF, CLIP, false));
    }

    #[test]
    fn clipping_disabled_admits_everything() {
        assert!(clip_point_visible(0xFFFF, 0xFFFF, CLIP, true));
    }
}
