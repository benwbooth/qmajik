//! Why the target picker at MAJIK+0x1C04E stays emulated.
//!
//! Runs the golden session with the current ports installed -- the lockstep
//! reference machine's exact configuration -- and reports what the function
//! does with the keyboard: how often it is entered, how many keys it reads at
//! each of its own read sites, and how often the machine blocks for a key or
//! runs out of the driver's per-step budget while the function is on the
//! stack. The numbers it prints are the ones the WITHDRAWN note on
//! `rules::TARGET_PICKER` cites.
//!
//!     cargo run -q --release -p dos --example probe1c04e

use std::path::PathBuf;

const IMAGE: u32 = 0x8100;
const ENTRY: u32 = 0x1C04E;

/// The function's own keyboard sites, by image offset: the picker's poll
/// (read_bios_key(1) at 1C23B), and its three read_key calls -- the pick
/// dispatcher at 1C248 and the two confirmation prompts at 1D81B and 1DD43.
const POLL: u32 = 0x1C23B;
const READS: [u32; 3] = [0x1C248, 0x1D81B, 0x1DD43];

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
    // The body is discontiguous -- the key switch jumps across neighbouring
    // functions to case bodies -- so being inside is tracked by the far
    // return address the caller stacked, exactly as the shadow harness does.
    let mut watching: Option<(u16, u16, u16)> = None;
    let mut polls = 0u64;
    let mut reads = [0u64; 3];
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
                    if watching.is_some() {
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
            if off == ENTRY && watching.is_none() {
                entries += 1;
                this_entry_blocked = false;
                let sp = machine.cpu.gpr[4];
                let ss = machine.cpu.seg[2];
                let rip = machine.mem.read16(x86_linear(ss, sp));
                let rcs = machine.mem.read16(x86_linear(ss, sp.wrapping_add(2)));
                watching = Some((rcs, rip, sp.wrapping_add(4)));
            } else if let Some((rcs, rip, settled)) = watching {
                if machine.cpu.seg[1] == rcs
                    && machine.cpu.ip == rip
                    && machine.cpu.gpr[4] == settled
                {
                    returns += 1;
                    watching = None;
                    continue;
                }
                if off == POLL {
                    polls += 1;
                }
                for (i, read) in READS.iter().enumerate() {
                    if off == *read {
                        reads[i] += 1;
                    }
                }
            }
        }
        if watching.is_some() && machine.instructions >= target {
            budget_ended_inside += 1;
        }
    }

    println!("entries {entries}, returns {returns}");
    println!("keyboard polls at 1C23B: {polls}");
    println!(
        "read_key calls: pick dispatcher {}, prompt 1D81B {}, prompt 1DD43 {}",
        reads[0], reads[1], reads[2]
    );
    println!(
        "key blocks while 0x1C04E was on the stack: {blocked_inside}, \
         across {entries_that_blocked} of the {entries} entries"
    );
    println!("driver budget ran out while inside: {budget_ended_inside} step(s)");
}

fn x86_linear(segment: u16, offset: u16) -> u32 {
    ((segment as u32) << 4) + offset as u32
}
