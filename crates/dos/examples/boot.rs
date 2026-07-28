//! Boot MAJIK.EXE and report where it stops.
//!
//! This is the working tool for building out the DOS layer: run it, read the
//! call it could not service, implement that call, run it again. Because
//! unimplemented calls abort loudly instead of returning a plausible value,
//! the binary itself dictates the order the work gets done in.
//!
//!     cargo run -p dos --example boot

fn main() {
    let path = concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik/MAJIK.EXE"
    );
    let exe = std::fs::read(path).unwrap_or_else(|e| panic!("read {path}: {e}"));

    let root = std::path::PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");
    println!(
        "loaded: entry {:04X}:{:04X}, stack {:04X}:{:04X}",
        machine.cpu.seg[1], machine.cpu.ip, machine.cpu.seg[2], machine.cpu.gpr[4]
    );

    // Sample where execution is over time. A game that is working moves
    // through different code; one that is wedged does not.
    let mut samples: std::collections::BTreeMap<u16, usize> = std::collections::BTreeMap::new();
    let mut stop = None;
    let budget: u64 = std::env::var("BUDGET")
        .ok()
        .and_then(|v| v.parse().ok())
        .unwrap_or(200_000_000);
    for i in 0..budget {
        if let Some(s) = machine.step() {
            stop = Some(s);
            break;
        }
        if i % 100_000 == 0 {
            *samples.entry(machine.cpu.seg[1]).or_default() += 1;
        }
    }
    let stop = stop.unwrap_or(dos::Stop::Budget);
    println!("  code segments visited: {samples:04X?}");

    let pixels = machine.mem.ega.to_indexed(640, 350);
    let lit = pixels.iter().filter(|p| **p != 0).count();
    println!(
        "  video mode {:02X}, {lit} of {} pixels non-black",
        machine.video_mode,
        pixels.len()
    );
    println!("\nstopped after {} instructions", machine.instructions);
    println!("  {stop}");
    println!("  now at {}", machine.location());

    // Dump what is on screen so it can actually be looked at.
    let mut ppm = b"P6\n640 350\n255\n".to_vec();
    for p in &pixels {
        let attribute = machine.mem.ega.palette[(*p & 0x0F) as usize];
        let (r, g, b) = video::attribute_to_rgb(attribute);
        ppm.extend_from_slice(&[r, g, b]);
    }
    let out = std::env::var("SCREENSHOT").unwrap_or_else(|_| "screen.ppm".into());
    std::fs::write(&out, ppm).expect("write screenshot");
    println!("  wrote {out}");

    if !machine.mem.port_writes.is_empty() {
        let mut by_port = std::collections::BTreeMap::new();
        for w in &machine.mem.port_writes {
            *by_port.entry(w.port).or_insert(0usize) += 1;
        }
        println!("  port writes: {by_port:04X?}");
    }
    if !machine.mem.unhandled_port_reads.is_empty() {
        let mut by_port = std::collections::BTreeMap::new();
        for p in &machine.mem.unhandled_port_reads {
            *by_port.entry(*p).or_insert(0usize) += 1;
        }
        println!("  port reads:  {by_port:04X?}");
    }
    println!(
        "  console: {:?}",
        String::from_utf8_lossy(&machine.dos.console)
    );
}
