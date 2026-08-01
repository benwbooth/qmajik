//! Verification of archived OMF library modules against the linked executable.

use crate::extract_omf_library_module;
use crate::mz_load_image;
use crate::mz_relocation_offsets;
use crate::object::{compare_public, parse_omf_object, ByteMismatch};
use serde::Serialize;
use std::collections::HashSet;
use std::fs;
use std::path::Path;

#[derive(Debug, Serialize)]
pub struct LibraryPublicVerification {
    pub public: String,
    pub object_offset: u32,
    pub image_offset: usize,
    pub bytes: usize,
    pub compiler_bytes_compared: usize,
    pub linker_selected_bytes: usize,
    pub fixups: usize,
    pub mismatches: Vec<ByteMismatch>,
    pub verified: bool,
}

#[derive(Debug, Serialize)]
pub struct LibraryVerificationReport {
    pub library: String,
    pub module: String,
    pub executable: String,
    pub code_segment: String,
    pub code_segment_bytes: u32,
    pub segment_image_base: usize,
    pub public_bytes: usize,
    pub compiler_bytes_compared: usize,
    pub linker_selected_bytes: usize,
    pub uncovered_code_prefix_bytes: u32,
    pub verified_publics: usize,
    pub total_publics: usize,
    pub all_verified: bool,
    pub publics: Vec<LibraryPublicVerification>,
    pub scope: &'static str,
}

pub fn verify_library_module(
    library_path: &Path,
    module_name: &str,
    executable_path: &Path,
    segment_image_base: usize,
) -> Result<LibraryVerificationReport, String> {
    let library_bytes = fs::read(library_path)
        .map_err(|error| format!("cannot read {}: {error}", library_path.display()))?;
    let module_bytes = extract_omf_library_module(&library_bytes, module_name)?;
    let object = parse_omf_object(&module_bytes)?;
    let executable = fs::read(executable_path)
        .map_err(|error| format!("cannot read {}: {error}", executable_path.display()))?;
    let image = mz_load_image(&executable)?;
    let relocations = mz_relocation_offsets(&executable)?;

    let code_segments = object
        .segments
        .iter()
        .filter(|segment| segment.class_name.eq_ignore_ascii_case("CODE") && segment.length != 0)
        .collect::<Vec<_>>();
    if code_segments.len() != 1 {
        return Err(format!(
            "module {} has {} non-empty CODE segments; one segment base is insufficient",
            object.module_name,
            code_segments.len()
        ));
    }
    let code = code_segments[0];
    let code_segment_indices = HashSet::from([code.index]);
    let code_publics = object
        .publics
        .iter()
        .filter(|public| {
            code_segment_indices.contains(&public.segment_index) && public.bytes_hex.is_some()
        })
        .collect::<Vec<_>>();
    if code_publics.is_empty() {
        return Err(format!(
            "module {} has no initialized CODE publics",
            object.module_name
        ));
    }

    let publics = code_publics
        .iter()
        .map(|public| {
            let image_offset = segment_image_base
                .checked_add(
                    usize::try_from(public.offset)
                        .map_err(|_| "public offset does not fit in memory")?,
                )
                .ok_or("public image offset overflow")?;
            let comparison =
                compare_public(&object, &public.name, image, image_offset, &relocations)?;
            Ok(LibraryPublicVerification {
                public: public.name.clone(),
                object_offset: public.offset,
                image_offset,
                bytes: comparison.bytes,
                compiler_bytes_compared: comparison.compared_bytes,
                linker_selected_bytes: comparison.linker_selected_bytes,
                fixups: comparison.fixups.len(),
                mismatches: comparison.mismatches,
                verified: comparison.relocation_aware_match,
            })
        })
        .collect::<Result<Vec<_>, String>>()?;
    let verified_publics = publics.iter().filter(|public| public.verified).count();
    let total_publics = publics.len();
    let public_bytes = publics.iter().map(|public| public.bytes).sum();
    let compiler_bytes_compared = publics
        .iter()
        .map(|public| public.compiler_bytes_compared)
        .sum();
    let linker_selected_bytes = publics
        .iter()
        .map(|public| public.linker_selected_bytes)
        .sum();
    let uncovered_code_prefix_bytes = code_publics
        .iter()
        .map(|public| public.offset)
        .min()
        .unwrap();

    Ok(LibraryVerificationReport {
        library: library_path.display().to_string(),
        module: object.module_name,
        executable: executable_path.display().to_string(),
        code_segment: code.name.clone(),
        code_segment_bytes: code.length,
        segment_image_base,
        public_bytes,
        compiler_bytes_compared,
        linker_selected_bytes,
        uncovered_code_prefix_bytes,
        verified_publics,
        total_publics,
        all_verified: verified_publics == total_publics,
        publics,
        scope: "Exact compiler-selected bytes for every initialized CODE public in the archived library module; OMF linker-selected fields are masked but reported.",
    })
}
