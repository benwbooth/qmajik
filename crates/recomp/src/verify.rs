//! Manifest-driven Turbo C recompilation checks.

use crate::compiler::{compile_turbo_c_with_rewrites, object_path, AssemblyRewrite, CompileResult};
use crate::mz_load_image;
use crate::mz_relocation_offsets;
use crate::object::{compare_public, parse_omf_object, PublicComparison};
use serde::{Deserialize, Serialize};
use std::collections::HashMap;
use std::fs;
use std::path::{Path, PathBuf};

#[derive(Debug, Deserialize)]
#[serde(deny_unknown_fields)]
struct Manifest {
    schema: u32,
    source: String,
    executable: String,
    compiler_flags: Vec<String>,
    #[serde(default)]
    assembly_rewrites: Vec<AssemblyRewrite>,
    functions: Vec<FunctionManifest>,
}

#[derive(Debug, Deserialize)]
#[serde(deny_unknown_fields)]
struct FunctionManifest {
    public: String,
    image_offset: usize,
    expected_fixups: Vec<ExpectedFixup>,
}

#[derive(Debug, Deserialize)]
#[serde(deny_unknown_fields)]
struct ExpectedFixup {
    public_offset: u32,
    executable_value_le: Option<u32>,
    mz_relocation: bool,
    target_name: Option<String>,
    meaning: String,
}

#[derive(Debug, Serialize)]
pub struct FixupExpectation {
    pub public_offset: u32,
    pub meaning: String,
    pub value_matches: bool,
    pub mz_relocation_matches: bool,
    pub target_matches: bool,
}

#[derive(Debug, Serialize)]
pub struct FunctionVerification {
    #[serde(flatten)]
    pub comparison: PublicComparison,
    pub all_fixups_accounted_for: bool,
    pub expectations: Vec<FixupExpectation>,
    pub verified: bool,
}

#[derive(Debug, Serialize)]
pub struct VerificationReport {
    pub manifest: String,
    pub compiler: CompileResult,
    pub object_module: String,
    pub compiler_flags: Vec<String>,
    pub functions: Vec<FunctionVerification>,
    pub verified_functions: usize,
    pub total_functions: usize,
    pub all_verified: bool,
    pub scope: &'static str,
}

fn resolve(base: &Path, relative: &str) -> PathBuf {
    let path = Path::new(relative);
    if path.is_absolute() {
        path.to_owned()
    } else {
        base.join(path)
    }
}

fn check_expectations(
    comparison: PublicComparison,
    expected: &[ExpectedFixup],
) -> FunctionVerification {
    let actual: HashMap<_, _> = comparison
        .fixups
        .iter()
        .map(|fixup| (fixup.public_offset, fixup))
        .collect();
    let expected_offsets: std::collections::HashSet<_> = expected
        .iter()
        .map(|expectation| expectation.public_offset)
        .collect();
    let all_fixups_accounted_for = expected.len() == expected_offsets.len()
        && actual.len() == expected_offsets.len()
        && actual
            .keys()
            .all(|offset| expected_offsets.contains(offset));
    let expectations = expected
        .iter()
        .map(|expectation| {
            let actual = actual.get(&expectation.public_offset);
            FixupExpectation {
                public_offset: expectation.public_offset,
                meaning: expectation.meaning.clone(),
                value_matches: actual.is_some_and(|actual| {
                    expectation
                        .executable_value_le
                        .is_none_or(|value| value == actual.executable_value_le)
                }),
                mz_relocation_matches: actual.is_some_and(|actual| {
                    expectation.mz_relocation != actual.mz_relocation_offsets.is_empty()
                }),
                target_matches: actual.is_some_and(|actual| {
                    expectation
                        .target_name
                        .as_ref()
                        .is_none_or(|target| actual.target_name.as_ref() == Some(target))
                }),
            }
        })
        .collect::<Vec<_>>();
    let verified = comparison.relocation_aware_match
        && all_fixups_accounted_for
        && expectations.iter().all(|expectation| {
            expectation.value_matches
                && expectation.mz_relocation_matches
                && expectation.target_matches
        });
    FunctionVerification {
        comparison,
        all_fixups_accounted_for,
        expectations,
        verified,
    }
}

pub fn verify_manifest(
    dosbox: &Path,
    toolchain: &Path,
    manifest_path: &Path,
) -> Result<VerificationReport, String> {
    verify_manifest_inner(manifest_path, Some((dosbox, toolchain)))
}

/// Verify against the persistent object already produced for a recovered
/// source. This is useful when many function manifests share one historical
/// translation unit; callers must compile or link the source first.
pub fn verify_manifest_reusing_object(manifest_path: &Path) -> Result<VerificationReport, String> {
    verify_manifest_inner(manifest_path, None)
}

