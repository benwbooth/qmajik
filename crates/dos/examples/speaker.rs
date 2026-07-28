//! Dump the tones the game asks the speaker to play.
//!
//! The PC speaker is driven entirely through I/O ports: timer channel two is
//! programmed with a divisor that sets the pitch, and two bits of port 0x61
//! gate its output. The machine records every port write with the instruction
//! at which it happened, so the whole soundtrack can be reconstructed offline
//! and checked without needing to listen to anything.
//!
//!     cargo run -p dos --release --example speaker

use std::path::PathBuf;

/// The timer's input clock, which the divisor divides to give the pitch.
const PIT_HZ: f32 = 1_193_182.0;
/// Instructions a second, matching the machine's own clock.
const INSTRUCTIONS_PER_SECOND: f32 = 477_000.0;

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    let settle = 1_000_000;
    machine.run(settle);
    for key in [
        0x1C0D, 0x1C0D, 0x1C0D, 0x1F73, 0x1C0D, 0x1C0D, 0x2368, 0x246A,
    ] {
        machine.push_key(key);
        machine.run(settle);
    }

    let writes = &machine.mem.port_writes;
    let mut by_port = std::collections::BTreeMap::new();
    for w in writes {
        *by_port.entry(w.port).or_insert(0usize) += 1;
    }
    println!("port writes: {by_port:04X?}");

    // The command byte says which bytes of the divisor a write to 0x42
    // carries. Assuming the wrong one turns a low-pitched note into a
    // supersonic one.
    println!("\ncommands written to port 0x43:");
    for w in writes.iter().filter(|w| w.port == 0x43) {
        let channel = w.value >> 6;
        let access = (w.value >> 4) & 3;
        let mode = (w.value >> 1) & 7;
        let access_name = match access {
            0 => "latch count",
            1 => "low byte only",
            2 => "high byte only",
            _ => "low then high",
        };
        println!(
            "  {:02X}: channel {channel}, {access_name}, mode {mode}",
            w.value
        );
    }
    println!("\nwrites to port 0x61 (bits 0-1 gate the speaker):");
    for w in writes.iter().filter(|w| w.port == 0x61) {
        println!(
            "  {:02X} at instruction {:>9}  gate {}",
            w.value,
            w.at_instruction,
            if w.value & 0b11 == 0b11 {
                "open"
            } else {
                "shut"
            }
        );
    }
    println!("\nfirst 12 raw writes to port 0x42:");
    for w in writes.iter().filter(|w| w.port == 0x42).take(12) {
        println!("  {:02X}", w.value);
    }

    // Reconstruct the tone sequence: a divisor arrives as two bytes through
    // port 0x42, and the low two bits of 0x61 gate the output.
    let mut divisor: u16 = 0;
    let mut high_next = false;
    let mut gate = false;
    let mut events: Vec<(u64, Option<f32>)> = Vec::new();
    for w in writes {
        match w.port {
            0x43 if w.value >> 6 == 2 => high_next = false,
            0x42 => {
                divisor = if high_next {
                    (divisor & 0x00FF) | ((w.value as u16) << 8)
                } else {
                    (divisor & 0xFF00) | w.value as u16
                };
                high_next = !high_next;
                if gate && divisor != 0 {
                    events.push((w.at_instruction, Some(PIT_HZ / divisor as f32)));
                }
            }
            0x61 => {
                let now = w.value & 0b11 == 0b11;
                if now != gate {
                    gate = now;
                    events.push((
                        w.at_instruction,
                        if gate && divisor != 0 {
                            Some(PIT_HZ / divisor as f32)
                        } else {
                            None
                        },
                    ));
                }
            }
            _ => {}
        }
    }

    println!("\n{} tone changes", events.len());
    let audible = events.iter().filter(|(_, f)| f.is_some()).count();
    println!("{audible} of them turn a tone on");

    println!("\nfirst 24 changes (time in seconds of emulated play):");
    for (at, freq) in events.iter().take(24) {
        let seconds = *at as f32 / INSTRUCTIONS_PER_SECOND;
        match freq {
            Some(hz) => println!("  {seconds:8.3}s  {hz:8.1} Hz"),
            None => println!("  {seconds:8.3}s  silence"),
        }
    }

    // How long each tone lasts, which is what decides whether any of this is
    // audible at all.
    let mut durations = Vec::new();
    for pair in events.windows(2) {
        if pair[0].1.is_some() {
            durations.push((pair[1].0 - pair[0].0) as f32 / INSTRUCTIONS_PER_SECOND);
        }
    }
    if !durations.is_empty() {
        durations.sort_by(|a, b| a.partial_cmp(b).unwrap());
        let total: f32 = durations.iter().sum();
        println!(
            "\ntone lengths: shortest {:.4}s, median {:.4}s, longest {:.4}s, {:.2}s of sound in total",
            durations[0],
            durations[durations.len() / 2],
            durations[durations.len() - 1],
            total
        );
    }
}
