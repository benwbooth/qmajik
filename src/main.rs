use std::{env, error::Error, fs, process};

use qmajik::game::audio::{synthesize_events, to_wav, SAMPLE_RATE};
use qmajik::game::render::{
    render_sprite_overlay, render_terrain_viewport, Framebuffer, SpritePlacement, ViewportLayout,
    DEFAULT_SPRITE_COLOR, EGA_PALETTE,
};
use qmajik::game::sound::OriginalSoundEffect;
use qmajik::original::packed::QuickMajikGraphicsMode;
use qmajik::original::sheets::{load_pic_masks, load_terrain_tiles, write_rgba_png_file};
use qmajik::original::{mz::MzInfo, rumors::RumorTable, sheets::export_original_sheets};

fn main() {
    if let Err(err) = run() {
        eprintln!("{err}");
        process::exit(1);
    }
}

fn run() -> Result<(), Box<dyn Error>> {
    let mut args = env::args().skip(1);
    // No arguments launches the game directly (like MAJIK.EXE).
    let command = args.next().unwrap_or_else(|| "play".to_owned());

    match command.as_str() {
        // Differential-test port runner (`tools/difftest.py`): reads
        // `<fn> <u64 args...>` lines on stdin, writes `<u64 results...>` lines
        // — one output line per input. Runs the REAL Rust port so the harness
        // can diff it against the original executed in Unicorn.
        "portrun" => {
            use std::io::{BufRead, Write};
            let stdin = std::io::stdin();
            let stdout = std::io::stdout();
            let mut out = stdout.lock();
            for line in stdin.lock().lines() {
                let line = line?;
                let line = line.trim();
                if line.is_empty() {
                    continue;
                }
                let mut it = line.split_whitespace();
                let name = it.next().unwrap_or("");
                let a: Vec<u64> = it.filter_map(|t| t.parse().ok()).collect();
                let res = qmajik::game::portrun::dispatch(name, &a);
                let text: Vec<String> = res.iter().map(|v| v.to_string()).collect();
                writeln!(out, "{}", text.join(" "))?;
            }
            out.flush()?;
        }
        // Generic 1:1 PARITY harness. Each stdin line:
        //   <fn> <n_args> <arg...> <n_writes> <flat>:<byte>... <n_reads> <flat>...
        // Builds a flat Mem (load image), applies the setup byte writes, runs the
        // parity fn, and prints `<return> <read_byte...>` so difftest.py can diff
        // both the return value and any post-state memory the original wrote.
        "portrun-mem" => {
            use std::io::{BufRead, Write};
            let stdin = std::io::stdin();
            let stdout = std::io::stdout();
            let mut out = stdout.lock();
            for line in stdin.lock().lines() {
                let line = line?;
                let line = line.trim();
                if line.is_empty() {
                    continue;
                }
                let mut it = line.split_whitespace();
                let name = it.next().unwrap_or("").to_owned();
                let n_args: usize = it.next().and_then(|t| t.parse().ok()).unwrap_or(0);
                let a: Vec<i64> = (0..n_args)
                    .filter_map(|_| it.next().and_then(|t| t.parse().ok()))
                    .collect();
                let mut mem = qmajik::game::parity::Mem::new();
                let n_writes: usize = it.next().and_then(|t| t.parse().ok()).unwrap_or(0);
                for _ in 0..n_writes {
                    if let Some(tok) = it.next() {
                        if let Some((off, val)) = tok.split_once(':') {
                            if let (Ok(off), Ok(val)) = (off.parse::<usize>(), val.parse::<u8>()) {
                                mem.w8(off, val);
                            }
                        }
                    }
                }
                let ret = qmajik::game::parity::run(&name, &mut mem, &a);
                let n_reads: usize = it.next().and_then(|t| t.parse().ok()).unwrap_or(0);
                let reads: Vec<String> = (0..n_reads)
                    .filter_map(|_| it.next().and_then(|t| t.parse::<usize>().ok()))
                    .map(|off| mem.r8(off).to_string())
                    .collect();
                // Full return value (parity fns return AX as u16 for word
                // results, or a flat address for far-pointer results).
                let ret = ret.map(|v| v.to_string()).unwrap_or_default();
                writeln!(out, "{} {}", ret, reads.join(" "))?;
            }
            out.flush()?;
        }
        "play" => {
            let _source_dir = args
                .next()
                .unwrap_or_else(|| "original/game/qmajik".to_owned());
            #[cfg(all(feature = "graphics", feature = "sound"))]
            {
                qmajik::game::session::run(&_source_dir, 2)?;
            }
            #[cfg(not(all(feature = "graphics", feature = "sound")))]
            {
                eprintln!(
                    "`play` needs the default graphics+sound build; this binary was built \
                     --no-default-features (headless)."
                );
            }
        }
        "decode-rumors" => {
            let path = args
                .next()
                .unwrap_or_else(|| "original/game/qmajik/RUMORS.H".to_owned());
            let text = fs::read_to_string(path)?;
            let table = RumorTable::parse(&text)?;
            for rumor in table.rumors() {
                println!("{rumor}");
            }
        }
        "mz-info" => {
            let path = args
                .next()
                .unwrap_or_else(|| "original/game/qmajik/MAJIK.EXE".to_owned());
            let data = fs::read(path)?;
            let info = MzInfo::parse(&data)?;
            println!("file_bytes={}", info.file_len);
            println!("file_image_bytes={}", info.file_image_bytes);
            println!("header_bytes={}", info.header_bytes);
            println!("load_image_bytes={}", info.load_image_bytes);
            println!("relocations={}", info.header.e_crlc);
            println!("entry={:04x}:{:04x}", info.header.e_cs, info.header.e_ip);
            println!("stack={:04x}:{:04x}", info.header.e_ss, info.header.e_sp);
        }
        "export-sheets" => {
            let source_dir = args
                .next()
                .unwrap_or_else(|| "original/game/qmajik".to_owned());
            let output_dir = args
                .next()
                .unwrap_or_else(|| "analysis/images/resource-sheets".to_owned());
            for sheet in export_original_sheets(source_dir, output_dir)? {
                println!(
                    "{} {}x{} tiles={}",
                    sheet.path.display(),
                    sheet.width,
                    sheet.height,
                    sheet.tiles
                );
            }
        }
        "sound-events" => {
            // The audio oracle's port side: each selector's modeled event
            // list in the emulator capture's primitive language —
            // tools/audiolog_diff.py compares it against the REAL sound
            // dispatch (`0x3625:0x1249`) called per selector under the
            // audio stubs.
            use qmajik::game::sound::{
                sound_selector_events, PcSpeakerDuration, PcSpeakerEvent, PcSpeakerRepeat,
            };
            for selector in 0..=20u16 {
                let Some(events) = sound_selector_events(selector) else {
                    println!("sel {selector} UNMODELED");
                    continue;
                };
                for ev in events {
                    let line = match ev {
                        PcSpeakerEvent::CenteredNoise {
                            center_divisor,
                            divisor_span,
                            duration,
                        } => match duration {
                            PcSpeakerDuration::Fixed { units } => {
                                format!("noise {center_divisor} {divisor_span} {units}")
                            }
                            PcSpeakerDuration::RandomOffset {
                                base_units,
                                offset_modulus,
                            } => format!(
                                "noise-rand-center {center_divisor} {divisor_span} {base_units} {offset_modulus}"
                            ),
                        },
                        PcSpeakerEvent::RandomToneRun {
                            base_divisor,
                            divisor_span,
                            repeats,
                            delay_units,
                        } => match repeats {
                            PcSpeakerRepeat::Fixed { count } => format!(
                                "tone-run {base_divisor} {divisor_span} {count} {}",
                                delay_units.map(i64::from).unwrap_or(-1)
                            ),
                            PcSpeakerRepeat::DurationScaled { units } => format!(
                                "tone-run-scaled {base_divisor} {divisor_span} {units} {}",
                                delay_units.map(i64::from).unwrap_or(-1)
                            ),
                        },
                        PcSpeakerEvent::Tone {
                            pit_divisor,
                            delay_units,
                        } => format!("tone {pit_divisor} {delay_units}"),
                        PcSpeakerEvent::Delay { delay_units } => format!("delay {delay_units}"),
                        PcSpeakerEvent::StopIfInputPending => "stop-if-input".to_owned(),
                        PcSpeakerEvent::Silence => "nosound".to_owned(),
                    };
                    println!("sel {selector} {line}");
                }
            }
        }
        "render-title" => {
            let source_dir = args
                .next()
                .unwrap_or_else(|| "original/game/qmajik".to_owned());
            let out = args
                .next()
                .unwrap_or_else(|| "analysis/images/title-demo.png".to_owned());
            let session = qmajik::game::session::Session::load(&source_dir)?;
            let (w, h) = session.screen_size();
            let mut fb = Framebuffer::new(w, h);
            session.render_title(&mut fb);
            write_rgba_png_file(&out, fb.width, fb.height, &fb.pixels)?;
            println!("{out}  {w}x{h}");
        }
        "render-play" => {
            let source_dir = args
                .next()
                .unwrap_or_else(|| "original/game/qmajik".to_owned());
            let out = args
                .next()
                .unwrap_or_else(|| "analysis/images/play-demo.png".to_owned());
            let mut session = qmajik::game::session::Session::load(&source_dir)?;
            session.stage = qmajik::game::session::Stage::Play;
            let (w, h) = session.screen_size();
            let mut fb = Framebuffer::new(w, h);
            session.render(&mut fb);
            write_rgba_png_file(&out, fb.width, fb.height, &fb.pixels)?;
            println!("{out}  {w}x{h}");
        }
        "render-menu" => {
            let source_dir = args
                .next()
                .unwrap_or_else(|| "original/game/qmajik".to_owned());
            let out = args
                .next()
                .unwrap_or_else(|| "analysis/images/menu-demo.png".to_owned());
            let session = qmajik::game::session::Session::load(&source_dir)?;
            let (w, h) = session.screen_size();
            let mut fb = Framebuffer::new(w, h);
            session.render_menu(&mut fb);
            write_rgba_png_file(&out, fb.width, fb.height, &fb.pixels)?;
            println!("{out}  {w}x{h}");
        }
        "render-map" => {
            use qmajik::game::map::{GameMap, Position};
            use qmajik::game::mapgen::{generate_map, terrain_tile_index};
            use qmajik::game::rng::Rng;
            let source_dir = args
                .next()
                .unwrap_or_else(|| "original/game/qmajik".to_owned());
            let out = args
                .next()
                .unwrap_or_else(|| "analysis/images/map-demo.png".to_owned());
            let tiles = load_terrain_tiles(&source_dir, QuickMajikGraphicsMode::Ega)?;
            let (tw, th) = tiles
                .first()
                .map(|t| (t.width as u32, t.height as u32))
                .unwrap_or((16, 16));
            let mut map = GameMap::new();
            let mut word0_table = vec![None; 0x12c];
            generate_map(&mut map, &mut word0_table, &mut Rng::new(0x1234), 0x14);
            let (cols, rows) = (100u32, 50u32);
            let _ = terrain_tile_index; // (tile render available; debug view below)
                                        // Debug view: colour each cell by its terrain code so the cave
                                        // structure is visible — floor(2)=black, wall(3)=grey, hard-wall(8)=blue.
            let scale = 6u32;
            let mut fb = Framebuffer::new(cols * scale, rows * scale);
            for row in 0..rows {
                for col in 0..cols {
                    let code = map
                        .tile_cell(Position {
                            x: col as u16,
                            y: row as u16,
                        })
                        .map(|c| c.word6)
                        .unwrap_or(0);
                    let color = match code {
                        2 => [0x00, 0x00, 0x00, 0xff],
                        3 => [0x88, 0x88, 0x88, 0xff],
                        8 => [0x00, 0x00, 0xaa, 0xff],
                        _ => [0x22, 0x00, 0x00, 0xff],
                    };
                    for dy in 0..scale {
                        for dx in 0..scale {
                            fb.set_pixel(
                                (col * scale + dx) as i32,
                                (row * scale + dy) as i32,
                                color,
                            );
                        }
                    }
                }
            }
            let _ = (tw, th, tiles);
            write_rgba_png_file(&out, fb.width, fb.height, &fb.pixels)?;
            println!("{out}  {}x{}", fb.width, fb.height);
        }
        "render-screen" => {
            let source_dir = args
                .next()
                .unwrap_or_else(|| "original/game/qmajik".to_owned());
            let out = args
                .next()
                .unwrap_or_else(|| "analysis/images/screen-demo.png".to_owned());
            let tiles = load_terrain_tiles(&source_dir, QuickMajikGraphicsMode::Ega)?;
            let sprites = load_pic_masks(&source_dir, QuickMajikGraphicsMode::Ega)?;
            let (tw, th) = tiles
                .first()
                .map(|t| (t.width as u32, t.height as u32))
                .unwrap_or((16, 16));
            let layout = ViewportLayout {
                origin_x: 0,
                origin_y: 0,
                cols: 20,
                rows: 12,
                tile_width: tw,
                tile_height: th,
            };
            let mut fb = Framebuffer::new(layout.cols * tw, layout.rows * th);
            fb.clear(EGA_PALETTE[0]);
            // Demo map: tile each cell across the decoded terrain set so the whole
            // sheet is visible in-context, then drop a sprite in the middle.
            render_terrain_viewport(&mut fb, &layout, &tiles, &EGA_PALETTE, |col, row| {
                Some(((row * layout.cols + col) as usize) % tiles.len().max(1))
            });
            if !sprites.is_empty() {
                render_sprite_overlay(
                    &mut fb,
                    &layout,
                    &sprites,
                    &[SpritePlacement {
                        col: 10,
                        row: 6,
                        sprite_index: 0,
                        color: DEFAULT_SPRITE_COLOR,
                    }],
                );
            }
            write_rgba_png_file(&out, fb.width, fb.height, &fb.pixels)?;
            println!(
                "{out}  {}x{}  terrain={} sprites={}",
                fb.width,
                fb.height,
                tiles.len(),
                sprites.len()
            );
        }
        "lockstep-state" => {
            // Per-turn differ seeded from the ORIGINAL's captured post-mapgen
            // state (emu_boot --capture-state -> the .txt sidecar): terrain,
            // actors, and RNG cursor come from the booted binary, so turn
            // diffing does not depend on draw-exact mapgen. Limitations (to
            // capture later): tile objects/floor items and the player's
            // class loadout are not yet in the capture.
            let path = args.next().ok_or("lockstep-state <state.txt> <keys>")?;
            let keys = args.next().unwrap_or_default();
            let text = fs::read_to_string(path)?;
            // One `actor` sidecar line: the ORIGINAL's actor record fields
            // the differ seeds (offsets per the decoded record layout).
            struct CapturedActor {
                is_player: bool,
                x: u8,
                y: u8,
                /// `+0x10` — DAMAGE-TAKEN in the original (0 when healthy),
                /// not current hp.
                damage_taken: i16,
                actor_type: u8,
                sprite: u8,
                state_flags: u8,
                status_flags: u8,
                save_stat: u8,
                potency_stat: u8,
                /// `+0x24` — the scheduler's absolute due-time in subticks
                /// (actors act when it equals the swept subtick; costs
                /// accumulate into it).
                sched_due: u16,
                /// `+0x2f` — activity/behavior state.
                activity_state: u8,
                /// The descriptor's base turn cost (byte `+0x19` via the
                /// actor's `+0x14` descriptor pointer) — the per-action
                /// `+0x24` increment.
                turn_cost: u8,
                /// Tactic-classifier inputs: descriptor words `+0x0e`/`+0x10`.
                descriptor_max_hp: u16,
                descriptor_current_hp: u16,
                /// Descriptor byte `+0x03` (pursuit give-up range class).
                pursuit_range_class: u8,
                /// `+0x1c/+0x1e` loadout-head presence (at-feet pickup gate).
                has_loadout: bool,
                /// Descriptor byte `+0x07` (move-speed stat, divisor bands).
                move_speed_stat: u8,
            }
            // One `effect` sidecar line: a child-effect record from the
            // actor's `+0x08` chain (the creature-AI drivers).
            struct CapturedEffect {
                actor_index: usize,
                kind: u16,
                callback: u16,
                code: u16,
                param: u16,
                magnitude: i16,
            }
            let mut seed = 0u32;
            let mut null_target_junk = (0u8, 0u8);
            let mut grid_rows: Vec<Vec<u16>> = Vec::new();
            let mut fov_rows: Vec<Vec<u16>> = Vec::new();
            let mut obj_slots: std::collections::HashMap<usize, Vec<u8>> =
                std::collections::HashMap::new();
            let mut word0_rows: Vec<Vec<u16>> = Vec::new();
            let mut room_rows: Vec<Vec<u16>> = Vec::new();
            let mut score_rows: Vec<Vec<i16>> = Vec::new();
            let mut perceptions: std::collections::HashMap<usize, i16> =
                std::collections::HashMap::new();
            let mut room_lights: std::collections::HashMap<usize, i16> =
                std::collections::HashMap::new();
            let mut captured: Vec<CapturedActor> = Vec::new();
            let mut captured_effects: Vec<CapturedEffect> = Vec::new();
            let mut pass_rows: Vec<Vec<u8>> = Vec::new();
            // Per-cell display codes from the REAL resolver `0xdeff` called
            // in the booted original (word0-occupied cells only): the objects'
            // nested `0x413` display children aren't otherwise in the capture.
            let mut cell_disp: std::collections::HashMap<(u8, u8), u8> =
                std::collections::HashMap::new();
            // The DISPLAY GRID [4057:0x13b] at capture time (glyph lo, flags
            // hi) + the sticky viewport origins [0x114/0x116] / [0x129/0x12b].
            let mut disp_rows: Vec<Vec<u16>> = Vec::new();
            let mut disp_origin: Option<(i16, i16, i16, i16)> = None;
            // The REAL 0xcc06 ray-opacity verdicts per cell (1 = blocks).
            let mut sight_rows: Vec<Vec<u8>> = Vec::new();
            // The scheduled-event queue at capture (head [4057:0x131]):
            // level timers like the selector-173 hazard scatter every 95
            // ticks — state the differ found missing at fuzz t43.
            let mut sched_events: Vec<(u16, u16, u16, i32)> = Vec::new();
            // Item +0x14 child chains (objchild slot,kind,cb,code,param,mag)
            // — walked from the booted original's records.
            let mut obj_children: std::collections::HashMap<usize, Vec<[u16; 5]>> =
                std::collections::HashMap::new();
            for line in text.lines() {
                let mut it = line.splitn(2, ' ');
                match (it.next(), it.next()) {
                    (Some("seed"), Some(v)) => seed = v.trim().parse()?,
                    (Some("nulltarget"), Some(v)) => {
                        let f: Vec<u8> = v
                            .split(',')
                            .map(|t| t.trim().parse().unwrap_or(0))
                            .collect();
                        null_target_junk = (f[0], *f.get(1).unwrap_or(&0));
                    }
                    (Some("grid"), Some(v)) => {
                        grid_rows.push(v.split(',').map(|t| t.parse().unwrap_or(0)).collect())
                    }
                    (Some("objslot"), Some(v)) => {
                        let mut it2 = v.splitn(2, ',');
                        if let (Some(slot), Some(hex)) = (it2.next(), it2.next()) {
                            let slot: usize = slot.trim().parse().unwrap_or(0);
                            let bytes: Vec<u8> = (0..hex.trim().len() / 2)
                                .map(|k| {
                                    u8::from_str_radix(&hex.trim()[k * 2..k * 2 + 2], 16)
                                        .unwrap_or(0)
                                })
                                .collect();
                            obj_slots.insert(slot, bytes);
                        }
                    }
                    (Some("word0"), Some(v)) => word0_rows.push(
                        v.split(',')
                            .map(|t| t.trim().parse().unwrap_or(0))
                            .collect::<Vec<u16>>(),
                    ),
                    (Some("room"), Some(v)) => room_rows.push(
                        v.split(',')
                            .map(|t| t.trim().parse().unwrap_or(0))
                            .collect::<Vec<u16>>(),
                    ),
                    (Some("roomlight"), Some(v)) => {
                        let mut it2 = v.splitn(2, ',');
                        if let (Some(s), Some(l)) = (it2.next(), it2.next()) {
                            room_lights.insert(
                                s.trim().parse::<usize>().unwrap_or(0),
                                l.trim().parse::<i16>().unwrap_or(0),
                            );
                        }
                    }
                    (Some("perception"), Some(v)) => {
                        let mut it2 = v.splitn(2, ',');
                        if let (Some(s), Some(p)) = (it2.next(), it2.next()) {
                            perceptions.insert(
                                s.trim().parse::<usize>().unwrap_or(0),
                                p.trim().parse::<i16>().unwrap_or(0),
                            );
                        }
                    }
                    (Some("score"), Some(v)) => score_rows.push(
                        v.split(",")
                            .map(|t| t.trim().parse().unwrap_or(0))
                            .collect::<Vec<i16>>(),
                    ),
                    (Some("fov"), Some(v)) => fov_rows.push(
                        v.split(',')
                            .map(|t| t.trim().parse().unwrap_or(0))
                            .collect::<Vec<u16>>(),
                    ),
                    (Some("celldisp"), Some(v)) => {
                        let f: Vec<u16> = v
                            .split(',')
                            .map(|t| t.trim().parse().unwrap_or(0))
                            .collect();
                        if f.len() == 3 {
                            cell_disp.insert((f[0] as u8, f[1] as u8), f[2] as u8);
                        }
                    }
                    (Some("disp"), Some(v)) => disp_rows.push(
                        v.split(',')
                            .map(|t| t.trim().parse().unwrap_or(0))
                            .collect::<Vec<u16>>(),
                    ),
                    (Some("objchild"), Some(v)) => {
                        let f: Vec<u16> = v
                            .split(',')
                            .map(|t| t.trim().parse().unwrap_or(0))
                            .collect();
                        if f.len() == 6 {
                            obj_children
                                .entry(f[0] as usize)
                                .or_default()
                                .push([f[1], f[2], f[3], f[4], f[5]]);
                        }
                    }
                    (Some("schedevent"), Some(v)) => {
                        let f: Vec<i32> = v
                            .split(',')
                            .map(|t| t.trim().parse().unwrap_or(0))
                            .collect();
                        if f.len() == 4 {
                            sched_events.push((f[0] as u16, f[1] as u16, f[2] as u16, f[3]));
                        }
                    }
                    (Some("sight"), Some(v)) => sight_rows.push(
                        v.split(',')
                            .map(|t| t.trim().parse().unwrap_or(0))
                            .collect::<Vec<u8>>(),
                    ),
                    (Some("disporigin"), Some(v)) => {
                        let f: Vec<i16> = v
                            .split(',')
                            .map(|t| t.trim().parse().unwrap_or(0))
                            .collect();
                        if f.len() == 4 {
                            disp_origin = Some((f[0], f[1], f[2], f[3]));
                        }
                    }
                    (Some("actor"), Some(v)) => {
                        let f: Vec<i32> = v.split(',').map(|t| t.parse().unwrap_or(0)).collect();
                        if f.len() >= 8 {
                            captured.push(CapturedActor {
                                is_player: f[0] != 0,
                                x: f[1] as u8,
                                y: f[2] as u8,
                                damage_taken: f[3] as i16,
                                actor_type: f[4] as u8,
                                sprite: f[5] as u8,
                                state_flags: f[6] as u8,
                                status_flags: f[7] as u8,
                                save_stat: f.get(8).copied().unwrap_or(0) as u8,
                                potency_stat: f.get(9).copied().unwrap_or(0) as u8,
                                sched_due: f.get(10).copied().unwrap_or(0) as u16,
                                activity_state: f.get(11).copied().unwrap_or(0) as u8,
                                turn_cost: f.get(12).copied().unwrap_or(1) as u8,
                                descriptor_max_hp: f.get(13).copied().unwrap_or(0) as u16,
                                descriptor_current_hp: f.get(14).copied().unwrap_or(0) as u16,
                                pursuit_range_class: f.get(15).copied().unwrap_or(0) as u8,
                                has_loadout: f.get(16).copied().unwrap_or(0) != 0,
                                move_speed_stat: f.get(17).copied().unwrap_or(0) as u8,
                            });
                        }
                    }
                    (Some("pass"), Some(v)) => {
                        pass_rows.push(v.trim().bytes().map(|b| (b == b'1') as u8).collect());
                    }
                    (Some("effect"), Some(v)) => {
                        // actor_index,kind,callback,flags,code,param,magnitude
                        let f: Vec<i64> = v.split(',').map(|t| t.parse().unwrap_or(0)).collect();
                        if f.len() >= 7 {
                            captured_effects.push(CapturedEffect {
                                actor_index: f[0] as usize,
                                kind: f[1] as u16,
                                callback: f[2] as u16,
                                code: f[4] as u16,
                                param: f[5] as u16,
                                magnitude: f[6] as i16,
                            });
                        }
                    }
                    _ => {}
                }
            }
            let mut game = qmajik::game::runtime::Game::new_level(0x1234);
            game.null_target_junk = null_target_junk;
            // Terrain: overwrite every cell with the captured grid.
            for (x, row) in grid_rows.iter().enumerate() {
                for (y, &w6) in row.iter().enumerate() {
                    game.map.set_tile_word6(
                        qmajik::game::map::Position {
                            x: x as u16,
                            y: y as u16,
                        },
                        w6,
                    );
                }
            }
            // Actors: replace everything with the captured records (player
            // keeps the generated class internals; pos/hp/type/flags come
            // from the capture — the diffable core).
            game.actors.truncate(1);
            for actor in captured {
                // The captured `damage_taken` (+0x10) is 0 on healthy actors —
                // never write it into the port's current-hp field (a seeded
                // player with hp 0 read as dead and player_step early-outed).
                // Keep generated/typed hp until the damage-vs-max semantics
                // are ported; positions and RNG remain the hard diff fields.
                if actor.is_player {
                    let p = game.player;
                    game.actors[p].x = actor.x;
                    game.actors[p].y = actor.y;
                    if actor.damage_taken > 0 {
                        game.actors[p].hit_points = actor.damage_taken;
                    }
                    game.actors[p].sprite_index = actor.sprite;
                    game.actors[p].sched_next = actor.sched_due;
                    game.actors[p].activity_state = actor.activity_state;
                    // The +0x24 increment base: descriptor cost byte (the
                    // current-actor minimum 2 applies at resolve time).
                    game.actors[p].move_delay = actor.turn_cost.max(1);
                    game.actors[p].descriptor_max_hp = actor.descriptor_max_hp;
                    game.actors[p].descriptor_current_hp = actor.descriptor_current_hp;
                    // The sweep base: the player's due-time is the current
                    // subtick when the capture was taken.
                    game.world_tick = actor.sched_due;
                    // The captured effect chain REPLACES the generated one —
                    // otherwise the generated hunger/famine children tick
                    // draws the original doesn't make (lockstep-attributed
                    // to tick_effects' famine path).
                    game.actors[p].descriptor_max_hp = actor.descriptor_max_hp;
                    game.actors[p].descriptor_current_hp = actor.descriptor_current_hp;
                    game.actors[p].pursuit_range_class = actor.pursuit_range_class;
                    game.actors[p].tactics_loadout_present = actor.has_loadout;
                    game.actors[p].child_effects.clear();
                } else {
                    let mut a =
                        qmajik::game::runtime::ActorRecord::at(actor.x, actor.y, actor.actor_type);
                    a.hit_points = if actor.damage_taken > 0 {
                        actor.damage_taken
                    } else {
                        8
                    };
                    a.max_hit_points = a.hit_points;
                    a.sprite_index = actor.sprite;
                    a.state_flags = actor.state_flags;
                    a.status_flags = actor.status_flags;
                    a.save_stat = actor.save_stat;
                    a.potency_stat = actor.potency_stat;
                    a.sched_next = actor.sched_due;
                    a.activity_state = actor.activity_state;
                    a.move_delay = actor.turn_cost.max(1);
                    a.descriptor_max_hp = actor.descriptor_max_hp;
                    a.descriptor_current_hp = actor.descriptor_current_hp;
                    // A creature's live hp = descriptor current hp minus
                    // damage taken (the +0x10 field; 0 when healthy) —
                    // class-template hp is far too small (first-hit kills
                    // where the oracle's exchange continues).
                    if actor.descriptor_current_hp > 0 {
                        a.hit_points =
                            actor.descriptor_current_hp as i16 - actor.damage_taken.max(0);
                        a.max_hit_points = actor.descriptor_max_hp as i16;
                    }
                    a.pursuit_range_class = actor.pursuit_range_class;
                    a.tactics_loadout_present = actor.has_loadout;
                    a.move_speed_stat = actor.move_speed_stat;
                    game.actors.push(a);
                }
            }
            // Attach the captured child-effect chains: captured actor index i
            // maps to game.actors[i] (player replaced in place at 0, others
            // pushed in scheduler order).
            for effect in captured_effects {
                if let Some(actor) = game.actors.get_mut(effect.actor_index) {
                    actor
                        .child_effects
                        .push(qmajik::game::runtime::ChildEffect {
                            kind: effect.kind,
                            callback_selector: effect.callback,
                            pending_target_record_index: None,
                            active_target_record_index: None,
                            code: effect.code,
                            parameter: effect.param,
                            magnitude: effect.magnitude,
                            record_id: 0,
                            status_companion: None,
                            state_flags_to_clear: 0,
                            status_flags_to_clear: 0,
                        });
                }
            }
            if pass_rows.len() == 100 {
                let mut pass: Vec<u8> = pass_rows.into_iter().flatten().collect();
                // The 0xCABA capture ran with actors placed and the live
                // probe COUNTS actors — clear the cells under captured
                // actor positions back to terrain (the live-actor overlay
                // in `lockstep_cell_blocked` re-adds occupancy dynamically).
                for a in &game.actors {
                    pass[a.x as usize * 50 + a.y as usize] = 0;
                }
                game.lockstep_passability = Some(pass);
            }
            for (idx, p) in &perceptions {
                if *idx < game.actors.len() {
                    game.actors[*idx].perception_score = *p;
                }
            }
            if score_rows.len() == 100 {
                // The LIVE 0x23760 per-cell score (captures the darkness
                // rooms the roomlight model missed).
                game.lockstep_cell_light = Some(score_rows.into_iter().flatten().collect());
            } else if room_rows.len() == 100 {
                // Per-cell LIGHT (0x23760): room's first kind-0x25 child
                // magnitude + depth ambient (depth 75 -> +0x19 = 25).
                let mut light = vec![0i16; 5000];
                for x in 0..100usize {
                    for y in 0..50usize {
                        let slot = room_rows[x][y] as usize;
                        let base = room_lights.get(&slot).copied().unwrap_or(0);
                        light[x * 50 + y] = base + 25;
                    }
                }
                game.lockstep_cell_light = Some(light);
            }
            if fov_rows.len() == 100 {
                game.lockstep_fov = Some(fov_rows.into_iter().flatten().collect());
            }
            if sight_rows.len() == 100 {
                game.lockstep_sight_block = Some(sight_rows.into_iter().flatten().collect());
            }
            if let Some(pass) = &game.lockstep_passability {
                // Sight-blocking objects: CABA-blocked floor cells (word6
                // not 3/8) with no captured actor standing there.
                let mut mask = vec![0u8; 5000];
                for x in 0..100usize {
                    for y in 0..50usize {
                        let w6 = grid_rows[x][y];
                        let occupied = game
                            .actors
                            .iter()
                            .any(|a| (a.x as usize, a.y as usize) == (x, y));
                        if pass[x * 50 + y] == 1 && w6 != 3 && w6 != 8 && !occupied {
                            mask[x * 50 + y] = 1;
                        }
                    }
                }
                game.lockstep_object_block = Some(mask);
            }
            game.floor_items.clear();
            // Seed the captured floor items: cell word0 = slot into the
            // [40ac:0x0a] object registry (record: condition +0xa, state
            // +0xb, quantity +0xc, kind/variant ~+0xd/+0xe, descriptor
            // +0xf, flags +0x10 — the documented item byte layout).
            if word0_rows.len() == 100 {
                for x in 0..100usize {
                    for y in 0..50usize {
                        let slot = word0_rows[x][y] as usize;
                        if slot == 0 {
                            continue;
                        }
                        if let Some(b) = obj_slots.get(&slot) {
                            let item = qmajik::game::runtime::Item {
                                kind: b[0xd],
                                variant: b[0xe],
                                descriptor_index: b[0xf],
                                // The cell's display code from the REAL `0xdeff`
                                // (celldisp sidecar rows) — doors/gratings draw
                                // through their nested `0x413` children.
                                glyph: cell_disp
                                    .get(&(x as u8, y as u8))
                                    .copied()
                                    .unwrap_or(0),
                                name: String::new(),
                                condition: b[0xa],
                                state: b[0xb],
                                quantity: b[0xc],
                                inventory_flags: u16::from_le_bytes([b[0x10], b[0x11]]),
                                magnitude: 0,
                                child_effect_head: None,
                                // The captured +0x14 chain: kind/cb/code/param/mag
                                // per child — the full-state differ's item layer.
                                child_effects: obj_children
                                    .get(&slot)
                                    .map(|children| {
                                        children
                                            .iter()
                                            .map(|c| qmajik::game::item_action::StackableItemChildEffectRecord {
                                                next_child_effect_record: None,
                                                previous_child_effect_record: None,
                                                effect_kind: c[0],
                                                callback_selector: c[1],
                                                effect_flags: 0,
                                                effect_code: c[2],
                                                effect_parameter: c[3],
                                                effect_magnitude: c[4],
                                            })
                                            .collect()
                                    })
                                    .unwrap_or_default(),
                                actor_death_drop_marker: None,
                                spellbook: None,
                            };
                            game.floor_items.push((x as u8, y as u8, item));
                        } else if let Some(&glyph) = cell_disp.get(&(x as u8, y as u8)) {
                            // Object record absent from the capture but the
                            // REAL `0xdeff` resolved a display code for the
                            // cell — seed a display-only placeholder so the
                            // vision sweep stamps the right glyph.
                            game.floor_items.push((
                                x as u8,
                                y as u8,
                                qmajik::game::runtime::Item {
                                    kind: 0,
                                    variant: 0,
                                    descriptor_index: 0,
                                    glyph,
                                    name: String::new(),
                                    condition: 0,
                                    state: 0,
                                    quantity: 0,
                                    inventory_flags: 0,
                                    magnitude: 0,
                                    child_effect_head: None,
                                    child_effects: obj_children
                                        .get(&slot)
                                        .map(|children| {
                                            children
                                                .iter()
                                                .map(|c| qmajik::game::item_action::StackableItemChildEffectRecord {
                                                    next_child_effect_record: None,
                                                    previous_child_effect_record: None,
                                                    effect_kind: c[0],
                                                    callback_selector: c[1],
                                                    effect_flags: 0,
                                                    effect_code: c[2],
                                                    effect_parameter: c[3],
                                                    effect_magnitude: c[4],
                                                })
                                                .collect()
                                        })
                                        .unwrap_or_default(),
                                    actor_death_drop_marker: None,
                                    spellbook: None,
                                },
                            ));
                        }
                    }
                }
            }
            for (fire, interval, sel, src) in &sched_events {
                game.scheduled_events
                    .push(qmajik::game::runtime::ScheduledStatusEvent {
                        fire_tick: *fire,
                        selector: *sel,
                        source_actor: (*src).max(0) as usize,
                        status_child_record_id: 0,
                        decrement: 0,
                        reschedule_interval: *interval,
                    });
            }
            game.rng = qmajik::game::rng::Rng::new(seed);
            if std::env::var("QMAJIK_RENDER_FRAME").is_ok() {
                // The display-frame oracle: what the FIRST redraw would put
                // on screen — each viewport cell through the display gate
                // (`0x52f8`: radius 12 + LOS + light vs 100-perception),
                // actor sprite over terrain. Compared against the captured
                // blit list of the booted original.
                let p = game.player();
                let (px, py) = (p.x as i32, p.y as i32);
                let (cols, rows) = (25i32, 16i32);
                let ox = (px - cols / 2).clamp(0, 100 - cols);
                let oy = (py - rows / 2).clamp(0, 50 - rows);
                println!("origin {ox},{oy}");
                for row in 0..rows {
                    for col in 0..cols {
                        let (x, y) = (ox + col, oy + row);
                        let visible = (x == px && y == py) || game.player_sees_cell(x, y);
                        if !visible {
                            continue;
                        }
                        if let Some(i) = game
                            .actors
                            .iter()
                            .position(|a| a.hit_points >= 0 && (a.x as i32, a.y as i32) == (x, y))
                        {
                            println!("cell {col},{row} actor:{}", game.actors[i].sprite_index);
                        } else if let Some(cell) = game
                            .map
                            .tile_cell(qmajik::game::map::Position::new(x as u16, y as u16))
                        {
                            println!("cell {col},{row} terrain:{}", cell.word6);
                        }
                    }
                }
                return Ok(());
            }
            let emit = |game: &qmajik::game::runtime::Game, turn: usize, key: char| {
                let p = game.player();
                let actors: Vec<String> = game
                    .actors
                    .iter()
                    .map(|a| format!("[{},{},{},{}]", a.x, a.y, a.hit_points, a.sched_next))
                    .collect();
                println!(
                    "{{\"turn\":{turn},\"key\":\"{key}\",\"px\":{},\"py\":{},\"hp\":{},\"rng\":{},\"actors\":[{}]}}",
                    p.x, p.y, p.hit_points, game.rng.state(), actors.join(",")
                );
            };
            if let Ok(out) = std::env::var("QMAJIK_RENDER_DISP") {
                // The pixel oracle's port side: seed the captured display
                // grid + origins, optionally play keys through the display
                // engine, then render the grid through the tileset —
                // compared pixel-for-pixel against tools/vga_frame.py.
                game.display_begin();
                if disp_rows.len() == 100 {
                    for x in 0..100usize {
                        for y in 0..50usize {
                            let w = disp_rows[x][y];
                            let cell = &mut game.map.aux_cells_mut()[x * 50 + y];
                            cell.glyph = (w & 0xff) as u8;
                            cell.flags = (w >> 8) as u8;
                        }
                    }
                }
                if let Some((ox, oy, pox, poy)) = disp_origin {
                    game.display_origin = (ox, oy);
                    game.display_prev_origin = (pox, poy);
                }
                for key in keys.chars() {
                    let (dx, dy) = match key {
                        'h' => (-1, 0),
                        'l' => (1, 0),
                        'k' => (0, -1),
                        'j' => (0, 1),
                        'y' => (-1, -1),
                        'u' => (1, -1),
                        'b' => (-1, 1),
                        'n' => (1, 1),
                        _ => continue,
                    };
                    game.player_step(dx, dy);
                    game.display_scroll_check(dx, dy);
                    game.display_vision_sweep();
                }
                let frame: usize = std::env::var("QMAJIK_SHIMMER_FRAME")
                    .ok()
                    .and_then(|v| v.parse().ok())
                    .unwrap_or(0);
                let session = qmajik::game::session::Session::load("original/game/qmajik")?;
                let (w, h) = session.screen_size();
                let mut fb = Framebuffer::new(w, h);
                session.render_display_frame(&mut fb, &game, frame);
                write_rgba_png_file(&out, fb.width, fb.height, &fb.pixels)?;
                println!("display frame written to {out}");
                return Ok(());
            }
            let full_state = std::env::var("QMAJIK_FULLSTATE").ok();
            let emit_full = |game: &qmajik::game::runtime::Game| -> String {
                // Canonical full-state (one JSON object per turn): every
                // actor's fields + child effects and every floor item's
                // fields + children — the E-axis differ's port side.
                let actors: Vec<String> = game
                    .actors
                    .iter()
                    .map(|a| {
                        let children: Vec<String> = a
                            .child_effects
                            .iter()
                            .map(|c| {
                                format!(
                                    "[{},{},{},{},{}]",
                                    c.kind, c.callback_selector, c.code, c.parameter, c.magnitude
                                )
                            })
                            .collect();
                        format!(
                            "{{\"x\":{},\"y\":{},\"hp\":{},\"due\":{},\"type\":{},\"glyph\":{},\"link\":{},\"ch\":[{}]}}",
                            a.x,
                            a.y,
                            a.hit_points,
                            a.sched_next,
                            a.actor_type,
                            a.sprite_index,
                            a.active_target_record_index.map(|t| t as i64).unwrap_or(-1),
                            children.join(",")
                        )
                    })
                    .collect();
                let items: Vec<String> = game
                    .floor_items
                    .iter()
                    .map(|(x, y, item)| {
                        let children: Vec<String> = item
                            .child_effects
                            .iter()
                            .map(|c| {
                                format!(
                                    "[{},{},{},{},{}]",
                                    c.effect_kind,
                                    c.callback_selector,
                                    c.effect_code,
                                    c.effect_parameter,
                                    c.effect_magnitude
                                )
                            })
                            .collect();
                        format!(
                            "{{\"x\":{x},\"y\":{y},\"kind\":{},\"qty\":{},\"flags\":{},\"ch\":[{}]}}",
                            item.kind,
                            item.quantity,
                            item.inventory_flags,
                            children.join(",")
                        )
                    })
                    .collect();
                format!(
                    "{{\"rng\":{},\"actors\":[{}],\"items\":[{}]}}",
                    game.rng.state(),
                    actors.join(","),
                    items.join(",")
                )
            };
            let mut full_lines: Vec<String> = Vec::new();
            if full_state.is_some() {
                full_lines.push(emit_full(&game));
            }
            let draw_log = std::env::var("QMAJIK_DRAWLOG").is_ok();
            // The display engine ALWAYS runs (the original's origin
            // scrolls regardless of any capture): the level timers'
            // scatter rolls viewport cells from [0x114/0x116], so a
            // stale origin silently forks the cell picks (fuzz t43).
            let drain_draws = |game: &mut qmajik::game::runtime::Game, turn: usize| {
                for ev in std::mem::take(&mut game.display_draw_log) {
                    println!(
                        "draw {turn} {} {},{} {:#04x}",
                        if ev.place { "place" } else { "vacate" },
                        ev.x,
                        ev.y,
                        ev.glyph
                    );
                }
            };
            {
                // The boot placement draw (`0xb478` after `[4057:0x6c]` is
                // set): the original's first frame shows only the player.
                game.display_begin();
                // Seed the captured DISPLAY GRID + sticky origins so the
                // scroll repaint diffs the same remembered glyphs.
                if disp_rows.len() == 100 {
                    for x in 0..100usize {
                        for y in 0..50usize {
                            let w = disp_rows[x][y];
                            let index = x * 50 + y;
                            let cell = &mut game.map.aux_cells_mut()[index];
                            cell.glyph = (w & 0xff) as u8;
                            cell.flags = (w >> 8) as u8;
                        }
                    }
                }
                if let Some((ox, oy, pox, poy)) = disp_origin {
                    game.display_origin = (ox, oy);
                    game.display_prev_origin = (pox, poy);
                }
                drain_draws(&mut game, 0);
            }
            emit(&game, 0, '-');
            for (turn, key) in keys.chars().enumerate() {
                let (dx, dy) = match key {
                    'h' => (-1, 0),
                    'l' => (1, 0),
                    'k' => (0, -1),
                    'j' => (0, 1),
                    'y' => (-1, -1),
                    'u' => (1, -1),
                    'b' => (-1, 1),
                    'n' => (1, 1),
                    _ => continue,
                };
                if game.sweep_resume.is_some() {
                    // An interrupted sweep: the oracle (turn-6 capture from
                    // t5.snap) shows the original FULLY INERT afterwards —
                    // zero draws, zero due movement, for at least 8 more
                    // keys (the hex held the player; the suspended walk
                    // never resumes within the route). Keys are no-ops in
                    // this state; the resume/hold-expiry semantics pend a
                    // longer oracle.
                    if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                        eprintln!("turn {} ({key}): inert (interrupted sweep)", turn + 1);
                    }
                    emit(&game, turn + 1, key);
                    continue;
                }
                let step = game.player_step(dx, dy);
                // The original's per-key display tail: the move handler's
                // scroll check (`0x570a` margin page-jump + repaint), then
                // the NEXT player-turn-start FOV update (`0x20bf1`) —
                // which runs before the following input read, so its
                // reveals land in this key's draw bucket.
                game.display_scroll_check(dx, dy);
                game.display_vision_sweep();
                if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                    eprintln!(
                        "turn {} ({key}): acted={} origin={:?} msg={:?}",
                        turn + 1,
                        step.acted,
                        game.display_origin,
                        step.message
                    );
                }
                if draw_log {
                    drain_draws(&mut game, turn + 1);
                }
                if full_state.is_some() {
                    full_lines.push(emit_full(&game));
                }
                emit(&game, turn + 1, key);
            }
            if let Some(path) = full_state {
                fs::write(&path, format!("[{}]", full_lines.join(",\n")))?;
                eprintln!("full-state written to {path}");
            }
        }
        "lockstep" => {
            // Per-turn state vector for the lockstep differ: seed + key string
            // in, one JSON line of observable state per turn out. The original
            // side (tools/emu_boot.py) emits the same vector from the booted
            // binary; tools diff them turn by turn.
            let seed = args
                .next()
                .map(|s| u32::from_str_radix(s.trim_start_matches("0x"), 16))
                .transpose()?
                .unwrap_or(0x1234);
            let keys = args.next().unwrap_or_default();
            let mut game = qmajik::game::runtime::Game::new_populated_level(seed);
            let state = |game: &qmajik::game::runtime::Game, turn: usize, key: char| {
                let p = game.player();
                let actors: Vec<String> = game
                    .actors
                    .iter()
                    .map(|a| format!("[{},{},{},{}]", a.x, a.y, a.hit_points, a.sprite_index))
                    .collect();
                println!(
                    "{{\"turn\":{turn},\"key\":\"{key}\",\"px\":{},\"py\":{},\"hp\":{},\"rng\":{},\"actors\":[{}]}}",
                    p.x,
                    p.y,
                    p.hit_points,
                    game.rng.state(),
                    actors.join(",")
                );
            };
            state(&game, 0, '-');
            for (turn, key) in keys.chars().enumerate() {
                let (dx, dy) = match key {
                    'h' => (-1, 0),
                    'l' => (1, 0),
                    'k' => (0, -1),
                    'j' => (0, 1),
                    'y' => (-1, -1),
                    'u' => (1, -1),
                    'b' => (-1, 1),
                    'n' => (1, 1),
                    _ => continue,
                };
                game.player_step(dx, dy);
                state(&game, turn + 1, key);
            }
        }
        "render-game" => {
            // Headless play-frame dump: a real generated level with floor
            // items staged adjacent to the player — the visual check that map
            // objects blit as pic-mask sprites (never as text glyphs).
            let source_dir = args
                .next()
                .unwrap_or_else(|| "original/game/qmajik".to_owned());
            let out = args
                .next()
                .unwrap_or_else(|| "analysis/images/game-frame.png".to_owned());
            let mut session = qmajik::game::session::Session::load(&source_dir)?;
            session.stage = qmajik::game::session::Stage::Play;
            let (px, py) = (
                session.game.player().x as i32,
                session.game.player().y as i32,
            );
            let deltas = [(1i32, 0i32), (-1, 0), (0, 1), (0, -1), (1, 1), (-1, -1)];
            for (slot, (dx, dy)) in deltas.iter().enumerate() {
                if let Some(entry) = session.game.floor_items.get_mut(slot) {
                    entry.0 = (px + dx) as u8;
                    entry.1 = (py + dy) as u8;
                }
            }
            for tile_seen in session.game.seen_tiles.iter_mut() {
                *tile_seen = true;
            }
            let (w, h) = (
                qmajik::game::session::SCREEN_W,
                qmajik::game::session::SCREEN_H,
            );
            let mut fb = Framebuffer::new(w, h);
            fb.clear(EGA_PALETTE[0]);
            session.render(&mut fb);
            write_rgba_png_file(&out, fb.width, fb.height, &fb.pixels)?;
            println!(
                "{out}  {}x{}  items={}",
                w,
                h,
                session.game.floor_items.len()
            );
        }
        "export-audio" => {
            let output_dir = args.next().unwrap_or_else(|| "analysis/audio".to_owned());
            fs::create_dir_all(&output_dir)?;
            for selector in 0..=64u16 {
                let Some(effect) = OriginalSoundEffect::from_selector(selector) else {
                    continue;
                };
                let pcm = synthesize_events(&effect.events(), 0x51ee_d);
                let wav = to_wav(&pcm, SAMPLE_RATE);
                let name = format!("{output_dir}/sfx-{selector:02}-{effect:?}.wav");
                fs::write(&name, &wav)?;
                let seconds = pcm.len() as f32 / SAMPLE_RATE as f32;
                println!("{name}  {:.2}s  {} samples", seconds, pcm.len());
            }
        }
        _ => {
            print_usage();
        }
    }

    Ok(())
}

fn print_usage() {
    println!("usage:");
    println!(
        "  qmajik play [path/to/original-dir]   (the game; needs the default graphics+sound build)"
    );
    println!("  qmajik decode-rumors [path/to/RUMORS.H]");
    println!("  qmajik mz-info [path/to/MAJIK.EXE]");
    println!("  qmajik export-sheets [path/to/original-dir] [path/to/output-dir]");
    println!("  qmajik export-audio [path/to/output-dir]");
}
