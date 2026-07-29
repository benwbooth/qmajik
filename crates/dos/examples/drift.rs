//! Check that the ported game behaves like the emulated one in aggregate.
//!
//! The shadow-differential check compares one call at a time, which is the
//! strongest evidence available but says nothing about whether the run as a
//! whole still goes the same way. A port charged the wrong cost, or one that is
//! right but never reached, leaves every individual comparison clean while the
//! game drifts.
//!
//! So this runs the same scripted session twice -- once entirely emulated, once
//! with the ports in charge -- to the same number of charged instructions, and
//! compares what came out. The numbers will not match exactly: ports are
//! charged the average cost of the original they replace, and an original whose
//! cost varies with its input will be over- or under-charged on any given call.
//! A few percent is that. A large gap is a regression.
//!
//!     cargo run -p dos --release --example drift

use std::path::PathBuf;

const SCRIPT: [u16; 8] = [
    0x1C0D, 0x1C0D, 0x1C0D, 0x1F73, 0x1C0D, 0x1C0D, 0x2368, 0x246A,
];
/// How far to run each phase, in charged instructions.
const PHASE: u64 = 1_000_000;
/// A gap wider than this is worth looking at rather than explaining away.
const TOLERATED: f64 = 0.05;

struct Outcome {
    keys_consumed: usize,
    speaker_changes: usize,
    pixels_lit: usize,
    palette_calls: usize,
}

fn run(mode: dos::PortMode) -> Outcome {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");
    machine.port_mode = mode;

    let mut keys_consumed = 0;
    for key in std::iter::once(None).chain(SCRIPT.map(Some)) {
        if let Some(key) = key {
            machine.push_key(key);
            keys_consumed += 1;
        }
        let until = machine.instructions + PHASE;
        while machine.instructions < until {
            if machine.step().is_some() {
                break;
            }
        }
    }

    let (width, height) = machine.mem.ega.resolution();
    Outcome {
        keys_consumed,
        speaker_changes: machine
            .mem
            .port_writes
            .iter()
            .filter(|w| w.port == 0x42 || w.port == 0x61)
            .count(),
        pixels_lit: machine
            .mem
            .ega
            .to_indexed(width, height)
            .iter()
            .filter(|p| **p != 0)
            .count(),
        palette_calls: machine.palette_calls.len(),
    }
}

fn main() {
    let emulated = run(dos::PortMode::Emulate);
    let ported = run(dos::PortMode::Port);

    println!(
        "{:<20} {:>12} {:>12} {:>9}",
        "", "emulated", "ported", "gap"
    );
    let mut worst: f64 = 0.0;
    for (name, a, b) in [
        (
            "keys consumed",
            emulated.keys_consumed,
            ported.keys_consumed,
        ),
        (
            "speaker writes",
            emulated.speaker_changes,
            ported.speaker_changes,
        ),
        ("pixels lit", emulated.pixels_lit, ported.pixels_lit),
        (
            "palette calls",
            emulated.palette_calls,
            ported.palette_calls,
        ),
    ] {
        let gap = if a == 0 {
            if b == 0 {
                0.0
            } else {
                1.0
            }
        } else {
            (a as f64 - b as f64).abs() / a as f64
        };
        worst = worst.max(gap);
        let flag = if gap > TOLERATED { "  <--" } else { "" };
        println!("{name:<20} {a:>12} {b:>12} {:>8.1}%{flag}", gap * 100.0);
    }

    if worst > TOLERATED {
        println!(
            "\nthe ported run diverges from the emulated one by more than \
                  cost-averaging explains"
        );
        std::process::exit(1);
    }
    println!("\nthe ported run tracks the emulated one");
}
