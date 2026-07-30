//! Where the emulated instructions actually go, so porting effort follows
//! weight rather than call counts.
//!
//! Runs the golden session with every port installed and samples the program
//! counter every ~1k instructions. Each sample is attributed to the function
//! whose span contains it (starts from the static call graph), giving the
//! SELF weight of what is still emulated -- which is exactly what porting the
//! function would convert to Rust. Call counts mislead here: six calls of a
//! sight sweep outweigh eleven thousand calls of an eight-instruction thunk.
//!
//!     cargo run -q --release -p dos --example weight
use std::collections::BTreeMap;
use std::path::PathBuf;

const SAMPLE_EVERY: u64 = 1_024;
const KEY_BUDGET: u64 = 1_000_000;

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("boot");
    machine.port_mode = dos::PortMode::Port;

    let starts: Vec<u32> = {
        let graph = std::fs::read_to_string(concat!(
            env!("CARGO_MANIFEST_DIR"),
            "/../../analysis/callgraph.json"
        ))
        .expect("read callgraph.json");
        let mut starts: Vec<u32> = graph
            .split("\"image_offset\": ")
            .skip(1)
            .filter_map(|piece| piece.split(|c: char| !c.is_ascii_digit()).next())
            .filter_map(|digits| digits.parse().ok())
            .collect();
        starts.sort_unstable();
        starts
    };

    let base = x86_linear(dos::machine::PSP_SEGMENT + 0x10, 0);
    let mut samples: BTreeMap<u32, u64> = BTreeMap::new();
    let mut outside = 0u64;
    for key in dos::golden::session() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        let target = machine.instructions + KEY_BUDGET;
        while machine.instructions < target {
            match machine.run(SAMPLE_EVERY) {
                dos::Stop::Budget => {}
                dos::Stop::WaitingForKey => break,
                stop => panic!("{stop}"),
            }
            let at = x86_linear(machine.cpu.seg[1], machine.cpu.ip);
            if at < base || at - base >= 0x5_340B {
                outside += 1;
                continue;
            }
            let offset = at - base;
            let function = match starts.binary_search(&offset) {
                Ok(i) => starts[i],
                Err(0) => offset, // before the first known function
                Err(i) => starts[i - 1],
            };
            *samples.entry(function).or_default() += 1;
        }
    }

    let ported: std::collections::BTreeSet<u32> =
        dos::PORTED.iter().map(|f| f.image_offset).collect();
    let total: u64 = samples.values().sum::<u64>() + outside;
    let mut ranked: Vec<(u64, u32)> = samples
        .iter()
        .filter(|(offset, _)| !ported.contains(offset))
        .map(|(offset, count)| (*count, *offset))
        .collect();
    ranked.sort_unstable_by(|a, b| b.cmp(a));

    println!("{total} samples of ~{SAMPLE_EVERY} instructions each");
    println!("outside the image (shims, waits): {outside}");
    println!("\nheaviest still-emulated functions by self weight:");
    let mut covered = 0u64;
    for (count, offset) in ranked.iter().take(40) {
        covered += count;
        println!(
            "  {offset:#08x}  {:5.2}% of all samples",
            *count as f64 * 100.0 / total as f64
        );
    }
    println!(
        "\n(top 40 above hold {:.1}% of everything still emulated)",
        covered as f64 * 100.0 / ranked.iter().map(|(c, _)| c).sum::<u64>() as f64
    );
}

fn x86_linear(segment: u16, offset: u16) -> u32 {
    ((segment as u32) << 4) + offset as u32
}
