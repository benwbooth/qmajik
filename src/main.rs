use std::{env, error::Error, fs, process};

use qmajik::original::{mz::MzInfo, rumors::RumorTable};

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
}
