//! Where does the session with take_record ported first leave the rails?
//! Two machines run the golden session key by key -- one with every port
//! but take_record, one with every port -- and the record-keeping counters
//! are compared after each key.
use std::path::PathBuf;

const IMAGE: u32 = 0x8100;
const RECORDS_EVER_MADE: u32 = 0x5_13D0;
const SPARE_COUNT_A: u32 = 0x5_13CE;
const SPARE_COUNT_B: u32 = 0x5_1588;
const GAME_CLOCK: u32 = 0x4_068E;
const RANDOM_SEED: u32 = 0x5_3400;

fn counters(machine: &dos::Machine) -> [u32; 5] {
    [
        machine.mem.read16(RECORDS_EVER_MADE + IMAGE) as u32,
        machine.mem.read16(SPARE_COUNT_A + IMAGE) as u32,
        machine.mem.read16(SPARE_COUNT_B + IMAGE) as u32,
        machine.mem.read16(GAME_CLOCK + IMAGE) as u32,
        machine.mem.read16(RANDOM_SEED + IMAGE) as u32
            | (machine.mem.read16(RANDOM_SEED + IMAGE + 2) as u32) << 16,
    ]
}

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read");
    let mut reference = dos::Machine::boot(&exe, root.clone()).expect("boot");
    let mut candidate = dos::Machine::boot(&exe, root).expect("boot");
    for machine in [&mut reference, &mut candidate] {
        machine.port_mode = dos::PortMode::Port;
        machine.pinned_seed = Some(0x4D51);
    }
    reference.port_filter = Some(
        dos::PORTED
            .iter()
            .map(|f| f.name)
            .filter(|n| *n != "take_record")
            .collect(),
    );
    for (step, key) in dos::golden::session().enumerate() {
        for machine in [&mut reference, &mut candidate] {
            if let Some(key) = key {
                machine.push_key(key);
            }
            match machine.run(1_000_000) {
                dos::Stop::Budget | dos::Stop::WaitingForKey => {}
                stop => panic!("{stop}"),
            }
        }
        let (a, b) = (counters(&reference), counters(&candidate));
        println!(
            "key {step}: made {:04X}/{:04X} seed {:08X}/{:08X} instr {}/{} ticks {}/{}",
            a[0],
            b[0],
            a[4],
            b[4],
            reference.instructions,
            candidate.instructions,
            reference.instructions / reference.instructions_per_tick,
            candidate.instructions / candidate.instructions_per_tick,
        );
        if a != b {
            println!("counters diverge: {a:04X?} vs {b:04X?}");
            return;
        }
    }
    println!("sessions agree throughout: {:04X?}", counters(&reference));
}
