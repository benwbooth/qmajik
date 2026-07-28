//! Drive the game through a scripted session and save what it draws.
//!
//! This is how the game gets checked without a display attached, and it is the
//! shape the golden-run harness will take later: a fixed key script, a fixed
//! clock, and screenshots at known points. Because everything is
//! deterministic, the same script always produces the same frames.
//!
//!     cargo run -p dos --release --example session -- out/

use std::path::PathBuf;

const WIDTH: usize = 640;
const HEIGHT: usize = 350;

/// Instructions to run between scripted keystrokes: roughly two seconds of
/// emulated time at the machine's nominal speed.
const SETTLE: u64 = 1_000_000;

fn main() {
    let out = PathBuf::from(std::env::args().nth(1).unwrap_or_else(|| ".".into()));
    std::fs::create_dir_all(&out).expect("create output directory");

    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    // Enter, then a few likely menu choices. The point is to prove input
    // reaches the game and changes what it draws, not to play well.
    let script: [(&str, Option<u16>); 10] = [
        ("00-boot", None),
        ("01-title", Some(0x1C0D)),
        ("02-title", Some(0x1C0D)),
        ("03-menu", Some(0x1C0D)),
        ("04-start", Some(0x1F73)),
        ("05-playing", Some(0x1C0D)),
        ("06-playing", Some(0x1C0D)),
        // Movement is vi-style: h, j, k, l.
        ("07-move-h", Some(0x2368)),
        ("08-move-j", Some(0x246A)),
        ("09-move-k", Some(0x256B)),
    ];

    for (label, key) in script {
        if let Some(key) = key {
            machine.push_key(key);
        }
        let stop = machine.run(SETTLE);
        let lit = save(&machine, &out, label);
        println!(
            "{label}: {lit} pixels lit after {} instructions ({stop})",
            machine.instructions
        );
        if matches!(stop, dos::Stop::Exited(_) | dos::Stop::Cpu(_)) {
            println!("  stopping: {stop}");
            break;
        }
    }
}

fn save(machine: &dos::Machine, out: &std::path::Path, label: &str) -> usize {
    let pixels = machine.mem.ega.to_indexed(WIDTH, HEIGHT);
    let mut ppm = format!("P6\n{WIDTH} {HEIGHT}\n255\n").into_bytes();
    for p in &pixels {
        let attribute = machine.mem.ega.palette[(*p & 0x0F) as usize];
        let (r, g, b) = video::attribute_to_rgb(attribute);
        ppm.extend_from_slice(&[r, g, b]);
    }
    std::fs::write(out.join(format!("{label}.ppm")), ppm).expect("write frame");
    pixels.iter().filter(|p| **p != 0).count()
}
