//! Flag-setting arithmetic primitives.
//!
//! This is the highest-risk code in the interpreter: a wrong auxiliary-carry or
//! overflow rule produces a CPU that runs almost everything correctly and then
//! corrupts one comparison deep inside the game. It is written to be read
//! against the 8086 manual rather than to be clever, and every operation here
//! is covered by the hardware-derived conformance vectors.

use crate::{AF, CF, OF, PF, SF, ZF};

/// Operand width. The interpreter carries values as `u32` and masks on the way
/// out, so one implementation serves both byte and word forms.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum W {
    B,
    W,
}

impl W {
    #[inline]
    pub fn mask(self) -> u32 {
        match self {
            W::B => 0xFF,
            W::W => 0xFFFF,
        }
    }

    #[inline]
    pub fn sign_bit(self) -> u32 {
        match self {
            W::B => 0x80,
            W::W => 0x8000,
        }
    }

    #[inline]
    pub fn bytes(self) -> u16 {
        match self {
            W::B => 1,
            W::W => 2,
        }
    }
}

#[inline]
pub fn set_flag(f: &mut u16, bit: u16, on: bool) {
    if on {
        *f |= bit;
    } else {
        *f &= !bit;
    }
}

#[inline]
pub fn has(f: u16, bit: u16) -> bool {
    f & bit != 0
}

/// Sign, zero and parity.
///
/// Parity is computed over the low byte only, whatever the operand width —
/// an 8086 quirk that is easy to get wrong and that the vectors do check.
#[inline]
pub fn set_szp(f: &mut u16, res: u32, w: W) {
    set_flag(f, ZF, res & w.mask() == 0);
    set_flag(f, SF, res & w.sign_bit() != 0);
    set_flag(f, PF, (res as u8).count_ones() % 2 == 0);
}

/// `a + b + carry_in`.
#[inline]
pub fn add(a: u32, b: u32, cin: u32, w: W, f: &mut u16) -> u32 {
    let r = a.wrapping_add(b).wrapping_add(cin);
    set_flag(f, CF, r & !w.mask() != 0);
    set_flag(f, AF, (a ^ b ^ r) & 0x10 != 0);
    // Overflow when both operands share a sign that the result contradicts.
    set_flag(f, OF, (a ^ r) & (b ^ r) & w.sign_bit() != 0);
    set_szp(f, r, w);
    r & w.mask()
}

/// `a - b - borrow_in`.
#[inline]
pub fn sub(a: u32, b: u32, bin: u32, w: W, f: &mut u16) -> u32 {
    let r = a.wrapping_sub(b).wrapping_sub(bin);
    // Borrow shows up as bits set above the operand width, since the
    // subtraction wrapped around in `u32`.
    set_flag(f, CF, r & !w.mask() != 0);
    set_flag(f, AF, (a ^ b ^ r) & 0x10 != 0);
    // Overflow when the operands differ in sign and the result takes the
    // subtrahend's side.
    set_flag(f, OF, (a ^ b) & (a ^ r) & w.sign_bit() != 0);
    set_szp(f, r, w);
    r & w.mask()
}

/// AND/OR/XOR share flag behaviour: carry and overflow clear, AF undefined.
#[inline]
pub fn logic(res: u32, w: W, f: &mut u16) -> u32 {
    set_flag(f, CF, false);
    set_flag(f, OF, false);
    set_flag(f, AF, false);
    set_szp(f, res, w);
    res & w.mask()
}

/// INC and DEC deliberately leave CF alone — the one thing separating them
/// from `add r, 1` and `sub r, 1`.
#[inline]
pub fn inc(a: u32, w: W, f: &mut u16) -> u32 {
    let carry = *f & CF;
    let r = add(a, 1, 0, w, f);
    *f = (*f & !CF) | carry;
    r
}

#[inline]
pub fn dec(a: u32, w: W, f: &mut u16) -> u32 {
    let carry = *f & CF;
    let r = sub(a, 1, 0, w, f);
    *f = (*f & !CF) | carry;
    r
}

/// Sign-extend a byte to 16 bits.
#[inline]
pub fn sext8(v: u8) -> u16 {
    v as i8 as i16 as u16
}
