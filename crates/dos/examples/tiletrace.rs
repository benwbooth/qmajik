//! Record one tile blit and show exactly what reaches each plane.
//!
//! The dungeon tiles are single-plane masks, so their colour is decided
//! entirely by which planes the driver writes the mask into. This drives the
//! game to the point where it draws the map, records the adapter operations
//! for a moment, and then prints the first contiguous run of writes it finds
//! along with the data each plane received.
//!
//!     cargo run -p dos --release --example tiletrace

use std::path::PathBuf;
use video::EgaEvent;

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    // Reproduce the sequence that is known to reach a drawn map, keeping the
    // same one-million-instruction spacing so the game gets time to settle
    // between keystrokes.
    let settle = 1_000_000;
    machine.run(settle);
    for key in [0x1C0D, 0x1C0D, 0x1C0D, 0x1F73, 0x1C0D, 0x1C0D, 0x2368] {
        machine.push_key(key);
        machine.run(settle);
    }

    // Moving redraws the map, which is when tiles get blitted. Start recording
    // immediately, before the game has a chance to act on the keystroke.
    machine.push_key(0x246A); // j
    machine.mem.start_ega_log(20_000);
    machine.run(settle);
    machine.mem.stop_ega_log();

    let log = machine.mem.ega.log.clone();
    println!("recorded {} adapter operations", log.len());

    // Print a raw window of the recording. Read-modify-write pairs and
    // register programming are interleaved, so the shape is easier to see
    // whole than to detect heuristically.
    let skip: usize = std::env::var("SKIP")
        .ok()
        .and_then(|v| v.parse().ok())
        .unwrap_or(0);
    let count: usize = std::env::var("COUNT")
        .ok()
        .and_then(|v| v.parse().ok())
        .unwrap_or(60);
    // Optionally jump to the first write that selects individual planes,
    // which is the signature of a tile blit rather than line drawing.
    // Summarise what the CPU actually supplies on plane-selective writes.
    // If the data is all zero, the mask never reaches the screen.
    let mut nonzero = 0usize;
    let mut zero = 0usize;
    for e in &log {
        if let EgaEvent::Write { cpu, map_mask, .. } = e {
            if *map_mask != 0x0F {
                if *cpu == 0 {
                    zero += 1
                } else {
                    nonzero += 1
                }
            }
        }
    }
    println!("plane-selective writes: {nonzero} with data, {zero} with zero");

    let start = if std::env::var_os("FIND_DATA").is_some() {
        log.iter()
            .position(|e| {
                matches!(e, EgaEvent::Write { map_mask, cpu, .. } if *map_mask != 0x0F && *cpu != 0)
            })
            .map(|i| i.saturating_sub(8))
            .unwrap_or(0)
    } else if std::env::var_os("FIND_PLANE_WRITE").is_some() {
        log.iter()
            .position(|e| matches!(e, EgaEvent::Write { map_mask, .. } if *map_mask != 0x0F))
            .map(|i| i.saturating_sub(10))
            .unwrap_or(0)
    } else {
        skip
    };
    println!("--- from event {start} ---");
    for event in log.iter().skip(start).take(count) {
        print_event(event);
    }
}

fn print_event(event: &EgaEvent) {
    match event {
        EgaEvent::Port { port, value } => {
            let what = match port {
                0x3C4 => "seq index",
                0x3C5 => "seq data",
                0x3CE => "gfx index",
                0x3CF => "gfx data",
                0x3C0 => "attribute",
                _ => "?",
            };
            println!("  port {port:03X} <- {value:02X}   ({what})");
        }
        EgaEvent::Read {
            offset,
            returned,
            latches,
        } => {
            println!("  read  @{offset:05X} -> {returned:02X}  latches {latches:02X?}");
        }
        EgaEvent::Write {
            offset,
            cpu,
            mode,
            map_mask,
            enable_set_reset,
            set_reset,
            bit_mask,
            planes_after,
        } => {
            println!(
                "  write @{offset:05X} cpu={cpu:02X} mode={mode} map={map_mask:02X} \
                 esr={enable_set_reset:02X} sr={set_reset:02X} bm={bit_mask:02X} \
                 -> planes {planes_after:02X?}"
            );
        }
    }
}
