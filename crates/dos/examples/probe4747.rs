//! What the phase turn loop at MAJIK+0x4747 actually does in the session.
//!
//! Runs the golden session with the current ports installed -- the lockstep
//! reference machine's exact configuration -- and reports, per entry of
//! 0x4747: how many records it processes, which decision paths those take,
//! and above all how often the machine blocks for keys while the function is
//! on the stack. The numbers it prints are the ones the WITHDRAWN note on
//! `rules::PHASE_TURN_LOOP` cites.
//!
//!     cargo run -q --release -p dos --example probe4747

use std::path::PathBuf;

const IMAGE: u32 = 0x8100;
const ENTRY: u32 = 0x4747;
const RETURN: u32 = 0x4B4C;

/// Landmarks inside the function, by image offset.
const PROCESS: u32 = 0x476C; // a record matched the phase and is processed
const RESTART: u32 = 0x4B21; // the walk restarts from the list head
const ADVANCE: u32 = 0x4B2D; // the walk steps to the next record
const PLAYER_TURN_CALL: u32 = 0x49D4; // lcall 0C2D:1C36 -- the input pump
const CREATURE_TURN_CALL: u32 = 0x4A15; // lcall 0C2D:1429
const HANDLER_CALLS: [u32; 4] = [0x4909, 0x49B0, 0x4A4D, 0x4A85]; // 54B5:16D1 table

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("boot");
    machine.port_mode = dos::PortMode::Port;
    machine.pinned_seed = Some(0x4D51);

    let mut entries = 0u64;
    let mut returns = 0u64;
    let mut inside = false;
    let mut self_instructions = 0u64;
    let mut processed = 0u64;
    let mut restarts = 0u64;
    let mut advances = 0u64;
    let mut player_calls = 0u64;
    let mut creature_calls = 0u64;
    let mut handler_calls = 0u64;
    let mut blocked_inside = 0u64;
    let mut entries_that_blocked = 0u64;
    let mut this_entry_blocked = false;
    let mut budget_ended_inside = 0u64;

    for key in dos::golden::session() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        let target = machine.instructions + 1_000_000;
        while machine.instructions < target {
            match machine.step() {
                None => {}
                Some(dos::Stop::WaitingForKey) => {
                    if inside {
                        blocked_inside += 1;
                        if !this_entry_blocked {
                            this_entry_blocked = true;
                            entries_that_blocked += 1;
                        }
                    }
                    break;
                }
                Some(stop) => panic!("{stop}"),
            }
            let at = x86_linear(machine.cpu.seg[1], machine.cpu.ip);
            if at < IMAGE {
                continue;
            }
            let off = at - IMAGE;
            if off == ENTRY {
                entries += 1;
                inside = true;
                this_entry_blocked = false;
            }
            if inside {
                match off {
                    RETURN => {
                        returns += 1;
                        inside = false;
                    }
                    PROCESS => processed += 1,
                    RESTART => restarts += 1,
                    ADVANCE => advances += 1,
                    PLAYER_TURN_CALL => player_calls += 1,
                    CREATURE_TURN_CALL => creature_calls += 1,
                    _ => {}
                }
                if HANDLER_CALLS.contains(&off) {
                    handler_calls += 1;
                }
                if (ENTRY..=RETURN).contains(&off) {
                    self_instructions += 1;
                }
            }
        }
        if inside && machine.instructions >= target {
            budget_ended_inside += 1;
        }
    }

    println!("entries {entries}, returns {returns}");
    println!("records processed {processed} (restarts {restarts}, plain advances {advances})");
    println!(
        "player-turn calls {player_calls}, creature-turn calls {creature_calls}, \
         handler-table calls {handler_calls}"
    );
    println!(
        "key blocks while 0x4747 was on the stack: {blocked_inside}, \
         across {entries_that_blocked} of the {entries} entries"
    );
    println!("driver budget ran out while inside: {budget_ended_inside} step(s)");
    println!("self instructions inside 0x4747..0x4B4C: {self_instructions}");
}

fn x86_linear(segment: u16, offset: u16) -> u32 {
    ((segment as u32) << 4) + offset as u32
}
