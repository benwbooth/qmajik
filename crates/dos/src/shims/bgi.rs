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
const TEXT_STYLE: u32 = 0x1380;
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
const MEASURED_TEXT_WIDTH: u32 = 0x158E;
const FONT_CHARACTER_COUNT: u32 = 0x1573;
const FONT_FIRST_CHARACTER: u32 = 0x1576;
const FONT_GLYPH_DATA_OFFSET: u32 = 0x1577;
const FILLED_STROKED_GLYPHS: u32 = 0x1579;
const FONT_DATA: u32 = 0x1586;
const STROKE_PEN_X: u32 = 0x1582;
const STROKE_PEN_Y: u32 = 0x1584;
const LOADED_STROKED_FONT_ID: u32 = 0x1560;
const FONT_HEADER: u32 = 0x1572;
const SAVED_SCALE_X_NUMERATOR: u32 = 0x156A;
const SAVED_SCALE_X_DENOMINATOR: u32 = 0x156C;
const SAVED_SCALE_Y_NUMERATOR: u32 = 0x156E;
const SAVED_SCALE_Y_DENOMINATOR: u32 = 0x1570;
const POLYGON_MODE: u32 = 0x04AE;
const POLYGON_CAPACITY: u32 = 0x04AF;
const POLYGON_COUNT: u32 = 0x04B1;
const POLYGON_BUFFER: u32 = 0x04B3;
const POLYGON_CONTOUR_COUNT: u32 = 0x04B7;
const POLYGON_LAST_X: u32 = 0x04B9;
const POLYGON_LAST_Y: u32 = 0x04BB;
const POLYGON_VERTICAL_SCALE: u32 = 0x0097;
const POLYGON_OUTLINE_FILL: u32 = 0x0B02;
const MODE_DESCRIPTOR: u32 = 0x0074;
const HORIZONTAL_SCALE: u32 = 0x0095;
const DEVICE_HORIZONTAL_SCALE: u32 = 0x0081;
/// Direction and saved justification used by the stroked-font renderer. These
/// are distinct from the public text settings above: the style setup copies
/// direction here, and the renderer saves AX over the two justification bytes.
const STROKED_DIRECTION: u32 = 0x1561;
const STROKED_JUSTIFY_X: u32 = 0x1590;
const STROKED_JUSTIFY_Y: u32 = 0x1591;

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
fn point_visibility(
    x: u16,
    y: u16,
    clip: port::display::ClipRectangle,
    clipping_off: bool,
) -> (bool, u64) {
    let visible = port::display::clip_point_visible(x, y, clip, clipping_off);
    let cost = if clipping_off {
        4
    } else if x > clip.right {
        6
    } else if y > clip.bottom {
        8
    } else if signed(x) < signed(clip.left) {
        10
    } else {
        12
    };
    (visible, cost)
}

