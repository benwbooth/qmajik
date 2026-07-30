//! Hunt a dungeon that exposes the run_tag_through_items handler path.
//!
//! The shadow gate caught the ported chain missing a handler write once, on a
//! dungeon a since-shifted verify timeline no longer builds. The game's own
//! dungeons are a function of the seed, so this pins a series of seeds and
//! runs the tag chain in verify mode over each, reporting any seed whose
//! dungeon makes the original and the port disagree -- which pins the bug to
//! a reproducible case instead of a memory of one.
//!
//!     cargo run -q --release -p dos --example seedsweep
use std::path::PathBuf;

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read");
    let seeds: Vec<u16> = std::env::var("SEEDS")
        .map(|s| s.split(',').filter_map(|x| x.parse().ok()).collect())
        .unwrap_or_else(|_| (0..8).map(|i| 0x1111u16.wrapping_mul(i + 1)).collect());

    for seed in seeds {
        let mut machine = dos::Machine::boot(&exe, root.clone()).expect("boot");
        machine.port_mode = dos::PortMode::Verify;
        machine.pinned_seed = Some(seed);
        machine.port_filter = Some(
            ["run_tag_through_items", "run_tag_through_holder"]
                .into_iter()
                .collect(),
        );
        for key in dos::golden::session() {
            if let Some(key) = key {
                machine.push_key(key);
            }
            match machine.run(1_000_000) {
                dos::Stop::Budget | dos::Stop::WaitingForKey => {}
                stop => {
                    println!("seed {seed:04X}: session stopped: {stop}");
                    break;
                }
            }
        }
        let diverged: Vec<_> = machine
            .divergences
            .iter()
            .filter(|c| !c.differences.is_empty())
            .collect();
        if diverged.is_empty() {
            println!("seed {seed:04X}: clean");
        } else {
            for comparison in diverged {
                println!("seed {seed:04X}: {} diverged:", comparison.name);
                for difference in &comparison.differences {
                    println!("    {difference}");
                }
                let mut path = comparison.executed.clone();
                path.dedup();
                println!(
                    "    path: {}",
                    path.iter()
                        .map(|at| format!("{at:X}"))
                        .collect::<Vec<_>>()
                        .join(" ")
                );
            }
        }
    }
}
