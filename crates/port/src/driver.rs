//! Reaching the graphics driver.
//!
//! The driver is loaded from disk at run time and reached through one slot: a
//! far pointer at a fixed place in its own data block. Every drawing operation
//! goes through that slot with a number in SI saying which one, so the thirty-odd
//! wrappers in this program differ only in the number and in which registers
//! they load first.
//!
//! That is why they are a table here rather than thirty functions.

use crate::machine::{Machine, Reg};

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
    /// A pointer into the driver's buffer register pair, advanced by this many
    /// bytes. One wrapper steps past a length byte at the front.
    Buffer(u16),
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
    /// Where the answer comes from, when it is not whatever the driver left in
    /// AX.
    pub answers_with: Option<Reg>,
}

/// A wrapper that only dispatches.
pub const fn plain(operation: u16) -> Wrapper {
    Wrapper {
        operation,
        arguments: &[],
        cleared: None,
        writes_setting: None,
        reads_setting: None,
        answers_with: None,
    }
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
            Load::Buffer(past) => {
                let pointer = m.ref_arg(*index);
                let moved = m.ref_plus(pointer, *past);
                m.set_buffer(moved);
            }
        }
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
    if let Some(register) = wrapper.answers_with {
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
    dispatch(
        m,
        &Wrapper {
            arguments: &[
                (0, Load::Word(Reg::Ax)),
                (1, Load::Word(Reg::Bx)),
                (2, Load::Word(Reg::Cx)),
                (3, Load::Word(Reg::Dx)),
            ],
            ..plain(0x0C)
        },
    );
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
    dispatch(
        m,
        &Wrapper {
            cleared: Some(Reg::Ax),
            answers_with: Some(Reg::Cx),
            ..plain(0x3A)
        },
    );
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
    dispatch(
        m,
        &Wrapper {
            arguments: &[
                (0, Load::Word(Reg::Cx)),
                (1, Load::Word(Reg::Dx)),
                (2, Load::Buffer(0)),
                (4, Load::LowByte(Reg::Ax)),
            ],
            ..plain(0x36)
        },
    );
}
