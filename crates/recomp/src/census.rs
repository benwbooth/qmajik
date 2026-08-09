//! Whole-executable census for the Turbo C source reconstruction.
//!
//! A linked DOS executable contains both the game's object modules and whole
//! object modules selected from Borland libraries. Re-decompiling the latter
//! is unnecessary and actively obscures the real denominator: the historical
//! library object can be linked again. This scanner finds library modules by
//! comparing every initialized compiler-selected CODE byte while ignoring only
//! OMF FIXUPP locations that TLINK was required to rewrite.

use crate::object::{parse_omf_object, OmfObject};
use crate::{extract_omf_library_module, mz_load_image, parse_omf_library};
use serde::{Deserialize, Serialize};
use std::collections::{BTreeMap, BTreeSet};
use std::fs;
use std::path::{Path, PathBuf};

const MINIMUM_ANCHOR_BYTES: usize = 8;
const MAXIMUM_ANCHORS: usize = 8;

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
#[serde(rename_all = "snake_case")]
pub enum ModuleStatus {
    ExactUnique,
    ExactAmbiguous,
    NotFound,
    Unsupported,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct ModuleScan {
    pub input: String,
    pub module: String,
    pub code_segment: Option<String>,
    pub code_segment_bytes: usize,
    pub initialized_bytes: usize,
    pub compiler_selected_bytes: usize,
    pub linker_selected_bytes: usize,
    pub anchor_bytes: usize,
    pub exact_image_bases: Vec<usize>,
    pub best_mismatches: Option<usize>,
    pub status: ModuleStatus,
    pub note: Option<String>,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct ExactModuleRange {
    pub input: String,
    pub module: String,
    pub image_start: usize,
    pub image_end: usize,
    pub bytes: usize,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct FunctionClassification {
    pub entry: String,
    pub image_offset: usize,
    pub owner: String,
    pub module: Option<String>,
    pub input: Option<String>,
}

#[derive(Clone, Debug, Eq, PartialEq, Deserialize, Serialize)]
pub struct SourceUnitDeclaration {
    pub module: String,
    pub source: PathBuf,
    pub role: String,
    #[serde(default, skip_serializing_if = "std::ops::Not::not")]
    pub link_object: bool,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub compiler_flags: Vec<String>,
    #[serde(default, skip_serializing_if = "std::ops::Not::not")]
    pub compiler_flags_override_verification: bool,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub image_offsets: Vec<usize>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub data_image_offsets: Vec<usize>,
    #[serde(default, skip_serializing_if = "Option::is_none")]
    pub verification_manifest: Option<PathBuf>,
}

#[derive(Debug, Deserialize)]
struct VerificationCompilerFlags {
    #[serde(default)]
    compiler_flags: Vec<String>,
}

fn select_source_compiler_flags(
    unit_flags: &[String],
    verification_flags: &[String],
    default_flags: &[String],
    allow_verification_override: bool,
) -> Result<Vec<String>, String> {
    if !unit_flags.is_empty() {
        if !allow_verification_override
            && !verification_flags.is_empty()
            && unit_flags != verification_flags
        {
            return Err(format!(
                "source-unit compiler flags {:?} disagree with byte-verification flags {:?}",
                unit_flags, verification_flags
            ));
        }
        return Ok(unit_flags.to_vec());
    }
    if !verification_flags.is_empty() {
        return Ok(verification_flags.to_vec());
    }
    Ok(default_flags.to_vec())
}

pub fn effective_source_compiler_flags(
    unit: &SourceUnitDeclaration,
    default_flags: &[String],
    source_flag_extensions: &BTreeMap<PathBuf, Vec<String>>,
) -> Result<Vec<String>, String> {
    let verification_flags = if let Some(path) = &unit.verification_manifest {
        let manifest: VerificationCompilerFlags = serde_json::from_slice(
            &fs::read(path).map_err(|error| format!("cannot read {}: {error}", path.display()))?,
        )
        .map_err(|error| format!("cannot parse {}: {error}", path.display()))?;
        manifest.compiler_flags
    } else {
        Vec::new()
    };
    let mut flags = select_source_compiler_flags(
        &unit.compiler_flags,
        &verification_flags,
        default_flags,
        unit.compiler_flags_override_verification,
    )
    .map_err(|error| format!("{}: {error}", unit.source.display()))?;
    if let Some(extensions) = source_flag_extensions.get(&unit.source) {
        for extension in extensions {
            if !flags.contains(extension) {
                flags.push(extension.clone());
            }
        }
    }
    Ok(flags)
}

#[derive(Clone, Debug, Eq, PartialEq, Deserialize)]
pub struct ModuleBaseOverride {
    pub input: PathBuf,
    pub module: String,
    pub image_base: usize,
}

#[derive(Clone, Debug, Eq, PartialEq, Deserialize)]
pub struct NativeDataCompilerRange {
    pub image_offset: usize,
    pub bytes: usize,
    pub reason: String,
}

#[derive(Clone, Debug, Eq, PartialEq, Deserialize)]
pub struct DataDeclarationOrderRepair {
    pub source: PathBuf,
    pub public: String,
    pub preceding_automatic_initializer: String,
}

#[derive(Clone, Debug, Eq, PartialEq, Deserialize, Serialize)]
pub struct RequiredEntrypoint {
    pub entry: String,
    pub image_offset: usize,
    pub name: String,
    pub evidence: String,
}

#[derive(Clone, Debug, Eq, PartialEq, Deserialize)]
pub struct ProgramCensusManifest {
    pub schema: u32,
    pub executable: PathBuf,
    pub callgraph: PathBuf,
    pub code_image_end: usize,
    #[serde(default)]
    pub historical_data_segment_bases: Vec<usize>,
    #[serde(default)]
    pub native_data_compiler_ranges: Vec<NativeDataCompilerRange>,
    #[serde(default)]
    pub libraries: Vec<PathBuf>,
    #[serde(default)]
    pub objects: Vec<PathBuf>,
    #[serde(default)]
    pub assembler_sources: Vec<PathBuf>,
    #[serde(default)]
    pub data_declaration_order_repairs: Vec<DataDeclarationOrderRepair>,
    #[serde(default)]
    pub module_base_overrides: Vec<ModuleBaseOverride>,
    #[serde(default)]
    pub source_units: Vec<SourceUnitDeclaration>,
    #[serde(default)]
    pub source_compile_flags: Vec<String>,
    #[serde(default)]
    pub source_compile_flag_extensions: BTreeMap<PathBuf, Vec<String>>,
    #[serde(default)]
    pub required_entrypoints: Vec<RequiredEntrypoint>,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct ProgramCensusReport {
    pub executable: String,
    pub load_image_bytes: usize,
    pub callgraph: String,
    pub candidate_entries: usize,
    pub exact_library_entries: usize,
    pub source_recovery_entries: usize,
    pub declared_game_source_entries: usize,
    pub declared_byte_verified_game_entries: usize,
    pub undeclared_game_source_entries: usize,
    pub outside_code_entries: usize,
    pub code_image_end: usize,
    pub exact_library_code_bytes: usize,
    pub exact_modules: usize,
    pub ambiguous_modules: usize,
    pub scanned_modules: usize,
    pub exact_ranges: Vec<ExactModuleRange>,
    pub functions: Vec<FunctionClassification>,
    pub modules: Vec<ModuleScan>,
    pub source_units: Vec<SourceUnitDeclaration>,
    pub required_entrypoints: Vec<RequiredEntrypoint>,
    pub scope: &'static str,
}

#[derive(Debug, Deserialize)]
struct CallGraph {
    functions: Vec<CallGraphFunction>,
}

#[derive(Debug, Deserialize)]
struct CallGraphFunction {
    entry: String,
    image_offset: usize,
}

fn decode_hex(value: &str) -> Result<Vec<u8>, String> {
    value
        .split_whitespace()
        .map(|byte| {
            u8::from_str_radix(byte, 16)
                .map_err(|_| format!("invalid hexadecimal byte in OMF data: {byte}"))
        })
        .collect()
}

struct CodePattern {
    segment_name: String,
    bytes: Vec<Option<u8>>,
    initialized_bytes: usize,
    linker_selected_bytes: usize,
}

fn code_pattern(object: &OmfObject) -> Result<CodePattern, String> {
    let code = object
        .segments
        .iter()
        .filter(|segment| segment.class_name.eq_ignore_ascii_case("CODE") && segment.length != 0)
        .collect::<Vec<_>>();
    if code.len() != 1 {
        return Err(format!(
            "{} non-empty CODE segments; scanner currently requires one",
            code.len()
        ));
    }
    let code = code[0];
    let length =
        usize::try_from(code.length).map_err(|_| "CODE segment length does not fit in memory")?;
    if length == 0 || length > 1_048_576 {
        return Err(format!("unsupported CODE segment length {length}"));
    }

    let mut pattern = vec![None; length];
    for data in object
        .data
        .iter()
        .filter(|data| data.segment_index == code.index)
    {
        let bytes = decode_hex(&data.bytes_hex)?;
        let start =
            usize::try_from(data.offset).map_err(|_| "LEDATA offset does not fit in memory")?;
        let end = start
            .checked_add(bytes.len())
            .ok_or("LEDATA range overflow")?;
        let destination = pattern
            .get_mut(start..end)
            .ok_or_else(|| format!("LEDATA exceeds CODE segment at {start:#x}"))?;
        for (slot, byte) in destination.iter_mut().zip(bytes) {
            if let Some(previous) = slot {
                if *previous != byte {
                    return Err(format!("conflicting LEDATA byte at {start:#x}"));
                }
            }
            *slot = Some(byte);
        }
    }

    let initialized_bytes = pattern.iter().filter(|byte| byte.is_some()).count();
    let mut linker_selected = BTreeSet::new();
    for fixup in object
        .fixups
        .iter()
        .filter(|fixup| fixup.segment_index == code.index)
    {
        let start = usize::try_from(fixup.segment_offset)
            .map_err(|_| "FIXUPP offset does not fit in memory")?;
        for offset in start..start + usize::from(fixup.width_bytes) {
            if pattern.get(offset).is_some_and(Option::is_some) {
                linker_selected.insert(offset);
            }
        }
    }
    for offset in &linker_selected {
        pattern[*offset] = None;
    }
    Ok(CodePattern {
        segment_name: code.name.clone(),
        bytes: pattern,
        initialized_bytes,
        linker_selected_bytes: linker_selected.len(),
    })
}

fn fixed_runs(pattern: &[Option<u8>]) -> Vec<(usize, Vec<u8>)> {
    let mut runs: Vec<(usize, Vec<u8>)> = Vec::new();
    let mut start = 0;
    while start < pattern.len() {
        while start < pattern.len() && pattern[start].is_none() {
            start += 1;
        }
        let mut end = start;
        while end < pattern.len() && pattern[end].is_some() {
            end += 1;
        }
        if end > start {
            runs.push((
                start,
                pattern[start..end]
                    .iter()
                    .map(|byte| byte.unwrap())
                    .collect(),
            ));
        }
        start = end;
    }
    runs.sort_by(|left, right| {
        right
            .1
            .len()
            .cmp(&left.1.len())
            .then_with(|| left.0.cmp(&right.0))
    });
    runs
}

fn candidate_bases(image: &[u8], pattern: &[Option<u8>]) -> (usize, BTreeSet<usize>) {
    let runs = fixed_runs(pattern);
    let anchor_bytes = runs.first().map_or(0, |run| run.1.len());
    let mut candidates = BTreeSet::new();
    for (start, bytes) in runs
        .iter()
        .filter(|run| run.1.len() >= MINIMUM_ANCHOR_BYTES)
        .take(MAXIMUM_ANCHORS)
    {
        for hit in image
            .windows(bytes.len())
            .enumerate()
            .filter_map(|(offset, window)| (window == bytes).then_some(offset))
        {
            if let Some(base) = hit.checked_sub(*start) {
                if base
                    .checked_add(pattern.len())
                    .is_some_and(|end| end <= image.len())
                {
                    candidates.insert(base);
                }
            }
        }
    }
    (anchor_bytes, candidates)
}

fn mismatch_count(image: &[u8], base: usize, pattern: &[Option<u8>]) -> usize {
    pattern
        .iter()
        .enumerate()
        .filter(|(offset, expected)| expected.is_some_and(|byte| image[base + *offset] != byte))
        .count()
}

fn scan_object(
    input: &Path,
    bytes: &[u8],
    image: &[u8],
    expected_base: Option<usize>,
) -> ModuleScan {
    let input_name = input.display().to_string();
    let object = match parse_omf_object(bytes) {
        Ok(object) => object,
        Err(error) => {
            return ModuleScan {
                input: input_name,
                module: input
                    .file_name()
                    .unwrap_or_default()
                    .to_string_lossy()
                    .into_owned(),
                code_segment: None,
                code_segment_bytes: 0,
                initialized_bytes: 0,
                compiler_selected_bytes: 0,
                linker_selected_bytes: 0,
                anchor_bytes: 0,
                exact_image_bases: Vec::new(),
                best_mismatches: None,
                status: ModuleStatus::Unsupported,
                note: Some(error),
            };
        }
    };
    let module = object.module_name.clone();
    let CodePattern {
        segment_name,
        bytes: pattern,
        initialized_bytes,
        linker_selected_bytes,
    } = match code_pattern(&object) {
        Ok(pattern) => pattern,
        Err(error) => {
            return ModuleScan {
                input: input_name,
                module,
                code_segment: None,
                code_segment_bytes: 0,
                initialized_bytes: 0,
                compiler_selected_bytes: 0,
                linker_selected_bytes: 0,
                anchor_bytes: 0,
                exact_image_bases: Vec::new(),
                best_mismatches: None,
                status: ModuleStatus::Unsupported,
                note: Some(error),
            };
        }
    };
    let compiler_selected_bytes = pattern.iter().filter(|byte| byte.is_some()).count();
    let (anchor_bytes, mut candidates) = candidate_bases(image, &pattern);
    if let Some(base) = expected_base {
        candidates.clear();
        if base
            .checked_add(pattern.len())
            .is_some_and(|end| end <= image.len())
        {
            candidates.insert(base);
        }
    }
    let scored = candidates
        .into_iter()
        .map(|base| (mismatch_count(image, base, &pattern), base))
        .collect::<Vec<_>>();
    let best_mismatches = scored.iter().map(|(mismatches, _)| *mismatches).min();
    let exact_image_bases = scored
        .iter()
        .filter_map(|(mismatches, base)| (*mismatches == 0).then_some(*base))
        .collect::<Vec<_>>();
    let status = match exact_image_bases.len() {
        0 => ModuleStatus::NotFound,
        1 => ModuleStatus::ExactUnique,
        _ => ModuleStatus::ExactAmbiguous,
    };
    ModuleScan {
        input: input_name,
        module,
        code_segment: Some(segment_name),
        code_segment_bytes: pattern.len(),
        initialized_bytes,
        compiler_selected_bytes,
        linker_selected_bytes,
        anchor_bytes,
        exact_image_bases,
        best_mismatches,
        status,
        note: if expected_base.is_some() {
            Some("explicit base independently checked against all compiler-selected bytes".into())
        } else {
            (anchor_bytes < MINIMUM_ANCHOR_BYTES)
                .then(|| "no fixed run long enough to locate safely".into())
        },
    }
}

fn scan_library(
    path: &Path,
    image: &[u8],
    overrides: &BTreeMap<(String, String), usize>,
) -> Result<Vec<ModuleScan>, String> {
    let bytes =
        fs::read(path).map_err(|error| format!("cannot read {}: {error}", path.display()))?;
    let modules = parse_omf_library(&bytes)?;
    modules
        .into_iter()
        .map(|module| {
            let object = extract_omf_library_module(&bytes, &module.name)?;
            let expected_base = overrides
                .get(&(path.display().to_string(), module.name.to_ascii_uppercase()))
                .copied();
            Ok(scan_object(path, &object, image, expected_base))
        })
        .collect()
}

fn covered_bytes(ranges: &[ExactModuleRange]) -> usize {
    let mut spans = ranges
        .iter()
        .map(|range| (range.image_start, range.image_end))
        .collect::<Vec<_>>();
    spans.sort_unstable();
    let mut total = 0;
    let mut current: Option<(usize, usize)> = None;
    for (start, end) in spans {
        match current {
            None => current = Some((start, end)),
            Some((held_start, held_end)) if start <= held_end => {
                current = Some((held_start, held_end.max(end)))
            }
            Some((held_start, held_end)) => {
                total += held_end - held_start;
                current = Some((start, end));
            }
        }
    }
    if let Some((start, end)) = current {
        total += end - start;
    }
    total
}

pub struct ProgramCensusInput<'a> {
    pub executable_path: &'a Path,
    pub callgraph_path: &'a Path,
    pub libraries: &'a [PathBuf],
    pub objects: &'a [PathBuf],
    pub code_image_end: Option<usize>,
    pub module_base_overrides: &'a [ModuleBaseOverride],
    pub source_units: &'a [SourceUnitDeclaration],
    pub required_entrypoints: &'a [RequiredEntrypoint],
}

pub fn census_program(input: ProgramCensusInput<'_>) -> Result<ProgramCensusReport, String> {
    let ProgramCensusInput {
        executable_path,
        callgraph_path,
        libraries,
        objects,
        code_image_end,
        module_base_overrides,
        source_units,
        required_entrypoints,
    } = input;
    let executable = fs::read(executable_path)
        .map_err(|error| format!("cannot read {}: {error}", executable_path.display()))?;
    let image = mz_load_image(&executable)?;
    let mut callgraph: CallGraph = serde_json::from_slice(
        &fs::read(callgraph_path)
            .map_err(|error| format!("cannot read {}: {error}", callgraph_path.display()))?,
    )
    .map_err(|error| format!("cannot parse {}: {error}", callgraph_path.display()))?;

    let mut entries = callgraph
        .functions
        .iter()
        .map(|function| function.image_offset)
        .collect::<BTreeSet<_>>();
    for required in required_entrypoints {
        if entries.insert(required.image_offset) {
            callgraph.functions.push(CallGraphFunction {
                entry: required.entry.clone(),
                image_offset: required.image_offset,
            });
        }
    }
    callgraph
        .functions
        .sort_by_key(|function| function.image_offset);

    let code_image_end = code_image_end.unwrap_or(image.len());
    if code_image_end > image.len() {
        return Err(format!(
            "code image end {code_image_end:#x} exceeds load image length {:#x}",
            image.len()
        ));
    }
    for unit in source_units {
        if !unit.source.is_file() {
            return Err(format!(
                "declared source unit {} is missing: {}",
                unit.module,
                unit.source.display()
            ));
        }
    }
    let overrides = module_base_overrides
        .iter()
        .map(|entry| {
            (
                (
                    entry.input.display().to_string(),
                    entry.module.to_ascii_uppercase(),
                ),
                entry.image_base,
            )
        })
        .collect::<BTreeMap<_, _>>();

    let mut modules = Vec::new();
    for library in libraries {
        modules.extend(scan_library(library, image, &overrides)?);
    }
    for object in objects {
        let bytes = fs::read(object)
            .map_err(|error| format!("cannot read {}: {error}", object.display()))?;
        let module_name = parse_omf_object(&bytes)
            .map(|object| object.module_name.to_ascii_uppercase())
            .unwrap_or_default();
        let expected_base = overrides
            .get(&(object.display().to_string(), module_name))
            .copied();
        modules.push(scan_object(object, &bytes, image, expected_base));
    }
    modules.sort_by(|left, right| {
        left.input
            .cmp(&right.input)
            .then_with(|| left.module.cmp(&right.module))
    });

    let mut exact_ranges = modules
        .iter()
        .filter(|module| module.status == ModuleStatus::ExactUnique)
        .map(|module| {
            let image_start = module.exact_image_bases[0];
            ExactModuleRange {
                input: module.input.clone(),
                module: module.module.clone(),
                image_start,
                image_end: image_start + module.code_segment_bytes,
                bytes: module.code_segment_bytes,
            }
        })
        .collect::<Vec<_>>();
    exact_ranges.sort_by_key(|range| range.image_start);

    let mut owner_by_entry = BTreeMap::new();
    for function in &callgraph.functions {
        let owner = (function.image_offset < code_image_end)
            .then(|| {
                exact_ranges.iter().find(|range| {
                    range.image_start <= function.image_offset
                        && function.image_offset < range.image_end
                })
            })
            .flatten();
        owner_by_entry.insert(
            function.image_offset,
            owner.map(|range| (range.module.clone(), range.input.clone())),
        );
    }
    let functions = callgraph
        .functions
        .into_iter()
        .map(|function| {
            let owner = owner_by_entry.remove(&function.image_offset).flatten();
            let outside_code = function.image_offset >= code_image_end;
            FunctionClassification {
                entry: function.entry,
                image_offset: function.image_offset,
                owner: if outside_code {
                    "outside_code_image".into()
                } else if owner.is_some() {
                    "archived_library".into()
                } else {
                    "source_recovery_required".into()
                },
                module: owner.as_ref().map(|owner| owner.0.clone()),
                input: owner.map(|owner| owner.1),
            }
        })
        .collect::<Vec<_>>();
    let exact_library_entries = functions
        .iter()
        .filter(|function| function.owner == "archived_library")
        .count();
    let outside_code_entries = functions
        .iter()
        .filter(|function| function.owner == "outside_code_image")
        .count();
    let candidate_entries = functions.len();
    let source_recovery_entries = candidate_entries - exact_library_entries - outside_code_entries;
    let source_recovery_offsets = functions
        .iter()
        .filter(|function| function.owner == "source_recovery_required")
        .map(|function| function.image_offset)
        .collect::<BTreeSet<_>>();
    let mut declared_game_offsets = BTreeSet::new();
    for unit in source_units {
        for &offset in &unit.image_offsets {
            if !source_recovery_offsets.contains(&offset) {
                return Err(format!(
                    "source unit {} declares {offset:#x}, which is not a game-source census entry",
                    unit.module
                ));
            }
            if !declared_game_offsets.insert(offset) {
                return Err(format!(
                    "game-source census entry {offset:#x} is declared by more than one source unit"
                ));
            }
        }
    }
    let declared_game_source_entries = declared_game_offsets.len();
    let declared_byte_verified_game_entries = source_units
        .iter()
        .filter(|unit| unit.verification_manifest.is_some())
        .map(|unit| unit.image_offsets.len())
        .sum();

    Ok(ProgramCensusReport {
        executable: executable_path.display().to_string(),
        load_image_bytes: image.len(),
        callgraph: callgraph_path.display().to_string(),
        candidate_entries,
        exact_library_entries,
        source_recovery_entries,
        declared_game_source_entries,
        declared_byte_verified_game_entries,
        undeclared_game_source_entries: source_recovery_entries - declared_game_source_entries,
        outside_code_entries,
        code_image_end,
        exact_library_code_bytes: covered_bytes(&exact_ranges),
        exact_modules: exact_ranges.len(),
        ambiguous_modules: modules
            .iter()
            .filter(|module| module.status == ModuleStatus::ExactAmbiguous)
            .count(),
        scanned_modules: modules.len(),
        exact_ranges,
        functions,
        modules,
        source_units: source_units.to_vec(),
        required_entrypoints: required_entrypoints.to_vec(),
        scope: "Candidate call-graph entries classified only when every initialized compiler-selected CODE byte of one archived OMF module matches at one unique executable base. Entries at or beyond the manifest's code-image boundary are excluded. Unclassified code entries still include game code, unscanned libraries, alignment/thunk entries, and unresolved shared entries.",
    })
}

pub fn census_manifest(path: &Path) -> Result<ProgramCensusReport, String> {
    let manifest: ProgramCensusManifest = serde_json::from_slice(
        &fs::read(path).map_err(|error| format!("cannot read {}: {error}", path.display()))?,
    )
    .map_err(|error| format!("cannot parse {}: {error}", path.display()))?;
    if manifest.schema != 1 {
        return Err(format!(
            "unsupported program census schema {}; expected 1",
            manifest.schema
        ));
    }
    census_program(ProgramCensusInput {
        executable_path: &manifest.executable,
        callgraph_path: &manifest.callgraph,
        libraries: &manifest.libraries,
        objects: &manifest.objects,
        code_image_end: Some(manifest.code_image_end),
        module_base_overrides: &manifest.module_base_overrides,
        source_units: &manifest.source_units,
        required_entrypoints: &manifest.required_entrypoints,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn fixed_runs_are_longest_first() {
        let pattern = [Some(1), Some(2), None, Some(3), Some(4), Some(5), None];
        assert_eq!(
            fixed_runs(&pattern),
            vec![(3, vec![3, 4, 5]), (0, vec![1, 2])]
        );
    }

    #[test]
    fn candidate_base_accounts_for_anchor_offset() {
        let mut pattern = vec![None; 12];
        for (slot, byte) in pattern[3..11].iter_mut().zip(10..18) {
            *slot = Some(byte);
        }
        let image = [0, 0, 0, 0, 10, 11, 12, 13, 14, 15, 16, 17, 0];
        let (_, bases) = candidate_bases(&image, &pattern);
        assert_eq!(bases, BTreeSet::from([1]));
    }

    #[test]
    fn covered_ranges_are_merged() {
        let range = |start, end| ExactModuleRange {
            input: String::new(),
            module: String::new(),
            image_start: start,
            image_end: end,
            bytes: end - start,
        };
        assert_eq!(
            covered_bytes(&[range(10, 20), range(15, 30), range(40, 45)]),
            25
        );
    }

    #[test]
    fn verification_flags_override_program_defaults() {
        let defaults = vec!["-mh".into(), "-O".into(), "-Z".into()];
        let verified = vec!["-mh".into(), "-O".into(), "-Z".into(), "-k".into()];
        assert_eq!(
            select_source_compiler_flags(&[], &verified, &defaults, false).unwrap(),
            verified
        );
    }

    #[test]
    fn conflicting_explicit_and_verification_flags_are_rejected() {
        let explicit = vec!["-mh".into(), "-O".into()];
        let verified = vec!["-mh".into(), "-O".into(), "-k".into()];
        let error = select_source_compiler_flags(&explicit, &verified, &[], false).unwrap_err();
        assert!(error.contains("disagree"));
    }

    #[test]
    fn historical_translation_unit_flags_can_override_formulation_flags() {
        let explicit = vec!["-mh".into(), "-O".into(), "-Z".into(), "-k".into()];
        let verified = vec!["-mh".into(), "-O".into(), "-Z".into()];
        assert_eq!(
            select_source_compiler_flags(&explicit, &verified, &[], true).unwrap(),
            explicit
        );
    }
}
