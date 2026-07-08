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
        "sub_0e2ab" => sub_0e2ab(mem, args[0] as u16) as i64,
        "sub_5c03" => sub_5c03(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_b980" => sub_b980(mem, args[0] as i16, args[1] as i16) as i64,
        "sub_6863" => sub_6863(mem, args[0] as usize, args[1] as i16) as i64,
        "sub_d5d1" => sub_d5d1(mem, args[0] as u16, args[1] as u16, args[2] as i16) as i64,
        "sub_6818" => sub_6818(mem, args[0] as usize, args[1] as i16) as i64,
        _ => return None,
    })
}

/// Flat address of a word in the runtime data segment `4057`.
const fn seg4057(off: usize) -> usize {
    0x4057 * 16 + off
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
