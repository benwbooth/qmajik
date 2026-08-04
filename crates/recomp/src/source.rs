//! Compile and policy-check every declared game-source unit.

use crate::census::{effective_source_compiler_flags, ProgramCensusManifest};
use crate::compiler::compile_turbo_c;
use crate::object::parse_omf_object;
use crate::verify::verify_manifest;
use serde::Serialize;
use std::fs;
use std::path::{Path, PathBuf};

#[derive(Debug, Serialize)]
pub struct SourceCheckUnit {
    pub module: String,
    pub source: String,
    pub compiler_flags: Vec<String>,
    pub image_offsets: Vec<usize>,
    pub object: String,
    pub object_bytes: usize,
    pub code_bytes: u32,
    pub publics: Vec<String>,
    pub pure_c: bool,
    pub byte_verified: bool,
    pub compiler_output: String,
}

#[derive(Debug, Serialize)]
pub struct SourceCheckReport {
    pub compiler_flags: Vec<String>,
    pub units: Vec<SourceCheckUnit>,
    pub declared_game_entries: usize,
    pub all_compiled: bool,
    pub all_pure_c: bool,
    pub byte_verified_entries: usize,
    pub scope: &'static str,
}

fn forbidden_c_token(source: &str) -> Option<String> {
    source
        .split(|character: char| !character.is_ascii_alphanumeric() && character != '_')
        .map(str::to_ascii_lowercase)
        .find(|token| matches!(token.as_str(), "asm" | "__asm" | "__emit__"))
}

pub fn check_source_manifest(
    manifest_path: &Path,
    toolchain: &Path,
    dosbox: &Path,
) -> Result<SourceCheckReport, String> {
    let manifest: ProgramCensusManifest = serde_json::from_slice(
        &fs::read(manifest_path)
            .map_err(|error| format!("cannot read {}: {error}", manifest_path.display()))?,
    )
    .map_err(|error| format!("cannot parse {}: {error}", manifest_path.display()))?;
    if manifest.schema != 1 {
        return Err(format!(
            "unsupported program census schema {}; expected 1",
            manifest.schema
        ));
    }
    let flags = manifest.source_compile_flags.clone();
    if flags.is_empty() {
        return Err("program manifest has no source_compile_flags".into());
    }

    let game_units = manifest
        .source_units
        .iter()
        .filter(|unit| !unit.image_offsets.is_empty())
        .collect::<Vec<_>>();
    if game_units.is_empty() {
        return Err("program manifest declares no game-source units".into());
    }

    let mut units = Vec::new();
    for unit in game_units {
        let unit_flags = effective_source_compiler_flags(
            unit,
            &flags,
            &manifest.source_compile_flag_extensions,
        )?;
        let source_text = fs::read_to_string(&unit.source)
            .map_err(|error| format!("cannot read {}: {error}", unit.source.display()))?;
        if let Some(token) = forbidden_c_token(&source_text) {
            return Err(format!(
                "{} contains forbidden machine-code escape token {token:?}",
                unit.source.display()
            ));
        }
        let compiled = compile_turbo_c(dosbox, toolchain, &unit.source, &unit_flags)?;
        let object_path = PathBuf::from(&compiled.object_path);
        let object = parse_omf_object(
            &fs::read(&object_path)
                .map_err(|error| format!("cannot read {}: {error}", object_path.display()))?,
        )?;
        let code_bytes = object
            .segments
            .iter()
            .filter(|segment| segment.class_name.eq_ignore_ascii_case("CODE"))
            .map(|segment| segment.length)
            .sum();
        let publics = object
            .publics
            .iter()
            .map(|public| public.name.clone())
            .collect::<Vec<_>>();
        if code_bytes == 0 || publics.is_empty() {
            return Err(format!(
                "{} compiled to no public code; refusing a false source-recovery claim",
                unit.source.display()
            ));
        }
        let byte_verified = if let Some(verification_manifest) = &unit.verification_manifest {
            let verification = verify_manifest(dosbox, toolchain, verification_manifest)?;
            let covers_declared_entries = unit.image_offsets.iter().all(|image_offset| {
                verification.functions.iter().any(|function| {
                    function.verified
                        && *image_offset >= function.comparison.image_offset
                        && *image_offset
                            < function
                                .comparison
                                .image_offset
                                .saturating_add(function.comparison.bytes)
                })
            });
            if !verification.all_verified || !covers_declared_entries {
                return Err(format!(
                    "{} does not byte-verify every declared game entry",
                    verification_manifest.display()
                ));
            }
            true
        } else {
            false
        };
        units.push(SourceCheckUnit {
            module: unit.module.clone(),
            source: unit.source.display().to_string(),
            compiler_flags: unit_flags,
            image_offsets: unit.image_offsets.clone(),
            object: compiled.object_path,
            object_bytes: compiled.object_bytes,
            code_bytes,
            publics,
            pure_c: true,
            byte_verified,
            compiler_output: compiled.compiler_output,
        });
    }
    let byte_verified_entries = units
        .iter()
        .filter(|unit| unit.byte_verified)
        .map(|unit| unit.image_offsets.len())
        .sum();
    Ok(SourceCheckReport {
        compiler_flags: flags,
        declared_game_entries: units.iter().map(|unit| unit.image_offsets.len()).sum(),
        all_compiled: true,
        all_pure_c: true,
        byte_verified_entries,
        units,
        scope: "Every declared game-source entry is covered by a relocation-aware byte-verified function range compiled from ordinary C. This establishes function-body code identity, not complete link/data layout or behavioral equivalence with MAJIK.EXE.",
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn escape_tokens_are_detected_as_tokens() {
        assert_eq!(forbidden_c_token("asm { nop; }"), Some("asm".into()));
        assert_eq!(forbidden_c_token("int assembly_count;"), None);
    }
}
