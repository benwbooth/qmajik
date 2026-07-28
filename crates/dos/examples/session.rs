//! Drive the game through a scripted session and save what it draws.
//!
//! This is how the game gets checked without a display attached, and it is the
//! shape the golden-run harness will take later: a fixed key script, a fixed
//! clock, and screenshots at known points. Because everything is
//! deterministic, the same script always produces the same frames.
//!
//!     cargo run -p dos --release --example session -- out/

use std::path::PathBuf;

/// Instructions to run between scripted keystrokes: roughly two seconds of
/// emulated time at the machine's nominal speed.
const SETTLE: u64 = 1_000_000;

fn settle() -> u64 {
    std::env::var("SETTLE")
        .ok()
        .and_then(|v| v.parse().ok())
        .unwrap_or(SETTLE)
}

fn main() {
    let out = PathBuf::from(std::env::args().nth(1).unwrap_or_else(|| ".".into()));
    std::fs::create_dir_all(&out).expect("create output directory");

    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");
    machine.port_mode = match std::env::var("QMAJIK_PORTS").as_deref() {
        Ok("emulate") => dos::PortMode::Emulate,
        Ok("verify") => dos::PortMode::Verify,
        _ => dos::PortMode::Port,
    };

    // Enter, then a few likely menu choices. The point is to prove input
    // reaches the game and changes what it draws, not to play well.
    let script: [(&str, Option<u16>); 10] = [
        ("00-boot", None),
        ("01-title", Some(0x1C0D)),
        ("02-title", Some(0x1C0D)),
        ("03-menu", Some(0x1C0D)),
        ("04-start", Some(0x1F73)),
        ("05-playing", Some(0x1C0D)),
        ("06-playing", Some(0x1C0D)),
        // Movement is vi-style: h, j, k, l.
        ("07-move-h", Some(0x2368)),
        ("08-move-j", Some(0x246A)),
        ("09-move-k", Some(0x256B)),
    ];

    let mut reported = false;
    let started_mode = machine.port_mode;
    for (label, key) in script {
        if std::env::var_os("QMAJIK_NOKEYS").is_none() {
            if let Some(key) = key {
                machine.push_key(key);
            }
        }
        // Run until the game is genuinely waiting for input rather than for a
        // fixed number of instructions. A ported function runs instantly where
        // the original took a few dozen instructions, so at a fixed budget the
        // ported run is simply further along -- which shows up as a different
        // picture without anything having actually diverged.
        let mut stop = machine.run(settle());
        if std::env::var_os("QMAJIK_SETTLE_TO_INPUT").is_some() {
            let mut spare = 40;
            while !matches!(stop, dos::Stop::WaitingForKey) && spare > 0 {
                stop = machine.run(settle());
                spare -= 1;
            }
        }
        let lit = save(&machine, &out, label);
        println!(
            "{label}: {lit} pixels lit after {} instructions ({stop})",
            machine.instructions
        );
        if !reported && !machine.palette_calls.is_empty() {
            reported = true;
            println!("  INT 10h palette calls: {:04X?}", machine.palette_calls);
        }
        if matches!(stop, dos::Stop::Exited(_) | dos::Stop::Cpu(_)) {
            println!("  stopping: {stop}");
            break;
        }
    }

    println!("\nport mode: {started_mode:?}");
    if machine.ported_calls.is_empty() {
        println!("  no ported function ran");
    }
    for (name, count) in &machine.ported_calls {
        println!("  {name:<20} {count} calls ran as Rust");
    }
    for (name, total) in &machine.instruction_cost {
        let calls = machine.ported_calls.get(name).copied().unwrap_or(1) as u64;
        println!(
            "  {name:<20} original cost {} instructions per call",
            total / calls.max(1)
        );
    }
    if machine.divergences.is_empty() {
        println!("  no divergences");
    } else {
        for c in &machine.divergences {
            println!("  DIVERGED {}: {}", c.name, c.differences.join("; "));
        }
    }
}

