//! Batch scoring for alternate pure-C formulations of private routines.

use crate::extract_omf_library_module;
use crate::object::{parse_omf_object, OmfObject};
use serde::{Deserialize, Serialize};
use std::fs;
use std::path::{Path, PathBuf};

#[derive(Debug, Deserialize)]
#[serde(deny_unknown_fields)]
struct Manifest {
    schema: u32,
    object: String,
    target_library: String,
    target_module: String,
    targets: Vec<Target>,
}

#[derive(Debug, Deserialize)]
#[serde(deny_unknown_fields)]
struct Target {
    name: String,
    offset: usize,
    bytes: usize,
    publics: Vec<String>,
}

#[derive(Debug, Serialize)]
pub struct VariantScore {
    pub public: String,
    pub bytes: usize,
    pub edit_distance: usize,
    pub exact: bool,
}

#[derive(Debug, Serialize)]
pub struct TargetScore {
    pub name: String,
    pub offset: usize,
    pub target_bytes: usize,
    pub best_edit_distance: usize,
    pub exact: bool,
    pub variants: Vec<VariantScore>,
}

#[derive(Debug, Serialize)]
pub struct FormulationReport {
    pub manifest: String,
    pub object: String,
    pub target_library: String,
    pub target_module: String,
    pub exact_targets: usize,
    pub total_targets: usize,
    pub all_exact: bool,
    pub targets: Vec<TargetScore>,
    pub scope: &'static str,
}

fn resolve(base: &Path, value: &str) -> PathBuf {
    let path = Path::new(value);
    if path.is_absolute() {
        path.to_owned()
    } else {
        base.join(path)
    }
}

fn decode_hex(value: &str) -> Result<Vec<u8>, String> {
    value
        .split_whitespace()
        .map(|byte| {
            u8::from_str_radix(byte, 16)
                .map_err(|_| format!("invalid hexadecimal object byte {byte:?}"))
        })
        .collect()
}

fn code_bytes(object: &OmfObject) -> Result<Vec<u8>, String> {
    let segments = object
        .segments
        .iter()
        .filter(|segment| segment.class_name.eq_ignore_ascii_case("CODE") && segment.length != 0)
        .collect::<Vec<_>>();
    if segments.len() != 1 {
        return Err(format!(
            "module {} has {} non-empty CODE segments",
            object.module_name,
            segments.len()
        ));
    }
    let segment = segments[0];
    let mut result = vec![0; segment.length as usize];
    for data in object
        .data
        .iter()
        .filter(|data| data.segment_index == segment.index)
    {
        let bytes = decode_hex(&data.bytes_hex)?;
        let start = data.offset as usize;
        let end = start
            .checked_add(bytes.len())
            .ok_or("OMF data range overflow")?;
        let destination = result
            .get_mut(start..end)
            .ok_or("OMF data range exceeds CODE segment")?;
        destination.copy_from_slice(&bytes);
    }
    Ok(result)
}

fn edit_distance(left: &[u8], right: &[u8]) -> usize {
    let mut previous = (0..=right.len()).collect::<Vec<_>>();
    let mut current = vec![0; right.len() + 1];
    for (left_index, left_byte) in left.iter().enumerate() {
        current[0] = left_index + 1;
        for (right_index, right_byte) in right.iter().enumerate() {
            current[right_index + 1] = (previous[right_index + 1] + 1)
                .min(current[right_index] + 1)
                .min(previous[right_index] + usize::from(left_byte != right_byte));
        }
        std::mem::swap(&mut previous, &mut current);
    }
    previous[right.len()]
}

pub fn score_formulations(manifest_path: &Path) -> Result<FormulationReport, String> {
    let manifest_path = manifest_path
        .canonicalize()
        .map_err(|error| format!("cannot resolve {}: {error}", manifest_path.display()))?;
    let base = manifest_path
        .parent()
        .ok_or("formulation manifest has no parent directory")?;
    let manifest_bytes = fs::read(&manifest_path)
        .map_err(|error| format!("cannot read {}: {error}", manifest_path.display()))?;
    let manifest: Manifest = serde_json::from_slice(&manifest_bytes)
        .map_err(|error| format!("cannot parse {}: {error}", manifest_path.display()))?;
    if manifest.schema != 1 {
        return Err(format!(
            "unsupported formulation manifest schema {}",
            manifest.schema
        ));
    }
    if manifest.targets.is_empty() {
        return Err("formulation manifest contains no targets".into());
    }

    let object_path = resolve(base, &manifest.object);
    let object = parse_omf_object(
        &fs::read(&object_path)
            .map_err(|error| format!("cannot read {}: {error}", object_path.display()))?,
    )?;
    let library_path = resolve(base, &manifest.target_library);
    let module = extract_omf_library_module(
        &fs::read(&library_path)
            .map_err(|error| format!("cannot read {}: {error}", library_path.display()))?,
        &manifest.target_module,
    )?;
    let target_object = parse_omf_object(&module)?;
    let target_code = code_bytes(&target_object)?;

    let targets = manifest
        .targets
        .into_iter()
        .map(|target| {
            let end = target
                .offset
                .checked_add(target.bytes)
                .ok_or("target code range overflow")?;
            let expected = target_code.get(target.offset..end).ok_or_else(|| {
                format!(
                    "target {} range {}..{} exceeds module code",
                    target.name, target.offset, end
                )
            })?;
            let mut variants = target
                .publics
                .into_iter()
                .map(|name| {
                    let public = object
                        .publics
                        .iter()
                        .find(|public| public.name == name)
                        .ok_or_else(|| format!("variant object has no {name} public"))?;
                    let bytes = decode_hex(
                        public
                            .bytes_hex
                            .as_deref()
                            .ok_or_else(|| format!("variant public {name} has no bytes"))?,
                    )?;
                    let distance = edit_distance(&bytes, expected);
                    Ok(VariantScore {
                        public: name,
                        bytes: bytes.len(),
                        edit_distance: distance,
                        exact: bytes == expected,
                    })
                })
                .collect::<Result<Vec<_>, String>>()?;
            variants.sort_by_key(|variant| (variant.edit_distance, variant.bytes));
            let best_edit_distance = variants
                .first()
                .map(|variant| variant.edit_distance)
                .ok_or_else(|| format!("target {} has no variants", target.name))?;
            Ok(TargetScore {
                name: target.name,
                offset: target.offset,
                target_bytes: target.bytes,
                best_edit_distance,
                exact: best_edit_distance == 0,
                variants,
            })
        })
        .collect::<Result<Vec<_>, String>>()?;
    let exact_targets = targets.iter().filter(|target| target.exact).count();
    let total_targets = targets.len();

    Ok(FormulationReport {
        manifest: manifest_path.display().to_string(),
        object: object_path.display().to_string(),
        target_library: library_path.display().to_string(),
        target_module: manifest.target_module,
        exact_targets,
        total_targets,
        all_exact: exact_targets == total_targets,
        targets,
        scope: "Byte edit distance from each compiled pure-C formulation public to the selected private byte range in the archived OMF module.",
    })
}

#[cfg(test)]
mod tests {
    use super::edit_distance;

    #[test]
    fn byte_edit_distance_handles_insertions_deletions_and_substitutions() {
        assert_eq!(edit_distance(b"same", b"same"), 0);
        assert_eq!(edit_distance(b"abc", b"axc"), 1);
        assert_eq!(edit_distance(b"abc", b"ab"), 1);
        assert_eq!(edit_distance(b"ab", b"abc"), 1);
    }
}