pub fn clip_point_visible_abi(m: &mut dyn Machine) {
    let base = m.data();
    let clip = port::display::ClipRectangle {
        left: m.read16(base + CLIP_LEFT),
        top: m.read16(base + CLIP_TOP),
        right: m.read16(base + CLIP_RIGHT),
        bottom: m.read16(base + CLIP_BOTTOM),
    };
    let x = m.reg(Reg::Ax);
    let y = m.reg(Reg::Bx);
    let clipping_off = m.read8(base + CLIPPING_OFF) != 0;
    let (visible, cost) = point_visibility(x, y, clip, clipping_off);
    m.set_flag(Flag::Carry, visible);
    m.set_cost(cost);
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
    let vertical = m.read8(base + TEXT_DIRECTION) == 1;

    if !vertical {
        // Left-justified horizontal text starts where it was asked to.
        if justify == 0 {
            m.set_reg(Reg::Ax, width);
            m.set_cost(6);
            return;
        }
        width =
            u16::from(m.read8(base + TEXT_LENGTH)).wrapping_mul(m.read16(base + CHARACTER_SIZE));
    }
    let shift = if justify == CENTRED {
        (width >> 1).wrapping_sub(1)
    } else {
        width
    };
    m.set_reg(Reg::Ax, shift);
    m.set_reg(Reg::Bx, m.reg(Reg::Bx).wrapping_sub(shift));
    m.set_cost(match (vertical, justify == CENTRED) {
        (false, true) => 14,
        (false, false) => 12,
        (true, true) => 9,
        (true, false) => 7,
    });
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
    let vertical = m.read8(base + TEXT_DIRECTION) == 1;
    if vertical {
        height =
            u16::from(m.read8(base + TEXT_LENGTH)).wrapping_mul(m.read16(base + CHARACTER_SIZE));
    }

    if m.read8(base + TEXT_JUSTIFY_Y) == TOP_JUSTIFIED {
        m.set_reg(Reg::Ax, height);
        m.set_cost(if vertical { 9 } else { 6 });
        return;
    }
    let centred = m.read8(base + TEXT_JUSTIFY_Y) == CENTRED;
    let shift = if centred { height >> 1 } else { height };
    m.set_reg(Reg::Ax, shift);
    m.set_reg(Reg::Bx, m.reg(Reg::Bx).wrapping_sub(shift));
    m.set_cost(match (vertical, centred) {
        (false, true) => 10,
        (false, false) => 9,
        (true, true) => 13,
        (true, false) => 12,
    });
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

/// Original: MAJIK+0x024FE (0A55:00AE), command 62's driver vector.
///
/// This vector has no local work, but unlike the bare-return vectors it
/// consumes the command. The original is a short jump to the dispatcher's
/// four-instruction shared far-frame exit.
pub fn driver_vector_complete_abi(m: &mut dyn Machine) {
    m.set_cost(5);
    m.exit_driver_frame();
}

/// Original: MAJIK+0x02704 (0A55:02B4), entered by near call, 2 instructions,
/// 64 times.
///
/// The driver's colour vector: set the colour subsequent drawing uses.
pub fn set_draw_colour_abi(m: &mut dyn Machine) {
    let base = m.data();
    let colour = m.reg(Reg::Ax);
    m.write16(base + DRAW_COLOUR, colour);
}

/// Original: MAJIK+0x02713 (0A55:02C3), entered by near call, 4 instructions,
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

/// Original: MAJIK+0x02625 (0A55:01D5), a driver vector entered by near call.
///
/// Store horizontal justification from AH and vertical justification from AL,
/// then leave through the dispatcher's far frame because the operation has
/// been fully handled.
pub fn set_text_justification_abi(m: &mut dyn Machine) {
    let base = m.data();
    let packed = m.reg(Reg::Ax);
    m.write8(base + TEXT_JUSTIFY_X, (packed >> 8) as u8);
    m.write8(base + TEXT_JUSTIFY_Y, packed as u8);
    // Two stores, the jump to the shared exit, and its four instructions.
    m.set_cost(7);
    m.exit_driver_frame();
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
    let last = m.read16(base + CURRENT_Y);
    m.set_reg(Reg::Ax, last);
}

/// Original: MAJIK+0x038DF (0A55:148F), entered by near call, 9 or 10
/// instructions.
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
    let requested = m.read16(base + TEXT_SIZE);
    let size = requested.min(LARGEST_TEXT_SIZE);
    let entry = m.read16(base + TEXT_SIZE_TABLE + u32::from(size) * 2);
    m.set_reg(Reg::Bx, entry & 0x00FF);
    m.set_reg(Reg::Cx, entry >> 8);
    m.set_cost(if requested < LARGEST_TEXT_SIZE { 9 } else { 10 });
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
    let recognized = m.read8(block) == BLOCK_MARK;
    if recognized {
        let (base, segment) = (m.data(), m.reg(Reg::Dx));
        m.write16(base + RECOGNISED_BLOCK, segment);
    }
    m.set_reg(Reg::Si, 0);
    m.set_cost(if recognized { 6 } else { 5 });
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
    // PUSH AX, two stores, and clearing the flag bit in AH.
    let mut cost = 4;
    m.write16(base + VIEWPORT_LEFT, 0);
    m.write16(base + VIEWPORT_TOP, 0);

    // The flag bit is not part of the coordinate.
    let mut left = requested & !VIEWPORT_UNCLIPPED;
    let mut right = m.reg(Reg::Cx);
    let mut top = m.reg(Reg::Bx);
    let mut bottom = m.reg(Reg::Dx);
    if left >= right {
        std::mem::swap(&mut left, &mut right);
        cost += 3;
    } else {
        cost += 2;
    }
    if top >= bottom {
        std::mem::swap(&mut top, &mut bottom);
        cost += 3;
    } else {
        cost += 2;
    }

    let mut sensible = true;
    for condition in [
        signed(left) >= 0,
        signed(top) >= 0,
        signed(right) >= 1,
        signed(bottom) >= 1,
    ] {
        cost += 2;
        if !condition {
            sensible = false;
            break;
        }
    }
    if !sensible {
        reset_clip_to_screen(m);
        // POP AX, then fall through the nine-instruction reset helper.
        m.set_cost(cost + 10);
        return;
    }

    m.write16(base + VIEWPORT_LEFT, left);
    m.write16(base + VIEWPORT_TOP, top);
    set_clip_rectangle(m, left, top, right, bottom);
    // Two stores, CALL, the five-instruction setter, POP AX, TEST AH, JNS.
    cost += 11;
    // The original saved AX before clearing the flag bit and sorting, then
    // restored that caller value on the ordinary successful path.
    m.set_reg(Reg::Ax, requested);
    m.set_reg(Reg::Bx, top);
    m.set_reg(Reg::Cx, right);
    m.set_reg(Reg::Dx, bottom);

    if requested & VIEWPORT_UNCLIPPED != 0 {
        reset_clip_to_screen(m);
        // CALL plus the reset helper.
        cost += 10;
    }
    m.set_cost(cost + 1); // RET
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
/// The line clipper at MAJIK+0x035AC.
const CLIP_LINE: u16 = 0x115C;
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
const DECODE_STROKE_COORDINATE: u16 = 0x1806;
const SCALE_STROKE_X: u16 = 0x181B;
const SCALE_STROKE_Y: u16 = 0x1832;
const READ_SCALED_STROKE_POINT: u16 = 0x17F1;
const ADVANCE_STROKED_CHARACTER: u16 = 0x1903;
const DRAW_STROKED_SEGMENT: u16 = 0x190E;

/// The far pointer to the device driver the dispatcher chains to, written at
/// install (0A55:01EE), kept in the driver's own data. The text internals
/// call it directly with `lcall [0x70]`, and the operations they send.
const CHAINED_DRIVER: u32 = 0x70;
/// Far output buffer installed with the device, and the driver's internal
/// scratch buffer returned by operation 0x14 when AX is all ones.
const DRIVER_BUFFER: u32 = 0x78;
const SPECIAL_BUFFER: u16 = 0x0304;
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
/// Both private helpers are folded into this native implementation so a direct
/// generated-input oracle can cover the visible return and clipped frame exit
/// without reaching back into the original image.
pub fn plot_point_clipped_abi(m: &mut dyn Machine) {
    let base = m.data();
    let x = m.reg(Reg::Ax).wrapping_add(m.read16(base + VIEWPORT_LEFT));
    let y = m.reg(Reg::Bx).wrapping_add(m.read16(base + VIEWPORT_TOP));
    m.set_reg(Reg::Ax, x);
    m.set_reg(Reg::Bx, y);

    let clip = port::display::ClipRectangle {
        left: m.read16(base + CLIP_LEFT),
        top: m.read16(base + CLIP_TOP),
        right: m.read16(base + CLIP_RIGHT),
        bottom: m.read16(base + CLIP_BOTTOM),
    };
    let (visible, visibility_cost) =
        point_visibility(x, y, clip, m.read8(base + CLIPPING_OFF) != 0);
    m.set_flag(Flag::Carry, visible);
    if visible {
        // Two CALLs, the branch and RET, plus both former helper bodies.
        m.set_cost(7 + visibility_cost);
    } else {
        // The clipped path jumps through the four-instruction shared exit.
        m.set_cost(11 + visibility_cost);
        m.exit_driver_frame();
    }
}

/// Original: MAJIK+0x02584 (0A55:0134), the flood-fill vector, entered by near
/// call from the dispatcher.
///
/// Translate and clip the seed point before handing it to the device. A
/// device result whose low byte is 0xFF becomes the driver's -7 error code in
/// the installed output buffer. Every path consumes the operation.
pub fn flood_fill_vector_abi(m: &mut dyn Machine) {
    let base = m.data();
    let x = m.reg(Reg::Ax).wrapping_add(m.read16(base + VIEWPORT_LEFT));
    let y = m.reg(Reg::Bx).wrapping_add(m.read16(base + VIEWPORT_TOP));
    m.set_reg(Reg::Ax, x);
    m.set_reg(Reg::Bx, y);

    let clip = port::display::ClipRectangle {
        left: m.read16(base + CLIP_LEFT),
        top: m.read16(base + CLIP_TOP),
        right: m.read16(base + CLIP_RIGHT),
        bottom: m.read16(base + CLIP_BOTTOM),
    };
    let (visible, visibility_cost) =
        point_visibility(x, y, clip, m.read8(base + CLIPPING_OFF) != 0);
    m.set_flag(Flag::Carry, visible);
    if visible {
        dispatch_chained(m, 0x2C);
        let failed = m.reg(Reg::Ax) as u8 == 0xFF;
        if failed {
            let output = m.read_ref(base + DRIVER_BUFFER);
            m.write16(m.bytes_of(output), (-7i16) as u16);
        }
        // The callback itself executes separately through the machine.
        m.set_cost(visibility_cost + if failed { 17 } else { 15 });
    } else {
        m.set_cost(visibility_cost + 11);
    }
    m.exit_driver_frame();
}

/// Original: MAJIK+0x025D4 (0A55:0184), device operation 0x14's overlay
/// vector, entered by near call from the dispatcher.
///
/// An ordinary call is forwarded while preserving the overlay's remembered
/// current point. AX=-1 is a private query that returns ES:BX pointing at the
/// overlay's internal scratch buffer instead.
pub fn special_buffer_vector_abi(m: &mut dyn Machine) {
    if m.reg(Reg::Ax) == 0xFFFF {
        m.set_buffer(m.ref_within(DRIVER_CODE, SPECIAL_BUFFER));
        m.set_cost(10);
        return m.exit_driver_frame();
    }

    let base = m.data();
    let current = (
        m.read16(base + CURRENT_POSITION_X),
        m.read16(base + CURRENT_POSITION_Y),
    );
    dispatch_chained(m, 0x14);
    m.write16(base + CURRENT_POSITION_X, current.0);
    m.write16(base + CURRENT_POSITION_Y, current.1);
    m.set_cost(13);
    m.exit_driver_frame();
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

/// Original: MAJIK+0x03AE3 (0A55:1693), entered by near call from the text
/// measuring vector.
///
/// Measure a stroked-font string. The font stores one byte of horizontal
/// advance per supported character after its header and offset table. Unknown
/// characters add no width. The accumulated width and the font's vertical span
/// are then converted through the active X and Y scale ratios.
pub fn measure_stroked_text_abi(m: &mut dyn Machine) {
    let base = m.data();
    let span = u32::from(
        m.read8(base + SPAN_END)
            .wrapping_sub(m.read8(base + SPAN_START)),
    );
    let scaled_width = span * u32::from(m.read16(base + SCALE_X_NUMERATOR))
        / u32::from(m.read16(base + SCALE_X_DENOMINATOR));
    let scaled_height = span * u32::from(m.read16(base + SCALE_Y_NUMERATOR))
        / u32::from(m.read16(base + SCALE_Y_DENOMINATOR));
    m.write16(base + SCALED_WIDTH, scaled_width as u16);
    m.write16(base + SCALED_HEIGHT, scaled_height as u16);

    let character_count = m.read8(base + FONT_CHARACTER_COUNT);
    // The linked routine advances past the offset table with a word load from
    // the header, even though character range checks use only its low byte.
    let offset_table_entries = m.read16(base + FONT_CHARACTER_COUNT);
    let first_character = m.read8(base + FONT_FIRST_CHARACTER);
    let font_offset = m.read16(base + FONT_DATA);
    let font = m.bytes_of(m.read_ref(base + FONT_DATA));
    let widths_offset = font_offset
        .wrapping_add(16)
        .wrapping_add(offset_table_entries.wrapping_mul(2));
    let widths = font + 16 + u32::from(offset_table_entries.wrapping_mul(2));
    m.set_reg(Reg::Di, widths_offset);
    let text = m.bytes_of(m.buffer());
    let mut total = 0u16;
    let mut cost = 35u64;
    for index in 0..u32::from(m.reg(Reg::Cx)) {
        let code = m.read8(text + index).wrapping_sub(first_character);
        if code < character_count {
            m.set_reg(Reg::Si, widths_offset.wrapping_add(u16::from(code)));
            let advance = u16::from(m.read8(widths + u32::from(code)));
            let carried = u16::from(total as u8) + advance > 0xFF;
            total = total.wrapping_add(advance);
            cost += if carried { 12 } else { 11 };
        } else {
            cost += 5;
        }
    }

    let dividend = u32::from(total) * u32::from(m.read16(base + SCALE_X_NUMERATOR));
    let divisor = u32::from(m.read16(base + SCALE_X_DENOMINATOR));
    let width = dividend / divisor;
    let remainder = dividend % divisor;
    m.write16(base + MEASURED_TEXT_WIDTH, width as u16);
    m.set_reg(Reg::Ax, width as u16);
    m.set_reg(Reg::Dx, remainder as u16);
    m.set_reg(Reg::Bx, width as u16);
    m.set_reg(Reg::Cx, scaled_height as u16);
    m.set_cost(cost);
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

/// Original: MAJIK+0x03C56 (0A55:1806), entered by near call from the stroked
/// glyph interpreter.
///
/// Stroke coordinates use a signed seven-bit format. Bit 6 is the sign bit;
/// bit 7 is discarded. The original leaves both AX and DX sign-extended and
/// also leaves the decoded word in BX.
pub fn decode_stroke_coordinate_abi(m: &mut dyn Machine) {
    let encoded = (m.reg(Reg::Ax) as u8) & 0x7F;
    let decoded = if encoded & 0x40 != 0 {
        u16::from(encoded | 0x80) | 0xFF00
    } else {
        u16::from(encoded)
    };
    m.set_reg(Reg::Ax, decoded);
    m.set_reg(Reg::Bx, decoded);
    m.set_reg(Reg::Dx, if encoded & 0x40 != 0 { 0xFFFF } else { 0 });
    m.set_cost(if encoded & 0x40 != 0 { 11 } else { 8 });
}

fn scale_stroke_coordinate_abi(
    m: &mut dyn Machine,
    numerator_offset: u32,
    denominator_offset: u32,
) {
    let base = m.data();
    let numerator = m.read16(base + numerator_offset);
    let mut ax = m.reg(Reg::Ax);
    let mut dx = m.reg(Reg::Dx);
    let mut cost = 7;

    m.set_reg(Reg::Bx, numerator);
    if numerator != 1 {
        let product = i32::from(signed(ax)) * i32::from(signed(numerator));
        ax = product as u16;
        dx = (product >> 16) as u16;
        cost += 1;
    }

    let denominator = m.read16(base + denominator_offset);
    m.set_reg(Reg::Bx, denominator);
    if denominator != 1 {
        let dividend = (((u32::from(dx) << 16) | u32::from(ax)) as i32) as i64;
        let divisor = i64::from(signed(denominator));
        ax = (dividend / divisor) as u16;
        dx = (dividend % divisor) as u16;
        cost += 1;
    }

    m.set_reg(Reg::Ax, ax);
    m.set_reg(Reg::Dx, dx);
    m.set_cost(cost);
}

/// Original: MAJIK+0x03C6B (0A55:181B).
pub fn scale_stroke_x_abi(m: &mut dyn Machine) {
    scale_stroke_coordinate_abi(m, SCALE_X_NUMERATOR, SCALE_X_DENOMINATOR);
}

/// Original: MAJIK+0x03C82 (0A55:1832).
pub fn scale_stroke_y_abi(m: &mut dyn Machine) {
    scale_stroke_coordinate_abi(m, SCALE_Y_NUMERATOR, SCALE_Y_DENOMINATOR);
}

/// Original: MAJIK+0x03C41 (0A55:17F1). Decode and scale the packed X and Y
/// coordinate in CH and CL, returning the point in AX and BX.
pub fn read_scaled_stroke_point_abi(m: &mut dyn Machine) {
    let packed = m.reg(Reg::Cx);
    let mut ax = m.reg(Reg::Ax);
    ax = (ax & 0xFF00) | u16::from((packed >> 8) as u8);
    m.set_reg(Reg::Ax, ax);
    m.call_near_with(m.ref_within(DRIVER_CODE, DECODE_STROKE_COORDINATE), &[]);
    m.call_near_with(m.ref_within(DRIVER_CODE, SCALE_STROKE_X), &[]);
    let x = m.reg(Reg::Ax);

    let mut ax = m.reg(Reg::Ax);
    ax = (ax & 0xFF00) | u16::from(packed as u8);
    m.set_reg(Reg::Ax, ax);
    m.call_near_with(m.ref_within(DRIVER_CODE, DECODE_STROKE_COORDINATE), &[]);
    m.call_near_with(m.ref_within(DRIVER_CODE, SCALE_STROKE_Y), &[]);
    m.set_reg(Reg::Bx, m.reg(Reg::Ax));
    m.set_reg(Reg::Ax, x);
    m.set_cost(10);
}

/// Original: MAJIK+0x03CF2 (0A55:18A2). Place the start along the renderer's
/// first axis after the full string has been measured.
pub fn align_stroked_text_x_abi(m: &mut dyn Machine) {
    let base = m.data();
    let direction = m.read8(base + STROKED_DIRECTION);
    let mut extent = m.read16(base + MEASURED_TEXT_WIDTH);
    let mut cost = 6;
    if direction != 0 {
        extent = m.read16(base + SCALED_HEIGHT);
        let x = m.read16(base + CURRENT_POSITION_X).wrapping_add(extent);
        m.write16(base + CURRENT_POSITION_X, x);
        cost += 2;
    }
    m.set_reg(Reg::Ax, extent);

    let justification = m.read8(base + STROKED_JUSTIFY_X);
    if justification == 0 {
        return m.set_cost(cost);
    }
    cost += 2;
    if justification == CENTRED {
        extent = (extent >> 1).wrapping_sub(1);
        m.set_reg(Reg::Ax, extent);
        cost += 2;
    }
    if m.read8(base + CLIPPING_OFF) != 0 {
        let y = m.read16(base + CURRENT_POSITION_Y).wrapping_add(extent);
        m.write16(base + CURRENT_POSITION_Y, y);
    } else {
        let x = m.read16(base + CURRENT_POSITION_X).wrapping_sub(extent);
        m.write16(base + CURRENT_POSITION_X, x);
    }
    m.set_cost(cost + 3);
}

/// Original: MAJIK+0x03D25 (0A55:18D5). Place the start along the renderer's
/// second axis after the full string has been measured.
pub fn align_stroked_text_y_abi(m: &mut dyn Machine) {
    let base = m.data();
    let mut extent = m.read16(base + MEASURED_TEXT_WIDTH);
    let mut cost = 6;
    if m.read8(base + STROKED_DIRECTION) == 0 {
        extent = m.read16(base + SCALED_HEIGHT);
        cost += 1;
    }
    m.set_reg(Reg::Ax, extent);

    let justification = m.read8(base + STROKED_JUSTIFY_Y);
    if justification == 0 {
        return m.set_cost(cost);
    }
    cost += 2;
    if justification == CENTRED {
        extent >>= 1;
        m.set_reg(Reg::Ax, extent);
        cost += 1;
    }
    if m.read8(base + CLIPPING_OFF) != 0 {
        let x = m.read16(base + CURRENT_POSITION_X).wrapping_add(extent);
        m.write16(base + CURRENT_POSITION_X, x);
    } else {
        let y = m.read16(base + CURRENT_POSITION_Y).wrapping_add(extent);
        m.write16(base + CURRENT_POSITION_Y, y);
    }
    m.set_cost(cost + 3);
}

/// Original: MAJIK+0x03D53 (0A55:1903). Advance the stroked-font pen by the
/// scaled glyph endpoint in AX,BX.
pub fn advance_stroked_character_abi(m: &mut dyn Machine) {
    let base = m.data();
    let x = m.reg(Reg::Ax);
    let y = 0u16.wrapping_sub(m.reg(Reg::Bx));
    m.set_reg(Reg::Bx, y);
    m.write16(
        base + CURRENT_POSITION_Y,
        m.read16(base + CURRENT_POSITION_Y).wrapping_add(y),
    );
    m.write16(
        base + CURRENT_POSITION_X,
        m.read16(base + CURRENT_POSITION_X).wrapping_add(x),
    );
    m.set_cost(4);
}

/// Original: MAJIK+0x03D5E (0A55:190E). Transform a glyph-relative segment
/// for the current text direction, add the pen origin, clip it, and deliver
/// operation 12 when any part survives.
pub fn draw_stroked_segment_abi(m: &mut dyn Machine) {
    let base = m.data();
    let transform = m.read8(base + CLIPPING_OFF) & 1;
    let direction = m.read8(base + STROKED_DIRECTION);
    let mut ax = m.reg(Reg::Ax);
    let mut bx = m.reg(Reg::Bx);
    let mut cx = m.reg(Reg::Cx);
    let mut dx = m.reg(Reg::Dx);
    let mut cost;

    if transform == direction {
        if transform == 0 {
            bx = 0u16.wrapping_sub(bx);
            dx = 0u16.wrapping_sub(dx);
            cost = 18;
        } else {
            ax = 0u16.wrapping_sub(ax);
            cx = 0u16.wrapping_sub(cx);
            cost = 19;
        }
    } else {
        std::mem::swap(&mut ax, &mut bx);
        std::mem::swap(&mut cx, &mut dx);
        ax = 0u16.wrapping_sub(ax);
        bx = 0u16.wrapping_sub(bx);
        cx = 0u16.wrapping_sub(cx);
        dx = 0u16.wrapping_sub(dx);
        cost = 20;
    }

    let origin_x = m.read16(base + CURRENT_POSITION_X);
    let origin_y = m.read16(base + CURRENT_POSITION_Y);
    ax = ax.wrapping_add(origin_x);
    bx = bx.wrapping_add(origin_y);
    cx = cx.wrapping_add(origin_x);
    dx = dx.wrapping_add(origin_y);
    m.set_reg(Reg::Ax, ax);
    m.set_reg(Reg::Bx, bx);
    m.set_reg(Reg::Cx, cx);
    m.set_reg(Reg::Dx, dx);

    m.call_near_with(m.ref_within(DRIVER_CODE, CLIP_LINE), &[]);
    if m.flag(Flag::Carry) {
        dispatch_chained(m, 0x0C);
        cost += 2;
    }
    m.set_cost(cost);
}

fn stroke_command_type(encoded: u16) -> u8 {
    u8::from(encoded & 0x8000 != 0) * 2 + u8::from(encoded & 0x0080 != 0)
}

fn begin_stroked_polygon(m: &mut dyn Machine) {
    let base = m.data();
    m.write8(base + POLYGON_MODE, 1);
    m.write16(base + POLYGON_COUNT, 0);
    m.write16(base + POLYGON_CONTOUR_COUNT, 0);
}

fn store_stroked_polygon_point(m: &mut dyn Machine, x: u16, y: u16) -> bool {
    let base = m.data();
    let contour = m.read16(base + POLYGON_CONTOUR_COUNT).wrapping_add(1);
    m.write16(base + POLYGON_CONTOUR_COUNT, contour);
    let count = m.read16(base + POLYGON_COUNT);
    if count >= m.read16(base + POLYGON_CAPACITY) {
        let output = m.read_ref(base + DRIVER_BUFFER);
        m.write16(m.bytes_of(output), (-6i16) as u16);
        return false;
    }
    let points = m.bytes_of(m.read_ref(base + POLYGON_BUFFER));
    let at = points + u32::from(count) * 4;
    m.write16(at, x);
    m.write16(at + 2, y);
    m.write16(base + POLYGON_COUNT, count.wrapping_add(1));
    true
}

fn add_stroked_polygon_point(m: &mut dyn Machine, x: u16, y: u16) {
    let base = m.data();
    let mode = m.read8(base + POLYGON_MODE);
    if mode == 0 {
        return;
    }
    if mode == 2 {
        let clip = port::display::ClipRectangle {
            left: m.read16(base + CLIP_LEFT),
            top: m.read16(base + CLIP_TOP),
            right: m.read16(base + CLIP_RIGHT),
            bottom: m.read16(base + CLIP_BOTTOM),
        };
        let (visible, _) = point_visibility(x, y, clip, m.read8(base + CLIPPING_OFF) != 0);
        m.set_reg(Reg::Ax, x);
        m.set_reg(Reg::Bx, y);
        m.set_reg(
            Reg::Dx,
            (m.reg(Reg::Dx) & 0xFF00) | u16::from(m.read8(base + DRAW_COLOUR)),
        );
        m.set_flag(Flag::Carry, visible);
        if visible {
            dispatch_chained(m, 0x30);
        }
        return;
    }
    let contour = m.read16(base + POLYGON_CONTOUR_COUNT);
    if contour == 0 {
        m.write16(base + POLYGON_LAST_X, x);
        m.write16(base + POLYGON_LAST_Y, y);
    } else if x == m.read16(base + POLYGON_LAST_X) && y == m.read16(base + POLYGON_LAST_Y) {
        if contour == 1 {
            return;
        }
        if !store_stroked_polygon_point(m, x, y) {
            return;
        }
        store_stroked_polygon_point(m, 0x8001, 0x8001);
        m.write16(base + POLYGON_CONTOUR_COUNT, 0);
        return;
    }
    store_stroked_polygon_point(m, x, y);
}

fn finish_stroked_polygon(m: &mut dyn Machine) {
    let base = m.data();
    add_stroked_polygon_point(m, 0x8000, 0x8000);
    let count = m.read16(base + POLYGON_COUNT);
    let capacity = m.read16(base + POLYGON_CAPACITY);
    if count < capacity && count >= 4 {
        m.set_reg(Reg::Ax, count);
        m.set_reg(Reg::Cx, capacity);
        m.set_buffer(m.read_ref(base + POLYGON_BUFFER));
        m.write8(base + POLYGON_MODE, 0);
        dispatch_chained(m, 0x0E);
    }
    m.write8(base + POLYGON_MODE, 0);
}

fn polygon_error(m: &mut dyn Machine) {
    let output = m.read_ref(m.data() + DRIVER_BUFFER);
    m.write16(m.bytes_of(output), (-6i16) as u16);
}

fn deliver_polygon(m: &mut dyn Machine) {
    let base = m.data();
    let count = m.read16(base + POLYGON_COUNT);
    let capacity = m.read16(base + POLYGON_CAPACITY);
    m.write8(base + POLYGON_MODE, 0);
    if count >= capacity || count < 4 {
        return;
    }
    m.set_reg(Reg::Ax, count);
    m.set_reg(Reg::Cx, capacity);
    m.set_buffer(m.read_ref(base + POLYGON_BUFFER));
    dispatch_chained(m, 0x0E);
}

fn move_polygon_pen(m: &mut dyn Machine, x: u16, y: u16) {
    let base = m.data();
    m.write16(base + CURRENT_POSITION_X, x);
    m.write16(base + CURRENT_POSITION_Y, y);
    m.set_reg(Reg::Ax, x);
    m.set_reg(Reg::Bx, y);
    dispatch_chained(m, MOVE_TO_OPERATION);
}

fn trace_polygon_outline(m: &mut dyn Machine) {
    let base = m.data();
    m.write8(base + POLYGON_MODE, 0);
    let count = m.read16(base + POLYGON_COUNT);
    let capacity = m.read16(base + POLYGON_CAPACITY);
    let points_ref = m.read_ref(base + POLYGON_BUFFER);
    let points = m.bytes_of(points_ref);
    m.set_reg(Reg::Di, points_ref.raw() as u16);
    if count >= capacity {
        polygon_error(m);
        return;
    }
    if count < 2 {
        return;
    }

    let saved_x = m.read16(base + CURRENT_POSITION_X);
    let saved_y = m.read16(base + CURRENT_POSITION_Y);
    let point = |m: &dyn Machine, index: u16| {
        let at = points + u32::from(index) * 4;
        (m.read16(at), m.read16(at + 2))
    };

    let (x, y) = point(m, 0);
    m.set_reg(Reg::Cx, count.wrapping_sub(1));
    move_polygon_pen(m, x, y);
    let mut index = 1u16;
    while index < count {
        let (x, y) = point(m, index);
        index = index.wrapping_add(1);
        m.set_reg(Reg::Ax, x);
        m.set_reg(Reg::Bx, y);
        m.set_reg(Reg::Cx, count.wrapping_sub(index));
        if y >> 8 == 0x80 {
            if y as u8 == 0 {
                break;
            }
            if index < count {
                let (x, y) = point(m, index);
                index = index.wrapping_add(1);
                m.set_reg(Reg::Cx, count.wrapping_sub(index));
                move_polygon_pen(m, x, y);
            }
            continue;
        }

        let old_x = m.read16(base + CURRENT_POSITION_X);
        let old_y = m.read16(base + CURRENT_POSITION_Y);
        let remaining = m.reg(Reg::Cx);
        let saved_dx = m.reg(Reg::Dx);
        m.write16(base + CURRENT_POSITION_X, x);
        m.write16(base + CURRENT_POSITION_Y, y);
        m.set_reg(Reg::Ax, old_x);
        m.set_reg(Reg::Bx, old_y);
        m.set_reg(Reg::Cx, x);
        m.set_reg(Reg::Dx, y);
        m.call_near_with(m.ref_within(DRIVER_CODE, 0x0455), &[]);
        m.set_reg(Reg::Cx, remaining);
        m.set_reg(Reg::Dx, saved_dx);
    }
    m.write16(base + CURRENT_POSITION_X, saved_x);
    m.write16(base + CURRENT_POSITION_Y, saved_y);
    m.set_reg(
        Reg::Di,
        (points_ref.raw() as u16).wrapping_add(index.wrapping_mul(4)),
    );
}

fn set_marker_store_di(m: &mut dyn Machine, mode: u8, count: u16) {
    if mode != 1 {
        return;
    }
    let base = m.data();
    let di = if count >= m.read16(base + POLYGON_CAPACITY) {
        count
    } else {
        (m.read_ref(base + POLYGON_BUFFER).raw() as u16)
            .wrapping_add(count.wrapping_mul(4))
            .wrapping_add(2)
    };
    m.set_reg(Reg::Di, di);
}

fn finish_polygon_outline(m: &mut dyn Machine) {
    let base = m.data();
    let mode = m.read8(base + POLYGON_MODE);
    let count = m.read16(base + POLYGON_COUNT);
    add_stroked_polygon_point(m, 0x8000, 0x8000);
    set_marker_store_di(m, mode, count);
    m.write8(base + POLYGON_MODE, 0);
    trace_polygon_outline(m);
}

fn finish_polygon_fill(m: &mut dyn Machine, with_outline: bool) {
    let base = m.data();
    let mode = m.read8(base + POLYGON_MODE);
    let count = m.read16(base + POLYGON_COUNT);
    add_stroked_polygon_point(m, 0x8000, 0x8000);
    set_marker_store_di(m, mode, count);
    m.write8(base + POLYGON_MODE, 0);
    if with_outline {
        trace_polygon_outline(m);
    }
    deliver_polygon(m);
}

fn ingest_polygon_points(m: &mut dyn Machine, fill: bool) {
    let base = m.data();
    let count = m.reg(Reg::Cx);
    if count == 0 {
        return;
    }

    let input_ref = m.buffer();
    let input = m.bytes_of(input_ref);
    let left = m.read16(base + VIEWPORT_LEFT);
    let top = m.read16(base + VIEWPORT_TOP);
    begin_stroked_polygon(m);
    let first_x = m.read16(input).wrapping_add(left);
    let first_y = m.read16(input + 2).wrapping_add(top);
    for index in 0..count {
        let at = input + u32::from(index) * 4;
        let x = m.read16(at).wrapping_add(left);
        let y = m.read16(at + 2).wrapping_add(top);
        add_stroked_polygon_point(m, x, y);
    }

    if !fill {
        finish_polygon_outline(m);
        return;
    }

    m.write16(base + POLYGON_CONTOUR_COUNT, 0);
    add_stroked_polygon_point(m, first_x, first_y);
    if m.read8(base + DRAW_COLOUR) != 0 {
        if m.read16(base + POLYGON_VERTICAL_SCALE) >= 180 {
            m.write8(base + POLYGON_OUTLINE_FILL, 0xFF);
        }
        let with_outline = m.read8(base + POLYGON_OUTLINE_FILL) != 0;
        finish_polygon_fill(m, with_outline);
    } else {
        finish_polygon_fill(m, false);
    }
}

/// Original: MAJIK+0x0290D (0A55:04BD), the general polygon controller.
///
/// AL selects initialization, outline/fill completion, collection mode, or
/// bulk outline/fill ingestion. Points are accumulated in the bounded far
/// buffer installed from the mode descriptor. Contour markers and overflow
/// errors are kept in the original representation because the chained BGI
/// device consumes that buffer directly.
pub fn polygon_controller_abi(m: &mut dyn Machine) {
    let requested = m.reg(Reg::Ax) as u8;
    let command = if requested < 8 { requested } else { 5 };
    m.set_reg(Reg::Ax, u16::from(command));
    m.set_reg(Reg::Di, u16::from(command) * 2);
    let base = m.data();

    match command {
        0 => begin_stroked_polygon(m),
        1 => finish_polygon_outline(m),
        2 => {
            if m.read16(base + POLYGON_VERTICAL_SCALE) >= 180 {
                m.write8(base + POLYGON_OUTLINE_FILL, 0xFF);
            }
            let with_outline = m.read8(base + POLYGON_OUTLINE_FILL) != 0;
            finish_polygon_fill(m, with_outline);
        }
        3 => finish_polygon_fill(m, false),
        4 => m.write8(base + POLYGON_MODE, 2),
        5 => m.write8(base + POLYGON_MODE, 0),
        6 => ingest_polygon_points(m, false),
        7 => ingest_polygon_points(m, true),
        _ => unreachable!(),
    }
    // The composed paths call native helpers and the chained driver, which
    // charge themselves. Exact controller-only prices are added once every
    // branch has a direct instruction-count oracle.
    m.set_cost(0);
}

/// Original: MAJIK+0x024F9 (0A55:00A9), command 14's driver vector.
///
/// The controller consumes every polygon subcommand, so this always leaves
/// through the dispatcher's shared far-frame exit.
pub fn polygon_vector_abi(m: &mut dyn Machine) {
    m.call_near_with(m.ref_within(DRIVER_CODE, 0x04BD), &[]);
    m.set_cost(6);
    m.exit_driver_frame();
}

/// Original: MAJIK+0x0262F (0A55:01DF), command 0's install/query vector.
///
/// A non-zero query is returned to the dispatcher unchanged. Installation
/// records and calls the device, patches its extension slot to the overlay
/// gateway, imports the screen metrics from the returned descriptor, and
/// consumes the request.
pub fn install_or_query_overlay_abi(m: &mut dyn Machine) {
    if m.reg(Reg::Ax) as u8 != 0 {
        return m.set_cost(3);
    }

    let base = m.data();
    let device = m.buffer();
    m.write8(base + CLIPPING_OFF, 0);
    m.write8(base + DISPLAY_KIND, 0);
    m.write8(base + INSTALL_MODE, 0);
    m.write_ref(base + CHAINED_DRIVER, device);
    m.set_reg(Reg::Ax, 0);
    dispatch_chained(m, 0);

    let descriptor_ref = m.buffer();
    m.write_ref(base + MODE_DESCRIPTOR, descriptor_ref);
    let entry = m.bytes_of(device);
    let gateway = m.ref_within(DRIVER_CODE, 0x0348).raw();
    m.write8(entry + 0x10, 0x9A);
    m.write16(entry + 0x11, gateway as u16);
    m.write16(entry + 0x13, (gateway >> 16) as u16);

    let descriptor = m.bytes_of(descriptor_ref);
    let right = m.read16(descriptor + 2);
    let bottom = m.read16(descriptor + 4);
    let horizontal_denominator = m.read16(descriptor + 0x0A);
    let vertical_denominator = m.read16(descriptor + 0x0C);
    m.write16(base + SCREEN_RIGHT, right);
    m.write16(base + SCREEN_BOTTOM, bottom);
    let horizontal = u32::from(right) * 1000;
    m.write16(
        base + HORIZONTAL_SCALE,
        (horizontal / u32::from(horizontal_denominator)) as u16 + 1,
    );
    let vertical = u32::from(bottom) * 1000;
    let vertical_quotient = vertical / u32::from(vertical_denominator);
    m.write16(base + POLYGON_VERTICAL_SCALE, vertical_quotient as u16 + 1);

    m.set_reg(Reg::Ax, vertical_quotient as u16 + 1);
    m.set_reg(Reg::Cx, 1000);
    m.set_reg(Reg::Dx, (vertical % u32::from(vertical_denominator)) as u16);
    m.set_reg(Reg::Di, (device.raw() as u16).wrapping_add(0x15));
    m.set_buffer(descriptor_ref);
    m.set_cost(0);
    m.exit_driver_frame();
}

/// Original: MAJIK+0x026B9 (0A55:0269), command 2's mode-initialization
/// vector.
///
/// Import the polygon and error-buffer pointers from the device's mode
/// descriptor, forward the untouched request, clear the local stroked-font
/// flag, and consume the operation.
pub fn initialize_overlay_mode_abi(m: &mut dyn Machine) {
    let base = m.data();
    let descriptor = m.bytes_of(m.buffer());
    let polygon_storage = m.read_ref(descriptor + 0x0C);
    m.write_ref(base + POLYGON_BUFFER, m.ref_plus(polygon_storage, 2));
    m.write16(base + POLYGON_CAPACITY, m.read16(descriptor + 0x10) / 6);
    m.write_ref(base + DRIVER_BUFFER, m.read_ref(descriptor + 0x1A));
    let operation = m.reg(Reg::Si);
    dispatch_chained(m, operation);
    m.write8(base + STROKED_FONT, 0);
    m.set_cost(25);
    m.exit_driver_frame();
}

fn load_stroked_font_header(m: &mut dyn Machine) -> bool {
    let base = m.data();
    let segment = m.read16(base + RECOGNISED_BLOCK);
    m.set_reg(Reg::Ax, segment);
    if segment == 0 {
        m.write8(base + LOADED_STROKED_FONT_ID, 0xFF);
        return false;
    }

    m.write16(base + FONT_DATA, 0);
    let font = m.bytes_of(m.block_at(base + RECOGNISED_BLOCK));
    for offset in 0..16u32 {
        m.write8(base + FONT_HEADER + offset, m.read8(font + offset));
    }
    m.set_reg(Reg::Si, 16);
    m.set_reg(Reg::Di, FONT_HEADER as u16 + 16);
    m.write8(base + FILLED_STROKED_GLYPHS, 0);
    m.read8(base + FONT_HEADER) == BLOCK_MARK
}

fn scale_font_span(m: &mut dyn Machine) -> (u16, u16) {
    let base = m.data();
    let span = u32::from(
        m.read8(base + SPAN_END)
            .wrapping_sub(m.read8(base + SPAN_START)),
    );
    let scaled_width = span * u32::from(m.read16(base + SCALE_X_NUMERATOR))
        / u32::from(m.read16(base + SCALE_X_DENOMINATOR));
    let scaled_height = span * u32::from(m.read16(base + SCALE_Y_NUMERATOR))
        / u32::from(m.read16(base + SCALE_Y_DENOMINATOR));
    m.write16(base + SCALED_WIDTH, scaled_width as u16);
    m.write16(base + SCALED_HEIGHT, scaled_height as u16);
    m.set_flag(Flag::Carry, true);
    (scaled_width as u16, scaled_height as u16)
}

fn scale_stroked_font(
    m: &mut dyn Machine,
    style: u16,
    mut width: u16,
    height: u16,
) -> Option<(u16, u16)> {
    let base = m.data();
    if m.read8(base + DISPLAY_KIND) == 3 {
        return None;
    }

    m.write8(base + STROKED_DIRECTION, (style >> 8) as u8);
    let font_id = style as u8;
    let mut scale_ax = style;
    if font_id != m.read8(base + LOADED_STROKED_FONT_ID) {
        m.write8(base + LOADED_STROKED_FONT_ID, font_id);
        if !load_stroked_font_header(m) {
            m.write8(base + LOADED_STROKED_FONT_ID, 0xFF);
            return None;
        }
        scale_ax = m.reg(Reg::Ax);
    }

    if width == 0 {
        m.write16(
            base + SCALE_X_NUMERATOR,
            m.read16(base + SAVED_SCALE_X_NUMERATOR),
        );
        m.write16(
            base + SCALE_Y_NUMERATOR,
            m.read16(base + SAVED_SCALE_Y_NUMERATOR),
        );
        let x_denominator = m.read16(base + SAVED_SCALE_X_DENOMINATOR).max(1);
        let y_denominator = m.read16(base + SAVED_SCALE_Y_DENOMINATOR).max(1);
        m.write16(base + SCALE_X_DENOMINATOR, x_denominator);
        m.write16(base + SCALE_Y_DENOMINATOR, y_denominator);
    } else {
        m.write16(base + SCALE_X_NUMERATOR, width);
        m.write16(base + SCALE_Y_NUMERATOR, width);
        m.write16(base + SCALE_X_DENOMINATOR, height);
        m.write16(base + SCALE_Y_DENOMINATOR, height);
        if m.read8(base + STROKED_DIRECTION) == 0 {
            let device_scale = m.read16(base + DEVICE_HORIZONTAL_SCALE);
            if device_scale < 10_000 {
                width = (u32::from(scale_ax) * 10_000 / u32::from(device_scale)) as u16;
                if width == 0 {
                    width = 1;
                }
                m.write16(base + SCALE_X_NUMERATOR, width);
            }
        }
    }

    Some(scale_font_span(m))
}

/// Original: MAJIK+0x03807 (0A55:13B7), the overlay's local text-style
/// implementation and device-extension callback.
pub fn set_local_text_style_abi(m: &mut dyn Machine) {
    let base = m.data();
    let mut style = m.reg(Reg::Ax);
    let requested_width = m.reg(Reg::Bx);
    let requested_height = m.reg(Reg::Cx);
    let requested_block = m.reg(Reg::Dx);

    if style & 0x8000 != 0 {
        if m.read8(base + INSTALL_MODE) != 0 {
            m.write16(base + CHARACTER_SIZE, requested_width);
            m.write16(base + LINE_HEIGHT, requested_height);
            return;
        }

        dispatch_chained(m, 0x24);
        m.write16(base + CHARACTER_SIZE, m.reg(Reg::Bx));
        m.write16(base + LINE_HEIGHT, m.reg(Reg::Cx));
        m.set_reg(Reg::Ax, style);
        m.set_reg(Reg::Bx, requested_width);
        m.set_reg(Reg::Cx, requested_height);
        m.set_reg(Reg::Dx, requested_block);
        style &= 0x7FFF;
        m.set_reg(Reg::Ax, style);
        m.write16(base + SAVED_SCALE_X_NUMERATOR, style);
        m.write16(base + SAVED_SCALE_X_DENOMINATOR, requested_width);
        m.write16(base + SAVED_SCALE_Y_NUMERATOR, requested_height);
        m.write16(base + SAVED_SCALE_Y_DENOMINATOR, requested_block);
        m.write16(base + TEXT_SIZE, 0);
        m.write16(base + SCALE_X_NUMERATOR, style);
        m.write16(base + SCALE_Y_NUMERATOR, requested_height);
        m.write16(base + SCALE_X_DENOMINATOR, requested_width.max(1));
        m.write16(base + SCALE_Y_DENOMINATOR, requested_block.max(1));
        let (width, height) = scale_font_span(m);
        m.set_reg(Reg::Bx, width);
        m.set_reg(Reg::Cx, height);
        return;
    }

    m.write16(base + TEXT_STYLE, style);
    m.write16(base + CHARACTER_SIZE, requested_width);
    m.write16(base + LINE_HEIGHT, requested_height);
    m.write16(base + TEXT_SIZE, 8);
    m.write8(base + STROKED_FONT, 0);
    m.write16(base + JUSTIFY_X_HANDLED, 0);
    m.write16(base + RECOGNISED_BLOCK, 0);

    if m.read8(base + DISPLAY_KIND) == 3 {
        m.write16(base + JUSTIFY_X_HANDLED, 0xFFFF);
    } else if style as u8 != 0 {
        m.set_reg(Reg::Si, 0);
        let block = m.segment_base(Reg::Dx);
        if m.read8(block) == BLOCK_MARK {
            m.write16(base + RECOGNISED_BLOCK, requested_block);
            m.write8(base + STROKED_FONT, 0xFF);
            m.write16(base + TEXT_SIZE, requested_width);
            m.write16(base + JUSTIFY_X_HANDLED, 0xFFFF);
        }
    }

    let mut width = m.read16(base + CHARACTER_SIZE);
    let mut height = m.read16(base + LINE_HEIGHT);
    if m.read8(base + STROKED_FONT) != 0 {
        let size = m.read16(base + TEXT_SIZE).min(LARGEST_TEXT_SIZE);
        let packed = m.read16(base + TEXT_SIZE_TABLE + u32::from(size) * 2);
        width = packed & 0x00FF;
        height = packed >> 8;
    }

    m.set_reg(Reg::Ax, style);
    m.set_reg(Reg::Bx, width);
    m.set_reg(Reg::Cx, height);
    m.set_reg(Reg::Dx, m.read16(base + TEXT_JUSTIFY_X));
    if m.read8(base + STROKED_FONT) != 0 {
        if let Some(scaled) = scale_stroked_font(m, style, width, height) {
            width = scaled.0;
            height = scaled.1;
            m.set_reg(Reg::Bx, width);
            m.set_reg(Reg::Cx, height);
        }
    } else {
        if width == 0 {
            width = 8;
            height = 8;
            m.set_reg(Reg::Bx, width);
            m.set_reg(Reg::Cx, height);
        }
        m.set_reg(Reg::Dx, 0);
        if m.read8(base + INSTALL_MODE) == 0 {
            dispatch_chained(m, 0x24);
            width = m.reg(Reg::Bx);
            height = m.reg(Reg::Cx);
        }
    }
    m.write16(base + CHARACTER_SIZE, width);
    m.write16(base + LINE_HEIGHT, height);
}

/// Original: MAJIK+0x037F0 (0A55:13A0), command 36's text-style vector.
pub fn set_text_style_vector_abi(m: &mut dyn Machine) {
    if m.read8(m.data() + INSTALL_MODE) == 0 {
        m.call_near_with(m.ref_within(DRIVER_CODE, 0x13B7), &[]);
    } else {
        dispatch_chained(m, 0x24);
    }
    m.set_cost(8);
    m.exit_driver_frame();
}

/// Original: MAJIK+0x03B36 (0A55:16E6), the stroked glyph interpreter.
///
/// Each record is two signed seven-bit coordinates. Their high bits select
/// end (00), no-op (01), move (10), or draw (11). The terminator advances the text
/// pen by the last point rather than carrying its own coordinate.
pub fn draw_stroked_glyph_abi(m: &mut dyn Machine) {
    let base = m.data();
    m.write16(base + STROKE_PEN_X, 0);
    m.write16(base + STROKE_PEN_Y, 0);

    let character = m.reg(Reg::Ax) as u8;
    let first = m.read8(base + FONT_FIRST_CHARACTER);
    let index = character.wrapping_sub(first);
    let count = m.read8(base + FONT_CHARACTER_COUNT);
    if index >= count {
        m.set_reg(Reg::Ax, (m.reg(Reg::Ax) & 0xFF00) | u16::from(index));
        return m.set_cost(6);
    }

    let filled = m.read8(base + FILLED_STROKED_GLYPHS) != 0;
    let font_ref = m.read_ref(base + FONT_DATA);
    let font = m.bytes_of(font_ref);
    let glyph_offset = m.read16(font + 16 + u32::from(index) * 2);
    let glyph_data = m.read16(base + FONT_GLYPH_DATA_OFFSET);
    let mut program_offset = (font_ref.raw() as u16)
        .wrapping_add(glyph_data)
        .wrapping_add(glyph_offset);
    let mut program = font + u32::from(glyph_data.wrapping_add(glyph_offset));
    let mut cost = 16u64;
    if filled {
        begin_stroked_polygon(m);
    }

    loop {
        let encoded = (u16::from(m.read8(program)) << 8) | u16::from(m.read8(program + 1));
        program += 2;
        program_offset = program_offset.wrapping_add(2);
        let command = stroke_command_type(encoded);
        cost += 17 + u64::from(encoded & 0x8000 != 0);

        match command {
            0 => {
                if filled {
                    let count = m.read16(base + POLYGON_COUNT).wrapping_sub(1);
                    m.write16(base + POLYGON_COUNT, count);
                    finish_stroked_polygon(m);
                }
                let transform = m.read8(base + CLIPPING_OFF) & 1;
                let direction = m.read8(base + STROKED_DIRECTION);
                let mut x = m.read16(base + STROKE_PEN_X);
                let mut y = m.read16(base + STROKE_PEN_Y);
                if transform == direction {
                    if transform != 0 {
                        x = 0u16.wrapping_sub(x);
                        cost += 1;
                    }
                } else {
                    std::mem::swap(&mut x, &mut y);
                    cost += 1;
                }
                m.set_reg(Reg::Ax, x);
                m.set_reg(Reg::Bx, y);
                m.call_near_with(m.ref_within(DRIVER_CODE, ADVANCE_STROKED_CHARACTER), &[]);
                m.set_reg(Reg::Di, program_offset);
                m.set_cost(cost + 11);
                return;
            }
            1 => {
                if filled {
                    finish_stroked_polygon(m);
                    begin_stroked_polygon(m);
                }
                cost += 2;
            }
            2 => {
                m.set_reg(Reg::Cx, encoded);
                m.call_near_with(m.ref_within(DRIVER_CODE, READ_SCALED_STROKE_POINT), &[]);
                let mut x = m.reg(Reg::Ax);
                let mut y = m.reg(Reg::Bx);
                m.write16(base + STROKE_PEN_X, x);
                m.write16(base + STROKE_PEN_Y, y);
                if filled {
                    y = 0u16.wrapping_sub(y);
                    if m.read8(base + CLIPPING_OFF) != 0 {
                        x = 0u16.wrapping_sub(x);
                        std::mem::swap(&mut x, &mut y);
                    }
                    x = x.wrapping_add(m.read16(base + CURRENT_POSITION_X));
                    y = y.wrapping_add(m.read16(base + CURRENT_POSITION_Y));
                    add_stroked_polygon_point(m, x, y);
                }
                cost += 6;
            }
            3 => {
                m.set_reg(Reg::Cx, encoded);
                m.call_near_with(m.ref_within(DRIVER_CODE, READ_SCALED_STROKE_POINT), &[]);
                let next_x = m.reg(Reg::Ax);
                let next_y = m.reg(Reg::Bx);
                if filled {
                    m.write16(base + STROKE_PEN_X, next_x);
                    m.write16(base + STROKE_PEN_Y, next_y);
                    let mut x = next_x;
                    let mut y = 0u16.wrapping_sub(next_y);
                    if m.read8(base + CLIPPING_OFF) != 0 {
                        x = 0u16.wrapping_sub(x);
                        std::mem::swap(&mut x, &mut y);
                    }
                    x = x.wrapping_add(m.read16(base + CURRENT_POSITION_X));
                    y = y.wrapping_add(m.read16(base + CURRENT_POSITION_Y));
                    add_stroked_polygon_point(m, x, y);
                    cost += 9;
                    continue;
                }
                let previous_x = m.read16(base + STROKE_PEN_X);
                let previous_y = m.read16(base + STROKE_PEN_Y);
                m.write16(base + STROKE_PEN_X, next_x);
                m.write16(base + STROKE_PEN_Y, next_y);
                m.set_reg(Reg::Ax, next_x);
                m.set_reg(Reg::Bx, next_y);
                m.set_reg(Reg::Cx, previous_x);
                m.set_reg(Reg::Dx, previous_y);
                m.call_near_with(m.ref_within(DRIVER_CODE, DRAW_STROKED_SEGMENT), &[]);
                cost += 9;
            }
            _ => unreachable!(),
        }
    }
}

fn select_solid_thin_line(m: &mut dyn Machine, ax: u16) {
    let base = m.data();
    m.write8(base + LINE_STYLE, 0);
    m.write8(base + LINE_THICKNESS, 1);
    m.set_reg(Reg::Ax, ax);
    m.set_reg(Reg::Bx, m.read16(base + LINE_PATTERN));
    m.set_reg(Reg::Cx, 1);
    dispatch_chained(m, 0x22);
}

/// Original: MAJIK+0x03C99 (0A55:1849), the stroked text renderer.
pub fn render_stroked_text_abi(m: &mut dyn Machine) {
    let base = m.data();
    if m.read8(base + LOADED_STROKED_FONT_ID) == 0xFF {
        return m.set_cost(3);
    }
    let count = m.reg(Reg::Cx);
    if count == 0 {
        return m.set_cost(4);
    }
    let filled = m.read8(base + FILLED_STROKED_GLYPHS) != 0;
    let saved_line = m.read16(base + LINE_STYLE);
    let justification = m.reg(Reg::Ax);
    m.write16(base + STROKED_JUSTIFY_X, justification);
    let text = m.bytes_of(m.buffer());

    m.call_near_with(m.ref_within(DRIVER_CODE, MEASURE_STROKED_TEXT), &[]);
    m.call_near_with(m.ref_within(DRIVER_CODE, 0x18A2), &[]);
    m.call_near_with(m.ref_within(DRIVER_CODE, 0x18D5), &[]);
    select_solid_thin_line(m, justification & 0xFF00);
    if filled {
        let colour = m.read16(base + DRAW_COLOUR).rotate_left(8);
        m.write16(base + DRAW_COLOUR, colour);
        m.set_reg(Reg::Ax, colour);
        dispatch_chained(m, 0x1E);
    }

    for index in 0..u32::from(count) {
        let character = m.read8(text + index);
        if character == 0 {
            break;
        }
        m.set_reg(Reg::Ax, (m.reg(Reg::Ax) & 0xFF00) | u16::from(character));
        m.call_near_with(m.ref_within(DRIVER_CODE, 0x16E6), &[]);
    }

    select_solid_thin_line(m, saved_line);
    m.write16(base + LINE_STYLE, saved_line);
    // The fixed body price excludes the helpers, glyphs and device callbacks,
    // all of which retire through their own calls.
    m.set_cost(31 + u64::from(count) * 9);
}

/// What the line clipper left behind, at driver data 0x83: set going in,
/// cleared when nothing of the line survived and changed to two after an
/// endpoint was moved.
const CLIP_STATE: u32 = 0x83;

fn write_clip_workspace(m: &mut dyn Machine, base: u32, workspace: port::display::ClipWorkspace) {
    m.write8(base + CLIP_STATE, workspace.state);
    if let Some([current, other]) = workspace.endpoints {
        m.write16(base + CURRENT_X, current.x);
        m.write16(base + CURRENT_Y, current.y);
        m.write16(base + OTHER_X, other.x);
        m.write16(base + OTHER_Y, other.y);
    }
    if let Some(delta_x) = workspace.delta_x {
        m.write16(base + ASPECT_X, delta_x);
    }
    if let Some(delta_y) = workspace.delta_y {
        m.write16(base + ASPECT_Y, delta_y);
    }
}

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
/// The whole cutting loop is native Rust. Its result carries the scratch words
/// and exact instruction count as well as the endpoints, because both are
/// observable: the shadow oracle compares the former and the game clock
/// depends on the latter.
pub fn clip_line_abi(m: &mut dyn Machine) {
    let base = m.data();
    let result = port::display::clip_line(
        port::display::ClipPoint {
            x: m.reg(Reg::Ax),
            y: m.reg(Reg::Bx),
        },
        port::display::ClipPoint {
            x: m.reg(Reg::Cx),
            y: m.reg(Reg::Dx),
        },
        port::display::ClipRectangle {
            left: m.read16(base + CLIP_LEFT),
            top: m.read16(base + CLIP_TOP),
            right: m.read16(base + CLIP_RIGHT),
            bottom: m.read16(base + CLIP_BOTTOM),
        },
        m.read8(base + CLIPPING_OFF) != 0,
    );

    write_clip_workspace(m, base, result.workspace);

    for (reg, value) in [
        (Reg::Ax, result.endpoints[0].x),
        (Reg::Bx, result.endpoints[0].y),
        (Reg::Cx, result.endpoints[1].x),
        (Reg::Dx, result.endpoints[1].y),
    ] {
        m.set_reg(reg, value);
    }
    m.set_flag(Flag::Carry, result.accepted);
    m.set_cost(result.instructions);
}

/// Original: MAJIK+0x03760 (0A55:1310), entered by near call.
///
/// Test whether the rectangle whose corners are in AX,BX and CX,DX reaches
/// the clipping area. A surviving rectangle is clamped to the area's bounds;
/// a rejected one keeps the caller's original registers. The linked code uses
/// the line clipper as its intersection test and leaves that clipper's private
/// scratch words behind, so the native implementation carries those side
/// effects through as well as the carry flag and coordinates.
fn clip_rectangle_result(m: &mut dyn Machine) -> port::display::ClipRectangleResult {
    let base = m.data();
    port::display::clip_rectangle(
        port::display::ClipPoint {
            x: m.reg(Reg::Ax),
            y: m.reg(Reg::Bx),
        },
        port::display::ClipPoint {
            x: m.reg(Reg::Cx),
            y: m.reg(Reg::Dx),
        },
        port::display::ClipRectangle {
            left: m.read16(base + CLIP_LEFT),
            top: m.read16(base + CLIP_TOP),
            right: m.read16(base + CLIP_RIGHT),
            bottom: m.read16(base + CLIP_BOTTOM),
        },
        m.read8(base + CLIPPING_OFF) != 0,
    )
}

fn apply_clip_rectangle_result(m: &mut dyn Machine, result: port::display::ClipRectangleResult) {
    let base = m.data();
    if let Some(workspace) = result.workspace {
        write_clip_workspace(m, base, workspace);
    }
    if result.accepted && result.workspace.is_some() {
        // The four clamp calls leave their final Y bounds in DI and SI.
        m.set_reg(Reg::Di, m.read16(base + CLIP_TOP));
        m.set_reg(Reg::Si, m.read16(base + CLIP_BOTTOM));
    }
    for (reg, value) in [
        (Reg::Ax, result.endpoints[0].x),
        (Reg::Bx, result.endpoints[0].y),
        (Reg::Cx, result.endpoints[1].x),
        (Reg::Dx, result.endpoints[1].y),
    ] {
        m.set_reg(reg, value);
    }
    m.set_flag(Flag::Carry, result.accepted);
}

pub fn clip_rectangle_abi(m: &mut dyn Machine) {
    let result = clip_rectangle_result(m);
    apply_clip_rectangle_result(m, result);
    m.set_cost(result.instructions);
}

/// Original: MAJIK+0x025CB (0A55:017B), the filled-rectangle vector, entered
/// by near call from the dispatcher.
///
/// Move both corners into screen coordinates, clip the rectangle, and let a
/// surviving one return to the dispatcher for delivery to the device. A
/// rejected rectangle has already been consumed, so it leaves through the
/// dispatcher's frame without calling the device.
pub fn clip_rectangle_vector_abi(m: &mut dyn Machine) {
    let base = m.data();
    let left = m.read16(base + VIEWPORT_LEFT);
    let top = m.read16(base + VIEWPORT_TOP);
    m.set_reg(Reg::Ax, m.reg(Reg::Ax).wrapping_add(left));
    m.set_reg(Reg::Bx, m.reg(Reg::Bx).wrapping_add(top));
    m.set_reg(Reg::Cx, m.reg(Reg::Cx).wrapping_add(left));
    m.set_reg(Reg::Dx, m.reg(Reg::Dx).wrapping_add(top));

    let result = clip_rectangle_result(m);
    apply_clip_rectangle_result(m, result);

    // CALL transform-both (including its body), CALL clipper, carry branch,
    // then either RET or the jump and four-instruction shared frame exit.
    m.set_cost(result.instructions + if result.accepted { 17 } else { 21 });
    if !result.accepted {
        m.exit_driver_frame();
    }
}

/// Original: MAJIK+0x025B5 (0A55:0165), the line vector, entered by near call
/// from the dispatcher.
///
/// Transform both endpoints, draw the clipped line through the overlay's
/// native line body, and consume the operation. The line body has already
/// delivered every surviving thin or thick component to the device.
pub fn draw_line_vector_abi(m: &mut dyn Machine) {
    let base = m.data();
    let left = m.read16(base + VIEWPORT_LEFT);
    let top = m.read16(base + VIEWPORT_TOP);
    m.set_reg(Reg::Ax, m.reg(Reg::Ax).wrapping_add(left));
    m.set_reg(Reg::Bx, m.reg(Reg::Bx).wrapping_add(top));
    m.set_reg(Reg::Cx, m.reg(Reg::Cx).wrapping_add(left));
    m.set_reg(Reg::Dx, m.reg(Reg::Dx).wrapping_add(top));

    let line = m.ref_within(DRIVER_CODE, 0x0455);
    m.call_near_with(line, &[]);
    // The vector and shared exit are seven instructions. The transformed
    // helper is folded here, so include its complete thirteen instructions;
    // the line body and device call execute through the machine separately.
    m.set_cost(20);
    m.exit_driver_frame();
}

/// Original: MAJIK+0x02568 (0A55:0118), the line-to vector, entered by near
/// call from the dispatcher.
///
/// Draw from the remembered current position to the requested point, remember
/// that new endpoint, then move the chained device there. AX and BX are saved
/// around the line draw exactly as in the linked routine.
pub fn draw_line_to_vector_abi(m: &mut dyn Machine) {
    let base = m.data();
    let old_x = m.read16(base + CURRENT_POSITION_X);
    let old_y = m.read16(base + CURRENT_POSITION_Y);
    let new_x = m.reg(Reg::Ax).wrapping_add(m.read16(base + VIEWPORT_LEFT));
    let new_y = m.reg(Reg::Bx).wrapping_add(m.read16(base + VIEWPORT_TOP));
    m.write16(base + CURRENT_POSITION_X, new_x);
    m.write16(base + CURRENT_POSITION_Y, new_y);
    m.set_reg(Reg::Ax, new_x);
    m.set_reg(Reg::Bx, new_y);
    m.set_reg(Reg::Cx, old_x);
    m.set_reg(Reg::Dx, old_y);

    let line = m.ref_within(DRIVER_CODE, 0x0455);
    m.call_near_with(line, &[]);
    m.set_reg(Reg::Ax, new_x);
    m.set_reg(Reg::Bx, new_y);
    dispatch_chained(m, MOVE_TO_OPERATION);

    // The vector and shared exit contribute fifteen instructions. The
    // seven-instruction current-position helper is folded into this port;
    // the line body and both device calls execute separately.
    m.set_cost(22);
    m.exit_driver_frame();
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
