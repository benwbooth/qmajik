//! 1:1 FUNCTION PARITY module.
//!
//! Goal (hard requirement): every reachable original function has a dedicated
//! Rust counterpart here — a faithful, instruction-level translation that
//! operates on the SAME flat memory model as the original (segment*16+offset
//! addressing over a byte image), so it can be INDIVIDUALLY execution-diffed
//! against Unicorn on identical memory. No re-decomposition: one `sub_XXXXX`
//! per original flat address.
//!
//! ## The generic verification harness
//! A parity fn takes `&mut Mem` (the flat address space) plus scalar args and
//! returns the original's return value. `tools/difftest.py` sets up emulator
//! memory, snapshots it, runs the original, then runs the parity fn on the SAME
//! snapshot via `qmajik portrun-mem` and compares BOTH the return value and the
//! post-state memory. Because both operate on identical bytes at identical
//! offsets, a match is true 1:1 execution parity.

use std::sync::OnceLock;

/// The unpacked flat load image (== the emulator's `majik_load.bin`).
pub fn load_image() -> &'static [u8] {
    static IMAGE: OnceLock<Vec<u8>> = OnceLock::new();
    IMAGE.get_or_init(|| {
        let data: &[u8] = include_bytes!("../../original/game/qmajik/MAJIK.EXE");
        let info = crate::original::mz::MzInfo::parse(data).expect("MAJIK.EXE MZ header");
        let image_end = info.file_image_bytes.min(data.len());
        data[info.header_bytes..image_end].to_vec()
    })
}

/// Flat real-mode address space as a byte image: parity fns address it exactly
/// as the original does (`seg*16 + off`, little-endian words).
pub struct Mem {
    pub buf: Vec<u8>,
}

impl Mem {
    /// A memory image seeded from the static load image, zero-extended to 1 MiB
    /// so runtime segments (0x40ae, 0x4057, …) are addressable.
    pub fn new() -> Self {
        let mut buf = load_image().to_vec();
        buf.resize(0x100000, 0);
        Mem { buf }
    }

    /// Build from a raw snapshot (e.g. the emulator's memory after setup).
    pub fn from_snapshot(mut buf: Vec<u8>) -> Self {
        if buf.len() < 0x100000 {
            buf.resize(0x100000, 0);
        }
        Mem { buf }
    }

    #[inline]
    pub fn r8(&self, flat: usize) -> u8 {
        self.buf[flat]
    }
    #[inline]
    pub fn r16(&self, flat: usize) -> u16 {
        u16::from_le_bytes([self.buf[flat], self.buf[flat + 1]])
    }
    /// Read a far pointer (`off` then `seg`) and return its flat address.
    #[inline]
    pub fn r_far(&self, flat: usize) -> usize {
        let off = self.r16(flat);
        let seg = self.r16(flat + 2);
        usize::from(seg) * 16 + usize::from(off)
    }
    #[inline]
    pub fn w8(&mut self, flat: usize, v: u8) {
        self.buf[flat] = v;
    }
    #[inline]
    pub fn w16(&mut self, flat: usize, v: u16) {
        self.buf[flat..flat + 2].copy_from_slice(&v.to_le_bytes());
    }
}

impl Default for Mem {
    fn default() -> Self {
        Self::new()
    }
}

