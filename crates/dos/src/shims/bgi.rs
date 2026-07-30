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

use crate::shims::machine::{signed, Flag, Machine, Ref, Reg};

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

/// Text settings: the writing direction, the justification along each axis,
/// the character cell width, the font height, and how many characters the
/// string being drawn has -- stored by the text vector's body (0A55:1393)
/// and read back by the justification helpers.
///
/// Which byte is which axis is settled by who reads them: the mover at
/// 0A55:14A8 hands its first helper the X coordinate and that helper reads
/// 0x1382, and hands its second the Y coordinate and that one reads 0x1383.
const TEXT_DIRECTION: u32 = 0x1381;
const TEXT_JUSTIFY_X: u32 = 0x1382;
const TEXT_JUSTIFY_Y: u32 = 0x1383;
const CHARACTER_SIZE: u32 = 0x1384;
const LINE_HEIGHT: u32 = 0x1386;
const TEXT_LENGTH: u32 = 0x138C;
/// Non-zero when the stroked-font renderer will place the text itself, so
/// the mover leaves that axis alone. Written as one word over both bytes:
/// cleared at 0A55:13F9, set at 0A55:1423, alongside the stroked-font flag.
const JUSTIFY_X_HANDLED: u32 = 0x138A;
const JUSTIFY_Y_HANDLED: u32 = 0x138B;

/// Current drawing colour.
const DRAW_COLOUR: u32 = 0x9A;
/// Fill setting, which the fill vector writes as one word.
const FILL_SETTING: u32 = 0x90;
/// Line style, thickness and pattern, written together by one driver vector.
const LINE_STYLE: u32 = 0x9E;
const LINE_THICKNESS: u32 = 0x9F;
const LINE_PATTERN: u32 = 0xA1;

/// Aspect ratio, as a numerator and denominator the stepping helpers scale by.
const ASPECT_X: u32 = 0x1150;
const ASPECT_Y: u32 = 0x1152;
/// The point the stepping helpers move.
const CURRENT_X: u32 = 0x1154;
const CURRENT_Y: u32 = 0x1156;
/// A second point, exchanged with the first when a shape is drawn backwards.
const OTHER_X: u32 = 0x1158;
const OTHER_Y: u32 = 0x115A;

/// The requested text size, and the table of metrics it indexes.
const TEXT_SIZE: u32 = 0x1388;
const TEXT_SIZE_TABLE: u32 = 0x1470;
/// The largest size the table holds; anything above is clamped to it.
const LARGEST_TEXT_SIZE: u16 = 10;

/// A span in character cells, and the ratios that turn it into pixels.
const SPAN_END: u32 = 0x157A;
const SPAN_START: u32 = 0x157C;
const SCALE_X_NUMERATOR: u32 = 0x1562;
const SCALE_X_DENOMINATOR: u32 = 0x1564;
const SCALE_Y_NUMERATOR: u32 = 0x1566;
const SCALE_Y_DENOMINATOR: u32 = 0x1568;
const SCALED_WIDTH: u32 = 0x158A;
const SCALED_HEIGHT: u32 = 0x158C;

/// The screen's own far edges, which the clip reset restores to.
const SCREEN_RIGHT: u32 = 0x7D;
const SCREEN_BOTTOM: u32 = 0x7F;
/// Where the driver remembers the point drawing continues from.
const CURRENT_POSITION_X: u32 = 0x300;
const CURRENT_POSITION_Y: u32 = 0x302;

/// Where the driver remembers a block it was handed, once it recognises it.
const RECOGNISED_BLOCK: u32 = 0x1588;
/// The byte a recognised block starts with.
const BLOCK_MARK: u8 = b'+';

/// Justification, as the original's comparisons spell it: nought is left
/// along X and bottom along Y, one is centred on either axis, two is right
/// along X and top along Y.
const CENTRED: u8 = 1;
const TOP_JUSTIFIED: u8 = 2;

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

/// The clipping rectangle, as the two comparisons need it.

