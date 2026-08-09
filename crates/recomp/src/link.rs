//! Whole-program Turbo Link driver for the recovered game sources.

use crate::census::{
    census_manifest, effective_source_compiler_flags, ProgramCensusManifest, ProgramCensusReport,
};
use crate::compiler::{assemble_turbo_asm, compile_turbo_c, object_path};
use crate::extract_omf_library_module;
use crate::object::{compare_public, parse_omf_object, ComparedFixup, OmfObject};
use crate::omf_link::{
    normalize_link_object, opaque_code_gap, restore_data_declaration_order, slice_code_public,
    CodePublicSliceRequest, FixupAlias,
};
use crate::{mz_load_image, mz_relocation_offsets};
use serde::Serialize;
use sha2::{Digest, Sha256};
use std::collections::{BTreeMap, BTreeSet};
use std::fs;
use std::path::{Component, Path, PathBuf};
use std::process::Command;

#[derive(Debug, Serialize)]
pub struct WholeLinkReport {
    pub manifest: String,
    pub response_file: String,
    pub linker_command: String,
    pub source_objects: usize,
    pub public_symbols: usize,
    pub duplicate_publics: Vec<DuplicatePublic>,
    pub source_externals_not_defined_by_source: Vec<String>,
    pub reused_objects: bool,
    pub normalized_symbols: bool,
    pub archived_public_targets: usize,
    pub inferred_historical_code_segment_bases: Vec<usize>,
    pub inferred_historical_data_segment_bases: Vec<usize>,
    pub data_alias_evidence: DataAliasEvidence,
    pub external_aliases: usize,
    pub external_alias_conflicts: Vec<ExternalAliasConflict>,
    pub stripped_publics: usize,
    pub stripped_public_names: Vec<String>,
    pub verified_source_code_publics: usize,
    pub verified_source_code_bytes: usize,
    pub verified_source_code_ranges: Vec<LinkCodeRange>,
    pub compiler_segmented_code_objects: usize,
    pub compiler_segmented_code_publics: usize,
    pub compiler_segment_objects_blocked_by_external_relaxation: usize,
    pub compiler_segment_objects_blocked_by_external_relaxation_names: Vec<String>,
    pub external_relaxation_edges: Vec<ExternalRelaxationEdge>,
    pub cross_historical_code_segment_objects: Vec<String>,
    pub artificial_code_slice_objects: usize,
    pub opaque_code_gap_bytes: usize,
    pub opaque_code_gap_ranges: Vec<LinkCodeRange>,
    pub executable: String,
    pub executable_exists: bool,
    pub executable_bytes: Option<u64>,
    pub executable_sha256: Option<String>,
    pub map_file: String,
    pub linker_output: String,
    pub linker_reported_errors: bool,
    pub scope: &'static str,
}

#[derive(Clone, Debug, Serialize)]
pub struct LinkCodeRange {
    pub image_start: usize,
    pub image_end: usize,
    pub bytes: usize,
}

#[derive(Debug, Serialize)]
pub struct DuplicatePublic {
    pub symbol: String,
    pub objects: Vec<String>,
}

#[derive(Debug, Serialize)]
pub struct ExternalAliasConflict {
    pub object: String,
    pub symbol: String,
    pub targets: Vec<String>,
}

#[derive(Clone, Debug, Eq, Ord, PartialEq, PartialOrd, Serialize)]
pub struct ExternalRelaxationEdge {
    pub object: String,
    pub caller: String,
    pub caller_image_offset: usize,
    pub caller_public_offset: u32,
    pub target: Option<String>,
    pub target_image_offset: Option<usize>,
}

#[derive(Debug, Default, Serialize)]
pub struct DataAliasEvidence {
    pub source_data_publics: usize,
    pub recovered_data_public_targets: usize,
    pub recovered_data_publics: Vec<RecoveredDataPublicEvidence>,
    pub source_data_segments: usize,
    pub recovered_data_segments: usize,
    pub data_segments: Vec<SourceDataSegmentEvidence>,
    pub unrecovered_data_publics: Vec<UnrecoveredDataPublic>,
}

#[derive(Debug, Serialize)]
pub struct RecoveredDataPublicEvidence {
    pub object: String,
    pub segment: String,
    pub symbol: String,
    pub object_offset: u32,
    pub bytes: u32,
    pub base: u16,
    pub linked_offset: u16,
    pub physical_offset: usize,
    pub compared_bytes: usize,
    pub linker_selected_bytes: usize,
    pub mismatched_bytes: usize,
    pub relocation_aware_match: bool,
}

#[derive(Debug, Serialize)]
pub struct SourceDataSegmentEvidence {
    pub object: String,
    pub segment: String,
    pub segment_index: u16,
    pub bytes: u32,
    pub base_candidates: Vec<u16>,
    pub start_offset_candidates: Vec<u16>,
    pub physical_start_candidates: Vec<usize>,
    pub recovered: bool,
}

#[derive(Debug, Serialize)]
pub struct UnrecoveredDataPublic {
    pub object: String,
    pub segment: String,
    pub symbol: String,
    pub candidate_locations: Vec<String>,
}

type ObjectAliases = BTreeMap<String, BTreeMap<String, String>>;
type ObjectFixupAliases = BTreeMap<String, BTreeMap<(u16, u32), FixupAlias>>;

#[derive(Default)]
struct FunctionAliasPlan {
    aliases: ObjectAliases,
    conflicts: Vec<ExternalAliasConflict>,
    publics_by_offset: BTreeMap<usize, BTreeSet<String>>,
    selected_publics_by_offset: BTreeMap<usize, BTreeSet<String>>,
}

#[derive(Default)]
struct ArchivedExternalEvidence {
    names: BTreeSet<String>,
    targets: BTreeMap<String, BTreeSet<u32>>,
}

fn source_object_name(source: &str) -> Result<String, String> {
    let source = Path::new(source);
    let stem = source
        .file_stem()
        .and_then(|stem| stem.to_str())
        .ok_or_else(|| format!("manifest source has no UTF-8 stem: {source:?}"))?;
    Ok(format!("{}.OBJ", stem.to_ascii_uppercase()))
}

fn selected_code_publics_from_manifest(
    manifest: &ProgramCensusManifest,
) -> Result<BTreeMap<usize, BTreeSet<String>>, String> {
    let mut selected_publics_by_offset = BTreeMap::<usize, BTreeSet<String>>::new();
    for unit in manifest
        .source_units
        .iter()
        .filter(|unit| !unit.image_offsets.is_empty())
    {
        let Some(path) = &unit.verification_manifest else {
            continue;
        };
        let value: serde_json::Value = serde_json::from_slice(
            &fs::read(path).map_err(|error| format!("cannot read {}: {error}", path.display()))?,
        )
        .map_err(|error| format!("cannot parse {}: {error}", path.display()))?;
        let selected_offsets = unit.image_offsets.iter().copied().collect::<BTreeSet<_>>();
        for function in value
            .get("functions")
            .and_then(|value| value.as_array())
            .ok_or_else(|| format!("{} has no functions", path.display()))?
        {
            let Some(public) = function.get("public").and_then(|value| value.as_str()) else {
                continue;
            };
            let Some(offset) = function
                .get("image_offset")
                .and_then(|value| value.as_u64())
                .and_then(|value| usize::try_from(value).ok())
            else {
                continue;
            };
            if selected_offsets.contains(&offset) {
                selected_publics_by_offset
                    .entry(offset)
                    .or_default()
                    .insert(public.to_owned());
            }
        }
    }
    Ok(selected_publics_by_offset)
}

