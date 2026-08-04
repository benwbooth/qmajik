//! Full-memory comparison for the one hook shadow cannot dry-run.
//!
//! furnish_world_tables replaces the opening stretch of `main`, which never
//! returns -- so the shadow harness skips comparing it, and a missed write
//! survives to surface as some other port's divergence half a session later
//! (which is exactly how it was found). This probe runs the stretch both ways
//! between its entry (0x41E1) and its resume point (0x443B), journalling
//! every write, and prints each address where the two journals disagree.
//!
//!     cargo run -q --release -p dos --example furnishprobe
use std::collections::BTreeMap;
use std::path::PathBuf;

const ENTRY: u32 = 0x0_41E1;
const RESUME: u32 = 0x0_443B;
const IMAGE_SEGMENT: u16 = dos::machine::PSP_SEGMENT + 0x10;

fn net(journal: &[(u32, u8, u8)]) -> BTreeMap<u32, u8> {
    let mut first_old: BTreeMap<u32, u8> = BTreeMap::new();
    let mut last_new: BTreeMap<u32, u8> = BTreeMap::new();
    for (at, old, new) in journal {
        first_old.entry(*at).or_insert(*old);
        last_new.insert(*at, *new);
    }
    last_new
        .into_iter()
        .filter(|(at, new)| first_old.get(at) != Some(new))
        .collect()
}

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read");
    let mut machine = dos::Machine::boot(&exe, root).expect("boot");
    let base = ((IMAGE_SEGMENT as u32) << 4) as u32;

    // Reach the hook address under emulation.
    while ((machine.cpu.seg[1] as u32) << 4) + machine.cpu.ip as u32 != base + ENTRY {
        if let Some(stop) = machine.step() {
            panic!("stopped before the entry: {stop}");
        }
    }

    let cpu = machine.cpu.clone();
    let dos_state = machine.dos.clone();

    // The original, to the resume point.
    machine.mem.begin_journal();
    while ((machine.cpu.seg[1] as u32) << 4) + machine.cpu.ip as u32 != base + RESUME {
        if let Some(stop) = machine.step() {
            panic!("original stopped early: {stop}");
        }
    }
    let original_cpu = machine.cpu.clone();
    let original = machine.mem.take_journal();
    machine.mem.rollback(&original);
    machine.cpu = cpu;
    machine.dos = dos_state;

    // The port, through its hook.
    machine.port_mode = dos::PortMode::Port;
    machine.mem.begin_journal();
    let before = machine.instructions;
    while ((machine.cpu.seg[1] as u32) << 4) + machine.cpu.ip as u32 != base + RESUME {
        if let Some(stop) = machine.step() {
            panic!("port stopped early: {stop}");
        }
    }
    let port_cpu = machine.cpu.clone();
    let ported = machine.mem.take_journal();

    let (a, b) = (net(&original), net(&ported));
    let mut differences = 0;
    for (at, value) in &a {
        match b.get(at) {
            Some(v) if v == value => {}
            Some(v) => {
                println!("{at:05X}: original {value:02X}, port {v:02X}");
                differences += 1;
            }
            None => {
                println!("{at:05X}: original {value:02X}, port left it alone");
                differences += 1;
            }
        }
    }
    for at in b.keys() {
        if !a.contains_key(at) {
            println!(
                "{at:05X}: port wrote {:02X} where the original did not",
                b[at]
            );
            differences += 1;
        }
    }
    for (name, o, p) in [
        ("ax", original_cpu.gpr[0], port_cpu.gpr[0]),
        ("bx", original_cpu.gpr[3], port_cpu.gpr[3]),
        ("cx", original_cpu.gpr[1], port_cpu.gpr[1]),
        ("dx", original_cpu.gpr[2], port_cpu.gpr[2]),
        ("si", original_cpu.gpr[6], port_cpu.gpr[6]),
        ("di", original_cpu.gpr[7], port_cpu.gpr[7]),
        ("sp", original_cpu.gpr[4], port_cpu.gpr[4]),
        ("bp", original_cpu.gpr[5], port_cpu.gpr[5]),
        ("flags", original_cpu.flags, port_cpu.flags),
        ("ds", original_cpu.seg[3], port_cpu.seg[3]),
        ("es", original_cpu.seg[0], port_cpu.seg[0]),
        ("ss", original_cpu.seg[2], port_cpu.seg[2]),
    ] {
        if o != p {
            println!("{name}: original {o:04X}, port {p:04X}");
            differences += 1;
        }
    }
    println!(
        "{differences} differences; original spent {}, port charged {}",
        original.len(),
        machine.instructions - before
    );
}