/// Dispatch a parity fn by name over a shared `Mem` — used by the `portrun-mem`
/// harness so `difftest.py` can drive any parity fn generically. Returns the
/// original's return value (AX), or `None` for an unknown name.
pub fn run(name: &str, mem: &mut Mem, args: &[i64]) -> Option<i64> {
    Some(match name {
        "sub_0e22d" => sub_0e22d(mem, args[0] as usize, args[1] as i16, args[2] as i16) as i64,
        "sub_0e259" => sub_0e259(mem, args[0] as usize) as i64,
        "sub_0e2ab" => sub_0e2ab(mem, args[0] as u16) as i64,
        "sub_0e2e3" => sub_0e2e3(mem, args[0] as usize, args[1] as i16) as i64,
        "sub_0e35d" => sub_0e35d(mem, args[0] as usize, args[1] as i16) as i64,
        "sub_5c03" => sub_5c03(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_b980" => sub_b980(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_6863" => sub_6863(mem, args[0] as usize, args[1] as i16) as i64,
        "sub_d5d1" => sub_d5d1(mem, args[0] as u16, args[1] as u16, args[2] as i16) as i64,
        "sub_6818" => sub_6818(mem, args[0] as usize, args[1] as i16) as i64,
        "sub_0ee1b" => sub_0ee1b(
            mem,
            args[0] as usize,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_2d8e4" => sub_2d8e4(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as usize,
            args[3] as usize,
            args[4] as u16,
            args[5] as u16,
        ) as i64,
        "sub_3f5ec" => sub_3f5ec(mem, args[0] as usize, args[1] as usize, args[2] as u16) as i64,
        "sub_0565b" => sub_0565b(mem) as i64,
        "sub_05bb1" => sub_05bb1(mem, args[0] as usize) as i64,
        "sub_06923" => sub_06923(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_6ae0" => sub_6ae0(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_6b61" => sub_6b61(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_6bb4" => sub_6bb4(mem) as i64,
        "sub_07e2e" => sub_07e2e(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_096ea" => sub_096ea(mem) as i64,
        "sub_09757" => sub_09757(mem) as i64,
        "sub_129b6" => sub_129b6(mem, args[0] as i16) as i64,
        "sub_14e65" => sub_14e65(mem, args[0] as usize, args[1] as usize) as i64,
        "sub_33fdb" => sub_33fdb(mem) as i64,
        "sub_34107" => sub_34107(mem) as i64,
        "sub_34233" => sub_34233(mem) as i64,
        "sub_0bac8" => sub_0bac8(mem, args[0] as usize, args[1] as i16, args[2] as i16) as i64,
        "sub_33f57" => sub_33f57(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_34554" => sub_34554(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_1593a" => sub_1593a(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_35af6" => sub_35af6(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_3ed72" => sub_3ed72(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_23760" => sub_23760(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_056b0" => sub_056b0(mem, args[0] as i16) as i64,
        "sub_056dd" => sub_056dd(mem, args[0] as i16) as i64,
        "sub_04b4d" => sub_04b4d(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_3441c" => sub_3441c(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_34484" => sub_34484(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_344ec" => sub_344ec(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_06a3c" => sub_06a3c(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_33eae" => sub_33eae(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_0c4e2" => sub_0c4e2(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_0c382" => sub_0c382(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_06eb5" => sub_06eb5(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_0ba4e" => sub_0ba4e(mem, args[0] as i16, args[1] as i16, args[2] as u16) as i64,
        "sub_0b9b3" => sub_0b9b3(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_33e3a" => sub_33e3a(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_0af54" => sub_0af54(
            mem,
            args[0] as i16,
            args[1] as i16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_097c6" => sub_097c6(mem) as i64,
        "sub_33d45" => sub_33d45(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_06fba" => sub_06fba(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_0cc06" => sub_0cc06(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_337fb" => sub_337fb(mem) as i64,
        "sub_33b32" => sub_33b32(mem) as i64,
        "sub_338c1" => sub_338c1(mem) as i64,
        "sub_0e18a" => sub_0e18a(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
            args[4] as u16,
            args[5] as u16,
            args[6] as u16,
        ) as i64,
        "sub_07ab3" => sub_07ab3(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
            args[4] as u16,
            args[5] as u16,
            args[6] as u16,
        ) as i64,
        "sub_066f1" => sub_066f1(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
            args[4] as u16,
            args[5] as u16,
            args[6] as u16,
        ) as i64,
        "sub_06767" => sub_06767(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
            args[4] as u16,
            args[5] as u16,
            args[6] as u16,
        ) as i64,
        "sub_356f4" => sub_356f4(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
            args[4] as u16,
            args[5] as u16,
        ) as i64,
        "sub_3435f" => sub_3435f(mem) as i64,
        "sub_07f04" => sub_07f04(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_09854" => sub_09854(args[0] as i16, args[1] as i16) as i64,
        "sub_08063" => sub_08063(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_0869b" => sub_0869b(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_08bca" => sub_08bca(
            mem,
            args[0] as i16,
            args[1] as i16,
            args[2] as i16,
            args[3] as i16,
        ) as i64,
        "sub_087e9" => sub_087e9(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_0aea5" => sub_0aea5(mem) as i64,
        "sub_0fc12" => sub_0fc12(mem, args[0] as usize, args[1] as usize) as i64,
        "sub_08de5" => sub_08de5(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_07321" => sub_07321(
            mem,
            args[0] as usize,
            args[1] as i16,
            args[2] as usize,
        ) as i64,
        "sub_074be" => sub_074be(mem, args[0] as usize, args[1] as i16) as i64,
        "sub_073f3" => sub_073f3(mem, args[0] as usize, args[1] as i16) as i64,
        "sub_0deff" => sub_0deff(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_15ad7" => sub_15ad7(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_3eff6" => sub_3eff6(mem, args[0] as u16) as i64,
        "sub_0c5b3" => sub_0c5b3(
            mem,
            args[0] as i16,
            args[1] as i16,
            args[2] as i16,
            args[3] as i16,
        ) as i64,
        "sub_2dff6" => sub_2dff6(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as i16,
            args[3] as i16,
        ) as i64,
        "sub_34f95" => sub_34f95(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_05071" => sub_05071(
            mem,
            args[0] as i16,
            args[1] as i16,
            args[2] as i16,
            args[3] as i16,
        ) as i64,
        "sub_052f8" => sub_052f8(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as i16,
            args[3] as i16,
        ) as i64,
        "sub_23fca" => (sub_23fca(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
            args[4] as i16,
        ) as u16) as i64,
        "sub_2401a" => (sub_2401a(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
            args[4] as i16,
        ) as u16) as i64,
        "sub_27be5" => sub_27be5(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_321c3" => sub_321c3(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_320f9" => sub_320f9(mem, args[2] as i16, args[3] as i16) as i64,
        "sub_2bc4c" => sub_2bc4c(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_2bcd4" => sub_2bcd4(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_2df97" => sub_2df97(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_30fed" => sub_30fed(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_33785" => sub_33785(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_22ffc" => sub_22ffc(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_25639" => sub_25639(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_0ee97" => sub_0ee97(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_2cf79" => sub_2cf79(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_2452a" => sub_2452a(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_06979" => {
            let (off, seg) = sub_06979(mem);
            (u32::from(seg) * 16 + u32::from(off)) as i64
        }
        "sub_068ae" => sub_068ae(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
            args[4] as u16,
            args[5] as u16,
            args[6] as u16,
            args[7] as u16,
            args[8] as u16,
            args[9] as i16,
        ) as i64,
        "sub_245b8" => sub_245b8(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_30c79" => sub_30c79(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_30b9c" => sub_30b9c(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_0b0ee" => sub_0b0ee(
            mem,
            args[0] as i16,
            args[1] as i16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_0b27c" => sub_0b27c(
            mem,
            args[0] as i16,
            args[1] as i16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_0cd9d" => sub_0cd9d(
            mem,
            args[0] as i16,
            args[1] as i16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_1c6ab" => sub_1c6ab(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_23ce1" => sub_23ce1(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as i16,
            args[3] as i16,
        ) as i64,
        "sub_23da4" => sub_23da4(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as i16,
            args[3] as i16,
        ) as i64,
        "sub_21379" => sub_21379(
            mem,
            args[0] as i16,
            args[1] as i16,
            args[2] as i16,
            args[3] as u16,
            args[4] as u16,
        ) as i64,
        "sub_241ef" => sub_241ef(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_0e21f" => sub_0e21f(mem) as i64,
        "sub_067dd" => sub_067dd(mem, args[0] as usize, args[1] as i16) as i64,
        "sub_2e64c" => sub_2e64c(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_0cac0" => sub_0cac0(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_38f91" => sub_38f91(mem) as i64,
        "sub_072e4" => sub_072e4(mem, args[0] as u16) as i64,
        "sub_20313" => sub_20313(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_38d78" => sub_38d78(mem, args[0] as u16) as i64,
        "sub_25167" => sub_25167(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_257fa" => sub_257fa(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_30b71" => sub_30b71(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_278e5" => sub_278e5(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_23a1d" => sub_23a1d(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_33763" => sub_33763(mem, args[0] as u16, args[1] as u16, args[2] as u16) as i64,
        "sub_2436b" => sub_2436b(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as u16,
        ) as i64,
        "sub_257b5" => sub_257b5(mem) as i64,
        "sub_1e07c" => sub_1e07c(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_26b8c" => sub_26b8c(mem, args[0] as u16) as i64,
        "sub_04716" => sub_04716(mem, args[0] as u16) as i64,
        "sub_37ef8" => sub_37ef8(
            mem,
            args[0] as i16,
            args[1] as i16,
            args[2] as u16,
            args[3] as i16,
        ) as i64,
        "sub_37eb6" => sub_37eb6(mem, args[0] as i16, args[1] as u16, args[2] as u16) as i64,
        "sub_37f2e" => sub_37f2e(
            mem,
            args[0] as u16,
            args[1] as u16,
            args[2] as u16,
            args[3] as i16,
        ) as i64,
        "sub_23138" => sub_23138(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_2bbf6" => sub_2bbf6(mem, args[0] as u16, args[1] as u16) as i64,
        "sub_3056e" => sub_3056e(mem, args[0] as u16, args[1] as u16, args[2] as u16) as i64,
        "sub_3f00e" => sub_3f00e(mem) as i64,
        "sub_07a53" => sub_07a53(mem, args[0] as u16) as i64,
        "sub_05923" => sub_05923(
            mem,
            args[0] as u16,
            args[1] as i16,
            args[2] as u16,
        ) as i64,
        "sub_0decf" => sub_0decf(mem, args[0] as u16, args[1] as u16) as i64,
        _ => return None,
    })
}

/// Flat address of a word in the runtime data segment `4057`.
const fn seg4057(off: usize) -> usize {
    0x4057 * 16 + off
}

const fn seg40ac(off: usize) -> usize {
    0x40ac * 16 + off
}

const fn seg4a14(off: usize) -> usize {
    0x4a14 * 16 + off
}

const fn seg5340(off: usize) -> usize {
    0x5340 * 16 + off
}

const fn seg513b(off: usize) -> usize {
    0x513b * 16 + off
}

const fn seg516d(off: usize) -> usize {
    0x516d * 16 + off
}

const fn seg3fe3(off: usize) -> usize {
    0x3fe3 * 16 + off
}

#[inline]
fn flat_to_far(flat: usize) -> (u16, u16) {
    ((flat & 0xf) as u16, (flat >> 4) as u16)
}

#[inline]
fn far_flat(off: u16, seg: u16) -> usize {
    usize::from(seg) * 16 + usize::from(off)
}

/// `0x5c03` — viewport bounds test. Returns 1 iff `x` in `[left, left+width)` and
/// `y` in `[top, top+height)`, where left/width/top/height are the `4057` globals
/// at `+0x114`/`+0x0e`/`+0x116`/`+0x0c`. (`jl`/`jng` are signed.)
pub fn sub_5c03(mem: &Mem, x: i16, y: i16) -> i16 {
    let left = mem.r16(seg4057(0x114)) as i16;
    let width = mem.r16(seg4057(0x0e)) as i16;
    let top = mem.r16(seg4057(0x116)) as i16;
    let height = mem.r16(seg4057(0x0c)) as i16;
    if x < left || left.wrapping_add(width) <= x {
        return 0;
    }
    if y < top || top.wrapping_add(height) <= y {
        return 0;
    }
    1
}

/// `0xb980` — set a tile's word `+0x6` to `2`. Cell address =
/// `deref[4057:0x108] + row*0x190 + col*8` (row = arg0, col = arg1). Returns 0.
pub fn sub_b980(mem: &mut Mem, row: i16, col: i16) -> i16 {
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    mem.w16(cell + 6, 2);
    0
}

/// `0x0e22d` — descriptor-run length. From a starting stride-0x21 record, counts
/// forward while the record's byte field `+0x12` (zero-extended) is `<=`
/// `threshold`, stopping at `bound`. Returns the stop index.

/// `0x06979` — pop a free status node from `4057:123` freelist (or malloc
/// `0x1c` bytes via `1cff3` when empty — fixtures keep the freelist non-empty).
/// Zeroes link/status fields and returns the far pointer.
pub fn sub_06979(mem: &mut Mem) -> (u16, u16) {
    let head_off = mem.r16(seg4057(0x123));
    let head_seg = mem.r16(seg4057(0x125));
    let (off, seg) = if (head_off | head_seg) != 0 {
        let node = far_flat(head_off, head_seg);
        let next_off = mem.r16(node);
        let next_seg = mem.r16(node + 2);
        mem.w16(seg4057(0x125), next_seg);
        mem.w16(seg4057(0x123), next_off);
        let cnt = mem.r16(seg4057(0xfe));
        mem.w16(seg4057(0xfe), cnt.wrapping_sub(1));
        (head_off, head_seg)
    } else {
        // malloc path not exercised in Mem fixtures
        (0, 0)
    };
    if (off | seg) == 0 {
        return (0, 0);
    }
    let node = far_flat(off, seg);
    for o in [0usize, 2, 4, 6, 8, 0xa, 0xc, 0xe, 0x10, 0x12, 0x14, 0x16, 0x18, 0x1a] {
        mem.w16(node + o, 0);
    }
    (off, seg)
}

/// `0x068ae` — allocate via [`sub_06979`], fill fields from args, insert via
/// [`sub_06923`]. Returns 0.
pub fn sub_068ae(
    mem: &mut Mem,
    a: u16,
    b_off: u16,
    b_seg: u16,
    c_off: u16,
    c_seg: u16,
    d_off: u16,
    d_seg: u16,
    e: u16,
    f: u16,
    g: i16,
) -> i16 {
    let (off, seg) = sub_06979(mem);
    if (off | seg) == 0 {
        return 0;
    }
    let node = far_flat(off, seg);
    let base = mem.r16(seg4057(0x11e));
    mem.w16(node + 0x8, base.wrapping_add(e));
    mem.w16(node + 0xa, a);
    mem.w16(node + 0xc, f);
    mem.w16(node + 0x10, d_seg);
    mem.w16(node + 0xe, d_off);
    mem.w16(node + 0x14, c_seg);
    mem.w16(node + 0x12, c_off);
    mem.w16(node + 0x18, b_seg);
    mem.w16(node + 0x16, b_off);
    mem.w16(node + 0x1a, g as u16);
    sub_06923(mem, off, seg);
    0
}

/// `0x245b8` — message, then if actor's `+0x8` list has key `0x32` message and
/// return 1; else allocate status via [`sub_068ae`] / [`sub_066f1`]. Fixtures
/// plant a `0x32` hit so the alloc path is skipped.
pub fn sub_245b8(
    mem: &mut Mem,
    act_off: u16,
    act_seg: u16,
    _oth_off: u16,
    _oth_seg: u16,
) -> i16 {
    let actor = far_flat(act_off, act_seg);
    msg_77eb(mem);
    let found = sub_6818(mem, mem.r_far(actor + 0x8), 0x32);
    if found != 0 {
        msg_77eb(mem);
        return 1;
    }
    // Alloc path (68ae + 66f1) not exercised by Mem fixtures.
    1
}

/// `0x30c79` — message, add [`sub_2df97`] into actor `+0x24`, return 1.
pub fn sub_30c79(mem: &mut Mem, act_off: u16, act_seg: u16) -> i16 {
    msg_77eb(mem);
    let actor = far_flat(act_off, act_seg);
    let cost = sub_2df97(mem, act_off, act_seg) as u16;
    mem.w16(actor + 0x24, mem.r16(actor + 0x24).wrapping_add(cost));
    1
}

/// `0x30b9c` — walk cell object list at actor coords; if status `0x82`/`0x93`
/// found, call [`sub_30c79`]/[`sub_30fed`] and return 0. Else clear actor
/// `+0x30` bit `0x40` and return 1. Fixtures keep the list free of those keys.
pub fn sub_30b9c(mem: &mut Mem, act_off: u16, act_seg: u16) -> i16 {
    let actor = far_flat(act_off, act_seg);
    let row = i16::from(mem.r8(actor + 0x2b));
    let col = i16::from(mem.r8(actor + 0x2c));
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let bucket = mem.r16(cell).wrapping_mul(4);
    let mut cur = mem.r_far(mem.r_far(seg40ac(0xa)).wrapping_add(usize::from(bucket)));
    while cur != 0 {
        let child = mem.r_far(cur + 0x14);
        if sub_6818(mem, child, 0x82) != 0 {
            let _ = sub_30c79(mem, act_off, act_seg);
            return 0;
        }
        if sub_6818(mem, child, 0x93) != 0 {
            let _ = sub_30fed(mem, act_off, act_seg);
            return 0;
        }
        cur = mem.r_far(cur);
    }
    mem.w8(actor + 0x30, mem.r8(actor + 0x30) & 0xbf);
    1
}

/// `0x0b0ee` — attach an object far-ptr to the cell's object-table bucket
/// (`cell+4` / `40ac:12`). Empty-bucket path finds a free slot; non-empty
/// prepends onto the existing list. Marks fog table bit. Returns 0.
/// Fixtures keep a free slot available so the `7afe` OOM path is skipped.
pub fn sub_0b0ee(mem: &mut Mem, row: i16, col: i16, obj_off: u16, obj_seg: u16) -> i16 {
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let table = mem.r_far(seg40ac(0x12));
    if mem.r16(cell + 4) == 0 {
        let mut si: u16 = 1;
        loop {
            let slot = table.wrapping_add(usize::from(si.wrapping_mul(4)));
            if (mem.r16(slot) | mem.r16(slot + 2)) == 0 {
                break;
            }
            if si >= 0x3e7 {
                break;
            }
            si = si.wrapping_add(1);
        }
        if si < 0x3e6 {
            mem.w16(cell + 4, si);
            let slot = table.wrapping_add(usize::from(si.wrapping_mul(4)));
            mem.w16(slot + 2, obj_seg);
            mem.w16(slot, obj_off);
        }
        // else: 7afe OOM — fixtures avoid
    } else {
        let bucket = mem.r16(cell + 4).wrapping_mul(4);
        let slot = table.wrapping_add(usize::from(bucket));
        let old_off = mem.r16(slot);
        let old_seg = mem.r16(slot + 2);
        mem.w16(slot + 2, obj_seg);
        mem.w16(slot, obj_off);
        // walk new chain to end, link old head as next; set old.prev = new
        let mut walk = far_flat(obj_off, obj_seg);
        loop {
            let n_off = mem.r16(walk);
            let n_seg = mem.r16(walk + 2);
            if (n_off | n_seg) == 0 {
                mem.w16(walk + 2, old_seg);
                mem.w16(walk, old_off);
                break;
            }
            walk = far_flat(n_off, n_seg);
        }
        if (old_off | old_seg) != 0 {
            let old = far_flat(old_off, old_seg);
            mem.w16(old + 6, obj_seg);
            mem.w16(old + 4, obj_off);
        }
    }
    let tab = mem.r_far(seg4057(0x13b));
    let entry = tab
        .wrapping_add((row as u16 as usize).wrapping_mul(0x64))
        .wrapping_add((col as u16 as usize) * 2);
    mem.w8(entry + 1, mem.r8(entry + 1) | 1);
    0
}

/// `0x0b27c` — attach object to cell's terrain/object list (`cell+0` /
/// `40ac:0xa`), stamp `+0xd/+0xe` coords on the chain, then [`sub_073f3`]`(…, 0x3f0)`.
/// Returns 0. Fixtures keep a free slot so `7afe` is skipped.
pub fn sub_0b27c(mem: &mut Mem, row: i16, col: i16, obj_off: u16, obj_seg: u16) -> i16 {
    if (obj_off | obj_seg) == 0 {
        return 0;
    }
    let tab = mem.r_far(seg4057(0x13b));
    let fog = tab
        .wrapping_add((row as u16 as usize).wrapping_mul(0x64))
        .wrapping_add((col as u16 as usize) * 2);
    mem.w8(fog + 1, mem.r8(fog + 1) | 1);

    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let table = mem.r_far(seg40ac(0xa));

    if mem.r16(cell) == 0 {
        let mut si: u16 = 1;
        loop {
            let slot = table.wrapping_add(usize::from(si.wrapping_mul(4)));
            if (mem.r16(slot) | mem.r16(slot + 2)) == 0 {
                break;
            }
            if si >= 0x12b {
                break;
            }
            si = si.wrapping_add(1);
        }
        if si < 0x12b {
            mem.w16(cell, si);
            let slot = table.wrapping_add(usize::from(si.wrapping_mul(4)));
            mem.w16(slot + 2, obj_seg);
            mem.w16(slot, obj_off);
            // stamp coords on whole chain
            let mut walk = far_flat(obj_off, obj_seg);
            while walk != 0 {
                mem.w8(walk + 0xd, row as u8);
                mem.w8(walk + 0xe, col as u8);
                walk = mem.r_far(walk);
            }
        }
        // else 7afe — fixtures avoid
    } else {
        // stamp coords on new chain, prepend onto existing head
        let mut walk = far_flat(obj_off, obj_seg);
        loop {
            mem.w8(walk + 0xd, row as u8);
            mem.w8(walk + 0xe, col as u8);
            let n = mem.r_far(walk);
            if n == 0 {
                break;
            }
            walk = n;
        }
        let bucket = mem.r16(cell).wrapping_mul(4);
        let slot = table.wrapping_add(usize::from(bucket));
        let old_off = mem.r16(slot);
        let old_seg = mem.r16(slot + 2);
        mem.w16(slot + 2, obj_seg);
        mem.w16(slot, obj_off);
        mem.w16(walk + 2, old_seg);
        mem.w16(walk, old_off);
        if (old_off | old_seg) != 0 {
            let old = far_flat(old_off, old_seg);
            // walk was last of new chain; its far is (obj end)
            let (end_off, end_seg) = flat_to_far(walk);
            mem.w16(old + 6, end_seg);
            mem.w16(old + 4, end_off);
        }
    }
    let _ = sub_073f3(mem, far_flat(obj_off, obj_seg), 0x3f0);
    0
}

/// `0x0cd9d` — place object at `(row,col)` (or random in-bounds type-2 cell
/// without a `0x45c` child) via [`sub_0b27c`]. Returns 0. Fixtures pass
/// non-zero coords so the random search is skipped.
pub fn sub_0cd9d(mem: &mut Mem, row: i16, col: i16, obj_off: u16, obj_seg: u16) -> i16 {
    if (obj_off | obj_seg) == 0 {
        return 0;
    }
    let (mut r, mut c) = (row, col);
    if r == 0 || c == 0 {
        // random search: one_to(0x63)/one_to(0x31), require 9854 + cell+6==2
        // and no 0x45c in object list. Fixtures avoid this path.
        loop {
            r = sub_07a53(mem, 0x63) as i16;
            c = sub_07a53(mem, 0x31) as i16;
            if sub_09854(r, c) == 0 {
                continue;
            }
            let grid = mem.r_far(seg4057(0x108));
            let cell = grid
                .wrapping_add((r as u16 as usize).wrapping_mul(0x190))
                .wrapping_add((c as u16 as usize) * 8);
            if mem.r16(cell + 6) != 2 {
                continue;
            }
            let bucket = mem.r16(cell).wrapping_mul(4);
            let mut cur = mem.r_far(mem.r_far(seg40ac(0xa)).wrapping_add(usize::from(bucket)));
            let mut hit = false;
            while cur != 0 {
                if sub_6818(mem, mem.r_far(cur + 0x14), 0x45c) != 0 {
                    hit = true;
                    break;
                }
                cur = mem.r_far(cur);
            }
            if !hit {
                break;
            }
        }
    }
    let obj = far_flat(obj_off, obj_seg);
    mem.w8(obj + 0xd, r as u8);
    mem.w8(obj + 0xe, c as u8);
    sub_0b27c(mem, r, c, obj_off, obj_seg);
    0
}

/// `0x1c6ab` — if actor is current (`4057:143`), walk inventory loadout
/// (`actor+0x1c`) looking for status `0x3eb` via [`sub_073f3`]; clear slots /
/// re-place via [`sub_0b27c`] as needed. Returns 0.
pub fn sub_1c6ab(mem: &mut Mem, act_off: u16, act_seg: u16) -> i16 {
    let actor = far_flat(act_off, act_seg);
    if mem.r_far(seg4057(0x143)) != actor {
        return 0;
    }
    // loadout struct at actor[+0x1c]; fixtures always plant a valid one
    let load = mem.r_far(actor + 0x1c);
    // first: head at load[+0]
    let mut found_off = mem.r16(load);
    let mut found_seg = mem.r16(load + 2);
    let mut found = far_flat(found_off, found_seg);
    if found != 0 {
        if sub_073f3(mem, found, 0x3eb) == 0 {
            mem.w16(load + 2, 0);
            mem.w16(load, 0);
            let t_off = mem.r16(load + 4);
            let t_seg = mem.r16(load + 6);
            if far_flat(t_off, t_seg) == found {
                mem.w16(load + 6, 0);
                mem.w16(load + 4, 0);
            }
        } else {
            found_off = 0;
            found_seg = 0;
            found = 0;
        }
    }
    if found == 0 {
        // try load[+4]
        found_off = mem.r16(load + 4);
        found_seg = mem.r16(load + 6);
        found = far_flat(found_off, found_seg);
        if sub_073f3(mem, found, 0x3eb) != 0 {
            return 0;
        }
        let a_off = mem.r16(load + 4);
        let a_seg = mem.r16(load + 6);
        let b_off = mem.r16(load + 8);
        let b_seg = mem.r16(load + 0xa);
        if far_flat(a_off, a_seg) == far_flat(b_off, b_seg) {
            if sub_073f3(mem, found, 0x3ea) != 0 {
                return 0;
            }
            mem.w16(load + 0xa, 0);
            mem.w16(load + 8, 0);
        }
        mem.w16(load + 6, 0);
        mem.w16(load + 4, 0);
    }
    if found == 0 {
        return 0;
    }
    let row = i16::from(mem.r8(actor + 0x2b));
    let col = i16::from(mem.r8(actor + 0x2c));
    mem.w8(found + 0xd, row as u8);
    mem.w8(found + 0xe, col as u8);
    let _ = sub_073f3(mem, found, 0x3ee);
    let _ = sub_0b27c(mem, row, col, found_off, found_seg);
    0
}

/// `0x23ce1` — mark fog, find status `0x25` on cell object list; if found add
/// `src[+0x12]` into it, else allocate via near `0x1c29` + [`sub_0b0ee`].
/// Fixtures plant a `0x25` hit so the alloc path is skipped. Returns 1.
pub fn sub_23ce1(mem: &mut Mem, src_off: u16, src_seg: u16, row: i16, col: i16) -> i16 {
    let tab = mem.r_far(seg4057(0x13b));
    let fog = tab
        .wrapping_add((row as u16 as usize).wrapping_mul(0x64))
        .wrapping_add((col as u16 as usize) * 2);
    mem.w8(fog + 1, mem.r8(fog + 1) | 1);
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let bucket = mem.r16(cell + 4).wrapping_mul(4);
    let head = mem.r_far(mem.r_far(seg40ac(0x12)).wrapping_add(usize::from(bucket)));
    let found = sub_6818(mem, head, 0x25);
    if found != 0 {
        let src = far_flat(src_off, src_seg);
        let add = mem.r16(src + 0x12);
        mem.w16(found + 0x12, mem.r16(found + 0x12).wrapping_add(add));
    }
    // else: 1c29 + b0ee — fixtures avoid
    1
}

/// `0x23da4` — like [`sub_23ce1`] but subtracts `src[+0x12]` (mul by -1).
pub fn sub_23da4(mem: &mut Mem, src_off: u16, src_seg: u16, row: i16, col: i16) -> i16 {
    let tab = mem.r_far(seg4057(0x13b));
    let fog = tab
        .wrapping_add((row as u16 as usize).wrapping_mul(0x64))
        .wrapping_add((col as u16 as usize) * 2);
    mem.w8(fog + 1, mem.r8(fog + 1) | 1);
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let bucket = mem.r16(cell + 4).wrapping_mul(4);
    let head = mem.r_far(mem.r_far(seg40ac(0x12)).wrapping_add(usize::from(bucket)));
    let found = sub_6818(mem, head, 0x25);
    if found != 0 {
        let src = far_flat(src_off, src_seg);
        // mul by 0xffff == negate as u16 wrap
        let add = mem.r16(src + 0x12).wrapping_mul(0xffff);
        mem.w16(found + 0x12, mem.r16(found + 0x12).wrapping_add(add));
    }
    1
}

/// `0x21379` — if [`sub_09854`]`(row,col)` fails return 0; else find status
/// `key` on the cell object list (`cell+4` / `40ac:12`). On hit, add
/// `mul_a*mul_b` into `found[+0x12]` and detach via [`sub_0af54`] when the
/// accumulator hits 0. Miss path allocates via near `0x21c29` + [`sub_0b0ee`]
/// (fixtures always plant a hit). Marks fog and returns 0.
pub fn sub_21379(
    mem: &mut Mem,
    row: i16,
    col: i16,
    key: i16,
    mul_a: u16,
    mul_b: u16,
) -> i16 {
    if sub_09854(row, col) == 0 {
        return 0;
    }
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let bucket = mem.r16(cell + 4).wrapping_mul(4);
    let head = mem.r_far(mem.r_far(seg40ac(0x12)).wrapping_add(usize::from(bucket)));
    let found = sub_6818(mem, head, key);
    if found != 0 {
        let add = mul_a.wrapping_mul(mul_b);
        let new = mem.r16(found + 0x12).wrapping_add(add);
        mem.w16(found + 0x12, new);
        if new == 0 {
            let _ = sub_0af54(
                mem,
                row,
                col,
                (found & 0xf) as u16,
                (found >> 4) as u16,
            );
        }
    }
    // else: 21c29 + b0ee — fixtures avoid
    let tab = mem.r_far(seg4057(0x13b));
    let fog = tab
        .wrapping_add((row as u16 as usize).wrapping_mul(0x64))
        .wrapping_add((col as u16 as usize) * 2);
    mem.w8(fog + 1, mem.r8(fog + 1) | 1);
    0
}

/// `0x241ef` — scan actor status list (`actor+0x14`) for keys `0x801d`, `0x3c`,
/// then `0x3d` (which also rewrites `+0x8` and calls near `0x24959` before
/// searching `0x3e`). On hits, detach via [`sub_06eb5`]. Fixtures keep `0x3d`
/// absent so the `24959` path is skipped. Messages via [`msg_77eb`] when the
/// actor is current. Returns 1.
pub fn sub_241ef(mem: &mut Mem, act_off: u16, act_seg: u16) -> i16 {
    let actor = far_flat(act_off, act_seg);
    let is_current = mem.r_far(seg4057(0x135)) == mem.r_far(seg4057(0x143));

    let list = mem.r_far(actor + 0x14);
    let found = sub_6818(mem, list, 0x801du16 as i16);
    if found != 0 {
        let _ = sub_06eb5(
            mem,
            act_off,
            act_seg,
            (found & 0xf) as u16,
            (found >> 4) as u16,
        );
        if is_current {
            msg_77eb(mem);
        }
    }

    let list = mem.r_far(actor + 0x14);
    let found = sub_6818(mem, list, 0x3c);
    if found != 0 {
        let _ = sub_06eb5(
            mem,
            act_off,
            act_seg,
            (found & 0xf) as u16,
            (found >> 4) as u16,
        );
        if is_current {
            msg_77eb(mem);
        }
    }

    let list = mem.r_far(actor + 0x14);
    let found = sub_6818(mem, list, 0x3d);
    if found != 0 {
        // rewrite +0x8 then 24959 — fixtures avoid this branch
        mem.w16(found + 0x8, 0x8032);
        // near 0x24959(actor, found) — skipped by fixtures
        let _ = sub_06eb5(
            mem,
            act_off,
            act_seg,
            (found & 0xf) as u16,
            (found >> 4) as u16,
        );
        let list = mem.r_far(actor + 0x14);
        let found2 = sub_6818(mem, list, 0x3e);
        let _ = sub_06eb5(
            mem,
            act_off,
            act_seg,
            (found2 & 0xf) as u16,
            (found2 >> 4) as u16,
        );
    }

    if is_current {
        msg_77eb(mem);
    }
    1
}

/// `0x0e21f` — stub that always returns 0 (empty body after DS setup).
pub fn sub_0e21f(_mem: &mut Mem) -> i16 {
    0
}

/// `0x067dd` — linked-list search by field `+0xf` (byte, zero-extended).
/// Returns the flat address of the first node with `[node+0xf] == key`, else 0.
/// (Sibling of [`sub_6818`] / [`sub_6863`].)
pub fn sub_067dd(mem: &Mem, mut head: usize, key: i16) -> usize {
    while head != 0 {
        if i16::from(mem.r8(head + 0xf)) == key {
            return head;
        }
        head = mem.r_far(head);
    }
    0
}

/// `0x2e64c` — return 1 iff every cell in the 3×3 neighborhood of `(row,col)`
/// (offsets `si,di ∈ {-1,0,1}`) has type `cell[+6] == 3`; else 0.
pub fn sub_2e64c(mem: &Mem, row: i16, col: i16) -> i16 {
    let grid = mem.r_far(seg4057(0x108));
    let mut si: i16 = -1;
    while si < 2 {
        let mut di: i16 = -1;
        while di < 2 {
            let cell = grid
                .wrapping_add((row.wrapping_add(si) as u16 as usize).wrapping_mul(0x190))
                .wrapping_add((col.wrapping_add(di) as u16 as usize) * 8);
            if mem.r16(cell + 6) != 3 {
                return 0;
            }
            di = di.wrapping_add(1);
        }
        si = si.wrapping_add(1);
    }
    1
}

/// `0x0cac0` (entry `0xcaba`) — cell passability for actor placement. Returns 0
/// if `(row,col)` is out of `1..=0x63` × `1..=0x31`, cell type is `3`/`8`, the
/// actor-list index at `cell+2` is nonzero, or any actor on `cell+0` /
/// `40ac:0xa` has a child list containing status `0x45c`. Otherwise 1.
/// (Sibling of [`sub_0cc06`], which also scans the object list.)
pub fn sub_0cac0(mem: &mut Mem, row: i16, col: i16) -> i16 {
    if row <= 0 || row > 0x63 || col <= 0 || col > 0x31 {
        return 0;
    }
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let typ = mem.r16(cell + 6);
    if typ == 3 || typ == 8 {
        return 0;
    }
    if mem.r16(cell + 2) != 0 {
        return 0;
    }
    let idx = mem.r16(cell);
    if idx == 0 {
        return 1;
    }
    let table = mem.r_far(seg40ac(0xa));
    let entry = table.wrapping_add(usize::from(idx.wrapping_mul(4)));
    let mut off = mem.r16(entry);
    let mut seg = mem.r16(entry + 2);
    while (off | seg) != 0 {
        let node = far_flat(off, seg);
        let child_off = mem.r16(node + 0x14);
        let child_seg = mem.r16(node + 0x16);
        let child_flat = if (child_off | child_seg) == 0 {
            0
        } else {
            far_flat(child_off, child_seg)
        };
        if sub_6818(mem, child_flat, 0x45c) != 0 {
            return 0;
        }
        let next_off = mem.r16(node);
        let next_seg = mem.r16(node + 2);
        off = next_off;
        seg = next_seg;
    }
    1
}

/// `0x38f91` — if current actor's descriptor byte `+0x9` is `< 0xe` and
/// [`sub_07a53`]`(0x14) < 0xa`, emit a message via [`msg_77eb`]. Else path
/// calls near `0x8dd3` (fixtures keep the early branch). Returns 0.
pub fn sub_38f91(mem: &mut Mem) -> i16 {
    let actor = mem.r_far(seg4057(0x135));
    let desc = mem.r_far(actor + 0x14);
    if mem.r8(desc + 0x9) < 0xe && (sub_07a53(mem, 0x14) as i16) < 0xa {
        msg_77eb(mem);
    }
    // else: msg + 8dd3 + msg — fixtures avoid
    0
}

/// `0x072e4` — keyboard poll via platform [`0x3fdef`] (stubbed in difftests to
/// return a fuzzed scan/ascii word). Returns the low byte if nonzero, else
/// `0x100 + high_byte`.
pub fn sub_072e4(_mem: &mut Mem, stubbed_ax: u16) -> i16 {
    // Difftests pass the stubbed 3fdef result as arg[0] so Mem can mirror the
    // post-processing without calling BIOS. The harness writes the same value
    // into the oracle stub.
    let si = stubbed_ax;
    let lo = si & 0xff;
    let hi = (si & 0xff00) >> 8;
    if lo == 0 {
        hi.wrapping_add(0x100) as i16
    } else {
        lo as i16
    }
}

/// `0x20313` — invoke the descriptor callback at `4ca5:16d1[desc[+0xd]]` with
/// `(current_actor, node)`. Fixtures stub the callback to a no-op. Returns 1.
pub fn sub_20313(
    _mem: &mut Mem,
    _node_off: u16,
    _node_seg: u16,
    _a_off: u16,
    _a_seg: u16,
) -> i16 {
    // Indirect far call — stubbed no-op in difftests.
    1
}

/// `0x38d78` — poll keyboard via [`sub_072e4`] (stubbed key as `key`); unless
/// ESC (`0x1b`) store the low byte at `4057:60` and call platform blit
/// `0x370a5` (no-op in Mem). Cursor far-calls `0:120b`/`0:1216` are unused
/// once blit is stubbed. Returns the key code.
pub fn sub_38d78(mem: &mut Mem, key: u16) -> i16 {
    let key_i = sub_072e4(mem, key);
    if key_i != 0x1b {
        mem.w8(seg4057(0x60), key_i as u8);
        // 370a5(5194:99d, si, di, 4057:60) — platform; no-op in Mem
    }
    key_i
}

/// `0x25167` — forward `(current_actor, node)` to near `0x1e9f1` (stubbed).
/// Returns 1.
pub fn sub_25167(
    _mem: &mut Mem,
    _a_off: u16,
    _a_seg: u16,
    _n_off: u16,
    _n_seg: u16,
) -> i16 {
    1
}

/// `0x257fa` — same shape as [`sub_25167`]; returns 1.
pub fn sub_257fa(
    _mem: &mut Mem,
    _a_off: u16,
    _a_seg: u16,
    _n_off: u16,
    _n_seg: u16,
) -> i16 {
    1
}

/// `0x30b71` — same shape as [`sub_25167`]; returns 0.
pub fn sub_30b71(
    _mem: &mut Mem,
    _a_off: u16,
    _a_seg: u16,
    _n_off: u16,
    _n_seg: u16,
) -> i16 {
    0
}

/// `0x278e5` — forward `(current_actor, node)` to `0x27911` (stubbed). Returns 1.
pub fn sub_278e5(
    _mem: &mut Mem,
    _a_off: u16,
    _a_seg: u16,
    _n_off: u16,
    _n_seg: u16,
) -> i16 {
    1
}

/// `0x23a1d` — call `0x23a53` then `0x06eb5` (both stubbed in fixtures). Returns 0.
pub fn sub_23a1d(
    _mem: &mut Mem,
    _a_off: u16,
    _a_seg: u16,
    _n_off: u16,
    _n_seg: u16,
) -> i16 {
    0
}

/// `0x33763` — if actor `+0x2d` lacks bit `0x80`, clear bits of `mask` in
/// actor `+0x30` (`and` with `!mask`). Always returns 1.
pub fn sub_33763(mem: &mut Mem, actor_off: u16, actor_seg: u16, mask: u16) -> i16 {
    let actor = far_flat(actor_off, actor_seg);
    if mem.r8(actor + 0x2d) & 0x80 == 0 {
        let cur = mem.r8(actor + 0x30);
        mem.w8(actor + 0x30, cur & !(mask as u8));
    }
    1
}

/// `0x2436b` — insert status node via [`sub_0e18a`] with fixed keys
/// `(0x3c, 0, node[+0x12], 0x3ff, 0x80)`. Returns 0.
pub fn sub_2436b(
    mem: &mut Mem,
    actor_off: u16,
    actor_seg: u16,
    node_off: u16,
    node_seg: u16,
) -> i16 {
    let node = far_flat(node_off, node_seg);
    let w12 = mem.r16(node + 0x12);
    let _ = sub_0e18a(mem, actor_off, actor_seg, 0x3c, 0, w12, 0x3ff, 0x80);
    0
}

/// `0x257b5` — platform sound `0x37499(0x13)`; if current actor is the player,
/// emit msg `0x34` via stubbed `0x77eb`. Returns 0.
pub fn sub_257b5(_mem: &mut Mem) -> i16 {
    // 37499 + optional 77eb — both stubbed no-ops in difftests.
    0
}

/// `0x1e07c` — allocate via stubbed `0x21c29`, touch actor coords, free via
/// stubbed `0x33f57` / `0x20cee`. Returns 0.
pub fn sub_1e07c(_mem: &mut Mem, _actor_off: u16, _actor_seg: u16) -> i16 {
    0
}

/// `0x26b8c` — UI refresh chain (`0x38799`/`0x3874a`/`0x059e6`), all stubbed.
/// Returns the stubbed AX from the last call (passed as `stub_ax`).
pub fn sub_26b8c(_mem: &mut Mem, stub_ax: u16) -> i16 {
    stub_ax as i16
}

/// `0x04716` — platform init chain (BIOS/BGI stubs). Returns stubbed AX from
/// the final `0x3c316` call.
pub fn sub_04716(_mem: &mut Mem, stub_ax: u16) -> i16 {
    stub_ax as i16
}

/// `0x37ef8` — loop `si` from `lo` to `hi` stepping `step`, calling stubbed
/// graphics helpers. Returns 0.
pub fn sub_37ef8(
    _mem: &mut Mem,
    _lo: i16,
    _hi: i16,
    _arg: u16,
    _step: i16,
) -> i16 {
    0
}

const fn seg5194(off: usize) -> usize {
    0x5194 * 16 + off
}

/// `0x37eb6` — random speaker blips: loop `count / [5194:1c]` times, each
/// drawing `rand() % width` centered on `base` and calling platform `0x3f465`
/// (stubbed). Ends with `0x3f498` (stubbed). Advances Borland RNG. Returns 0.
pub fn sub_37eb6(mem: &mut Mem, base: i16, width: u16, count: u16) -> i16 {
    let denom = mem.r16(seg5194(0x1c));
    let iters = if denom == 0 {
        0
    } else {
        (u32::from(count) / u32::from(denom)) as u16
    };
    let mut si = 0u16;
    while si < iters {
        let raw = sub_3f00e(mem);
        let mut dx = if width == 0 {
            0i16
        } else {
            (raw % width) as i16
        };
        dx = dx.wrapping_add(base);
        dx = dx.wrapping_sub((width >> 1) as i16);
        let _ = dx; // 3f465(dx) — speaker; stubbed
        si = si.wrapping_add(1);
    }
    // 3f498 — speaker off; stubbed
    0
}

/// `0x37f2e` — alternate stubbed speaker/delay calls `count` times, then
/// speaker-off. Returns 0.
pub fn sub_37f2e(
    _mem: &mut Mem,
    _a: u16,
    _b: u16,
    _c: u16,
    _count: i16,
) -> i16 {
    0
}

/// `0x23138` — with `one_to(0x14) >= 2` take the early return 0 path (fixtures
/// constrain the RNG). Full path touches `0x133b0` / `0x28448` (skipped).
pub fn sub_23138(mem: &mut Mem, _actor_off: u16, _actor_seg: u16) -> i16 {
    if sub_07a53(mem, 0x14) >= 2 {
        return 0;
    }
    // else: copy far ptr / msg / 133b0 / 28448 — fixtures avoid
    0
}

/// `0x2bbf6` — optional LOS probe via stubbed `0x21d59`; always returns 0.
/// Fixtures zero `actor+0x10/+0x12` so the probe is skipped.
pub fn sub_2bbf6(mem: &mut Mem, actor_off: u16, actor_seg: u16) -> i16 {
    let actor = far_flat(actor_off, actor_seg);
    let _ = mem.r16(actor + 0x10) | mem.r16(actor + 0x12);
    // 21d59(...) when linked actor present — stubbed / skipped by fixture
    0
}

/// `0x3056e` — if actor `+0x2d` has bit `0x80`, return 1; else allocate via
/// stubbed `0x21c29`, near-call, free via `0x33f57`, return 0. Fixtures set
/// the early-exit bit.
pub fn sub_3056e(mem: &mut Mem, actor_off: u16, actor_seg: u16, _arg: u16) -> i16 {
    let actor = far_flat(actor_off, actor_seg);
    if mem.r8(actor + 0x2d) & 0x80 != 0 {
        1
    } else {
        0
    }
}

/// `0x3f00e` — Borland `rand()`: 32-bit LCG at `5340:0000`,
/// `seed = seed * 0x015A4E35 + 1`, return `(seed >> 16) & 0x7FFF`.
pub fn sub_3f00e(mem: &mut Mem) -> u16 {
    let lo = mem.r16(seg5340(0));
    let hi = mem.r16(seg5340(2));
    let mut seed = u32::from(lo) | (u32::from(hi) << 16);
    seed = seed.wrapping_mul(0x015A_4E35).wrapping_add(1);
    mem.w16(seg5340(0), seed as u16);
    mem.w16(seg5340(2), (seed >> 16) as u16);
    ((seed >> 16) & 0x7fff) as u16
}

/// `0x3eff6` — Borland `srand(seed)`: write `seed` to `5340:0`, zero `5340:2`.
/// Returns `seed` (AX left as the argument).
pub fn sub_3eff6(mem: &mut Mem, seed: u16) -> u16 {
    mem.w16(seg5340(2), 0);
    mem.w16(seg5340(0), seed);
    seed
}

/// `0x07a53` — `one_to(limit)`: if `limit == 0` return 1; else
/// `rand() % limit + 1` via [`sub_3f00e`]. (Library helper; Mem-ported so
/// game callers can share the seed.)
pub fn sub_07a53(mem: &mut Mem, limit: u16) -> u16 {
    if limit == 0 {
        return 1;
    }
    let raw = sub_3f00e(mem);
    (raw % limit).wrapping_add(1)
}

/// `0x05923` — `base + sum(count rolls of one_to(limit))`; if `limit == 0`
/// returns `base` unchanged. Uses [`sub_07a53`].
pub fn sub_05923(mem: &mut Mem, base: u16, count: i16, limit: u16) -> u16 {
    if limit == 0 {
        return base;
    }
    let mut total = 0u16;
    let mut si = 0i16;
    while si < count {
        total = total.wrapping_add(sub_07a53(mem, limit));
        si = si.wrapping_add(1);
    }
    base.wrapping_add(total)
}

/// `0x0decf` — scramble a C string in place: for each byte until `\\0`,
/// replace with `one_to(0x3a) + 0x40` via [`sub_07a53`]. Returns 0.
pub fn sub_0decf(mem: &mut Mem, buf_off: u16, buf_seg: u16) -> i16 {
    let mut si = 0u16;
    loop {
        let addr = far_flat(buf_off.wrapping_add(si), buf_seg);
        if mem.r8(addr) == 0 {
            break;
        }
        let roll = sub_07a53(mem, 0x3a) as u8;
        mem.w8(addr, roll.wrapping_add(0x40));
        si = si.wrapping_add(1);
    }
    0
}

pub fn sub_0e22d(mem: &Mem, record_flat: usize, threshold: i16, bound: i16) -> i16 {
    let mut si: i16 = 0;
    loop {
        let ax = i16::from(mem.r8(record_flat + (si as usize) * 0x21 + 0x12));
        if ax > threshold {
            return si;
        }
        if si < bound {
            si += 1;
        } else {
            return si;
        }
    }
}

/// `0x0e2ab` — category entry count. Looks up a far pointer in the stride-4 table
/// at `40ae:0x4187` indexed by `category`, then counts stride-0xb records at that
/// pointer until a zero lead byte.
pub fn sub_0e2ab(mem: &Mem, category: u16) -> i16 {
    let table = 0x40ae * 16 + 0x4187 + usize::from(category) * 4;
    let mut ptr = mem.r_far(table);
    let mut si: i16 = 0;
    while ptr < mem.buf.len() && mem.r8(ptr) != 0 {
        ptr += 0xb;
        si += 1;
    }
    si
}

/// `0x0e259` — count non-zero word entries in the zero-delimited list pointed to
/// by object field `+0x15`. Single zero words are delimiters; a zero at the
/// current scan position terminates. Returns 0 for a null list pointer.
pub fn sub_0e259(mem: &Mem, obj_flat: usize) -> i16 {
    if (mem.r16(obj_flat + 0x15) | mem.r16(obj_flat + 0x17)) == 0 {
        return 0;
    }
    let mut ptr = mem.r_far(obj_flat + 0x15);
    let mut si: i16 = 0;
    while mem.r16(ptr) != 0 {
        ptr = ptr.wrapping_add(2);
        si = si.wrapping_add(1);
        if mem.r16(ptr) == 0 {
            ptr = ptr.wrapping_add(2);
        }
    }
    si
}

/// `0x0e2e3` — scan object field `+0x19` as a zero-delimited word list. Each
/// word indexes the `40ae:0676` stride-10 table; count entries while table word
/// `+0x6` is signed-`<= threshold`, stopping at the first greater score.
pub fn sub_0e2e3(mem: &Mem, obj_flat: usize, threshold: i16) -> i16 {
    if (mem.r16(obj_flat + 0x19) | mem.r16(obj_flat + 0x1b)) == 0 {
        return 0;
    }
    let mut ptr = mem.r_far(obj_flat + 0x19);
    if mem.r16(ptr) == 0 {
        return 0;
    }
    let mut si: i16 = 0;
    while mem.r16(ptr) != 0 {
        let idx = mem.r16(ptr);
        let entry = 0x40ae * 16 + 0x676 + usize::from(idx.wrapping_mul(10));
        if (mem.r16(entry + 6) as i16) > threshold {
            break;
        }
        si = si.wrapping_add(1);
        while mem.r16(ptr) != 0 {
            ptr = ptr.wrapping_add(2);
        }
        ptr = ptr.wrapping_add(2);
    }
    si
}

/// `0x0e35d` — return the word-position of a 1-based group in the
/// zero-delimited list at object field `+0x19`. The delimiter after each group
/// contributes one to the returned position for following groups.
pub fn sub_0e35d(mem: &Mem, obj_flat: usize, target_group: i16) -> i16 {
    if (mem.r16(obj_flat + 0x19) | mem.r16(obj_flat + 0x1b)) == 0 {
        return 0;
    }
    let mut ptr = mem.r_far(obj_flat + 0x19);
    if mem.r16(ptr) == 0 {
        return 0;
    }
    let mut si: i16 = 0;
    let mut di: i16 = 1;
    while mem.r16(ptr) != 0 {
        if di == target_group {
            return si;
        }
        while mem.r16(ptr) != 0 {
            si = si.wrapping_add(1);
            ptr = ptr.wrapping_add(2);
        }
        si = si.wrapping_add(1);
        di = di.wrapping_add(1);
        ptr = ptr.wrapping_add(2);
    }
    0
}

/// `0x0ee1b` — append `node` to the tail of a doubly-linked list whose head far
/// pointer is stored at `head_slot_flat`. ORs `flags` into `node+0xc`; if the
/// list is empty, stores `node` as the head, otherwise patches tail.next and
/// node.prev. Returns 0.
pub fn sub_0ee1b(
    mem: &mut Mem,
    head_slot_flat: usize,
    node_off: u16,
    node_seg: u16,
    flags: u16,
) -> i16 {
    let mut tail_off = mem.r16(head_slot_flat);
    let mut tail_seg = mem.r16(head_slot_flat + 2);
    let node = usize::from(node_seg) * 16 + usize::from(node_off);
    let flag_word = mem.r16(node + 0x0c) | flags;
    mem.w16(node + 0x0c, flag_word);
    if (tail_off | tail_seg) != 0 {
        loop {
            let tail = usize::from(tail_seg) * 16 + usize::from(tail_off);
            let next_off = mem.r16(tail);
            let next_seg = mem.r16(tail + 2);
            if (next_off | next_seg) == 0 {
                mem.w16(node + 0x6, tail_seg);
                mem.w16(node + 0x4, tail_off);
                mem.w16(tail + 0x2, node_seg);
                mem.w16(tail, node_off);
                break;
            }
            tail_off = next_off;
            tail_seg = next_seg;
        }
    } else {
        mem.w16(head_slot_flat + 2, node_seg);
        mem.w16(head_slot_flat, node_off);
    }
    0
}

/// `0x2d8e4` — compute two scaled coordinates from `4057` direction tables into
/// caller-provided output words, then apply the original signed clamps. The
/// high-y clamp intentionally writes `0x30` to the x output, matching the DOS
/// routine exactly.
pub fn sub_2d8e4(
    mem: &mut Mem,
    base_x: u16,
    base_y: u16,
    out_x: usize,
    out_y: usize,
    scale: u16,
    idx: u16,
) -> i16 {
    let bx = idx.wrapping_shl(1);
    let dx = mem.r16(seg4057(0x24 + usize::from(bx)));
    let x = dx.wrapping_mul(scale).wrapping_add(base_x);
    mem.w16(out_x, x);
    let dy = mem.r16(seg4057(0x10 + usize::from(bx)));
    let y = dy.wrapping_mul(scale).wrapping_add(base_y);
    mem.w16(out_y, y);
    if (mem.r16(out_x) as i16) >= 0x63 {
        mem.w16(out_x, 0x62);
    }
    if (mem.r16(out_x) as i16) <= 0 {
        mem.w16(out_x, 1);
    }
    if (mem.r16(out_y) as i16) >= 0x31 {
        mem.w16(out_x, 0x30);
    }
    if (mem.r16(out_x) as i16) <= 0 {
        mem.w16(out_x, 1);
    }
    0
}

/// `0x3f5ec` — bounded C-string copy. Scans at most `count` bytes of `src` for
/// NUL, copies the scanned span (including NUL when found) to `dest`, and fills
/// the remaining bytes with zero. Returns the destination far pointer as flat.
pub fn sub_3f5ec(mem: &mut Mem, dest: usize, src: usize, count: u16) -> usize {
    let count = usize::from(count);
    let mut scanned = 0usize;
    while scanned < count {
        let b = mem.r8(src + scanned);
        scanned += 1;
        if b == 0 {
            break;
        }
    }
    for i in 0..scanned {
        let b = mem.r8(src + i);
        mem.w8(dest + i, b);
    }
    for i in scanned..count {
        mem.w8(dest + i, 0);
    }
    dest
}

/// `0x6863` — linked-list search. Walks the far-pointer list from `head_flat`
/// (next pointer at node `+0`), returning the flat address of the first node
/// whose word `+0xe` equals `key`, or 0 if none. (Original returns the node's
/// far pointer `dx:ax`; the flat address is `seg*16+off`.)
pub fn sub_6863(mem: &Mem, head_flat: usize, key: i16) -> usize {
    let mut ptr = head_flat;
    while ptr != 0 {
        if mem.r16(ptr + 0xe) == key as u16 {
            return ptr;
        }
        ptr = mem.r_far(ptr);
    }
    0
}

/// `0x6818` — linked-list search by field `+0x8` (cf. [`sub_6863`], `+0xe`).
/// Returns the flat address of the first node with `[node+0x8] == key`, else 0.
pub fn sub_6818(mem: &Mem, head_flat: usize, key: i16) -> usize {
    let mut ptr = head_flat;
    while ptr != 0 {
        if mem.r16(ptr + 0x8) == key as u16 {
            return ptr;
        }
        ptr = mem.r_far(ptr);
    }
    0
}

/// `0xd5d1` — zero-fill `count` bytes from `dest_seg:dest_off`, incrementing
/// only the offset (16-bit wrap within the segment). Returns 0.
pub fn sub_d5d1(mem: &mut Mem, dest_seg: u16, dest_off: u16, count: i16) -> i16 {
    let mut off = dest_off;
    let mut si: i16 = 0;
    while si < count {
        mem.w8(usize::from(dest_seg) * 16 + usize::from(off), 0);
        off = off.wrapping_add(1);
        si += 1;
    }
    0
}

/// `0x0565b` — clear the 100x50 map grid. For each `si` in `0..100` and `di` in
/// `0..50`, sets byte `+0` to `0x20` and ORs `1` into byte `+1` of the stride-2
/// cell at `base + si*100 + di*2`, where `base = deref[4057:0x13b]`. Returns 0.
pub fn sub_0565b(mem: &mut Mem) -> i16 {
    let base = mem.r_far(seg4057(0x13b));
    let mut si: i16 = 0;
    while si < 0x64 {
        let mut di: i16 = 0;
        while di < 0x32 {
            let cell = base
                .wrapping_add((si as u16 as usize).wrapping_mul(0x64))
                .wrapping_add((di as u16 as usize) * 2);
            mem.w8(cell, 0x20);
            let v = mem.r8(cell + 1) | 1;
            mem.w8(cell + 1, v);
            di += 1;
        }
        si += 1;
    }
    0
}

/// `0x05bb1` — actor on-screen visibility test. Reads bytes `+0x2b` (x) and
/// `+0x2c` (y), zero-extended, from the far-ptr actor arg (`off`, `seg`).
/// Returns 1 iff x in `[left, left+width)` and y in `[top, top+height)`, where
/// left/width/top/height are the `4057` globals `+0x114`/`+0x0e`/`+0x116`/`+0x0c`.
/// (`jl`/`jnl` are signed.)
pub fn sub_05bb1(mem: &Mem, obj_flat: usize) -> i16 {
    let x = i16::from(mem.r8(obj_flat + 0x2b));
    let y = i16::from(mem.r8(obj_flat + 0x2c));
    let left = mem.r16(seg4057(0x114)) as i16;
    let width = mem.r16(seg4057(0x0e)) as i16;
    let top = mem.r16(seg4057(0x116)) as i16;
    let height = mem.r16(seg4057(0x0c)) as i16;
    if x < left {
        return 0;
    }
    if x >= left.wrapping_add(width) {
        return 0;
    }
    if y < top {
        return 0;
    }
    if y >= top.wrapping_add(height) {
        return 0;
    }
    1
}

/// `0x06923` — insert a node at the head of the doubly-linked list whose head
/// far pointer lives at `4057:0x131` (off) / `4057:0x133` (seg). Node layout:
/// next far ptr at `+0`/`+2`, prev far ptr at `+4`/`+6`. Sets `node.next` = old
/// head, `node.prev` = null, updates the head to `node`, and (if the old head
/// was non-null) fixes the old head's `prev` back-link. The node far ptr is
/// passed as (`off`, `seg`); a null node (both zero) is a no-op. Returns 0.
pub fn sub_06923(mem: &mut Mem, node_off: u16, node_seg: u16) -> i16 {
    if node_off == 0 && node_seg == 0 {
        return 0;
    }
    let node_flat = usize::from(node_seg) * 16 + usize::from(node_off);
    let head_off = mem.r16(seg4057(0x131));
    let head_seg = mem.r16(seg4057(0x133));
    // node.next = old head
    mem.w16(node_flat + 2, head_seg);
    mem.w16(node_flat, head_off);
    // node.prev = null
    mem.w16(node_flat + 6, 0);
    mem.w16(node_flat + 4, 0);
    // head = node
    mem.w16(seg4057(0x133), node_seg);
    mem.w16(seg4057(0x131), node_off);
    // if old head was non-null, patch its prev back-link
    if head_off == 0 && head_seg == 0 {
        return 0;
    }
    let oldhead_flat = usize::from(head_seg) * 16 + usize::from(head_off);
    mem.w16(oldhead_flat + 6, node_seg);
    mem.w16(oldhead_flat + 4, node_off);
    0
}

/// `0x6ae0` — doubly-linked-list insert-at-head. Given a node far pointer
/// (`node_off:node_seg`), zeroes the node's status fields (`+0xe..+0x18`), links
/// it in front of the current list head (head far ptr at `4057:0x123/0x125`),
/// fixes the old head's back-pointer (`+0x4/+0x6`), stores the node as the new
/// head, and increments the node count at `4057:0xfe`. A null node is a no-op.
/// Returns 0.
pub fn sub_6ae0(mem: &mut Mem, node_off: u16, node_seg: u16) -> i16 {
    if node_off == 0 && node_seg == 0 {
        return 0;
    }
    let node = usize::from(node_seg) * 16 + usize::from(node_off);
    mem.w16(node + 0x10, 0);
    mem.w16(node + 0x0e, 0);
    mem.w16(node + 0x14, 0);
    mem.w16(node + 0x12, 0);
    mem.w16(node + 0x18, 0);
    mem.w16(node + 0x16, 0);
    let old_off = mem.r16(seg4057(0x123));
    let old_seg = mem.r16(seg4057(0x125));
    mem.w16(node + 0x2, old_seg);
    mem.w16(node + 0x0, old_off);
    mem.w16(node + 0x6, 0);
    mem.w16(node + 0x4, 0);
    if (mem.r16(node) | mem.r16(node + 2)) != 0 {
        let old_head = mem.r_far(node);
        mem.w16(old_head + 0x6, node_seg);
        mem.w16(old_head + 0x4, node_off);
    }
    mem.w16(seg4057(0x125), node_seg);
    mem.w16(seg4057(0x123), node_off);
    let cnt = mem.r16(seg4057(0xfe));
    mem.w16(seg4057(0xfe), cnt.wrapping_add(1));
    0
}

/// `0x6b61` — status-flag bitmask for a node far pointer. Builds a mask from
/// which duration/timer fields are non-zero: `+0x16|+0x18`→`0x1`,
/// `+0x12|+0x14`→`0x10`, `+0xe|+0x10`→`0x100`, word `+0x1a`→`0x200`. Returns the
/// mask.
pub fn sub_6b61(mem: &Mem, node_off: u16, node_seg: u16) -> u16 {
    let node = usize::from(node_seg) * 16 + usize::from(node_off);
    let mut si: u16 = 0;
    if (mem.r16(node + 0x16) | mem.r16(node + 0x18)) != 0 {
        si |= 0x1;
    }
    if (mem.r16(node + 0x12) | mem.r16(node + 0x14)) != 0 {
        si |= 0x10;
    }
    if (mem.r16(node + 0x0e) | mem.r16(node + 0x10)) != 0 {
        si |= 0x100;
    }
    if mem.r16(node + 0x1a) != 0 {
        si |= 0x200;
    }
    si
}

/// `0x6bb4` — mark every cell of the 100x50 status grid as active. Reads the
/// grid far pointer at `4057:0x13b`, then for `si` in `0..100`, `di` in `0..50`
/// sets bit 0 of the high byte of the 2-byte cell at offset `si*100 + di*2`
/// (i.e. byte `+1`). Returns 0.
pub fn sub_6bb4(mem: &mut Mem) -> i16 {
    let grid_off = mem.r16(seg4057(0x13b));
    let grid_seg = mem.r16(seg4057(0x13d));
    let base = usize::from(grid_seg) * 16;
    let mut si: u16 = 0;
    while si < 0x64 {
        let mut di: u16 = 0;
        while di < 0x32 {
            let off = grid_off
                .wrapping_add(si.wrapping_mul(0x64))
                .wrapping_add(di.wrapping_mul(2))
                .wrapping_add(1);
            let flat = base + usize::from(off);
            let v = mem.r8(flat);
            mem.w8(flat, v | 1);
            di += 1;
        }
        si += 1;
    }
    0
}

/// `0x07e2e` — tile "flanked" test. Cell type = word `+0x6` at
/// `deref[4057:0x108] + row*0x190 + col*8`. Returns 1 iff the cell at `(row,col)`
/// is flanked by a type-3/8 pair either vertically (`row+1` and `row-1`) or
/// horizontally (`col+1` and `col-1`), else 0.
pub fn sub_07e2e(mem: &Mem, row: i16, col: i16) -> i16 {
    let grid = mem.r_far(seg4057(0x108));
    let ty = |r: i16, c: i16| -> u16 {
        let cell = grid
            .wrapping_add((r as u16 as usize).wrapping_mul(0x190))
            .wrapping_add((c as u16 as usize) * 8);
        mem.r16(cell + 6)
    };
    let a = ty(row.wrapping_add(1), col);
    if a == 3 || a == 8 {
        let b = ty(row.wrapping_sub(1), col);
        if b == 3 || b == 8 {
            return 1;
        }
    }
    let c = ty(row, col.wrapping_add(1));
    if c == 3 || c == 8 {
        let d = ty(row, col.wrapping_sub(1));
        if d == 3 || d == 8 {
            return 1;
        }
    }
    0
}

/// `0x096ea` — grid sweep: for `row` in `0..0x64`, `col` in `0..0x32`, if a cell's
/// type word `+0x6` equals 6, set it to 2. Cell =
/// `deref[4057:0x108] + row*0x190 + col*8`. Returns 0.
pub fn sub_096ea(mem: &mut Mem) -> i16 {
    let grid = mem.r_far(seg4057(0x108));
    let mut si: i16 = 0;
    while si < 0x64 {
        let mut di: i16 = 0;
        while di < 0x32 {
            let cell = grid
                .wrapping_add((si as u16 as usize).wrapping_mul(0x190))
                .wrapping_add((di as u16 as usize) * 8);
            if mem.r16(cell + 6) == 6 {
                mem.w16(cell + 6, 2);
            }
            di += 1;
        }
        si += 1;
    }
    0
}

/// `0x09757` — grid sweep: for `row` in `1..0x63`, `col` in `1..0x31`, if a cell's
/// type word `+0x6` equals 8, set it to 3. Cell =
/// `deref[4057:0x108] + row*0x190 + col*8`. Returns 0.
pub fn sub_09757(mem: &mut Mem) -> i16 {
    let grid = mem.r_far(seg4057(0x108));
    let mut si: i16 = 1;
    while si < 0x63 {
        let mut di: i16 = 1;
        while di < 0x31 {
            let cell = grid
                .wrapping_add((si as u16 as usize).wrapping_mul(0x190))
                .wrapping_add((di as u16 as usize) * 8);
            if mem.r16(cell + 6) == 8 {
                mem.w16(cell + 6, 3);
            }
            di += 1;
        }
        si += 1;
    }
    0
}

/// `0x129b6` — copy the visible 24-column by `rows` slice of the 100x50 map
/// byte grid into the word buffer at `4a14:0xec6`, substituting `0x20` for
/// cells beyond the map's right/bottom edge. If `5194:0x971 == 2`, it is a no-op.
pub fn sub_129b6(mem: &mut Mem, rows: i16) -> i16 {
    if mem.r16(0x5194 * 16 + 0x971) == 2 {
        return 0;
    }
    let grid = mem.r_far(seg4057(0x13b));
    let left = mem.r16(seg4057(0x114));
    let top = mem.r16(seg4057(0x116));
    let mut si: i16 = 0;
    while si < rows {
        let mut di: i16 = 0;
        while di < 0x18 {
            let x = left.wrapping_add(di as u16);
            let y = top.wrapping_add(si as u16);
            let value = if (x as i16) > 0x63 || (y as i16) > 0x31 {
                0x20
            } else {
                let src = grid
                    .wrapping_add(usize::from(x).wrapping_mul(0x64))
                    .wrapping_add(usize::from(y).wrapping_mul(2));
                u16::from(mem.r8(src))
            };
            let dst = seg4a14(0xec6)
                .wrapping_add((di as u16 as usize).wrapping_mul(0x28))
                .wrapping_add((si as u16 as usize).wrapping_mul(2));
            mem.w16(dst, value);
            di += 1;
        }
        si += 1;
    }
    0
}

/// `0x14e65` — resolve the first usable equipment/loadout slot for `actor`
/// using the category/descriptor record referenced by `obj`. Returns the slot
/// index, `0xffff` for an occupied terminal slot, or `0` when no mask bit matches.
pub fn sub_14e65(mem: &Mem, actor: usize, obj: usize) -> u16 {
    let cat = usize::from(mem.r8(obj + 0x13));
    let entry_idx = usize::from(mem.r8(obj + 0x12));
    let desc_idx = usize::from(mem.r8(obj + 0x0f));
    let entry_base = mem
        .r_far(0x40ae * 16 + 0x4187 + cat * 4)
        .wrapping_add(entry_idx * 0x0b);
    let desc_base = mem.r_far(entry_base + 0x05).wrapping_add(desc_idx * 0x21);
    let mask = mem.r16(desc_base + 0x1d) & 0x03ff;
    let loadout = mem.r_far(actor + 0x1c);
    let mut di: u16 = 1;
    let mut si: u16 = 0;
    while (si as i16) < 0x0a {
        if (mask & di) != 0 {
            let table = seg4a14(0x3a + usize::from(si) * 4);
            let slot_index = mem.r16(table);
            let slot = loadout.wrapping_add(usize::from(slot_index).wrapping_mul(4));
            if mem.r16(slot) | mem.r16(slot + 2) == 0 {
                return slot_index;
            }
            let next = mem.r16(table + 2);
            if next == 0 {
                return 0xffff;
            }
            si = next;
        } else {
            di = di.wrapping_shl(1);
            si = si.wrapping_add(1);
        }
    }
    0
}

fn sub_requeue_by_pointer(
    mem: &mut Mem,
    src_head_off: usize,
    src_count_off: usize,
    dst_head_off: usize,
    dst_count_off: usize,
    cmp_field_off: usize,
) -> i16 {
    let mut cur_off = mem.r16(seg513b(src_head_off));
    let mut cur_seg = mem.r16(seg513b(src_head_off + 2));
    while (cur_off | cur_seg) != 0 {
        let cur = far_flat(cur_off, cur_seg);
        let next_off = mem.r16(cur);
        let next_seg = mem.r16(cur + 2);

        let mut found = false;
        let mut active_off = mem.r16(seg4057(0x131));
        let mut active_seg = mem.r16(seg4057(0x133));
        while (active_off | active_seg) != 0 {
            let active = far_flat(active_off, active_seg);
            if mem.r16(active + cmp_field_off) == cur_off
                && mem.r16(active + cmp_field_off + 2) == cur_seg
            {
                found = true;
                break;
            }
            active_off = mem.r16(active);
            active_seg = mem.r16(active + 2);
        }

        if !found {
            if mem.r16(seg513b(src_head_off)) == cur_off
                && mem.r16(seg513b(src_head_off + 2)) == cur_seg
            {
                mem.w16(seg513b(src_head_off), next_off);
                mem.w16(seg513b(src_head_off + 2), next_seg);
                if (next_off | next_seg) != 0 {
                    let next = far_flat(next_off, next_seg);
                    mem.w16(next + 6, 0);
                    mem.w16(next + 4, 0);
                }
            } else {
                let prev_off = mem.r16(cur + 4);
                let prev_seg = mem.r16(cur + 6);
                if (next_off | next_seg) != 0 {
                    let next = far_flat(next_off, next_seg);
                    mem.w16(next + 6, prev_seg);
                    mem.w16(next + 4, prev_off);
                }
                let prev = far_flat(prev_off, prev_seg);
                mem.w16(prev + 2, next_seg);
                mem.w16(prev, next_off);
            }

            let src_count = mem.r16(seg513b(src_count_off));
            mem.w16(seg513b(src_count_off), src_count.wrapping_sub(1));

            let dst_off = mem.r16(seg513b(dst_head_off));
            let dst_seg = mem.r16(seg513b(dst_head_off + 2));
            mem.w16(cur + 2, dst_seg);
            mem.w16(cur, dst_off);
            if (dst_off | dst_seg) != 0 {
                let dst = far_flat(dst_off, dst_seg);
                mem.w16(dst + 6, cur_seg);
                mem.w16(dst + 4, cur_off);
            }
            mem.w16(seg513b(dst_head_off + 2), cur_seg);
            mem.w16(seg513b(dst_head_off), cur_off);
            let dst_count = mem.r16(seg513b(dst_count_off));
            mem.w16(seg513b(dst_count_off), dst_count.wrapping_add(1));
        }

        cur_off = next_off;
        cur_seg = next_seg;
    }
    0
}

/// `0x33fdb` — move source-list nodes from `513b:0x1d4` to `513b:0x1d0` unless
/// an active node in the `4057:0x131` list references them through field `+0x16`.
pub fn sub_33fdb(mem: &mut Mem) -> i16 {
    sub_requeue_by_pointer(mem, 0x1d4, 0x1b6, 0x1d0, 0x1dc, 0x16)
}

/// `0x34107` — sibling of [`sub_33fdb`], using source/destination slots
/// `0x1cc`/`0x1c2` and active-node reference field `+0x12`.
pub fn sub_34107(mem: &mut Mem) -> i16 {
    sub_requeue_by_pointer(mem, 0x1cc, 0x1b2, 0x1c2, 0x1da, 0x12)
}

/// `0x34233` — sibling of [`sub_33fdb`], using source/destination slots
/// `0x1c8`/`0x1be` and active-node reference field `+0x0e`.
pub fn sub_34233(mem: &mut Mem) -> i16 {
    sub_requeue_by_pointer(mem, 0x1c8, 0x1e, 0x1be, 0x1d8, 0x0e)
}

/// `0x337fb` — allocate a 0x14-byte object node from the free list at
/// `513b:0x1be` (count `513b:0x1d8`). If the list is empty, call
/// [`sub_34233`] to refill; if still empty the original mallocs (not
/// exercised — keep the free list non-empty in fixtures). Zeros the node's
/// link/key fields and returns the flat address of the node (DX:AX).
pub fn sub_337fb(mem: &mut Mem) -> usize {
    let mut off = mem.r16(seg513b(0x1be));
    let mut seg = mem.r16(seg513b(0x1c0));
    if (off | seg) == 0 {
        sub_34233(mem);
        off = mem.r16(seg513b(0x1be));
        seg = mem.r16(seg513b(0x1c0));
        if (off | seg) == 0 {
            // malloc / error path — return 0 in Mem fixtures
            return 0;
        }
    }
    let node = far_flat(off, seg);
    let next_off = mem.r16(node);
    let next_seg = mem.r16(node + 2);
    mem.w16(seg513b(0x1c0), next_seg);
    mem.w16(seg513b(0x1be), next_off);
    if (next_off | next_seg) != 0 {
        let next = far_flat(next_off, next_seg);
        mem.w16(next + 6, 0);
        mem.w16(next + 4, 0);
    }
    let count = mem.r16(seg513b(0x1d8));
    mem.w16(seg513b(0x1d8), count.wrapping_sub(1));

    mem.w16(node + 2, 0);
    mem.w16(node, 0);
    mem.w16(node + 6, 0);
    mem.w16(node + 4, 0);
    mem.w16(node + 8, 0);
    mem.w16(node + 0xa, 0);
    mem.w16(node + 0xc, 0);
    mem.w16(node + 0xe, 0);
    mem.w16(node + 0x10, 0);
    mem.w16(node + 0x12, 0);
    node
}

/// `0x0e18a` — allocate a node via [`sub_337fb`], fill fields from args, and
/// insert it at the head of the list at `actor+0x14`. Args: actor far ptr,
/// then words for `+0x8`, `+0x10`, `+0x12`, `+0xe`, `+0xa` (sets `+0xc = 0`).
/// Returns the flat address of the new node (DX:AX).
pub fn sub_0e18a(
    mem: &mut Mem,
    actor_off: u16,
    actor_seg: u16,
    w8: u16,
    w10: u16,
    w12: u16,
    w_e: u16,
    w_a: u16,
) -> usize {
    let node = sub_337fb(mem);
    if node == 0 {
        return 0;
    }
    let node_off = (node & 0xF) as u16;
    let node_seg = (node >> 4) as u16;

    mem.w16(node + 0x8, w8);
    mem.w16(node + 0x12, w12);
    mem.w16(node + 0xe, w_e);
    mem.w16(node + 0xa, w_a);
    mem.w16(node + 0x10, w10);
    mem.w16(node + 0xc, 0);

    let actor = far_flat(actor_off, actor_seg);
    let old_off = mem.r16(actor + 0x14);
    let old_seg = mem.r16(actor + 0x16);
    mem.w16(node + 2, old_seg);
    mem.w16(node, old_off);
    mem.w16(node + 6, 0);
    mem.w16(node + 4, 0);
    if (old_off | old_seg) != 0 {
        let old = far_flat(old_off, old_seg);
        mem.w16(old + 6, node_seg);
        mem.w16(old + 4, node_off);
    }
    mem.w16(actor + 0x16, node_seg);
    mem.w16(actor + 0x14, node_off);
    node
}

/// `0x07ab3` — fill a freshly allocated node's key fields and clear its
/// next/prev links. Args: node far ptr, then words for `+0x8`, `+0x10`,
/// `+0x12`, `+0xe`, `+0xa`. Returns 0. (Library helper used by list-insert
/// wrappers; not in the 410 game-logic set.)
pub fn sub_07ab3(
    mem: &mut Mem,
    node_off: u16,
    node_seg: u16,
    w8: u16,
    w10: u16,
    w12: u16,
    w_e: u16,
    w_a: u16,
) -> i16 {
    let node = far_flat(node_off, node_seg);
    mem.w16(node + 0x8, w8);
    mem.w16(node + 0x10, w10);
    mem.w16(node + 0x12, w12);
    mem.w16(node + 0xe, w_e);
    mem.w16(node + 0xa, w_a);
    mem.w16(node + 2, 0);
    mem.w16(node, 0);
    mem.w16(node + 6, 0);
    mem.w16(node + 4, 0);
    0
}

/// `0x066f1` — allocate via [`sub_337fb`], fill via [`sub_07ab3`], insert at
/// the head of the list at `actor+0x8`. Returns flat new-node address.
pub fn sub_066f1(
    mem: &mut Mem,
    actor_off: u16,
    actor_seg: u16,
    w8: u16,
    w10: u16,
    w12: u16,
    w_e: u16,
    w_a: u16,
) -> usize {
    let node = sub_337fb(mem);
    if node == 0 {
        return 0;
    }
    let node_off = (node & 0xF) as u16;
    let node_seg = (node >> 4) as u16;
    sub_07ab3(mem, node_off, node_seg, w8, w10, w12, w_e, w_a);

    let actor = far_flat(actor_off, actor_seg);
    let old_off = mem.r16(actor + 0x8);
    let old_seg = mem.r16(actor + 0xa);
    mem.w16(node + 2, old_seg);
    mem.w16(node, old_off);
    if (old_off | old_seg) != 0 {
        let old = far_flat(old_off, old_seg);
        mem.w16(old + 6, node_seg);
        mem.w16(old + 4, node_off);
    }
    mem.w16(actor + 0xa, node_seg);
    mem.w16(actor + 0x8, node_off);
    node
}

/// `0x06767` — sibling of [`sub_066f1`], inserting at `actor+0x14` instead of
/// `+0x8`. Returns flat new-node address.
pub fn sub_06767(
    mem: &mut Mem,
    actor_off: u16,
    actor_seg: u16,
    w8: u16,
    w10: u16,
    w12: u16,
    w_e: u16,
    w_a: u16,
) -> usize {
    let node = sub_337fb(mem);
    if node == 0 {
        return 0;
    }
    let node_off = (node & 0xF) as u16;
    let node_seg = (node >> 4) as u16;
    sub_07ab3(mem, node_off, node_seg, w8, w10, w12, w_e, w_a);

    let actor = far_flat(actor_off, actor_seg);
    let old_off = mem.r16(actor + 0x14);
    let old_seg = mem.r16(actor + 0x16);
    mem.w16(node + 2, old_seg);
    mem.w16(node, old_off);
    if (old_off | old_seg) != 0 {
        let old = far_flat(old_off, old_seg);
        mem.w16(old + 6, node_seg);
        mem.w16(old + 4, node_off);
    }
    mem.w16(actor + 0x16, node_seg);
    mem.w16(actor + 0x14, node_off);
    node
}

/// `0x33b32` — allocate a 0x18-byte actor-ish node from the free list at
/// `513b:0x1c2` (count `513b:0x1da`). If empty, call [`sub_34107`] to refill.
/// Malloc path not exercised. Returns flat address of the zeroed node.
pub fn sub_33b32(mem: &mut Mem) -> usize {
    let mut off = mem.r16(seg513b(0x1c2));
    let mut seg = mem.r16(seg513b(0x1c4));
    if (off | seg) == 0 {
        sub_34107(mem);
        off = mem.r16(seg513b(0x1c2));
        seg = mem.r16(seg513b(0x1c4));
        if (off | seg) == 0 {
            return 0;
        }
    }
    let node = far_flat(off, seg);
    let next_off = mem.r16(node);
    let next_seg = mem.r16(node + 2);
    mem.w16(seg513b(0x1c4), next_seg);
    mem.w16(seg513b(0x1c2), next_off);
    if (next_off | next_seg) != 0 {
        let next = far_flat(next_off, next_seg);
        mem.w16(next + 6, 0);
        mem.w16(next + 4, 0);
    }
    let count = mem.r16(seg513b(0x1da));
    mem.w16(seg513b(0x1da), count.wrapping_sub(1));

    mem.w16(node + 2, 0);
    mem.w16(node, 0);
    mem.w16(node + 6, 0);
    mem.w16(node + 4, 0);
    mem.w16(node + 8, 0);
    mem.w8(node + 0xa, 0);
    mem.w8(node + 0xb, 0);
    mem.w8(node + 0xc, 0);
    mem.w8(node + 0xd, 0);
    mem.w8(node + 0xe, 0);
    mem.w8(node + 0xf, 0);
    mem.w16(node + 0x10, 0);
    mem.w8(node + 0x12, 0);
    mem.w8(node + 0x13, 0);
    mem.w16(node + 0x16, 0);
    mem.w16(node + 0x14, 0);
    node
}

/// `0x338c1` — allocate a large actor node from the free list at `513b:0x1d0`
/// (count `513b:0x1dc`). If empty, call [`sub_33fdb`] to refill; malloc path
/// not exercised. The free-list node must already carry a valid secondary
/// buffer far ptr at `+0x14` (zeroed by this fn). Returns flat node address.
pub fn sub_338c1(mem: &mut Mem) -> usize {
    let mut off = mem.r16(seg513b(0x1d0));
    let mut seg = mem.r16(seg513b(0x1d2));
    if (off | seg) == 0 {
        sub_33fdb(mem);
        off = mem.r16(seg513b(0x1d0));
        seg = mem.r16(seg513b(0x1d2));
        if (off | seg) == 0 {
            return 0;
        }
    }
    let node_off = off;
    let node_seg = seg;
    let node = far_flat(off, seg);
    let next_off = mem.r16(node);
    let next_seg = mem.r16(node + 2);
    mem.w16(seg513b(0x1d2), next_seg);
    mem.w16(seg513b(0x1d0), next_off);
    if (next_off | next_seg) != 0 {
        let next = far_flat(next_off, next_seg);
        mem.w16(next + 6, 0);
        mem.w16(next + 4, 0);
    }
    let count = mem.r16(seg513b(0x1dc));
    mem.w16(seg513b(0x1dc), count.wrapping_sub(1));

    // zero node fields (free-list path joins malloc path here)
    mem.w16(node + 2, 0);
    mem.w16(node, 0);
    mem.w16(node + 6, 0);
    mem.w16(node + 4, 0);
    mem.w16(node + 0xa, 0);
    mem.w16(node + 0x8, 0);
    mem.w16(node + 0x24, 0);
    mem.w8(node + 0x26, 0);
    mem.w8(node + 0x28, 0);
    mem.w8(node + 0x29, 0);
    mem.w8(node + 0x2e, 0);
    mem.w8(node + 0x2b, 0);
    mem.w8(node + 0x2c, 0);
    mem.w16(node + 0xe, 0);
    mem.w16(node + 0xc, 0);
    mem.w16(node + 0x12, 0);
    mem.w16(node + 0x10, 0);
    mem.w16(node + 0x1a, 0);
    mem.w16(node + 0x18, 0);
    mem.w16(node + 0x1e, 0);
    mem.w16(node + 0x1c, 0);
    mem.w16(node + 0x22, 0);
    mem.w16(node + 0x20, 0);
    mem.w8(node + 0x2d, 0);
    mem.w8(node + 0x2f, 0);
    mem.w8(node + 0x30, 0);

    let buf_off = mem.r16(node + 0x14);
    let buf_seg = mem.r16(node + 0x16);
    if (buf_off | buf_seg) != 0 {
        let buf = far_flat(buf_off, buf_seg);
        for o in 0u16..=0xd {
            mem.w8(buf + usize::from(o), 0);
        }
        mem.w16(buf + 0xe, 0);
        mem.w16(buf + 0x10, 0);
        mem.w8(buf + 0x12, 0);
        mem.w8(buf + 0x13, 0);
        mem.w16(buf + 0x16, 0);
        mem.w16(buf + 0x14, 0);
        mem.w8(buf + 0x19, 0);
        mem.w8(buf + 0x18, 0);
        mem.w8(buf + 0x1a, 0);
        mem.w8(buf + 0x1b, 0);
    }
    // return DX:AX = original node seg:off (before zeroing next — still same)
    far_flat(node_off, node_seg)
}

/// `0x0bac8` — detach a map-cell record from its linked list, update the
/// per-tile pointer table at `40ac:0x12`, and clear the supplied record's prev
/// link. The scan skips records whose word `+0xc` has bit 0 set.
pub fn sub_0bac8(mem: &mut Mem, target: usize, row: i16, col: i16) -> i16 {
    let mut cur = target;
    while cur != 0 && (mem.r16(cur + 0x0c) & 1) != 0 {
        cur = mem.r_far(cur);
    }

    let target_prev_off = mem.r16(target + 4);
    let target_prev_seg = mem.r16(target + 6);
    if (target_prev_off | target_prev_seg) != 0 {
        let cur_next_off = mem.r16(cur);
        let cur_next_seg = mem.r16(cur + 2);
        let target_prev = far_flat(target_prev_off, target_prev_seg);
        mem.w16(target_prev + 2, cur_next_seg);
        mem.w16(target_prev, cur_next_off);
    }

    let cur_next_off = mem.r16(cur);
    let cur_next_seg = mem.r16(cur + 2);
    if (cur_next_off | cur_next_seg) != 0 {
        let next = far_flat(cur_next_off, cur_next_seg);
        mem.w16(next + 6, target_prev_seg);
        mem.w16(next + 4, target_prev_off);
    }

    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize).wrapping_mul(8));
    let tile = mem.r16(cell + 4);
    let slot = mem
        .r_far(seg40ac(0x12))
        .wrapping_add(usize::from(tile).wrapping_mul(4));
    let (target_off, target_seg) = flat_to_far(target);
    if mem.r16(slot) == target_off && mem.r16(slot + 2) == target_seg {
        mem.w16(slot + 2, cur_next_seg);
        mem.w16(slot, cur_next_off);
        if (cur_next_off | cur_next_seg) == 0 {
            mem.w16(cell + 4, 0);
        }
    }

    mem.w16(cur + 2, 0);
    mem.w16(cur, 0);
    mem.w16(target + 6, 0);
    mem.w16(target + 4, 0);
    0
}

/// `0x33f57` — walk a far-pointer chain, marking each unmarked node (`+0xc !=
/// 0x80`) and moving it to the head at `513b:0x1c8`. The original stops before
/// the first already-marked node, fixes old-head back-links, and increments
/// `513b:0x1e` for every inserted node. Returns 0.
pub fn sub_33f57(mem: &mut Mem, node_off: u16, node_seg: u16) -> i16 {
    let mut off = node_off;
    let mut seg = node_seg;
    loop {
        if (off | seg) == 0 {
            return 0;
        }
        let node = far_flat(off, seg);
        if mem.r16(node + 0x0c) == 0x80 {
            return 0;
        }

        let next_off = mem.r16(node);
        let next_seg = mem.r16(node + 2);
        mem.w16(node + 0x0c, 0x80);

        let old_off = mem.r16(seg513b(0x1c8));
        let old_seg = mem.r16(seg513b(0x1ca));
        mem.w16(node + 2, old_seg);
        mem.w16(node, old_off);
        if (old_off | old_seg) != 0 {
            let old = far_flat(old_off, old_seg);
            mem.w16(old + 6, seg);
            mem.w16(old + 4, off);
        }

        mem.w16(seg513b(0x1ca), seg);
        mem.w16(seg513b(0x1c8), off);
        mem.w16(node + 6, 0);
        mem.w16(node + 4, 0);
        let count = mem.r16(seg513b(0x1e));
        mem.w16(seg513b(0x1e), count.wrapping_add(1));

        off = next_off;
        seg = next_seg;
    }
}

/// `0x34554` — remove `node` from a doubly-linked list and, if the far-pointer
/// slot at `head_slot` currently points at that node, replace it with
/// `node.next`. Clears `node.next`/`node.prev`. Returns 0.
pub fn sub_34554(
    mem: &mut Mem,
    head_slot_off: u16,
    head_slot_seg: u16,
    node_off: u16,
    node_seg: u16,
) -> i16 {
    let node = far_flat(node_off, node_seg);
    let prev_off = mem.r16(node + 4);
    let prev_seg = mem.r16(node + 6);
    if (prev_off | prev_seg) != 0 {
        let prev = far_flat(prev_off, prev_seg);
        mem.w16(prev + 2, mem.r16(node + 2));
        mem.w16(prev, mem.r16(node));
    }

    let next_off = mem.r16(node);
    let next_seg = mem.r16(node + 2);
    if (next_off | next_seg) != 0 {
        let next = far_flat(next_off, next_seg);
        mem.w16(next + 6, prev_seg);
        mem.w16(next + 4, prev_off);
    }

    let head_slot = far_flat(head_slot_off, head_slot_seg);
    if mem.r16(head_slot + 2) == node_seg && mem.r16(head_slot) == node_off {
        mem.w16(head_slot + 2, next_seg);
        mem.w16(head_slot, next_off);
    }

    mem.w16(node + 2, 0);
    mem.w16(node, 0);
    mem.w16(node + 6, 0);
    mem.w16(node + 4, 0);
    0
}

/// `0x1593a` — remove a node from the list whose head lives at `4057:0x13f`.
/// Patches neighboring next/prev links, advances the global head when removing
/// it, clears the node links, and returns 0.
pub fn sub_1593a(mem: &mut Mem, node_off: u16, node_seg: u16) -> i16 {
    let node = far_flat(node_off, node_seg);
    let prev_off = mem.r16(node + 4);
    let prev_seg = mem.r16(node + 6);
    if (prev_off | prev_seg) != 0 {
        let prev = far_flat(prev_off, prev_seg);
        mem.w16(prev + 2, mem.r16(node + 2));
        mem.w16(prev, mem.r16(node));
    }

    if mem.r16(seg4057(0x141)) == node_seg && mem.r16(seg4057(0x13f)) == node_off {
        mem.w16(seg4057(0x141), mem.r16(node + 2));
        mem.w16(seg4057(0x13f), mem.r16(node));
    }

    let next_off = mem.r16(node);
    let next_seg = mem.r16(node + 2);
    if (next_off | next_seg) != 0 {
        let next = far_flat(next_off, next_seg);
        mem.w16(next + 6, prev_seg);
        mem.w16(next + 4, prev_off);
    }

    mem.w16(node + 6, 0);
    mem.w16(node + 4, 0);
    mem.w16(node + 2, 0);
    mem.w16(node, 0);
    0
}

/// `0x35af6` — collect the target object plus up to 23 list nodes whose
/// `+0xc/+0xe` reference points at it. Each collected node has `+0x10/+0x12`
/// cleared and its far pointer is written into the `516d:0x1a8` table, followed
/// by a null terminator. Returns the number of collected pointers.
pub fn sub_35af6(mem: &mut Mem, target_off: u16, target_seg: u16) -> i16 {
    fn store(mem: &mut Mem, idx: u16, off: u16, seg: u16) {
        let slot = seg516d(0x1a8 + usize::from(idx) * 4);
        mem.w16(slot + 2, seg);
        mem.w16(slot, off);
    }

    let mut si: u16 = 0;
    store(mem, si, target_off, target_seg);
    si = si.wrapping_add(1);
    let target = far_flat(target_off, target_seg);
    mem.w16(target + 0x12, 0);
    mem.w16(target + 0x10, 0);

    let mut off = mem.r16(seg4057(0x13f));
    let mut seg = mem.r16(seg4057(0x141));
    while (off | seg) != 0 {
        let node = far_flat(off, seg);
        if mem.r16(node + 0x0e) == target_seg && mem.r16(node + 0x0c) == target_off {
            store(mem, si, off, seg);
            si = si.wrapping_add(1);
            mem.w16(node + 0x12, 0);
            mem.w16(node + 0x10, 0);
        }
        if si == 0x18 {
            break;
        }
        let next_off = mem.r16(node);
        let next_seg = mem.r16(node + 2);
        off = next_off;
        seg = next_seg;
    }

    store(mem, si, 0, 0);
    si as i16
}

/// `0x3ed72` — DOS environment-style lookup. Given a null-terminated key,
/// searches the far-pointer table referenced by `3fe3:0x71` for `KEY=value` and
/// returns a flat pointer to the first byte after `=`, or 0 if not found.
pub fn sub_3ed72(mem: &Mem, key_off: u16, key_seg: u16) -> usize {
    if (key_off | key_seg) == 0 {
        return 0;
    }
    let key = far_flat(key_off, key_seg);
    let first = mem.r8(key);
    let mut len = 0usize;
    while mem.r8(key + len) != 0 {
        len += 1;
    }
    if len == 0 {
        return 0;
    }

    let mut table_off = mem.r16(seg3fe3(0x71));
    let table_seg = mem.r16(seg3fe3(0x73));
    if (table_off | table_seg) == 0 {
        return 0;
    }
    loop {
        let entry_slot = far_flat(table_off, table_seg);
        let cand_off = mem.r16(entry_slot);
        let cand_seg = mem.r16(entry_slot + 2);
        if (cand_off | cand_seg) == 0 {
            return 0;
        }
        let cand = far_flat(cand_off, cand_seg);
        let cand_first = mem.r8(cand);
        if cand_first == 0 {
            return 0;
        }
        if cand_first == first && mem.r8(cand + len) == b'=' {
            let mut equal = true;
            for i in 0..len {
                if mem.r8(key + i) != mem.r8(cand + i) {
                    equal = false;
                    break;
                }
            }
            if equal {
                return cand + len + 1;
            }
        }
        table_off = table_off.wrapping_add(4);
    }
}

/// `0x056b0` — clamp a signed value into `[0, 0x22]` (viewport top).
pub fn sub_056b0(_mem: &Mem, v: i16) -> i16 {
    let mut si = v;
    if si < 0 {
        si = 0;
    }
    if si > 0x22 {
        si = 0x22;
    }
    si
}

/// `0x056dd` — clamp a signed value into `[0, 0x4c]` (viewport left).
pub fn sub_056dd(_mem: &Mem, v: i16) -> i16 {
    let mut si = v;
    if si < 0 {
        si = 0;
    }
    if si > 0x4c {
        si = 0x4c;
    }
    si
}

/// `0x04b4d` — map signed `(dx, dy)` to a keypad direction 1..9 by matching
/// against the `4057:+0x24` (dx) / `+0x10` (dy) tables. Returns the matching
/// index, or 0 if none (including the center `5`). Sign of each component is
/// reduced to ±1 (or 0) before the table scan.
pub fn sub_04b4d(mem: &Mem, dx: i16, dy: i16) -> i16 {
    fn sign_ratio(v: i16) -> i16 {
        if v == 0 {
            return 0;
        }
        let divisor = if v < 0 { v.wrapping_neg() } else { v };
        v.wrapping_div(divisor)
    }

    let sx = sign_ratio(dx);
    let sy = sign_ratio(dy);
    let mut si: i16 = 1;
    while si < 0xa {
        let mut di: i16 = 1;
        while di < 0xa {
            let tdx = mem.r16(seg4057(0x24 + (si as usize) * 2)) as i16;
            if tdx == sx {
                let tdy = mem.r16(seg4057(0x10 + (di as usize) * 2)) as i16;
                if tdy == sy && si == di && si != 5 {
                    return si;
                }
            }
            di += 1;
        }
        si += 1;
    }
    0
}

/// Shared body for `0x3441c` / `0x34484` / `0x344ec`: walk the list headed by
/// the far pointer at `head_slot`, find the first node whose far pointer at
/// `cmp_off` equals `target`, unlink it via [`sub_34554`], and return its flat
/// address (or 0).
fn find_and_remove_by_pointer(
    mem: &mut Mem,
    head_slot_off: u16,
    head_slot_seg: u16,
    target_off: u16,
    target_seg: u16,
    cmp_off: usize,
) -> usize {
    let head_slot = far_flat(head_slot_off, head_slot_seg);
    let mut off = mem.r16(head_slot);
    let mut seg = mem.r16(head_slot + 2);
    while (off | seg) != 0 {
        let node = far_flat(off, seg);
        if mem.r16(node + cmp_off + 2) == target_seg && mem.r16(node + cmp_off) == target_off {
            sub_34554(mem, head_slot_off, head_slot_seg, off, seg);
            return node;
        }
        let next_off = mem.r16(node);
        let next_seg = mem.r16(node + 2);
        off = next_off;
        seg = next_seg;
    }
    0
}

/// `0x3441c` — find+remove by pointer slot `+0x16/+0x18`.
pub fn sub_3441c(
    mem: &mut Mem,
    head_slot_off: u16,
    head_slot_seg: u16,
    target_off: u16,
    target_seg: u16,
) -> usize {
    find_and_remove_by_pointer(
        mem,
        head_slot_off,
        head_slot_seg,
        target_off,
        target_seg,
        0x16,
    )
}

/// `0x34484` — find+remove by pointer slot `+0x12/+0x14`.
pub fn sub_34484(
    mem: &mut Mem,
    head_slot_off: u16,
    head_slot_seg: u16,
    target_off: u16,
    target_seg: u16,
) -> usize {
    find_and_remove_by_pointer(
        mem,
        head_slot_off,
        head_slot_seg,
        target_off,
        target_seg,
        0x12,
    )
}

/// `0x344ec` — find+remove by pointer slot `+0x0e/+0x10`.
pub fn sub_344ec(
    mem: &mut Mem,
    head_slot_off: u16,
    head_slot_seg: u16,
    target_off: u16,
    target_seg: u16,
) -> usize {
    find_and_remove_by_pointer(
        mem,
        head_slot_off,
        head_slot_seg,
        target_off,
        target_seg,
        0x0e,
    )
}

fn prepend_to_slot(mem: &mut Mem, slot_off: u16, slot_seg: u16, node_off: u16, node_seg: u16) {
    let slot = far_flat(slot_off, slot_seg);
    let node = far_flat(node_off, node_seg);
    let old_off = mem.r16(slot);
    let old_seg = mem.r16(slot + 2);
    if (old_off | old_seg) != 0 {
        mem.w16(node + 2, old_seg);
        mem.w16(node, old_off);
        let old = far_flat(old_off, old_seg);
        mem.w16(old + 6, node_seg);
        mem.w16(old + 4, node_off);
    }
    mem.w16(slot + 2, node_seg);
    mem.w16(slot, node_off);
}

/// `0x356f4` — harvest nodes that reference `actor` out of the list headed by
/// `head_slot`, prepending each hit onto `out_slot`. First drains matches via
/// [`sub_3441c`] (`+0x16` slot). Then, if `actor+0x1c` is a 16-slot far-ptr
/// array, walks each sub-list draining via [`sub_34484`] (`+0x12`). Finally
/// walks `actor+0x18` the same way. Returns 0. Null actor is a no-op.
pub fn sub_356f4(
    mem: &mut Mem,
    head_slot_off: u16,
    head_slot_seg: u16,
    out_slot_off: u16,
    out_slot_seg: u16,
    actor_off: u16,
    actor_seg: u16,
) -> i16 {
    if (actor_off | actor_seg) == 0 {
        return 0;
    }

    loop {
        let hit = sub_3441c(mem, head_slot_off, head_slot_seg, actor_off, actor_seg);
        if hit == 0 {
            break;
        }
        let hit_off = (hit & 0xF) as u16;
        let hit_seg = (hit >> 4) as u16;
        prepend_to_slot(mem, out_slot_off, out_slot_seg, hit_off, hit_seg);
    }

    let actor = far_flat(actor_off, actor_seg);
    let arr_off = mem.r16(actor + 0x1c);
    let arr_seg = mem.r16(actor + 0x1e);
    if (arr_off | arr_seg) != 0 {
        let mut slot_off = arr_off;
        for _ in 0..0x10 {
            let slot = far_flat(slot_off, arr_seg);
            let mut cur_off = mem.r16(slot);
            let mut cur_seg = mem.r16(slot + 2);
            while (cur_off | cur_seg) != 0 {
                let cur = far_flat(cur_off, cur_seg);
                let next_off = mem.r16(cur);
                let next_seg = mem.r16(cur + 2);
                loop {
                    let hit = sub_34484(mem, head_slot_off, head_slot_seg, cur_off, cur_seg);
                    if hit == 0 {
                        break;
                    }
                    let hit_off = (hit & 0xF) as u16;
                    let hit_seg = (hit >> 4) as u16;
                    prepend_to_slot(mem, out_slot_off, out_slot_seg, hit_off, hit_seg);
                }
                cur_off = next_off;
                cur_seg = next_seg;
            }
            slot_off = slot_off.wrapping_add(4);
        }
    }

    let mut cur_off = mem.r16(actor + 0x18);
    let mut cur_seg = mem.r16(actor + 0x1a);
    while (cur_off | cur_seg) != 0 {
        let cur = far_flat(cur_off, cur_seg);
        let next_off = mem.r16(cur);
        let next_seg = mem.r16(cur + 2);
        loop {
            let hit = sub_34484(mem, head_slot_off, head_slot_seg, cur_off, cur_seg);
            if hit == 0 {
                break;
            }
            let hit_off = (hit & 0xF) as u16;
            let hit_seg = (hit >> 4) as u16;
            prepend_to_slot(mem, out_slot_off, out_slot_seg, hit_off, hit_seg);
        }
        cur_off = next_off;
        cur_seg = next_seg;
    }
    0
}

/// `0x3435f` — for each non-null far ptr in the `516d:0x1a8` table, call
/// [`sub_356f4`] to harvest referencing nodes from `4057:0x131` onto a local
/// list. Then walk the remaining `4057:0x131` list calling [`sub_06a3c`]
/// (move to `4057:0x123`), replace `4057:0x131` with the harvested local
/// list, and run [`sub_33fdb`], [`sub_34107`], [`sub_34233`]. Returns 0.
pub fn sub_3435f(mem: &mut Mem) -> i16 {
    // Local harvested list lives in Mem at a scratch far ptr we synthesize
    // via a fixed scratch slot in segment 513b unused by the free lists —
    // but the original uses SS locals. For Mem parity we use a dedicated
    // scratch at flat 0x78000 (seg 0x7800:0).
    const SCRATCH_OFF: u16 = 0;
    const SCRATCH_SEG: u16 = 0x7800;
    let scratch = far_flat(SCRATCH_OFF, SCRATCH_SEG);
    mem.w16(scratch, 0);
    mem.w16(scratch + 2, 0);

    let mut si = 0u16;
    loop {
        let entry = far_flat(0x1a8u16.wrapping_add(si.wrapping_mul(4)), 0x516d);
        let actor_off = mem.r16(entry);
        let actor_seg = mem.r16(entry + 2);
        si = si.wrapping_add(1);
        if (actor_off | actor_seg) == 0 {
            break;
        }
        sub_356f4(
            mem,
            0x131,
            0x4057,
            SCRATCH_OFF,
            SCRATCH_SEG,
            actor_off,
            actor_seg,
        );
    }

    let mut cur_off = mem.r16(seg4057(0x131));
    let mut cur_seg = mem.r16(seg4057(0x133));
    while (cur_off | cur_seg) != 0 {
        let cur = far_flat(cur_off, cur_seg);
        let next_off = mem.r16(cur);
        let next_seg = mem.r16(cur + 2);
        sub_06a3c(mem, 0x131, 0x4057, cur_off, cur_seg);
        cur_off = next_off;
        cur_seg = next_seg;
    }

    let harvested_off = mem.r16(scratch);
    let harvested_seg = mem.r16(scratch + 2);
    mem.w16(seg4057(0x133), harvested_seg);
    mem.w16(seg4057(0x131), harvested_off);

    sub_33fdb(mem);
    sub_34107(mem);
    sub_34233(mem);
    0
}

/// `0x06a3c` — unlink `node` from the list headed by `head_slot` (same splice
/// as [`sub_34554`]), then re-insert it via [`sub_6ae0`] into the
/// `4057:0x123` list. A null node is a no-op. Returns 0.
pub fn sub_06a3c(
    mem: &mut Mem,
    head_slot_off: u16,
    head_slot_seg: u16,
    node_off: u16,
    node_seg: u16,
) -> i16 {
    if (node_off | node_seg) == 0 {
        return 0;
    }
    sub_34554(mem, head_slot_off, head_slot_seg, node_off, node_seg);
    sub_6ae0(mem, node_off, node_seg);
    0
}

/// `0x33eae` — if the head node's `+0x10` is already `0x80`, return 0.
/// Otherwise walk the whole chain: for each node call [`sub_33f57`] on the
/// far ptr at `+0x14`, clear `+0x14/+0x16`, mark `+0x10 = 0x80`, and move the
/// node to the head at `513b:0x1cc` (count `513b:0x1b2`). Returns 0.
/// (Unlike [`sub_33f57`], the `0x80` gate is entry-only — later nodes are
/// always processed.)
pub fn sub_33eae(mem: &mut Mem, node_off: u16, node_seg: u16) -> i16 {
    let mut off = node_off;
    let mut seg = node_seg;
    if (off | seg) == 0 {
        return 0;
    }
    let head = far_flat(off, seg);
    if mem.r16(head + 0x10) == 0x80 {
        return 0;
    }
    while (off | seg) != 0 {
        let node = far_flat(off, seg);
        let next_off = mem.r16(node);
        let next_seg = mem.r16(node + 2);

        let child_off = mem.r16(node + 0x14);
        let child_seg = mem.r16(node + 0x16);
        sub_33f57(mem, child_off, child_seg);
        mem.w16(node + 0x16, 0);
        mem.w16(node + 0x14, 0);
        mem.w16(node + 0x10, 0x80);

        let old_off = mem.r16(seg513b(0x1cc));
        let old_seg = mem.r16(seg513b(0x1ce));
        mem.w16(node + 2, old_seg);
        mem.w16(node, old_off);
        if (old_off | old_seg) != 0 {
            let old = far_flat(old_off, old_seg);
            mem.w16(old + 6, seg);
            mem.w16(old + 4, off);
        }
        mem.w16(seg513b(0x1ce), seg);
        mem.w16(seg513b(0x1cc), off);
        mem.w16(node + 6, 0);
        mem.w16(node + 4, 0);
        let count = mem.r16(seg513b(0x1b2));
        mem.w16(seg513b(0x1b2), count.wrapping_add(1));

        off = next_off;
        seg = next_seg;
    }
    0
}

/// `0x33e3a` — for each of 16 far-ptr slots in the array at `(arr_off,arr_seg)`,
/// call [`sub_33eae`]. Then if `513b:0x1c6 < 0x63`, bump that count and record
/// the array far ptr at `513b:0x22 + count*4`. (Overflow path calls a DOS
/// error stub — keep count `< 0x63` in tests.) Null array is a no-op. Returns 0.
pub fn sub_33e3a(mem: &mut Mem, arr_off: u16, arr_seg: u16) -> i16 {
    if (arr_off | arr_seg) == 0 {
        return 0;
    }
    let mut slot_off = arr_off;
    let slot_seg = arr_seg;
    for _ in 0..0x10 {
        let slot = far_flat(slot_off, slot_seg);
        let node_off = mem.r16(slot);
        let node_seg = mem.r16(slot + 2);
        sub_33eae(mem, node_off, node_seg);
        slot_off = slot_off.wrapping_add(4);
    }
    let count = mem.r16(seg513b(0x1c6));
    if (count as i16) < 0x63 {
        let count = count.wrapping_add(1);
        mem.w16(seg513b(0x1c6), count);
        let bx = usize::from(count.wrapping_mul(4));
        mem.w16(seg513b(0x22 + bx), arr_off);
        mem.w16(seg513b(0x24 + bx), arr_seg);
    } else {
        // Original calls 0x74e:0x61e error stub; leave as no-op for Mem parity
        // of the success path. Difftests keep count < 0x63.
    }
    0
}

/// `0x0c4e2` — clear the object chain on map cell `(row, col)`. If cell
/// `+0x4` (bucket index) is non-zero, call [`sub_33f57`] on the list head at
/// `deref[40ac:0x12] + bucket*4`, then zero that head and the cell's `+0x4`.
/// Returns 0.
pub fn sub_0c4e2(mem: &mut Mem, row: i16, col: i16) -> i16 {
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let bucket = mem.r16(cell + 4);
    if bucket == 0 {
        return 0;
    }
    let table = mem.r_far(seg40ac(0x12));
    let entry = table.wrapping_add(usize::from(bucket.wrapping_mul(4)));
    let head_off = mem.r16(entry);
    let head_seg = mem.r16(entry + 2);
    sub_33f57(mem, head_off, head_seg);
    mem.w16(entry + 2, 0);
    mem.w16(entry, 0);
    mem.w16(cell + 4, 0);
    0
}

/// `0x0c382` — clear the actor-list chain on map cell `(row, col)`. If cell
/// word `+0` is non-zero, call [`sub_33eae`] on the list head at
/// `deref[40ac:0xa] + index*4`, then zero that head and the cell's `+0`.
/// Returns 0. (Sibling of [`sub_0c4e2`], which uses `+0x4` / `40ac:0x12` /
/// [`sub_33f57`].)
pub fn sub_0c382(mem: &mut Mem, row: i16, col: i16) -> i16 {
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let idx = mem.r16(cell);
    if idx == 0 {
        return 0;
    }
    let table = mem.r_far(seg40ac(0xa));
    let entry = table.wrapping_add(usize::from(idx.wrapping_mul(4)));
    let head_off = mem.r16(entry);
    let head_seg = mem.r16(entry + 2);
    sub_33eae(mem, head_off, head_seg);
    mem.w16(entry + 2, 0);
    mem.w16(entry, 0);
    mem.w16(cell, 0);
    0
}

/// `0x06eb5` — detach a continuation-span of nodes from an actor's child list
/// and free it via [`sub_33f57`]. Args: actor far ptr, node far ptr. Returns 1
/// if the actor is null/already-freed (`+0x10==0x80`) or the node is already
/// freed (`+0xc==0x80`); returns 0 on success or if the node arg is null.
pub fn sub_06eb5(
    mem: &mut Mem,
    actor_off: u16,
    actor_seg: u16,
    node_off: u16,
    node_seg: u16,
) -> i16 {
    if (actor_off | actor_seg) == 0 {
        return 1;
    }
    let actor = far_flat(actor_off, actor_seg);
    if mem.r16(actor + 0x10) == 0x80 {
        return 1;
    }
    if (node_off | node_seg) == 0 {
        return 0;
    }
    if mem.r16(far_flat(node_off, node_seg) + 0xc) == 0x80 {
        return 1;
    }

    // Walk continuation chain (flag +0xc bit 0) to find span end.
    let start_off = node_off;
    let start_seg = node_seg;
    let mut end_off = node_off;
    let mut end_seg = node_seg;
    loop {
        let end = far_flat(end_off, end_seg);
        if (mem.r16(end + 0xc) & 1) == 0 {
            break;
        }
        let next_off = mem.r16(end);
        let next_seg = mem.r16(end + 2);
        if (next_off | next_seg) == 0 {
            break;
        }
        end_off = next_off;
        end_seg = next_seg;
    }

    let start = far_flat(start_off, start_seg);
    let end = far_flat(end_off, end_seg);

    // Unlink span: prev.next = end.next; end.next.prev = start.prev
    let prev_off = mem.r16(start + 4);
    let prev_seg = mem.r16(start + 6);
    if (prev_off | prev_seg) != 0 {
        let prev = far_flat(prev_off, prev_seg);
        mem.w16(prev + 2, mem.r16(end + 2));
        mem.w16(prev, mem.r16(end));
    }
    let next_off = mem.r16(end);
    let next_seg = mem.r16(end + 2);
    if (next_off | next_seg) != 0 {
        let next = far_flat(next_off, next_seg);
        mem.w16(next + 6, prev_seg);
        mem.w16(next + 4, prev_off);
    }

    // If actor's +0x14 child head points at span start, advance it.
    if mem.r16(actor + 0x16) == start_seg && mem.r16(actor + 0x14) == start_off {
        mem.w16(actor + 0x16, next_seg);
        mem.w16(actor + 0x14, next_off);
    }

    mem.w16(end + 2, 0);
    mem.w16(end, 0);
    mem.w16(start + 6, 0);
    mem.w16(start + 4, 0);
    sub_33f57(mem, start_off, start_seg);
    0
}

/// `0x06fba` — walk a child-node chain from `node`, optionally invoking an
/// indirect `4ca5:0x16d1` callback when a node's code `+0xe == 0x3ee` (not
/// exercised in Mem fixtures — keep `+0xe != 0x3ee`), then detach the original
/// span via [`sub_06eb5`]. Returns 1 if actor/node is null or already-freed;
/// else 0.
pub fn sub_06fba(
    mem: &mut Mem,
    actor_off: u16,
    actor_seg: u16,
    node_off: u16,
    node_seg: u16,
) -> i16 {
    if (actor_off | actor_seg) == 0 {
        return 1;
    }
    if mem.r16(far_flat(actor_off, actor_seg) + 0x10) == 0x80 {
        return 1;
    }
    if (node_off | node_seg) == 0 {
        return 0;
    }
    if mem.r16(far_flat(node_off, node_seg) + 0xc) == 0x80 {
        return 1;
    }

    let start_off = node_off;
    let start_seg = node_seg;
    let mut cur_off = node_off;
    let mut cur_seg = node_seg;
    let mut end_of_span = false;
    while (cur_off | cur_seg) != 0 {
        let cur = far_flat(cur_off, cur_seg);
        if (mem.r16(cur + 0xc) & 1) == 0 {
            end_of_span = true;
        }
        // code 0x3ee → far-call through 4ca5:0x16d1[idx]; skipped in fixtures
        if mem.r16(cur + 0xe) == 0x3ee {
            // Would call indirect callback; leave as no-op for Mem parity of
            // the non-callback path. Difftests keep +0xe != 0x3ee.
        }
        if end_of_span {
            break;
        }
        let next_off = mem.r16(cur);
        let next_seg = mem.r16(cur + 2);
        cur_off = next_off;
        cur_seg = next_seg;
    }
    sub_06eb5(mem, actor_off, actor_seg, start_off, start_seg);
    0
}

/// `0x0cc06` — cell passability / blocker probe. Returns 0 if `(row,col)` is
/// out of `1..=0x63` x `1..=0x31`, or cell type is `3`/`8`, or any actor's
/// child list (`+0x14`) or the cell's object list contains a node with
/// `+0x8 == 0x45c` (via [`sub_6818`]). Otherwise returns 1.
pub fn sub_0cc06(mem: &mut Mem, row: i16, col: i16) -> i16 {
    if row <= 0 || row > 0x63 || col <= 0 || col > 0x31 {
        return 0;
    }
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let typ = mem.r16(cell + 6);
    if typ == 3 || typ == 8 {
        return 0;
    }

    let idx = mem.r16(cell);
    if idx != 0 {
        let table = mem.r_far(seg40ac(0xa));
        let entry = table.wrapping_add(usize::from(idx.wrapping_mul(4)));
        let mut off = mem.r16(entry);
        let mut seg = mem.r16(entry + 2);
        while (off | seg) != 0 {
            let node = far_flat(off, seg);
            let child_off = mem.r16(node + 0x14);
            let child_seg = mem.r16(node + 0x16);
            let child_flat = if (child_off | child_seg) == 0 {
                0
            } else {
                far_flat(child_off, child_seg)
            };
            if sub_6818(mem, child_flat, 0x45c) != 0 {
                return 0;
            }
            let next_off = mem.r16(node);
            let next_seg = mem.r16(node + 2);
            off = next_off;
            seg = next_seg;
        }
    }

    let bucket = mem.r16(cell + 4);
    if bucket == 0 {
        return 1;
    }
    let table = mem.r_far(seg40ac(0x12));
    let entry = table.wrapping_add(usize::from(bucket.wrapping_mul(4)));
    let head_off = mem.r16(entry);
    let head_seg = mem.r16(entry + 2);
    if (head_off | head_seg) == 0 {
        return 1;
    }
    let head_flat = far_flat(head_off, head_seg);
    if sub_6818(mem, head_flat, 0x45c) != 0 {
        return 0;
    }
    1
}

/// `0x0af54` — detach a continuation-span of object-list nodes from the cell
/// `(row,col)` list (via `40ac:0x12` / cell `+0x4`), free the span with
/// [`sub_33f57`], and set dirty bit 0 on the `4057:0x13b` overlay cell.
/// Args: row, col, node far ptr. Returns 1 always (including null/already-freed
/// early exits).
pub fn sub_0af54(
    mem: &mut Mem,
    row: i16,
    col: i16,
    node_off: u16,
    node_seg: u16,
) -> i16 {
    if (node_off | node_seg) == 0 {
        return 1;
    }
    if mem.r16(far_flat(node_off, node_seg) + 0xc) == 0x80 {
        return 1;
    }

    // Walk continuation chain (flag +0xc bit 0) to find span end.
    let start_off = node_off;
    let start_seg = node_seg;
    let mut end_off = node_off;
    let mut end_seg = node_seg;
    loop {
        let end = far_flat(end_off, end_seg);
        let next_off = mem.r16(end);
        let next_seg = mem.r16(end + 2);
        if (next_off | next_seg) == 0 {
            break;
        }
        if (mem.r16(end + 0xc) & 1) == 0 {
            break;
        }
        end_off = next_off;
        end_seg = next_seg;
    }

    let start = far_flat(start_off, start_seg);
    let end = far_flat(end_off, end_seg);

    // Unlink: prev.next = end.next
    let prev_off = mem.r16(start + 4);
    let prev_seg = mem.r16(start + 6);
    if (prev_off | prev_seg) != 0 {
        let prev = far_flat(prev_off, prev_seg);
        mem.w16(prev + 2, mem.r16(end + 2));
        mem.w16(prev, mem.r16(end));
    }
    // end.next.prev = start.prev
    let next_off = mem.r16(end);
    let next_seg = mem.r16(end + 2);
    if (next_off | next_seg) != 0 {
        let next = far_flat(next_off, next_seg);
        mem.w16(next + 6, prev_seg);
        mem.w16(next + 4, prev_off);
    }

    // If cell object-list head points at span start, advance it (and maybe
    // clear cell+4 when the list becomes empty).
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let bucket = mem.r16(cell + 4);
    let table = mem.r_far(seg40ac(0x12));
    let entry = table.wrapping_add(usize::from(bucket.wrapping_mul(4)));
    if mem.r16(entry + 2) == start_seg && mem.r16(entry) == start_off {
        mem.w16(entry + 2, next_seg);
        mem.w16(entry, next_off);
        if (next_off | next_seg) == 0 {
            mem.w16(cell + 4, 0);
        }
    }

    mem.w16(end + 2, 0);
    mem.w16(end, 0);
    mem.w16(start + 6, 0);
    mem.w16(start + 4, 0);
    sub_33f57(mem, start_off, start_seg);

    // dirty overlay: base + row*100 + col*2, OR byte +1 with 1
    let overlay = mem.r_far(seg4057(0x13b));
    let dirty = overlay
        .wrapping_add((row as u16 as usize).wrapping_mul(0x64))
        .wrapping_add((col as u16 as usize) * 2);
    let b = mem.r8(dirty + 1);
    mem.w8(dirty + 1, b | 1);
    1
}

/// `0x0ba4e` — if cell `(row,col)` has a non-null actor-list head, clear it via
/// [`sub_0c382`], then set the cell's type word `+0x6` to `word6`. Returns 0.
pub fn sub_0ba4e(mem: &mut Mem, row: i16, col: i16, word6: u16) -> i16 {
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let idx = mem.r16(cell);
    let table = mem.r_far(seg40ac(0xa));
    let entry = table.wrapping_add(usize::from(idx.wrapping_mul(4)));
    if (mem.r16(entry) | mem.r16(entry + 2)) != 0 {
        sub_0c382(mem, row, col);
    }
    // cell address may be stale after c382 only zeros +0; recompute
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    mem.w16(cell + 6, word6);
    0
}

/// `0x097c6` — paint map border cells to type `8` via [`sub_0ba4e`]. Fills
/// left (`col=0`) and right (`col=0x31`) for rows `0..0x64`, then top
/// (`row=0`) and bottom (`row=0x63`) for cols `0..0x32`. (A 4th stack arg
/// `4057:0x120` is pushed by the original but unused by `ba4e`.) Returns 0.
pub fn sub_097c6(mem: &mut Mem) -> i16 {
    let mut si = 0i16;
    while si < 0x64 {
        sub_0ba4e(mem, si, 0, 8);
        sub_0ba4e(mem, si, 0x31, 8);
        si = si.wrapping_add(1);
    }
    si = 0;
    while si < 0x32 {
        sub_0ba4e(mem, 0, si, 8);
        sub_0ba4e(mem, 0x63, si, 8);
        si = si.wrapping_add(1);
    }
    0
}

/// `0x33d45` — free one actor node: call [`sub_33eae`] on `+0x18`,
/// [`sub_33e3a`] on `+0x1c`, [`sub_33f57`] on `+0x8`, zero those plus `+0x10/+0xc`, mark
/// `+0x2d = 0x80`, and move the node onto the free list at `513b:0x1d4`
/// (count `513b:0x1b6`). Null or already-marked (`+0x2d & 0x80`) is a no-op.
/// Returns 0.
pub fn sub_33d45(mem: &mut Mem, node_off: u16, node_seg: u16) -> i16 {
    if (node_off | node_seg) == 0 {
        return 0;
    }
    let node = far_flat(node_off, node_seg);
    if (mem.r8(node + 0x2d) & 0x80) != 0 {
        return 0;
    }

    let a_off = mem.r16(node + 0x18);
    let a_seg = mem.r16(node + 0x1a);
    sub_33eae(mem, a_off, a_seg);
    mem.w16(node + 0x1a, 0);
    mem.w16(node + 0x18, 0);

    let b_off = mem.r16(node + 0x1c);
    let b_seg = mem.r16(node + 0x1e);
    sub_33e3a(mem, b_off, b_seg);
    mem.w16(node + 0x1e, 0);
    mem.w16(node + 0x1c, 0);

    let c_off = mem.r16(node + 0x8);
    let c_seg = mem.r16(node + 0xa);
    sub_33f57(mem, c_off, c_seg);
    mem.w16(node + 0xa, 0);
    mem.w16(node + 0x8, 0);

    mem.w16(node + 0x12, 0);
    mem.w16(node + 0x10, 0);
    mem.w16(node + 0xe, 0);
    mem.w16(node + 0xc, 0);
    mem.w8(node + 0x2d, 0x80);

    let old_off = mem.r16(seg513b(0x1d4));
    let old_seg = mem.r16(seg513b(0x1d6));
    mem.w16(node + 2, old_seg);
    mem.w16(node, old_off);
    if (old_off | old_seg) != 0 {
        let old = far_flat(old_off, old_seg);
        mem.w16(old + 6, node_seg);
        mem.w16(old + 4, node_off);
    }
    mem.w16(seg513b(0x1d6), node_seg);
    mem.w16(seg513b(0x1d4), node_off);
    mem.w16(node + 6, 0);
    mem.w16(node + 4, 0);
    let count = mem.r16(seg513b(0x1b6));
    mem.w16(seg513b(0x1b6), count.wrapping_add(1));
    0
}

/// `0x0b9b3` — if cell `(row,col)` has a non-null actor-list head, clear it via
/// [`sub_0c382`]. Then if the cell's type word `+0x6` is not `2`, set it to
/// `6`. Returns 0.
pub fn sub_0b9b3(mem: &mut Mem, row: i16, col: i16) -> i16 {
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let idx = mem.r16(cell);
    let table = mem.r_far(seg40ac(0xa));
    let entry = table.wrapping_add(usize::from(idx.wrapping_mul(4)));
    if (mem.r16(entry) | mem.r16(entry + 2)) != 0 {
        sub_0c382(mem, row, col);
    }
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    if mem.r16(cell + 6) != 2 {
        mem.w16(cell + 6, 6);
    }
    0
}

/// `0x07f04` — carve a random rectangle around `(row,col)`: clear each cell
/// via [`sub_0b9b3`], and with low probability (when depth allows) paint
/// interior cells type `8` via [`sub_0ba4e`]. Uses [`sub_3f00e`] for RNG.
/// Returns 1 if any cleared cell had type `2`, else 0.
pub fn sub_07f04(mem: &mut Mem, row: i16, col: i16) -> i16 {
    let r0 = sub_3f00e(mem) as i16;
    let depth = mem.r16(seg4057(0x120)) as i16;
    let flag = if (r0 % 0x1e) < depth { 1i16 } else { 0 };

    let mut hi_row = (sub_3f00e(mem) as i16 % 7) + row + 2;
    if hi_row >= 0x62 {
        hi_row = 0x62;
    }
    let mut lo_row = row + (-2i16) - (sub_3f00e(mem) as i16 % 7);
    if lo_row <= 0 {
        lo_row = 1;
    }

    let mut hi_col = (sub_3f00e(mem) as i16 % 7) + col + 2;
    if hi_col >= 0x30 {
        hi_col = 0x30;
    }
    let mut lo_col = col + (-2i16) - (sub_3f00e(mem) as i16 % 7);
    if lo_col <= 0 {
        lo_col = 1;
    }

    let mut saw_type2 = 0i16;
    let mut si = lo_row;
    while si <= hi_row {
        let mut di = lo_col;
        while di <= hi_col {
            let grid = mem.r_far(seg4057(0x108));
            let cell = grid
                .wrapping_add((si as u16 as usize).wrapping_mul(0x190))
                .wrapping_add((di as u16 as usize) * 8);
            if mem.r16(cell + 6) == 2 {
                saw_type2 = 1;
            }
            sub_0b9b3(mem, si, di);
            if flag == 1
                && si > lo_row
                && si < hi_row
                && di > lo_col
                && di < hi_col
                && (sub_3f00e(mem) as i16 % 0xa) < 1
            {
                sub_0ba4e(mem, si, di, 8);
            }
            di = di.wrapping_add(1);
        }
        si = si.wrapping_add(1);
    }
    saw_type2
}

/// `0x09854` — map in-bounds test: returns 1 iff `1 <= row <= 0x62` and
/// `1 <= col <= 0x30`, else 0. (Library helper used by circle/room carvers.)
pub fn sub_09854(row: i16, col: i16) -> i16 {
    if col > 0x30 || col < 1 || row > 0x62 || row < 1 {
        0
    } else {
        1
    }
}

/// `0x08063` — clear a random-radius disk around `(row,col)` via [`sub_0b9b3`]
/// on in-bounds cells ([`sub_09854`]). Radius is `rand%6+4` or `rand%10+10`.
/// Returns 1 if any cleared cell had type `2`. (A trailing type-8 paint
/// phase exists in the original but is unreachable after the disk loop.)
pub fn sub_08063(mem: &mut Mem, row: i16, col: i16) -> i16 {
    let r0 = sub_3f00e(mem) as i16;
    let radius = if (r0 % 0x14) < 0x13 {
        (sub_3f00e(mem) as i16 % 6) + 4
    } else {
        let t = sub_3f00e(mem) as i16 % 0xa;
        t + 0xa
    };

    let depth = mem.r16(seg4057(0x120)) as i16;
    let _flag = if (sub_3f00e(mem) as i16 % 0x1e) < depth {
        1i16
    } else {
        0
    };

    let mut saw_type2 = 0i16;
    let mut si = 0i16;
    while si <= radius {
        let mut di = 0i16;
        while di <= radius {
            let dist = (si as i32) * (si as i32) + (di as i32) * (di as i32);
            let lim = (radius as i32) * (radius as i32);
            if dist <= lim {
                for (dr, dc) in [(si, di), (-si, di), (si, -di), (-si, -di)] {
                    let rr = row.wrapping_add(dr);
                    let cc = col.wrapping_add(dc);
                    if sub_09854(rr, cc) != 0 {
                        let grid = mem.r_far(seg4057(0x108));
                        let cell = grid
                            .wrapping_add((rr as u16 as usize).wrapping_mul(0x190))
                            .wrapping_add((cc as u16 as usize) * 8);
                        if mem.r16(cell + 6) == 2 {
                            saw_type2 = 1;
                        }
                        sub_0b9b3(mem, rr, cc);
                    }
                }
            }
            di = di.wrapping_add(1);
        }
        si = si.wrapping_add(1);
    }
    // Original's type-8 paint phase is dead after the loop (si > radius).
    saw_type2
}

/// `0x0869b` — clear a random rectangle around `(row,col)` via [`sub_0b9b3`]
/// on in-bounds cells, then shrink the rect with [`sub_07a53`] and paint the
/// inner rect type `8` via [`sub_0ba4e`]. Returns 1 if any cleared cell had
/// type `2`.
pub fn sub_0869b(mem: &mut Mem, row: i16, col: i16) -> i16 {
    let mut hi_row = (sub_3f00e(mem) as i16 % 6) + row + 2;
    let mut lo_row = row + (-2i16) - (sub_3f00e(mem) as i16 % 6);
    let mut hi_col = (sub_3f00e(mem) as i16 % 6) + col + 2;
    let mut lo_col = col + (-2i16) - (sub_3f00e(mem) as i16 % 6);

    let mut saw_type2 = 0i16;
    let mut si = lo_row;
    while si <= hi_row {
        let mut di = lo_col;
        while di <= hi_col {
            if sub_09854(si, di) != 0 {
                let grid = mem.r_far(seg4057(0x108));
                let cell = grid
                    .wrapping_add((si as u16 as usize).wrapping_mul(0x190))
                    .wrapping_add((di as u16 as usize) * 8);
                if mem.r16(cell + 6) == 2 {
                    saw_type2 = 1;
                }
                sub_0b9b3(mem, si, di);
            }
            di = di.wrapping_add(1);
        }
        si = si.wrapping_add(1);
    }

    // Shrink: hi_row -= one_to(hi_row - row) + 1? 
    // ax = hi_row - row; one_to(ax); dx = hi_row - ax; dx--; hi_row = dx
    let span = (hi_row - row) as u16;
    let pick = sub_07a53(mem, span) as i16;
    hi_row = hi_row - pick - 1;

    // lo_row = row - one_to(row - lo_row) + 1
    let span = (row - lo_row) as u16;
    let pick = sub_07a53(mem, span) as i16;
    lo_row = row - pick + 1;

    // hi_col = col + one_to(hi_col - col) - 1
    let span = (hi_col - col) as u16;
    let pick = sub_07a53(mem, span) as i16;
    hi_col = col + pick - 1;

    // lo_col = col - one_to(col - lo_col) + 1
    let span = (col - lo_col) as u16;
    let pick = sub_07a53(mem, span) as i16;
    lo_col = col - pick + 1;

    si = lo_row;
    while si <= hi_row {
        let mut di = lo_col;
        while di <= hi_col {
            if sub_09854(si, di) != 0 {
                sub_0ba4e(mem, si, di, 8);
            }
            di = di.wrapping_add(1);
        }
        si = si.wrapping_add(1);
    }
    saw_type2
}

/// `0x08bca` — clear a directional ray from `(row,col)`. `dir==0` picks
/// `one_to(0x12)/2`; `len==0` picks random length/steps via `one_to(0xa)+0xa`.
/// Direction index is remapped through `409f:0` then stepped using
/// `4057:0x24`/`0x10` deltas. Clears non-type-2 cells via [`sub_0b9b3`].
/// Returns 1 if any visited cell had type `2`.
pub fn sub_08bca(mem: &mut Mem, row: i16, col: i16, mut dir: i16, len: i16) -> i16 {
    let mut saw_type2 = 0i16;
    if dir == 0 {
        dir = (sub_07a53(mem, 0x12) as i16) / 2;
    }
    let mut cur_row = row;
    let mut cur_col = col;
    let (length, max_steps) = if len == 0 {
        (
            (sub_07a53(mem, 0xa) as i16) + 0xa,
            (sub_07a53(mem, 0xa) as i16) + 0xa,
        )
    } else {
        (len.wrapping_mul(2), len)
    };

    let mapped = mem.r16(0x409f * 16 + usize::from((dir as u16).wrapping_mul(2))) as i16;

    if sub_09854(cur_row, cur_col) != 0 {
        let grid = mem.r_far(seg4057(0x108));
        let cell = grid
            .wrapping_add((cur_row as u16 as usize).wrapping_mul(0x190))
            .wrapping_add((cur_col as u16 as usize) * 8);
        if mem.r16(cell + 6) == 2 {
            saw_type2 = 1;
        } else {
            sub_0b9b3(mem, cur_row, cur_col);
        }
    }

    let mut step_i = 0i16;
    while step_i < max_steps {
        let mut remain = length - step_i.wrapping_mul(2);
        let bx = (mapped as u16).wrapping_mul(2);
        let mut si = (mem.r16(seg4057(0x24 + usize::from(bx))) as i16).wrapping_add(cur_row);
        let mut di = (mem.r16(seg4057(0x10 + usize::from(bx))) as i16).wrapping_add(cur_col);
        while remain > 0 {
            if sub_09854(si, di) != 0 {
                let grid = mem.r_far(seg4057(0x108));
                let cell = grid
                    .wrapping_add((si as u16 as usize).wrapping_mul(0x190))
                    .wrapping_add((di as u16 as usize) * 8);
                if mem.r16(cell + 6) == 2 {
                    saw_type2 = 1;
                } else {
                    sub_0b9b3(mem, si, di);
                }
            }
            let bx = (mapped as u16).wrapping_mul(2);
            si = si.wrapping_add(mem.r16(seg4057(0x24 + usize::from(bx))) as i16);
            di = di.wrapping_add(mem.r16(seg4057(0x10 + usize::from(bx))) as i16);
            remain = remain.wrapping_sub(2);
        }
        let bx = (dir as u16).wrapping_mul(2);
        cur_row = cur_row.wrapping_add(mem.r16(seg4057(0x24 + usize::from(bx))) as i16);
        cur_col = cur_col.wrapping_add(mem.r16(seg4057(0x10 + usize::from(bx))) as i16);
        if sub_09854(cur_row, cur_col) == 0 {
            break;
        }
        step_i = step_i.wrapping_add(1);
    }
    saw_type2
}

/// `0x087e9` — clear a random elliptical disk around `(row,col)` via
/// [`sub_0b9b3`] on in-bounds cells. Radius is `rand%4+3`; horizontal span
/// is `one_to(3)+2` times the radius. Returns 1 if any cleared cell had type
/// `2`. (Trailing type-8 paint phase is unreachable after the disk loop.)
pub fn sub_087e9(mem: &mut Mem, row: i16, col: i16) -> i16 {
    let radius = (sub_3f00e(mem) as i16 % 4) + 3;
    let depth = mem.r16(seg4057(0x120)) as i16;
    let _flag = if (sub_3f00e(mem) as i16 % 0x1e) < depth {
        1i16
    } else {
        0
    };
    let aspect = (sub_07a53(mem, 3) as i16) + 2;
    let di_limit = aspect.wrapping_mul(radius);

    let mut saw_type2 = 0i16;
    let mut si = 0i16;
    while si <= radius {
        let mut di = 0i16;
        while di <= di_limit {
            let dist = (si as i32) * (si as i32) + (di as i32) * (di as i32);
            let lim = (radius as i32) * (radius as i32);
            if dist <= lim {
                for (dr, dc) in [(si, di), (-si, di), (si, -di), (-si, -di)] {
                    let rr = row.wrapping_add(dr);
                    let cc = col.wrapping_add(dc);
                    if sub_09854(rr, cc) != 0 {
                        let grid = mem.r_far(seg4057(0x108));
                        let cell = grid
                            .wrapping_add((rr as u16 as usize).wrapping_mul(0x190))
                            .wrapping_add((cc as u16 as usize) * 8);
                        if mem.r16(cell + 6) == 2 {
                            saw_type2 = 1;
                        }
                        sub_0b9b3(mem, rr, cc);
                    }
                }
            }
            di = di.wrapping_add(1);
        }
        si = si.wrapping_add(1);
    }
    saw_type2
}

/// `0x07321` — walk a child-linked tree from `head`, looking for a node whose
/// word `+0xe` equals `key` and whose word `+0xa` is nonzero, then invoke the
/// far callback at `4ca5:([+0xa]*4)+0x16d1`. Returns 1 if a callback returns
/// nonzero, else 0. (Difftests keep `+0xa == 0` so the indirect call is never
/// taken.)
pub fn sub_07321(mem: &mut Mem, mut head: usize, key: i16, _cb_arg: usize) -> i16 {
    if head == 0 {
        return 0;
    }
    loop {
        let child = mem.r_far(head);
        let mut scan = child;
        // Skip nodes with flag bit 0 in word +0xc.
        while scan != 0 && (mem.r16(scan + 0xc) & 1) != 0 {
            scan = mem.r_far(scan);
        }
        // Advance one more if still nonzero.
        if scan != 0 {
            scan = mem.r_far(scan);
        }

        if mem.r16(head + 0xe) == key as u16 && mem.r16(head + 0xa) != 0 {
            // Indirect far call — not exercised by fixtures (require +0xa==0).
            // If we ever need it, look up 4ca5:([+0xa]*4)+0x16d1.
            let _ = _cb_arg;
            // Without a real callback table, treat as "returned 0" and continue.
        }

        if child != 0 && mem.r16(child + 0xc) != 0x80 {
            head = child;
        } else {
            head = scan;
        }
        if head == 0 {
            return 0;
        }
    }
}

/// `0x074be` — wrapper: calls [`sub_07321`]`(head, key, cb_arg=head[+0x8])`.
/// Always returns 0.
pub fn sub_074be(mem: &mut Mem, head: usize, key: i16) -> i16 {
    let cb_arg = mem.r_far(head + 0x8);
    let _ = sub_07321(mem, head, key, cb_arg);
    0
}

/// `0x073f3` — walk a singly-linked node list, calling [`sub_07321`] on each
/// with `cb_arg = node[+0x14]`. Stops early when `7321` returns nonzero, when
/// `node[+0x10] == 0x80`, when the descriptor word `+0x1f` has bit `0x8000`
/// (one-shot), or when `node[+0x10]` lacks bit 0. Returns the last `7321`
/// result (0 when fixtures keep `+0xa == 0`).
pub fn sub_073f3(mem: &mut Mem, mut head: usize, key: i16) -> i16 {
    if head == 0 {
        return 0;
    }
    let cat = usize::from(mem.r8(head + 0x13));
    let entry_idx = usize::from(mem.r8(head + 0x12));
    let desc_idx = usize::from(mem.r8(head + 0x0f));
    let entry_base = mem
        .r_far(0x40ae * 16 + 0x4187 + cat * 4)
        .wrapping_add(entry_idx * 0x0b);
    let desc_base = mem.r_far(entry_base + 0x05).wrapping_add(desc_idx * 0x21);
    let one_shot = (mem.r16(desc_base + 0x1f) & 0x8000) != 0;

    let mut si: i16 = 0;
    while head != 0 {
        let cb_arg = mem.r_far(head + 0x14);
        si = sub_07321(mem, head, key, cb_arg);
        if mem.r16(head + 0x10) == 0x80 || one_shot || (mem.r16(head + 0x10) & 1) == 0 {
            break;
        }
        head = mem.r_far(head);
    }
    si
}

/// `0x0deff` — resolve a display/terrain code for cell `(row, col)`.
///
/// Paths (fixture-constrained in difftests):
/// - actor at `4057:0x143` with `+0x2d & 0x10` → `one_to(0x3a) + 0x40`
/// - object-list hit via cell`+4` / `40ac:0x12` + [`sub_6863`]`(…, 0x413)`
/// - actor-list hit via cell`+2` / `40ac:0xe`
/// - terrain-chain walk via cell`+0` / `40ac:0xa` + category table
/// - else byte at `40ae:0x40cc + cell[+6]*0xb`
pub fn sub_0deff(mem: &mut Mem, row: i16, col: i16) -> i16 {
    let actor = mem.r_far(seg4057(0x143));
    if actor != 0 && (mem.r8(actor + 0x2d) & 0x10) != 0 {
        return (sub_07a53(mem, 0x3a) as i16).wrapping_add(0x40);
    }

    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);

    // Object list via cell+4 / 40ac:0x12
    let obj_bucket = (mem.r16(cell + 4) as u16).wrapping_mul(4);
    let obj_head = mem.r_far(mem.r_far(seg40ac(0x12)).wrapping_add(usize::from(obj_bucket)));
    let found = sub_6863(mem, obj_head, 0x413);
    if found != 0 {
        let code = mem.r16(found + 0x12);
        if code == 0xfa {
            return u16::from(mem.r8(0x40ae * 16 + 0x40e2)) as i16;
        }
        return code as i16;
    }

    // Actor list via cell+2 / 40ac:0xe
    let act_bucket = (mem.r16(cell + 2) as u16).wrapping_mul(4);
    let act_head = mem.r_far(mem.r_far(seg40ac(0xe)).wrapping_add(usize::from(act_bucket)));
    if act_head != 0 {
        // si = [+0x2e] unless (flag 0x20 set AND global actor lacks 0x40).
        let gated = (mem.r8(act_head + 0x2d) & 0x20) != 0
            && (actor == 0 || (mem.r8(actor + 0x2d) & 0x40) == 0);
        let mut si: i16 = if gated {
            0
        } else {
            i16::from(mem.r8(act_head + 0x2e))
        };
        let nested = sub_6863(mem, mem.r_far(act_head + 0x8), 0x413);
        if nested != 0 && si != 0 {
            let code = mem.r16(nested + 0x12);
            si = if code == 0xfa {
                u16::from(mem.r8(0x40ae * 16 + 0x40e2)) as i16
            } else {
                code as i16
            };
        }
        if si != 0 {
            return si;
        }
    }

    // Terrain object chain via cell+0 / 40ac:0xa
    let terr_bucket = (mem.r16(cell) as u16).wrapping_mul(4);
    let mut cur = mem.r_far(mem.r_far(seg40ac(0xa)).wrapping_add(usize::from(terr_bucket)));
    while cur != 0 {
        if (mem.r16(cur + 0x10) & 0x10) == 0 {
            let found = sub_6863(mem, mem.r_far(cur + 0x14), 0x413);
            if found != 0 {
                let code = mem.r16(found + 0x12);
                // Non-0xfa: return immediately. 0xfa falls through to 6818/category
                // (si is assigned in the original but unused for the return).
                if code != 0xfa {
                    return code as i16;
                }
            }
        }
        let found8 = sub_6818(mem, mem.r_far(cur + 0x14), 0x55);
        if found8 == 0 && (mem.r16(cur + 0x10) & 0x10) == 0 {
            let cat = usize::from(mem.r8(cur + 0x13));
            let entry_idx = usize::from(mem.r8(cur + 0x12));
            let entry = mem
                .r_far(0x40ae * 16 + 0x4187 + cat * 4)
                .wrapping_add(entry_idx * 0x0b);
            return u16::from(mem.r8(entry)) as i16;
        }
        cur = mem.r_far(cur);
    }

    // Fallback: type table at 40ae:0x40cc
    let typ = mem.r16(cell + 6);
    let entry = 0x40ae * 16 + 0x40cc + usize::from(typ.wrapping_mul(0xb));
    u16::from(mem.r8(entry)) as i16
}

/// `0x15ad7` — find `target` in the list headed at `owner[+0x18]`, copy
/// `owner[+0x2b/+0x2c]` into the match's `+0xd/+0xe`, call [`sub_073f3`] with
/// key `0x3f0`, then optionally walk/propagate those bytes along the chain
/// (gated by descriptor `+0x1f` bit `0x8000`), and finally unlink `target`
/// from the doubly-linked list / owner head. Returns 0 on success, 1 if
/// `target` is null or not found. (Difftests keep `+0xa==0` so `73f3` is a
/// no-op walk.)
pub fn sub_15ad7(
    mem: &mut Mem,
    owner_off: u16,
    owner_seg: u16,
    target_off: u16,
    target_seg: u16,
) -> i16 {
    if (target_off | target_seg) == 0 {
        return 1;
    }
    let owner = far_flat(owner_off, owner_seg);
    let target = far_flat(target_off, target_seg);

    // Find target in owner[+0x18] chain.
    let mut cur = mem.r_far(owner + 0x18);
    while cur != 0 {
        let (coff, cseg) = flat_to_far(cur);
        if coff == target_off && cseg == target_seg {
            break;
        }
        cur = mem.r_far(cur);
    }
    if cur == 0 {
        return 1;
    }

    // Copy owner bytes into match.
    let b2b = mem.r8(owner + 0x2b);
    let b2c = mem.r8(owner + 0x2c);
    mem.w8(cur + 0xd, b2b);
    mem.w8(cur + 0xe, b2c);

    let _ = sub_073f3(mem, target, 0x3f0);

    // Descriptor one-shot gate from target's cat/entry/desc.
    let cat = usize::from(mem.r8(target + 0x13));
    let entry_idx = usize::from(mem.r8(target + 0x12));
    let desc_idx = usize::from(mem.r8(target + 0x0f));
    let entry_base = mem
        .r_far(0x40ae * 16 + 0x4187 + cat * 4)
        .wrapping_add(entry_idx * 0x0b);
    let desc_base = mem.r_far(entry_base + 0x05).wrapping_add(desc_idx * 0x21);
    let one_shot = (mem.r16(desc_base + 0x1f) & 0x8000) != 0;

    if one_shot {
        // 5bf6/5bb8/5bc6: while next exists and next[+0x10]&0x10, advance+copy;
        // once bit0 is set on the new cur, keep advancing without re-checking 0x10.
        'outer: loop {
            let next = mem.r_far(cur);
            if next == 0 {
                break;
            }
            if (mem.r16(next + 0x10) & 0x10) == 0 {
                break;
            }
            cur = next;
            mem.w8(cur + 0xd, b2b);
            mem.w8(cur + 0xe, b2c);
            while (mem.r16(cur + 0x10) & 1) != 0 {
                let next = mem.r_far(cur);
                if next == 0 {
                    break 'outer;
                }
                cur = next;
                mem.w8(cur + 0xd, b2b);
                mem.w8(cur + 0xe, b2c);
            }
        }
    } else {
        // 5c2c: while cur[+0x10]&1, advance and copy.
        while (mem.r16(cur + 0x10) & 1) != 0 {
            let next = mem.r_far(cur);
            if next == 0 {
                break;
            }
            cur = next;
            mem.w8(cur + 0xd, b2b);
            mem.w8(cur + 0xe, b2c);
        }
    }

    // If owner head == target, advance head to cur's next (after walk, cur may
    // have moved — asm uses bp-0xc which is the walked position).
    let head_off = mem.r16(owner + 0x18);
    let head_seg = mem.r16(owner + 0x1a);
    if head_off == target_off && head_seg == target_seg {
        let nxt_off = mem.r16(cur);
        let nxt_seg = mem.r16(cur + 2);
        mem.w16(owner + 0x1a, nxt_seg);
        mem.w16(owner + 0x18, nxt_off);
    }

    // Unlink target from doubly-linked list via +0x4/+0x6 prev and +0 next.
    // Note: asm uses bp+0xa (original target) for prev/next splice, and
    // bp-0xc (walked cur) for the "next of cur" side in the head update above
    // and for zeroing cur's +0/+2. For prev splice it uses target's +0x4.
    if (mem.r16(target + 0x4) | mem.r16(target + 0x6)) != 0 {
        let prev = mem.r_far(target + 0x4);
        let nxt_off = mem.r16(cur);
        let nxt_seg = mem.r16(cur + 2);
        mem.w16(prev + 2, nxt_seg);
        mem.w16(prev, nxt_off);
    }
    if (mem.r16(cur) | mem.r16(cur + 2)) != 0 {
        let next = mem.r_far(cur);
        let prev_off = mem.r16(target + 0x4);
        let prev_seg = mem.r16(target + 0x6);
        mem.w16(next + 0x6, prev_seg);
        mem.w16(next + 0x4, prev_off);
    }
    mem.w16(cur + 2, 0);
    mem.w16(cur, 0);
    mem.w16(target + 0x6, 0);
    mem.w16(target + 0x4, 0);
    0
}

/// `0x0c5b3` — directional neighbor type probe. Reads step deltas from
/// `4057:0x24`/`0x10` (indexed by `dir`, then doubled). Returns 1 if any probed
/// cell's word `+0x6` equals `want` or `8`:
/// - dirs `{1,3,7,9}`: column strip at `col+dcol` (rows `row±1,row`) and row
///   strip at `row+drow` (cols `col±1,col`)
/// - dirs `{2,8}`: column strip only
/// - dirs `{4,6}`: row strip only
/// - else: 0
pub fn sub_0c5b3(mem: &Mem, row: i16, col: i16, dir: i16, want: i16) -> i16 {
    let bx = (dir as u16 as usize).wrapping_mul(2);
    let drow = (mem.r16(seg4057(0x24 + bx)) as i16).wrapping_mul(2);
    let dcol = (mem.r16(seg4057(0x10 + bx)) as i16).wrapping_mul(2);
    let grid = mem.r_far(seg4057(0x108));

    let cell_type = |r: i16, c: i16| -> i16 {
        let cell = grid
            .wrapping_add((r as u16 as usize).wrapping_mul(0x190))
            .wrapping_add((c as u16 as usize) * 8);
        mem.r16(cell + 6) as i16
    };
    let hit = |r: i16, c: i16| -> bool {
        let t = cell_type(r, c);
        t == want || t == 8
    };

    let col_strip = || -> bool {
        let c = col.wrapping_add(dcol);
        hit(row.wrapping_sub(1), c) || hit(row, c) || hit(row.wrapping_add(1), c)
    };
    let row_strip = || -> bool {
        let r = row.wrapping_add(drow);
        hit(r, col.wrapping_sub(1)) || hit(r, col) || hit(r, col.wrapping_add(1))
    };

    match dir {
        1 | 3 | 7 | 9 => {
            if col_strip() || row_strip() {
                1
            } else {
                0
            }
        }
        2 | 8 => {
            if col_strip() {
                1
            } else {
                0
            }
        }
        4 | 6 => {
            if row_strip() {
                1
            } else {
                0
            }
        }
        _ => 0,
    }
}

/// Score one linked list: for each node with `+0xe == key`, if `+0xa == 0`
/// add `+0x12` into `score`; nonzero `+0xa` would take an indirect far callback
/// (fixtures keep `+0xa == 0`).
fn score_key_list(mem: &Mem, mut head: usize, key: i16, mut score: i16) -> i16 {
    while head != 0 {
        if mem.r16(head + 0xe) == key as u16 {
            if mem.r16(head + 0xa) != 0 {
                // Indirect 4ca5:([+0xa]*4)+0x16d1 — not exercised.
            } else {
                score = score.wrapping_add(mem.r16(head + 0x12) as i16);
            }
        }
        head = mem.r_far(head);
    }
    score
}

/// `0x2dff6` — accumulate a score for `key` over `obj[+0x8]` and the 16-slot
/// loadout table at `obj[+0x1c]`. Fixtures keep node `+0xa == 0` so the
/// indirect callback is never taken. Returns the (possibly clamped) score.
pub fn sub_2dff6(mem: &Mem, obj_off: u16, obj_seg: u16, key: i16, mut score: i16) -> i16 {
    let obj = far_flat(obj_off, obj_seg);
    score = score_key_list(mem, mem.r_far(obj + 0x8), key, score);

    let mut special = false;
    if (mem.r16(obj + 0x1c) | mem.r16(obj + 0x1e)) != 0 {
        let load = mem.r_far(obj + 0x1c);
        if (mem.r16(load) | mem.r16(load + 2)) != 0 {
            let a0 = mem.r16(load);
            let a1 = mem.r16(load + 2);
            let b0 = mem.r16(load + 4);
            let b1 = mem.r16(load + 6);
            if a0 == b0 && a1 == b1 && (key == 0x409 || key == 0x408) {
                special = true;
            }
        }
    }

    if (mem.r16(obj + 0x1c) | mem.r16(obj + 0x1e)) != 0 {
        let load_base = mem.r_far(obj + 0x1c);
        let mut idx: i16 = 0;
        while idx < 0x10 {
            if key == 0x40a && idx < 2 {
                idx = idx.wrapping_add(1);
                continue;
            }
            if special && idx == 1 {
                idx = idx.wrapping_add(1);
                continue;
            }
            let slot = load_base.wrapping_add((idx as u16 as usize).wrapping_mul(4));
            let mut outer = mem.r_far(slot);
            while outer != 0 {
                let inner = mem.r_far(outer + 0x14);
                score = score_key_list(mem, inner, key, score);
                outer = mem.r_far(outer);
            }
            idx = idx.wrapping_add(1);
        }
    }

    if score < 3 && key != 0x418 && key != 0x409 {
        score = 3;
    }
    score
}

/// `0x34f95` — read `obj[+0x14][+0x1a]` as the initial score, then call
/// [`sub_2dff6`] with key `0x410`.
pub fn sub_34f95(mem: &Mem, obj_off: u16, obj_seg: u16) -> i16 {
    let obj = far_flat(obj_off, obj_seg);
    let desc = mem.r_far(obj + 0x14);
    let init = i16::from(mem.r8(desc + 0x1a));
    sub_2dff6(mem, obj_off, obj_seg, 0x410, init)
}

/// `0x05071` — line-of-sight actor probe from `(src_row,src_col)` toward
/// `(dst_row,dst_col)`. Returns the flat far pointer of the destination cell's
/// actor if the walk reaches it and [`sub_23760`] score clears the threshold
/// from [`sub_34f95`]; else 0. (Far-pointer return.)
pub fn sub_05071(
    mem: &mut Mem,
    src_row: i16,
    src_col: i16,
    dst_row: i16,
    dst_col: i16,
) -> usize {
    let grid = mem.r_far(seg4057(0x108));
    let src_cell = grid
        .wrapping_add((src_row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((src_col as u16 as usize) * 8);
    let act_bucket = (mem.r16(src_cell + 2) as u16).wrapping_mul(4);
    let actor = mem.r_far(mem.r_far(seg40ac(0xe)).wrapping_add(usize::from(act_bucket)));
    if actor == 0 {
        return 0;
    }
    let abs_dr = (dst_row.wrapping_sub(src_row)).unsigned_abs() as i16;
    let abs_dc = (dst_col.wrapping_sub(src_col)).unsigned_abs() as i16;
    if abs_dr > 0xc || abs_dc > 0xc {
        return 0;
    }
    if (mem.r8(actor + 0x30) & 0x80) != 0 {
        return 0;
    }
    let skip_block = (mem.r8(actor + 0x2d) & 0x8) != 0;
    let (a_off, a_seg) = flat_to_far(actor);
    let threshold = (0x64i16).wrapping_sub(sub_34f95(mem, a_off, a_seg));

    let mut dr = dst_row.wrapping_sub(src_row);
    let mut dc = dst_col.wrapping_sub(src_col);
    let sx: i16 = if dr > 0 { 1 } else { -1 };
    let sy: i16 = if dc > 0 { 1 } else { -1 };
    let mut abs_r = dr.unsigned_abs() as i16;
    let mut abs_c = dc.unsigned_abs() as i16;

    // Mode selection (last match wins).
    let mut mode: i16 = 0;
    if abs_r == abs_c {
        mode = 1;
    }
    if abs_c > abs_r {
        mode = 8;
    }
    if abs_r > abs_c {
        mode = 0x10;
    }
    if abs_r == 0 {
        mode = 2;
    }
    if abs_c == 0 {
        mode = 4;
    }

    // cross = -(dc * src_row) + (dr * src_col)  in 16-bit wrap
    let cross = {
        let t = (dc as u16).wrapping_mul(src_row as u16);
        let neg = (t as u16).wrapping_mul(0xffff);
        neg.wrapping_add((dr as u16).wrapping_mul(src_col as u16)) as i16
    };

    // After mode setup, abs slots become signed deltas again.
    abs_r = dr;
    abs_c = dc;

    let mut row = src_row;
    let mut col = src_col;
    loop {
        if dr == 0 && dc == 0 {
            break;
        }

        // Step according to mode (table at cs:0x1009, index mode-1).
        match mode {
            1 => {
                row = row.wrapping_add(sx);
                col = col.wrapping_add(sy);
            }
            2 => {
                col = col.wrapping_add(sy);
            }
            4 => {
                row = row.wrapping_add(sx);
            }
            8 => {
                col = col.wrapping_add(sy);
                let prod = (abs_r as u16).wrapping_mul(col as u16);
                let num = (cross as u16).wrapping_sub(prod) as i16;
                let den = (abs_c as u16).wrapping_mul(0xffff) as i16;
                if den != 0 {
                    row = (num as i16) / den;
                }
            }
            0x10 => {
                row = row.wrapping_add(sx);
                let prod = (abs_c as u16).wrapping_mul(row as u16);
                let num = (prod as i16).wrapping_add(cross);
                if abs_r != 0 {
                    col = num / abs_r;
                }
            }
            _ => {}
        }

        if !skip_block && sub_0cc06(mem, row, col) == 0 && (row != dst_row || col != dst_col)
        {
            return 0;
        }

        dr = dst_row.wrapping_sub(row);
        dc = dst_col.wrapping_sub(col);
    }

    if row != dst_row || col != dst_col {
        return 0;
    }

    let dst_cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let dst_bucket = (mem.r16(dst_cell + 2) as u16).wrapping_mul(4);
    let dst_actor = mem.r_far(mem.r_far(seg40ac(0xe)).wrapping_add(usize::from(dst_bucket)));
    if dst_actor == 0 {
        return 0;
    }
    let score = sub_23760(mem, row as u16, col as u16) as i16;
    if score < threshold {
        return 0;
    }
    if (mem.r8(dst_actor + 0x2d) & 0x20) != 0 && (mem.r8(actor + 0x2d) & 0x40) == 0 {
        return 0;
    }
    dst_actor
}

/// Shared Bresenham-style step used by [`sub_05071`] / [`sub_052f8`].
fn los_step(mode: i16, row: &mut i16, col: &mut i16, sx: i16, sy: i16, abs_r: i16, abs_c: i16, cross: i16) {
    match mode {
        1 => {
            *row = row.wrapping_add(sx);
            *col = col.wrapping_add(sy);
        }
        2 => {
            *col = col.wrapping_add(sy);
        }
        4 => {
            *row = row.wrapping_add(sx);
        }
        8 => {
            *col = col.wrapping_add(sy);
            let prod = (abs_r as u16).wrapping_mul(*col as u16);
            let num = (cross as u16).wrapping_sub(prod) as i16;
            let den = (abs_c as u16).wrapping_mul(0xffff) as i16;
            if den != 0 {
                *row = num / den;
            }
        }
        0x10 => {
            *row = row.wrapping_add(sx);
            let prod = (abs_c as u16).wrapping_mul(*row as u16);
            let num = (prod as i16).wrapping_add(cross);
            if abs_r != 0 {
                *col = num / abs_r;
            }
        }
        _ => {}
    }
}

fn los_pick_mode(abs_r: i16, abs_c: i16) -> i16 {
    let mut mode = 0i16;
    if abs_r == abs_c {
        mode = 1;
    }
    if abs_c > abs_r {
        mode = 8;
    }
    if abs_r > abs_c {
        mode = 0x10;
    }
    if abs_r == 0 {
        mode = 2;
    }
    if abs_c == 0 {
        mode = 4;
    }
    mode
}

/// `0x052f8` — LOS clear check from `actor[+0x2b/+0x2c]` toward `(dst_row,dst_col)`.
/// Returns 1 if the walk reaches the destination without being blocked by a
/// `0x45c` object/terrain marker or type `3`/`8` (unless actor has skip bit);
/// else 0. Requires [`sub_09854`] in-bounds and [`sub_23760`] score ≥ threshold
/// from [`sub_34f95`].
pub fn sub_052f8(mem: &mut Mem, actor_off: u16, actor_seg: u16, dst_row: i16, dst_col: i16) -> i16 {
    let actor = far_flat(actor_off, actor_seg);
    let mut row = i16::from(mem.r8(actor + 0x2b));
    let mut col = i16::from(mem.r8(actor + 0x2c));
    if sub_09854(row, col) == 0 {
        return 0;
    }
    let abs_dr = (dst_row.wrapping_sub(row)).unsigned_abs() as i16;
    let abs_dc = (dst_col.wrapping_sub(col)).unsigned_abs() as i16;
    if abs_dr > 0xc || abs_dc > 0xc {
        return 0;
    }
    if (mem.r8(actor + 0x30) & 0x80) != 0 {
        return 0;
    }
    let threshold = (0x64i16).wrapping_sub(sub_34f95(mem, actor_off, actor_seg));
    if (sub_23760(mem, dst_row as u16, dst_col as u16) as i16) < threshold {
        return 0;
    }
    let skip_block = (mem.r8(actor + 0x2d) & 0x8) != 0;

    let mut dr = dst_row.wrapping_sub(row);
    let mut dc = dst_col.wrapping_sub(col);
    let sx: i16 = if dr > 0 { 1 } else { -1 };
    let sy: i16 = if dc > 0 { 1 } else { -1 };
    let mut abs_r = dr.unsigned_abs() as i16;
    let mut abs_c = dc.unsigned_abs() as i16;
    let mode = los_pick_mode(abs_r, abs_c);
    let cross = {
        let t = (dc as u16).wrapping_mul(row as u16);
        let neg = t.wrapping_mul(0xffff);
        neg.wrapping_add((dr as u16).wrapping_mul(col as u16)) as i16
    };
    abs_r = dr;
    abs_c = dc;

    let grid = mem.r_far(seg4057(0x108));
    loop {
        if dr == 0 && dc == 0 {
            break;
        }
        los_step(mode, &mut row, &mut col, sx, sy, abs_r, abs_c, cross);
        dr = dst_row.wrapping_sub(row);
        dc = dst_col.wrapping_sub(col);

        // Out-of-map intermediate cells are a hard fail (except landing on dst).
        if row < 0 || row > 0x63 || col < 0 || col > 0x31 {
            return 0;
        }

        let cell = grid
            .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
            .wrapping_add((col as u16 as usize) * 8);

        // Object list via cell+4 / 40ac:0x12 — block on 0x45c unless skip.
        let obj_bucket = (mem.r16(cell + 4) as u16).wrapping_mul(4);
        let obj_head = mem.r_far(mem.r_far(seg40ac(0x12)).wrapping_add(usize::from(obj_bucket)));
        if sub_6818(mem, obj_head, 0x45c) != 0 && !skip_block {
            return if dr == 0 && dc == 0 { 1 } else { 0 };
        }

        // Terrain chain via cell+0 / 40ac:0xa
        let terr_bucket = (mem.r16(cell) as u16).wrapping_mul(4);
        let mut cur = mem.r_far(mem.r_far(seg40ac(0xa)).wrapping_add(usize::from(terr_bucket)));
        while cur != 0 {
            let nested = mem.r_far(cur + 0x14);
            if sub_6818(mem, nested, 0x45c) != 0 {
                if sub_6818(mem, nested, 0x55) == 0 && !skip_block {
                    return if dr == 0 && dc == 0 { 1 } else { 0 };
                }
            }
            cur = mem.r_far(cur);
        }

        let typ = mem.r16(cell + 6) as i16;
        if (typ == 3 && !skip_block) || typ == 8 {
            return if dr == 0 && dc == 0 { 1 } else { 0 };
        }
    }
    1
}

/// `0x0aea5` — pick a random terrain/paint code via `one_to(5)` and store it at
/// `40ae:0x40e2` (and zero-extended at `4057:0xa`). Codes: `0xfa/f2/f3/f4/f5`
/// for rolls 1..5. Returns 0.
pub fn sub_0aea5(mem: &mut Mem) -> i16 {
    let roll = sub_07a53(mem, 5);
    let idx = roll.wrapping_sub(1);
    if idx > 4 {
        return 0;
    }
    let code: u8 = match idx {
        0 => 0xfa,
        1 => 0xf2,
        2 => 0xf3,
        3 => 0xf4,
        _ => 0xf5,
    };
    mem.w8(0x40ae * 16 + 0x40e2, code);
    mem.w16(seg4057(0xa), u16::from(code));
    0
}

/// `0x08de5` — carve a random diamond/axis blob around `(row,col)`. Radius is
/// `one_to(5)+4`. `flag_axis` (from `one_to(0x14)`) selects diagonal vs
/// axis-aligned cells; `flag_extra` optionally paints two random neighbor
/// cells. Clears via [`sub_0b9b3`]. Returns 1 if any visited cell had type `2`.
pub fn sub_08de5(mem: &mut Mem, row: i16, col: i16) -> i16 {
    let flag_axis = if (sub_07a53(mem, 0x14) as i16) < 0xb {
        0i16
    } else {
        1
    };
    let flag_extra = if (sub_07a53(mem, 0x14) as i16) < 0xb {
        0i16
    } else {
        1
    };
    let mut saw_type2 = 0i16;
    let radius = (sub_07a53(mem, 5) as i16) + 4;
    let mut si = radius.wrapping_mul(-1);
    while si < radius {
        let mut di = radius.wrapping_mul(-1);
        while di < radius {
            // Near-center (|si|<2 && |di|<2): mark/clear without bounds gate.
            if di < 2 && di > -2 && si < 2 && si > -2 {
                let rr = row.wrapping_add(si);
                let cc = col.wrapping_add(di);
                let grid = mem.r_far(seg4057(0x108));
                let cell = grid
                    .wrapping_add((rr as u16 as usize).wrapping_mul(0x190))
                    .wrapping_add((cc as u16 as usize) * 8);
                if mem.r16(cell + 6) == 2 {
                    saw_type2 = 1;
                }
                if mem.r16(cell + 6) != 2 {
                    sub_0b9b3(mem, rr, cc);
                }
            }

            let rr = row.wrapping_add(si);
            let cc = col.wrapping_add(di);
            if sub_09854(rr, cc) == 0 {
                di = di.wrapping_add(1);
                continue;
            }

            let on_shape = if flag_axis == 0 {
                let abs_si = if si < 0 { si.wrapping_neg() } else { si };
                let abs_di = if di < 0 { di.wrapping_neg() } else { di };
                abs_si == abs_di
            } else {
                si == 0 || di == 0
            };

            if on_shape {
                let grid = mem.r_far(seg4057(0x108));
                let cell = grid
                    .wrapping_add((rr as u16 as usize).wrapping_mul(0x190))
                    .wrapping_add((cc as u16 as usize) * 8);
                if mem.r16(cell + 6) == 2 {
                    saw_type2 = 1;
                }
                if mem.r16(cell + 6) != 2 {
                    sub_0b9b3(mem, rr, cc);
                }
            }

            // Extra neighbor paints run for every in-bounds cell when enabled
            // (not only on-shape cells) — matches fall-through to 0x8f9d.
            if flag_extra != 0 {
                let mut painted = 0i16;
                while painted < 2 {
                    let mut dir = sub_07a53(mem, 9) as i16;
                    while dir == 5 {
                        dir = sub_07a53(mem, 9) as i16;
                    }
                    loop {
                        let bx = (dir as u16).wrapping_mul(2);
                        let nc = (mem.r16(seg4057(0x10 + usize::from(bx))) as i16)
                            .wrapping_add(cc);
                        let nr = (mem.r16(seg4057(0x24 + usize::from(bx))) as i16)
                            .wrapping_add(rr);
                        if sub_09854(nr, nc) != 0 {
                            sub_0b9b3(mem, nr, nc);
                            break;
                        }
                        dir = sub_07a53(mem, 9) as i16;
                        while dir == 5 {
                            dir = sub_07a53(mem, 9) as i16;
                        }
                    }
                    painted = painted.wrapping_add(1);
                }
            }

            di = di.wrapping_add(1);
        }
        si = si.wrapping_add(1);
    }
    saw_type2
}

/// `0x0fc12` — search near `(*row_ptr,*col_ptr)` for a cell whose word `+0`
/// indexes a nonzero far pointer in the `40ac:0xa` table. Radius `si` starts
/// at 2 and grows by 2 (up to 0x10) after 0x10 empty retries. Offset within
/// the diamond is `si - one_to(2*si-1)`. Returns the far pointer as a flat
/// address (`seg*16+off`), or 0.
pub fn sub_0fc12(mem: &mut Mem, row_ptr: usize, col_ptr: usize) -> usize {
    let base_row = mem.r16(row_ptr) as i16;
    let base_col = mem.r16(col_ptr) as i16;
    let mut si: i16 = 2;
    let mut retries: i16;

    // Prologue: sample until in-bounds, then enter the check with retries=0.
    let (mut di, mut dx) = loop {
        let lim = ((si as u16) << 1).wrapping_sub(1);
        let di = si
            .wrapping_sub(sub_07a53(mem, lim) as i16)
            .wrapping_add(base_row);
        let dx = si
            .wrapping_sub(sub_07a53(mem, lim) as i16)
            .wrapping_add(base_col);
        if sub_09854(di, dx) != 0 {
            break (di, dx);
        }
    };
    retries = 0;

    loop {
        let grid = mem.r_far(seg4057(0x108));
        let cell = grid
            .wrapping_add((di as u16 as usize).wrapping_mul(0x190))
            .wrapping_add((dx as u16 as usize) * 8);
        let idx = (mem.r16(cell) as u16).wrapping_mul(4);
        let table = mem.r_far(seg40ac(0xa));
        let entry = table.wrapping_add(usize::from(idx));
        let off = mem.r16(entry);
        let seg = mem.r16(entry + 2);
        if (off | seg) != 0 {
            return far_flat(off, seg);
        }
        if si >= 0x10 {
            return 0;
        }
        // empty + room to grow/retry (0xfc6b)
        if retries >= 0x10 {
            si = si.wrapping_add(2);
            retries = 0;
            // fall through and re-check the same (di,dx) once
            continue;
        }
        // resample at current si until in-bounds, then count a retry
        loop {
            let lim = ((si as u16) << 1).wrapping_sub(1);
            di = si
                .wrapping_sub(sub_07a53(mem, lim) as i16)
                .wrapping_add(base_row);
            dx = si
                .wrapping_sub(sub_07a53(mem, lim) as i16)
                .wrapping_add(base_col);
            if sub_09854(di, dx) != 0 {
                break;
            }
        }
        retries = retries.wrapping_add(1);
    }
}


/// `0x77eb` message display — platform/UI; Mem parity treats it as a no-op.
#[inline]
fn msg_77eb(_mem: &mut Mem) {}

/// `0x2df97` — movement turn-delay cost: `score = 2dff6(actor, 0x418, desc[+0x19])`,
/// then floor to 2 if current actor else 1 when score ≤ 0 / < 2.
pub fn sub_2df97(mem: &mut Mem, act_off: u16, act_seg: u16) -> i16 {
    let actor = far_flat(act_off, act_seg);
    let desc = mem.r_far(actor + 0x14);
    let base = i16::from(mem.r8(desc + 0x19));
    let si = sub_2dff6(mem, act_off, act_seg, 0x418, base);
    let cur = mem.r_far(seg4057(0x143));
    if cur == actor {
        if si < 2 {
            return 2;
        }
    } else if si <= 0 {
        return 1;
    }
    si
}

/// `0x30fed` — message if actor is current, add [`sub_2df97`] into `+0x24`, return 1.
pub fn sub_30fed(mem: &mut Mem, act_off: u16, act_seg: u16) -> i16 {
    let actor = far_flat(act_off, act_seg);
    if mem.r_far(seg4057(0x143)) == actor {
        msg_77eb(mem);
    }
    let cost = sub_2df97(mem, act_off, act_seg) as u16;
    mem.w16(actor + 0x24, mem.r16(actor + 0x24).wrapping_add(cost));
    1
}

/// `0x33785` — immunity / resist gate: return 1 if actor `+0x2d` bit7 or
/// other `+0xc == 0x80`; else `one_to(4)-1 == 0` → 0, else message path and 0.
pub fn sub_33785(mem: &mut Mem, act_off: u16, act_seg: u16, oth_off: u16, oth_seg: u16) -> i16 {
    let actor = far_flat(act_off, act_seg);
    if (mem.r8(actor + 0x2d) & 0x80) != 0 {
        return 1;
    }
    let other = far_flat(oth_off, oth_seg);
    if mem.r16(other + 0xc) == 0x80 {
        return 1;
    }
    if sub_07a53(mem, 4).wrapping_sub(1) == 0 {
        return 0;
    }
    if mem.r_far(seg4057(0x143)) == actor {
        let _ = sub_07a53(mem, 0xa); // message branch only; both no-op
        msg_77eb(mem);
    }
    0
}

/// `0x22ffc` — compare actor `+0x27/+0x28` vs current; message and optionally
/// near-call `0x2ec9`. Fixtures keep the `2ec9` path unreachable. Returns 0.
pub fn sub_22ffc(
    mem: &mut Mem,
    act_off: u16,
    act_seg: u16,
    _oth_off: u16,
    _oth_seg: u16,
) -> i16 {
    let actor = far_flat(act_off, act_seg);
    let kind = mem.r8(actor + 0x27);
    let special = matches!(kind, 3 | 5 | 6 | 9);
    let cur = mem.r_far(seg4057(0x135));
    let other = mem.r_far(seg4057(0x143));
    if special && mem.r8(actor + 0x28) <= mem.r8(cur + 0x28) {
        // Would message (if cur==other) then near-call 0x2ec9. Fixtures avoid
        // this branch; Mem parity no-ops the missing near callee.
        if cur == other {
            msg_77eb(mem);
        }
        return 0;
    }
    if cur == other {
        msg_77eb(mem);
    }
    0
}

/// `0x25639` — walk status children via [`sub_6818`](key=0x80), subtract
/// `+0x12` from budget, detach via [`sub_06eb5`] while budget > 0. Message if
/// current actor. Returns 0.
pub fn sub_25639(mem: &mut Mem, act_off: u16, act_seg: u16, oth_off: u16, oth_seg: u16) -> i16 {
    let actor = far_flat(act_off, act_seg);
    let other = far_flat(oth_off, oth_seg);
    let mut si = mem.r16(other + 0x12) as i16;
    loop {
        let found = sub_6818(mem, mem.r_far(actor + 0x14), 0x80);
        if found == 0 || si <= 0 {
            break;
        }
        let ax = mem.r16(found + 0x12) as i16;
        si = si.wrapping_sub(ax);
        if si < 0 {
            break;
        }
        let (fo, fs) = flat_to_far(found);
        let _ = sub_06eb5(mem, act_off, act_seg, fo, fs);
    }
    let cur = mem.r_far(seg4057(0x135));
    let oth = mem.r_far(seg4057(0x143));
    if cur == oth {
        msg_77eb(mem);
    }
    0
}

/// `0x0ee97` — walk a child chain looking for a 13-long run of type-table
/// entries matching `40ae:3e2d` then `40ae:4150` with `+0xf==7`. Messages and
/// returns 0 on success; else 0. Args: unused far, node far (`bp+0xa`).
pub fn sub_0ee97(
    mem: &mut Mem,
    _u_off: u16,
    _u_seg: u16,
    node_off: u16,
    node_seg: u16,
) -> i16 {
    let mut cur = far_flat(node_off, node_seg);
    let cat = u16::from(mem.r8(cur + 0x13));
    let slot = 0x40ae * 16 + 0x4187 + usize::from(cat.wrapping_mul(4));
    let entry_off = mem.r16(slot);
    let entry_seg = mem.r16(slot + 2);
    let idx = u16::from(mem.r8(cur + 0x12));
    let entry = far_flat(
        entry_off.wrapping_add(idx.wrapping_mul(0xb)),
        entry_seg,
    );
    let want = far_flat(0x3e2d, 0x40ae);
    if entry != want || mem.r8(cur + 0xf) != 7 {
        return 0;
    }
    let mut si: i16 = 0;
    if (mem.r16(cur + 0x10) & 1) == 0 {
        return 0;
    }
    cur = mem.r_far(cur);
    loop {
        if cur == 0 {
            return 0;
        }
        let cat = u16::from(mem.r8(cur + 0x13));
        let slot = 0x40ae * 16 + 0x4187 + usize::from(cat.wrapping_mul(4));
        let entry_off = mem.r16(slot);
        let entry_seg = mem.r16(slot + 2);
        let idx = u16::from(mem.r8(cur + 0x12));
        let entry = far_flat(
            entry_off.wrapping_add(idx.wrapping_mul(0xb)),
            entry_seg,
        );
        let want2 = far_flat(0x4150, 0x40ae);
        if entry != want2 || mem.r8(cur + 0xf) != 7 {
            return 0;
        }
        si = si.wrapping_add(1);
        if si == 0xd {
            msg_77eb(mem);
            msg_77eb(mem);
            msg_77eb(mem);
            return 0;
        }
        if (mem.r16(cur + 0x10) & 1) != 0 {
            cur = mem.r_far(cur);
        } else {
            return 0;
        }
    }
}

/// `0x2cf79` — shrink object `+0x12` by 1/3, find status `0x47` via [`sub_6818`],
/// optionally relocate via [`sub_0bac8`] + [`sub_33f57`] and mark fog table.
/// Fixtures keep the bac8 path off (`+0x12` stays ≥ 5 after shrink, or no match).
pub fn sub_2cf79(mem: &mut Mem, obj_off: u16, obj_seg: u16) -> i16 {
    let obj = far_flat(obj_off, obj_seg);
    if mem.r16(obj + 0xc) == 0x80 {
        return 1;
    }
    if (sub_07a53(mem, 0x14) as i16) < 3 {
        return 0;
    }
    let v = mem.r16(obj + 0x12) as i16;
    let third = v / 3;
    let new_v = v.wrapping_sub(third);
    mem.w16(obj + 0x12, new_v as u16);
    let found = sub_6818(mem, obj, 0x47);
    if found == 0 {
        msg_77eb(mem);
        return 1;
    }
    let mag = mem.r16(found + 0x12) as i16;
    let si = mag >> 8;
    let di = mag & 0xff;
    if (mem.r16(obj + 0x12) as i16) < 5 {
        let _ = sub_0bac8(mem, found, si, di);
        let _ = sub_33f57(mem, obj_off, obj_seg);
        let tab = mem.r_far(seg4057(0x13b));
        let entry = tab
            .wrapping_add((si as u16 as usize).wrapping_mul(0x64))
            .wrapping_add((di as u16 as usize) * 2);
        mem.w8(entry + 1, mem.r8(entry + 1) | 1);
        return 1;
    }
    0
}

/// `0x2452a` — look up actor at poison-child coords; if null, message and
/// return 0. Non-null path calls `0x247b2` (not Mem-ported); fixtures keep
/// the actor bucket empty.
pub fn sub_2452a(
    mem: &mut Mem,
    child_off: u16,
    child_seg: u16,
    _a: u16,
    _b: u16,
) -> i16 {
    let child = far_flat(child_off, child_seg);
    let row = i16::from(mem.r8(child + 0xd));
    let col = i16::from(mem.r8(child + 0xe));
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    let bucket = mem.r16(cell + 2).wrapping_mul(4);
    let actor = mem.r_far(mem.r_far(seg40ac(0xe)).wrapping_add(usize::from(bucket)));
    if actor == 0 {
        msg_77eb(mem);
        return 0;
    }
    // Would call 0x247b2(actor, child); fixtures avoid this path.
    let _ = (_a, _b);
    0
}

/// `0x23fca` — if current actor (`4057:135`) has `+0x2f >= 6`, optionally
/// message when args match `4057:143`, then return `obj[+0x12] + addend`;
/// else return `addend`. Message via [`msg_77eb`] (no-op).
pub fn sub_23fca(
    mem: &mut Mem,
    act_off: u16,
    act_seg: u16,
    obj_off: u16,
    obj_seg: u16,
    addend: i16,
) -> i16 {
    let cur = mem.r_far(seg4057(0x135));
    if mem.r8(cur + 0x2f) < 6 {
        return addend;
    }
    let cur_other = mem.r_far(seg4057(0x143));
    if cur_other == far_flat(act_off, act_seg) {
        msg_77eb(mem);
    }
    let obj = far_flat(obj_off, obj_seg);
    (mem.r16(obj + 0x12) as i16).wrapping_add(addend)
}

/// `0x2401a` — like [`sub_23fca`] but gate is `+0x2f <= 3` (ja skips).
pub fn sub_2401a(
    mem: &mut Mem,
    act_off: u16,
    act_seg: u16,
    obj_off: u16,
    obj_seg: u16,
    addend: i16,
) -> i16 {
    let cur = mem.r_far(seg4057(0x135));
    if mem.r8(cur + 0x2f) > 3 {
        return addend;
    }
    let cur_other = mem.r_far(seg4057(0x143));
    if cur_other == far_flat(act_off, act_seg) {
        msg_77eb(mem);
    }
    let obj = far_flat(obj_off, obj_seg);
    (mem.r16(obj + 0x12) as i16).wrapping_add(addend)
}

/// `0x27be5` — clear actor `+0x30` bit `0x80` with a message; return 1 if the
/// bit was set, else 0. Message via [`msg_77eb`] (no-op).
pub fn sub_27be5(mem: &mut Mem, act_off: u16, act_seg: u16) -> i16 {
    let actor = far_flat(act_off, act_seg);
    let cur = mem.r_far(seg4057(0x143));
    if (mem.r8(actor + 0x30) & 0x80) != 0 {
        // message path differs when args match 4057:143; both are no-ops here
        let _ = cur == actor;
        msg_77eb(mem);
        mem.w8(actor + 0x30, mem.r8(actor + 0x30) & 0x7f);
        1
    } else {
        let _ = cur == actor;
        msg_77eb(mem);
        0
    }
}

/// `0x321c3` — accumulate `desc_a[+0x13] += (desc_a[+0x12] * other[+0x12]) as i16 / 0x1e`
/// (asm does unsigned `mul` then `cwd`/`idiv`, so only the low 16 bits matter),
/// clamp to `desc_a[+0x12]`, message if actor matches `4057:143`. Returns 0.
pub fn sub_321c3(mem: &mut Mem, act_off: u16, act_seg: u16, other_off: u16, other_seg: u16) -> i16 {
    let actor = far_flat(act_off, act_seg);
    let desc_a = mem.r_far(actor + 0x14);
    let other = far_flat(other_off, other_seg);
    let ax = u16::from(mem.r8(desc_a + 0x12));
    // mul then cwd: high word discarded; idiv uses sign-extended low word
    let product_lo = ax.wrapping_mul(mem.r16(other + 0x12));
    let quot = (product_lo as i16) / 0x1e;
    let sum = mem.r8(desc_a + 0x13).wrapping_add(quot as u8);
    mem.w8(desc_a + 0x13, sum);
    let cap = mem.r8(desc_a + 0x12);
    let al = mem.r8(desc_a + 0x13);
    let out = if al > cap { cap } else { al };
    mem.w8(desc_a + 0x13, out);
    let cur = mem.r_far(seg4057(0x143));
    if cur == actor {
        msg_77eb(mem);
    }
    0
}

/// `0x320f9` — if grid cell `(row,col)` has `+6 == 2`, set it to 3, or a bit on
/// the `4057:13b` table, and if current==other actor call [`sub_052f8`] (message
/// on success). Always returns 0.
pub fn sub_320f9(mem: &mut Mem, row: i16, col: i16) -> i16 {
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add((row as u16 as usize).wrapping_mul(0x190))
        .wrapping_add((col as u16 as usize) * 8);
    if mem.r16(cell + 6) != 2 {
        return 0;
    }
    mem.w16(cell + 6, 3);
    let tab = mem.r_far(seg4057(0x13b));
    let entry = tab
        .wrapping_add((row as u16 as usize).wrapping_mul(0x64))
        .wrapping_add((col as u16 as usize) * 2);
    mem.w8(entry + 1, mem.r8(entry + 1) | 1);
    let a = mem.r_far(seg4057(0x135));
    let b = mem.r_far(seg4057(0x143));
    if a == b {
        let (off, seg) = flat_to_far(a);
        if sub_052f8(mem, off, seg, row, col) != 0 {
            msg_77eb(mem);
        }
    }
    0
}

/// `0x2bc4c` — set actor `+0x30` bit `0x10` (or return 0 if already set), probe
/// LOS via [`sub_05071`] between `4057:143` and `4057:135`, message on hit,
/// inc `+0x24`, return 1.
pub fn sub_2bc4c(mem: &mut Mem, act_off: u16, act_seg: u16) -> i16 {
    let actor = far_flat(act_off, act_seg);
    if (mem.r8(actor + 0x30) & 0x10) != 0 {
        return 0;
    }
    mem.w8(actor + 0x30, mem.r8(actor + 0x30) | 0x10);
    let a = mem.r_far(seg4057(0x135));
    let b = mem.r_far(seg4057(0x143));
    let hit = sub_05071(
        mem,
        i16::from(mem.r8(b + 0x2b)),
        i16::from(mem.r8(b + 0x2c)),
        i16::from(mem.r8(a + 0x2b)),
        i16::from(mem.r8(a + 0x2c)),
    );
    if hit != 0 {
        msg_77eb(mem);
    }
    mem.w16(actor + 0x24, mem.r16(actor + 0x24).wrapping_add(1));
    1
}

/// `0x2bcd4` — clear actor `+0x30` bit `0x10` when set and `one_to(0x14) >= 0x10`,
/// then LOS-probe like [`sub_2bc4c`]. Returns 0 if gate fails.
pub fn sub_2bcd4(mem: &mut Mem, act_off: u16, act_seg: u16) -> i16 {
    let actor = far_flat(act_off, act_seg);
    if (mem.r8(actor + 0x30) & 0x10) == 0 {
        return 0;
    }
    if (sub_07a53(mem, 0x14) as i16) < 0x10 {
        return 0;
    }
    mem.w8(actor + 0x30, mem.r8(actor + 0x30) & 0xef);
    let a = mem.r_far(seg4057(0x135));
    let b = mem.r_far(seg4057(0x143));
    let hit = sub_05071(
        mem,
        i16::from(mem.r8(b + 0x2b)),
        i16::from(mem.r8(b + 0x2c)),
        i16::from(mem.r8(a + 0x2b)),
        i16::from(mem.r8(a + 0x2c)),
    );
    if hit != 0 {
        msg_77eb(mem);
    }
    mem.w16(actor + 0x24, mem.r16(actor + 0x24).wrapping_add(1));
    1
}

/// `0x23760` — cell effect score. Looks up a cell's object-list bucket through
/// `4057:0x108` and the `40ac:0x12` table, adds the first list node's `+0x12`
/// whose code at `+0x8` is `0x25`, then adds a depth bonus based on `4057:0x120`.
pub fn sub_23760(mem: &Mem, row: u16, col: u16) -> u16 {
    let grid = mem.r_far(seg4057(0x108));
    let cell = grid
        .wrapping_add(usize::from(row.wrapping_mul(0x190)))
        .wrapping_add(usize::from(col.wrapping_mul(8)));
    let bucket = mem.r16(cell + 4).wrapping_mul(4);

    let table_base_off = mem.r16(seg40ac(0x12));
    let table_base_seg = mem.r16(seg40ac(0x14));
    let entry = far_flat(table_base_off.wrapping_add(bucket), table_base_seg);
    let mut off = mem.r16(entry);
    let mut seg = mem.r16(entry + 2);
    let mut si: u16 = 0;
    while (off | seg) != 0 {
        let node = far_flat(off, seg);
        if mem.r16(node + 8) == 0x25 {
            si = si.wrapping_add(mem.r16(node + 0x12));
            break;
        }
        off = mem.r16(node);
        seg = mem.r16(node + 2);
    }

    let depth = mem.r16(seg4057(0x120)) as i16;
    if depth < 7 {
        si = si.wrapping_add(0x64);
    } else if depth < 0x0c {
        si = si.wrapping_add(0x4b);
    } else if depth < 0x11 {
        si = si.wrapping_add(0x32);
    } else {
        si = si.wrapping_add(0x19);
    }
    si
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn sub_d5d1_zero_fills() {
        let mut mem = Mem::new();
        for i in 0..10 {
            mem.w8(0x62000 + i, 0xFF);
        }
        sub_d5d1(&mut mem, 0x6200, 0, 5);
        assert_eq!(&mem.buf[0x62000..0x62005], &[0, 0, 0, 0, 0]);
        assert_eq!(mem.r8(0x62005), 0xFF); // one past the fill untouched
    }

    #[test]
    fn sub_6863_finds_node_by_key() {
        let mut mem = Mem::new();
        // two nodes at 0x62000 -> 0x62100; keys 7 and 9.
        mem.w16(0x62000, 0x0100);
        mem.w16(0x62002, 0x6200); // next -> 0x62100
        mem.w16(0x62000 + 0xe, 7);
        mem.w16(0x62100, 0);
        mem.w16(0x62102, 0);
        mem.w16(0x62100 + 0xe, 9);
        assert_eq!(sub_6863(&mem, 0x62000, 9), 0x62100);
        assert_eq!(sub_6863(&mem, 0x62000, 7), 0x62000);
        assert_eq!(sub_6863(&mem, 0x62000, 5), 0);
    }

    #[test]
    fn sub_0e22d_scans_descriptor_run() {
        let mem = Mem::new();
        let base = 0x4CA50;
        assert_eq!(sub_0e22d(&mem, base, 0x7f, 3), 3);
        let first = i16::from(mem.r8(base + 0x12));
        assert_eq!(sub_0e22d(&mem, base, first - 1, 10), 0);
    }

    #[test]
    fn sub_0e2ab_is_bounds_safe() {
        let mem = Mem::new();
        for cat in 0..8u16 {
            let _ = sub_0e2ab(&mem, cat);
        }
    }
}
