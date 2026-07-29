//! Find which port stops the game getting as far as the original does.
//!
//! Runs the same scripted session with each port installed on its own, and
//! reports how far the machine got. A port that breaks the game breaks it
//! wherever the game happens to be, which is rarely where the fault is, so
//! comparing against a fully emulated run is what turns "something regressed"
//! into "this function regressed it".
//!
//!     cargo run -p dos --release --example bisect

use std::path::PathBuf;

const SCRIPT: [u16; 8] = [
    0x1C0D, 0x1C0D, 0x1C0D, 0x1F73, 0x1C0D, 0x1C0D, 0x2368, 0x246A,
];

fn run(only: Option<&'static str>) -> (u64, String) {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");
    machine.port_mode = dos::PortMode::Port;
    machine.port_filter = only.map(|name| [name].into_iter().collect());

    let mut note = String::from("ran to the end of the script");
    let settle = 1_000_000;
    for key in std::iter::once(None).chain(SCRIPT.map(Some)) {
        if let Some(key) = key {
            machine.push_key(key);
        }
        match machine.run(settle) {
            dos::Stop::Budget | dos::Stop::WaitingForKey => {}
            stop => {
                note = format!("{stop} at {}", machine.location());
                break;
            }
        }
    }
    (machine.instructions, note)
}

fn main() {
    let (baseline, note) = run(Some("nothing is named this"));
    println!("fully emulated: {baseline} instructions -- {note}\n");

    for function in port::PORTED {
        let (instructions, note) = run(Some(function.name));
        let ratio = instructions as f64 / baseline as f64;
        let verdict = if ratio > 0.9 { "ok" } else { "SHORT" };
        println!(
            "  {:<24} {instructions:>12}  {ratio:>5.2}x  {verdict:<6} {note}",
            function.name
        );
    }
}
