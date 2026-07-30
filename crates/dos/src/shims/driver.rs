//! Reaching the graphics driver.
//!
//! The driver is loaded from disk at run time and reached through one slot: a
//! far pointer at a fixed place in its own data block. Every drawing operation
//! goes through that slot with a number in SI saying which one, so the thirty-odd
//! wrappers in this program differ only in the number and in which registers
//! they load first.
//!
//! That is why they are a table here rather than thirty functions.

use crate::shims::machine::{Machine, Ref, Reg};

/// Where the driver's data block number is kept, as a load-image offset, and
/// where the dispatch pointer sits within that block.
const DRIVER_BLOCK: u32 = 0x1C2;
const DISPATCH: u32 = 0x231;

/// How a wrapper gets an argument into a register.
///
/// Not every argument is a whole word: some are bytes, and a byte argument
/// still occupies a whole word on the stack, so the two differ in what reaches
/// the register and not in where they come from.
#[derive(Clone, Copy)]
pub enum Load {
    /// A whole word into a register.
    Word(Reg),
    /// The low byte only, leaving the register's high half as it was.
    LowByte(Reg),
    /// The high byte only.
    HighByte(Reg),
    /// The low byte, zero-extended over the whole register.
    ZeroExtended(Reg),
    /// A pointer into the driver's buffer register pair, advanced by this many
    /// bytes. One wrapper steps past a length byte at the front.
    Buffer(u16),
    /// A pointer written into the driver's own state rather than a register.
    StoredPointer(u32),
}

/// Which registers a wrapper loads from its arguments before dispatching.
#[derive(Clone, Copy)]
pub struct Wrapper {
    /// The driver operation, as it arrives in SI.
    pub operation: u16,
    /// Which argument word becomes what. Given by index rather than in order,
    /// because a pointer occupies two words and the wrappers do not load them
    /// in the order they arrive.
    pub arguments: &'static [(u16, Load)],
    /// A register whose low byte is cleared before dispatch.
    pub cleared: Option<Reg>,
    /// A driver setting written from the low byte of AL before dispatch, and
    /// one read back into the high byte of AX.
    pub writes_setting: Option<u32>,
    pub reads_setting: Option<u32>,
    /// A register set to a fixed value before dispatch.
    pub fixed: Option<(Reg, u16)>,
    /// Bits set in a register before dispatch, on top of whatever was loaded.
    pub raised: Option<(Reg, u16)>,
    /// Bits set only when the named argument is nought -- so the flag means
    /// "the caller did not ask for the other thing" rather than "the caller
    /// asked for this".
    pub raised_unless: Option<(u16, Reg, u16)>,
    /// Driver settings written from the low byte of a register.
    pub stores: &'static [(u32, Reg)],
    /// Where the answer comes from, when it is not whatever the driver left in
    /// AX.
    pub answers_with: Option<Reg>,
    /// Answered with the whole buffer pointer the driver left behind.
    pub answers_with_buffer: bool,
}

/// A wrapper that only dispatches.
pub const fn plain(operation: u16) -> Wrapper {
    Wrapper {
        operation,
        arguments: &[],
        cleared: None,
        writes_setting: None,
        reads_setting: None,
        fixed: None,
        raised: None,
        raised_unless: None,
        stores: &[],
        answers_with: None,
        answers_with_buffer: false,
    }
}

/// Dispatch with values the caller already has, rather than off the stack.
///
/// For the wrappers that are reached from another port rather than from the
/// original's own code.
pub fn dispatch_values(m: &mut dyn Machine, operation: u16, values: &[(Reg, u16)]) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let target = m.read_ref(m.bytes_of(data) + DISPATCH);
    let (si, di) = (m.reg(Reg::Si), m.reg(Reg::Di));

    for (register, value) in values {
        m.set_reg(*register, *value);
    }
    m.set_reg(Reg::Si, operation);
    m.call_through(target, data);
    m.set_reg(Reg::Si, si);
    m.set_reg(Reg::Di, di);
}

