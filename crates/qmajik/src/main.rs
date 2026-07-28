//! Quik Majik Adventure.
//!
//! Right now every instruction is emulated and nothing is ported, so this is
//! the original 1991 binary running inside a Rust machine. As functions get
//! ported they are swapped in underneath and this binary does not change —
//! which is the point: the game stays playable through the entire port.

use std::path::PathBuf;
use std::time::{Duration, Instant};

/// The largest mode the game uses, which is what the window is sized for.
/// The picture itself follows whatever mode the game actually selects.
const MAX_WIDTH: usize = 640;
const MAX_HEIGHT: usize = 480;

/// These modes were displayed on a 4:3 screen. 640x480 already has square
/// pixels; 640x350 does not, so the window keeps a 4:3 shape and the picture
/// is stretched into it rather than scaled by equal factors.
const WINDOW_WIDTH: u32 = 1280;
const WINDOW_HEIGHT: u32 = 960;

/// Instructions a second, matching a 4.77 MHz 8088. The game's delays are all
/// measured against the timer, so this sets how fast it actually plays.
const INSTRUCTIONS_PER_SECOND: u64 = 477_000;

/// A period 8088 is authentic but plays sluggishly, so the interpreter runs
/// this many times faster; override with QMAJIK_SPEED.
///
/// Only the thinking and drawing speed up. The timer tick is scaled by the
/// same factor so it still fires 18.2 times a real second, which is what keeps
/// sound effects, the blinking tile and magic animations playing at the pace
/// they were written for.
const DEFAULT_SPEED: u64 = 4;

