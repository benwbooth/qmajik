//! What a ported function is allowed to touch.
//!
//! The original's functions do not share one calling convention. Turbo C's own
//! code passes arguments on the stack and returns in AX or DX:AX; the graphics
//! library's helpers take arguments in registers and answer in a flag. A port
//! has to be able to reproduce whichever one its original used, so rather than
//! a signature per function, a port is handed the machine and reads what it
//! needs.
//!
//! What it is never handed is a segment. Every address here is linear, and the
//! shim resolves far pointers before the port sees them. Ports are not meant to
//! imitate segmented addressing in Rust -- they are meant to be the same logic
//! written against flat memory, which is usually simpler than the original.
//! Comparing two far pointers is the clearest case: the original normalises
//! both and compares in two halves, and the port is one `==` between linear
//! addresses.
//!
//! This is enforced rather than asked for. `Seg` and `FarPtr` live in the
//! interpreter crate, which this one does not depend on, so they are not in
//! scope here at all.

/// A general register, by the name the disassembly uses.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Reg {
    Ax,
    Cx,
    Dx,
    Bx,
    Bp,
    Si,
    Di,
}

/// A condition flag. Several helpers answer in one of these rather than in a
/// register.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Flag {
    Carry,
    Zero,
}

/// The machine, as a port sees it: registers, flags, and flat memory.
pub trait Machine {
    fn reg(&self, r: Reg) -> u16;
    fn set_reg(&mut self, r: Reg, value: u16);
    fn flag(&self, f: Flag) -> bool;
    fn set_flag(&mut self, f: Flag, value: bool);

    fn read8(&self, at: u32) -> u8;
    fn read16(&self, at: u32) -> u16;
    fn write8(&mut self, at: u32, value: u8);
    fn write16(&mut self, at: u32, value: u16);

    /// A word argument off the stack, counted from the first.
    fn arg16(&self, index: u16) -> u16;

    /// A pointer argument, resolved to a linear address.
    ///
    /// `None` where the original would have found a null pointer. The index
    /// counts words, so a pointer occupying the first two argument slots is
    /// `pointer_arg(0)` and the word after it is `arg16(2)`.
    fn pointer_arg(&self, index: u16) -> Option<u32>;

    /// Read a stored pointer, resolved to a linear address.
    fn read_pointer(&self, at: u32) -> Option<u32>;

    /// Read a hardware port. The speaker and the timer are reached this way and
    /// nowhere else, so a port that drives them has to be able to say so.
    fn port_in(&mut self, port: u16) -> u8;
    fn port_out(&mut self, port: u16, value: u8);

    /// Turn an offset within the program's load image into a linear address.
    ///
    /// Statically allocated data is named this way: by where it sits in the
    /// file, which does not depend on where the program was loaded.
    fn image(&self, image_offset: u32) -> u32;

    /// Linear base of the data the caller had addressable.
    ///
    /// Only for functions that inherit it rather than loading their own, which
    /// is how the graphics library's helpers reach their state.
    fn data(&self) -> u32;
}

/// Read a word as the signed value the original's comparisons treat it as.
pub fn signed(value: u16) -> i16 {
    value as i16
}
