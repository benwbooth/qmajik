//! Where the port has actually got to.
//!
//! Two denominators, because they answer different questions and only one of
//! them is honest about play. The static count is how many functions exist;
//! the dynamic count is how much of the work a real session does that now runs
//! as Rust. A port of a rarely-called function moves the first and barely
//! touches the second.
//!
//! Every number here is measured by running the game, not declared.
//!
//!     cargo run -p dos --release --example status

use std::path::PathBuf;

/// A scripted session: boot, through the menus, then move around, which is
/// what exercises the turn logic.

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");
    machine.port_mode = dos::PortMode::Port;

    let settle = 1_000_000;
    for key in dos::golden::session() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        machine.run(settle);
    }

    // What the ports did instead of the original. Each is charged what the
    // original would have cost, which is what makes this comparable with the
    // instructions the emulator actually retired.
    let mut ported_instructions = 0u64;
    let mut unverified: Vec<&str> = Vec::new();
    println!("ported functions, on a scripted session:\n");
    println!(
        "  {:<20} {:>12} {:>14}",
        "function", "calls", "instructions"
    );
    for function in port::PORTED {
        let calls = machine
            .ported_calls
            .get(function.name)
            .copied()
            .unwrap_or(0) as u64;
        let instructions = calls * function.instruction_cost;
        ported_instructions += instructions;
        if calls == 0 {
            unverified.push(function.name);
        }
        println!("  {:<20} {calls:>12} {instructions:>14}", function.name);
    }

    // The emulator counts one per instruction it retires, and a ported call
    // returns without retiring the original's, so the whole session is the two
    // added together.
    let emulated = machine.instructions;
    let total = emulated + ported_instructions;
    println!("\n  {:<20} {:>12} {:>14}", "emulated", "", emulated);
    println!("  {:<20} {:>12} {:>14}", "total", "", total);

    // A port the session never reaches has not been checked against anything.
    // It is written, it is installed, and that is all that can be said for it.
    if !unverified.is_empty() {
        println!(
            "\n{} port(s) NOT REACHED by this session, so not verified against \
             the original:\n  {}",
            unverified.len(),
            unverified.join(", ")
        );
    }

    println!(
        "\ndynamic coverage: {:.4}% of executed instructions ran as Rust",
        100.0 * ported_instructions as f64 / total as f64
    );

    println!(
        "\nStatic discovery counts what exists. What has to be ported to remove\n\
         the interpreter is what *runs* -- see `--example reached`, which walks\n\
         the same session and reports it."
    );

    let discovered = std::fs::read_to_string(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../analysis/callgraph.json"
    ))
    .ok()
    .map(|text| text.matches("\"image_offset\"").count());
    if let Some(discovered) = discovered {
        println!(
            "static coverage:  {} of {discovered} discovered functions ported ({:.2}%)",
            port::PORTED.len(),
            100.0 * port::PORTED.len() as f64 / discovered as f64
        );
    }
}
