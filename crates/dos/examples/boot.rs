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

    let stop = machine.run(50_000_000);
    println!("\nstopped after {} instructions", machine.instructions);
    println!("  {stop}");
    println!("  now at {}", machine.location());

    if !machine.mem.port_writes.is_empty() {
        println!("  {} port writes", machine.mem.port_writes.len());
    }
}