fn function_alias_plan(
    manifest: &ProgramCensusManifest,
    selected_objects: &BTreeSet<String>,
    source_external_owners: &BTreeMap<String, BTreeSet<String>>,
    available_publics: &BTreeSet<String>,
    archived_publics_by_offset: &BTreeMap<usize, BTreeSet<String>>,
    archived_externals: &BTreeSet<String>,
    archived_external_targets: &BTreeMap<String, BTreeSet<u32>>,
) -> Result<FunctionAliasPlan, String> {
    // Keep the manifest's canonical public even when the compiler object uses
    // an alternate C identifier.  Recovered historical translation units can
    // deliberately use an ABI-compatible alias to make Turbo C recognize an
    // internal call; the normalizer renames that public after the alias plan
    // has proved its target from the original executable.
    let selected_publics_by_offset = selected_code_publics_from_manifest(manifest)?;

    let mut directories = BTreeSet::new();
    for unit in manifest
        .source_units
        .iter()
        .filter(|unit| unit.link_object || !unit.image_offsets.is_empty())
    {
        if let Some(path) = &unit.verification_manifest {
            let parent = path
                .parent()
                .ok_or_else(|| format!("{} has no parent", path.display()))?
                .canonicalize()
                .map_err(|error| format!("cannot resolve {}: {error}", path.display()))?;
            directories.insert(parent);
        }
    }

    let mut manifests = Vec::new();
    let mut loaded_manifests = BTreeSet::<(String, PathBuf)>::new();
    let mut publics_by_offset = archived_publics_by_offset.clone();
    // A verification manifest describes the recovered function, while the
    // program manifest declares which compiler object now owns it.  Associate
    // the evidence with the declared owner rather than assuming that the
    // verification manifest's original one-function source is still the link
    // object.  This is what permits many independently recovered functions to
    // be consolidated back into one historical Turbo C translation unit.
    for unit in manifest
        .source_units
        .iter()
        .filter(|unit| unit.link_object || !unit.image_offsets.is_empty())
    {
        let Some(path) = &unit.verification_manifest else {
            continue;
        };
        let object = source_object_name(
            unit.source
                .to_str()
                .ok_or_else(|| format!("{} is not UTF-8", unit.source.display()))?,
        )?;
        if !selected_objects.contains(&object) {
            continue;
        }
        let resolved = path
            .canonicalize()
            .map_err(|error| format!("cannot resolve {}: {error}", path.display()))?;
        if !loaded_manifests.insert((object.clone(), resolved)) {
            continue;
        }
        let value: serde_json::Value = serde_json::from_slice(
            &fs::read(path).map_err(|error| format!("cannot read {}: {error}", path.display()))?,
        )
        .map_err(|error| format!("cannot parse {}: {error}", path.display()))?;
        let selected_offsets = unit.image_offsets.iter().copied().collect::<BTreeSet<_>>();
        if let Some(functions) = value.get("functions").and_then(|value| value.as_array()) {
            for function in functions {
                let Some(public) = function.get("public").and_then(|value| value.as_str()) else {
                    continue;
                };
                let Some(offset) = function
                    .get("image_offset")
                    .and_then(|value| value.as_u64())
                    .and_then(|value| usize::try_from(value).ok())
                else {
                    continue;
                };
                if selected_offsets.contains(&offset) || available_publics.contains(public) {
                    publics_by_offset
                        .entry(offset)
                        .or_default()
                        .insert(public.to_owned());
                }
            }
        }
        manifests.push((object, value));
    }
    for directory in directories {
        for entry in fs::read_dir(&directory)
            .map_err(|error| format!("cannot read {}: {error}", directory.display()))?
        {
            let path = entry
                .map_err(|error| format!("cannot read {} entry: {error}", directory.display()))?
                .path();
            if path.extension().and_then(|value| value.to_str()) != Some("json") {
                continue;
            }
            let value: serde_json::Value = serde_json::from_slice(
                &fs::read(&path)
                    .map_err(|error| format!("cannot read {}: {error}", path.display()))?,
            )
            .map_err(|error| format!("cannot parse {}: {error}", path.display()))?;
            let Some(source) = value.get("source").and_then(|value| value.as_str()) else {
                continue;
            };
            let object = source_object_name(source)?;
            if !selected_objects.contains(&object) {
                continue;
            }
            let resolved = path
                .canonicalize()
                .map_err(|error| format!("cannot resolve {}: {error}", path.display()))?;
            if !loaded_manifests.insert((object.clone(), resolved)) {
                continue;
            }
            let Some(functions) = value.get("functions").and_then(|value| value.as_array()) else {
                continue;
            };
            for function in functions {
                let Some(public) = function.get("public").and_then(|value| value.as_str()) else {
                    continue;
                };
                let Some(offset) = function
                    .get("image_offset")
                    .and_then(|value| value.as_u64())
                    .and_then(|value| usize::try_from(value).ok())
                else {
                    continue;
                };
                if available_publics.contains(public) {
                    publics_by_offset
                        .entry(offset)
                        .or_default()
                        .insert(public.to_owned());
                }
            }
            manifests.push((object, value));
        }
    }

    let mut proposals = BTreeMap::<(String, String), BTreeSet<String>>::new();
    let mut global_target_offsets = BTreeMap::<String, BTreeSet<usize>>::new();
    for (object, manifest) in manifests {
        let Some(functions) = manifest.get("functions").and_then(|value| value.as_array()) else {
            continue;
        };
        for function in functions {
            let Some(fixups) = function
                .get("expected_fixups")
                .and_then(|value| value.as_array())
            else {
                continue;
            };
            for fixup in fixups {
                let Some(symbol) = fixup.get("target_name").and_then(|value| value.as_str()) else {
                    continue;
                };
                let Some(value) = fixup
                    .get("executable_value_le")
                    .and_then(|value| value.as_u64())
                else {
                    continue;
                };
                if value > u64::from(u32::MAX) {
                    continue;
                }
                let value = value as u32;
                // A normal huge-model far-pointer fixup appears in the linked
                // image as offset:segment.  When TLINK relaxes a same-segment
                // far CALL to PUSH CS; CALL rel16, compare_public records the
                // already-resolved load-image target instead.  Try the direct
                // target first, then the decoded far pointer.
                let far_pointer_offset =
                    usize::from(value as u16) + usize::from((value >> 16) as u16) * 16;
                let candidates = publics_by_offset
                    .get(&(value as usize))
                    .or_else(|| publics_by_offset.get(&far_pointer_offset));
                let Some(candidates) = candidates else {
                    continue;
                };
                let target_offset = if publics_by_offset.contains_key(&(value as usize)) {
                    value as usize
                } else {
                    far_pointer_offset
                };
                global_target_offsets
                    .entry(symbol.to_owned())
                    .or_default()
                    .insert(target_offset);
                let selected_candidates = selected_publics_by_offset
                    .get(&(value as usize))
                    .or_else(|| selected_publics_by_offset.get(&far_pointer_offset));
                let canonical = selected_candidates
                    .and_then(|selected| {
                        selected
                            .contains(symbol)
                            .then(|| symbol.to_owned())
                            .or_else(|| selected.iter().next().cloned())
                    })
                    .or_else(|| candidates.contains(symbol).then(|| symbol.to_owned()))
                    .or_else(|| candidates.iter().next().cloned())
                    .expect("candidate set is non-empty");
                if canonical != symbol {
                    proposals
                        .entry((object.clone(), symbol.to_owned()))
                        .or_default()
                        .insert(canonical);
                }
            }
        }
    }

    for (symbol, values) in archived_external_targets {
        for value in values {
            let direct = *value as usize;
            let far_pointer_offset =
                usize::from(*value as u16) + usize::from((*value >> 16) as u16) * 16;
            if publics_by_offset.contains_key(&direct) {
                global_target_offsets
                    .entry(symbol.clone())
                    .or_default()
                    .insert(direct);
            } else if publics_by_offset.contains_key(&far_pointer_offset) {
                global_target_offsets
                    .entry(symbol.clone())
                    .or_default()
                    .insert(far_pointer_offset);
            }
        }
    }

    for (alias, targets) in global_target_offsets {
        if targets.len() == 1 {
            let target = *targets.iter().next().unwrap();
            if let Some(selected) = selected_publics_by_offset.get(&target) {
                let canonical = selected
                    .contains(&alias)
                    .then(|| alias.clone())
                    .or_else(|| selected.iter().next().cloned())
                    .expect("selected public set is non-empty");
                if canonical != alias {
                    for object in source_external_owners.get(&alias).into_iter().flatten() {
                        proposals
                            .entry((object.clone(), alias.clone()))
                            .or_default()
                            .insert(canonical.clone());
                    }
                }
            }
            if !available_publics.contains(&alias) && archived_externals.contains(&alias) {
                publics_by_offset.entry(target).or_default().insert(alias);
            }
        }
    }

    let mut aliases = ObjectAliases::new();
    let mut conflicts = Vec::new();
    for ((object, symbol), targets) in proposals {
        if targets.len() == 1 {
            aliases
                .entry(object)
                .or_default()
                .insert(symbol, targets.into_iter().next().unwrap());
        } else {
            conflicts.push(ExternalAliasConflict {
                object,
                symbol,
                targets: targets.into_iter().collect(),
            });
        }
    }
    Ok(FunctionAliasPlan {
        aliases,
        conflicts,
        publics_by_offset,
        selected_publics_by_offset,
    })
}

fn infer_historical_code_segment_bases(
    manifest: &ProgramCensusManifest,
    selected_publics_by_offset: &BTreeMap<usize, BTreeSet<String>>,
    code_publics_by_offset: &BTreeMap<usize, BTreeSet<String>>,
) -> Result<Vec<usize>, String> {
    let manifest_paths = manifest
        .source_units
        .iter()
        .filter(|unit| !unit.image_offsets.is_empty())
        .filter_map(|unit| unit.verification_manifest.clone())
        .collect::<BTreeSet<_>>();
    let mut bases = BTreeSet::new();

    for path in manifest_paths {
        let value: serde_json::Value = serde_json::from_slice(
            &fs::read(&path).map_err(|error| format!("cannot read {}: {error}", path.display()))?,
        )
        .map_err(|error| format!("cannot parse {}: {error}", path.display()))?;
        let functions = value
            .get("functions")
            .and_then(|value| value.as_array())
            .ok_or_else(|| format!("{} has no functions", path.display()))?;

        for fixup in functions
            .iter()
            .filter_map(|function| function.get("expected_fixups")?.as_array())
            .flatten()
        {
            let Some(target_name) = fixup.get("target_name").and_then(|value| value.as_str())
            else {
                continue;
            };
            let Some(value) = fixup
                .get("executable_value_le")
                .and_then(|value| value.as_u64())
                .filter(|value| u64::from(u16::MAX) < *value && *value <= u64::from(u32::MAX))
                .map(|value| value as u32)
            else {
                continue;
            };

            let segment_base = usize::from((value >> 16) as u16) * 16;
            let physical = segment_base + usize::from(value as u16);
            let is_selected_code_target = selected_publics_by_offset.contains_key(&physical)
                && code_publics_by_offset
                    .get(&physical)
                    .is_some_and(|publics| publics.contains(target_name));
            if is_selected_code_target {
                bases.insert(segment_base);
            }
        }
    }

    if bases.is_empty() {
        return Err("cannot infer any historical game CODE segment bases".into());
    }
    Ok(bases.into_iter().collect())
}

fn historical_code_segment_name(
    image_offset: usize,
    historical_bases: &[usize],
) -> Result<String, String> {
    historical_code_segment_base(image_offset, historical_bases)
        .map(|base| format!("C{base:05X}"))
        .ok_or_else(|| {
            format!("no historical CODE segment base precedes image offset {image_offset:#x}")
        })
}

fn historical_code_segment_base(image_offset: usize, historical_bases: &[usize]) -> Option<usize> {
    historical_bases
        .iter()
        .copied()
        .take_while(|base| *base <= image_offset)
        .last()
}

fn archived_publics_by_offset(
    census: &ProgramCensusReport,
) -> Result<BTreeMap<usize, BTreeSet<String>>, String> {
    let mut input_cache = BTreeMap::<String, Vec<u8>>::new();
    let mut result = BTreeMap::<usize, BTreeSet<String>>::new();
    for range in &census.exact_ranges {
        let input = input_cache
            .entry(range.input.clone())
            .or_insert_with(|| fs::read(&range.input).unwrap_or_default());
        if input.is_empty() {
            return Err(format!("cannot read archived OMF input {}", range.input));
        }
        let path = Path::new(&range.input);
        let module = if path
            .extension()
            .and_then(|extension| extension.to_str())
            .is_some_and(|extension| extension.eq_ignore_ascii_case("OBJ"))
        {
            input.clone()
        } else {
            extract_omf_library_module(input, &range.module)?
        };
        let object = parse_omf_object(&module)?;
        let code_segments = object
            .segments
            .iter()
            .filter(|segment| segment.class_name.eq_ignore_ascii_case("CODE"))
            .map(|segment| segment.index)
            .collect::<BTreeSet<_>>();
        for public in object.publics.iter().filter(|public| {
            code_segments.contains(&public.segment_index) && public.bytes_hex.is_some()
        }) {
            let offset = usize::try_from(public.offset)
                .map_err(|_| format!("public {} offset does not fit in memory", public.name))?;
            result
                .entry(range.image_start + offset)
                .or_default()
                .insert(public.name.clone());
        }
    }
    Ok(result)
}

