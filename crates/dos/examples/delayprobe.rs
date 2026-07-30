//! What does one emulated delay(10) cost when a port drives it via call_far?
use std::path::PathBuf;

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read");
    let mut machine = dos::Machine::boot(&exe, root).expect("boot");
    machine.port_mode = dos::PortMode::Emulate;
    for (step, key) in dos::golden::session().enumerate() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        let before = std::time::Instant::now();
        match machine.run(1_000_000) {
            dos::Stop::Budget | dos::Stop::WaitingForKey => {}
            stop => panic!("{stop}"),
        }
        let took = before.elapsed();
        if took.as_millis() > 400 {
            eprintln!("key {step}: {}ms", took.as_millis());
        }
    }
    eprintln!("session completed");
    eprintln!(
        "records ever made: {}, arena offset: {:04X}",
        machine.mem.read16(0x5_13D0 + 0x8100),
        machine.mem.read16(0x4_C590 + 0x8100),
    );
    machine.port_mode = dos::PortMode::Port;
    // take_record, driven directly: three calls, watching the cost of each.
    for round in 0..3 {
        let before_i = machine.instructions;
        machine.call_far(0x3B8F, 0x000B);
        println!(
            "take_record #{round}: {} instructions, DX:AX={:04X}:{:04X}",
            machine.instructions - before_i,
            machine.cpu.gpr[2],
            machine.cpu.gpr[0],
        );
    }
}