/// Load the arguments into their registers and dispatch to the driver.
pub fn dispatch(m: &mut dyn Machine, wrapper: &Wrapper) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let target = m.read_ref(m.bytes_of(data) + DISPATCH);

    // The wrappers save these around the dispatch, so the operation number the
    // driver is given in SI does not leak back to the caller.
    let (si, di) = (m.reg(Reg::Si), m.reg(Reg::Di));

    for (index, load) in wrapper.arguments {
        match load {
            Load::Word(register) => {
                let value = m.arg16(*index);
                m.set_reg(*register, value);
            }
            Load::LowByte(register) => {
                let value = m.arg16(*index);
                let whole = (m.reg(*register) & 0xFF00) | (value & 0x00FF);
                m.set_reg(*register, whole);
            }
            Load::HighByte(register) => {
                let value = m.arg16(*index);
                let whole = (m.reg(*register) & 0x00FF) | (value << 8);
                m.set_reg(*register, whole);
            }
            Load::ZeroExtended(register) => {
                let value = m.arg16(*index) & 0x00FF;
                m.set_reg(*register, value);
            }
            Load::StoredPointer(offset) => {
                let pointer = m.ref_arg(*index);
                let at = m.bytes_of(data) + offset;
                m.write_ref(at, pointer);
            }
            Load::Buffer(past) => {
                let pointer = m.ref_arg(*index);
                let moved = m.ref_plus(pointer, *past);
                m.set_buffer(moved);
            }
        }
    }
    if let Some((register, value)) = wrapper.fixed {
        m.set_reg(register, value);
    }
    if let Some((register, bits)) = wrapper.raised {
        let raised = m.reg(register) | bits;
        m.set_reg(register, raised);
    }
    if let Some((index, register, bits)) = wrapper.raised_unless {
        if m.arg16(index) & 0x00FF == 0 {
            let raised = m.reg(register) | bits;
            m.set_reg(register, raised);
        }
    }
    for (offset, register) in wrapper.stores {
        let value = m.reg(*register) as u8;
        let at = m.bytes_of(data) + offset;
        m.write8(at, value);
    }
    if let Some(register) = wrapper.cleared {
        let whole = m.reg(register) & 0xFF00;
        m.set_reg(register, whole);
    }
    if let Some(offset) = wrapper.writes_setting {
        let value = m.reg(Reg::Ax) as u8;
        let at = m.bytes_of(data) + offset;
        m.write8(at, value);
    }
    if let Some(offset) = wrapper.reads_setting {
        let value = m.read8(m.bytes_of(data) + offset);
        let whole = (m.reg(Reg::Ax) & 0x00FF) | (u16::from(value) << 8);
        m.set_reg(Reg::Ax, whole);
    }
    m.set_reg(Reg::Si, wrapper.operation);
    m.call_through(target, data);
    if wrapper.answers_with_buffer {
        let answer = m.buffer();
        m.set_ref_result(answer);
    } else if let Some(register) = wrapper.answers_with {
        let value = m.reg(register);
        m.set_reg(Reg::Ax, value);
    }

    m.set_reg(Reg::Si, si);
    m.set_reg(Reg::Di, di);
}

/// Original: MAJIK+0x01D3B (0810:1D3B), entered by far call, 107 times.
///
/// Draw at a point: the driver's operation eight, with the two coordinates in
/// AX and BX.
pub fn draw_point_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::Word(Reg::Ax)), (1, Load::Word(Reg::Bx))],
            ..plain(8)
        },
    );
}

/// Original: MAJIK+0x021EC (0810:21EC), entered by far call, 143 times.
///
/// Operation forty-eight, with a point and a byte. The byte goes into DL alone,
/// so whatever was in DH reaches the driver untouched -- the wrapper does not
/// clear it, and the driver is entitled to notice.
pub fn draw_point_with_byte_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[
                (0, Load::Word(Reg::Ax)),
                (1, Load::Word(Reg::Bx)),
                (2, Load::LowByte(Reg::Dx)),
            ],
            ..plain(0x30)
        },
    );
}

/// Original: MAJIK+0x01D75 (0810:1D75), entered by far call, 96 times.
///
/// Operation twelve, with two points -- a line.
pub fn draw_line_abi(m: &mut dyn Machine) {
    let v = (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));
    draw_line(m, v.0, v.1, v.2, v.3);
}

