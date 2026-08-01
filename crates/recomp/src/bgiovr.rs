//! Structural recovery of the private BGIOVR dispatch module.
//!
//! BGIOVR exports one public blob, but its entry gateway indexes a table of
//! private handlers with the BGI operation number held in SI.  Exposing that
//! table turns one misleading 6,512-byte "function" into named recovery units.

use crate::extract_omf_library_module;
use crate::library::verify_library_module;
use crate::object::parse_omf_object;
use serde::Serialize;
use std::collections::BTreeSet;
use std::fs;
use std::path::Path;

const EXPECTED_MODULE: &str = "BGIOVR";
const EXPECTED_PUBLIC: &str = "__GRP_ovr";
const HEADER_BYTES: usize = 0x20;
const GATEWAY_BYTES: &[u8] = &[
    0x1e, 0x0e, 0x1f, 0x56, 0xff, 0x94, 0x13, 0x00, 0x5e, 0x1f, 0x2e, 0xff, 0x2e, 0x70, 0x00, 0x90,
];
const DISPATCH_TABLE_IN_CODE: usize = 0x13;
const DISPATCH_TABLE_END_IN_CODE: usize = 0x6f;

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct BgiDispatchEntry {
    pub command: u16,
    pub name: &'static str,
    pub table_module_offset: usize,
    pub target_code_offset: u16,
    pub target_module_offset: usize,
    pub target_image_offset: usize,
    pub alias_count: usize,
}

#[derive(Debug, Serialize)]
pub struct BgiOverlayReport {
    pub library: String,
    pub module: String,
    pub executable: String,
    pub module_image_offset: usize,
    pub module_bytes: usize,
    pub header_bytes: usize,
    pub code_bytes: usize,
    pub public: String,
    pub archive_executable_exact: bool,
    pub dispatch_entries: usize,
    pub unique_handler_targets: usize,
    pub entries: Vec<BgiDispatchEntry>,
    pub scope: &'static str,
}

fn word(bytes: &[u8], at: usize) -> Result<u16, String> {
    let pair = bytes
        .get(at..at + 2)
        .ok_or_else(|| format!("missing BGIOVR word at {at:#x}"))?;
    Ok(u16::from_le_bytes([pair[0], pair[1]]))
}

fn decode_hex(encoded: &str) -> Result<Vec<u8>, String> {
    encoded
        .split_ascii_whitespace()
        .map(|byte| {
            u8::from_str_radix(byte, 16)
                .map_err(|error| format!("invalid OMF byte {byte:?}: {error}"))
        })
        .collect()
}

fn command_name(command: u16) -> &'static str {
    match command {
        0x00 => "install_or_query_mode",
        0x02 => "initialize_or_set_mode",
        0x04 => "clear_device",
        0x06 => "post_device",
        0x08 => "move_to",
        0x0a => "line_to",
        0x0c => "line",
        0x0e => "polygon",
        0x10 => "bar_3d",
        0x12 => "bar",
        0x14 => "ellipse",
        0x16 => "sector",
        0x18 => "filled_ellipse",
        0x1a => "palette",
        0x1c => "set_all_palette",
        0x1e => "set_draw_and_fill_colour",
        0x20 => "set_fill_style",
        0x22 => "set_line_style",
        0x24 => "set_text_style",
        0x26 => "draw_text",
        0x28 => "measure_text",
        0x2a => "set_text_justify",
        0x2c => "flood_fill",
        0x2e => "get_pixel",
        0x30 => "put_pixel",
        0x32 => "query_mode_descriptor",
        0x34 => "get_image",
        0x36 => "put_image",
        0x38 => "set_viewport",
        0x3a => "query_palette",
        0x3c => "reserved_3c",
        0x3e => "reserved_3e",
        0x40 => "reserved_40",
        0x42 => "reserved_42",
        0x44 => "reserved_44",
        0x46 => "reserved_46",
        0x48 => "reserved_48",
        0x4a => "reserved_4a",
        0x4c => "reserved_4c",
        0x4e => "reserved_4e",
        0x50 => "reserved_50",
        0x52 => "reserved_52",
        0x54 => "reserved_54",
        0x56 => "reserved_56",
        0x58 => "reserved_58",
        0x5a => "reserved_5a",
        _ => "unknown",
    }
}

