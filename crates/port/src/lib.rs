//! The Rust port of the original program.
//!
//! This crate depends on neither the interpreter nor the DOS layer, which is
//! what stops segmented addressing reaching game logic: the types simply are
//! not in scope. Functions here take and return ordinary Rust values, and the
//! shim that adapts them to the original's register and stack conventions
//! lives with the machine, not here.

pub mod map;
pub mod turbo_c;

/// Which ported function a hook refers to.
///
/// An enum rather than a function pointer because the adapting shim needs to
/// know each function's signature, and that lives in the layer that
/// understands registers.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum PortId {
    LongMultiply,
    Random,
    PositionInBounds,
}

/// A ported function, tied to the original it replaces.
///
/// The address is the identity: names are ours and can change, but the offset
/// is a fact about the binary, checked against its hash before any of this is
/// installed.
#[derive(Clone, Copy, Debug)]
pub struct PortedFunction {
    pub name: &'static str,
    /// Offset within the program's load image.
    pub image_offset: u32,
    /// Whether the original is entered by a far call, which decides how it
    /// returns and where any stack arguments sit.
    pub far: bool,
    /// Instructions the original consumes, measured by running it.
    ///
    /// The machine measures time in instructions, and the game seeds its
    /// random number generator from that clock, so a port that runs instantly
    /// does not merely finish sooner -- it changes which dungeon gets
    /// generated. Charging the port what the original cost keeps the two
    /// runs comparable.
    pub instruction_cost: u64,
    pub id: PortId,
}

/// Every function that has been ported.
///
/// A hook cannot exist without an entry here, so a ported function cannot end
/// up unreachable -- which is exactly what happened to the previous attempt.
pub const PORTED: &[PortedFunction] = &[
    PortedFunction {
        name: "long_multiply",
        image_offset: 0x0_3F66,
        far: true,
        instruction_cost: 14,
        id: PortId::LongMultiply,
    },
    PortedFunction {
        name: "position_in_bounds",
        image_offset: 0x0_9854,
        far: true,
        instruction_cost: 17,
        id: PortId::PositionInBounds,
    },
    PortedFunction {
        name: "next_random",
        image_offset: 0x3_F00E,
        // Includes the multiply helper it calls, which a ported rand no longer
        // reaches.
        far: true,
        instruction_cost: 32,
        id: PortId::Random,
    },
];