fn archived_external_evidence(
    census: &ProgramCensusReport,
    executable: &Path,
) -> Result<ArchivedExternalEvidence, String> {
    let executable = fs::read(executable)
        .map_err(|error| format!("cannot read {}: {error}", executable.display()))?;
    let image = mz_load_image(&executable)?;
    let relocations = mz_relocation_offsets(&executable)?;
    let mut inputs = BTreeMap::<String, Vec<u8>>::new();
    let mut modules = BTreeSet::new();
    let mut externals = BTreeSet::new();
    let mut targets = BTreeMap::<String, BTreeSet<u32>>::new();
    for range in &census.exact_ranges {
        if !modules.insert((range.input.clone(), range.module.clone())) {
            continue;
        }
        let input = if let Some(input) = inputs.get(&range.input) {
            input.clone()
        } else {
            let input = fs::read(&range.input)
                .map_err(|error| format!("cannot read {}: {error}", range.input))?;
            inputs.insert(range.input.clone(), input.clone());
            input
        };
        let path = Path::new(&range.input);
        let object = if path
            .extension()
            .and_then(|extension| extension.to_str())
            .is_some_and(|extension| extension.eq_ignore_ascii_case("OBJ"))
        {
            input
        } else {
            extract_omf_library_module(&input, &range.module)?
        };
        let object = parse_omf_object(&object)?;
        externals.extend(
            object
                .externals
                .iter()
                .map(|external| external.name.clone()),
        );
        let code_segments = object
            .segments
            .iter()
            .filter(|segment| segment.class_name.eq_ignore_ascii_case("CODE"))
            .map(|segment| segment.index)
            .collect::<BTreeSet<_>>();
        for public in object.publics.iter().filter(|public| {
            code_segments.contains(&public.segment_index) && public.bytes_hex.is_some()
        }) {
            let image_offset = range.image_start
                + usize::try_from(public.offset)
                    .map_err(|_| format!("public {} offset is too large", public.name))?;
            let comparison =
                compare_public(&object, &public.name, image, image_offset, &relocations)?;
            if !comparison.relocation_aware_match {
                return Err(format!(
                    "archived public {} no longer matches its executable range",
                    public.name
                ));
            }
            for fixup in comparison
                .fixups
                .iter()
                .filter(|fixup| fixup.target == "external")
            {
                if let Some(name) = &fixup.target_name {
                    targets
                        .entry(name.clone())
                        .or_default()
                        .insert(fixup.executable_value_le);
                }
            }
        }
    }
    Ok(ArchivedExternalEvidence {
        names: externals,
        targets,
    })
}

fn raw_fixup_value(fixup: &ComparedFixup) -> Result<u32, String> {
    let bytes = fixup
        .object_bytes_hex
        .split_whitespace()
        .map(|byte| {
            u8::from_str_radix(byte, 16).map_err(|_| format!("invalid fixup byte {byte:?}"))
        })
        .collect::<Result<Vec<_>, _>>()?;
    if bytes.len() != usize::from(fixup.width_bytes) || bytes.len() > 4 {
        return Err(format!(
            "invalid {}-byte OMF fixup value",
            fixup.width_bytes
        ));
    }
    Ok(bytes.iter().enumerate().fold(0u32, |value, (shift, byte)| {
        value | (u32::from(*byte) << (shift * 8))
    }))
}

fn hex_bytes(value: &str) -> Result<Vec<u8>, String> {
    value
        .split_whitespace()
        .map(|byte| {
            u8::from_str_radix(byte, 16).map_err(|_| format!("invalid hexadecimal byte {byte:?}"))
        })
        .collect()
}

fn choose_data_public(names: &BTreeSet<String>, requested: &str) -> Option<String> {
    names
        .contains(requested)
        .then(|| requested.to_owned())
        .or_else(|| names.iter().next().cloned())
}

fn data_alias_plan(
    manifest: &ProgramCensusManifest,
    selected_objects: &BTreeSet<String>,
    parsed_objects: &[(PathBuf, OmfObject)],
    code_publics_by_offset: &BTreeMap<usize, BTreeSet<String>>,
    function_aliases: &ObjectAliases,
) -> Result<
    (
        ObjectAliases,
        ObjectFixupAliases,
        Vec<ExternalAliasConflict>,
        DataAliasEvidence,
    ),
    String,
