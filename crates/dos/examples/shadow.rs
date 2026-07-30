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

/// How many instructions each function contains, from the call graph.
fn static_sizes() -> BTreeMap<u32, usize> {
    let text = std::fs::read_to_string(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../analysis/callgraph.json"
    ))
    .expect("read callgraph.json");
    let mut sizes = BTreeMap::new();
    for piece in text.split("\"image_offset\": ").skip(1) {
        let offset: u32 = match piece.split(|c: char| !c.is_ascii_digit()).next() {
            Some(digits) => match digits.parse() {
                Ok(value) => value,
                Err(_) => continue,
            },
            None => continue,
        };
        if let Some(rest) = piece.split("\"instructions\": ").nth(1) {
            if let Some(digits) = rest.split(|c: char| !c.is_ascii_digit()).next() {
                if let Ok(count) = digits.parse() {
                    sizes.insert(offset, count);
                }
            }
        }
    }
    sizes
}

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    println!("hooks installed:");
    for function in dos::PORTED {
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

    let script: Vec<Option<u16>> = dos::golden::session().collect();

    let mut checked: BTreeMap<&'static str, usize> = BTreeMap::new();
    // What each original actually costs, measured. A port is charged this so
    // the machine's clock stays honest, and the clock is not cosmetic: the game
    // seeds its generator from it, so a port charged too little does not merely
    // finish early, it changes what gets generated.
    let mut measured: BTreeMap<&'static str, u64> = BTreeMap::new();
    // Calls the harness could not compare because the original blocked waiting
    // for input. Counted rather than ignored: a port whose calls are mostly
    // uncomparable is not mostly verified.
    let mut blocked: BTreeMap<&'static str, usize> = BTreeMap::new();
    // Calls that drew on the display. Display memory cannot be rewound, so the
    // port cannot be run against the same starting screen and the call cannot
    // be compared. These are the least-verified ports in the whole set and
    // saying how many there are is the only honest thing available.
    let mut drew: BTreeMap<&'static str, usize> = BTreeMap::new();
    // Calls whose original never returns, so there was no dry run at all: no
    // return exists to run it to. Counted like the others rather than hidden;
    // lockstep and drift are what verify these.
    let mut never_returned: BTreeMap<&'static str, usize> = BTreeMap::new();
    // Every call is compared until a function has been seen this often. The
    // input poll is entered millions of times a session and checking it that
    // many times adds nothing over checking it a few thousand, but the cap is
    // reported rather than left implicit -- a capped function is not a fully
    // checked one.
    let mut seen: BTreeMap<&'static str, usize> = BTreeMap::new();
    let mut capped: BTreeMap<&'static str, usize> = BTreeMap::new();
    // Which instructions of each original the checked calls actually ran.
    let mut covered: BTreeMap<&'static str, std::collections::BTreeSet<u32>> = BTreeMap::new();
    const CHECKS_PER_FUNCTION: usize = 3_000;
    let mut diverged: Vec<dos::hooks::Comparison> = Vec::new();
    let budget_per_step = 1_000_000u64;

    for (step, key) in script.into_iter().enumerate() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        let mut used = 0u64;
        while used < budget_per_step {
            // A hooked entry point is the signal to compare implementations.
            if let Some(hook) = machine.hook_here() {
                let times = seen.entry(hook.function.name).or_default();
                *times += 1;
                if *times > CHECKS_PER_FUNCTION {
                    *capped.entry(hook.function.name).or_default() += 1;
                    machine.run_port(&hook);
                    machine.advance_clock_for(hook.function.instruction_cost);
                    used += 1;
                    continue;
                }
                let comparison = machine.shadow_call(&hook);
                if comparison.never_returns {
                    *never_returned.entry(comparison.name).or_default() += 1;
                    continue;
                }
                if comparison.blocked {
                    *blocked.entry(comparison.name).or_default() += 1;
                    continue;
                }
                if comparison.drew {
                    *drew.entry(comparison.name).or_default() += 1;
                    continue;
                }
                *checked.entry(comparison.name).or_default() += 1;
                *measured.entry(comparison.name).or_default() += comparison.original_instructions;
                covered
                    .entry(comparison.name)
                    .or_default()
                    .extend(&comparison.executed);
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
        if step % 8 == 0 {
            let total: usize = checked.values().sum();
            println!("  step {step:>2}: {total} calls checked so far");
        }
    }

    println!("\ncalls checked, both ways, on real gameplay:");
    println!(
        "  {:<24} {:>8} {:>9} {:>9}",
        "function", "calls", "declared", "measured"
    );
    let mut miscosted = Vec::new();
    for (name, count) in &checked {
        let declared = dos::PORTED
            .iter()
            .find(|f| f.name == *name)
            .map(|f| f.instruction_cost)
            .unwrap_or(0);
        let average = measured.get(name).copied().unwrap_or(0) / *count as u64;
        let flag = if average.abs_diff(declared) * 5 > average.max(1) {
            miscosted.push((*name, declared, average));
            "  <-- declared cost is wrong"
        } else {
            ""
        };
        println!("  {name:<24} {count:>8} {declared:>9} {average:>9}{flag}");
    }
    if !miscosted.is_empty() {
        println!(
            "\n{} port(s) charge the clock the wrong amount. A port that replaces a call \
             chain has to be charged for the whole chain, not just its own body.",
            miscosted.len()
        );
    }

    // How much of each original the checks actually walked. A port verified
    // along one path through a function with four is not a verified function.
    //
    // Measured against the function's *static* size -- how many instructions it
    // contains -- and not against what a call costs. A loop costs far more than
    // it contains, and dividing by the cost made every loop look unvisited.
    let sizes = static_sizes();
    println!("\nhow much of each original the checked calls covered:");
    let mut thin = Vec::new();
    let mut never_called: Vec<(&'static str, &'static str)> = Vec::new();
    for function in dos::PORTED {
        let Some(seen) = covered.get(function.name) else {
            // Not thin: absent. No call of it was ever compared, so nothing
            // about it has been checked directly -- the failure the whole
            // harness exists to make visible, and the easiest to mistake for
            // success. Say which way it escaped, because the four ways differ
            // enormously in how worrying they are.
            let why = if never_returned.contains_key(function.name) {
                "never returns, so there is no return to run the original to"
            } else if blocked.contains_key(function.name) {
                "waits for input, so it cannot be run twice"
            } else if drew.contains_key(function.name) {
                "draws, so the screen cannot be rewound between runs"
            } else if capped.contains_key(function.name) {
                "only ran past the per-function check cap"
            } else if seen.contains_key(function.name) {
                "only ran inside another port's comparison"
            } else {
                "was never reached at all"
            };
            never_called.push((function.name, why));
            continue;
        };
        let reached = seen.len();
        let Some(total) = sizes.get(&function.image_offset).copied() else {
            continue;
        };
        let total = total.max(reached);
        let share = 100.0 * reached as f64 / total as f64;
        if share < 60.0 {
            thin.push((function.name, reached, total));
        }
        println!(
            "  {:<24} {reached:>4} of {total:<5} {share:>5.0}%",
            function.name
        );
    }
    if !thin.is_empty() {
        println!(
            "\n{} port(s) were checked along less than three fifths of the original.\n\
             The rest of each is written from the disassembly and unchecked.",
            thin.len()
        );
    }
    if !never_called.is_empty() {
        println!(
            "\n{} of {} port(s) had NO call compared directly:",
            never_called.len(),
            dos::PORTED.len()
        );
        let mut why_counts: BTreeMap<&'static str, usize> = BTreeMap::new();
        for (_, why) in &never_called {
            *why_counts.entry(why).or_default() += 1;
        }
        for (why, count) in &why_counts {
            println!("  {count:>4}  {why}");
        }
        println!(
            "A port in the last group is only as good as the disassembly it was\n\
             written from. One in the others is exercised but never isolated:\n\
             a mistake in it shows up as its caller's, if at all."
        );
    }

    if !capped.is_empty() {
        println!(
            "\ncalls run without being compared, because the function had already\n\
                  been checked {CHECKS_PER_FUNCTION} times:"
        );
        for (name, count) in &capped {
            println!("  {name:<24} {count} further calls");
        }
    }

    if !drew.is_empty() {
        let total: usize = drew.values().sum();
        println!(
            "\n{total} call(s) could not be compared because the original drew on\n\
                  the display, which cannot be rewound. These ports are checked by\n\
                  the drift run and by playing, and not by the per-call comparison:"
        );
        for (name, count) in &drew {
            println!("  {name:<24} {count}");
        }
    }

    if !blocked.is_empty() {
        println!(
            "\ncalls that could not be compared, because the original blocked\n\
                  waiting for a keystroke that had not been typed:"
        );
        for (name, count) in &blocked {
            println!("  {name:<24} {count}");
        }
    }

    if !never_returned.is_empty() {
        println!(
            "\ncalls that could not be compared, because the original never\n\
                  returns -- there is no return to run it to. Lockstep and the\n\
                  drift run are what verify these:"
        );
        for (name, count) in &never_returned {
            println!("  {name:<24} {count}");
        }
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
            let mut path: Vec<u32> = comparison.executed.clone();
            path.dedup();
            println!(
                "      original's path: {}",
                path.iter()
                    .map(|at| format!("{at:X}"))
                    .collect::<Vec<_>>()
                    .join(" ")
            );
        }
        std::process::exit(1);
    }
}