/// How often within a frame the speaker is resampled.
const SPEAKER_SLICES_PER_FRAME: u64 = 16;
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

    // Which implementation runs where a function has been ported.
    machine.port_mode = match std::env::var("QMAJIK_PORTS").as_deref() {
        Ok("emulate") => dos::PortMode::Emulate,
        Ok("verify") => dos::PortMode::Verify,
        _ => dos::PortMode::Port,
    };
    // Seeing the ports run is the whole point of the hybrid: a port that is
    // present but never reached looks exactly like one that works.
    let tally = match std::env::var("QMAJIK_LOG_PORTS").as_deref() {
        Ok("calls") => {
            machine.port_log = dos::PortLog::Calls;
            false
        }
        Ok("tally") => true,
        _ => false,
    };

    println!("ported functions: {:?} mode", machine.port_mode);
    for function in port::PORTED {
        println!(
            "  {} <- MAJIK+{:#07X}",
            function.name, function.image_offset
        );
    }

    let speed: u64 = std::env::var("QMAJIK_SPEED")
        .ok()
        .and_then(|v| v.parse().ok())
        .unwrap_or(DEFAULT_SPEED);
    let per_frame = INSTRUCTIONS_PER_SECOND * speed / FRAMES_PER_SECOND;
    // Run the CPU faster without running the clock faster with it.
    machine.instructions_per_tick = dos::INSTRUCTIONS_PER_TICK * speed;
    let frame_time = Duration::from_nanos(1_000_000_000 / FRAMES_PER_SECOND);

    let mut host = match host::Host::new(
        "Quik Majik Adventure",
        MAX_WIDTH as u32,
        MAX_HEIGHT as u32,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
    ) {
        Ok(h) => h,
        Err(e) => {
            eprintln!("cannot open a window: {e}");
            std::process::exit(1);
        }
    };

    if std::env::var_os("QMAJIK_AUDIO_TEST").is_some() {
        println!("audio check: 440 Hz, then 1 kHz, then the ~9.5 kHz the game itself uses");
        for hz in [440.0, 1000.0, 9545.0] {
            println!("  {hz} Hz");
            host.test_tone(hz, 0.7);
            std::thread::sleep(std::time::Duration::from_millis(200));
        }
    }

    // A time limit, so a run can be scripted and still reach the report at the
    // end. Without it the only way out is closing the window.
    let deadline = std::env::var("QMAJIK_SECONDS")
        .ok()
        .and_then(|v| v.parse::<u64>().ok())
        .map(|s| Instant::now() + Duration::from_secs(s));

    let mut rgb = vec![0u8; MAX_WIDTH * MAX_HEIGHT * 3];
    let mut shown = (0usize, 0usize);
    let mut last_tally = Instant::now();
    let mut tallied: std::collections::BTreeMap<&'static str, usize> = Default::default();

    let mut reported_divergence = false;

    'running: loop {
        let started = Instant::now();
        if deadline.is_some_and(|d| started >= d) {
            break 'running;
        }

        // In Verify mode a disagreement means the port is wrong, and the run
        // is no longer trustworthy. Say so once rather than flooding.
        if !reported_divergence && !machine.divergences.is_empty() {
            reported_divergence = true;
            for comparison in &machine.divergences {
                eprintln!("PORT DIVERGED: {}", comparison.name);
                for difference in &comparison.differences {
                    eprintln!("    {difference}");
                }
            }
        }

        for event in host.poll() {
            match event {
                host::HostEvent::Quit => break 'running,
                host::HostEvent::Key(key) => machine.push_key(key),
            }
        }

        // Step in slices rather than a whole frame at once. The game retunes
        // the timer far faster than the display refreshes, so sampling the
        // speaker once a frame silences most of what it plays.
        let slice = per_frame / SPEAKER_SLICES_PER_FRAME;
        let mut stopped = false;
        for _ in 0..SPEAKER_SLICES_PER_FRAME {
            match machine.run(slice) {
                dos::Stop::Budget | dos::Stop::WaitingForKey => {}
                stop => {
                    eprintln!("machine stopped: {stop}");
                    eprintln!(
                        "  at {} after {} instructions",
                        machine.location(),
                        machine.instructions
                    );
                    stopped = true;
                    break;
                }
            }
            host.set_tone(
                machine.mem.speaker_frequency(),
                machine.mem.speaker_enabled(),
            );
        }
        if stopped {
            break 'running;
        }

        // The game changes mode as it starts up, so the picture size is not
        // fixed; follow whatever it selected.
        let (width, height) = machine.mem.ega.resolution();
        if (width, height) != shown {
            shown = (width, height);
            if let Err(e) = host.resize(width as u32, height as u32) {
                eprintln!("cannot resize the display: {e}");
                break 'running;
            }
        }
        let pixels = machine.mem.ega.to_indexed(width, height);
        for (i, pixel) in pixels.iter().enumerate() {
            let attribute = machine.mem.ega.palette[(*pixel & 0x0F) as usize];
            let (r, g, b) = video::attribute_to_rgb(attribute);
            rgb[i * 3] = r;
            rgb[i * 3 + 1] = g;
            rgb[i * 3 + 2] = b;
        }
        if let Err(e) = host.present(&rgb[..width * height * 3]) {
            eprintln!("cannot present a frame: {e}");
            break 'running;
        }

        // A line a second showing what ran as Rust, and how much of it is new
        // since the last line -- so a function that has stopped being reached
        // is visible rather than hidden behind a growing total.
        if tally && last_tally.elapsed() >= Duration::from_secs(1) {
            last_tally = Instant::now();
            let mut line = String::new();
            for (name, total) in &machine.ported_calls {
                let since = total - tallied.get(name).copied().unwrap_or(0);
                tallied.insert(name, *total);
                line.push_str(&format!("  {name} {total} (+{since})"));
            }
            if !line.is_empty() {
                println!("ports:{line}");
            }
        }

        if let Some(remaining) = frame_time.checked_sub(started.elapsed()) {
            std::thread::sleep(remaining);
        }
    }

    report_ported_calls(&machine);
}

fn report_ported_calls(machine: &dos::Machine) {
    if machine.ported_calls.is_empty() {
        return;
    }
    println!("calls that ran as Rust rather than as the original:");
    for (name, count) in &machine.ported_calls {
        println!("  {name:<20} {count}");
    }
}

fn default_game_root() -> PathBuf {
    PathBuf::from(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../original/game/qmajik"
    ))
}
