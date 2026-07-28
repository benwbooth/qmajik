//! Record every call the game makes, to check the static analysis against.
//!
//! Discovery is the static call graph's job -- `tools/callgraph.py` walks the
//! binary from its entry point and recovers pointer tables from relocations,
//! which finds far more than any one session reaches. This exists to answer
//! the opposite question: what does static analysis *miss*?
//!
//! It writes the entry points it observed to analysis/entrypoints.json, and
//! `callgraph.py --check-against-session` reports which of them the static
//! walk never found. Those are functions reached only through a pointer
//! computed at run time, which no static analysis can resolve -- worth knowing
//! about rather than assuming away.
//!
//!     cargo run -p dos --release --example leafscan

use std::collections::BTreeMap;

/// A call site and the entry point it reached, both as segment and offset.
type Edge = ((u16, u16), (u16, u16));
use std::path::PathBuf;

/// Where the program image was loaded, so addresses can be reported as offsets
/// into the file rather than as segment pairs that depend on the load address.
const IMAGE_SEGMENT: u16 = dos::machine::PSP_SEGMENT + 0x10;

struct Site {
    calls: usize,
    far: bool,
    /// Distinct places the function was called from. A function reached from
    /// several call sites is exercised more thoroughly by the golden runs.
    callers: std::collections::BTreeSet<(u16, u16)>,
}

fn main() {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");
    machine.cpu.log_calls = true;

    let settle = 1_000_000;
    machine.run(settle);
    for key in [0x1C0D, 0x1C0D, 0x1C0D, 0x1F73, 0x1C0D, 0x1C0D] {
        machine.push_key(key);
        machine.run(settle);
    }
    // Move around, which is what exercises the bulk of the turn logic.
    for key in [0x2368, 0x246A, 0x256B, 0x266C, 0x246A, 0x2368] {
        machine.push_key(key);
        machine.run(settle);
    }

    // Record the call sites too, so an entry point the static walk never found
    // can be traced back to whatever reached it.
    let mut edges: BTreeMap<Edge, usize> = BTreeMap::new();
    for call in &machine.cpu.calls {
        *edges.entry((call.from, call.target)).or_default() += 1;
    }

    let mut sites: BTreeMap<(u16, u16), Site> = BTreeMap::new();
    for call in &machine.cpu.calls {
        let entry = sites.entry(call.target).or_insert_with(|| Site {
            calls: 0,
            far: call.far,
            callers: Default::default(),
        });
        entry.calls += 1;
        entry.callers.insert(call.from);
    }

    println!(
        "{} calls to {} distinct entry points",
        machine.cpu.calls.len(),
        sites.len()
    );

    // Only functions inside the loaded image can be ported; anything else is
    // the graphics driver or an interrupt shim.
    let image_end = IMAGE_SEGMENT as u32 + 0x5340;
    let mut candidates: Vec<_> = sites
        .iter()
        .filter(|((seg, _), _)| {
            let s = *seg as u32;
            s >= IMAGE_SEGMENT as u32 && s < image_end
        })
        .collect();
    candidates.sort_by_key(|(_, s)| std::cmp::Reverse(s.calls));

    // Write the entry points out so the call-graph tool can walk them. These
    // are observed facts rather than guesses: the game called every one of
    // them, so each is definitely a function and definitely reachable.
    let out = PathBuf::from(concat!(env!("CARGO_MANIFEST_DIR"), "/../../analysis"));
    std::fs::create_dir_all(&out).expect("create analysis directory");
    let mut json = String::from("{\n  \"image_segment\": ");
    json.push_str(&format!("{IMAGE_SEGMENT},\n  \"entry_points\": [\n"));
    for (i, ((seg, off), site)) in candidates.iter().enumerate() {
        let file_offset = ((*seg as u32 - IMAGE_SEGMENT as u32) << 4) + *off as u32;
        json.push_str(&format!(
            "    {{\"segment\": {seg}, \"offset\": {off}, \"image_offset\": {file_offset}, \
             \"calls\": {}, \"callers\": {}, \"far\": {}}}{}\n",
            site.calls,
            site.callers.len(),
            site.far,
            if i + 1 == candidates.len() { "" } else { "," }
        ));
    }
    json.push_str("  ],\n  \"edges\": [\n");
    let mut first = true;
    for (((fs, fo), (ts, to)), count) in &edges {
        if !first {
            json.push_str(",\n");
        }
        first = false;
        json.push_str(&format!(
            "    {{\"from\": \"{fs:04X}:{fo:04X}\", \"to\": \"{ts:04X}:{to:04X}\", \"count\": {count}}}"
        ));
    }
    json.push_str("\n  ]\n}\n");
    let path = out.join("entrypoints.json");
    std::fs::write(&path, json).expect("write entrypoints.json");
    println!(
        "\nwrote {} entry points to {}",
        candidates.len(),
        path.display()
    );

    println!(
        "\n{:>10}  {:>8} {:>7} {:>5}  file offset",
        "entry", "calls", "callers", "abi"
    );
    for ((seg, off), site) in candidates.iter().take(40) {
        // The load image starts at IMAGE_SEGMENT:0000, so this is the offset
        // of the function within the file's load image.
        let file_offset = ((*seg as u32 - IMAGE_SEGMENT as u32) << 4) + *off as u32;
        println!(
            "  {seg:04X}:{off:04X}  {:>8} {:>7} {:>5}  {file_offset:#07X}",
            site.calls,
            site.callers.len(),
            if site.far { "far" } else { "near" },
        );
    }
}
