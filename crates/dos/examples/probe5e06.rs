//! Why the player-turn dispatcher at MAJIK+0x5E06 stays emulated.
//!
//! Runs the golden session with the current ports installed -- the lockstep
//! reference machine's exact configuration -- and reports what the function
//! actually does: how often it is entered, where its own instructions go,
//! where the machine blocks for keys and from which call site, and how the
//! between-key blink spin interacts with the driver's key budget. The numbers
//! it prints are the ones the WITHDRAWN note on `rules::PLAYER_TURN` cites.
//!
//!     cargo run -q --release -p dos --example probe5e06

use std::path::PathBuf;

const IMAGE: u32 = 0x8100;
const ENTRY: u32 = 0x5E06;
const END: u32 = 0x66F1;

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("boot");
    machine.port_mode = dos::PortMode::Port;
    machine.pinned_seed = Some(0x4D51);

    // Sub-regions of the function, by image offset.
    let buckets = [
        ("entry 5E06-5F1B", 0x5E06u32, 0x5F1C),
        ("loophead 5F1C-5F33", 0x5F1C, 0x5F34),
        ("blink 5F34-6059", 0x5F34, 0x605A),
        ("kbhit 605A-606A", 0x605A, 0x606B),
        ("read+switch 606B-6160", 0x606B, 0x6161),
        ("cases 6161-6666", 0x6161, 0x6667),
        ("tail 6667-66F0", 0x6667, END),
    ];
    let mut counts = [0u64; 7];
    let mut entries = 0u64;
    let mut exits = 0u64;
    let mut blink_cycles = 0u64;
    let mut kbhit_polls = 0u64;
    let mut dispatcher_reads = 0u64;
    let mut blocked: Vec<String> = Vec::new();

    for (step_index, key) in dos::golden::session().enumerate() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        let target = machine.instructions + 1_000_000;
        let mut stop_reason = "budget";
        // Per-step control-flow landmarks inside 0x5E06.
        let mut landmarks = [0u64; 6];
        const LANDMARKS: [(u32, &str); 6] = [
            (0x5F1C, "loophead"),
            (0x5F34, "blinkstart"),
            (0x605A, "poll"),
            (0x606B, "read"),
            (0x665B, "default"),
            (0x6667, "tail"),
        ];
        while machine.instructions < target {
            match machine.step() {
                None => {}
                Some(dos::Stop::WaitingForKey) => {
                    let at = x86_linear(machine.cpu.seg[1], machine.cpu.ip);
                    // The blocked call has stacked its far return address.
                    let sp = machine.cpu.gpr[4];
                    let ss = machine.cpu.seg[2];
                    let rip = machine.mem.read16(x86_linear(ss, sp));
                    let rcs = machine.mem.read16(x86_linear(ss, sp.wrapping_add(2)));
                    let ret = x86_linear(rcs, rip);
                    blocked.push(format!(
                        "step {step_index}: blocked at image +{:X}, called from image +{:X}",
                        at - IMAGE,
                        ret - IMAGE,
                    ));
                    stop_reason = "waiting";
                    break;
                }
                Some(stop) => panic!("{stop}"),
            }
            let at = x86_linear(machine.cpu.seg[1], machine.cpu.ip);
            if at >= IMAGE {
                let off = at - IMAGE;
                if off == ENTRY {
                    entries += 1;
                    blocked.push(format!("step {step_index}: ENTERED 0x5E06"));
                }
                if off == 0x66F0 {
                    exits += 1;
                    blocked.push(format!("step {step_index}: RETURNED from 0x5E06"));
                }
                if off == 0x5F34 {
                    blink_cycles += 1;
                }
                if off == 0x605A {
                    kbhit_polls += 1;
                }
                if off == 0x606B {
                    dispatcher_reads += 1;
                }
                for (i, (mark, _)) in LANDMARKS.iter().enumerate() {
                    if off == *mark {
                        landmarks[i] += 1;
                    }
                }
                if (ENTRY..END).contains(&off) {
                    for (i, (_, lo, hi)) in buckets.iter().enumerate() {
                        if (*lo..*hi).contains(&off) {
                            counts[i] += 1;
                            break;
                        }
                    }
                }
            }
        }
        if stop_reason == "budget" {
            let at = x86_linear(machine.cpu.seg[1], machine.cpu.ip);
            blocked.push(format!(
                "step {step_index}: budget exhausted at image +{:X}",
                at.wrapping_sub(IMAGE)
            ));
        }
        if landmarks.iter().any(|&n| n > 0) {
            let list: Vec<String> = LANDMARKS
                .iter()
                .zip(landmarks)
                .filter(|(_, n)| *n > 0)
                .map(|((_, name), n)| format!("{name}={n}"))
                .collect();
            blocked.push(format!("step {step_index}: flow {}", list.join(" ")));
        }
    }

    println!("entries {entries}, retf reached {exits}");
    println!(
        "blink cycles {blink_cycles}, kbhit polls {kbhit_polls}, dispatcher reads {dispatcher_reads}"
    );
    // The two delay-loop bounds, from the settings block at segment 0x59A4.
    let settings = IMAGE + 0x5_1940;
    println!(
        "delay loop bounds: [0x10]={} [0x12]={}",
        machine.mem.read16(settings + 0x10),
        machine.mem.read16(settings + 0x12)
    );
    let total: u64 = counts.iter().sum();
    println!("self instructions inside 0x5E06..0x66F1: {total}");
    for (i, (name, _, _)) in buckets.iter().enumerate() {
        println!("  {name:24} {:12}", counts[i]);
    }
    println!("blocked stops: {}", blocked.len());
    for line in blocked.iter().take(80) {
        println!("  {line}");
    }
}

fn x86_linear(segment: u16, offset: u16) -> u32 {
    ((segment as u32) << 4) + offset as u32
}
