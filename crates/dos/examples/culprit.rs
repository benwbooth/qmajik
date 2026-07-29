//! Find which single port makes the help screen vanish.
//!
//! `bisect` installs one port at a time, which finds a port that breaks the game
//! on its own. That is the wrong question here: every port works on its own and
//! the fault only appears with the set installed. So this halves the set instead,
//! keeping whichever half still shows the fault, and narrows to one name.
//!
//! The signal is how many pixels are lit at the end of the script. Pressing `?`
//! replaces the map with the help screen, which lights fewer -- so a run that
//! ends bright is a run where help was never drawn.
//!
//!     cargo run -p dos --release --example culprit

use std::collections::BTreeSet;
use std::path::PathBuf;

/// Above this many pixels, the map is still on screen and help was not drawn.
/// The two outcomes are far apart -- about 52,500 against about 53,800 -- so
/// anywhere between them separates them.
const MAP_STILL_SHOWING: usize = 53_000;

fn lit(installed: &BTreeSet<&'static str>) -> usize {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");
    machine.port_mode = dos::PortMode::Port;
    machine.port_filter = Some(installed.clone());

    for key in dos::golden::session() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        match machine.run(1_000_000) {
            dos::Stop::Budget | dos::Stop::WaitingForKey => {}
            _ => break,
        }
    }
    let (width, height) = machine.mem.ega.resolution();
    machine
        .mem
        .ega
        .to_indexed(width, height)
        .iter()
        .filter(|pixel| **pixel != 0)
        .count()
}

/// Draw the final screen as text, coarsely, so a message left on it can be read.
/// The game is in a graphics mode, so anything it says is pixels -- but a
/// message is still legible at one character per cell.
fn show(installed: &BTreeSet<&'static str>) {
    let root = PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ));
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");
    machine.port_mode = dos::PortMode::Port;
    machine.port_filter = Some(installed.clone());
    let mut ended = String::from("ran out of script");
    for key in dos::golden::session() {
        if let Some(key) = key {
            machine.push_key(key);
        }
        match machine.run(1_000_000) {
            dos::Stop::Budget | dos::Stop::WaitingForKey => {}
            stop => {
                ended = format!("{stop} at {}", machine.location());
                break;
            }
        }
    }
    let (width, height) = machine.mem.ega.resolution();
    let pixels = machine.mem.ega.to_indexed(width, height);
    println!("ended: {ended}");
    println!("screen {width}x{height}:");
    // One character per 8x8 cell, which is one character of the game's own font.
    let (cell_w, cell_h) = (8usize, 8usize);
    for row in (0..height).step_by(cell_h) {
        let mut line = String::new();
        for column in (0..width).step_by(cell_w) {
            let mut on = 0;
            for y in row..(row + cell_h).min(height) {
                for x in column..(column + cell_w).min(width) {
                    if pixels[y * width + x] != 0 {
                        on += 1;
                    }
                }
            }
            line.push(match on {
                0 => ' ',
                1..=8 => '.',
                9..=24 => 'o',
                25..=48 => 'O',
                _ => '#',
            });
        }
        if line.trim().is_empty() {
            continue;
        }
        println!("  {}", line.trim_end());
    }
}

fn faulty(installed: &BTreeSet<&'static str>) -> bool {
    lit(installed) > MAP_STILL_SHOWING
}

fn main() {
    let all: Vec<&'static str> = dos::PORTED.iter().map(|f| f.name).collect();

    // Given a name, just report that one -- for asking whether a single port,
    // and which, is enough to show the fault.
    // "-name,name" installs everything except those, which is the only safe
    // direction: removal falls back to the original and cannot break the run.
    if let Some(named) = std::env::args().nth(1).filter(|a| a.starts_with('-')) {
        let dropped: Vec<&str> = named[1..].split(',').collect();
        let set: BTreeSet<&'static str> = all
            .iter()
            .copied()
            .filter(|n| !dropped.contains(n))
            .collect();
        let pixels = lit(&set);
        println!(
            "all but {}: {pixels} pixels -- {}",
            &named[1..],
            if pixels > MAP_STILL_SHOWING {
                "help still NOT drawn"
            } else {
                "HELP DRAWN -- this clears it"
            }
        );
        return;
    }

    if let Some(named) = std::env::args().nth(1) {
        let set: BTreeSet<&'static str> = named
            .split(',')
            .map(|want| {
                all.iter()
                    .copied()
                    .find(|n| *n == want)
                    .expect("no port by that name")
            })
            .collect();
        if std::env::args().nth(2).is_some_and(|f| f == "show") {
            show(&set);
            return;
        }
        let pixels = lit(&set);
        println!(
            "{named}: {pixels} pixels -- {}",
            if pixels > MAP_STILL_SHOWING {
                "help NOT drawn"
            } else {
                "help drawn"
            }
        );
        return;
    }
    let none = BTreeSet::new();
    let everything: BTreeSet<&'static str> = all.iter().copied().collect();

    println!("with no ports:  {} pixels", lit(&none));
    println!("with all ports: {} pixels\n", lit(&everything));
    if !faulty(&everything) {
        println!("the fault does not reproduce; nothing to narrow");
        return;
    }
    if faulty(&none) {
        println!("the fault shows with no ports installed, so it is not a port");
        return;
    }

    // Narrow by *removal*, never by installing a subset.
    //
    // Installing a subset is the obvious approach and it is wrong here: a partly
    // ported game renders its opening menu blank, the scripted keys then land on
    // whatever that leaves selected, and one of them quits. Such a run ends early
    // with very few pixels lit, which this test reads as "help was drawn" -- so a
    // subset that breaks the game looks innocent and the search goes the wrong
    // way. Removing ports cannot do that, because what is removed falls back to
    // the original.
    let mut suspects = all.clone();
    while suspects.len() > 1 {
        let (left, right) = suspects.split_at(suspects.len() / 2);
        println!("  narrowing {} suspects", suspects.len());
        // Keep everything except the right half: if the fault survives, it is in
        // the left half, since that is all that is still ported of the two.
        let without_right: BTreeSet<&'static str> =
            all.iter().copied().filter(|n| !right.contains(n)).collect();
        if faulty(&without_right) {
            suspects = left.to_vec();
            continue;
        }
        let without_left: BTreeSet<&'static str> =
            all.iter().copied().filter(|n| !left.contains(n)).collect();
        if faulty(&without_left) {
            suspects = right.to_vec();
            continue;
        }
        println!(
            "\nremoving either half clears it, so it takes ports from both and \
             cannot be narrowed by halving. Remaining {}:",
            suspects.len()
        );
        for name in &suspects {
            println!("  {name}");
        }
        return;
    }
    println!("\nthe port that stops help being drawn: {}", suspects[0]);
}
