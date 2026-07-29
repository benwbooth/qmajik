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
}

/// Which registers a wrapper loads from its arguments before dispatching.
#[derive(Clone, Copy)]
pub struct Wrapper {
    /// The driver operation, as it arrives in SI.
    pub operation: u16,
    /// What each successive word argument becomes, in order.
    pub arguments: &'static [Load],
}

/// Load the arguments into their registers and dispatch to the driver.
pub fn dispatch(m: &mut dyn Machine, wrapper: &Wrapper) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let target = m.read_ref(m.bytes_of(data) + DISPATCH);

    // The wrappers save these around the dispatch, so the operation number the
    // driver is given in SI does not leak back to the caller.
    let (si, di) = (m.reg(Reg::Si), m.reg(Reg::Di));

    for (index, load) in wrapper.arguments.iter().enumerate() {
        let value = m.arg16(index as u16);
        match load {
            Load::Word(register) => m.set_reg(*register, value),
            Load::LowByte(register) => {
                let whole = (m.reg(*register) & 0xFF00) | (value & 0x00FF);
                m.set_reg(*register, whole);
            }
        }
    }
    m.set_reg(Reg::Si, wrapper.operation);
    m.call_through(target, data);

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
            operation: 8,
            arguments: &[Load::Word(Reg::Ax), Load::Word(Reg::Bx)],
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
            operation: 0x30,
            arguments: &[
                Load::Word(Reg::Ax),
                Load::Word(Reg::Bx),
                Load::LowByte(Reg::Dx),
            ],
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
            operation: 0x0C,
            arguments: &[
                Load::Word(Reg::Ax),
                Load::Word(Reg::Bx),
                Load::Word(Reg::Cx),
                Load::Word(Reg::Dx),
            ],
        },
    );
}
