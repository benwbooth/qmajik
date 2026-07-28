//! Play the game with the ported functions in charge, checking each call
//! against the original as it happens.
//!
//! Every time execution reaches a ported function, the machine runs the
//! original to its return, records what it changed, rewinds, runs the port
//! over the same state, and compares. The game then carries on with the port's
//! result, so a divergence would also show up as the run drifting -- but it
//! gets reported the moment it occurs, with the arguments that caused it.
//!
//!     cargo run -p dos --release --example shadow

use std::collections::BTreeMap;
use std::path::PathBuf;

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    println!("hooks installed:");
    for function in port::PORTED {
        println!(
            "  {:<16} MAJIK+{:#07X} -> {:05X}  ({})",
            function.name,
            function.image_offset,
            dos::hooks::entry_linear(function),
            if function.far {
                "far call"
            } else {
                "near call"
            },
        );
    }

    let script: [(&str, Option<u16>); 13] = [
        ("boot", None),
        ("title", Some(0x1C0D)),
        ("title", Some(0x1C0D)),
        ("menu", Some(0x1C0D)),
        ("start", Some(0x1F73)),
        ("play", Some(0x1C0D)),
        ("play", Some(0x1C0D)),
        ("move h", Some(0x2368)),
        ("move j", Some(0x246A)),
        ("move k", Some(0x256B)),
        ("move l", Some(0x266C)),
        ("move j", Some(0x246A)),
        ("move h", Some(0x2368)),
    ];

    let mut checked: BTreeMap<&'static str, usize> = BTreeMap::new();
    let mut diverged: Vec<dos::hooks::Comparison> = Vec::new();
    let budget_per_step = 1_000_000u64;

    for (label, key) in script {
        if let Some(key) = key {
            machine.push_key(key);
        }
        let mut used = 0u64;
        while used < budget_per_step {
            // A hooked entry point is the signal to compare implementations.
            if let Some(hook) = machine.hook_here() {
                let comparison = machine.shadow_call(&hook);
                *checked.entry(comparison.name).or_default() += 1;
                if !comparison.agreed() && diverged.len() < 20 {
                    diverged.push(comparison);
                }
                used += 1;
                continue;
            }
            if machine.step().is_some() {
                break;
            }
            used += 1;
        }
        let total: usize = checked.values().sum();
        println!("{label:>8}: {total} calls checked so far");
    }

    println!("\ncalls checked, both ways, on real gameplay:");
    for (name, count) in &checked {
        println!("  {name:<16} {count}");
    }

    if diverged.is_empty() {
        println!("\nno divergences: every ported call matched the original");
    } else {
        println!("\n{} divergences:", diverged.len());
        for comparison in &diverged {
            println!("  {}", comparison.name);
            for difference in &comparison.differences {
                println!("      {difference}");
            }
        }
        std::process::exit(1);
    }
}