> {
    let executable = fs::read(&manifest.executable)
        .map_err(|error| format!("cannot read {}: {error}", manifest.executable.display()))?;
    let image = mz_load_image(&executable)?;
    let relocations = mz_relocation_offsets(&executable)?;
    let objects = parsed_objects
        .iter()
        .filter_map(|(path, object)| {
            path.file_name()
                .and_then(|name| name.to_str())
                .map(|name| (name.to_ascii_uppercase(), object))
        })
        .collect::<BTreeMap<_, _>>();

    let mut comparisons = BTreeMap::<String, Vec<Vec<ComparedFixup>>>::new();
    for unit in manifest
        .source_units
        .iter()
        .filter(|unit| !unit.image_offsets.is_empty() || !unit.data_image_offsets.is_empty())
    {
        let Some(path) = &unit.verification_manifest else {
            continue;
        };
        let value: serde_json::Value = serde_json::from_slice(
            &fs::read(path).map_err(|error| format!("cannot read {}: {error}", path.display()))?,
        )
        .map_err(|error| format!("cannot parse {}: {error}", path.display()))?;
        let object_name = source_object_name(
            unit.source
                .to_str()
                .ok_or_else(|| format!("{} is not UTF-8", unit.source.display()))?,
        )?;
        if !selected_objects.contains(&object_name) {
            continue;
        }
        let object = objects
            .get(&object_name)
            .ok_or_else(|| format!("no parsed object for {object_name}"))?;
        let selected_offsets = unit
            .image_offsets
            .iter()
            .chain(&unit.data_image_offsets)
            .copied()
            .collect::<BTreeSet<_>>();
        for function in value
            .get("functions")
            .and_then(|value| value.as_array())
            .ok_or_else(|| format!("{} has no functions", path.display()))?
        {
            let public = function
                .get("public")
                .and_then(|value| value.as_str())
                .ok_or_else(|| format!("{} has a function without a public", path.display()))?;
            let image_offset = function
                .get("image_offset")
                .and_then(|value| value.as_u64())
                .and_then(|value| usize::try_from(value).ok())
                .ok_or_else(|| format!("{public} has no valid image offset"))?;
            if !selected_offsets.contains(&image_offset) {
                continue;
            }
            let object_public = object
                .publics
                .iter()
                .find(|candidate| candidate.name == public)
                .map(|candidate| candidate.name.as_str())
                .or_else(|| {
                    function_aliases.get(&object_name).and_then(|aliases| {
                        object
                            .publics
                            .iter()
                            .find(|candidate| {
                                aliases
                                    .get(&candidate.name)
                                    .is_some_and(|target| target == public)
                            })
                            .map(|candidate| candidate.name.as_str())
                    })
                })
                .ok_or_else(|| {
                    format!("{object_name} has no CODE public for canonical {public}")
                })?;
            let comparison =
                compare_public(object, object_public, image, image_offset, &relocations)?;
            if !comparison.relocation_aware_match {
                return Err(format!(
                    "cannot recover data identities from byte-mismatched {public}"
                ));
            }
            comparisons
                .entry(object_name.clone())
                .or_default()
                .push(comparison.fixups);
        }
    }

    let mut evidence = DataAliasEvidence::default();
    let mut public_locations = BTreeMap::<(String, u16, String), BTreeSet<(u16, u16)>>::new();
    for (object_name, function_fixups) in &comparisons {
        let object = objects[object_name];
        for fixups in function_fixups {
            let mut bases_by_segment = BTreeMap::<u16, BTreeSet<u16>>::new();
            for fixup in fixups.iter().filter(|fixup| {
                fixup.target == "segment"
                    && !fixup.self_relative
                    && fixup.width_bytes == 2
                    && fixup.location == "base"
            }) {
                if let Some(segment_index) = fixup.target_datum {
                    bases_by_segment
                        .entry(segment_index)
                        .or_default()
                        .insert(fixup.executable_value_le as u16);
                }
            }
            for fixup in fixups.iter().filter(|fixup| {
                fixup.target == "segment"
                    && !fixup.self_relative
                    && fixup.width_bytes == 2
                    && fixup.location == "offset"
            }) {
                let Some(segment_index) = fixup.target_datum else {
                    continue;
                };
                let Some(bases) = bases_by_segment
                    .get(&segment_index)
                    .filter(|values| values.len() == 1)
                else {
                    continue;
                };
                let base = *bases.iter().next().unwrap();
                let raw = raw_fixup_value(fixup)? as u16;
                let addend = fixup.target_displacement.map_or(raw, |value| value as u16);
                let public = object
                    .publics
                    .iter()
                    .filter(|public| public.segment_index == segment_index)
                    .filter(|public| {
                        let start = public.offset as u16;
                        let end = public.end_offset as u16;
                        start <= addend && (addend < end || (start == end && addend == start))
                    })
                    .max_by_key(|public| public.offset);
                let Some(public) = public else {
                    continue;
                };
                let within_public = addend.wrapping_sub(public.offset as u16);
                let original_offset =
                    (fixup.executable_value_le as u16).wrapping_sub(within_public);
                public_locations
                    .entry((object_name.clone(), segment_index, public.name.clone()))
                    .or_default()
                    .insert((base, original_offset));
            }
        }
    }

    // A public can appear to have several starts when an unexported static
    // follows it in the same OMF segment: without symbol-size records, the
    // parser conservatively attributes that static's fixups to the preceding
    // public.  Resolve only the cases where one candidate is independently
    // corroborated by more uniquely located publics than every alternative.
    // This is especially important for shared tables viewed through several
    // source-level structure types.
    let location_support = public_locations
        .values()
        .filter(|locations| locations.len() == 1)
        .flat_map(|locations| locations.iter().copied())
        .fold(
            BTreeMap::<(u16, u16), usize>::new(),
            |mut support, location| {
                *support.entry(location).or_default() += 1;
                support
            },
        );
    for locations in public_locations
        .values_mut()
        .filter(|locations| locations.len() > 1)
    {
        let mut ranked = locations
            .iter()
            .copied()
            .map(|location| {
                (
                    location_support.get(&location).copied().unwrap_or(0),
                    location,
                )
            })
            .collect::<Vec<_>>();
        ranked.sort_unstable_by(|left, right| right.cmp(left));
        if ranked[0].0 > 0 && ranked.get(1).is_none_or(|next| ranked[0].0 > next.0) {
            *locations = BTreeSet::from([ranked[0].1]);
        }
    }

    let mut segment_bases = BTreeMap::<(String, u16), BTreeSet<u16>>::new();
    let mut segment_starts = BTreeMap::<(String, u16), BTreeSet<u16>>::new();
    for (object_name, function_fixups) in &comparisons {
        for fixups in function_fixups {
            for fixup in fixups
                .iter()
                .filter(|fixup| fixup.target == "segment" && !fixup.self_relative)
            {
                let Some(segment_index) = fixup.target_datum else {
                    continue;
                };
                let key = (object_name.clone(), segment_index);
                match (fixup.location.as_str(), fixup.width_bytes) {
                    ("base", 2) => {
                        segment_bases
                            .entry(key)
                            .or_default()
                            .insert(fixup.executable_value_le as u16);
                    }
                    ("offset", 2) => {
                        let raw = raw_fixup_value(fixup)? as u16;
                        let addend = fixup.target_displacement.map_or(raw, |value| value as u16);
                        segment_starts
                            .entry(key)
                            .or_default()
                            .insert((fixup.executable_value_le as u16).wrapping_sub(addend));
                    }
                    ("pointer", 4) => {
                        let raw = raw_fixup_value(fixup)?;
                        let addend = fixup.target_displacement.unwrap_or(raw) as u16;
                        segment_bases
                            .entry(key.clone())
                            .or_default()
                            .insert((fixup.executable_value_le >> 16) as u16);
                        segment_starts
                            .entry(key)
                            .or_default()
                            .insert((fixup.executable_value_le as u16).wrapping_sub(addend));
                    }
                    _ => {}
                }
            }
        }
    }
    for ((object_name, segment_index, public_name), locations) in &public_locations {
        let Some(object) = objects.get(object_name) else {
            continue;
        };
        let Some(public) = object
            .publics
            .iter()
            .find(|public| public.segment_index == *segment_index && public.name == *public_name)
        else {
            continue;
        };
        let key = (object_name.clone(), *segment_index);
        for (base, linked_offset) in locations {
            segment_bases.entry(key.clone()).or_default().insert(*base);
            segment_starts
                .entry(key.clone())
                .or_default()
                .insert(linked_offset.wrapping_sub(public.offset as u16));
        }
        if locations.len() == 1 {
            let (base, linked_offset) = *locations.iter().next().unwrap();
            let segment = object
                .segments
                .iter()
                .find(|segment| segment.index == *segment_index)
                .ok_or_else(|| {
                    format!(
                        "{object_name} public {public_name} has missing segment {segment_index}"
                    )
                })?;
            let bytes = public.end_offset.saturating_sub(public.offset);
            let public_len = usize::try_from(bytes)
                .map_err(|_| format!("{object_name} public {public_name} is too large"))?;
            let mut known = vec![false; public_len];
            let mut candidate = vec![0u8; public_len];
            for data in object
                .data
                .iter()
                .filter(|data| data.segment_index == *segment_index)
            {
                let data_bytes = hex_bytes(&data.bytes_hex)?;
                let data_start = data.offset;
                let data_end = data_start.saturating_add(data_bytes.len() as u32);
                let copy_start = data_start.max(public.offset);
                let copy_end = data_end.min(public.end_offset);
                if copy_end <= copy_start {
                    continue;
                }
                let source_start = usize::try_from(copy_start - data_start).unwrap();
                let destination_start = usize::try_from(copy_start - public.offset).unwrap();
                let copy_len = usize::try_from(copy_end - copy_start).unwrap();
                candidate[destination_start..destination_start + copy_len]
                    .copy_from_slice(&data_bytes[source_start..source_start + copy_len]);
                known[destination_start..destination_start + copy_len].fill(true);
            }
            let mut linker_selected = vec![false; public_len];
            for fixup in object.fixups.iter().filter(|fixup| {
                fixup.segment_index == *segment_index
                    && fixup.segment_offset < public.end_offset
                    && fixup
                        .segment_offset
                        .saturating_add(u32::from(fixup.width_bytes))
                        > public.offset
            }) {
                let start = usize::try_from(fixup.segment_offset.saturating_sub(public.offset))
                    .unwrap()
                    .min(public_len);
                let end = usize::try_from(
                    fixup
                        .segment_offset
                        .saturating_add(u32::from(fixup.width_bytes))
                        .saturating_sub(public.offset),
                )
                .unwrap()
                .min(public_len);
                linker_selected[start..end].fill(true);
            }
            let original_bytes = image
                .get(
                    usize::from(base) * 16 + usize::from(linked_offset)
                        ..usize::from(base) * 16 + usize::from(linked_offset) + public_len,
                )
                .unwrap_or(&[]);
            let mut compared_bytes = 0usize;
            let mut linker_selected_bytes = 0usize;
            let mut mismatched_bytes = 0usize;
            for index in 0..public_len {
                if !known[index] {
                    continue;
                }
                if linker_selected[index] {
                    linker_selected_bytes += 1;
                    continue;
                }
                compared_bytes += 1;
                if original_bytes.get(index) != Some(&candidate[index]) {
                    mismatched_bytes += 1;
                }
            }
            evidence
                .recovered_data_publics
                .push(RecoveredDataPublicEvidence {
                    object: object_name.clone(),
                    segment: segment.name.clone(),
                    symbol: public_name.clone(),
                    object_offset: public.offset,
                    bytes,
                    base,
                    linked_offset,
                    physical_offset: usize::from(base) * 16 + usize::from(linked_offset),
                    compared_bytes,
                    linker_selected_bytes,
                    mismatched_bytes,
                    relocation_aware_match: compared_bytes > 0 && mismatched_bytes == 0,
                });
        }
    }

    for (object_name, object) in &objects {
        for segment in object
            .segments
            .iter()
            .filter(|segment| !segment.class_name.eq_ignore_ascii_case("CODE"))
        {
            let key = (object_name.clone(), segment.index);
            let bases = segment_bases.get(&key).cloned().unwrap_or_default();
            let starts = segment_starts.get(&key).cloned().unwrap_or_default();
            let physicals = bases
                .iter()
                .flat_map(|base| {
                    starts
                        .iter()
                        .map(move |start| usize::from(*base) * 16 + usize::from(*start))
                })
                .collect::<BTreeSet<_>>();
            let recovered = bases.len() == 1 && starts.len() == 1;
            evidence.source_data_segments += 1;
            if recovered {
                evidence.recovered_data_segments += 1;
            }
            evidence.data_segments.push(SourceDataSegmentEvidence {
                object: object_name.clone(),
                segment: segment.name.clone(),
                segment_index: segment.index,
                bytes: segment.length,
                base_candidates: bases.into_iter().collect(),
                start_offset_candidates: starts.into_iter().collect(),
                physical_start_candidates: physicals.into_iter().collect(),
                recovered,
            });
        }
    }

    let mut publics_by_physical = BTreeMap::<usize, BTreeSet<String>>::new();
    let mut publics_by_offset = BTreeMap::<u16, BTreeSet<String>>::new();
    let mut publics_by_base = BTreeMap::<u16, BTreeSet<String>>::new();
    for (object_name, object) in &objects {
        for segment in object
            .segments
            .iter()
            .filter(|segment| !segment.class_name.eq_ignore_ascii_case("CODE"))
        {
            for public in object
                .publics
                .iter()
                .filter(|public| public.segment_index == segment.index)
            {
                evidence.source_data_publics += 1;
                let locations = public_locations
                    .get(&(object_name.clone(), segment.index, public.name.clone()))
                    .cloned()
                    .unwrap_or_default();
                if locations.len() != 1 {
                    evidence
                        .unrecovered_data_publics
                        .push(UnrecoveredDataPublic {
                            object: object_name.clone(),
                            segment: segment.name.clone(),
                            symbol: public.name.clone(),
                            candidate_locations: locations
                                .into_iter()
                                .map(|(base, offset)| format!("{base:04x}:{offset:04x}"))
                                .collect(),
                        });
                    continue;
                }
                let (base, linked_offset) = locations.into_iter().next().unwrap();
                publics_by_offset
                    .entry(linked_offset)
                    .or_default()
                    .insert(public.name.clone());
                publics_by_base
                    .entry(base)
                    .or_default()
                    .insert(public.name.clone());
                publics_by_physical
                    .entry(usize::from(base) * 16 + usize::from(linked_offset))
                    .or_default()
                    .insert(public.name.clone());
            }
        }
    }

    let mut external_fixups = BTreeMap::<(String, String), Vec<&ComparedFixup>>::new();
    for (object_name, function_fixups) in &comparisons {
        for fixups in function_fixups {
            for fixup in fixups.iter().filter(|fixup| {
                fixup.target == "external" && !fixup.self_relative && fixup.target_name.is_some()
            }) {
                external_fixups
                    .entry((object_name.clone(), fixup.target_name.clone().unwrap()))
                    .or_default()
                    .push(fixup);
            }
        }
    }

    let mut proposals = BTreeMap::<(String, String), BTreeSet<String>>::new();
    let mut fixup_aliases = ObjectFixupAliases::new();
    let mut conflicts = Vec::new();
    for ((object_name, symbol), fixups) in external_fixups {
        let mut bases = fixups
            .iter()
            .filter(|fixup| fixup.location == "base" && fixup.width_bytes == 2)
            .map(|fixup| fixup.executable_value_le as u16)
            .collect::<BTreeSet<_>>();
        let mut offsets = BTreeSet::new();
        let mut physicals = BTreeSet::new();
        for fixup in &fixups {
            let displacement = fixup.target_displacement.unwrap_or(0) as u16;
            match (fixup.location.as_str(), fixup.width_bytes) {
                ("base", 2) => {
                    bases.insert(fixup.executable_value_le as u16);
                }
                ("offset", 2) => {
                    offsets.insert((fixup.executable_value_le as u16).wrapping_sub(displacement));
                }
                ("pointer", 4) => {
                    let value = fixup.executable_value_le;
                    let offset = (value as u16).wrapping_sub(displacement);
                    physicals.insert(usize::from((value >> 16) as u16) * 16 + usize::from(offset));
                }
                _ => {}
            }

            let names = match (fixup.location.as_str(), fixup.width_bytes) {
                ("base", 2) => {
                    let direct = fixup.image_offset.checked_sub(2).and_then(|offset_at| {
                        image.get(offset_at..offset_at + 2).map(|bytes| {
                            usize::from(fixup.executable_value_le as u16) * 16
                                + usize::from(u16::from_le_bytes([bytes[0], bytes[1]]))
                        })
                    });
                    direct
                        .and_then(|physical| code_publics_by_offset.get(&physical))
                        .or_else(|| direct.and_then(|physical| publics_by_physical.get(&physical)))
                        .or_else(|| publics_by_base.get(&(fixup.executable_value_le as u16)))
                }
                ("offset", 2) => {
                    let offset = (fixup.executable_value_le as u16).wrapping_sub(displacement);
                    if bases.len() == 1 {
                        publics_by_physical.get(
                            &(usize::from(*bases.iter().next().unwrap()) * 16
                                + usize::from(offset)),
                        )
                    } else {
                        publics_by_offset.get(&offset)
                    }
                }
                ("pointer", 4) => {
                    let value = fixup.executable_value_le;
                    let offset = (value as u16).wrapping_sub(displacement);
                    publics_by_physical
                        .get(&(usize::from((value >> 16) as u16) * 16 + usize::from(offset)))
                        .or_else(|| {
                            code_publics_by_offset.get(
                                &(usize::from((value >> 16) as u16) * 16 + usize::from(offset)),
                            )
                        })
                }
                ("relaxed_far_call", 4) => {
                    code_publics_by_offset.get(&(fixup.executable_value_le as usize))
                }
                _ => None,
            };
            if let Some(canonical) = names.and_then(|names| choose_data_public(names, &symbol)) {
                proposals
                    .entry((object_name.clone(), symbol.clone()))
                    .or_default()
                    .insert(canonical.clone());
                let key = (fixup.segment_index, fixup.segment_offset);
                let alias = FixupAlias {
                    target_name: canonical.clone(),
                };
                if let Some(previous) = fixup_aliases
                    .entry(object_name.clone())
                    .or_default()
                    .insert(key, alias)
                {
                    if previous.target_name != canonical {
                        conflicts.push(ExternalAliasConflict {
                            object: object_name.clone(),
                            symbol: format!("{}@{}:{:#x}", symbol, key.0, key.1),
                            targets: BTreeSet::from([previous.target_name, canonical])
                                .into_iter()
                                .collect(),
                        });
                    }
                }
            }
        }
        for physical in physicals {
            if let Some(names) = publics_by_physical.get(&physical) {
                if let Some(canonical) = choose_data_public(names, &symbol) {
                    proposals
                        .entry((object_name.clone(), symbol.clone()))
                        .or_default()
                        .insert(canonical);
                }
            }
        }
        for base in &bases {
            for offset in &offsets {
                if let Some(names) =
                    publics_by_physical.get(&(usize::from(*base) * 16 + usize::from(*offset)))
                {
                    if let Some(canonical) = choose_data_public(names, &symbol) {
                        proposals
                            .entry((object_name.clone(), symbol.clone()))
                            .or_default()
                            .insert(canonical);
                    }
                }
            }
        }
        if bases.is_empty() {
            for offset in offsets {
                if let Some(names) = publics_by_offset.get(&offset) {
                    if let Some(canonical) = choose_data_public(names, &symbol) {
                        proposals
                            .entry((object_name.clone(), symbol.clone()))
                            .or_default()
                            .insert(canonical);
                    }
                }
            }
        }
    }

    let mut aliases = ObjectAliases::new();
    for ((object, symbol), targets) in proposals {
        if !targets.is_empty() {
            let canonical = targets.into_iter().next().unwrap();
            if canonical != symbol {
                aliases.entry(object).or_default().insert(symbol, canonical);
            }
        }
    }
    evidence.recovered_data_public_targets = publics_by_physical.values().map(BTreeSet::len).sum();
    Ok((aliases, fixup_aliases, conflicts, evidence))
}