fn verify_manifest_inner(
    manifest_path: &Path,
    compiler_tools: Option<(&Path, &Path)>,
) -> Result<VerificationReport, String> {
    let manifest_path = manifest_path
        .canonicalize()
        .map_err(|error| format!("cannot resolve {}: {error}", manifest_path.display()))?;
    let base = manifest_path
        .parent()
        .ok_or("manifest has no parent directory")?;
    let manifest_bytes = fs::read(&manifest_path)
        .map_err(|error| format!("cannot read {}: {error}", manifest_path.display()))?;
    let manifest: Manifest = serde_json::from_slice(&manifest_bytes)
        .map_err(|error| format!("cannot parse {}: {error}", manifest_path.display()))?;
    if manifest.schema != 1 {
        return Err(format!(
            "unsupported recompilation manifest schema {}",
            manifest.schema
        ));
    }
    if manifest.functions.is_empty() {
        return Err("recompilation manifest contains no functions".into());
    }

    let source = resolve(base, &manifest.source)
        .canonicalize()
        .map_err(|error| format!("cannot resolve manifest source: {error}"))?;
    let executable_path = resolve(base, &manifest.executable);
    let compiler = if let Some((dosbox, toolchain)) = compiler_tools {
        compile_turbo_c_with_rewrites(
            dosbox,
            toolchain,
            &source,
            &manifest.compiler_flags,
            &manifest.assembly_rewrites,
        )?
    } else {
        let object_path = object_path(&source)?;
        let object_bytes = fs::read(&object_path)
            .map_err(|error| format!("cannot read {}: {error}", object_path.display()))?;
        CompileResult {
            command: "reuse persistent object (no compilation)".to_owned(),
            compiler_output: String::new(),
            assembler_output: None,
            assembly_rewrites: Vec::new(),
            object_path: object_path.display().to_string(),
            object_bytes: object_bytes.len(),
        }
    };
    let object_path = PathBuf::from(&compiler.object_path);
    let object_bytes = fs::read(&object_path)
        .map_err(|error| format!("cannot read {}: {error}", object_path.display()))?;
    let object = parse_omf_object(&object_bytes)
        .map_err(|error| format!("cannot parse {}: {error}", object_path.display()))?;
    let executable = fs::read(&executable_path)
        .map_err(|error| format!("cannot read {}: {error}", executable_path.display()))?;
    let image = mz_load_image(&executable)?;
    let relocations = mz_relocation_offsets(&executable)?;

    let functions = manifest
        .functions
        .iter()
        .map(|function| {
            compare_public(
                &object,
                &function.public,
                image,
                function.image_offset,
                &relocations,
            )
            .map(|comparison| check_expectations(comparison, &function.expected_fixups))
        })
        .collect::<Result<Vec<_>, _>>()?;
    let verified_functions = functions
        .iter()
        .filter(|function| function.verified)
        .count();
    let total_functions = functions.len();
    Ok(VerificationReport {
        manifest: manifest_path.display().to_string(),
        compiler,
        object_module: object.module_name,
        compiler_flags: manifest.compiler_flags,
        all_verified: verified_functions == total_functions,
        verified_functions,
        total_functions,
        functions,
        scope: "Exact Turbo C compiler-owned bytes after OMF fixups, TLINK same-segment far-call relaxation, and TLINK conditional-jump shortening; every linker-selected field must have a manifest expectation.",
    })
}