pub fn clip_point_visible_abi(m: &mut dyn Machine) {
    let base = m.data();
    let clip = port::display::ClipRectangle {
        left: m.read16(base + CLIP_LEFT),
        top: m.read16(base + CLIP_TOP),
        right: m.read16(base + CLIP_RIGHT),
        bottom: m.read16(base + CLIP_BOTTOM),
    };
    let visible = port::display::clip_point_visible(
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
/// Shift the text start back along X for the horizontal justification, by
/// subtracting from BX -- which holds the X coordinate when the mover at
/// 0A55:14A8 calls this.
///
/// The width it shifts by depends on the writing direction: horizontal text
/// uses the string's own width -- its length times the character cell -- and
/// vertical text the font height, which is the column's width on screen.
/// Left-justified horizontal text starts where it was asked to; centred text
/// moves back half the width less one, right-justified text the whole width.
/// Vertical text skips the left-justified early exit, so it always moves.
///
/// (Previously named `text_baseline_offset`, with the axes read backwards;
/// the text vector's body settles which coordinate this is handed.)
pub fn justify_text_x_abi(m: &mut dyn Machine) {
    let base = m.data();
    let mut width = m.read16(base + LINE_HEIGHT);
    let justify = m.read8(base + TEXT_JUSTIFY_X);

    if m.read8(base + TEXT_DIRECTION) != 1 {
        // Left-justified horizontal text starts where it was asked to.
        if justify == 0 {
            m.set_reg(Reg::Ax, width);
            return;
        }
        width = u16::from(m.read8(base + TEXT_LENGTH))
            .wrapping_mul(m.read16(base + CHARACTER_SIZE));
    }
    let shift = if justify == CENTRED {
        (width >> 1).wrapping_sub(1)
    } else {
        width
    };
    m.set_reg(Reg::Ax, shift);
    m.set_reg(Reg::Bx, m.reg(Reg::Bx).wrapping_sub(shift));
}

/// Original: MAJIK+0x03982 (0A55:1532), entered by near call, 13 instructions,
/// 28 times from 1 site.
///
/// The same shift along Y, for the vertical justification -- the mover hands
/// this one the Y coordinate in BX.
///
/// The height comes from the writing direction the mirror of the X helper's
/// width: horizontal text uses the font height, vertical text the string's
/// length times the character cell. The justification is then applied
/// whichever direction the text runs -- the two tests are sequential in the
/// original, not nested. Only top-justified text is left alone, because the
/// given Y is already its top; centred text moves up half the height and
/// bottom-justified text all of it.
///
/// (Previously named `text_horizontal_offset`, with the axes read backwards.)
pub fn justify_text_y_abi(m: &mut dyn Machine) {
    let base = m.data();
    let mut height = m.read16(base + LINE_HEIGHT);
    if m.read8(base + TEXT_DIRECTION) == 1 {
        height = u16::from(m.read8(base + TEXT_LENGTH))
            .wrapping_mul(m.read16(base + CHARACTER_SIZE));
    }

    if m.read8(base + TEXT_JUSTIFY_Y) == TOP_JUSTIFIED {
        m.set_reg(Reg::Ax, height);
        return;
    }
    let shift = if m.read8(base + TEXT_JUSTIFY_Y) == CENTRED {
        height >> 1
    } else {
        height
    };
    m.set_reg(Reg::Ax, shift);
    m.set_reg(Reg::Bx, m.reg(Reg::Bx).wrapping_sub(shift));
}

/// Original: MAJIK+0x024F7 (0A55:00A7), entered by near call, 1 instruction,
/// 21 times.
///
/// A driver vector that does nothing. The graphics driver is reached through a
/// table of entry points and has to fill every slot, so the ones it does not
/// implement are a bare `ret`. Worth porting rather than skipping precisely
/// because it is reached: leaving it emulated would leave the table half
/// ported for no reason.
pub fn driver_vector_noop_abi(_m: &mut dyn Machine) {}

/// Original: MAJIK+0x02704 (0A55:02B4), entered by near call, 2 instructions,
/// 64 times.
///
/// The driver's colour vector: set the colour subsequent drawing uses.
pub fn set_draw_colour_abi(m: &mut dyn Machine) {
    let base = m.data();
    let colour = m.reg(Reg::Ax);
    m.write16(base + DRAW_COLOUR, colour);
}

/// Original: MAJIK+0x02713 (0A55:02C3), entered by near call, 6 instructions,
/// 18 times.
///
/// The driver's fill vector. A pattern of 0xFF means "use the default", which
/// the original spells as the constant below rather than by consulting
/// anything -- so the port says it the same way rather than inventing a
/// meaning for the value.
pub fn set_fill_setting_abi(m: &mut dyn Machine) {
    const DEFAULT_FILL: u16 = 0x0C0C;
    const USE_DEFAULT: u8 = 0xFF;

    let base = m.data();
    let requested = m.reg(Reg::Ax);
    let setting = if requested as u8 == USE_DEFAULT {
        DEFAULT_FILL
    } else {
        requested
    };
    m.write16(base + FILL_SETTING, setting);
}

/// Original: MAJIK+0x02744 (0A55:02F4), entered by near call, 4 instructions,
/// 5 times.
///
/// The driver's line-style vector: style in AL, thickness in CL, pattern in BX.
pub fn set_line_style_abi(m: &mut dyn Machine) {
    let base = m.data();
    let (style, thickness, pattern) = (m.reg(Reg::Ax) as u8, m.reg(Reg::Cx) as u8, m.reg(Reg::Bx));
    m.write8(base + LINE_STYLE, style);
    m.write8(base + LINE_THICKNESS, thickness);
    m.write16(base + LINE_PATTERN, pattern);
}

/// Original: MAJIK+0x0254D (0A55:00FD), entered by near call, 5 instructions.
///
/// The driver's clipping vector: the rectangle [`clip_point_visible`] then
/// tests against, given as left, top, right and bottom in AX, BX, CX and DX.
pub fn set_clip_rectangle(m: &mut dyn Machine, left: u16, top: u16, right: u16, bottom: u16) {
    let base = m.data();
    for (offset, value) in [
        (CLIP_LEFT, left),
        (CLIP_TOP, top),
        (CLIP_RIGHT, right),
        (CLIP_BOTTOM, bottom),
    ] {
        m.write16(base + offset, value);
    }
}

pub fn set_clip_rectangle_abi(m: &mut dyn Machine) {
    let base = m.data();
    for (offset, value) in [
        (CLIP_LEFT, m.reg(Reg::Ax)),
        (CLIP_TOP, m.reg(Reg::Bx)),
        (CLIP_RIGHT, m.reg(Reg::Cx)),
        (CLIP_BOTTOM, m.reg(Reg::Dx)),
    ] {
        m.write16(base + offset, value);
    }
}

/// Original: MAJIK+0x0382A (0A55:13DA), entered by near call, 3 instructions.
///
/// Set the character size and line height the two text helpers read.
pub fn set_text_metrics_abi(m: &mut dyn Machine) {
    let base = m.data();
    let (size, height) = (m.reg(Reg::Bx), m.reg(Reg::Cx));
    m.write16(base + CHARACTER_SIZE, size);
    m.write16(base + LINE_HEIGHT, height);
}

/// Scale a distance by the aspect ratio and step the current point by it.
///
/// The original is `imul` then `idiv`, which multiplies into a 32-bit
/// intermediate before dividing, so a product that would not fit in 16 bits is
/// still divided down correctly. Doing this in `i16` throughout would overflow
/// where the original does not, so the port widens exactly as the hardware does.
fn step_aspect(m: &mut dyn Machine, from: u32, by: u32, over: u32, moving: u32) {
    let base = m.data();
    let distance = i32::from(signed(m.reg(Reg::Ax)) - signed(m.read16(base + from)));
    let product = distance * i32::from(signed(m.read16(base + by)));
    let divisor = i32::from(signed(m.read16(base + over)));
    // A zero divisor traps on the hardware. Nothing sets these to zero in any
    // run seen so far, and inventing a result would be worse than leaving the
    // point where it was.
    if divisor == 0 {
        return;
    }
    let scaled = (product / divisor) as u16;
    m.set_reg(Reg::Ax, scaled);
    m.set_reg(Reg::Dx, (product % divisor) as u16);
    let moved = m.read16(base + moving).wrapping_add(scaled);
    m.write16(base + moving, moved);
}

/// Original: MAJIK+0x0373E (0A55:12EE), entered by near call, 5 instructions.
///
/// Never reached in any recorded session, so it is ported but unverified --
/// `--example status` lists it as such rather than counting it as proven.
pub fn advance_scaled_x_abi(m: &mut dyn Machine) {
    step_aspect(m, CURRENT_Y, ASPECT_X, ASPECT_Y, CURRENT_X);
}

/// Original: MAJIK+0x0374F (0A55:12FF), entered by near call, 5 instructions.
///
/// The same step with the axes exchanged. Also never reached in a recorded
/// session.
pub fn advance_scaled_y_abi(m: &mut dyn Machine) {
    step_aspect(m, CURRENT_X, ASPECT_Y, ASPECT_X, CURRENT_Y);
}

/// Original: MAJIK+0x03729 (0A55:12D9), entered by near call, 7 instructions.
///
/// Exchange the current point with the saved one. The original does it with
/// `xchg` through AX because an 8086 cannot swap two memory words directly;
/// with names for the four words it is two swaps.
pub fn swap_current_point_abi(m: &mut dyn Machine) {
    let base = m.data();
    for (a, b) in [(CURRENT_X, OTHER_X), (CURRENT_Y, OTHER_Y)] {
        let (first, second) = (m.read16(base + a), m.read16(base + b));
        m.write16(base + a, second);
        m.write16(base + b, first);
    }
    // The original leaves the last value it moved through AX.
    let last = m.read16(base + OTHER_Y);
    m.set_reg(Reg::Ax, last);
}

/// Original: MAJIK+0x038DF (0A55:148F), entered by near call, 10 instructions.
///
/// Look up the metrics for the requested text size, returning the width in BX
/// and the height in CX.
///
/// The table holds one word per size and the two bytes are the two numbers, so
/// the original ends by splitting a word it already has rather than reading
/// twice. Sizes above the largest the table holds are clamped rather than
/// rejected, which is why an absurd size draws as the biggest one.
pub fn lookup_text_size_abi(m: &mut dyn Machine) {
    let base = m.data();
    let size = m.read16(base + TEXT_SIZE).min(LARGEST_TEXT_SIZE);
    let entry = m.read16(base + TEXT_SIZE_TABLE + u32::from(size) * 2);
    m.set_reg(Reg::Bx, entry & 0x00FF);
    m.set_reg(Reg::Cx, entry >> 8);
}

/// Original: MAJIK+0x03AC1 (0A55:1671), entered by near call, 12 instructions,
/// twice from 3 sites.
///
/// Turn a span in character cells into a size in pixels, by scaling it through
/// the horizontal and vertical ratios separately.
///
/// The original multiplies before it divides, into the 32-bit product `mul`
/// leaves in DX:AX, so a span that would overflow sixteen bits partway is still
/// scaled correctly. The port widens the same way rather than rounding early.
pub fn scale_span_to_pixels_abi(m: &mut dyn Machine) {
    let base = m.data();
    let span = u32::from(
        (m.read8(base + SPAN_END)
            .wrapping_sub(m.read8(base + SPAN_START))) as u8,
    );

    for (numerator, denominator, into) in [
        (SCALE_X_NUMERATOR, SCALE_X_DENOMINATOR, SCALED_WIDTH),
        (SCALE_Y_NUMERATOR, SCALE_Y_DENOMINATOR, SCALED_HEIGHT),
    ] {
        let divisor = u32::from(m.read16(base + denominator));
        // A zero divisor traps on the hardware, and no run has produced one.
        if divisor == 0 {
            return;
        }
        let scaled = span * u32::from(m.read16(base + numerator)) / divisor;
        m.write16(base + into, scaled as u16);
        m.set_reg(Reg::Ax, scaled as u16);
    }
}

/// Original: MAJIK+0x025BE (0A55:016E), entered by near call, 96 times.
///
/// Move two points from viewport to screen coordinates at once, the first in AX
/// and BX and the second in CX and DX.
///
/// The original calls the single-point helper twice and exchanges the registers
/// around it, because that helper only knows about AX and BX. Written out there
/// is nothing to exchange.
pub fn offset_two_by_viewport_abi(m: &mut dyn Machine) {
    let base = m.data();
    let (left, top) = (
        m.read16(base + VIEWPORT_LEFT),
        m.read16(base + VIEWPORT_TOP),
    );
    for (x, y) in [(Reg::Ax, Reg::Bx), (Reg::Cx, Reg::Dx)] {
        let moved = (m.reg(x).wrapping_add(left), m.reg(y).wrapping_add(top));
        m.set_reg(x, moved.0);
        m.set_reg(y, moved.1);
    }
}

/// Original: MAJIK+0x0255D (0A55:010D), entered by near call, 89 times.
///
/// The driver's move vector: remember where drawing continues from, in screen
/// coordinates. The point arrives in viewport coordinates, so it is moved
/// first -- what is stored has the viewport already folded in.
pub fn set_current_position_abi(m: &mut dyn Machine) {
    offset_by_viewport_abi(m);
    let base = m.data();
    let (x, y) = (m.reg(Reg::Ax), m.reg(Reg::Bx));
    m.write16(base + CURRENT_POSITION_X, x);
    m.write16(base + CURRENT_POSITION_Y, y);
}

/// Original: MAJIK+0x02541 (0A55:00F1), entered by near call.
///
/// Open the clipping rectangle to the whole screen.
///
/// The far edges come from the screen's own limits rather than from constants,
/// so this stays correct in whichever mode the driver was initialised for.
pub fn reset_clip_to_screen(m: &mut dyn Machine) {
    let base = m.data();
    let (right, bottom) = (
        m.read16(base + SCREEN_RIGHT),
        m.read16(base + SCREEN_BOTTOM),
    );
    set_clip_rectangle(m, 0, 0, right, bottom);
    // The original leaves the corners it computed in the registers it used.
    m.set_reg(Reg::Ax, 0);
    m.set_reg(Reg::Bx, 0);
    m.set_reg(Reg::Cx, right);
    m.set_reg(Reg::Dx, bottom);
}

pub fn reset_clip_to_screen_abi(m: &mut dyn Machine) {
    reset_clip_to_screen(m);
}

/// Original: MAJIK+0x025C1 (0A55:0171), entered by near call, 448 times.
///
/// Move only the second of two points into screen coordinates, leaving the
/// first alone.
///
/// The original reaches this by entering the two-point helper partway through,
/// after its first transform has already happened -- so this is the same code
/// with a different starting line rather than a separate routine. It survives
/// as its own entry because the driver's table points at it.
pub fn offset_second_by_viewport_abi(m: &mut dyn Machine) {
    let base = m.data();
    let (left, top) = (
        m.read16(base + VIEWPORT_LEFT),
        m.read16(base + VIEWPORT_TOP),
    );
    let moved = (
        m.reg(Reg::Cx).wrapping_add(left),
        m.reg(Reg::Dx).wrapping_add(top),
    );
    m.set_reg(Reg::Cx, moved.0);
    m.set_reg(Reg::Dx, moved.1);
}

/// Original: MAJIK+0x03AB2 (0A55:1662), entered by near call.
///
/// Remember a block of data if it carries the expected mark.
///
/// The block arrives as a bare segment in DX -- not a whole pointer -- and only
/// its first byte is examined. An unmarked block is silently ignored rather
/// than reported, so a caller cannot tell a rejected block from an accepted one.
pub fn remember_marked_block_abi(m: &mut dyn Machine) {
    let block = m.segment_base(Reg::Dx);
    if m.read8(block) == BLOCK_MARK {
        let (base, segment) = (m.data(), m.reg(Reg::Dx));
        m.write16(base + RECOGNISED_BLOCK, segment);
    }
    m.set_reg(Reg::Si, 0);
}

/// The bit of the first argument that asks for clipping to be turned off again
/// once the viewport is set.
const VIEWPORT_UNCLIPPED: u16 = 0x8000;

/// Original: MAJIK+0x02500 (0A55:00B0), entered by near call.
///
/// The driver's viewport vector: set where drawing is placed and what it is
/// clipped to.
///
/// The corners are sorted rather than rejected, so a rectangle given
/// right-to-left is quietly turned the right way round. But a *negative* corner
/// or a far edge below one is rejected outright, and rejection does not leave
/// the old viewport alone -- it opens the clip to the whole screen, so a bad
/// request is more permissive than a good one.
///
/// The top bit of the first argument asks for the clip to be reopened after the
/// viewport is set, which undoes the rectangle just installed while keeping the
/// origin. That is how the caller says "place drawing here but do not clip it".
pub fn set_viewport_abi(m: &mut dyn Machine) {
    let requested = m.reg(Reg::Ax);
    let base = m.data();
    m.write16(base + VIEWPORT_LEFT, 0);
    m.write16(base + VIEWPORT_TOP, 0);

    // The flag bit is not part of the coordinate.
    let mut left = requested & !VIEWPORT_UNCLIPPED;
    let mut right = m.reg(Reg::Cx);
    let mut top = m.reg(Reg::Bx);
    let mut bottom = m.reg(Reg::Dx);
    if left >= right {
        std::mem::swap(&mut left, &mut right);
    }
    if top >= bottom {
        std::mem::swap(&mut top, &mut bottom);
    }

    let sensible =
        signed(left) >= 0 && signed(top) >= 0 && signed(right) >= 1 && signed(bottom) >= 1;
    if !sensible {
        reset_clip_to_screen(m);
        return;
    }

    m.write16(base + VIEWPORT_LEFT, left);
    m.write16(base + VIEWPORT_TOP, top);
    set_clip_rectangle(m, left, top, right, bottom);
    m.set_reg(Reg::Ax, left);
    m.set_reg(Reg::Bx, top);
    m.set_reg(Reg::Cx, right);
    m.set_reg(Reg::Dx, bottom);

    if requested & VIEWPORT_UNCLIPPED != 0 {
        reset_clip_to_screen(m);
    }
}

/// The graphics calls this border is drawn with, as load-image offsets. They
/// are reached through the machine so it does not matter which are ported.
const GET_VIEWPORT: u32 = 0x1133;
const SET_COLOUR: u32 = 0x1F02;
const SET_FILL_STYLE: u32 = 0x13B1;
const SET_LINE_STYLE: u32 = 0x12FD;
const RECTANGLE: u32 = 0x133E;

/// A solid fill, a solid line and a one-pixel line, as the graphics library
/// numbers them.
const SOLID_FILL: u16 = 1;
const SOLID_LINE: u16 = 0;
const NO_PATTERN: u16 = 0;
const NORMAL_WIDTH: u16 = 1;

/// The four colours the border is banded in, and the setting that decides
/// whether the inner four bands are drawn at all.
const OUTER_COLOUR: u32 = 0x5_22DD;
const SECOND_COLOUR: u32 = 0x5_22E1;
const THIRD_COLOUR: u32 = 0x5_22ED;
const INNER_COLOUR: u32 = 0x5_22DB;
const BORDER_STYLE: u32 = 0x5_22B1;
/// The two styles that stop after the outer two bands.
const PLAIN_STYLES: [u16; 2] = [0, 2];

/// The viewport, as the graphics library reports it: four bounds then a
/// clipping flag.
const VIEWPORT_BYTES: u16 = 10;

/// Original: MAJIK+0x3719D (3E35:0F4D), entered by far call, from 10 sites.
///
/// Draw a banded border just inside the current viewport.
///
/// Each band is a rectangle one pixel further in than the last, so the effect
/// is a bevelled frame rather than a single line. The outer two bands are
/// always drawn; the inner four only for styles other than the plain ones, and
/// those four share two colours between them, a pair of bands each.
///
/// The rectangles are placed relative to the viewport rather than the screen --
/// the viewport is read only for its size, and the bands start at its origin.
pub fn draw_window_border_abi(m: &mut dyn Machine) {
    let view = m.scratch(VIEWPORT_BYTES);
    call_bgi(m, GET_VIEWPORT, &far_words(view));
    let at = m.bytes_of(view);
    let left = m.read16(at);
    let top = m.read16(at + 2);
    let right = m.read16(at + 4);
    let bottom = m.read16(at + 6);
    let width = right.wrapping_sub(left);
    let height = bottom.wrapping_sub(top);

    let band = |m: &mut dyn Machine, inset: u16| {
        call_bgi(
            m,
            RECTANGLE,
            &[
                inset,
                inset,
                width.wrapping_sub(inset),
                height.wrapping_sub(inset),
            ],
        );
    };

    let in_colour = |m: &mut dyn Machine, held: u32| {
        let colour = m.read16(m.image(held));
        call_bgi(m, SET_COLOUR, &[colour]);
        call_bgi(m, SET_FILL_STYLE, &[SOLID_FILL, colour]);
    };

    in_colour(m, OUTER_COLOUR);
    call_bgi(m, SET_LINE_STYLE, &[SOLID_LINE, NO_PATTERN, NORMAL_WIDTH]);
    band(m, 0);

    in_colour(m, SECOND_COLOUR);
    band(m, 1);

    let style = m.read16(m.image(BORDER_STYLE));
    if !PLAIN_STYLES.contains(&style) {
        in_colour(m, THIRD_COLOUR);
        band(m, 2);
        band(m, 3);

        in_colour(m, INNER_COLOUR);
        band(m, 4);
        band(m, 5);
    }

    // The callers read a result none of them use; the original still sets it.
    m.set_reg(Reg::Ax, 0);
}

/// Call one of the graphics wrappers by its load-image offset.
fn call_bgi(m: &mut dyn Machine, at: u32, arguments: &[u16]) -> u16 {
    let target = m.ref_at(m.image(at));
    m.call_with(target, arguments)
}

/// A pointer as the two words an argument list carries it in.
fn far_words(pointer: Ref) -> [u16; 2] {
    let raw = pointer.raw();
    [raw as u16, (raw >> 16) as u16]
}

/// Where the pen is, which the graphics library answers with no arguments at
/// all -- the original calls these with a half-built argument list beneath them
/// and they ignore it, which is the only reason that listing makes sense.
const PEN_TOP: u32 = 0x1216;
const PEN_LEFT: u32 = 0x120B;
/// Drawing a stored image, and drawing a glyph as layers.
const DRAW_IMAGE: u32 = 0x16BC;
const DRAW_GLYPH_LAYERS: u32 = 0x3_85C1;
/// Writing text and moving the pen along.
const DRAW_TEXT: u32 = 0x175F;
const DRAW_TEXT_AT: u32 = 0x20D0;

/// The glyphs that stand for rubble, and the box the walls are drawn with.
const RUBBLE: [u8; 5] = [0xFA, 0xF2, 0xF3, 0xF4, 0xF5];
const BOX_GLYPH: u8 = 0xDB;
/// The rubble glyph last chosen, offset so it indexes the image table.
const CHOSEN_RUBBLE: u32 = 0x4_057A;
const FIRST_INDEXED: u16 = 0xF2;
const INDEXED_KINDS: u16 = 3;
const UNINDEXED_KIND: u16 = 4;
/// Images: four bytes a kind, and the pair the box uses.
const RUBBLE_IMAGES: u32 = 0x5_22B3;
const IMAGE_STRIDE: u32 = 4;
const BOX_IMAGE: u32 = 0x5_22C7;
/// The colour that means "this is text, not a map square".
const TEXT_COLOUR: u32 = 0x5_22DD;

/// Original: MAJIK+0x36F9C (3E35:0D4C), entered by far call, from 38 sites.
///
/// Draw one square of the map, or a piece of text if the colour says so.
///
/// Rubble and walls are drawn from stored images rather than as characters, and
/// which rubble image is used depends on the glyph chosen for this level -- so
/// every rubble square on a level looks the same and the next level looks
/// different. Anything else is drawn as a glyph in layers.
///
/// All three go at wherever the pen already is, which is why each asks for the
/// position rather than being told it.
pub fn draw_map_square_abi(m: &mut dyn Machine) {
    let colour = m.arg16(0);
    let text = m.ref_arg(1);
    if colour == m.read16(m.image(TEXT_COLOUR)) {
        call_bgi(m, SET_COLOUR, &[colour]);
        call_bgi(m, DRAW_TEXT, &far_words(text));
        return m.set_reg(Reg::Ax, 0);
    }
    // Asked in the original\'s order, because asking is a call.
    let top = call_bgi(m, PEN_TOP, &[]);
    let left = call_bgi(m, PEN_LEFT, &[]);
    draw_square_at(m, left, top, text);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x370A5 (3E35:0E25), entered by far call, from 8 sites.
///
/// Draw one square of the map at a given place.
///
/// The same square drawing as [`draw_map_square_abi`], told where to go instead
/// of asking the pen, and writing its text without moving the pen afterwards --
/// which is the whole difference between the two, and why both exist.
pub fn draw_map_square_at_abi(m: &mut dyn Machine) {
    let colour = m.arg16(0);
    let left = m.arg16(1);
    let top = m.arg16(2);
    let text = m.ref_arg(3);
    if colour == m.read16(m.image(TEXT_COLOUR)) {
        call_bgi(m, SET_COLOUR, &[colour]);
        let words = far_words(text);
        call_bgi(m, DRAW_TEXT_AT, &[left, top, words[0], words[1]]);
        return m.set_reg(Reg::Ax, 0);
    }
    draw_square_at(m, left, top, text);
    m.set_reg(Reg::Ax, 0);
}

/// Rubble and walls come from stored images rather than being characters, and
/// which rubble image is used depends on the glyph chosen for this level -- so
/// every rubble square on a level matches and the next level differs. Anything
/// else is drawn as a glyph in layers.
fn draw_square_at(m: &mut dyn Machine, left: u16, top: u16, text: Ref) {
    let glyph = m.read8(m.bytes_of(text));
    let stored = if RUBBLE.contains(&glyph) {
        let chosen = m.read16(m.image(CHOSEN_RUBBLE)).wrapping_sub(FIRST_INDEXED);
        let kind = if chosen <= INDEXED_KINDS {
            chosen
        } else {
            UNINDEXED_KIND
        };
        Some(m.image(RUBBLE_IMAGES) + u32::from(kind) * IMAGE_STRIDE)
    } else if glyph == BOX_GLYPH {
        Some(m.image(BOX_IMAGE))
    } else {
        None
    };
    match stored {
        Some(image) => {
            let low = m.read16(image);
            let high = m.read16(image + 2);
            call_bgi(m, DRAW_IMAGE, &[left, top, low, high, 0]);
        }
        None => {
            call_bgi(m, DRAW_GLYPH_LAYERS, &[left, top, u16::from(glyph)]);
        }
    }
}

/// Waiting for a keystroke, and where the one just typed is parked so it can be
/// drawn as a string of one character.
const AWAIT_KEY: u32 = 0x4_52E4;
const ECHOED_BLOCK: u32 = 0x4_0570;
const ECHOED_OFFSET: u16 = 0x60;
/// Drawing a square, or in this case a character, at a given place.
const DRAW_AT: u32 = 0x3_70A5;
/// Escape, which is not echoed.
const NOT_ECHOED: u16 = 0x1B;

/// Original: MAJIK+0x38D78 (4084:0638), entered by far call, from 8 sites.
///
/// Wait for a keystroke and show it where the pen is, then answer what it was.
///
/// Escape is answered but not shown, so a caller offering a prompt gets a way
/// out that leaves no mark on the screen. The character echoes at the pen in
/// the text colour, and where the original reads the pen before waiting, this
/// reads it on every attempt -- the harness re-enters the whole port when the
/// key it wants has not arrived yet, and the reads are idempotent, so asking
/// again costs nothing and changes nothing.
///
/// Withdrawn once for calling the original's await through the machine, which
/// cannot block: a blocked callee asks the machine to stop, and call_far reads
/// the stop as a return. Taking the key from the machine directly is what the
/// waiting protocol is for.
pub fn read_key_and_echo_abi(m: &mut dyn Machine) {
    // Waiting must touch nothing: an abandoned attempt is re-entered whole, so
    // anything done before the key -- even a harmless-looking read through the
    // driver -- runs again, and the driver dispatch is not free of effects.
    // The original reads the pen before it blocks; nothing moves the pen while
    // it does, so reading after the key is the same pen.
    let Some(raw) = m.take_key() else {
        return;
    };
    let x = call_bgi(m, PEN_LEFT, &[]);
    let y = call_bgi(m, PEN_TOP, &[]);
    // As the game's own await folds a BIOS pair: the character when there is
    // one, the scan code moved up past the characters when there is not.
    let ascii = raw & 0xFF;
    let key = if ascii == 0 {
        (raw >> 8) + 0x100
    } else {
        ascii
    };
    if key == NOT_ECHOED {
        return m.set_reg(Reg::Ax, key);
    }

    let slot = m.image(ECHOED_BLOCK) + u32::from(ECHOED_OFFSET);
    m.write8(slot, key as u8);
    let text = m.ref_within(ECHOED_BLOCK, ECHOED_OFFSET).raw();
    let colour = m.read16(m.image(TEXT_COLOUR));
    call_bgi(
        m,
        DRAW_AT,
        &[colour, x, y, text as u16, (text >> 16) as u16],
    );
    m.set_reg(Reg::Ax, key);
}

/// The graphics driver's own segment, as a load-image block, and the internals
/// this file reaches. They are entered by near call, so they are addressed as
/// offsets within that block rather than as load-image offsets.
const DRIVER_CODE: u32 = 0x2450;
const OFFSET_BY_VIEWPORT: u16 = 0x15C;
const POINT_IS_VISIBLE: u16 = 0x135D;
/// The line clipper at MAJIK+0x035AC, and the cutting loop at MAJIK+0x03603
/// it hands a line that straddles the clip rectangle.
const CLIP_LINE: u16 = 0x115C;
const CLIP_LOOP: u16 = 0x11B3;
/// The text machinery: the text vector's body, the mover that justifies the
/// start, the sender, the two per-axis justification helpers, and the stroked
/// renderer's drawing and measuring entries.
const DRAW_TEXT_BODY: u16 = 0x138D;
const MOVE_TO_TEXT_ORIGIN: u16 = 0x14A8;
const SEND_TEXT: u16 = 0x14DA;
const JUSTIFY_TEXT_X: u16 = 0x150B;
const JUSTIFY_TEXT_Y: u16 = 0x1532;
const STROKED_TEXT: u16 = 0x1849;
const MEASURE_STROKED_TEXT: u16 = 0x1693;

/// The far pointer to the device driver the dispatcher chains to, written at
/// install (0A55:01EE), kept in the driver's own data. The text internals
/// call it directly with `lcall [0x70]`, and the operations they send.
const CHAINED_DRIVER: u32 = 0x70;
const MOVE_TO_OPERATION: u16 = 8;
const DRAW_TEXT_OPERATION: u16 = 0x26;

/// Non-zero when a stroked font is loaded (set at 0A55:141A, cleared at
/// 0A55:13F4), which routes text through the software renderer.
const STROKED_FONT: u32 = 0x99;
/// The display kind the driver was installed for: nought for graphics. The
/// text path sends strings to the device driver whenever it is non-zero.
const DISPLAY_KIND: u32 = 0x7C;
/// Written from AL at install (0A55:01F6). Its wider meaning is not
/// established, but every recorded session installs it non-zero, and the
/// measuring vector answers by itself only when it is set.
const INSTALL_MODE: u32 = 0x6F;

/// Send one operation to the device driver the dispatcher chains to, exactly
/// as the driver's own internals do with `lcall [0x70]`: the operation in SI,
/// DS already the driver's own segment, and every register left however the
/// device driver leaves it.
fn dispatch_chained(m: &mut dyn Machine, operation: u16) {
    let target = m.read_ref(m.data() + CHAINED_DRIVER);
    let own_data = m.ref_within(DRIVER_CODE, 0);
    m.set_reg(Reg::Si, operation);
    m.call_through(target, own_data);
}

/// Original: MAJIK+0x025A3 (0A55:0153), the point vector, entered by near
/// call from the dispatcher, 7,369 times.
///
/// Move a point into the viewport, and let the device driver see it only if
/// it is still visible. The visibility test answers carry *set* for visible.
/// A visible point is answered by returning, which the dispatcher follows by
/// chaining the operation to the device driver -- the plot itself happens
/// there. A clipped point leaves through the dispatcher's frame instead, so
/// the driver is never shown it.
///
/// This port's first shape near-called the shared exit (0A55:00A3) as if it
/// were a plotting step. No recorded session takes the clipped branch, so
/// every gate stayed green -- but taken, that call would have unwound the
/// dispatcher's frame from the middle of a port and run garbage. Naming the
/// exit for what it is came with the text vectors, and this now leaves the
/// way the original does.
pub fn plot_point_clipped_abi(m: &mut dyn Machine) {
    /// Entry to the visible return, and to the clipped exit's `retf`.
    const VISIBLE: u64 = 4;
    const CLIPPED: u64 = 8;

    let step = |m: &mut dyn Machine, offset: u16| {
        let target = m.ref_within(DRIVER_CODE, offset);
        m.call_near_with(target, &[]);
    };
    step(m, OFFSET_BY_VIEWPORT);
    step(m, POINT_IS_VISIBLE);
    if m.flag(Flag::Carry) {
        m.set_cost(VISIBLE);
    } else {
        m.set_cost(CLIPPED);
        m.exit_driver_frame();
    }
}

/// Original: MAJIK+0x025FB (0A55:01AB), the text vector, entered by near call
/// from the dispatcher, 6 instructions.
///
/// Draw the string, then leave through the dispatcher's frame: the body has
/// already sent the device driver everything it should see, and returning
/// would hand the whole operation to it a second time.
pub fn draw_text_vector_abi(m: &mut dyn Machine) {
    /// The call, the jump to the shared exit, and the exit's own four.
    const COST: u64 = 6;
    let body = m.ref_within(DRIVER_CODE, DRAW_TEXT_BODY);
    m.call_near_with(body, &[]);
    m.set_cost(COST);
    m.exit_driver_frame();
}

/// Original: MAJIK+0x02601 (0A55:01B1), the text-measuring vector, entered by
/// near call from the dispatcher, 5 to 13 instructions by path.
///
/// Answer how big a string of CX characters would draw. With a stroked font
/// loaded the software renderer is asked. Otherwise, when the install flag is
/// set, the answer is the default font's arithmetic: the width -- length times
/// character cell -- in BX and AX, with the `mul`'s high word left in DX as
/// the original leaves it, and the font height in CX. Either answer leaves
/// through the dispatcher's frame. With neither flag set the vector returns
/// instead, which hands the operation to the device driver.
pub fn measure_text_vector_abi(m: &mut dyn Machine) {
    /// Entry to each path's last instruction.
    const ASK_RENDERER: u64 = 8;
    const ANSWER_LOCALLY: u64 = 13;
    const HAND_ON: u64 = 5;

    let base = m.data();
    if m.read8(base + STROKED_FONT) != 0 {
        let measure = m.ref_within(DRIVER_CODE, MEASURE_STROKED_TEXT);
        m.call_near_with(measure, &[]);
        m.set_cost(ASK_RENDERER);
        return m.exit_driver_frame();
    }
    if m.read8(base + INSTALL_MODE) != 0 {
        let width = u32::from(m.reg(Reg::Cx)) * u32::from(m.read16(base + CHARACTER_SIZE));
        m.set_reg(Reg::Ax, width as u16);
        // The original's `mul` leaves the product's high word here.
        m.set_reg(Reg::Dx, (width >> 16) as u16);
        m.set_reg(Reg::Bx, width as u16);
        let height = m.read16(base + LINE_HEIGHT);
        m.set_reg(Reg::Cx, height);
        m.set_cost(ANSWER_LOCALLY);
        return m.exit_driver_frame();
    }
    m.set_cost(HAND_ON);
}

/// Original: MAJIK+0x037DD (0A55:138D), the text vector's body, entered by
/// near call, 3 or 10 instructions.
///
/// Draw a string at the current position: remember how long it is, move the
/// device driver to where it should start, and send it. The string arrives in
/// the driver's buffer pair with its length in CL, and is put back for the
/// sender after the mover has been over the registers -- the original saves
/// and restores the pair around that call.
///
/// An empty string does nothing at all, not even store its length.
pub fn draw_text_at_position_abi(m: &mut dyn Machine) {
    /// Entry to the empty-string return, and the whole body.
    const EMPTY: u64 = 3;
    const FULL: u64 = 10;

    let length = m.reg(Reg::Cx) & 0x00FF;
    m.set_reg(Reg::Cx, length);
    if length == 0 {
        return m.set_cost(EMPTY);
    }
    let base = m.data();
    m.write8(base + TEXT_LENGTH, length as u8);

    let text = m.buffer();
    let mover = m.ref_within(DRIVER_CODE, MOVE_TO_TEXT_ORIGIN);
    m.call_near_with(mover, &[]);
    m.set_buffer(text);
    let sender = m.ref_within(DRIVER_CODE, SEND_TEXT);
    m.call_near_with(sender, &[]);
    m.set_cost(FULL);
}

/// Original: MAJIK+0x038F8 (0A55:14A8), entered by near call, 17 to 19
/// instructions by path.
///
/// Move the device driver to where the text will start: shift each axis of
/// the current position for the justification in force -- unless the
/// stroked-font renderer has claimed that axis -- store the shifted point
/// back, and send the driver there.
pub fn move_to_text_origin_abi(m: &mut dyn Machine) {
    /// Entry to exit with neither shift taken; each taken shift is one more
    /// `call`.
    const STRAIGHT_THROUGH: u64 = 17;
    let base = m.data();
    let mut cost = STRAIGHT_THROUGH;

    // The helpers take their coordinate in BX and shift it in place.
    let x = m.read16(base + CURRENT_POSITION_X);
    let y = m.read16(base + CURRENT_POSITION_Y);
    m.set_reg(Reg::Bx, x);
    if m.read8(base + JUSTIFY_X_HANDLED) == 0 {
        let shift = m.ref_within(DRIVER_CODE, JUSTIFY_TEXT_X);
        m.call_near_with(shift, &[]);
        cost += 1;
    }
    let x = m.reg(Reg::Bx);
    m.set_reg(Reg::Bx, y);
    if m.read8(base + JUSTIFY_Y_HANDLED) == 0 {
        let shift = m.ref_within(DRIVER_CODE, JUSTIFY_TEXT_Y);
        m.call_near_with(shift, &[]);
        cost += 1;
    }
    let y = m.reg(Reg::Bx);

    m.write16(base + CURRENT_POSITION_X, x);
    m.write16(base + CURRENT_POSITION_Y, y);
    m.set_reg(Reg::Ax, x);
    m.set_reg(Reg::Bx, y);
    dispatch_chained(m, MOVE_TO_OPERATION);
    m.set_cost(cost);
}

/// Original: MAJIK+0x0392A (0A55:14DA), entered by near call, 6 to 15
/// instructions by path.
///
/// Send the string to whatever draws text. For the default font it goes to
/// the device driver, its length in CX and both justifications in one word in
/// AX -- unless justification moved the start off the left edge, in which
/// case it goes nowhere: the driver is not shown a negative start. A stroked
/// font goes to the software renderer instead, except when the display kind
/// says the driver draws all text. The original *jumps* into that renderer,
/// whose own return ends the call; calling it reaches the same registers and
/// memory.
pub fn send_text_to_driver_abi(m: &mut dyn Machine) {
    let base = m.data();
    let mut cost = 2; // the handled test and its branch
    if m.read8(base + JUSTIFY_X_HANDLED) == 0 {
        let x = m.read16(base + CURRENT_POSITION_X);
        m.set_reg(Reg::Ax, x);
        cost += 3; // the load, the sign test and its branch
        if signed(x) < 0 {
            return m.set_cost(cost + 1); // the return
        }
    }
    let length = u16::from(m.read8(base + TEXT_LENGTH));
    m.set_reg(Reg::Cx, length);
    // The Y justification rides in the high byte of the same word.
    let justification = m.read16(base + TEXT_JUSTIFY_X);
    m.set_reg(Reg::Ax, justification);
    cost += 5; // two loads, the widening, the display test and its branch
    if m.read8(base + DISPLAY_KIND) == 0 {
        cost += 2; // the stroked test and its branch
        if m.read8(base + STROKED_FONT) != 0 {
            let renderer = m.ref_within(DRIVER_CODE, STROKED_TEXT);
            m.call_near_with(renderer, &[]);
            return m.set_cost(cost + 1); // the jump
        }
    }
    dispatch_chained(m, DRAW_TEXT_OPERATION);
    m.set_cost(cost + 3); // the operation load, the dispatch and the return
}

/// What the line clipper left behind, at driver data 0x83: set going in,
/// cleared when nothing of the line survived. (The cutting loop writes a 2 of
/// its own once it has moved an endpoint; this code only ever tests for
/// nothing.)
const CLIP_STATE: u32 = 0x83;
const LINE_INTACT: u8 = 1;
const NOTHING_LEFT: u8 = 0;
/// What a rejected line's endpoints are replaced with, all four registers.
const REJECTED: u16 = 0xFFFF;

/// Original: MAJIK+0x035AC (0A55:115C), entered by near call, from 4 sites
/// (the line body at MAJIK+0x028A5 and three siblings at MAJIK+0x03760 and
/// MAJIK+0x03D87).
///
/// Clip the line from AX,BX to CX,DX against the clipping rectangle.
///
/// Answers in the carry flag -- set when something is left to draw -- with the
/// surviving endpoints back in the same registers. A line whose endpoints both
/// lie inside already comes back untouched, and turning clipping off accepts
/// everything without looking. Anything else goes through the driver's own
/// state words and its cutting loop, and comes back either moved onto the
/// rectangle's edge or rejected -- rejection answering all-ones in all four
/// registers, which is what the callers see, so it is part of the interface.
///
/// The cutting loop stays emulated and is reached by call. It is not a port
/// candidate by itself: its overflow exit *jumps into the middle of this
/// function's rejection tail* and borrows this function's `ret`, a shape a
/// hook at an entry point cannot express. Called from here, that borrowed
/// tail still runs as original code and returns to this port cleanly.
pub fn clip_line_abi(m: &mut dyn Machine) {
    let base = m.data();
    m.write8(base + CLIP_STATE, LINE_INTACT);
    // The costs are the exact instruction prices of the original's paths,
    // counted from the listing fragment by fragment; every call this port
    // replaces is one instruction, and what the call reaches charges itself.
    // Setting the state, testing the clipping switch, and the branch: 3.
    let mut cost: u64 = 3;
    if m.read8(base + CLIPPING_OFF) != 0 {
        // Clipping is off: the branch lands on the shared `stc; ret`.
        m.set_flag(Flag::Carry, true);
        m.set_cost(cost + 2);
        return;
    }

    let ends = (m.reg(Reg::Ax), m.reg(Reg::Bx), m.reg(Reg::Cx), m.reg(Reg::Dx));
    let (x1, y1, x2, y2) = ends;
    let inside = |m: &mut dyn Machine| {
        let target = m.ref_within(DRIVER_CODE, POINT_IS_VISIBLE);
        m.call_near_with(target, &[]);
        m.flag(Flag::Carry)
    };
    // The first endpoint's test: the call and the branch on its answer.
    cost += 2;
    if inside(m) {
        // The original exchanges the pairs so the second endpoint sits where
        // the test looks, and exchanges them back afterwards: four exchanges
        // around a call, then the branch.
        m.set_reg(Reg::Ax, x2);
        m.set_reg(Reg::Bx, y2);
        m.set_reg(Reg::Cx, x1);
        m.set_reg(Reg::Dx, y1);
        let second = inside(m);
        m.set_reg(Reg::Ax, x1);
        m.set_reg(Reg::Bx, y1);
        m.set_reg(Reg::Cx, x2);
        m.set_reg(Reg::Dx, y2);
        cost += 6;
        if second {
            // Both endpoints inside: nothing to cut. The carry the second
            // test set is the answer.
            m.set_flag(Flag::Carry, true);
            m.set_cost(cost + 1);
            return;
        }
    }

    // The endpoints go to the cutting loop through the driver's state words.
    m.write16(base + CURRENT_X, x1);
    m.write16(base + CURRENT_Y, y1);
    m.write16(base + OTHER_X, x2);
    m.write16(base + OTHER_Y, y2);
    let target = m.ref_within(DRIVER_CODE, CLIP_LOOP);
    m.call_near_with(target, &[]);
    // The four stores, the call, and testing what the loop left: 7.
    cost += 7;
    if m.read8(base + CLIP_STATE) == NOTHING_LEFT {
        // Nothing survived: all four registers answer all-ones, and the state
        // byte is written clear again on the way out, as the original does.
        for r in [Reg::Ax, Reg::Bx, Reg::Cx, Reg::Dx] {
            m.set_reg(r, REJECTED);
        }
        m.write8(base + CLIP_STATE, NOTHING_LEFT);
        m.set_flag(Flag::Carry, false);
        m.set_cost(cost + 7);
        return;
    }
    // Reload wherever the loop moved the endpoints to.
    m.set_reg(Reg::Ax, m.read16(base + CURRENT_X));
    m.set_reg(Reg::Bx, m.read16(base + CURRENT_Y));
    m.set_reg(Reg::Cx, m.read16(base + OTHER_X));
    m.set_reg(Reg::Dx, m.read16(base + OTHER_Y));
    m.set_flag(Flag::Carry, true);
    m.set_cost(cost + 6);
}

/// Where the driver keeps the far pointer to the loaded device driver. Every
/// vector chains its drawing through this slot with an operation number in SI,
/// entered with the driver's own data still addressable -- no segment switch,
/// unlike the program's wrappers, which have to load it first.
const DEVICE_ENTRY: u32 = 0x70;
/// The device operation that draws a line from AX,BX to CX,DX.
const DEVICE_LINE: u16 = 0x0C;
/// The thickness at which a line becomes three parallel lines.
const THICK_LINE: u8 = 3;
/// How far each flanking line of a thick one sits from the centre one.
const THICK_SPREAD: u32 = 0xB00;

/// Original: MAJIK+0x028A5 (0A55:0455), entered by near call, from 3 sites
/// (the line and line-to vectors, and the fill body at MAJIK+0x02804).
///
/// Clip a line and hand what survives to the device, honouring the thickness.
///
/// A thin line -- thickness below three -- is one clip and one device
/// operation, or nothing at all when the clip rejects it. A thick one is the
/// same line three times: once through the middle, then once either side,
/// the pair offset across whichever axis the line runs shallow on, by the
/// spread the style installed. Each of the three is clipped separately, so a
/// thick line leaving the window loses its flanks one at a time.
///
/// The original keeps the caller's registers by pushing them around each
/// flanking draw, so the registers this returns are the *offset* coordinates
/// of the last flank, not the caller's own -- and SI is the device operation
/// number when the last line was drawn, or the line's vertical span when it
/// was clipped away, because nothing restores it. Both are visible to the
/// assembly callers and reproduced deliberately.
pub fn draw_clipped_line_abi(m: &mut dyn Machine) {
    let base = m.data();
    // Testing the thickness and the branch: what every path pays first.
    let mut cost: u64 = 2;
    if m.read8(base + LINE_THICKNESS) < THICK_LINE {
        thin_line(m, &mut cost);
        m.set_cost(cost);
        return;
    }

    // The centre line, the caller's registers kept around it; reached by call.
    cost += 1;
    line_keeping_registers(m, &mut cost);

    // How far the line runs on each axis, as the original computes it: a
    // sixteen-bit subtraction negated when it came out negative. The vertical
    // span lands in SI and nothing below restores it, so it is put there.
    let spans = |m: &mut dyn Machine, from: Reg, to: Reg, cost: &mut u64| {
        let difference = m.reg(from).wrapping_sub(m.reg(to));
        // The move, the subtraction, the sign test, and the negation if taken.
        *cost += if signed(difference) < 0 { 4 } else { 3 };
        if signed(difference) < 0 {
            difference.wrapping_neg()
        } else {
            difference
        }
    };
    let across = spans(m, Reg::Ax, Reg::Cx, &mut cost);
    let down = spans(m, Reg::Bx, Reg::Dx, &mut cost);
    m.set_reg(Reg::Si, down);

    let spread = m.read16(base + THICK_SPREAD);
    m.set_reg(Reg::Di, spread);
    // Comparing the spans, fetching the spread, and the branch: 3.
    cost += 3;

    // The flanking pair sits across whichever axis the line is shallow on: a
    // mostly-horizontal line thickens vertically, and vice versa.
    let shallow = across >= down;
    let flanked = if shallow {
        [Reg::Bx, Reg::Dx]
    } else {
        [Reg::Ax, Reg::Cx]
    };
    for r in flanked {
        let moved = m.reg(r).wrapping_sub(spread);
        m.set_reg(r, moved);
    }
    // The two subtractions and the call to the register-keeping draw.
    cost += 3;
    line_keeping_registers(m, &mut cost);

    let doubled = spread.wrapping_mul(2);
    m.set_reg(Reg::Di, doubled);
    for r in flanked {
        let moved = m.reg(r).wrapping_add(doubled);
        m.set_reg(r, moved);
    }
    // Doubling the spread and the two additions; the steep path then jumps to
    // the shared tail where the shallow one falls into it.
    cost += if shallow { 3 } else { 4 };
    line_keeping_registers_tail(m, &mut cost);
    m.set_cost(cost);
}

/// The block at 0A55:045C, inside the original: clip, and hand whatever
/// survives to the device as one line.
fn thin_line(m: &mut dyn Machine, cost: &mut u64) {
    // The call to the clipper and the branch on its carry.
    *cost += 2;
    let target = m.ref_within(DRIVER_CODE, CLIP_LINE);
    m.call_near_with(target, &[]);
    if !m.flag(Flag::Carry) {
        // Nothing left to draw: straight to the return.
        *cost += 1;
        return;
    }
    // Loading the operation, the far call through the slot, and the return.
    *cost += 3;
    m.set_reg(Reg::Si, DEVICE_LINE);
    let device = m.read_ref(m.data() + DEVICE_ENTRY);
    m.call_with(device, &[]);
}

/// The block at 0A55:04A0, inside the original: one clipped line with AX, BX,
/// CX, DX and DI pushed around it -- SI deliberately not among them.
fn line_keeping_registers_tail(m: &mut dyn Machine, cost: &mut u64) {
    let kept = [Reg::Ax, Reg::Bx, Reg::Cx, Reg::Dx, Reg::Di].map(|r| (r, m.reg(r)));
    // The five pushes and the call to the thin-line block.
    *cost += 6;
    thin_line(m, cost);
    // The five pops and the return.
    *cost += 6;
    for (r, value) in kept {
        m.set_reg(r, value);
    }
}

/// The same block reached by a call rather than fallen into.
fn line_keeping_registers(m: &mut dyn Machine, cost: &mut u64) {
    line_keeping_registers_tail(m, cost);
}

// WITHDRAWN before writing -- MAJIK+0x025B5 (0A55:0165), the driver's line
// vector (operation 0x0C in its table at 0A55:0013), is not hookable. Its body
// is three instructions -- transform both endpoints, call the line body above,
// jump to the shared epilogue at 0A55:00A3 -- and that epilogue is the
// problem: `pop si; pop si; pop ds; retf` discards the dispatcher's near
// return address and returns FAR to the program, deliberately skipping the
// dispatcher's chain into the device (the line body has already driven the
// device itself). A hook always simulates a near return to the dispatcher,
// which would run that chain and draw a second, garbage line; expressing the
// real exit needs the hook to pop the dispatcher's frame and restore DS, which
// the port machine cannot say. Same category as the register-driver at
// MAJIK+0x005AB: reachable only when a hook can express an exit that is not a
// return to its own caller. Everything the vector does apart from those three
// instructions is ported: the transform at MAJIK+0x025BE and the line body at
// MAJIK+0x028A5 both carry hooks of their own.
