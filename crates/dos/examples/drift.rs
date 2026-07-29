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

/// How far to run each phase, in charged instructions.
/// How many phases to allow for the game to come to rest at the end.
const SETTLE_ROUNDS: usize = 64;

const PHASE: u64 = 1_000_000;
/// A gap wider than this is worth looking at rather than explaining away.
const TOLERATED: f64 = 0.05;

struct Outcome {
    /// The mode the game settled on. A port can leave every instruction count
    /// alone and still send the game into a lesser display mode, which is what
    /// the alignment shuffle did.
    mode: (usize, usize),
    keys_consumed: usize,
    speaker_changes: usize,
    pixels_lit: usize,
    palette_calls: usize,
    palette: Vec<(u16, u16)>,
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
    for key in dos::golden::session() {
        if let Some(key) = key {
            machine.push_key(key);
            keys_consumed += 1;
        }
        // Driven the way the game drives it. Stepping by hand and stopping at
        // the first Stop treated "waiting for a keystroke" as fatal, which made
        // this harness report an empty screen for a game that was running
        // perfectly well -- and it started doing that the moment ported input
        // began asking to be re-entered rather than blocking.
        match machine.run(PHASE) {
            dos::Stop::Budget | dos::Stop::WaitingForKey => {}
            stop => {
                eprintln!("{mode:?}: stopped -- {stop} at {}", machine.location());
                break;
            }
        }
    }

    // Let it come to rest before looking.
    //
    // The game is turn based: it draws the consequences of a key and then waits
    // for the next one. Sampling after a fixed number of instructions catches it
    // mid-turn, and since a ported call is charged a declared cost rather than
    // the one it really takes, the two runs are at slightly different points when
    // sampled. A screen being dismissed then lands on opposite sides of the last
    // frame and reads as a large difference while both runs are correct. Running
    // on until each is waiting for input compares the same moment in the game
    // instead of the same moment on the clock.
    for _ in 0..SETTLE_ROUNDS {
        if matches!(machine.run(PHASE), dos::Stop::WaitingForKey) {
            break;
        }
    }

    let (width, height) = machine.mem.ega.resolution();
    Outcome {
        mode: (width, height),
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
        palette: machine.palette_calls.clone(),
    }
}

fn main() {
    let emulated = run(dos::PortMode::Emulate);
    let ported = run(dos::PortMode::Port);

    println!(
        "{:<20} {:>12} {:>12} {:>9}",
        "", "emulated", "ported", "gap"
    );
    if emulated.mode != ported.mode {
        println!(
            "display mode differs: emulated {}x{}, ported {}x{}",
            emulated.mode.0, emulated.mode.1, ported.mode.0, ported.mode.1
        );
    }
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

    // The counts above can match while the calls themselves differ, and a wrong
    // palette shows nothing in a pixel count -- the same pixels are lit, just in
    // the wrong colours. So the palette is compared call by call rather than by
    // how many there were.
    let mut palette_differs = false;
    if emulated.palette != ported.palette {
        palette_differs = true;
        println!("\nthe palette was set differently:");
        let longest = emulated.palette.len().max(ported.palette.len());
        for i in 0..longest {
            let a = emulated.palette.get(i);
            let b = ported.palette.get(i);
            let flag = if a == b { "" } else { "  <--" };
            println!("  {i:>3}  emulated {a:?}   ported {b:?}{flag}");
        }
    }

    if worst > TOLERATED || palette_differs {
        println!(
            "\nthe ported run diverges from the emulated one by more than \
                  cost-averaging explains"
        );
        std::process::exit(1);
    }
    println!("\nthe ported run tracks the emulated one");
}
