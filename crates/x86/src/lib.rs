//! A hand-written Intel 8086 interpreter.
//!
//! This crate is the *only* place in the workspace where segmented addressing
//! exists. [`Seg`] and [`FarPtr`] are defined here and deliberately not
//! re-exported by the crates above it: `port` and `host` do not depend on this
//! crate at all, so game logic and the I/O layer cannot name a segment even by
//! accident. See the workspace README for the full dependency rule.
//!
//! Scope is the 8086 integer subset. `MAJIK.EXE` contains no floating point —
//! its own strings show Turbo C never linked the printf FP formatter — so the
//! ESC opcode range decodes its operand and does nothing, exactly as a machine
//! with no coprocessor installed behaves.
//!
//! Anything this interpreter does not understand aborts loudly with the address
//! and the offending bytes. Nothing is silently skipped: an unknown opcode is a
//! fact we need to learn about the binary, not a warning to swallow.

mod alu;
mod bus;
mod cpu;

pub use bus::{Bus, FlatBus};
pub use cpu::{CallEvent, Cpu, StepError};
// Indices into `Cpu::gpr` and `Cpu::seg`. Those fields are public, so the
// names for addressing them belong in the public interface too.
pub use cpu::{AX, BP, BX, CX, DI, DX, SI, SP};
pub use cpu::{CS, DS, ES, SS};

/// Segment register, in Intel `sreg` encoding order.
///
/// The numeric values are the hardware encoding, so a `mod reg r/m` byte's
/// segment field converts directly.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
#[repr(u8)]
pub enum Seg {
    Es = 0,
    Cs = 1,
    Ss = 2,
    Ds = 3,
}

impl Seg {
    /// Decode the two-bit segment field of a `mod reg r/m` byte.
    pub fn from_bits(bits: u8) -> Seg {
        match bits & 3 {
            0 => Seg::Es,
            1 => Seg::Cs,
            2 => Seg::Ss,
            _ => Seg::Ds,
        }
    }
}

/// A segmented pointer, as it exists inside the emulated machine.
///
/// This type stops at the ABI shim. Everything above it works in the linear
/// addresses produced by [`FarPtr::linear`].
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct FarPtr {
    pub seg: u16,
    pub off: u16,
}

impl FarPtr {
    pub fn new(seg: u16, off: u16) -> FarPtr {
        FarPtr { seg, off }
    }

    /// Resolve to a physical address.
    ///
    /// The 8086 has 20 address lines and no A20 gate, so `FFFF:FFFF` wraps to
    /// `0x0FFEF` rather than addressing above 1 MB.
    pub fn linear(self) -> u32 {
        linear(self.seg, self.off)
    }
}

/// Physical address of `seg:off`, wrapped to the 8086's 20 address lines.
pub fn linear(seg: u16, off: u16) -> u32 {
    (((seg as u32) << 4).wrapping_add(off as u32)) & 0xF_FFFF
}

/// Size of the emulated address space: 1 MiB, the 8086's entire reach.
pub const MEM_SIZE: usize = 0x10_0000;

// FLAGS bits. Values are the hardware layout; the reserved bits matter because
// PUSHF/POPF and the conformance vectors both observe them.
pub const CF: u16 = 1 << 0;
pub const PF: u16 = 1 << 2;
pub const AF: u16 = 1 << 4;
pub const ZF: u16 = 1 << 6;
pub const SF: u16 = 1 << 7;
pub const TF: u16 = 1 << 8;
pub const IF: u16 = 1 << 9;
pub const DF: u16 = 1 << 10;
pub const OF: u16 = 1 << 11;

/// Bits that always read as 1 on an 8086: bit 1, and the top nibble.
///
/// Later CPUs assign meaning to bits 12-15; the 8086 wires them high, which is
/// the classic way to detect one.
pub const FLAGS_ALWAYS_SET: u16 = 0xF002;

/// The bits software can actually change.
pub const FLAGS_MUTABLE: u16 = CF | PF | AF | ZF | SF | TF | IF | DF | OF;

/// Force the reserved bits to their hardwired 8086 values.
pub fn normalize_flags(f: u16) -> u16 {
    (f & FLAGS_MUTABLE) | FLAGS_ALWAYS_SET
}
