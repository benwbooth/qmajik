//! Mechanical evidence for the Turbo C round-trip reconstruction.
//!
//! This crate owns the formats and comparisons used to identify the original
//! DOS toolchain and, later, to compare generated Turbo C objects with
//! `MAJIK.EXE`. It does not contain decompiled game code; its output will be
//! `.c` and `.h` files consumed by the archival compiler.

use serde::Serialize;
use std::collections::HashSet;

pub mod bgiovr;
pub mod bootstrap;
pub mod census;
pub mod compiler;
pub mod decompile;
pub mod executable;
pub mod formulations;
pub mod independent;
pub mod library;
pub mod link;
pub mod object;
pub mod omf_link;
pub mod rebuild;
pub mod source;
pub mod verify;

const RUNTIME_BANNER: &[u8] = b"Turbo-C - Copyright (c) 1988 Borland Intl.";

// Record types which can occur inside an Intel OMF library module. Encountering
// another type after a MODEND means the parser has reached the library
// dictionary.
const OMF_MODULE_RECORDS: &[u8] = &[
    0x80, 0x82, 0x88, 0x8a, 0x8b, 0x8c, 0x8e, 0x90, 0x91, 0x94, 0x95, 0x96, 0x98, 0x99, 0x9a, 0x9c,
    0x9d, 0xa0, 0xa1, 0xa2, 0xa3, 0xb0, 0xb2, 0xb4, 0xb6, 0xb8, 0xbc, 0xc2, 0xc3, 0xc4, 0xc6, 0xc8,
    0xca,
];

#[derive(Clone, Debug, Eq, PartialEq)]
pub struct OmfModule {
    pub name: String,
    pub ledata: Vec<Vec<u8>>,
}

#[derive(Clone, Debug)]
pub struct Candidate {
    pub label: String,
    pub path: String,
    pub bytes: Vec<u8>,
    pub modules: Vec<OmfModule>,
}

#[derive(Debug, Serialize)]
pub struct ExecutableEvidence {
    pub path: String,
    pub load_image_bytes: usize,
    pub runtime_banner: String,
    pub runtime_banner_image_offset: Option<usize>,
    pub header_extra_hex: String,
    pub tlink_signature: Option<TlinkSignature>,
}

#[derive(Debug, Serialize)]
pub struct TlinkSignature {
    pub signature_byte: String,
    pub version: String,
}

#[derive(Debug, Serialize)]
pub struct ModuleHits {
    pub name: String,
    pub unique_hits: usize,
    pub ledata_bytes: usize,
}

#[derive(Debug, Serialize)]
pub struct CandidateScore {
    pub label: String,
    pub path: String,
    pub library_bytes: usize,
    pub modules: usize,
    pub unique_windows: usize,
    pub unique_windows_found: usize,
    pub hit_modules: Vec<ModuleHits>,
}

#[derive(Debug, Serialize)]
#[serde(tag = "status", rename_all = "snake_case")]
pub enum Conclusion {
    Inconclusive,
    StrongLibraryMatch {
        candidate: String,
        best_unique_hits: usize,
        runner_up_unique_hits: usize,
    },
}

#[derive(Debug, Serialize)]
pub struct FingerprintReport {
    pub executable: ExecutableEvidence,
    pub window_bytes: usize,
    pub candidates: Vec<CandidateScore>,
    pub conclusion: Conclusion,
    pub scope: &'static str,
}

fn word(bytes: &[u8], at: usize) -> Result<u16, String> {
    let pair = bytes
        .get(at..at + 2)
        .ok_or_else(|| format!("missing word at {at:#x}"))?;
    Ok(u16::from_le_bytes([pair[0], pair[1]]))
}

pub fn mz_load_image(exe: &[u8]) -> Result<&[u8], String> {
    if exe.len() < 0x1c || !matches!(exe.get(..2), Some(b"MZ" | b"ZM")) {
        return Err("input is not an MZ executable".into());
    }
    let last_page = usize::from(word(exe, 2)?);
    let pages = usize::from(word(exe, 4)?);
    let header_bytes = usize::from(word(exe, 8)?) * 16;
    let file_end = pages * 512 - if last_page == 0 { 0 } else { 512 - last_page };
    if header_bytes > file_end || file_end > exe.len() {
        return Err("MZ header describes an invalid load-image range".into());
    }
    Ok(&exe[header_bytes..file_end])
}