pub fn draw_line(m: &mut dyn Machine, x1: u16, y1: u16, x2: u16, y2: u16) {
    dispatch_values(
        m,
        0x0C,
        &[(Reg::Ax, x1), (Reg::Bx, y1), (Reg::Cx, x2), (Reg::Dx, y2)],
    );
}

/// Original: MAJIK+0x0133E (0810:133E), entered by far call, 24 times.
///
/// Draw a rectangle as four lines: top, right, bottom, left.
///
/// An outline and not a fill, and the corners are drawn twice -- each line ends
/// where the next begins. With a solid style that is invisible; with a pattern
/// or an inverting mode it is not, because the corner pixels get the operation
/// applied to them twice.
pub fn draw_rectangle_outline_abi(m: &mut dyn Machine) {
    let (left, top, right, bottom) = (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));
    draw_line(m, left, top, right, top);
    draw_line(m, right, top, right, bottom);
    draw_line(m, right, bottom, left, bottom);
    draw_line(m, left, bottom, left, top);
}

/// Original: MAJIK+0x01D24 (0810:1D24), entered by far call, 6 times.
///
/// Operation four, taking nothing.
pub fn driver_operation_four_abi(m: &mut dyn Machine) {
    dispatch(m, &plain(4));
}

/// Original: MAJIK+0x01F23 (0810:1F23), entered by far call, 4 times from 2
/// sites.
///
/// Operation fifty-eight with AL cleared, answering from CX rather than AX.
/// Whatever the driver leaves in AX is discarded.
pub fn read_driver_value_abi(m: &mut dyn Machine) {
    let value = read_driver_value(m);
    m.set_reg(Reg::Ax, value);
}

pub fn read_driver_value(m: &mut dyn Machine) -> u16 {
    let cleared = m.reg(Reg::Ax) & 0xFF00;
    dispatch_values(m, 0x3A, &[(Reg::Ax, cleared)]);
    m.reg(Reg::Cx)
}

/// Original: MAJIK+0x02017 (0810:2017), entered by far call.
///
/// Operation twenty-eight with a buffer, stepped one byte past its start --
/// the first byte is a length the driver is not shown.
pub fn driver_write_buffer_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::Buffer(1))],
            ..plain(0x1C)
        },
    );
}

/// Original: MAJIK+0x01F02 (0810:1F02), entered by far call, 69 times from 5
/// sites.
///
/// Operation thirty, which both writes a driver setting and reads another back
/// before dispatching. The written one comes from the caller; the read one is
/// handed to the driver in the high half of the same register. So one call
/// changes a setting and reports a different one.
pub fn set_driver_setting_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::LowByte(Reg::Ax))],
            writes_setting: Some(0x2B8),
            reads_setting: Some(0x2B9),
            ..plain(0x1E)
        },
    );
}

/// Original: MAJIK+0x02249 (0810:2249), entered by far call, 1,312 times --
/// the busiest of all the wrappers.
///
/// Operation fifty-four: a rectangle in CX and DX, a buffer, and a byte.
pub fn draw_buffer_abi(m: &mut dyn Machine) {
    let (x, y) = (m.arg16(0), m.arg16(1));
    let buffer = m.ref_arg(2);
    let flags = m.arg16(4);
    draw_buffer(m, x, y, buffer, flags);
}

pub fn draw_buffer(m: &mut dyn Machine, x: u16, y: u16, buffer: Ref, flags: u16) {
    m.set_buffer(buffer);
    let low = (m.reg(Reg::Ax) & 0xFF00) | (flags & 0x00FF);
    dispatch_values(m, 0x36, &[(Reg::Cx, x), (Reg::Dx, y), (Reg::Ax, low)]);
}

/// Original: MAJIK+0x01BED (0810:1BED), entered by far call, twice.
///
/// Operation forty-two, taking two bytes -- the first into the *high* half of
/// AX and the second into the low, so the pair arrives as one word with the
/// arguments in the order they were written and not the order they were passed.
pub fn driver_two_bytes_abi(m: &mut dyn Machine) {
    let (high, low) = (m.arg16(0), m.arg16(1));
    driver_two_bytes(m, high, low);
}