fn merge_alias_plans(
    aliases: &mut ObjectAliases,
    conflicts: &mut Vec<ExternalAliasConflict>,
    additions: ObjectAliases,
) {
    for (object, object_aliases) in additions {
        for (symbol, target) in object_aliases {
            match aliases.entry(object.clone()).or_default().get(&symbol) {
                Some(previous) if previous != &target => conflicts.push(ExternalAliasConflict {
                    object: object.clone(),
                    symbol: symbol.clone(),
                    targets: BTreeSet::from([previous.clone(), target])
                        .into_iter()
                        .collect(),
                }),
                Some(_) => {}
                None => {
                    aliases
                        .entry(object.clone())
                        .or_default()
                        .insert(symbol, target);
                }
            }
        }
    }
}

fn is_dos_83_component(component: &str) -> bool {
    let mut parts = component.split('.');
    let base = parts.next().unwrap_or_default();
    let extension = parts.next();
    !base.is_empty()
        && base.len() <= 8
        && extension.is_none_or(|extension| !extension.is_empty() && extension.len() <= 3)
        && parts.next().is_none()
        && component.is_ascii()
}

fn dos_path(drive: char, root: &Path, path: &Path) -> Result<String, String> {
    let path = if path.exists() {
        path.canonicalize()
            .map_err(|error| format!("cannot resolve {}: {error}", path.display()))?
    } else {
        let parent = path
            .parent()
            .ok_or_else(|| format!("{} has no parent directory", path.display()))?
            .canonicalize()
            .map_err(|error| format!("cannot resolve {}: {error}", path.display()))?;
        parent.join(
            path.file_name()
                .ok_or_else(|| format!("{} has no file name", path.display()))?,
        )
    };
    let relative = path.strip_prefix(root).map_err(|_| {
        format!(
            "{} is outside mounted root {}",
            path.display(),
            root.display()
        )
    })?;
    let mut result = format!("{drive}:\\");
    let mut first = true;
    for component in relative.components() {
        let Component::Normal(component) = component else {
            return Err(format!(
                "unsupported DOS path component in {}",
                path.display()
            ));
        };
        let component = component
            .to_str()
            .ok_or_else(|| format!("non-UTF-8 DOS path component in {}", path.display()))?;
        if !is_dos_83_component(component) {
            return Err(format!(
                "path component {component:?} is not an 8.3-safe DOS linker path"
            ));
        }
        if !first {
            result.push('\\');
        }
        first = false;
        result.push_str(&component.to_ascii_uppercase());
    }
    Ok(result)
}

fn run_linker(
    dosbox: &Path,
    toolchain: &Path,
    workspace: &Path,
    linker_command: &str,
) -> Result<(), String> {
    let output = Command::new(dosbox)
        .env("SDL_AUDIODRIVER", "dummy")
        .env("SDL_VIDEODRIVER", "offscreen")
        .args(["--noprimaryconf", "--nolocalconf", "--exit"])
        .args(["-set", "sdl fullscreen=false"])
        .args(["-set", "sdl output=texture"])
        .args([
            "-c",
            &format!("mount c \"{}\"", toolchain.display()),
            "-c",
            &format!("mount d \"{}\"", workspace.display()),
            "-c",
            r"set PATH=C:\TC",
            "-c",
            linker_command,
        ])
        .output()
        .map_err(|error| format!("cannot run {}: {error}", dosbox.display()))?;
    if !output.status.success() {
        return Err(format!(
            "DOSBox failed with {}\n{}",
            output.status,
            String::from_utf8_lossy(&output.stderr)
        ));
    }
    Ok(())
}

fn sha256(path: &Path) -> Result<String, String> {
    let bytes =
        fs::read(path).map_err(|error| format!("cannot read {}: {error}", path.display()))?;
    Ok(format!("{:x}", Sha256::digest(bytes)))
}

fn materialize_archived_objects(
    census: &ProgramCensusReport,
    output_directory: &Path,
) -> Result<Vec<(usize, PathBuf)>, String> {
    let directory = output_directory.join("ARCH");
    fs::create_dir_all(&directory)
        .map_err(|error| format!("cannot create {}: {error}", directory.display()))?;
    census
        .exact_ranges
        .iter()
        .enumerate()
        .map(|(index, range)| {
            let input = Path::new(&range.input);
            let bytes = if input
                .extension()
                .and_then(|extension| extension.to_str())
                .is_some_and(|extension| extension.eq_ignore_ascii_case("OBJ"))
            {
                fs::read(input)
                    .map_err(|error| format!("cannot read {}: {error}", input.display()))?
            } else {
                let library = fs::read(input)
                    .map_err(|error| format!("cannot read {}: {error}", input.display()))?;
                extract_omf_library_module(&library, &range.module)?
            };
            let path = directory.join(format!("A{index:03}.OBJ"));
            fs::write(&path, bytes)
                .map_err(|error| format!("cannot write {}: {error}", path.display()))?;
            parse_omf_object(
                &fs::read(&path)
                    .map_err(|error| format!("cannot read {}: {error}", path.display()))?,
            )?;
            Ok((range.image_start, path))
        })
        .collect()
}

