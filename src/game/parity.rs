//! 1:1 FUNCTION PARITY module.
//!
//! Goal (hard requirement): every reachable original function has a dedicated
//! Rust counterpart here — a faithful, instruction-level translation that takes
//! the SAME inputs and produces the SAME outputs as the original, so it can be
//! INDIVIDUALLY execution-diffed against Unicorn (see `tools/difftest.py`). No
//! re-decomposition: one `sub_XXXXX` per original flat address.
//!
//! Static-data functions read [`load_image`] — the exact unpacked flat image the
//! emulator runs — so their reads are byte-identical to the original's.

use std::sync::OnceLock;

/// The unpacked flat load image (== the emulator's `majik_load.bin`), indexed by
/// flat address. Decoded once from the embedded original executable.
pub fn load_image() -> &'static [u8] {
    static IMAGE: OnceLock<Vec<u8>> = OnceLock::new();
    IMAGE.get_or_init(|| {
        let data: &[u8] = include_bytes!("../../original/game/qmajik/MAJIK.EXE");
        let info = crate::original::mz::MzInfo::parse(data).expect("MAJIK.EXE MZ header");
        let image_end = info.file_image_bytes.min(data.len());
        data[info.header_bytes..image_end].to_vec()
    })
}

/// `0x0e22d` — descriptor-run length. From a starting stride-0x21 record, counts
/// forward while the record's byte field `+0x12` (zero-extended) is `<=`
/// `threshold`, stopping at `bound`. Returns the stop index.
///
/// Original: `si=0; loop { ax = byte[rec + si*0x21 + 0x12]; if ax > threshold
/// return si; if si < bound { si++ } else return si }`.
pub fn sub_0e22d(record_flat: usize, threshold: i16, bound: i16) -> i16 {
    let img = load_image();
    let mut si: i16 = 0;
    loop {
        let ax = i16::from(img[record_flat + (si as usize) * 0x21 + 0x12]); // byte, zero-extended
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

/// `0x0e2ab` — category entry count. Looks up a far pointer in the stride-4
/// table at `40ae:0x4187` indexed by `category`, then counts stride-0xb records
/// at that pointer until a zero lead byte. Returns the count.
///
/// NOTE: segment `0x40ae`'s pointer table is RUNTIME-initialized, not static
/// load-image data — so this cannot be difftested from the static image alone;
/// it needs the pointer table set up in both the emulator and this function
/// (`state_mem`). Until that difftest exists it is verified only by the decode.
pub fn sub_0e2ab(category: u16, state_mem: &[u8]) -> i16 {
    let table = 0x40ae * 16 + 0x4187 + usize::from(category) * 4;
    let off = u16::from_le_bytes([state_mem[table], state_mem[table + 1]]);
    let seg = u16::from_le_bytes([state_mem[table + 2], state_mem[table + 3]]);
    let mut ptr = usize::from(seg) * 16 + usize::from(off);
    let mut si: i16 = 0;
    while ptr < state_mem.len() && state_mem[ptr] != 0 {
        ptr += 0xb;
        si += 1;
    }
    si
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn sub_0e2ab_counts_category_entries() {
        // Bounds-safe against arbitrary state memory (no panic). Real
        // difftest is pending the runtime pointer-table setup.
        let mem = load_image();
        for cat in 0..8u16 {
            let _ = sub_0e2ab(cat, mem);
        }
    }

    #[test]
    fn sub_0e22d_scans_descriptor_run() {
        // Starting at descriptor 0, count records whose +0x12 <= a high threshold
        // up to a small bound -> returns the bound (all matched).
        let base = 0x4CA50;
        assert_eq!(sub_0e22d(base, 0x7f, 3), 3);
        // threshold below every +0x12 byte -> stops immediately at 0.
        let first = i16::from(load_image()[base + 0x12]);
        assert_eq!(sub_0e22d(base, first - 1, 10), 0);
    }
}