pub fn driver_two_bytes(m: &mut dyn Machine, high: u16, low: u16) {
    let packed = ((high & 0x00FF) << 8) | (low & 0x00FF);
    dispatch_values(m, 0x2A, &[(Reg::Ax, packed)]);
}

/// Original: MAJIK+0x01FB3 (0810:1FB3), entered by far call, 3 times.
///
/// Operation twenty-six, with a zero-extended byte and AX fixed at all ones --
/// the constant is part of the request, not a leftover.
pub fn driver_select_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::ZeroExtended(Reg::Bx))],
            fixed: Some((Reg::Ax, 0xFFFF)),
            ..plain(0x1A)
        },
    );
}

/// Original: MAJIK+0x01F3E (0810:1F3E), entered by far call.
///
/// The same query as [`read_driver_value_abi`] -- operation fifty-eight with AL
/// cleared -- answering from BX instead of CX. One driver call, two wrappers,
/// two different halves of the answer.
pub fn read_driver_other_value_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            cleared: Some(Reg::Ax),
            answers_with: Some(Reg::Bx),
            ..plain(0x3A)
        },
    );
}

/// Original: MAJIK+0x01F59 (0810:1F59), entered by far call.
///
/// Operation fifty-eight again, this time asked with AL set rather than
/// cleared, and answering with the whole pointer the driver left behind.
pub fn read_driver_pointer_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            fixed: Some((Reg::Ax, 1)),
            answers_with_buffer: true,
            ..plain(0x3A)
        },
    );
}

/// Original: MAJIK+0x01F97 (0810:1F97), entered by far call.
///
/// Operation nought with AL set, answering from CX.
///
/// **Not registered as a port**: it answers two where the original answers
/// three, so the driver is being asked something subtly different. Not yet
/// established what.
#[allow(dead_code)]
pub fn read_driver_size_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            fixed: Some((Reg::Ax, 1)),
            answers_with: Some(Reg::Cx),
            ..plain(0)
        },
    );
}

/// Original: MAJIK+0x01CFF (0810:1CFF), entered by far call.
///
/// Operation two, which puts a pointer into the driver's own state rather than
/// into a register -- so the driver keeps it after the call rather than being
/// handed it for the duration of one.
///
/// **Not registered as a port.** Installed, it makes the driver write different
/// bytes than the original does, so something handed over differs -- and since
/// the pointer goes into the driver's state rather than a register, the
/// difference shows up in what the driver then does rather than at the boundary.
/// Which of the two is wrong is not established, so it waits.
#[allow(dead_code)]
pub fn give_driver_pointer_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::StoredPointer(0x6FB))],
            ..plain(2)
        },
    );
}

/// Original: MAJIK+0x020A0 (0810:20A0), entered by far call, 17 times.
///
/// Set two driver settings, one per dispatch.
///
/// The first writes the caller's second argument into one setting and hands
/// the *other* setting to the driver alongside it -- so the driver is always
/// told both, whichever one changed. The second writes the first argument and
/// hands that same value in both halves of AX.
///
/// Two dispatches rather than one, so a caller cannot set one without the
/// other: the pair is the operation.
pub fn set_two_settings_abi(m: &mut dyn Machine) {
    let (first, second) = (m.arg16(0), m.arg16(1));
    set_two_settings(m, first, second);
}

pub fn set_two_settings(m: &mut dyn Machine, first: u16, second: u16) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let base = m.bytes_of(data);

    m.write8(base + 0x2B9, second as u8);
    let paired = m.read8(base + 0x2B8);
    let both = (u16::from(second as u8) << 8) | u16::from(paired);
    dispatch_values(m, 0x1E, &[(Reg::Ax, both)]);

    m.write8(base + 0x2BC, first as u8);
    let doubled = (first & 0x00FF) * 0x0101;
    dispatch_values(m, 0x20, &[(Reg::Ax, doubled)]);
}

