//! Verify the message printer and its scroller without hunting for a
//! five-message turn.
//!
//! The golden script never fills the message area, so the scroll path -- the
//! one that took the host down when it was wrong -- never runs under the other
//! checks. This boots the game, then calls the printer directly, eight times,
//! which forces the wrap and the scroll deterministically. Run once emulated
//! and once ported, the end states must agree byte for byte where it matters:
//! the screen, the line counter, and the last width.
//!
//!     cargo run -p dos --release --example printer

use std::path::PathBuf;

/// The printer's true entry, and a string long enough to wrap.
const PRINTER_SEGMENT: u16 = 0x0F5E;
const PRINTER_OFFSET: u16 = 0x030B;
const TEXT_SEGMENT: u16 = 0x4867;
const TEXT_OFFSET: u16 = 0x198; // "your footsteps awoke the monster"
/// Fed before each call so a scroll that pauses has its key.
const ENTER: u16 = 0x1C0D;
/// Watched state, as linear addresses.
const MESSAGE_LINE: u32 = 0x4_06A9 + 0x8100;
const LAST_WIDTH: u32 = 0x4_0A04 + 0x8100;

fn run(mode: dos::PortMode) -> (u16, u16, usize, u64) {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");
    machine.port_mode = mode;

    for key in dos::golden::session() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        match machine.run(1_000_000) {
            dos::Stop::Budget | dos::Stop::WaitingForKey => {}
            stop => panic!("{mode:?}: session stopped early: {stop}"),
        }
    }

    for _ in 0..8 {
        machine.push_key(ENTER);
        // The printer takes one far-pointer argument, pushed by hand the way
        // its callers push it, and removed afterwards the way they remove it.
        let ss = machine.cpu.seg[2];
        let settled = machine.cpu.gpr[4];
        for value in [TEXT_SEGMENT, TEXT_OFFSET] {
            machine.cpu.gpr[4] = machine.cpu.gpr[4].wrapping_sub(2);
            let at = (u32::from(ss) << 4) + u32::from(machine.cpu.gpr[4]);
            machine.mem.write16(at, value);
        }
        machine.call_far(PRINTER_SEGMENT, PRINTER_OFFSET);
        machine.cpu.gpr[4] = settled;
    }

    let line = machine.mem.read16(MESSAGE_LINE);
    let width = machine.mem.read16(LAST_WIDTH);
    let (w, h) = machine.mem.ega.resolution();
    let pixels = machine.mem.ega.to_indexed(w, h);
    let lit = pixels.iter().filter(|p| **p != 0).count();
    let mut hash = 0xcbf2_9ce4_8422_2325u64;
    for p in &pixels {
        hash ^= u64::from(*p);
        hash = hash.wrapping_mul(0x100_0000_01b3);
    }
    (line, width, lit, hash)
}

fn main() {
    let emulated = run(dos::PortMode::Emulate);
    let ported = run(dos::PortMode::Port);
    println!("               emulated             ported");
    println!("line           {:>8}       {:>12}", emulated.0, ported.0);
    println!("last width     {:>8}       {:>12}", emulated.1, ported.1);
    println!("pixels lit     {:>8}       {:>12}", emulated.2, ported.2);
    println!("screen hash    {:>16x}   {:>16x}", emulated.3, ported.3);
    if emulated == ported {
        println!("\nthe printer and scroller agree, scroll path included");
    } else {
        println!("\nTHE PAIR DISAGREES");
        std::process::exit(1);
    }
}
