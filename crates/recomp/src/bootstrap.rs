//! Fetch and install the archived Turbo C candidates recorded by the project.

use serde::{Deserialize, Serialize};
use sha2::{Digest, Sha256};
use std::ffi::{OsStr, OsString};
use std::fs;
use std::io::Read;
use std::path::{Path, PathBuf};
use std::process::Command;

#[derive(Debug, Deserialize)]
struct Sources {
    assemblers: Vec<AssemblerSource>,
    candidates: Vec<Source>,
}

#[derive(Debug, Deserialize)]
struct AssemblerSource {
    label: String,
    archive_page: String,
    download_url: String,
    archive_filename: String,
    archive_bytes: u64,
    archive_sha256: String,
    disk_image_filename: String,
    executable_filename: String,
    executable_sha256: String,
}

#[derive(Debug, Deserialize)]
struct Source {
    label: String,
    archive_page: String,
    download_url: String,
    archive_filename: String,
    archive_bytes: u64,
    archive_sha256: String,
    tcc_sha256: String,
}

#[derive(Debug, Serialize)]
pub struct BootstrapReport {
    pub candidate: String,
    pub archive_page: String,
    pub archive_path: String,
    pub archive_bytes: u64,
    pub archive_sha256: String,
    pub toolchain_path: String,
    pub tcc_path: String,
    pub tcc_sha256: String,
    pub assembler: String,
    pub assembler_archive_page: String,
    pub assembler_archive_path: String,
    pub assembler_archive_bytes: u64,
    pub assembler_archive_sha256: String,
    pub assembler_path: String,
    pub assembler_sha256: String,
    pub downloaded: bool,
    pub assembler_downloaded: bool,
    pub installed: bool,
    pub assembler_installed: bool,
}

fn sha256(path: &Path) -> Result<String, String> {
    let mut file =
        fs::File::open(path).map_err(|error| format!("cannot read {}: {error}", path.display()))?;
    let mut digest = Sha256::new();
    let mut buffer = [0u8; 64 * 1024];
    loop {
        let count = file
            .read(&mut buffer)
            .map_err(|error| format!("cannot hash {}: {error}", path.display()))?;
        if count == 0 {
            break;
        }
        digest.update(&buffer[..count]);
    }
    Ok(format!("{:x}", digest.finalize()))
}

fn run(program: &str, args: &[&OsStr]) -> Result<(), String> {
    let output = Command::new(program)
        .args(args)
        .output()
        .map_err(|error| format!("cannot run {program}: {error}"))?;
    if output.status.success() {
        Ok(())
    } else {
        Err(format!(
            "{program} failed with {}\n{}{}",
            output.status,
            String::from_utf8_lossy(&output.stdout),
            String::from_utf8_lossy(&output.stderr)
        ))
    }
}

fn copy_matching(source: &Path, destination: &Path, extensions: &[&str]) -> Result<(), String> {
    for entry in fs::read_dir(source)
        .map_err(|error| format!("cannot list {}: {error}", source.display()))?
    {
        let entry =
            entry.map_err(|error| format!("cannot list entry in {}: {error}", source.display()))?;
        let path = entry.path();
        let target = destination.join(entry.file_name());
        if path.is_dir() {
            copy_matching(&path, &target, extensions)?;
            continue;
        }
        let matches = path
            .extension()
            .and_then(OsStr::to_str)
            .is_some_and(|extension| {
                extensions
                    .iter()
                    .any(|expected| extension.eq_ignore_ascii_case(expected))
            });
        if matches {
            fs::create_dir_all(destination)
                .map_err(|error| format!("cannot create {}: {error}", destination.display()))?;
            fs::copy(&path, &target).map_err(|error| {
                format!(
                    "cannot copy {} to {}: {error}",
                    path.display(),
                    target.display()
                )
            })?;
        }
    }
    Ok(())
}

fn valid_tcc(toolchain: &Path, expected_hash: &str) -> Result<bool, String> {
    let tcc = toolchain.join("TC/TCC.EXE");
    Ok(tcc.is_file() && sha256(&tcc)? == expected_hash)
}

fn find_named(root: &Path, name: &str) -> Result<Option<PathBuf>, String> {
    for entry in
        fs::read_dir(root).map_err(|error| format!("cannot list {}: {error}", root.display()))?
    {
        let entry =
            entry.map_err(|error| format!("cannot list entry in {}: {error}", root.display()))?;
        let path = entry.path();
        if path.is_dir() {
            if let Some(found) = find_named(&path, name)? {
                return Ok(Some(found));
            }
        } else if path
            .file_name()
            .and_then(OsStr::to_str)
            .is_some_and(|candidate| candidate.eq_ignore_ascii_case(name))
        {
            return Ok(Some(path));
        }
    }
    Ok(None)
}