/// Original: MAJIK+0x02157 (0810:2157), entered by far call, twice.
///
/// Operation thirty-six over a rectangle, with the top bit of the first
/// coordinate raised.
///
/// The bit is set *after* the coordinate is loaded, so it is a flag carried
/// alongside a coordinate rather than part of it -- which means the coordinate
/// itself cannot use the whole word, and a position beyond thirty-two thousand
/// would be read as the flag.
pub fn draw_flagged_rectangle_abi(m: &mut dyn Machine) {
    let v = (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));
    draw_flagged_rectangle(m, v.0, v.1, v.2, v.3);
}

pub fn draw_flagged_rectangle(m: &mut dyn Machine, left: u16, right: u16, top: u16, bottom: u16) {
    dispatch_values(
        m,
        0x24,
        &[
            (Reg::Ax, left | 0x8000),
            (Reg::Bx, right),
            (Reg::Cx, top),
            (Reg::Dx, bottom),
        ],
    );
}

/// Original: MAJIK+0x02032 (0810:2032), entered by far call, 5 times.
///
/// Operation thirty-four, which records two of its arguments in the driver's
/// own state as well as handing them over -- so the driver keeps them after the
/// call and the next operation sees them without being told again.
pub fn draw_recorded_abi(m: &mut dyn Machine) {
    let values = (m.arg16(0), m.arg16(1), m.arg16(2));
    draw_recorded(m, values.0, values.1, values.2);
}

pub fn draw_recorded(m: &mut dyn Machine, first: u16, second: u16, third: u16) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let base = m.bytes_of(data);
    m.write8(base + 0x2BB, first as u8);
    m.write8(base + 0x6FA, third as u8);
    dispatch_values(
        m,
        0x22,
        &[
            (Reg::Ax, first),
            (Reg::Bx, second),
            (Reg::Cx, third & 0x00FF),
        ],
    );
}

/// Original: MAJIK+0x01AAD (0810:1AAD), entered by far call.
///
/// Operation fifty-six over a rectangle, flagged when the caller passes nought.
///
/// The flag is raised on the *absence* of the fifth argument, not its presence,
/// so passing nothing asks for something rather than for nothing. Reading the
/// condition the other way round would invert what every caller gets.
pub fn draw_rectangle_variant_abi(m: &mut dyn Machine) {
    let v = (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3), m.arg16(4));
    draw_rectangle_variant(m, v.0, v.1, v.2, v.3, v.4);
}

pub fn draw_rectangle_variant(
    m: &mut dyn Machine,
    left: u16,
    top: u16,
    right: u16,
    bottom: u16,
    flag: u16,
) {
    // Raised on the absence of the flag, not its presence.
    let first = if flag & 0x00FF == 0 {
        left | 0x8000
    } else {
        left
    };
    dispatch_values(
        m,
        0x38,
        &[
            (Reg::Ax, first),
            (Reg::Bx, top),
            (Reg::Cx, right),
            (Reg::Dx, bottom),
        ],
    );
}

/// Original: MAJIK+0x01BBA (0810:1BBA), entered by far call.
///
/// Set a colour, then draw with a fixed setting.
///
/// The second setting is written as a bare constant rather than taken from the
/// caller, so this operation always draws in the same style whatever it is
/// asked for -- the only thing the caller chooses is the colour and the buffer.
pub fn draw_fixed_style_abi(m: &mut dyn Machine) {
    let buffer = m.ref_arg(0);
    let colour = m.arg16(2);
    draw_fixed_style(m, buffer, colour);
}

pub fn draw_fixed_style(m: &mut dyn Machine, buffer: Ref, requested: u16) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let base = m.bytes_of(data);

    let colour = requested as u8;
    m.write8(base + 0x2B9, colour);
    let paired = m.read8(base + 0x2B8);
    let both = (u16::from(colour) << 8) | u16::from(paired);
    dispatch_values(m, 0x1E, &[(Reg::Ax, both)]);

    const FIXED_STYLE: u8 = 0x0C;
    m.write8(base + 0x2BC, FIXED_STYLE);
    m.set_buffer(buffer);
    dispatch_values(m, 0x20, &[(Reg::Ax, 0xFFFF)]);
}