fn save(machine: &dos::Machine, out: &std::path::Path, label: &str) -> usize {
    if std::env::var_os("QMAJIK_FIND_TILE").is_some() && label.ends_with("move-k") {
        // Does the terrain the game loaded still match the file? A tile that
        // renders as noise but is intact in memory means the blit reads the
        // wrong place; a tile that is already wrong in memory means the load
        // path damaged it.
        let root = std::path::PathBuf::from(concat!(
            env!("CARGO_MANIFEST_DIR"),
            "/../../original/game/qmajik"
        ));
        let file = std::fs::read(root.join("VGATERR")).expect("read VGATERR");
        for record in 0..6usize {
            let at = record * 294;
            let needle = &file[at + 6..at + 6 + 24];
            let found = machine
                .mem
                .ram
                .windows(needle.len())
                .position(|w| w == needle);
            match found {
                Some(pos) => eprintln!("  terrain bytes of record {record} intact at {pos:05X}"),
                None => eprintln!("  terrain bytes of record {record} NOT FOUND in memory"),
            }
        }
    }
    if std::env::var_os("QMAJIK_PORTS").is_some() && label.ends_with("move-k") {
        let mut by_port = std::collections::BTreeMap::new();
        for w in &machine.mem.port_writes {
            *by_port.entry(w.port).or_insert(0usize) += 1;
        }
        eprintln!("  port writes by port: {by_port:04X?}");
    }
    if std::env::var_os("QMAJIK_INDICES").is_some() && label.ends_with("move-k") {
        let pixels = {
            let (w, h) = machine.mem.ega.resolution();
            machine.mem.ega.to_indexed(w, h)
        };
        let mut used = std::collections::BTreeMap::new();
        for p in &pixels {
            *used.entry(*p).or_insert(0usize) += 1;
        }
        eprintln!("  indices in use: {used:?}");
    }
    if std::env::var_os("QMAJIK_WATCH_ROM").is_some() && label.ends_with("menu") {
        let reads = &machine.mem.rom_reads;
        if reads.is_empty() {
            eprintln!("  no ROM reads");
        } else {
            let lo = reads.iter().min().unwrap();
            let hi = reads.iter().max().unwrap();
            let distinct: std::collections::BTreeSet<_> = reads.iter().collect();
            eprintln!(
                "  ROM reads: {} total, {} distinct, range {lo:05X}..{hi:05X}",
                reads.len(),
                distinct.len()
            );
            // Group the reads into eight-byte glyph slots relative to the
            // conventional character-generator base, and report which
            // characters they correspond to.
            const BASE: u32 = 0xF_FA6E;
            let mut chars: std::collections::BTreeSet<u32> = Default::default();
            for a in &distinct {
                if **a >= BASE {
                    chars.insert((**a - BASE) / 8);
                }
            }
            let listed: Vec<String> = chars
                .iter()
                .take(24)
                .map(|c| {
                    let ch = char::from_u32(*c).filter(|c| c.is_ascii_graphic());
                    match ch {
                        Some(ch) => format!("{c:02X}'{ch}'"),
                        None => format!("{c:02X}"),
                    }
                })
                .collect();
            eprintln!("  glyph slots relative to FFA6E: {}", listed.join(" "));
        }
    }
    if std::env::var_os("QMAJIK_DUMP_TEXT").is_some() && label.ends_with("menu") {
        // Print the colour indices around the start of the "(s)tart" line, as
        // characters, so a glyph drawn in an invisible colour is still visible
        // here.
        let pixels = {
            let (w, h) = machine.mem.ega.resolution();
            machine.mem.ega.to_indexed(w, h)
        };
        for y in 44..60 {
            let row: String = (0..48)
                .map(|x| {
                    let v = pixels[y * machine.mem.ega.resolution().0 + x];
                    if v == 0 {
                        '.'
                    } else {
                        std::char::from_digit(v as u32, 16).unwrap()
                    }
                })
                .collect();
            eprintln!("  y{y:3} {row}");
        }
    }
    if std::env::var_os("QMAJIK_TRACE_PLANES").is_some() && label.ends_with("move-k") {
        // How much data actually landed in each plane. A colour that should be
        // white needs bits in all four; only plane 0 populated means the other
        // three never received their share.
        for plane in 0..4 {
            let bytes = &machine.mem.ega.planes[plane];
            let set: u32 = bytes[..28000].iter().map(|b| b.count_ones()).sum();
            eprintln!("  plane {plane}: {set} bits set");
        }
    }
    if std::env::var_os("QMAJIK_TRACE_EGA").is_some() && label.ends_with("move-k") {
        let mut v: Vec<_> = machine.mem.ega.trace_counts.iter().collect();
        v.sort_by_key(|(_, n)| std::cmp::Reverse(**n));
        eprintln!("EGA writes by register state:");
        for ((mode, map, esr, sr, dr), n) in v.iter().take(12) {
            eprintln!(
                "  mode={mode} mapmask={map:02X} enable_sr={esr:02X} setreset={sr:02X} datarotate={dr:02X} (op={}) : {n}", (dr >> 3) & 3
            );
        }
    }
    let pixels = {
        let (w, h) = machine.mem.ega.resolution();
        machine.mem.ega.to_indexed(w, h)
    };
    if std::env::var_os("QMAJIK_TRACE_COLOURS").is_some() {
        let mut used = std::collections::BTreeMap::new();
        for p in &pixels {
            *used.entry(*p).or_insert(0usize) += 1;
        }
        eprintln!("{label} indices {used:?}");
        eprintln!("{label} palette {:02X?}", machine.mem.ega.palette);
    }
    let (w, h) = machine.mem.ega.resolution();
    let mut ppm = format!("P6\n{w} {h}\n255\n").into_bytes();
    for p in &pixels {
        let attribute = machine.mem.ega.palette[(*p & 0x0F) as usize];
        let (r, g, b) = video::attribute_to_rgb(attribute);
        ppm.extend_from_slice(&[r, g, b]);
    }
    std::fs::write(out.join(format!("{label}.ppm")), ppm).expect("write frame");
    pixels.iter().filter(|p| **p != 0).count()
}