fn valid_assembler(path: &Path, expected_hash: &str) -> Result<bool, String> {
    Ok(path.is_file() && sha256(path)? == expected_hash)
}

fn install_assembler(
    archive: &Path,
    root: &Path,
    toolchain: &Path,
    source: &AssemblerSource,
) -> Result<(PathBuf, bool), String> {
    let target = toolchain.join("TC").join(&source.executable_filename);
    if valid_assembler(&target, &source.executable_sha256)? {
        return Ok((target, false));
    }

    let media = root.join("media/tasm10");
    fs::create_dir_all(&media)
        .map_err(|error| format!("cannot create {}: {error}", media.display()))?;
    let mut output_option = OsString::from("-o");
    output_option.push(&media);
    run(
        "7z",
        &[
            OsStr::new("x"),
            OsStr::new("-y"),
            output_option.as_os_str(),
            archive.as_os_str(),
        ],
    )?;
    let image = find_named(&media, &source.disk_image_filename)?.ok_or_else(|| {
        format!(
            "{} did not contain {}",
            archive.display(),
            source.disk_image_filename
        )
    })?;
    run(
        "mcopy",
        &[
            OsStr::new("-o"),
            OsStr::new("-i"),
            image.as_os_str(),
            OsStr::new("::TASM.EXE"),
            target.as_os_str(),
        ],
    )?;
    if !valid_assembler(&target, &source.executable_sha256)? {
        return Err(format!(
            "assembler extraction did not produce the recorded {}",
            target.display()
        ));
    }
    Ok((target, true))
}

fn install_201(archive: &Path, root: &Path, source: &Source) -> Result<(PathBuf, bool), String> {
    let toolchain = root.join("tc201");
    if valid_tcc(&toolchain, &source.tcc_sha256)? {
        return Ok((toolchain, false));
    }
    fs::create_dir_all(&toolchain)
        .map_err(|error| format!("cannot create {}: {error}", toolchain.display()))?;
    run(
        "unzip",
        &[
            OsStr::new("-q"),
            OsStr::new("-o"),
            archive.as_os_str(),
            OsStr::new("-d"),
            toolchain.as_os_str(),
        ],
    )?;
    if !valid_tcc(&toolchain, &source.tcc_sha256)? {
        return Err("Turbo C 2.01 extraction did not produce the recorded TCC.EXE".into());
    }
    Ok((toolchain, true))
}

fn install_200(archive: &Path, root: &Path, source: &Source) -> Result<(PathBuf, bool), String> {
    let toolchain = root.join("tc20-installed");
    if valid_tcc(&toolchain, &source.tcc_sha256)? {
        return Ok((toolchain, false));
    }
    let media = root.join("media/tc20");
    fs::create_dir_all(&media)
        .map_err(|error| format!("cannot create {}: {error}", media.display()))?;
    run(
        "unzip",
        &[
            OsStr::new("-q"),
            OsStr::new("-o"),
            archive.as_os_str(),
            OsStr::new("-d"),
            media.as_os_str(),
        ],
    )?;
    let mut images = fs::read_dir(&media)
        .map_err(|error| format!("cannot list {}: {error}", media.display()))?
        .filter_map(Result::ok)
        .map(|entry| entry.path())
        .filter(|path| {
            path.extension()
                .and_then(OsStr::to_str)
                .is_some_and(|extension| extension.eq_ignore_ascii_case("img"))
        })
        .collect::<Vec<_>>();
    images.sort();
    if images.len() != 6 {
        return Err(format!(
            "expected six Turbo C 2.00 disk images, found {}",
            images.len()
        ));
    }

    let extracted = root.join("tc20");
    for (index, image) in images.iter().enumerate() {
        let disk = extracted.join(format!("disk{}", index + 1));
        fs::create_dir_all(&disk)
            .map_err(|error| format!("cannot create {}: {error}", disk.display()))?;
        run(
            "mcopy",
            &[
                OsStr::new("-s"),
                OsStr::new("-o"),
                OsStr::new("-i"),
                image.as_os_str(),
                OsStr::new("::*"),
                disk.as_os_str(),
            ],
        )?;
    }

    let tc = toolchain.join("TC");
    let include = tc.join("INCLUDE");
    let library = tc.join("LIB");
    fs::create_dir_all(&include)
        .and_then(|_| fs::create_dir_all(&library))
        .map_err(|error| format!("cannot create {}: {error}", tc.display()))?;
    for name in ["TCC.EXE", "CPP.EXE", "TLINK.EXE"] {
        let from = extracted.join("disk3").join(name);
        let to = tc.join(name);
        fs::copy(&from, &to).map_err(|error| {
            format!(
                "cannot copy {} to {}: {error}",
                from.display(),
                to.display()
            )
        })?;
    }
    copy_matching(&extracted.join("disk4"), &include, &["H"])?;
    for disk in ["disk4", "disk5", "disk6"] {
        copy_matching(&extracted.join(disk), &library, &["OBJ", "LIB"])?;
    }
    if !valid_tcc(&toolchain, &source.tcc_sha256)? {
        return Err("Turbo C 2.00 installation did not produce the recorded TCC.EXE".into());
    }
    Ok((toolchain, true))
}