/// Original: MAJIK+0x0217D (0810:217D), entered by far call, 50 times from 5
/// sites.
///
/// Draw a string, measuring it first.
///
/// The length handed to the driver excludes the terminator, so the driver is
/// told how many characters to draw rather than how many bytes it was given.
/// The answer is whatever the driver left in the pointer register, not the
/// string that went in -- so a driver that advanced past what it drew reports
/// where it stopped.
pub fn draw_string_abi(m: &mut dyn Machine) {
    let text = m.ref_arg(0);
    let length = text_length(m, m.bytes_of(text));
    m.set_buffer(text);
    dispatch_values(m, 0x28, &[(Reg::Cx, length)]);

    let left = m.reg(Reg::Bx);
    m.set_reg(Reg::Ax, left);
}

/// Original: MAJIK+0x0109D (0810:109D), entered by far call, 12 times.
///
/// Start a fresh drawing: reset the driver, then move to the origin.
///
/// The move is to nought and nought rather than to anywhere remembered, so
/// whatever the current position was is discarded -- this is a beginning and
/// not a continuation.
pub fn begin_drawing_abi(m: &mut dyn Machine) {
    dispatch_values(m, 4, &[]);
    crate::shims::turbo_c::move_to(m, 0, 0);
}

/// Measure a string, not counting its terminator.
fn text_length(m: &dyn Machine, at: u32) -> u16 {
    let mut length = 0u16;
    while m.read8(at + u32::from(length)) != 0 {
        length += 1;
    }
    length
}

/// Original: MAJIK+0x020D0 (0810:20D0), entered by far call, 51 times from 4
/// sites.
///
/// Draw a string at a point: go there, then draw.
///
/// Two dispatches, and the move is not the one the port's own move makes -- it
/// goes straight to the driver without recording the position, so drawing text
/// somewhere does not leave the drawing position there afterwards.
pub fn draw_string_at_abi(m: &mut dyn Machine) {
    let (x, y) = (m.arg16(0), m.arg16(1));
    dispatch_values(m, 8, &[(Reg::Ax, x), (Reg::Bx, y)]);

    let text = m.ref_arg(2);
    let length = text_length(m, m.bytes_of(text));
    m.set_buffer(text);
    dispatch_values(m, 0x26, &[(Reg::Cx, length)]);
}

/// Original: MAJIK+0x0220C (0810:220C), entered by far call, 26 times from 3
/// sites.
///
/// Ask the driver about a rectangle, and tell the caller how big it was.
///
/// The corners are sorted rather than rejected, so a rectangle given the wrong
/// way round is quietly turned around -- and the size written back is the
/// *normalised* one, so a caller that passed its corners backwards is handed a
/// positive size rather than told it made a mistake.
pub fn measure_rectangle_abi(m: &mut dyn Machine) {
    let extent = port::display::normalise_rectangle(m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));
    let into = m.ref_arg(4);
    let at = m.bytes_of(into);
    m.write16(at, extent.width);
    m.write16(at + 2, extent.height);

    m.set_buffer(into);
    dispatch_values(
        m,
        0x34,
        &[
            (Reg::Cx, extent.left),
            (Reg::Dx, extent.top),
            (Reg::Si, extent.width),
            (Reg::Di, extent.height),
        ],
    );
}

/// Where the current font is found in the driver's data, the pair of sizes
/// within it, and a fallback the special case uses instead.
const FONT_POINTER: u32 = 0x2B4;
const FONT_SIZES: u32 = 0x10;
const FONT_KIND: u32 = 1;
const FALLBACK_SIZE: u32 = 0x2B2;
/// The kind of font the special case does *not* apply to.
const FONT_KIND_EXCLUDED: u8 = 3;
/// Both sizes are packed into one word with the top bit of each unused.
const SIZE_MASK: u16 = 0x7F7F;

