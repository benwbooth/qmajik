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

#[cfg(test)]
mod tests {
    use super::*;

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
