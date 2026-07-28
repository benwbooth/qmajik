//! Report the frequencies the game asks its sound routine to play.
//!
//! The port-write log says what the timer was programmed with, but reading a
//! divisor back into a pitch relies on getting the arithmetic the right way
//! round. This watches the sound routine's own argument instead, so the answer
//! does not depend on that reasoning being correct.
//!
//!     cargo run -p dos --release --example tones

use std::collections::BTreeMap;
use std::path::PathBuf;

/// Turbo C's `sound()`, which divides the timer clock by its argument and
/// programs channel two with the result. Its frequency argument arrives on the
/// stack and is in BX by the time it reaches the divide.
const SOUND_ENTRY: u32 = 0x3_F465;
/// The divide, by which point BX holds the requested frequency.
const SOUND_DIVIDE: u32 = 0x3_F477;

/// Where the program image was loaded.
const IMAGE_SEGMENT: u16 = dos::machine::PSP_SEGMENT + 0x10;

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    let mut requested: BTreeMap<u16, usize> = BTreeMap::new();
    let mut order: Vec<u16> = Vec::new();
    let mut entries = 0usize;

    let mut script = vec![None].into_iter().chain(
        [
            0x1C0D, 0x1C0D, 0x1C0D, 0x1F73, 0x1C0D, 0x1C0D, 0x2368, 0x246A, 0x256B, 0x266C,
        ]
        .into_iter()
        .map(Some),
    );

    let budget_per_step = 1_000_000u64;
    for key in script.by_ref() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        for _ in 0..budget_per_step {
            let linear = ((machine.cpu.seg[x86::CS] as u32) << 4) + machine.cpu.ip as u32;
            let image_offset = linear.wrapping_sub((IMAGE_SEGMENT as u32) << 4);
            if image_offset == SOUND_ENTRY {
                entries += 1;
            }
            if image_offset == SOUND_DIVIDE {
                let frequency = machine.cpu.gpr[x86::BX];
                *requested.entry(frequency).or_default() += 1;
                if order.len() < 24 {
                    order.push(frequency);
                }
            }
            if machine.step().is_some() {
                break;
            }
        }
    }

    println!("sound() entered {entries} times");
    println!("\nfrequencies requested, and how often:");
    for (frequency, count) in &requested {
        println!("  {frequency:>6} Hz  x{count}");
    }
    println!("\nthe first few, in order: {order:?}");
}