pub fn link_whole_program(
    manifest_path: &Path,
    toolchain: &Path,
    dosbox: &Path,
    output_directory: &Path,
    reuse_objects: bool,
    normalize_symbols: bool,
) -> Result<WholeLinkReport, String> {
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
    let manifest_selected_publics_by_offset = selected_code_publics_from_manifest(&manifest)?;
    let inferred_historical_code_segment_bases = if normalize_symbols {
        infer_historical_code_segment_bases(
            &manifest,
            &manifest_selected_publics_by_offset,
            &manifest_selected_publics_by_offset,
        )?
    } else {
        Vec::new()
    };
    let mut configured_historical_data_segment_bases =
        manifest.historical_data_segment_bases.clone();
    configured_historical_data_segment_bases.sort_unstable();
    configured_historical_data_segment_bases.dedup();
    if normalize_symbols
        && !configured_historical_data_segment_bases.is_empty()
        && configured_historical_data_segment_bases.len()
            != inferred_historical_code_segment_bases.len()
    {
        return Err(format!(
            "manifest declares {} historical DATA segments for {} inferred CODE segments",
            configured_historical_data_segment_bases.len(),
            inferred_historical_code_segment_bases.len()
        ));
    }
    let historical_data_group_by_code_base = inferred_historical_code_segment_bases
        .iter()
        .copied()
        .zip(configured_historical_data_segment_bases.iter().copied())
        .collect::<BTreeMap<_, _>>();

    let workspace = std::env::current_dir()
        .map_err(|error| format!("cannot resolve current directory: {error}"))?
        .canonicalize()
        .map_err(|error| format!("cannot canonicalize current directory: {error}"))?;
    let toolchain = toolchain
        .canonicalize()
        .map_err(|error| format!("cannot resolve {}: {error}", toolchain.display()))?;
    fs::create_dir_all(output_directory).map_err(|error| {
        format!(
            "cannot create output directory {}: {error}",
            output_directory.display()
        )
    })?;
    let output_directory = output_directory
        .canonicalize()
        .map_err(|error| format!("cannot resolve {}: {error}", output_directory.display()))?;

    let mut source_specs = BTreeMap::<PathBuf, (Vec<String>, usize, BTreeSet<usize>)>::new();
    for unit in manifest
        .source_units
        .iter()
        .filter(|unit| unit.link_object || !unit.image_offsets.is_empty())
    {
        let source = unit
            .source
            .canonicalize()
            .map_err(|error| format!("cannot resolve {}: {error}", unit.source.display()))?;
        let flags = effective_source_compiler_flags(
            unit,
            &manifest.source_compile_flags,
            &manifest.source_compile_flag_extensions,
        )?;
        let image_offset = unit
            .image_offsets
            .iter()
            .copied()
            .min()
            .unwrap_or(usize::MAX);
        let historical_code_bases = unit
            .image_offsets
            .iter()
            .filter_map(|offset| {
                historical_code_segment_base(*offset, &inferred_historical_code_segment_bases)
            })
            .collect::<BTreeSet<_>>();
        if let Some((previous_flags, minimum_image_offset, previous_code_bases)) =
            source_specs.get_mut(&source)
        {
            if previous_flags != &flags {
                return Err(format!(
                    "{} is declared with inconsistent compiler flags {:?} and {:?}",
                    source.display(),
                    previous_flags,
                    flags
                ));
            }
            *minimum_image_offset = (*minimum_image_offset).min(image_offset);
            previous_code_bases.extend(historical_code_bases);
            continue;
        }
        source_specs.insert(source, (flags, image_offset, historical_code_bases));
    }
    let mut ordered_sources = source_specs.into_iter().collect::<Vec<_>>();
    ordered_sources.sort_by(|left, right| {
        left.1
             .1
            .cmp(&right.1 .1)
            .then_with(|| left.0.cmp(&right.0))
    });

    let mut source_objects = Vec::new();
    let mut source_image_offsets = Vec::new();
    for (source, (mut flags, image_offset, historical_code_bases)) in ordered_sources {
        if normalize_symbols && historical_code_bases.len() == 1 {
            // The manifest's per-unit flags are authoritative: a declared CODE
            // segment name must agree with the historical segment that owns the
            // unit's verified publics, and DATA group membership is declared
            // only for units whose original translation unit spans several
            // recovered objects. Units without a declaration get the inferred
            // historical CODE segment name.
            let code_base = *historical_code_bases.first().unwrap();
            let code_flag = format!("-zCC{code_base:05X}");
            match flags.iter().find(|flag| flag.starts_with("-zC")) {
                Some(declared) if *declared != code_flag => {
                    return Err(format!(
                        "{} declares CODE segment flag {declared}, but its verified \
                         publics live in historical segment {code_flag}",
                        source.display()
                    ));
                }
                Some(_) => {}
                None => flags.push(code_flag.clone()),
            }
            if let Some(declared) = flags.iter().find(|flag| flag.starts_with("-zS")) {
                let data_base = historical_data_group_by_code_base.get(&code_base);
                let expected = data_base.map(|base| format!("-zSD{base:05X}"));
                if expected.as_deref() != Some(declared.as_str()) {
                    return Err(format!(
                        "{} declares DATA group flag {declared}, but historical CODE \
                         segment {code_flag} pairs with {}",
                        source.display(),
                        expected.as_deref().unwrap_or("no configured DATA group")
                    ));
                }
            }
        }
        let object = if reuse_objects {
            object_path(&source)?
        } else {
            PathBuf::from(compile_turbo_c(dosbox, &toolchain, &source, &flags)?.object_path)
        };
        if !object.is_file() {
            return Err(format!(
                "missing {}; run without --reuse-objects to compile it",
                object.display()
            ));
        }
        source_objects.push(object);
        source_image_offsets.push(image_offset);
    }
    if source_objects.is_empty() {
        return Err("manifest declares no game-source objects".into());
    }
    if !manifest.data_declaration_order_repairs.is_empty() {
        let repaired_directory = output_directory.join("LAYOUT");
        fs::create_dir_all(&repaired_directory).map_err(|error| {
            format!(
                "cannot create data-layout repair directory {}: {error}",
                repaired_directory.display()
            )
        })?;
        for repair in &manifest.data_declaration_order_repairs {
            let object_name = source_object_name(
                repair
                    .source
                    .to_str()
                    .ok_or_else(|| format!("{} is not UTF-8", repair.source.display()))?,
            )?;
            let source_index = source_objects
                .iter()
                .position(|path| {
                    path.file_name()
                        .and_then(|name| name.to_str())
                        .is_some_and(|name| name.eq_ignore_ascii_case(&object_name))
                })
                .ok_or_else(|| {
                    format!("data-layout repair source object {object_name} is absent")
                })?;
            let source_object = &source_objects[source_index];
            let repaired = restore_data_declaration_order(
                &fs::read(source_object)
                    .map_err(|error| format!("cannot read {}: {error}", source_object.display()))?,
                &repair.public,
                repair.preceding_automatic_initializer.as_bytes(),
            )?;
            let destination = repaired_directory.join(&object_name);
            fs::write(&destination, repaired)
                .map_err(|error| format!("cannot write {}: {error}", destination.display()))?;
            source_objects[source_index] = destination;
        }
    }
    let mut assembler_objects = Vec::new();
    for assembler_source in &manifest.assembler_sources {
        let source = assembler_source.canonicalize().map_err(|error| {
            format!(
                "cannot resolve assembler source {}: {error}",
                assembler_source.display()
            )
        })?;
        let reusable_object = object_path(&source)?;
        let object = if reuse_objects && reusable_object.is_file() {
            reusable_object
        } else {
            PathBuf::from(assemble_turbo_asm(dosbox, &toolchain, &source)?.object_path)
        };
        assembler_objects.push(object);
    }
    let mut selected_code_offsets_by_object = BTreeMap::<String, BTreeSet<usize>>::new();
    for unit in manifest
        .source_units
        .iter()
        .filter(|unit| !unit.image_offsets.is_empty())
    {
        let object_name = unit
            .source
            .file_stem()
            .and_then(|stem| stem.to_str())
            .map(|stem| format!("{}.OBJ", stem.to_ascii_uppercase()))
            .ok_or_else(|| format!("{} has no UTF-8 file stem", unit.source.display()))?;
        selected_code_offsets_by_object
            .entry(object_name)
            .or_default()
            .extend(unit.image_offsets.iter().copied());
    }
    let cross_historical_code_segment_objects = selected_code_offsets_by_object
        .iter()
        .filter_map(|(object, offsets)| {
            let bases = offsets
                .iter()
                .filter_map(|offset| {
                    historical_code_segment_base(*offset, &inferred_historical_code_segment_bases)
                })
                .collect::<BTreeSet<_>>();
            (bases.len() > 1).then(|| object.clone())
        })
        .collect::<Vec<_>>();
    let selected_code_public_names_by_object = selected_code_offsets_by_object
        .iter()
        .map(|(object, offsets)| {
            let names = offsets
                .iter()
                .filter_map(|offset| manifest_selected_publics_by_offset.get(offset))
                .flatten()
                .cloned()
                .collect::<BTreeSet<_>>();
            (object.clone(), names)
        })
        .collect::<BTreeMap<_, _>>();

    let executable = output_directory.join("MAJIK.EXE");
    let map_file = output_directory.join("MAJIK.MAP");
    let response_file = output_directory.join("BUILD.LNK");
    let linker_log = output_directory.join("LINK.TXT");
    for stale in [&executable, &map_file, &linker_log] {
        if stale.exists() {
            fs::remove_file(stale)
                .map_err(|error| format!("cannot remove stale {}: {error}", stale.display()))?;
        }
    }

    let mut object_arguments = Vec::new();

    let mut public_owners = BTreeMap::<String, Vec<String>>::new();
    let mut source_external_owners = BTreeMap::<String, BTreeSet<String>>::new();
    let mut parsed_objects = Vec::new();
    for object_path in &source_objects {
        let object = parse_omf_object(
            &fs::read(object_path)
                .map_err(|error| format!("cannot read {}: {error}", object_path.display()))?,
        )?;
        for public in &object.publics {
            public_owners
                .entry(public.name.clone())
                .or_default()
                .push(object_path.display().to_string());
        }
        let object_name = object_path
            .file_name()
            .and_then(|name| name.to_str())
            .ok_or_else(|| format!("{} has no UTF-8 file name", object_path.display()))?
            .to_ascii_uppercase();
        for external in &object.externals {
            source_external_owners
                .entry(external.name.clone())
                .or_default()
                .insert(object_name.clone());
        }
        parsed_objects.push((object_path.clone(), object));
    }
    let duplicate_publics = public_owners
        .iter()
        .filter(|(_, owners)| owners.len() > 1)
        .filter(|(symbol, owners)| {
            if !normalize_symbols {
                return true;
            }
            owners
                .iter()
                .filter_map(|owner| {
                    Path::new(owner)
                        .file_name()
                        .and_then(|name| name.to_str())
                        .map(str::to_ascii_uppercase)
                })
                .filter(|object| {
                    selected_code_public_names_by_object
                        .get(object)
                        .is_some_and(|names| names.contains(*symbol))
                })
                .count()
                > 1
        })
        .map(|(symbol, objects)| DuplicatePublic {
            symbol: symbol.clone(),
            objects: objects.clone(),
        })
        .collect::<Vec<_>>();
    let preferred_public_owners = public_owners
        .iter()
        .filter_map(|(symbol, owners)| {
            owners
                .iter()
                .find(|owner| {
                    Path::new(owner)
                        .file_name()
                        .and_then(|name| name.to_str())
                        .map(str::to_ascii_uppercase)
                        .and_then(|object| selected_code_public_names_by_object.get(&object))
                        .is_some_and(|names| names.contains(symbol))
                })
                .or_else(|| owners.first())
                .and_then(|owner| {
                    Path::new(owner)
                        .file_name()
                        .and_then(|name| name.to_str())
                        .map(|name| (symbol.clone(), name.to_ascii_uppercase()))
                })
        })
        .collect::<BTreeMap<_, _>>();

    let selected_object_names = source_objects
        .iter()
        .filter_map(|path| path.file_name().and_then(|name| name.to_str()))
        .map(str::to_ascii_uppercase)
        .collect::<BTreeSet<_>>();
    let available_publics = public_owners.keys().cloned().collect::<BTreeSet<_>>();
    let census = normalize_symbols
        .then(|| census_manifest(manifest_path))
        .transpose()?;
    let archived_publics = census
        .as_ref()
        .map(archived_publics_by_offset)
        .transpose()?
        .unwrap_or_default();
    let ArchivedExternalEvidence {
        names: archived_externals,
        targets: archived_external_targets,
    } = census
        .as_ref()
        .map(|census| archived_external_evidence(census, &manifest.executable))
        .transpose()?
        .unwrap_or_default();
    let archived_public_targets = archived_publics.values().map(BTreeSet::len).sum();
    let FunctionAliasPlan {
        mut aliases,
        conflicts: mut external_alias_conflicts,
        publics_by_offset: code_publics_by_offset,
        selected_publics_by_offset,
    } = if normalize_symbols {
        function_alias_plan(
            &manifest,
            &selected_object_names,
            &source_external_owners,
            &available_publics,
            &archived_publics,
            &archived_externals,
            &archived_external_targets,
        )?
    } else {
        FunctionAliasPlan::default()
    };
    if normalize_symbols {
        let confirmed_historical_code_segment_bases = infer_historical_code_segment_bases(
            &manifest,
            &selected_publics_by_offset,
            &code_publics_by_offset,
        )?;
        if confirmed_historical_code_segment_bases != inferred_historical_code_segment_bases {
            return Err("compiled objects contradict manifest-inferred CODE segments".into());
        }
    }
    let (data_alias_evidence, fixup_aliases) = if normalize_symbols {
        let (data_aliases, data_fixup_aliases, data_conflicts, evidence) = data_alias_plan(
            &manifest,
            &selected_object_names,
            &parsed_objects,
            &selected_publics_by_offset,
            &aliases,
        )?;
        external_alias_conflicts.extend(data_conflicts);
        merge_alias_plans(&mut aliases, &mut external_alias_conflicts, data_aliases);
        (evidence, data_fixup_aliases)
    } else {
        (DataAliasEvidence::default(), ObjectFixupAliases::new())
    };
    let inferred_historical_data_segment_bases = data_alias_evidence
        .data_segments
        .iter()
        .flat_map(|segment| segment.base_candidates.iter())
        .map(|base| usize::from(*base) * 16)
        .collect::<BTreeSet<_>>()
        .into_iter()
        .collect::<Vec<_>>();
    if normalize_symbols {
        if inferred_historical_data_segment_bases.len()
            != inferred_historical_code_segment_bases.len()
        {
            return Err(format!(
                "inferred {} historical CODE segments but {} DATA segments",
                inferred_historical_code_segment_bases.len(),
                inferred_historical_data_segment_bases.len()
            ));
        }
        if !configured_historical_data_segment_bases.is_empty()
            && inferred_historical_data_segment_bases != configured_historical_data_segment_bases
        {
            return Err("compiled objects contradict manifest-declared DATA segments".into());
        }
    }
    // DATA grouping is emitted by Turbo C itself through the recovered -zS
    // compiler option. No OMF segment placement or overlay rewrite is used.
    let external_aliases = aliases.values().map(BTreeMap::len).sum();

    let mut normalized_externals = BTreeSet::new();
    for (path, object) in &parsed_objects {
        let object_name = path
            .file_name()
            .and_then(|name| name.to_str())
            .ok_or_else(|| format!("{} has no UTF-8 file name", path.display()))?
            .to_ascii_uppercase();
        let object_aliases = aliases.get(&object_name);
        normalized_externals.extend(object.externals.iter().map(|external| {
            object_aliases
                .and_then(|aliases| aliases.get(&external.name))
                .cloned()
                .unwrap_or_else(|| external.name.clone())
        }));
        if let Some(object_fixups) = fixup_aliases.get(&object_name) {
            normalized_externals.extend(
                object_fixups
                    .values()
                    .map(|alias| alias.target_name.clone()),
            );
        }
    }
    let source_externals_not_defined_by_source = normalized_externals
        .iter()
        .filter(|external| !public_owners.contains_key(*external))
        .cloned()
        .collect::<Vec<_>>();

    let mut stripped_publics = 0usize;
    let mut stripped_public_names = Vec::new();
    let mut retained_publics = BTreeSet::new();
    let link_objects = if normalize_symbols {
        let normalized_directory = output_directory.join("OBJ");
        fs::create_dir_all(&normalized_directory).map_err(|error| {
            format!(
                "cannot create normalized object directory {}: {error}",
                normalized_directory.display()
            )
        })?;
        let mut results = Vec::new();
        for (path, object) in &parsed_objects {
            let object_name = path
                .file_name()
                .and_then(|name| name.to_str())
                .ok_or_else(|| format!("{} has no UTF-8 file name", path.display()))?
                .to_ascii_uppercase();
            let code_segments = object
                .segments
                .iter()
                .filter(|segment| segment.class_name.eq_ignore_ascii_case("CODE"))
                .map(|segment| segment.index)
                .collect::<BTreeSet<_>>();
            let keep_publics = object
                .publics
                .iter()
                .filter(|public| {
                    code_segments.contains(&public.segment_index)
                        || (normalized_externals.contains(&public.name)
                            && preferred_public_owners.get(&public.name) == Some(&object_name))
                })
                .map(|public| public.name.clone())
                .collect::<BTreeSet<_>>();
            retained_publics.extend(keep_publics.iter().cloned());
            stripped_publics += object.publics.len() - keep_publics.len();
            stripped_public_names.extend(
                object
                    .publics
                    .iter()
                    .filter(|public| !keep_publics.contains(&public.name))
                    .map(|public| format!("{object_name}:{}", public.name)),
            );
            let destination = normalized_directory.join(&object_name);
            let empty_aliases = BTreeMap::new();
            let object_aliases = aliases.get(&object_name).unwrap_or(&empty_aliases);
            let empty_fixup_aliases = BTreeMap::new();
            let object_fixup_aliases = fixup_aliases
                .get(&object_name)
                .unwrap_or(&empty_fixup_aliases);
            let rewritten = normalize_link_object(
                &fs::read(path)
                    .map_err(|error| format!("cannot read {}: {error}", path.display()))?,
                object_aliases,
                object_fixup_aliases,
                &keep_publics,
            )?;
            fs::write(&destination, rewritten)
                .map_err(|error| format!("cannot write {}: {error}", destination.display()))?;
            parse_omf_object(&fs::read(&destination).map_err(|error| {
                format!("cannot read normalized {}: {error}", destination.display())
            })?)?;
            results.push(destination);
        }
        results
    } else {
        retained_publics.extend(public_owners.keys().cloned());
        source_objects.clone()
    };
    let mut verified_source_code_ranges = Vec::new();
    let mut opaque_code_gap_ranges = Vec::new();
    let mut compiler_segmented_code_objects = 0usize;
    let mut compiler_segmented_code_publics = 0usize;
    let mut compiler_segment_objects_blocked_by_external_relaxation = BTreeSet::new();
    let mut external_relaxation_edges = BTreeSet::new();
    let mut artificial_code_slice_objects = 0usize;
    let ordered_source_objects = if let Some(census) = &census {
        let target_publics_by_image = code_publics_by_offset
            .iter()
            .filter_map(|(offset, names)| {
                selected_publics_by_offset
                    .get(offset)
                    .and_then(|selected| selected.iter().next().cloned())
                    .or_else(|| names.iter().next().cloned())
                    .map(|name| (*offset, name))
            })
            .collect::<BTreeMap<_, _>>();
        let public_images = target_publics_by_image
            .keys()
            .flat_map(|offset| {
                code_publics_by_offset[offset]
                    .iter()
                    .cloned()
                    .map(|name| (name, *offset))
            })
            .collect::<BTreeMap<_, _>>();
        let original = fs::read(&manifest.executable)
            .map_err(|error| format!("cannot read {}: {error}", manifest.executable.display()))?;
        let image = mz_load_image(&original)?;
        let relocations = mz_relocation_offsets(&original)?;
        let slice_directory = output_directory.join("SLICE");
        fs::create_dir_all(&slice_directory)
            .map_err(|error| format!("cannot create {}: {error}", slice_directory.display()))?;
        let mut comparison_lengths = BTreeMap::new();
        for object_path in &link_objects {
            let object_name = object_path
                .file_name()
                .and_then(|name| name.to_str())
                .map(str::to_ascii_uppercase)
                .ok_or_else(|| format!("{} has no UTF-8 file name", object_path.display()))?;
            let selected_offsets = selected_code_offsets_by_object
                .get(&object_name)
                .cloned()
                .unwrap_or_default();
            let bytes = fs::read(object_path)
                .map_err(|error| format!("cannot read {}: {error}", object_path.display()))?;
            let object = parse_omf_object(&bytes)?;
            let code_segments = object
                .segments
                .iter()
                .filter(|segment| segment.class_name.eq_ignore_ascii_case("CODE"))
                .map(|segment| segment.index)
                .collect::<BTreeSet<_>>();
            let own_code_publics = object
                .publics
                .iter()
                .filter(|public| code_segments.contains(&public.segment_index))
                .map(|public| public.name.as_str())
                .collect::<BTreeSet<_>>();
            for public in object
                .publics
                .iter()
                .filter(|public| code_segments.contains(&public.segment_index))
            {
                let image_offset = public_images.get(&public.name).copied().ok_or_else(|| {
                    format!(
                        "normalized object {} has unmapped CODE public {}",
                        object_path.display(),
                        public.name
                    )
                })?;
                if !selected_offsets.contains(&image_offset) {
                    continue;
                }
                let comparison =
                    compare_public(&object, &public.name, image, image_offset, &relocations)?;
                if !comparison.relocation_aware_match {
                    return Err(format!(
                        "refusing to lay out byte-mismatched CODE public {}",
                        public.name
                    ));
                }
                let mut blocked_by_external_relaxation = false;
                for fixup in comparison.fixups.iter().filter(|fixup| {
                    fixup.location == "relaxed_far_call"
                        && fixup
                            .target_name
                            .as_deref()
                            .is_none_or(|target| !own_code_publics.contains(target))
                }) {
                    blocked_by_external_relaxation = true;
                    external_relaxation_edges.insert(ExternalRelaxationEdge {
                        object: object_name.clone(),
                        caller: public.name.clone(),
                        caller_image_offset: image_offset,
                        caller_public_offset: fixup.public_offset,
                        target: fixup.target_name.clone(),
                        target_image_offset: fixup
                            .target_name
                            .as_deref()
                            .and_then(|target| public_images.get(target).copied()),
                    });
                }
                if blocked_by_external_relaxation {
                    compiler_segment_objects_blocked_by_external_relaxation
                        .insert(object_name.clone());
                }
                comparison_lengths.insert(image_offset, comparison.bytes);
                verified_source_code_ranges.push(LinkCodeRange {
                    image_start: image_offset,
                    image_end: image_offset + comparison.bytes,
                    bytes: comparison.bytes,
                });
            }
        }
        let mut slices = Vec::new();
        let mut slice_index = 0usize;
        let mut selected_contribution_offsets = BTreeSet::new();
        for (source_index, object_path) in link_objects.iter().enumerate() {
            let object_name = object_path
                .file_name()
                .and_then(|name| name.to_str())
                .map(str::to_ascii_uppercase)
                .ok_or_else(|| format!("{} has no UTF-8 file name", object_path.display()))?;
            let selected_offsets = selected_code_offsets_by_object
                .get(&object_name)
                .cloned()
                .unwrap_or_default();
            let bytes = fs::read(object_path)
                .map_err(|error| format!("cannot read {}: {error}", object_path.display()))?;
            let object = parse_omf_object(&bytes)?;
            let code_segments = object
                .segments
                .iter()
                .filter(|segment| segment.class_name.eq_ignore_ascii_case("CODE"))
                .map(|segment| segment.index)
                .collect::<BTreeSet<_>>();
            let mut code_publics = object
                .publics
                .iter()
                .filter(|public| code_segments.contains(&public.segment_index))
                .filter_map(|public| {
                    public_images
                        .get(&public.name)
                        .copied()
                        .and_then(|image_offset| {
                            selected_offsets
                                .contains(&image_offset)
                                .then(|| Ok((image_offset, public.name.clone())))
                        })
                })
                .collect::<Result<Vec<_>, String>>()?;
            if code_publics.is_empty() {
                if !selected_offsets.is_empty() {
                    return Err(format!(
                        "normalized object {} has selected CODE offsets but no matching publics",
                        object_path.display()
                    ));
                }
                slices.push((source_image_offsets[source_index], object_path.clone()));
                continue;
            }
            code_publics.sort();
            let code_segment = (code_segments.len() == 1)
                .then(|| {
                    object
                        .segments
                        .iter()
                        .find(|segment| code_segments.contains(&segment.index))
                })
                .flatten();
            let mut publics_in_object_order = object
                .publics
                .iter()
                .filter(|public| code_segments.contains(&public.segment_index))
                .collect::<Vec<_>>();
            publics_in_object_order.sort_by_key(|public| (public.segment_index, public.offset));
            let selected_names = code_publics
                .iter()
                .map(|(_, name)| name.as_str())
                .collect::<BTreeSet<_>>();
            let one_historical_segment = code_publics
                .iter()
                .filter_map(|(offset, _)| {
                    historical_code_segment_base(*offset, &inferred_historical_code_segment_bases)
                })
                .collect::<BTreeSet<_>>();
            let compiler_segment_name = one_historical_segment
                .first()
                .map(|base| format!("C{base:05X}"));
            let source_order_matches = publics_in_object_order
                .iter()
                .map(|public| public.name.as_str())
                .eq(code_publics.iter().map(|(_, name)| name.as_str()));
            let linked_ranges_are_contiguous = code_publics.windows(2).all(|pair| {
                comparison_lengths
                    .get(&pair[0].0)
                    .is_some_and(|bytes| pair[0].0 + bytes == pair[1].0)
            });
            let compiler_segmented = code_segment.is_some_and(|segment| {
                one_historical_segment.len() == 1
                    && compiler_segment_name.as_deref() == Some(segment.name.as_str())
                    && publics_in_object_order.len() == selected_names.len()
                    && publics_in_object_order
                        .first()
                        .is_some_and(|public| public.offset == 0)
                    && publics_in_object_order
                        .last()
                        .is_some_and(|public| public.end_offset == segment.length)
                    && source_order_matches
                    && linked_ranges_are_contiguous
                    && !compiler_segment_objects_blocked_by_external_relaxation
                        .contains(&object_name)
            });
            if compiler_segmented {
                for (image_offset, _) in &code_publics {
                    if !selected_contribution_offsets.insert(*image_offset) {
                        return Err(format!(
                            "more than one selected CODE contribution starts at {image_offset:#x}"
                        ));
                    }
                }
                compiler_segmented_code_objects += 1;
                compiler_segmented_code_publics += code_publics.len();
                slices.push((code_publics[0].0, object_path.clone()));
                continue;
            }
            let data_owner = code_publics[0].1.clone();
            for (image_offset, public) in code_publics {
                if !selected_contribution_offsets.insert(image_offset) {
                    return Err(format!(
                        "more than one selected CODE contribution starts at {image_offset:#x}"
                    ));
                }
                let comparison =
                    compare_public(&object, &public, image, image_offset, &relocations)?;
                if !comparison.relocation_aware_match {
                    return Err(format!(
                        "refusing to slice byte-mismatched CODE public {public}"
                    ));
                }
                let historical_segment_name = historical_code_segment_name(
                    image_offset,
                    &inferred_historical_code_segment_bases,
                )?;
                let sliced = slice_code_public(
                    &bytes,
                    CodePublicSliceRequest {
                        object: &object,
                        public_name: &public,
                        comparison: &comparison,
                        original_code_segment_name: &historical_segment_name,
                        retain_non_code_segments: public == data_owner,
                        target_publics_by_image: &target_publics_by_image,
                        public_aliases: code_publics_by_offset
                            .get(&image_offset)
                            .ok_or("selected CODE public has no alias set")?,
                    },
                )?;
                let path = slice_directory.join(format!("S{slice_index:04}.OBJ"));
                fs::write(&path, sliced)
                    .map_err(|error| format!("cannot write {}: {error}", path.display()))?;
                slices.push((image_offset, path));
                slice_index += 1;
                artificial_code_slice_objects += 1;
            }
        }
        let mut ranges = comparison_lengths
            .iter()
            .map(|(start, bytes)| (*start, start.saturating_add(*bytes)))
            .collect::<Vec<_>>();
        ranges.sort();
        let first_game_byte = ranges
            .first()
            .map(|range| range.0)
            .ok_or("no verified game CODE ranges")?;
        let last_game_public = ranges
            .last()
            .map(|range| range.0)
            .ok_or("no verified game CODE ranges")?;
        let game_code_end = census
            .exact_ranges
            .iter()
            .filter(|range| range.image_start > last_game_public)
            .map(|range| range.image_start)
            .min()
            .ok_or("cannot find the archived-library range after game CODE")?;
        let mut cursor = first_game_byte;
        let mut gap_index = 0usize;
        for (start, end) in ranges
            .into_iter()
            .chain(std::iter::once((game_code_end, game_code_end)))
        {
            if start > cursor {
                let mut gap_start = cursor;
                while gap_start < start {
                    let gap_end = inferred_historical_code_segment_bases
                        .iter()
                        .copied()
                        .find(|base| *base > gap_start)
                        .unwrap_or(start)
                        .min(start);
                    let gap = image
                        .get(gap_start..gap_end)
                        .ok_or("opaque game-CODE gap exceeds the original image")?;
                    let path = slice_directory.join(format!("G{gap_index:04}.OBJ"));
                    let historical_segment_name = historical_code_segment_name(
                        gap_start,
                        &inferred_historical_code_segment_bases,
                    )?;
                    let object = opaque_code_gap(
                        &format!("GAP{gap_index:04}"),
                        &historical_segment_name,
                        gap,
                    )?;
                    fs::write(&path, object)
                        .map_err(|error| format!("cannot write {}: {error}", path.display()))?;
                    slices.push((gap_start, path));
                    opaque_code_gap_ranges.push(LinkCodeRange {
                        image_start: gap_start,
                        image_end: gap_end,
                        bytes: gap.len(),
                    });
                    gap_index += 1;
                    gap_start = gap_end;
                }
            }
            cursor = cursor.max(end);
        }
        slices
    } else {
        source_image_offsets
            .iter()
            .copied()
            .zip(link_objects.iter().cloned())
            .collect()
    };

    if let Some(census) = &census {
        let mut ordered_objects = materialize_archived_objects(census, &output_directory)?;
        ordered_objects.extend(ordered_source_objects);
        ordered_objects
            .sort_by(|left, right| left.0.cmp(&right.0).then_with(|| left.1.cmp(&right.1)));
        for (_, object) in ordered_objects {
            object_arguments.push(dos_path('D', &workspace, &object)?);
        }
        for object in &assembler_objects {
            object_arguments.push(dos_path('D', &workspace, object)?);
        }
    } else {
        for object in &manifest.objects {
            object_arguments.push(dos_path('C', &toolchain, object)?);
        }
        for (_, object) in ordered_source_objects {
            object_arguments.push(dos_path('D', &workspace, &object)?);
        }
        for object in &assembler_objects {
            object_arguments.push(dos_path('D', &workspace, object)?);
        }
    }
    let library_arguments = manifest
        .libraries
        .iter()
        .map(|library| dos_path('C', &toolchain, library))
        .collect::<Result<Vec<_>, _>>()?;

    // In a TLINK response file, newlines delimit the four positional fields.
    // A trailing '+' continues the current field on the next line.  Linker
    // options occupy the map-file field without naming a separate file; /m
    // then derives MAJIK.MAP from the executable path.  This is the exact
    // layout emitted by Turbo C 2.01's command-line driver.
    let response = format!(
        "{}\r\n{}\r\n/c/m/s/3\r\n{}\r\n",
        object_arguments.join("+\r\n"),
        dos_path('D', &workspace, &executable)?,
        library_arguments.join("+\r\n")
    );
    fs::write(&response_file, response)
        .map_err(|error| format!("cannot write {}: {error}", response_file.display()))?;
    let linker_command = format!(
        "C:\\TC\\TLINK.EXE @{} > {}",
        dos_path('D', &workspace, &response_file)?,
        dos_path('D', &workspace, &linker_log)?
    );
    let linker_output = if duplicate_publics.is_empty() {
        run_linker(dosbox, &toolchain, &workspace, &linker_command)?;
        fs::read_to_string(&linker_log)
            .map_err(|error| format!("linker did not create {}: {error}", linker_log.display()))?
            .replace('\r', "")
    } else {
        "Rust-side symbol census refused to invoke TLINK with duplicate publics.\n".into()
    };
    let lowered = linker_output.to_ascii_lowercase();
    let linker_reported_errors = !duplicate_publics.is_empty()
        || lowered.contains("error:")
        || lowered.contains("undefined symbol")
        || lowered.contains("unable to open file");
    let executable_exists = executable.is_file();

    verified_source_code_ranges.sort_by_key(|range| range.image_start);
    verified_source_code_ranges.dedup_by_key(|range| range.image_start);
    let verified_source_code_bytes = verified_source_code_ranges
        .iter()
        .map(|range| range.bytes)
        .sum();
    let opaque_code_gap_bytes = opaque_code_gap_ranges.iter().map(|range| range.bytes).sum();

    Ok(WholeLinkReport {
        manifest: manifest_path.display().to_string(),
        response_file: response_file.display().to_string(),
        linker_command,
        source_objects: source_objects.len(),
        public_symbols: retained_publics.len(),
        duplicate_publics,
        source_externals_not_defined_by_source,
        reused_objects: reuse_objects,
        normalized_symbols: normalize_symbols,
        archived_public_targets,
        inferred_historical_code_segment_bases,
        inferred_historical_data_segment_bases,
        data_alias_evidence,
        external_aliases,
        external_alias_conflicts,
        stripped_publics,
        stripped_public_names,
        verified_source_code_publics: verified_source_code_ranges.len(),
        verified_source_code_bytes,
        verified_source_code_ranges,
        compiler_segmented_code_objects,
        compiler_segmented_code_publics,
        compiler_segment_objects_blocked_by_external_relaxation:
            compiler_segment_objects_blocked_by_external_relaxation.len(),
        compiler_segment_objects_blocked_by_external_relaxation_names:
            compiler_segment_objects_blocked_by_external_relaxation
                .into_iter()
                .collect(),
        external_relaxation_edges: external_relaxation_edges.into_iter().collect(),
        cross_historical_code_segment_objects,
        artificial_code_slice_objects,
        opaque_code_gap_bytes,
        opaque_code_gap_ranges,
        executable: executable.display().to_string(),
        executable_exists,
        executable_bytes: executable_exists
            .then(|| executable.metadata().map(|metadata| metadata.len()))
            .transpose()
            .map_err(|error| format!("cannot inspect {}: {error}", executable.display()))?,
        executable_sha256: executable_exists.then(|| sha256(&executable)).transpose()?,
        map_file: map_file.display().to_string(),
        linker_output,
        linker_reported_errors,
        scope: "First-principles Turbo Link attempt from recovered game objects and archived libraries. A successful link is not an identity claim; compare the resulting MZ file with the original.",
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn historical_code_segment_names_follow_the_preceding_inferred_base() {
        let bases = [0x041d0, 0x074e0, 0x0af50];
        assert_eq!(
            historical_code_segment_name(0x041d3, &bases).unwrap(),
            "C041D0"
        );
        assert_eq!(
            historical_code_segment_name(0x074df, &bases).unwrap(),
            "C041D0"
        );
        assert_eq!(
            historical_code_segment_name(0x074e0, &bases).unwrap(),
            "C074E0"
        );
        assert!(historical_code_segment_name(0x041cf, &bases).is_err());
    }

    #[test]
    fn dos_linker_paths_enforce_eight_dot_three_components() {
        for component in ["HIST", "MAJIK.EXE", "A000.OBJ"] {
            assert!(is_dos_83_component(component));
        }
        for component in ["HISTORICAL", "MAJIK.TLINK.EXE", "TOOLONG99.C"] {
            assert!(!is_dos_83_component(component));
        }
    }
}