pub fn mz_relocation_offsets(exe: &[u8]) -> Result<HashSet<usize>, String> {
    if exe.len() < 0x1c || !matches!(exe.get(..2), Some(b"MZ" | b"ZM")) {
        return Err("input is not an MZ executable".into());
    }
    let count = usize::from(word(exe, 6)?);
    let table = usize::from(word(exe, 0x18)?);
    let mut offsets = HashSet::with_capacity(count);
    for index in 0..count {
        let entry = table
            .checked_add(index * 4)
            .ok_or("MZ relocation-table offset overflow")?;
        let offset = usize::from(word(exe, entry)?);
        let segment = usize::from(word(exe, entry + 2)?);
        offsets.insert(
            segment
                .checked_mul(16)
                .and_then(|base| base.checked_add(offset))
                .ok_or("MZ relocation address overflow")?,
        );
    }
    Ok(offsets)
}

pub fn executable_evidence(path: String, exe: &[u8]) -> Result<ExecutableEvidence, String> {
    let image = mz_load_image(exe)?;
    let relocation_offset = usize::from(word(exe, 0x18)?);
    let header_extra = exe
        .get(0x1c..relocation_offset)
        .ok_or("MZ relocation-table offset precedes the fixed header")?;
    let runtime_banner_image_offset = image
        .windows(RUNTIME_BANNER.len())
        .position(|window| window == RUNTIME_BANNER);
    let tlink_signature = if header_extra.len() >= 4 && header_extra[2] == 0xfb {
        let byte = header_extra[3];
        Some(TlinkSignature {
            signature_byte: format!("0x{byte:02x}"),
            version: format!("{}.{}", byte >> 4, byte & 0x0f),
        })
    } else {
        None
    };
    Ok(ExecutableEvidence {
        path,
        load_image_bytes: image.len(),
        runtime_banner: String::from_utf8_lossy(RUNTIME_BANNER).into_owned(),
        runtime_banner_image_offset,
        header_extra_hex: header_extra
            .iter()
            .map(|byte| format!("{byte:02x}"))
            .collect::<Vec<_>>()
            .join(" "),
        tlink_signature,
    })
}

fn omf_index_bytes(payload: &[u8]) -> Result<usize, String> {
    payload
        .first()
        .map(|byte| if byte & 0x80 != 0 { 2 } else { 1 })
        .ok_or_else(|| "missing OMF index".into())
}

pub fn parse_omf_library(data: &[u8]) -> Result<Vec<OmfModule>, String> {
    if data.len() < 16 || data[0] != 0xf0 {
        return Err("input is not an Intel OMF library".into());
    }
    let page_size = 3 + usize::from(word(data, 1)?);
    if page_size < 4 {
        return Err("invalid LIBHED record".into());
    }

    let mut position = page_size;
    let mut current_name: Option<String> = None;
    let mut current_ledata = Vec::new();
    let mut modules = Vec::new();

    while position + 3 <= data.len() {
        let record_type = data[position];
        let record_length = usize::from(word(data, position + 1)?);
        let Some(record_end) = position.checked_add(3 + record_length) else {
            return Err("OMF record length overflow".into());
        };
        if !OMF_MODULE_RECORDS.contains(&record_type)
            || record_length == 0
            || record_end > data.len()
        {
            break;
        }

        // OMF record length includes the final checksum byte.
        let payload = &data[position + 3..record_end - 1];
        match record_type {
            0x80 => {
                if current_name.is_some() {
                    return Err(format!("nested THEADR at {position:#x}"));
                }
                let name_length = usize::from(*payload.first().ok_or("empty THEADR")?);
                let name = payload
                    .get(1..1 + name_length)
                    .ok_or_else(|| format!("malformed THEADR at {position:#x}"))?;
                current_name = Some(String::from_utf8_lossy(name).into_owned());
                current_ledata.clear();
            }
            0xa0 | 0xa1 if current_name.is_some() => {
                let index_bytes = omf_index_bytes(payload)?;
                let offset_bytes = if record_type == 0xa1 { 4 } else { 2 };
                let data_start = index_bytes + offset_bytes;
                let contents = payload
                    .get(data_start..)
                    .ok_or_else(|| format!("malformed LEDATA at {position:#x}"))?;
                current_ledata.push(contents.to_vec());
            }
            0x8a | 0x8b if current_name.is_some() => {
                modules.push(OmfModule {
                    name: current_name.take().unwrap(),
                    ledata: std::mem::take(&mut current_ledata),
                });
                position = record_end.div_ceil(page_size) * page_size;
                continue;
            }
            _ => {}
        }
        position = record_end;
    }

    if modules.is_empty() {
        return Err("no OMF modules found".into());
    }
    Ok(modules)
}