/// Record the executable-selected values for a manifest whose compiler-owned
/// bytes already match. This deliberately refuses to bless any byte mismatch:
/// it only automates the otherwise mechanical transcription of OMF fixups.
pub fn bless_manifest(
    dosbox: &Path,
    toolchain: &Path,
    manifest_path: &Path,
) -> Result<VerificationReport, String> {
    let report = verify_manifest(dosbox, toolchain, manifest_path)?;
    let mismatched = report
        .functions
        .iter()
        .filter(|function| !function.comparison.relocation_aware_match)
        .map(|function| function.comparison.public.as_str())
        .collect::<Vec<_>>();
    if !mismatched.is_empty() {
        return Err(format!(
            "refusing to bless compiler-byte mismatches in {}",
            mismatched.join(", ")
        ));
    }

    let manifest_path = manifest_path
        .canonicalize()
        .map_err(|error| format!("cannot resolve {}: {error}", manifest_path.display()))?;
    let manifest_bytes = fs::read(&manifest_path)
        .map_err(|error| format!("cannot read {}: {error}", manifest_path.display()))?;
    let mut manifest: serde_json::Value = serde_json::from_slice(&manifest_bytes)
        .map_err(|error| format!("cannot parse {}: {error}", manifest_path.display()))?;
    let functions = manifest["functions"]
        .as_array_mut()
        .ok_or("recompilation manifest functions is not an array")?;
    if functions.len() != report.functions.len() {
        return Err("recompilation manifest changed while it was being blessed".into());
    }

    for (function, verification) in functions.iter_mut().zip(&report.functions) {
        let expected_fixups = verification
            .comparison
            .fixups
            .iter()
            .map(|fixup| {
                let meaning = match fixup.target_name.as_deref() {
                    Some(target) => format!("linker-selected reference to {target}"),
                    None if fixup.target == "segment" && fixup.location == "base" => {
                        "module data-segment base".to_owned()
                    }
                    None if fixup.target == "segment" && fixup.location == "offset" => {
                        "linker-selected intra-module data offset".to_owned()
                    }
                    None => format!("linker-selected {} {} field", fixup.location, fixup.target),
                };
                let mut expectation = serde_json::Map::new();
                expectation.insert(
                    "public_offset".into(),
                    serde_json::Value::from(fixup.public_offset),
                );
                expectation.insert(
                    "executable_value_le".into(),
                    serde_json::Value::from(fixup.executable_value_le),
                );
                expectation.insert(
                    "mz_relocation".into(),
                    serde_json::Value::from(!fixup.mz_relocation_offsets.is_empty()),
                );
                if let Some(target_name) = &fixup.target_name {
                    expectation.insert(
                        "target_name".into(),
                        serde_json::Value::from(target_name.clone()),
                    );
                }
                expectation.insert("meaning".into(), serde_json::Value::from(meaning));
                serde_json::Value::Object(expectation)
            })
            .collect::<Vec<_>>();
        function["expected_fixups"] = serde_json::Value::Array(expected_fixups);
    }

    let mut encoded = serde_json::to_string_pretty(&manifest)
        .map_err(|error| format!("cannot encode {}: {error}", manifest_path.display()))?;
    encoded.push('\n');
    fs::write(&manifest_path, encoded)
        .map_err(|error| format!("cannot write {}: {error}", manifest_path.display()))?;
    verify_manifest(dosbox, toolchain, &manifest_path)
}

#[cfg(test)]
mod candidate_policy_tests {
    use super::Manifest;

    #[test]
    fn bgi_candidate_has_no_machine_code_escape_hatches() {
        let source = include_str!("../../../recomp/candidates/bgi.c");
        let forbidden = ["asm ", "asm\t", "__emit__", "geninterrupt"];

        for token in forbidden {
            assert!(
                !source.contains(token),
                "bgi.c must remain pure C; found forbidden token {token:?}"
            );
        }

        let manifest: Manifest =
            serde_json::from_str(include_str!("../../../recomp/candidates/bgi.json"))
                .expect("bgi.json must remain valid");
        assert!(
            manifest.assembly_rewrites.is_empty(),
            "bgi verification must not rewrite generated assembly"
        );
    }

    #[test]
    fn graph_candidate_covers_every_archived_public_without_escape_hatches() {
        let source = include_str!("../../../recomp/candidates/graph.c");
        let forbidden = ["asm ", "asm\t", "__emit__", "geninterrupt"];

        for token in forbidden {
            assert!(
                !source.contains(token),
                "graph.c must remain pure C; found forbidden token {token:?}"
            );
        }

        let map: serde_json::Value =
            serde_json::from_str(include_str!("../../../recomp/candidates/graph-map.json"))
                .expect("graph-map.json must remain valid");
        let functions = map["functions"]
            .as_array()
            .expect("graph map must contain a function array");
        assert_eq!(functions.len(), 49, "GRAPH has 49 archived publics");
        assert!(
            functions
                .iter()
                .all(|function| function["semantic_c"] == "recovered"),
            "every mapped GRAPH public must have recovered semantic C"
        );
        assert_eq!(
            map["target_archive_executable_publics_exact"], "49/49",
            "the map must preserve the independently verified archive oracle"
        );
        assert_eq!(map["native_rust_entrypoints"], "49/49");
        assert_eq!(
            map["runtime_oracle_evidence"]["generated_cases"], 29,
            "GRAPH runtime evidence must stay bounded to direct generated cases"
        );
        assert_eq!(map["runtime_oracle_evidence"]["direct_entrypoints"], 27);
        assert_eq!(
            map["runtime_oracle_evidence"]["entrypoints"]
                .as_array()
                .expect("GRAPH runtime entrypoint list")
                .len(),
            27
        );
        assert_eq!(
            map["known_abi_gaps"]
                .as_array()
                .expect("GRAPH ABI gap list")
                .len(),
            1,
            "the Turbo C flood-fill stack boundary remains explicit"
        );
        assert_eq!(
            map["known_runtime_path_gaps"]
                .as_array()
                .expect("GRAPH runtime path gap list")
                .len(),
            1,
            "unexecuted hardware-detection branches remain explicit"
        );
        assert!(
            map["runtime_oracle"]
                .as_str()
                .is_some_and(|status| status.starts_with("partial:")),
            "bounded runtime evidence must not be presented as full equivalence"
        );
    }

