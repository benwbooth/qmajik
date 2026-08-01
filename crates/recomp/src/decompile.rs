//! Reproducible headless export of mechanical C drafts from the executable.
//!
//! Ghidra output is not accepted as recovered source.  This module merely
//! turns the census into a complete, indexed draft corpus without requiring a
//! GUI or manually selected functions.

use crate::census::census_manifest;
use serde::Serialize;
use serde_json::Value;
use std::env;
use std::fs;
use std::path::{Path, PathBuf};
use std::process::{Command, Output};
use std::time::{SystemTime, UNIX_EPOCH};

#[derive(Debug, Serialize)]
pub struct DecompileDraftReport {
    pub output_directory: String,
    pub census_entries: u64,
    pub unique_functions: u64,
    pub draft_files: u64,
    pub statuses: Value,
    pub scope: &'static str,
}

struct TemporaryDirectory {
    path: PathBuf,
}

impl TemporaryDirectory {
    fn create() -> Result<Self, String> {
        let nonce = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .map_err(|error| format!("system clock is before Unix epoch: {error}"))?
            .as_nanos();
        let path = env::temp_dir().join(format!("qmajik-ghidra-{}-{nonce}", std::process::id()));
        fs::create_dir(&path)
            .map_err(|error| format!("cannot create {}: {error}", path.display()))?;
        Ok(Self { path })
    }
}

impl Drop for TemporaryDirectory {
    fn drop(&mut self) {
        let safe_name = self
            .path
            .file_name()
            .and_then(|name| name.to_str())
            .is_some_and(|name| name.starts_with("qmajik-ghidra-"));
        if safe_name && self.path.parent() == Some(env::temp_dir().as_path()) {
            let _ = fs::remove_dir_all(&self.path);
        }
    }
}

fn absolute(path: &Path) -> Result<PathBuf, String> {
    if path.is_absolute() {
        Ok(path.to_path_buf())
    } else {
        env::current_dir()
            .map(|directory| directory.join(path))
            .map_err(|error| format!("cannot determine current directory: {error}"))
    }
}

fn output_tail(output: &[u8]) -> String {
    const LIMIT: usize = 16 * 1024;
    let start = output.len().saturating_sub(LIMIT);
    String::from_utf8_lossy(&output[start..]).into_owned()
}

fn require_success(program: &Path, phase: &str, output: Output) -> Result<(), String> {
    if output.status.success() {
        Ok(())
    } else {
        Err(format!(
            "{} failed during {phase} with {}\nstdout tail:\n{}\nstderr tail:\n{}",
            program.display(),
            output.status,
            output_tail(&output.stdout),
            output_tail(&output.stderr)
        ))
    }
}

fn run(program: &Path, phase: &str, arguments: &[&std::ffi::OsStr]) -> Result<(), String> {
    let output = Command::new(program)
        .args(arguments)
        .output()
        .map_err(|error| format!("cannot run {}: {error}", program.display()))?;
    require_success(program, phase, output)
}

fn empty_output_directory(path: &Path) -> Result<(), String> {
    if path.exists() {
        if !path.is_dir() {
            return Err(format!(
                "draft output is not a directory: {}",
                path.display()
            ));
        }
        let mut entries = fs::read_dir(path)
            .map_err(|error| format!("cannot list {}: {error}", path.display()))?;
        if entries.next().is_some() {
            return Err(format!(
                "draft output must be absent or empty to prevent stale/generated files: {}",
                path.display()
            ));
        }
    } else {
        fs::create_dir_all(path)
            .map_err(|error| format!("cannot create {}: {error}", path.display()))?;
    }
    Ok(())
}

pub fn decompile_drafts(
    manifest: &Path,
    ghidra_headless: &Path,
    exporter_script: &Path,
    output_directory: &Path,
) -> Result<DecompileDraftReport, String> {
    let census = census_manifest(manifest)?;
    let executable = absolute(Path::new(&census.executable))?;
    let exporter_script = absolute(exporter_script)?;
    if !exporter_script.is_file() {
        return Err(format!(
            "Ghidra exporter script is missing: {}",
            exporter_script.display()
        ));
    }
    let script_directory = exporter_script
        .parent()
        .ok_or("Ghidra exporter has no parent directory")?;
    let script_name = exporter_script
        .file_name()
        .ok_or("Ghidra exporter has no file name")?;
    let program_name = executable
        .file_name()
        .ok_or("executable has no file name")?;
    let output_directory = absolute(output_directory)?;
    empty_output_directory(&output_directory)?;

    let temporary = TemporaryDirectory::create()?;
    let census_path = temporary.path.join("census.json");
    fs::write(
        &census_path,
        serde_json::to_vec_pretty(&census)
            .map_err(|error| format!("cannot encode census: {error}"))?,
    )
    .map_err(|error| format!("cannot write {}: {error}", census_path.display()))?;

    let project_name = format!("qmajik_recomp_{}", std::process::id());
    run(
        ghidra_headless,
        "MZ import and analysis",
        &[
            temporary.path.as_os_str(),
            project_name.as_ref(),
            "-import".as_ref(),
            executable.as_os_str(),
            "-overwrite".as_ref(),
            "-noanalysis".as_ref(),
        ],
    )?;
    run(
        ghidra_headless,
        "C draft export",
        &[
            temporary.path.as_os_str(),
            project_name.as_ref(),
            "-process".as_ref(),
            program_name,
            "-scriptPath".as_ref(),
            script_directory.as_os_str(),
            "-postScript".as_ref(),
            script_name,
            census_path.as_os_str(),
            output_directory.as_os_str(),
            "-noanalysis".as_ref(),
        ],
    )?;

    let summary_path = output_directory.join("summary.json");
    let summary: Value = serde_json::from_slice(
        &fs::read(&summary_path)
            .map_err(|error| format!("cannot read {}: {error}", summary_path.display()))?,
    )
    .map_err(|error| format!("cannot parse {}: {error}", summary_path.display()))?;
    let number = |field: &str| {
        summary
            .get(field)
            .and_then(Value::as_u64)
            .ok_or_else(|| format!("Ghidra summary has no integer {field}"))
    };
    let statuses = summary
        .get("statuses")
        .cloned()
        .ok_or("Ghidra summary has no statuses")?;
    Ok(DecompileDraftReport {
        output_directory: output_directory.display().to_string(),
        census_entries: number("census_entries")?,
        unique_functions: number("unique_functions")?,
        draft_files: number("draft_files")?,
        statuses,
        scope: "Mechanical Ghidra C drafts only; no draft is compiling or verified Turbo C until separately recovered and recorded in the program manifest.",
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn output_tail_is_bounded() {
        let input = vec![b'x'; 20 * 1024];
        assert_eq!(output_tail(&input).len(), 16 * 1024);
    }
}