/// Original: MAJIK+0x02106 (0810:2106), entered by far call, twice.
///
/// Work out how large text will be, and tell the driver.
///
/// Both dimensions live in one word with the top bit of each byte unused, so
/// they are masked before being scaled -- a font that set those bits would
/// otherwise be scaled to something enormous.
///
/// The scaling is an eight-bit multiply, which cannot overflow into the high
/// half, so a large font at a large scale wraps rather than growing. And the
/// special case throws the scaled width away entirely, substituting the scale
/// itself and a fallback size -- so for most fonts the answer is not the
/// product that was just computed.
pub fn text_metrics_abi(m: &mut dyn Machine) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let base = m.bytes_of(data);
    let font = m.read_ref(base + FONT_POINTER);
    let at = m.bytes_of(font);

    let packed = m.read16(at + FONT_SIZES) & SIZE_MASK;
    let scale = u16::from(m.arg16(2) as u8);
    // An eight-bit multiply, so a large font at a large scale wraps rather than
    // growing past a word.
    let tall = u16::from((packed >> 8) as u8).wrapping_mul(scale);
    let mut wide = u16::from(packed as u8).wrapping_mul(scale);

    let first = m.arg16(0) as u8;
    let second = m.arg16(1) as u8;
    let requested = (u16::from(second) << 8) | u16::from(first);
    // The scale sits in the low half of a register whose high half the caller
    // left there, and the multiply above is too narrow to have disturbed it.
    let mut other = (m.reg(Reg::Dx) & 0xFF00) | scale;

    if first != 0 && m.read8(at + FONT_KIND) != FONT_KIND_EXCLUDED {
        wide = scale;
        other = m.read16(base + FALLBACK_SIZE);
    }

    dispatch_values(
        m,
        0x24,
        &[
            (Reg::Ax, requested),
            (Reg::Bx, wide),
            (Reg::Cx, tall),
            (Reg::Dx, other),
        ],
    );
}

/// The runtime's driver registry, in the data block at DS 0x47F3: a mode word,
/// the graphics errno, how many drivers the table holds, and the table itself
/// -- twenty-six bytes an entry, the name first, the loaded address at +0xD.
const REGISTRY_BLOCK: u32 = 0x3_FE30;
const REGISTRY_MODE: u32 = 0x2C1;
const GRAPHICS_ERRNO: u32 = 0x2AE;
const DRIVER_COUNT: u32 = 0x2FE;
const DRIVER_NAMES: u32 = 0x309;
const DRIVER_POINTERS: u32 = 0x316;
const DRIVER_ENTRY_BYTES: u16 = 0x1A;
/// A driver file opens with "pk", carries its version at +0x86/+0x88, and its
/// name eleven bytes into the header block at +0x80.
const DRIVER_MAGIC: u16 = 0x6B70;
const HEADER_BLOCK: u16 = 0x80;
const NAME_IN_HEADER: u16 = 0xB;
/// The errors, as the library numbers them.
const NOT_A_DRIVER: u16 = 0xFFFC;
const WRONG_VERSION: u16 = 0xFFEE;
const NOT_KNOWN: u16 = 0xFFF5;
/// Comparing names, and pulling the code down to a paragraph.
const COMPARE_BYTES: u16 = 0x216;
const REALIGN: u16 = 0x56F;
const NAME_BYTES: u16 = 8;