    #[test]
    fn bgi_overlay_helpers_are_pure_c_and_keep_status_explicit() {
        let source = include_str!("../../../recomp/candidates/ovr.c");
        let forbidden = ["asm ", "asm\t", "__emit__", "geninterrupt"];

        for token in forbidden {
            assert!(
                !source.contains(token),
                "ovr.c must remain pure C; found forbidden token {token:?}"
            );
        }

        let manifest: Manifest =
            serde_json::from_str(include_str!("../../../recomp/candidates/ovr.json"))
                .expect("ovr.json must remain valid");
        assert!(
            manifest.assembly_rewrites.is_empty(),
            "BGIOVR verification must not rewrite generated assembly"
        );

        let map: serde_json::Value =
            serde_json::from_str(include_str!("../../../recomp/candidates/bgiovr-map.json"))
                .expect("bgiovr-map.json must remain valid");
        let helpers = map["helpers"]
            .as_array()
            .expect("BGIOVR map must contain helper records");
        assert_eq!(helpers.len(), 42);
        assert_eq!(map["semantic_helpers_recovered"], 42);
        assert_eq!(map["turbo_c_recompile"]["2.01"]["object_bytes"], 11906);
        assert_eq!(map["turbo_c_recompile"]["2.00"]["object_bytes"], 11909);
        assert_eq!(map["turbo_c_recompile"]["identical"], false);
        assert_eq!(map["dispatcher_recovered"], true);
        assert_eq!(
            map["dispatcher_model"],
            "dispatch_recovered_overlay_command"
        );
        assert_eq!(map["dispatcher_commands_semantically_connected"], "46/46");
        assert_eq!(map["dispatcher_targets_semantically_connected"], "23/23");
        assert_eq!(
            map["dispatcher_runtime_oracle"],
            "bounded: all 23/23 target entry points have generated original-versus-Rust cases"
        );
        let unrecovered = map["unrecovered_dispatch_commands"]
            .as_array()
            .expect("unrecovered dispatcher command list");
        assert!(unrecovered.is_empty());
        assert_eq!(
            map["dispatcher_handler_runtime_evidence"]["generated_cases"],
            44
        );
        assert_eq!(
            map["dispatcher_handler_runtime_evidence"]["target_count"],
            23
        );
        assert_eq!(
            map["dispatcher_handler_runtime_evidence"]["exact_instruction_paths"],
            23
        );
        assert!(source.contains("dispatch_recovered_overlay_command"));
        assert_eq!(map["runtime_oracle"], "partial");
        assert_eq!(map["helpers_with_generated_runtime_oracle"], "42/42");
        assert_eq!(
            map["runtime_oracle_evidence"]["small_helpers"]["generated_cases"],
            56
        );
        assert_eq!(
            map["runtime_oracle_evidence"]["small_helpers"]["helpers"]
                .as_array()
                .expect("small helper oracle list")
                .len(),
            37
        );
        assert_eq!(
            map["runtime_oracle_evidence"]["clip_line"]["generated_cases"],
            12
        );
        assert_eq!(
            helpers
                .iter()
                .find(|helper| helper["source"] == "clip_line")
                .expect("clip_line helper record")["runtime_oracle"],
            "exact on 12 generated paths"
        );
        assert_eq!(
            map["runtime_oracle_evidence"]["clip_rectangle"]["generated_cases"],
            6
        );
        assert_eq!(
            helpers
                .iter()
                .find(|helper| helper["source"] == "clip_rectangle")
                .expect("clip_rectangle helper record")["runtime_oracle"],
            "exact on 6 generated paths"
        );
        assert_eq!(
            map["runtime_oracle_evidence"]["draw_clipped_line"]["generated_cases"],
            5
        );
        assert_eq!(
            helpers
                .iter()
                .find(|helper| helper["source"] == "draw_clipped_line")
                .expect("draw_clipped_line helper record")["runtime_oracle"],
            "exact behavior on 5 generated thin, thick, rejected, and flank-clipped paths"
        );
    }
}
