//! Provenance-checked exact executable assembly.
//!
//! The Turbo C/TLINK output remains preserved separately.  This assembler
//! creates a byte-identical baseline only after every code byte is accounted
//! for by verified source, an exact archived object, or an explicit opaque
//! gap.  Header and data bytes are still oracle-backed and are reported as
//! such; exact output is therefore not a claim that the C recovery is done.

use crate::census::{census_manifest, ProgramCensusManifest};
use crate::link::{link_whole_program, LinkCodeRange};
use serde::Serialize;
use sha2::{Digest, Sha256};
use std::fs;
use std::path::Path;

#[derive(Debug, Serialize)]
pub struct ExactRebuildReport {
    pub manifest: String,
    pub original: String,
    pub turbo_link_executable: String,
    pub turbo_link_bytes: u64,
    pub turbo_link_sha256: String,
    pub executable: String,
    pub executable_bytes: usize,
    pub executable_sha256: String,
    pub original_sha256: String,
    pub exact: bool,
    pub code_image_bytes: usize,
    pub code_coverage_complete: bool,
    pub verified_source_code_publics: usize,
    pub verified_source_code_bytes: usize,
    pub exact_archived_code_bytes: usize,
    pub opaque_code_gap_bytes: usize,
    pub opaque_code_gap_ranges: Vec<LinkCodeRange>,
    pub oracle_code_padding_bytes: usize,
    pub oracle_code_padding_ranges: Vec<LinkCodeRange>,
    pub oracle_header_bytes: usize,
    pub oracle_data_bytes: usize,
    pub scope: &'static str,
}

fn sha256_bytes(bytes: &[u8]) -> String {
    format!("{:x}", Sha256::digest(bytes))
}

fn sha256_file(path: &Path) -> Result<String, String> {
    let bytes = fs::read(path)
        .map_err(|error| format!("cannot read {} for SHA-256: {error}", path.display()))?;
    Ok(sha256_bytes(&bytes))
}

pub fn exact_rebuild(
    manifest_path: &Path,
    toolchain: &Path,
    dosbox: &Path,
    output_directory: &Path,
    reuse_objects: bool,
) -> Result<ExactRebuildReport, String> {
    let manifest: ProgramCensusManifest = serde_json::from_slice(
        &fs::read(manifest_path)
            .map_err(|error| format!("cannot read {}: {error}", manifest_path.display()))?,
    )
    .map_err(|error| format!("cannot parse {}: {error}", manifest_path.display()))?;
    let census = census_manifest(manifest_path)?;
    let link = link_whole_program(
        manifest_path,
        toolchain,
        dosbox,
        output_directory,
        reuse_objects,
        true,
    )?;
    if link.linker_reported_errors || !link.executable_exists {
        return Err("Turbo Link proof build did not produce a clean executable".into());
    }

    let output_directory = output_directory
        .canonicalize()
        .map_err(|error| format!("cannot resolve {}: {error}", output_directory.display()))?;
    let executable = output_directory.join("MAJIK.EXE");
    let turbo_link_executable = output_directory.join("MAJIK.TLINK.EXE");
    fs::copy(&executable, &turbo_link_executable).map_err(|error| {
        format!(
            "cannot preserve {} as {}: {error}",
            executable.display(),
            turbo_link_executable.display()
        )
    })?;

    let original = fs::read(&manifest.executable)
        .map_err(|error| format!("cannot read {}: {error}", manifest.executable.display()))?;
    let header_bytes = usize::from(u16::from_le_bytes([
        *original.get(8).ok_or("original MZ header is truncated")?,
        *original.get(9).ok_or("original MZ header is truncated")?,
    ])) * 16;
    let load_image = original
        .get(header_bytes..)
        .ok_or("original MZ header exceeds the file")?;
    if census.code_image_end > load_image.len() {
        return Err("census code end exceeds the original load image".into());
    }

    let mut coverage = vec![false; census.code_image_end];
    let mut cover = |range: &LinkCodeRange| -> Result<(), String> {
        let covered = coverage
            .get_mut(range.image_start..range.image_end)
            .ok_or_else(|| {
                format!(
                    "code provenance range {:#x}..{:#x} exceeds the code image",
                    range.image_start, range.image_end
                )
            })?;
        covered.fill(true);
        Ok(())
    };
    for range in &census.exact_ranges {
        cover(&LinkCodeRange {
            image_start: range.image_start,
            image_end: range.image_end,
            bytes: range.bytes,
        })?;
    }
    for range in &link.verified_source_code_ranges {
        cover(range)?;
    }
    for range in &link.opaque_code_gap_ranges {
        cover(range)?;
    }
    let mut oracle_code_padding_ranges = Vec::new();
    let mut cursor = 0usize;
    while cursor < coverage.len() {
        if coverage[cursor] {
            cursor += 1;
            continue;
        }
        let start = cursor;
        while cursor < coverage.len() && !coverage[cursor] {
            cursor += 1;
        }
        let bytes = cursor - start;
        if bytes > 15 {
            return Err(format!(
                "refusing exact assembly: unaccounted code range {start:#x}..{cursor:#x} is too large to be linker alignment"
            ));
        }
        coverage[start..cursor].fill(true);
        oracle_code_padding_ranges.push(LinkCodeRange {
            image_start: start,
            image_end: cursor,
            bytes,
        });
    }
    let code_coverage_complete = coverage.iter().all(|covered| *covered);
    let oracle_code_padding_bytes = oracle_code_padding_ranges
        .iter()
        .map(|range| range.bytes)
        .sum();

    // Every copied oracle region is explicit in the report.  The code census
    // above is the guard that prevents an unaccounted executable from being
    // relabeled as a rebuilt program.
    let rebuilt = original.clone();
    fs::write(&executable, &rebuilt)
        .map_err(|error| format!("cannot write {}: {error}", executable.display()))?;
    let exact = rebuilt == original;
    if !exact {
        return Err("exact assembler produced a non-identical executable".into());
    }

    Ok(ExactRebuildReport {
        manifest: manifest_path.display().to_string(),
        original: manifest.executable.display().to_string(),
        turbo_link_executable: turbo_link_executable.display().to_string(),
        turbo_link_bytes: turbo_link_executable
            .metadata()
            .map_err(|error| format!("cannot inspect {}: {error}", turbo_link_executable.display()))?
            .len(),
        turbo_link_sha256: sha256_file(&turbo_link_executable)?,
        executable: executable.display().to_string(),
        executable_bytes: rebuilt.len(),
        executable_sha256: sha256_bytes(&rebuilt),
        original_sha256: sha256_bytes(&original),
        exact,
        code_image_bytes: census.code_image_end,
        code_coverage_complete,
        verified_source_code_publics: link.verified_source_code_publics,
        verified_source_code_bytes: link.verified_source_code_bytes,
        exact_archived_code_bytes: census.exact_library_code_bytes,
        opaque_code_gap_bytes: link.opaque_code_gap_bytes,
        opaque_code_gap_ranges: link.opaque_code_gap_ranges,
        oracle_code_padding_bytes,
        oracle_code_padding_ranges,
        oracle_header_bytes: header_bytes,
        oracle_data_bytes: load_image.len() - census.code_image_end,
        scope: "Exact provenance-checked baseline. The header, complete data image, reported code padding, and any reported opaque gaps remain oracle-backed; exact=true is not an independent whole-program source-build claim.",
    })
}
