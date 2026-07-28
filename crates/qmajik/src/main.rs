//! Quik Majik Adventure.
//!
//! Right now every instruction is emulated and nothing is ported, so this is
//! the original 1991 binary running inside a Rust machine. As functions get
//! ported they are swapped in underneath and this binary does not change —
//! which is the point: the game stays playable through the entire port.

use std::path::PathBuf;
use std::time::{Duration, Instant};

/// EGA mode 10h, which is what the game runs in.
const SCREEN_WIDTH: usize = 640;
const SCREEN_HEIGHT: usize = 350;

/// Instructions a second, matching a 4.77 MHz 8088. The game's delays are all
/// measured against the timer, so this sets how fast it actually plays.
const INSTRUCTIONS_PER_SECOND: u64 = 477_000;

/// A period 8088 is authentic but plays sluggishly. The game's delays are all
/// measured against the timer, so running the clock faster is what makes it
/// feel right; override with QMAJIK_SPEED.
const DEFAULT_SPEED: u64 = 4;
const FRAMES_PER_SECOND: u64 = 60;

fn main() {
    let root = std::env::args()
        .nth(1)
        .map(PathBuf::from)
        .unwrap_or_else(default_game_root);

    let exe_path = root.join("MAJIK.EXE");
    let exe = match std::fs::read(&exe_path) {
        Ok(bytes) => bytes,
        Err(e) => {
            eprintln!("cannot read {}: {e}", exe_path.display());
            eprintln!("usage: qmajik [path to the directory holding MAJIK.EXE]");
            std::process::exit(1);
        }
    };

    let mut machine = match dos::Machine::boot(&exe, root) {
        Ok(m) => m,
        Err(e) => {
            eprintln!("cannot load MAJIK.EXE: {e}");
            std::process::exit(1);
        }
    };

    let speed: u64 = std::env::var("QMAJIK_SPEED")
        .ok()
        .and_then(|v| v.parse().ok())
        .unwrap_or(DEFAULT_SPEED);
    let per_frame = INSTRUCTIONS_PER_SECOND * speed / FRAMES_PER_SECOND;
    let frame_time = Duration::from_nanos(1_000_000_000 / FRAMES_PER_SECOND);

    let mut host = match host::Host::new(
        "Quik Majik Adventure",
        SCREEN_WIDTH as u32,
        SCREEN_HEIGHT as u32,
    ) {
        Ok(h) => h,
        Err(e) => {
            eprintln!("cannot open a window: {e}");
            std::process::exit(1);
        }
    };

    let mut rgb = vec![0u8; SCREEN_WIDTH * SCREEN_HEIGHT * 3];

    'running: loop {
        let started = Instant::now();

        for event in host.poll() {
            match event {
                host::HostEvent::Quit => break 'running,
                host::HostEvent::Key(key) => machine.push_key(key),
            }
        }

        // Blocked on input is not a failure: present the frame and come back.
        match machine.run(per_frame) {
            dos::Stop::Budget | dos::Stop::WaitingForKey => {}
            stop => {
                eprintln!("machine stopped: {stop}");
                eprintln!(
                    "  at {} after {} instructions",
                    machine.location(),
                    machine.instructions
                );
                break 'running;
            }
        }

        let pixels = machine.mem.ega.to_indexed(SCREEN_WIDTH, SCREEN_HEIGHT);
        for (i, pixel) in pixels.iter().enumerate() {
            let attribute = machine.mem.ega.palette[(*pixel & 0x0F) as usize];
            let (r, g, b) = video::attribute_to_rgb(attribute);
            rgb[i * 3] = r;
            rgb[i * 3 + 1] = g;
            rgb[i * 3 + 2] = b;
        }
        if let Err(e) = host.present(&rgb) {
            eprintln!("cannot present a frame: {e}");
            break 'running;
        }

        host.set_tone(
            machine.mem.speaker_frequency(),
            machine.mem.speaker_enabled(),
        );

        if let Some(remaining) = frame_time.checked_sub(started.elapsed()) {
            std::thread::sleep(remaining);
        }
    }
}

fn default_game_root() -> PathBuf {
    PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ))
}
