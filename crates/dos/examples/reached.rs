//! Which of the binary's functions the game actually executes.
//!
//! The static call graph finds 782 functions, but that is what *exists*, not
//! what runs. Removing the interpreter needs every executed function ported,
//! not every discovered one, so the two numbers answer different questions and
//! only one of them is the target.
//!
//! This runs the golden session with call logging on and reports which
//! functions were entered, which were not, and -- for the ones the static walk
//! could not resolve -- where the calls actually went.
//!
//!     cargo run -p dos --release --example reached

use std::collections::{BTreeMap, BTreeSet};
use std::path::PathBuf;

const IMAGE_SEGMENT: u16 = dos::machine::PSP_SEGMENT + 0x10;

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");
    machine.cpu.log_calls = true;
    machine.port_mode = dos::PortMode::Emulate;

    let settle = 1_000_000;
    for key in dos::golden::session() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        machine.run(settle);
    }

    // Where the calls went, as offsets into the load image.
    let image_end = 0x5_340Bu32;
    let mut entered: BTreeMap<u32, usize> = BTreeMap::new();
    for call in &machine.cpu.calls {
        let linear = x86_linear(call.target.0, call.target.1);
        let base = x86_linear(IMAGE_SEGMENT, 0);
        if linear >= base && linear - base < image_end {
            *entered.entry(linear - base).or_default() += 1;
        }
    }

    let graph: BTreeSet<u32> = std::fs::read_to_string(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../analysis/callgraph.json"
    ))
    .expect("read callgraph.json")
    .split("\"image_offset\": ")
    .skip(1)
    .filter_map(|piece| piece.split(|c: char| !c.is_ascii_digit()).next())
    .filter_map(|digits| digits.parse().ok())
    .collect();

    let reached: BTreeSet<u32> = entered.keys().copied().collect();
    let known_and_reached: Vec<u32> = reached.intersection(&graph).copied().collect();
    let reached_but_unknown: Vec<u32> = reached.difference(&graph).copied().collect();
    let known_but_never_run = graph.len() - known_and_reached.len();

    println!("static call graph:        {} functions", graph.len());
    println!("entered during the run:   {}", reached.len());
    println!("  of those, in the graph: {}", known_and_reached.len());
    println!("  not in the graph:       {}", reached_but_unknown.len());
    println!("never entered:            {known_but_never_run}");
    println!(
        "\nSo the target for removing the interpreter is {} functions, not {}.",
        known_and_reached.len() + reached_but_unknown.len(),
        graph.len()
    );

    if !reached_but_unknown.is_empty() {
        println!("\nreached but never found by static analysis (the indirect tail):");
        for offset in reached_but_unknown.iter().take(20) {
            println!("  {offset:#09x}  {} calls", entered[offset]);
        }
    }

    // Written out so the porting tools can prioritise what actually runs.
    let out = PathBuf::from(concat!(env!("CARGO_MANIFEST_DIR"), "/../../analysis"));
    let mut json = String::from("{\n  \"reached\": [\n");
    for (i, (offset, calls)) in entered.iter().enumerate() {
        json.push_str(&format!(
            "    {{\"image_offset\": {offset}, \"calls\": {calls}}}{}\n",
            if i + 1 == entered.len() { "" } else { "," }
        ));
    }
    json.push_str("  ]\n}\n");
    std::fs::write(out.join("reached.json"), json).expect("write reached.json");

    let ported: BTreeSet<u32> = port::PORTED.iter().map(|f| f.image_offset).collect();
    let left: Vec<u32> = reached.difference(&ported).copied().collect();
    println!(
        "\nported and reached: {} -- still to port: {}",
        reached.intersection(&ported).count(),
        left.len()
    );
}

fn x86_linear(segment: u16, offset: u16) -> u32 {
    ((segment as u32) << 4) + offset as u32
}
