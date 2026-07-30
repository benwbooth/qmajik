//! The strictest per-function gate: two machines run the whole golden
//! session key by key -- one with every port except the one under test, one
//! with every port -- and must agree on the record-keeping counters, the RNG
//! state, and the *exact instruction count* at every key.
//!
//! Zero instruction drift is the point. A port charged any constant other
//! than the exact price of the path it took shifts the clock, a timer read
//! lands on the other side of a tick, and the game seeds itself a different
//! dungeon while every per-call comparison stays clean. A multi-path
//! function passes this gate only by declaring `set_cost` per path.
//!
//!     PROBE=function_name cargo run -q --release -p dos --example lockstep
use std::path::PathBuf;

const IMAGE: u32 = 0x8100;
/// How many rounds of walking the lagging machine forward are attempted
/// before the boundary is compared as it stands. One suffices when the two
/// runs are identical; the bound only stops a diverged pair looping.
const CATCH_UP_ROUNDS: u32 = 32;
const RECORDS_EVER_MADE: u32 = 0x5_13D0;
const SPARE_RECORD_COUNT: u32 = 0x5_1588;
const GAME_CLOCK: u32 = 0x4_068E;
const RANDOM_SEED: u32 = 0x5_3400;

fn counters(machine: &dos::Machine) -> [u32; 4] {
    [
        machine.mem.read16(RECORDS_EVER_MADE + IMAGE) as u32,
        machine.mem.read16(SPARE_RECORD_COUNT + IMAGE) as u32,
        machine.mem.read16(GAME_CLOCK + IMAGE) as u32,
        machine.mem.read16(RANDOM_SEED + IMAGE) as u32
            | (machine.mem.read16(RANDOM_SEED + IMAGE + 2) as u32) << 16,
    ]
}

fn main() {
    let name = std::env::var("PROBE").expect("set PROBE=<ported function name>");
    assert!(
        dos::PORTED.iter().any(|f| f.name == name),
        "{name} is not in the ported table"
    );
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
            .filter(|n| **n != name)
            .collect(),
    );
    let mut clean = true;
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
        // A ported call is atomic: the whole of it runs inside one step. A
        // call bigger than the slice therefore carries the candidate past the
        // boundary where the reference, still emulating the same function, can
        // pause inside it -- and comparing there would sample two different
        // moments of one identical run, inventing differences the way any
        // fixed budget samples a turn-based game mid-turn. So whichever
        // machine stopped short is walked forward to the leader's exact
        // instruction count first. Every point the candidate can stop at, the
        // reference can stop at too, so a healthy pair converges exactly; a
        // pair that cannot converge, or that converges to different states,
        // fails the comparison below with the same evidence as ever.
        for _ in 0..CATCH_UP_ROUNDS {
            let target = reference.instructions.max(candidate.instructions);
            let behind = if reference.instructions < target {
                &mut reference
            } else if candidate.instructions < target {
                &mut candidate
            } else {
                break;
            };
            match behind.run(target - behind.instructions) {
                dos::Stop::Budget | dos::Stop::WaitingForKey => {}
                stop => panic!("{stop}"),
            }
        }
        let (a, b) = (counters(&reference), counters(&candidate));
        let drift = candidate.instructions as i64 - reference.instructions as i64;
        if a != b || drift != 0 {
            println!("key {step}: counters {a:08X?} vs {b:08X?}, drift {drift}");
            clean = false;
        }
    }
    let calls = candidate.ported_calls.get(name.as_str()).copied().unwrap_or(0);
    if clean {
        println!("{name}: lockstep holds across the session ({calls} calls, zero drift)");
    } else {
        println!("{name}: LOCKSTEP BROKEN ({calls} calls) -- see lines above");
        std::process::exit(1);
    }
}