fn parse_dispatch(
    bytes: &[u8],
    module_image_offset: usize,
) -> Result<Vec<BgiDispatchEntry>, String> {
    if word(bytes, 0)? as usize != HEADER_BYTES {
        return Err("BGIOVR header does not point at its 0x20-byte code header".into());
    }
    let code_bytes = usize::from(word(bytes, 2)?);
    if HEADER_BYTES + code_bytes != bytes.len() {
        return Err(format!(
            "BGIOVR header says {code_bytes} code bytes, module has {} after its header",
            bytes.len() - HEADER_BYTES
        ));
    }
    if bytes.get(HEADER_BYTES..HEADER_BYTES + GATEWAY_BYTES.len()) != Some(GATEWAY_BYTES) {
        return Err("BGIOVR private dispatch gateway does not match the archived layout".into());
    }

    let table_start = HEADER_BYTES + DISPATCH_TABLE_IN_CODE;
    let table_end = HEADER_BYTES + DISPATCH_TABLE_END_IN_CODE;
    let targets = (table_start..table_end)
        .step_by(2)
        .map(|at| word(bytes, at))
        .collect::<Result<Vec<_>, _>>()?;
    let unique = targets.iter().copied().collect::<BTreeSet<_>>();

    Ok(targets
        .into_iter()
        .enumerate()
        .map(|(index, target)| {
            let command = u16::try_from(index * 2).expect("dispatch command fits in a word");
            BgiDispatchEntry {
                command,
                name: command_name(command),
                table_module_offset: table_start + index * 2,
                target_code_offset: target,
                target_module_offset: HEADER_BYTES + usize::from(target),
                target_image_offset: module_image_offset + HEADER_BYTES + usize::from(target),
                alias_count: unique
                    .iter()
                    .find(|candidate| **candidate == target)
                    .map(|_| 0)
                    .unwrap_or(0),
            }
        })
        .collect())
}

pub fn analyze_bgi_overlay(
    library_path: &Path,
    module_name: &str,
    executable_path: &Path,
    module_image_offset: usize,
) -> Result<BgiOverlayReport, String> {
    let library_bytes = fs::read(library_path)
        .map_err(|error| format!("cannot read {}: {error}", library_path.display()))?;
    let module_bytes = extract_omf_library_module(&library_bytes, module_name)?;
    let object = parse_omf_object(&module_bytes)?;
    if object.module_name != EXPECTED_MODULE || module_name != EXPECTED_MODULE {
        return Err(format!(
            "BGI overlay analysis requires module {EXPECTED_MODULE}, got {}",
            object.module_name
        ));
    }
    let public = object
        .publics
        .iter()
        .find(|public| public.name == EXPECTED_PUBLIC)
        .ok_or_else(|| format!("{EXPECTED_MODULE} has no {EXPECTED_PUBLIC} public"))?;
    let bytes = decode_hex(
        public
            .bytes_hex
            .as_deref()
            .ok_or_else(|| format!("{EXPECTED_PUBLIC} has no initialized bytes"))?,
    )?;
    let mut entries = parse_dispatch(&bytes, module_image_offset)?;
    let alias_counts = entries
        .iter()
        .map(|entry| {
            entries
                .iter()
                .filter(|candidate| candidate.target_code_offset == entry.target_code_offset)
                .count()
        })
        .collect::<Vec<_>>();
    for (entry, alias_count) in entries.iter_mut().zip(alias_counts) {
        entry.alias_count = alias_count;
    }
    let unique_handler_targets = entries
        .iter()
        .map(|entry| entry.target_code_offset)
        .collect::<BTreeSet<_>>()
        .len();
    let verification = verify_library_module(
        library_path,
        module_name,
        executable_path,
        module_image_offset,
    )?;

    Ok(BgiOverlayReport {
        library: library_path.display().to_string(),
        module: object.module_name,
        executable: executable_path.display().to_string(),
        module_image_offset,
        module_bytes: bytes.len(),
        header_bytes: HEADER_BYTES,
        code_bytes: bytes.len() - HEADER_BYTES,
        public: public.name.clone(),
        archive_executable_exact: verification.all_verified,
        dispatch_entries: entries.len(),
        unique_handler_targets,
        entries,
        scope: "Exact archived BGIOVR dispatch-table structure and module-to-executable byte identity; semantic C recovery is a separate status.",
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_the_private_dispatch_shape() {
        let mut bytes = vec![0; HEADER_BYTES + 0x80];
        bytes[0..2].copy_from_slice(&(HEADER_BYTES as u16).to_le_bytes());
        bytes[2..4].copy_from_slice(&0x80u16.to_le_bytes());
        bytes[HEADER_BYTES..HEADER_BYTES + GATEWAY_BYTES.len()].copy_from_slice(GATEWAY_BYTES);
        for (index, at) in (HEADER_BYTES + DISPATCH_TABLE_IN_CODE
            ..HEADER_BYTES + DISPATCH_TABLE_END_IN_CODE)
            .step_by(2)
            .enumerate()
        {
            bytes[at..at + 2].copy_from_slice(&(0x100 + index as u16).to_le_bytes());
        }

        let entries = parse_dispatch(&bytes, 0x2430).unwrap();
        assert_eq!(entries.len(), 46);
        assert_eq!(entries[0].command, 0);
        assert_eq!(entries[0].name, "install_or_query_mode");
        assert_eq!(entries[0].target_image_offset, 0x2430 + 0x20 + 0x100);
        assert_eq!(entries[45].command, 0x5a);
    }
}
