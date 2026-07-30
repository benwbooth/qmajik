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
    // The trill with the session's own biggest arguments, driven directly.
    let before_i = machine.instructions;
    let before_w = machine.mem.port_writes.len();
    let ss = machine.cpu.seg[2];
    let settled = machine.cpu.gpr[4];
    for value in [35u16, 10, 9500, 9000] {
        machine.cpu.gpr[4] = machine.cpu.gpr[4].wrapping_sub(2);
        let at = (u32::from(ss) << 4) + u32::from(machine.cpu.gpr[4]);
        machine.mem.write16(at, value);
    }
    machine.call_far(0x3E35, 0x1CDE);
    machine.cpu.gpr[4] = settled;
    println!(
        "trill(9000,9500,10,35): {} instructions, {} port writes",
        machine.instructions - before_i,
        machine.mem.port_writes.len() - before_w
    );
}