/// Extract one standalone OMF object module from a paged Intel library.
///
/// TLIB stores each module at a library-page boundary. The returned bytes end
/// at MODEND and can therefore be passed directly to [`object::parse_omf_object`].
pub fn extract_omf_library_module(data: &[u8], requested: &str) -> Result<Vec<u8>, String> {
    if data.len() < 16 || data[0] != 0xf0 {
        return Err("input is not an Intel OMF library".into());
    }
    let page_size = 3 + usize::from(word(data, 1)?);
    if page_size < 4 {
        return Err("invalid LIBHED record".into());
    }

    let mut position = page_size;
    let mut module_start = None;
    let mut module_name = None;
    while position + 3 <= data.len() {
        let record_type = data[position];
        let record_length = usize::from(word(data, position + 1)?);
        let Some(record_end) = position.checked_add(3 + record_length) else {
            return Err("OMF record length overflow".into());
        };
        if !OMF_MODULE_RECORDS.contains(&record_type)
            || record_length == 0
            || record_end > data.len()
        {
            break;
        }
        let payload = &data[position + 3..record_end - 1];
        match record_type {
            0x80 => {
                if module_start.is_some() {
                    return Err(format!("nested THEADR at {position:#x}"));
                }
                let name_length = usize::from(*payload.first().ok_or("empty THEADR")?);
                let name = payload
                    .get(1..1 + name_length)
                    .ok_or_else(|| format!("malformed THEADR at {position:#x}"))?;
                module_start = Some(position);
                module_name = Some(String::from_utf8_lossy(name).into_owned());
            }
            0x8a | 0x8b => {
                let name = module_name
                    .take()
                    .ok_or_else(|| format!("MODEND at {position:#x} has no preceding THEADR"))?;
                let start = module_start.take().unwrap();
                if name.eq_ignore_ascii_case(requested) {
                    return Ok(data[start..record_end].to_vec());
                }
                position = record_end.div_ceil(page_size) * page_size;
                continue;
            }
            _ => {}
        }
        position = record_end;
    }
    Err(format!("OMF library has no module named {requested}"))
}

fn windows<'a>(chunks: impl IntoIterator<Item = &'a [u8]>, width: usize) -> HashSet<Vec<u8>> {
    chunks
        .into_iter()
        .flat_map(|chunk| chunk.windows(width).map(<[u8]>::to_vec))
        .collect()
}

pub fn score_candidates(
    image: &[u8],
    candidates: &[Candidate],
    width: usize,
) -> Vec<CandidateScore> {
    let image_windows = windows([image], width);
    let candidate_windows: Vec<_> = candidates
        .iter()
        .map(|candidate| {
            windows(
                candidate
                    .modules
                    .iter()
                    .flat_map(|module| module.ledata.iter().map(Vec::as_slice)),
                width,
            )
        })
        .collect();

    candidates
        .iter()
        .enumerate()
        .map(|(index, candidate)| {
            let other_windows: HashSet<_> = candidate_windows
                .iter()
                .enumerate()
                .filter(|(other_index, _)| *other_index != index)
                .flat_map(|(_, set)| set.iter().cloned())
                .collect();
            let unique: HashSet<_> = candidate_windows[index]
                .difference(&other_windows)
                .cloned()
                .collect();
            let hits: HashSet<_> = unique.intersection(&image_windows).cloned().collect();
            let mut hit_modules: Vec<_> = candidate
                .modules
                .iter()
                .filter_map(|module| {
                    let module_windows = windows(module.ledata.iter().map(Vec::as_slice), width);
                    let unique_hits = module_windows.intersection(&hits).count();
                    (unique_hits != 0).then(|| ModuleHits {
                        name: module.name.clone(),
                        unique_hits,
                        ledata_bytes: module.ledata.iter().map(Vec::len).sum(),
                    })
                })
                .collect();
            hit_modules.sort_by(|left, right| {
                right
                    .unique_hits
                    .cmp(&left.unique_hits)
                    .then_with(|| left.name.cmp(&right.name))
            });
            CandidateScore {
                label: candidate.label.clone(),
                path: candidate.path.clone(),
                library_bytes: candidate.bytes.len(),
                modules: candidate.modules.len(),
                unique_windows: unique.len(),
                unique_windows_found: hits.len(),
                hit_modules,
            }
        })
        .collect()
}

