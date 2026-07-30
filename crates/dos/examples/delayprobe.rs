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
    for key in dos::golden::session() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        match machine.run(1_000_000) {
            dos::Stop::Budget | dos::Stop::WaitingForKey => {}
            stop => panic!("{stop}"),
        }
    }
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
