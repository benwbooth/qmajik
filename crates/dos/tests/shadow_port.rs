//! Every ported function must agree with the original it replaces.
//!
//! This is the check the whole approach rests on, so it runs as a test rather
//! than as something someone remembers to invoke. The game is played through a
//! fixed script; each time execution reaches a ported function the machine runs
//! the original to its return, records what it changed, rewinds, runs the port
//! over the same state, and compares the returned value, the registers the
//! calling convention preserves, where control went, and every byte of memory
//! either of them altered.
//!
//! The inputs are whatever the game itself produces. Nothing here invents
//! arguments, which is the difference between this and the earlier attempts
//! that verified ports against synthesised environments and were wrong.

use std::collections::BTreeMap;
use std::path::PathBuf;

fn game_root() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../original/game/qmajik")
}

#[test]
fn ported_functions_agree_with_the_original() {
    let root = game_root();
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    // Enough of a session to reach the dungeon and take a few turns, which is
    // what exercises the generator heavily.
    let script = [
        None,
        Some(0x1C0D),
        Some(0x1C0D),
        Some(0x1C0D),
        Some(0x1F73),
        Some(0x1C0D),
        Some(0x1C0D),
        Some(0x2368),
        Some(0x246A),
    ];

    let mut checked: BTreeMap<&'static str, usize> = BTreeMap::new();
    let mut failures: Vec<String> = Vec::new();

    for key in script {
        if let Some(key) = key {
            machine.push_key(key);
        }
        let mut used = 0u64;
        while used < 1_000_000 {
            if let Some(hook) = machine.hook_here() {
                let comparison = machine.shadow_call(&hook);
                *checked.entry(comparison.name).or_default() += 1;
                if !comparison.agreed() && failures.len() < 10 {
                    failures.push(format!(
                        "{}: {}",
                        comparison.name,
                        comparison.differences.join("; ")
                    ));
                }
                used += 1;
                continue;
            }
            if machine.step().is_some() {
                break;
            }
            used += 1;
        }
    }

    assert!(
        failures.is_empty(),
        "ported functions diverged from the original:\n  {}",
        failures.join("\n  ")
    );

    // A run that checked nothing would pass vacuously, which is precisely the
    // failure mode this project exists to avoid.
    let total: usize = checked.values().sum();
    assert!(
        total > 1_000,
        "expected the script to exercise the ports heavily, but only {total} calls were checked: {checked:?}"
    );
}

#[test]
fn every_ported_function_is_reachable_in_the_loaded_image() {
    // A port that is never wired up is worse than no port: it looks like
    // progress and does nothing. The addresses are checked against the image
    // rather than trusted.
    let root = game_root();
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let loaded = dos::load(&exe, dos::hooks::IMAGE_SEGMENT).expect("load");

    assert!(!port::PORTED.is_empty(), "nothing is ported");
    for function in port::PORTED {
        assert!(
            (function.image_offset as usize) < loaded.image.len(),
            "{} points outside the load image at {:#07X}",
            function.name,
            function.image_offset
        );
    }
}
