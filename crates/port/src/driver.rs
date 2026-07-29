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

/// Which registers a wrapper loads from its arguments before dispatching.
#[derive(Clone, Copy)]
pub struct Wrapper {
    /// The driver operation, as it arrives in SI.
    pub operation: u16,
    /// Registers taking successive word arguments, in order.
    pub arguments: &'static [Reg],
}

/// Load the arguments into their registers and dispatch to the driver.
pub fn dispatch(m: &mut dyn Machine, wrapper: &Wrapper) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let target = m.read_ref(m.bytes_of(data) + DISPATCH);

    // The wrappers save these around the dispatch, so the operation number the
    // driver is given in SI does not leak back to the caller.
    let (si, di) = (m.reg(Reg::Si), m.reg(Reg::Di));

    for (index, register) in wrapper.arguments.iter().enumerate() {
        let value = m.arg16(index as u16);
        m.set_reg(*register, value);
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
            arguments: &[Reg::Ax, Reg::Bx],
        },
    );
}