pub fn bootstrap(manifest: &Path, root: &Path, version: &str) -> Result<BootstrapReport, String> {
    let manifest_bytes = fs::read(manifest)
        .map_err(|error| format!("cannot read {}: {error}", manifest.display()))?;
    let sources: Sources = serde_json::from_slice(&manifest_bytes)
        .map_err(|error| format!("cannot parse {}: {error}", manifest.display()))?;
    let source = sources
        .candidates
        .into_iter()
        .find(|candidate| {
            candidate.label == format!("Turbo C {version}")
                || (version == "2.0" && candidate.label == "Turbo C 2.00")
        })
        .ok_or_else(|| format!("manifest has no Turbo C {version} candidate"))?;
    let assembler = sources
        .assemblers
        .into_iter()
        .find(|candidate| candidate.label == "Turbo Assembler 1.0")
        .ok_or("manifest has no Turbo Assembler 1.0 source")?;
    fs::create_dir_all(root)
        .map_err(|error| format!("cannot create {}: {error}", root.display()))?;
    let downloads = root.join("downloads");
    fs::create_dir_all(&downloads)
        .map_err(|error| format!("cannot create {}: {error}", downloads.display()))?;
    let archive = downloads.join(&source.archive_filename);
    let downloaded = if archive.is_file() {
        false
    } else {
        run(
            "curl",
            &[
                OsStr::new("-L"),
                OsStr::new("--fail"),
                OsStr::new("--show-error"),
                OsStr::new("--output"),
                archive.as_os_str(),
                OsStr::new(&source.download_url),
            ],
        )?;
        true
    };
    let metadata = archive
        .metadata()
        .map_err(|error| format!("cannot inspect {}: {error}", archive.display()))?;
    let archive_hash = sha256(&archive)?;
    if metadata.len() != source.archive_bytes || archive_hash != source.archive_sha256 {
        return Err(format!(
            "archive verification failed for {}: got {} bytes and SHA-256 {}, expected {} bytes and {}",
            archive.display(),
            metadata.len(),
            archive_hash,
            source.archive_bytes,
            source.archive_sha256
        ));
    }
    let assembler_archive = downloads.join(&assembler.archive_filename);
    let assembler_downloaded = if assembler_archive.is_file() {
        false
    } else {
        run(
            "curl",
            &[
                OsStr::new("-L"),
                OsStr::new("--fail"),
                OsStr::new("--show-error"),
                OsStr::new("--output"),
                assembler_archive.as_os_str(),
                OsStr::new(&assembler.download_url),
            ],
        )?;
        true
    };
    let assembler_metadata = assembler_archive
        .metadata()
        .map_err(|error| format!("cannot inspect {}: {error}", assembler_archive.display()))?;
    let assembler_archive_hash = sha256(&assembler_archive)?;
    if assembler_metadata.len() != assembler.archive_bytes
        || assembler_archive_hash != assembler.archive_sha256
    {
        return Err(format!(
            "archive verification failed for {}: got {} bytes and SHA-256 {}, expected {} bytes and {}",
            assembler_archive.display(),
            assembler_metadata.len(),
            assembler_archive_hash,
            assembler.archive_bytes,
            assembler.archive_sha256
        ));
    }
    let (toolchain, installed) = match version {
        "2.0" | "2.00" => install_200(&archive, root, &source)?,
        "2.01" => install_201(&archive, root, &source)?,
        _ => return Err("supported versions are 2.00 and 2.01".into()),
    };
    let (assembler_path, assembler_installed) =
        install_assembler(&assembler_archive, root, &toolchain, &assembler)?;
    let tcc = toolchain.join("TC/TCC.EXE");
    Ok(BootstrapReport {
        candidate: source.label,
        archive_page: source.archive_page,
        archive_path: archive.display().to_string(),
        archive_bytes: metadata.len(),
        archive_sha256: archive_hash,
        toolchain_path: toolchain.display().to_string(),
        tcc_path: tcc.display().to_string(),
        tcc_sha256: sha256(&tcc)?,
        assembler: assembler.label,
        assembler_archive_page: assembler.archive_page,
        assembler_archive_path: assembler_archive.display().to_string(),
        assembler_archive_bytes: assembler_metadata.len(),
        assembler_archive_sha256: assembler_archive_hash,
        assembler_path: assembler_path.display().to_string(),
        assembler_sha256: sha256(&assembler_path)?,
        downloaded,
        assembler_downloaded,
        installed,
        assembler_installed,
    })
}