/// NOT INSTALLED: entered by a jump, not a call. The comparison proved the
/// logic right -- every instruction matched -- and the return wrong: at hook
/// entry the stack top is not a return address, so the hook's return
/// simulation pops garbage. The original is reached by a tail transfer from
/// whatever loads the file, and its retf uses a frame built further up. Same
/// category as the 0x1A0B and 0x2625 fragments: hookable only when the hook
/// can express "entered by jump".
///
/// Original: MAJIK+0x005AB (0810:05AB), entered by tail transfer.
///
/// Register a loaded graphics driver: check it is one, check its version, find
/// which table slot its name belongs to, pull its code down to a paragraph
/// boundary, and remember where it landed. Answers the slot, or an error that
/// is also left in the graphics errno.
///
/// The remembered address is the DX:AX the realigner returns -- which is why
/// that helper's exit registers were load-bearing: the segment it leaves in DX
/// is the paragraph the driver now starts at.
pub fn register_driver_abi(m: &mut dyn Machine) {
    let header = m.ref_arg(0);
    let block = m.ref_plus(header, HEADER_BLOCK);

    let fail = |m: &mut dyn Machine, error: u16| {
        m.write16(m.image(REGISTRY_BLOCK) + GRAPHICS_ERRNO, error);
        m.set_reg(Reg::Ax, error);
    };

    if m.read16(m.image(REGISTRY_BLOCK) + REGISTRY_MODE) != 3 {
        if m.read16(m.bytes_of(header)) != DRIVER_MAGIC {
            return fail(m, NOT_A_DRIVER);
        }
        let at = m.bytes_of(block);
        if m.read8(at + 6) < 2 || m.read8(at + 8) > 1 {
            return fail(m, WRONG_VERSION);
        }

        let count = m.read16(m.image(REGISTRY_BLOCK) + DRIVER_COUNT) as i16;
        let mut slot = 0i16;
        while slot < count {
            let entry = u32::from((slot as u16).wrapping_mul(DRIVER_ENTRY_BYTES));
            let table_name = m
                .ref_within(REGISTRY_BLOCK, DRIVER_NAMES as u16 + entry as u16)
                .raw();
            let header_name = m.ref_plus(block, NAME_IN_HEADER).raw();
            let target = m.ref_within(0x0_0000, COMPARE_BYTES);
            let differ = m.call_near_with(
                target,
                &[
                    NAME_BYTES,
                    table_name as u16,
                    (table_name >> 16) as u16,
                    header_name as u16,
                    (header_name >> 16) as u16,
                ],
            );
            if differ == 0 {
                let code_bytes = m.read16(m.bytes_of(block) + 4);
                let slot_ptr = block.raw();
                let file = header.raw();
                let target = m.ref_within(0x0_0000, REALIGN);
                let low = m.call_near_with(
                    target,
                    &[
                        code_bytes,
                        slot_ptr as u16,
                        (slot_ptr >> 16) as u16,
                        file as u16,
                        (file >> 16) as u16,
                    ],
                );
                let high = m.reg(Reg::Dx);
                let landed = m.image(REGISTRY_BLOCK) + DRIVER_POINTERS + entry;
                m.write16(landed, low);
                m.write16(landed + 2, high);
                m.write16(m.image(REGISTRY_BLOCK) + GRAPHICS_ERRNO, 0);
                return m.set_reg(Reg::Ax, slot as u16);
            }
            slot += 1;
        }
    }
    fail(m, NOT_KNOWN)
}

/// Original: MAJIK+0x01F97 (0810:1F97), entered by far call.
///
/// Ask the driver how many colours the mode offers, and answer one less --
/// the highest usable index. The request sets only the low byte of AX, so the
/// high byte goes to the driver as whatever the caller left there, exactly as
/// the original leaves it.
pub fn highest_colour_abi(m: &mut dyn Machine) {
    let ax = (m.reg(Reg::Ax) & 0xFF00) | 1;
    dispatch_values(m, 0, &[(Reg::Ax, ax)]);
    let colours = m.reg(Reg::Cx);
    m.set_reg(Reg::Ax, colours.wrapping_sub(1));
}

/// The helper that remembers the pre-graphics video state, entered by near
/// call inside the wrapper segment, and the slot the output pointer goes in.
const REMEMBER_VIDEO_STATE: u16 = 0x1A0E;
const OUTPUT_POINTER: u32 = 0x6FB;

/// NOT INSTALLED. The first palette write of the session came out with BH=0x0E
/// where the original sends zero, so the driver's mode entry reads registers
/// this port does not reproduce -- the remember-video-state helper at 0x1A0E
/// is a state machine over the marker at driver-data 0x6FF, set by 0x1A64's
/// first entry point and skipped by its second, and the whole wrapper family
/// needs that state machine decoded together before any of it is ported. The
/// palette-content check caught it on the first run.
pub fn enter_graphics_abi(m: &mut dyn Machine) {
    let target = m.ref_within(0x0_0000, REMEMBER_VIDEO_STATE);
    m.call_near_with(target, &[]);

    let data = m.block_at(m.image(DRIVER_BLOCK));
    let slot = m.bytes_of(data) + OUTPUT_POINTER;
    let buffer = m.ref_arg(0).raw();
    m.write16(slot, buffer as u16);
    m.write16(slot + 2, (buffer >> 16) as u16);

    dispatch_values(m, 2, &[]);
}