pub fn fingerprint(
    exe_path: String,
    exe: &[u8],
    candidates: &[Candidate],
    width: usize,
) -> Result<FingerprintReport, String> {
    if candidates.len() < 2 {
        return Err("at least two candidate libraries are required".into());
    }
    if width < 8 {
        return Err("window width must be at least 8 bytes".into());
    }
    let image = mz_load_image(exe)?;
    let scores = score_candidates(image, candidates, width);
    let mut ranked: Vec<_> = scores
        .iter()
        .map(|score| (score.unique_windows_found, score.label.as_str()))
        .collect();
    ranked.sort_by(|left, right| right.cmp(left));
    let conclusion = match ranked.as_slice() {
        [(best, label), (second, _), ..]
            if *best >= 100 && *best >= std::cmp::max(10, *second * 10) =>
        {
            Conclusion::StrongLibraryMatch {
                candidate: (*label).to_owned(),
                best_unique_hits: *best,
                runner_up_unique_hits: *second,
            }
        }
        _ => Conclusion::Inconclusive,
    };
    Ok(FingerprintReport {
        executable: executable_evidence(exe_path, exe)?,
        window_bytes: width,
        candidates: scores,
        conclusion,
        scope: "Identifies the linked library version. Compiler-front-end version still requires generated-code evidence.",
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn record(record_type: u8, payload: &[u8]) -> Vec<u8> {
        let length = payload.len() + 1;
        let mut bytes = vec![record_type, length as u8, (length >> 8) as u8];
        bytes.extend_from_slice(payload);
        bytes.push((0u8).wrapping_sub(bytes.iter().fold(0u8, |sum, byte| sum.wrapping_add(*byte))));
        bytes
    }

    fn library(module_name: &str, ledata: &[u8]) -> Vec<u8> {
        let mut bytes = record(0xf0, &[0; 12]);
        assert_eq!(bytes.len(), 16);
        let mut module = Vec::new();
        let mut name = vec![module_name.len() as u8];
        name.extend_from_slice(module_name.as_bytes());
        module.extend(record(0x80, &name));
        let mut contents = vec![1, 0, 0];
        contents.extend_from_slice(ledata);
        module.extend(record(0xa0, &contents));
        module.extend(record(0x8a, &[0]));
        module.resize(module.len().div_ceil(16) * 16, 0);
        bytes.extend(module);
        bytes.extend_from_slice(b"dictionary");
        bytes
    }

    #[test]
    fn parses_module_name_and_ledata() {
        let library = library("PROBE", &[1, 2, 3, 4]);
        let modules = parse_omf_library(&library).unwrap();
        assert_eq!(
            modules,
            vec![OmfModule {
                name: "PROBE".into(),
                ledata: vec![vec![1, 2, 3, 4]],
            }]
        );
        let extracted = extract_omf_library_module(&library, "probe").unwrap();
        assert_eq!(extracted[0], 0x80);
        assert!(extracted.ends_with(&record(0x8a, &[0])));
        assert!(extract_omf_library_module(&library, "MISSING").is_err());
    }

    #[test]
    fn unique_windows_select_matching_candidate() {
        let first = library("FIRST", b"abcdefghABCDEFGH");
        let second = library("SECOND", b"12345678QRSTUVWX");
        let candidates = vec![
            Candidate {
                label: "first".into(),
                path: "first.lib".into(),
                modules: parse_omf_library(&first).unwrap(),
                bytes: first,
            },
            Candidate {
                label: "second".into(),
                path: "second.lib".into(),
                modules: parse_omf_library(&second).unwrap(),
                bytes: second,
            },
        ];
        let scores = score_candidates(b"prefix12345678QRSTUVWXsuffix", &candidates, 8);
        assert_eq!(scores[0].unique_windows_found, 0);
        assert!(scores[1].unique_windows_found > 0);
        assert_eq!(scores[1].hit_modules[0].name, "SECOND");
    }

    #[test]
    fn parses_mz_relocation_image_offsets() {
        let mut exe = vec![0u8; 64];
        exe[..2].copy_from_slice(b"MZ");
        exe[2..4].copy_from_slice(&64u16.to_le_bytes());
        exe[4..6].copy_from_slice(&1u16.to_le_bytes());
        exe[6..8].copy_from_slice(&1u16.to_le_bytes());
        exe[8..10].copy_from_slice(&2u16.to_le_bytes());
        exe[0x18..0x1a].copy_from_slice(&0x1cu16.to_le_bytes());
        exe[0x1c..0x1e].copy_from_slice(&5u16.to_le_bytes());
        exe[0x1e..0x20].copy_from_slice(&1u16.to_le_bytes());

        assert_eq!(mz_load_image(&exe).unwrap().len(), 32);
        assert_eq!(mz_relocation_offsets(&exe).unwrap(), HashSet::from([21]));
    }
}
