use std::{env, error::Error, fs, process};

use qmajik::game::audio::{synthesize_events, to_wav, SAMPLE_RATE};
use qmajik::game::sound::OriginalSoundEffect;
use qmajik::original::{mz::MzInfo, rumors::RumorTable, sheets::export_original_sheets};

fn main() {
    if let Err(err) = run() {
        eprintln!("{err}");
        process::exit(1);
    }
}

fn run() -> Result<(), Box<dyn Error>> {
    let mut args = env::args().skip(1);
    let Some(command) = args.next() else {
        print_usage();
        return Ok(());
    };

    match command.as_str() {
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
    println!("  qmajik decode-rumors [path/to/RUMORS.H]");
    println!("  qmajik mz-info [path/to/MAJIK.EXE]");
    println!("  qmajik export-sheets [path/to/original-dir] [path/to/output-dir]");
    println!("  qmajik export-audio [path/to/output-dir]");
}
