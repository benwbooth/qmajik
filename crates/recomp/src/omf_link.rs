//! Link-only OMF symbol normalization.
//!
//! The recovered function slices intentionally use descriptive external names.
//! Many names refer to the same executable address, and standalone verification
//! also exports data labels that no other object consumes.  Neither affects code
//! bytes, but both can overflow Turbo Link 2.0's symbol table.  This module
//! canonicalizes EXTDEF and PUBDEF names and removes unreferenced non-CODE
//! PUBDEF entries.
//! When one recovered aggregate declaration names several original globals,
//! it can also retarget individual FIXUPP records without changing LEDATA.

use crate::object::{parse_omf_object, OmfFixup, OmfObject, PublicComparison};
use std::collections::{BTreeMap, BTreeSet};

#[derive(Clone, Debug, Eq, PartialEq)]
pub struct FixupAlias {
    pub target_name: String,
}

struct Reader<'a> {
    bytes: &'a [u8],
    position: usize,
}

impl<'a> Reader<'a> {
    fn new(bytes: &'a [u8]) -> Self {
        Self { bytes, position: 0 }
    }

    fn byte(&mut self) -> Result<u8, String> {
        let value = self
            .bytes
            .get(self.position)
            .copied()
            .ok_or("truncated OMF field")?;
        self.position += 1;
        Ok(value)
    }

    fn index(&mut self) -> Result<u16, String> {
        let first = self.byte()?;
        if first & 0x80 == 0 {
            Ok(u16::from(first))
        } else {
            Ok((u16::from(first & 0x7f) << 8) | u16::from(self.byte()?))
        }
    }

    fn name(&mut self) -> Result<String, String> {
        let length = usize::from(self.byte()?);
        let end = self
            .position
            .checked_add(length)
            .ok_or("OMF name overflow")?;
        let value = self
            .bytes
            .get(self.position..end)
            .ok_or("truncated OMF name")?;
        self.position = end;
        Ok(String::from_utf8_lossy(value).into_owned())
    }

    fn take(&mut self, bytes: usize) -> Result<&'a [u8], String> {
        let end = self
            .position
            .checked_add(bytes)
            .ok_or("OMF field overflow")?;
        let value = self
            .bytes
            .get(self.position..end)
            .ok_or("truncated OMF field")?;
        self.position = end;
        Ok(value)
    }

    fn remaining(&self) -> usize {
        self.bytes.len().saturating_sub(self.position)
    }
}

fn push_index(output: &mut Vec<u8>, value: u16) {
    if value < 0x80 {
        output.push(value as u8);
    } else {
        output.push(0x80 | ((value >> 8) as u8));
        output.push(value as u8);
    }
}

fn push_name(output: &mut Vec<u8>, value: &str) -> Result<(), String> {
    let bytes = value.as_bytes();
    let length =
        u8::try_from(bytes.len()).map_err(|_| format!("OMF symbol name is too long: {value:?}"))?;
    output.push(length);
    output.extend_from_slice(bytes);
    Ok(())
}

fn record(record_type: u8, payload: &[u8]) -> Result<Vec<u8>, String> {
    let record_length =
        u16::try_from(payload.len() + 1).map_err(|_| "rewritten OMF record is too large")?;
    let mut result = Vec::with_capacity(payload.len() + 4);
    result.push(record_type);
    result.extend_from_slice(&record_length.to_le_bytes());
    result.extend_from_slice(payload);
    let sum = result.iter().fold(0u8, |sum, byte| sum.wrapping_add(*byte));
    result.push(0u8.wrapping_sub(sum));
    Ok(result)
}

fn rewrite_extdef(payload: &[u8], aliases: &BTreeMap<String, String>) -> Result<Vec<u8>, String> {
    let mut reader = Reader::new(payload);
    let mut result = Vec::new();
    while reader.remaining() != 0 {
        let name = reader.name()?;
        let type_index = reader.index()?;
        push_name(
            &mut result,
            aliases.get(&name).map_or(name.as_str(), String::as_str),
        )?;
        push_index(&mut result, type_index);
    }
    Ok(result)
}

fn datum(reader: &mut Reader<'_>, method: u8) -> Result<u16, String> {
    if method == 3 {
        let bytes = reader.take(2)?;
        Ok(u16::from_le_bytes([bytes[0], bytes[1]]))
    } else {
        reader.index()
    }
}

fn push_datum(output: &mut Vec<u8>, method: u8, value: u16) {
    if method == 3 {
        output.extend_from_slice(&value.to_le_bytes());
    } else {
        push_index(output, value);
    }
}

fn ledata_location(record_type: u8, payload: &[u8]) -> Result<(u16, u32), String> {
    let mut reader = Reader::new(payload);
    let segment = reader.index()?;
    let bytes = reader.take(if record_type == 0xa1 { 4 } else { 2 })?;
    let offset = bytes.iter().enumerate().fold(0u32, |value, (shift, byte)| {
        value | (u32::from(*byte) << (shift * 8))
    });
    Ok((segment, offset))
}

fn decoded_hex_bytes(bytes: &str) -> Result<Vec<u8>, String> {
    bytes
        .split_ascii_whitespace()
        .map(|byte| {
            u8::from_str_radix(byte, 16)
                .map_err(|error| format!("invalid object byte {byte:?}: {error}"))
        })
        .collect()
}

fn moved_tail_offset(offset: u32, public_offset: u32, initializer_offset: u32, bytes: u32) -> u32 {
    if offset < public_offset || offset >= initializer_offset.saturating_add(bytes) {
        offset
    } else if offset >= initializer_offset {
        public_offset + (offset - initializer_offset)
    } else {
        offset + bytes
    }
}

fn rewrite_moved_pubdef(
    record_type: u8,
    payload: &[u8],
    target_segment: u16,
    public_offset: u32,
    initializer_offset: u32,
    initializer_bytes: u32,
) -> Result<Vec<u8>, String> {
    let mut reader = Reader::new(payload);
    let group = reader.index()?;
    let segment = reader.index()?;
    let frame = if group == 0 && segment == 0 {
        Some(reader.take(2)?.to_vec())
    } else {
        None
    };
    let offset_bytes = if record_type == 0x91 { 4 } else { 2 };
    let mut entries = Vec::new();
    while reader.remaining() != 0 {
        let name = reader.name()?;
        let bytes = reader.take(offset_bytes)?;
        let mut offset = bytes.iter().enumerate().fold(0u32, |value, (shift, byte)| {
            value | (u32::from(*byte) << (shift * 8))
        });
        let type_index = reader.index()?;
        if segment == target_segment {
            offset =
                moved_tail_offset(offset, public_offset, initializer_offset, initializer_bytes);
        }
        entries.push((name, offset, type_index));
    }

    let mut result = Vec::new();
    push_index(&mut result, group);
    push_index(&mut result, segment);
    if let Some(frame) = frame {
        result.extend(frame);
    }
    for (name, offset, type_index) in entries {
        push_name(&mut result, &name)?;
        if offset_bytes == 4 {
            result.extend_from_slice(&offset.to_le_bytes());
        } else {
            result.extend_from_slice(
                &u16::try_from(offset)
                    .map_err(|_| "moved OMF public exceeds a 16-bit segment")?
                    .to_le_bytes(),
            );
        }
        push_index(&mut result, type_index);
    }
    Ok(result)
}

/// Restore the declaration order of a Turbo C automatic-array initializer and
/// a later semantic data object without exposing byte offsets in recovered C.
///
/// Defining a large semantic object before its first use lets Turbo C compile
/// ordinary same-segment field accesses.  An initialized automatic array in an
/// earlier function is nevertheless emitted after that definition.  The
/// original declaration order was the reverse.  This link-only operation
/// identifies both objects by a public symbol and the initializer's literal,
/// rotates the intervening initialized data, and carries every OMF
/// target/public along.
pub fn restore_data_declaration_order(
    input: &[u8],
    public_name: &str,
    preceding_initializer: &[u8],
) -> Result<Vec<u8>, String> {
    if preceding_initializer.is_empty() {
        return Err("data declaration-order initializer must not be empty".into());
    }
    let object = parse_omf_object(input)?;
    let public = object
        .publics
        .iter()
        .find(|public| public.name == public_name)
        .ok_or_else(|| format!("OMF object has no data public {public_name}"))?;
    let segment = object
        .segments
        .iter()
        .find(|segment| segment.index == public.segment_index)
        .ok_or_else(|| format!("public {public_name} has no segment"))?;
    if segment.class_name.eq_ignore_ascii_case("CODE") {
        return Err(format!("public {public_name} is not data"));
    }
    let segment_len = usize::try_from(segment.length)
        .map_err(|_| format!("segment {} is too large", segment.name))?;
    let initializer_len = preceding_initializer.len();
    let public_offset = usize::try_from(public.offset)
        .map_err(|_| format!("public {public_name} offset is too large"))?;
    let mut segments = object
        .segments
        .iter()
        .map(|segment| {
            usize::try_from(segment.length)
                .map(|length| (segment.index, vec![0u8; length]))
                .map_err(|_| format!("segment {} is too large", segment.name))
        })
        .collect::<Result<BTreeMap<_, _>, _>>()?;
    for data in &object.data {
        let bytes = decoded_hex_bytes(&data.bytes_hex)?;
        let start = usize::try_from(data.offset).map_err(|_| "OMF data offset is too large")?;
        let end = start
            .checked_add(bytes.len())
            .ok_or("OMF data range overflow")?;
        let target = segments
            .get_mut(&data.segment_index)
            .ok_or("OMF data references a missing segment")?;
        target
            .get_mut(start..end)
            .ok_or("OMF data exceeds its segment")?
            .copy_from_slice(&bytes);
    }
    if initializer_len > segment_len {
        return Err("initializer is larger than its data segment".into());
    }
    let target_data = segments
        .get(&public.segment_index)
        .ok_or("data public segment was not materialized")?;
    let initializer_offsets = target_data
        .windows(initializer_len)
        .enumerate()
        .filter_map(|(offset, bytes)| {
            (offset >= public_offset && bytes == preceding_initializer).then_some(offset)
        })
        .collect::<Vec<_>>();
    if initializer_offsets.len() != 1 {
        return Err(format!(
            "expected one following initializer for {public_name}, found {}",
            initializer_offsets.len()
        ));
    }
    let initializer_offset = initializer_offsets[0];
    if public_offset >= initializer_offset {
        return Err(format!(
            "public {public_name} does not precede the following initializer"
        ));
    }
    let public_offset_u32 = public.offset;
    let initializer_offset_u32 =
        u32::try_from(initializer_offset).map_err(|_| "initializer offset is too large")?;
    let initializer_len_u32 =
        u32::try_from(initializer_len).map_err(|_| "initializer is too large")?;
    let initializer_end = initializer_offset + initializer_len;

    for fixup in &object.fixups {
        if fixup.segment_index == public.segment_index
            && usize::try_from(fixup.segment_offset)
                .is_ok_and(|offset| offset >= public_offset && offset < initializer_end)
        {
            return Err(format!(
                "cannot move data containing a fixup at {}:{:#x}",
                fixup.segment_index, fixup.segment_offset
            ));
        }
        if fixup.target != "segment"
            || fixup.target_datum != Some(public.segment_index)
            || !matches!(fixup.location.as_str(), "offset" | "pointer")
        {
            continue;
        }
        if fixup.target_displacement.is_some() {
            return Err(format!(
                "cannot move explicit OMF target displacement at {}:{:#x}",
                fixup.segment_index, fixup.segment_offset
            ));
        }
        let location =
            usize::try_from(fixup.segment_offset).map_err(|_| "OMF fixup location is too large")?;
        let owner = segments
            .get_mut(&fixup.segment_index)
            .ok_or("OMF fixup references a missing segment")?;
        let bytes = owner
            .get_mut(location..location + 2)
            .ok_or("OMF fixup exceeds its segment")?;
        let raw = u32::from(u16::from_le_bytes([bytes[0], bytes[1]]));
        let moved = moved_tail_offset(
            raw,
            public_offset_u32,
            initializer_offset_u32,
            initializer_len_u32,
        );
        if moved != raw {
            bytes.copy_from_slice(
                &u16::try_from(moved)
                    .map_err(|_| "moved OMF target exceeds a 16-bit segment")?
                    .to_le_bytes(),
            );
        }
    }
    segments
        .get_mut(&public.segment_index)
        .ok_or("data public segment was not materialized")?[public_offset..initializer_end]
        .rotate_right(initializer_len);

    let mut position = 0usize;
    let mut output = Vec::with_capacity(input.len());
    while position < input.len() {
        let header = input
            .get(position..position + 3)
            .ok_or("truncated OMF record header")?;
        let record_type = header[0];
        let record_length = usize::from(u16::from_le_bytes([header[1], header[2]]));
        let end = position
            .checked_add(3 + record_length)
            .ok_or("OMF record length overflow")?;
        let bytes = input
            .get(position..end)
            .ok_or_else(|| format!("truncated OMF record at {position:#x}"))?;
        let payload = &bytes[3..bytes.len() - 1];
        match record_type {
            0x90 | 0x91 => output.extend(record(
                record_type,
                &rewrite_moved_pubdef(
                    record_type,
                    payload,
                    public.segment_index,
                    public_offset_u32,
                    initializer_offset_u32,
                    initializer_len_u32,
                )?,
            )?),
            0xa0 | 0xa1 => {
                let (segment_index, offset) = ledata_location(record_type, payload)?;
                let mut reader = Reader::new(payload);
                let _ = reader.index()?;
                let _ = reader.take(if record_type == 0xa1 { 4 } else { 2 })?;
                let prefix_len = reader.position;
                let data_len = payload.len() - prefix_len;
                let start = usize::try_from(offset).map_err(|_| "OMF data offset is too large")?;
                let end = start
                    .checked_add(data_len)
                    .ok_or("OMF data range overflow")?;
                let rewritten = segments
                    .get(&segment_index)
                    .and_then(|segment| segment.get(start..end))
                    .ok_or("OMF data exceeds its segment")?;
                let mut new_payload = payload[..prefix_len].to_vec();
                new_payload.extend_from_slice(rewritten);
                output.extend(record(record_type, &new_payload)?);
            }
            _ => output.extend_from_slice(bytes),
        }
        position = end;
    }
    parse_omf_object(&output)?;
    Ok(output)
}

fn rewrite_fixupp(
    payload: &[u8],
    data_segment: u16,
    data_offset: u32,
    fixup_aliases: &BTreeMap<(u16, u32), FixupAlias>,
    target_indices: &BTreeMap<String, u16>,
) -> Result<Vec<u8>, String> {
    let mut reader = Reader::new(payload);
    let mut result = Vec::with_capacity(payload.len());
    while reader.remaining() != 0 {
        let start = reader.position;
        let first = reader.byte()?;
        if first & 0x80 == 0 {
            let is_frame = first & 0x40 != 0;
            let method = (first >> 2) & 0x07;
            if (!is_frame || method <= 3) && method <= 6 {
                let _ = datum(&mut reader, method)?;
            } else if method > 6 {
                return Err(format!("invalid OMF thread method {method}"));
            }
            result.extend_from_slice(&payload[start..reader.position]);
            continue;
        }

        let second = reader.byte()?;
        let data_record_offset = (u16::from(first & 0x03) << 8) | u16::from(second);
        let fix_dat = reader.byte()?;
        let frame_thread = fix_dat & 0x80 != 0;
        let frame_code = (fix_dat >> 4) & 0x07;
        let target_thread = fix_dat & 0x08 != 0;
        let secondary_target = fix_dat & 0x04 != 0;
        let target_code = fix_dat & 0x03;
        let frame_datum = if frame_thread || frame_code >= 4 {
            None
        } else {
            Some(datum(&mut reader, frame_code)?)
        };
        let target_datum = if target_thread {
            None
        } else {
            Some(datum(&mut reader, target_code)?)
        };
        let displacement = if secondary_target {
            None
        } else {
            Some(datum(&mut reader, 3)?)
        };
        let segment_offset = data_offset
            .checked_add(u32::from(data_record_offset))
            .ok_or("OMF FIXUPP offset overflow")?;
        let alias = fixup_aliases.get(&(data_segment, segment_offset));
        if alias.is_some() && (target_thread || target_code != 2) {
            return Err(format!(
                "fixup alias at {data_segment}:{segment_offset:#x} does not target an explicit external"
            ));
        }

        result.extend_from_slice(&[first, second, fix_dat]);
        if let Some(value) = frame_datum {
            push_datum(&mut result, frame_code, value);
        }
        if !target_thread {
            let target = if let Some(alias) = alias {
                *target_indices.get(&alias.target_name).ok_or_else(|| {
                    format!("no EXTDEF index for fixup alias {}", alias.target_name)
                })?
            } else {
                target_datum.expect("explicit target has a datum")
            };
            push_datum(&mut result, target_code, target);
        }
        if let Some(value) = displacement {
            result.extend_from_slice(&value.to_le_bytes());
        }
    }
    Ok(result)
}

fn rewrite_pubdef(
    record_type: u8,
    payload: &[u8],
    keep_publics: &BTreeSet<String>,
    aliases: &BTreeMap<String, String>,
) -> Result<Option<Vec<u8>>, String> {
    let mut reader = Reader::new(payload);
    let group = reader.index()?;
    let segment = reader.index()?;
    let frame = if group == 0 && segment == 0 {
        Some(reader.take(2)?.to_vec())
    } else {
        None
    };
    let offset_bytes = if record_type == 0x91 { 4 } else { 2 };
    let mut entries = Vec::new();
    while reader.remaining() != 0 {
        let name = reader.name()?;
        let offset = reader.take(offset_bytes)?.to_vec();
        let type_index = reader.index()?;
        if keep_publics.contains(&name) {
            entries.push((
                aliases.get(&name).cloned().unwrap_or(name),
                offset,
                type_index,
            ));
        }
    }
    if entries.is_empty() {
        return Ok(None);
    }
    let mut result = Vec::new();
    push_index(&mut result, group);
    push_index(&mut result, segment);
    if let Some(frame) = frame {
        result.extend_from_slice(&frame);
    }
    for (name, offset, type_index) in entries {
        push_name(&mut result, &name)?;
        result.extend_from_slice(&offset);
        push_index(&mut result, type_index);
    }
    Ok(Some(result))
}

pub fn normalize_link_object(
    input: &[u8],
    aliases: &BTreeMap<String, String>,
    fixup_aliases: &BTreeMap<(u16, u32), FixupAlias>,
    keep_publics: &BTreeSet<String>,
) -> Result<Vec<u8>, String> {
    let mut external_names = Vec::new();
    let mut last_extdef = None;
    let mut scan = 0usize;
    while scan < input.len() {
        let header = input
            .get(scan..scan + 3)
            .ok_or("truncated OMF record header")?;
        let record_type = header[0];
        let record_length = usize::from(u16::from_le_bytes([header[1], header[2]]));
        let end = scan
            .checked_add(3 + record_length)
            .ok_or("OMF record length overflow")?;
        let bytes = input
            .get(scan..end)
            .ok_or_else(|| format!("truncated OMF record at {scan:#x}"))?;
        if record_type == 0x8c {
            last_extdef = Some(scan);
            let mut reader = Reader::new(&bytes[3..bytes.len() - 1]);
            while reader.remaining() != 0 {
                let name = reader.name()?;
                let _ = reader.index()?;
                external_names.push(aliases.get(&name).cloned().unwrap_or(name));
            }
        }
        scan = end;
    }
    let mut target_indices = BTreeMap::new();
    for (index, name) in external_names.iter().enumerate() {
        target_indices
            .entry(name.clone())
            .or_insert(u16::try_from(index + 1).map_err(|_| "too many OMF externals")?);
    }
    let mut extra_extdefs = Vec::new();
    for name in fixup_aliases
        .values()
        .map(|alias| alias.target_name.clone())
        .collect::<BTreeSet<_>>()
    {
        if !target_indices.contains_key(&name) {
            let index =
                u16::try_from(external_names.len() + 1).map_err(|_| "too many OMF externals")?;
            external_names.push(name.clone());
            target_indices.insert(name.clone(), index);
            push_name(&mut extra_extdefs, &name)?;
            push_index(&mut extra_extdefs, 0);
        }
    }
    if !extra_extdefs.is_empty() && last_extdef.is_none() {
        return Err("cannot append fixup aliases to an object without EXTDEF records".into());
    }

    let mut position = 0usize;
    let mut output = Vec::with_capacity(input.len());
    let mut preceding_data = None;
    while position < input.len() {
        let header = input
            .get(position..position + 3)
            .ok_or("truncated OMF record header")?;
        let record_type = header[0];
        let record_length = usize::from(u16::from_le_bytes([header[1], header[2]]));
        if record_length == 0 {
            return Err(format!("zero-length OMF record at {position:#x}"));
        }
        let end = position
            .checked_add(3 + record_length)
            .ok_or("OMF record length overflow")?;
        let bytes = input
            .get(position..end)
            .ok_or_else(|| format!("truncated OMF record at {position:#x}"))?;
        if bytes.iter().fold(0u8, |sum, byte| sum.wrapping_add(*byte)) != 0 {
            return Err(format!("bad OMF checksum at {position:#x}"));
        }
        let payload = &bytes[3..bytes.len() - 1];
        match record_type {
            0x8c => {
                output.extend(record(record_type, &rewrite_extdef(payload, aliases)?)?);
                if last_extdef == Some(position) && !extra_extdefs.is_empty() {
                    output.extend(record(0x8c, &extra_extdefs)?);
                }
            }
            0x90 | 0x91 => {
                if let Some(payload) = rewrite_pubdef(record_type, payload, keep_publics, aliases)?
                {
                    output.extend(record(record_type, &payload)?);
                }
            }
            0xa0 | 0xa1 => {
                preceding_data = Some(ledata_location(record_type, payload)?);
                output.extend_from_slice(bytes);
            }
            0x9c => {
                let (data_segment, data_offset) =
                    preceding_data.ok_or("FIXUPP record has no preceding LEDATA record")?;
                output.extend(record(
                    record_type,
                    &rewrite_fixupp(
                        payload,
                        data_segment,
                        data_offset,
                        fixup_aliases,
                        &target_indices,
                    )?,
                )?);
            }
            _ => output.extend_from_slice(bytes),
        }
        position = end;
    }
    Ok(output)
}

fn location_code(location: &str) -> Result<u8, String> {
    match location {
        "low_byte" => Ok(0),
        "offset" => Ok(1),
        "base" => Ok(2),
        "pointer" => Ok(3),
        "high_byte" => Ok(4),
        "loader_resolved_offset" => Ok(5),
        _ => Err(format!("unsupported OMF fixup location {location:?}")),
    }
}

fn target_code(target: &str) -> Result<u8, String> {
    match target {
        "segment" => Ok(0),
        "group" => Ok(1),
        "external" => Ok(2),
        "absolute_frame" => Ok(3),
        _ => Err(format!("unsupported OMF fixup target {target:?}")),
    }
}

fn encode_fixup(
    output: &mut Vec<u8>,
    fixup: &OmfFixup,
    data_record_offset: u16,
    external_target: Option<u16>,
) -> Result<(), String> {
    if data_record_offset >= 0x400 {
        return Err(format!(
            "OMF data-record fixup offset {data_record_offset:#x} is too large"
        ));
    }
    let location = location_code(&fixup.location)?;
    let mut first = 0x80 | (location << 2) | ((data_record_offset >> 8) as u8);
    if !fixup.self_relative {
        first |= 0x40;
    }
    output.push(first);
    output.push(data_record_offset as u8);

    let (target, datum, displacement) = if let Some(external) = external_target {
        (2, external, None)
    } else {
        (
            target_code(&fixup.target)?,
            fixup.target_datum.ok_or_else(|| {
                format!("fixup at {:#x} has no target datum", fixup.segment_offset)
            })?,
            fixup.target_displacement,
        )
    };
    // Frame method 5 means "use the target frame" and requires no datum.
    let mut fix_dat = 5 << 4 | target;
    if displacement.is_none() {
        fix_dat |= 0x04;
    }
    output.push(fix_dat);
    push_datum(output, target, datum);
    if let Some(displacement) = displacement {
        let displacement = u16::try_from(displacement)
            .map_err(|_| "16-bit OMF fixup displacement is too large")?;
        output.extend_from_slice(&displacement.to_le_bytes());
    }
    Ok(())
}

fn rewrite_segdef(
    record_type: u8,
    payload: &[u8],
    segment_index: u16,
    code_segment_index: u16,
    code_name_index: u16,
    code_length: u32,
    retain_non_code_segments: bool,
) -> Result<Vec<u8>, String> {
    let mut reader = Reader::new(payload);
    let attributes = reader.byte()?;
    let alignment = attributes >> 5;
    let absolute = if matches!(alignment, 0 | 5) {
        Some(reader.take(3)?.to_vec())
    } else {
        None
    };
    let is_32_bit = record_type == 0x99;
    let original_length = reader.take(if is_32_bit { 4 } else { 2 })?;
    let name_index = reader.index()?;
    let class_index = reader.index()?;
    let overlay_index = reader.index()?;
    if reader.remaining() != 0 {
        return Err("unexpected trailing bytes in SEGDEF".into());
    }

    let length = if segment_index == code_segment_index {
        code_length
    } else if retain_non_code_segments {
        original_length
            .iter()
            .enumerate()
            .fold(0u32, |value, (shift, byte)| {
                value | (u32::from(*byte) << (shift * 8))
            })
    } else {
        0
    };
    let mut result = vec![attributes];
    if let Some(absolute) = absolute {
        result.extend(absolute);
    }
    if is_32_bit {
        result.extend_from_slice(&length.to_le_bytes());
    } else {
        result.extend_from_slice(
            &u16::try_from(length)
                .map_err(|_| "16-bit OMF segment is too large")?
                .to_le_bytes(),
        );
    }
    push_index(
        &mut result,
        if segment_index == code_segment_index {
            code_name_index
        } else {
            name_index
        },
    );
    push_index(&mut result, class_index);
    push_index(&mut result, overlay_index);
    Ok(result)
}

fn rewrite_slice_pubdef(
    record_type: u8,
    payload: &[u8],
    selected_public: &str,
    code_segment_index: u16,
    retain_non_code_segments: bool,
) -> Result<Option<Vec<u8>>, String> {
    let mut reader = Reader::new(payload);
    let group = reader.index()?;
    let segment = reader.index()?;
    let frame = if group == 0 && segment == 0 {
        Some(reader.take(2)?.to_vec())
    } else {
        None
    };
    let offset_bytes = if record_type == 0x91 { 4 } else { 2 };
    let mut entries = Vec::new();
    while reader.remaining() != 0 {
        let name = reader.name()?;
        let offset = reader.take(offset_bytes)?.to_vec();
        let type_index = reader.index()?;
        let keep = if segment == code_segment_index {
            name == selected_public
        } else {
            retain_non_code_segments
        };
        if keep {
            entries.push((name, offset, type_index));
        }
    }
    if entries.is_empty() {
        return Ok(None);
    }
    let mut result = Vec::new();
    push_index(&mut result, group);
    push_index(&mut result, segment);
    if let Some(frame) = frame {
        result.extend(frame);
    }
    for (name, mut offset, type_index) in entries {
        if segment == code_segment_index {
            offset.fill(0);
        }
        push_name(&mut result, &name)?;
        result.extend(offset);
        push_index(&mut result, type_index);
    }
    Ok(Some(result))
}

fn resolved_image_target(value: u32) -> usize {
    if value <= u32::from(u16::MAX) {
        value as usize
    } else {
        usize::from(value as u16) + usize::from((value >> 16) as u16) * 16
    }
}

/// Split one verified Turbo C public into a linkable OMF contribution.
///
/// The comparison supplies the exact bytes historically selected by TLINK
/// after far-call and conditional-branch relaxation.  Materializing those
/// selections here keeps each public independently orderable; address fields
/// remain ordinary OMF fixups and are resolved again by TLINK. One slice per
/// compiler object retains its non-CODE data; the other slices keep zero-length
/// references to those combined segments.
pub struct CodePublicSliceRequest<'a> {
    pub object: &'a OmfObject,
    pub public_name: &'a str,
    pub comparison: &'a PublicComparison,
    pub original_code_segment_name: &'a str,
    pub retain_non_code_segments: bool,
    pub target_publics_by_image: &'a BTreeMap<usize, String>,
    pub public_aliases: &'a BTreeSet<String>,
}

pub fn slice_code_public(
    input: &[u8],
    request: CodePublicSliceRequest<'_>,
) -> Result<Vec<u8>, String> {
    let CodePublicSliceRequest {
        object,
        public_name,
        comparison,
        original_code_segment_name,
        retain_non_code_segments,
        target_publics_by_image,
        public_aliases,
    } = request;
    let public = object
        .publics
        .iter()
        .find(|public| public.name == public_name)
        .ok_or_else(|| format!("OMF object has no public {public_name}"))?;
    let code_segment = object
        .segments
        .iter()
        .find(|segment| segment.index == public.segment_index)
        .ok_or_else(|| format!("public {public_name} has no segment"))?;
    if !code_segment.class_name.eq_ignore_ascii_case("CODE") {
        return Err(format!("public {public_name} is not CODE"));
    }
    let mut code = comparison
        .executable_bytes_hex
        .split_ascii_whitespace()
        .map(|byte| {
            u8::from_str_radix(byte, 16).map_err(|error| format!("invalid byte {byte:?}: {error}"))
        })
        .collect::<Result<Vec<_>, _>>()?;
    if code.len() != comparison.bytes {
        return Err(format!(
            "verified linked bytes for {public_name} have length {}, expected {}",
            code.len(),
            comparison.bytes
        ));
    }
    let raw_fixups = public
        .fixups
        .iter()
        .map(|fixup| ((fixup.segment_index, fixup.segment_offset), fixup))
        .collect::<BTreeMap<_, _>>();

    let mut external_names = object
        .externals
        .iter()
        .map(|external| external.name.clone())
        .collect::<Vec<_>>();
    let mut external_indices = external_names
        .iter()
        .enumerate()
        .map(|(index, name)| (name.clone(), (index + 1) as u16))
        .collect::<BTreeMap<_, _>>();
    let mut external_targets = BTreeMap::<u32, u16>::new();
    let code_fixups = comparison
        .fixups
        .iter()
        .filter(|fixup| fixup.location != "relaxed_far_call")
        .map(|compared| {
            let linked_offset = compared.public_offset;
            let fixup = raw_fixups
                .get(&(compared.segment_index, compared.segment_offset))
                .ok_or_else(|| {
                    format!(
                        "verified comparison fixup at {}:{:#x} has no source OMF fixup",
                        compared.segment_index, compared.segment_offset
                    )
                })?;
            let start = usize::try_from(linked_offset).map_err(|_| "fixup offset is too large")?;
            let end = start + usize::from(fixup.width_bytes);
            let object_bytes = compared
                .object_bytes_hex
                .split_ascii_whitespace()
                .map(|byte| {
                    u8::from_str_radix(byte, 16)
                        .map_err(|error| format!("invalid fixup byte {byte:?}: {error}"))
                })
                .collect::<Result<Vec<_>, _>>()?;
            if object_bytes.len() != usize::from(fixup.width_bytes) {
                return Err(format!(
                    "verified fixup in {public_name} has {} object bytes, expected {}",
                    object_bytes.len(),
                    fixup.width_bytes
                ));
            }
            code.get_mut(start..end)
                .ok_or("fixup exceeds verified linked bytes")?
                .copy_from_slice(&object_bytes);

            let external_target = if fixup.location == "pointer"
                && fixup.target == "segment"
                && fixup.target_datum == Some(code_segment.index)
            {
                let target_image = resolved_image_target(compared.executable_value_le);
                let target_name = target_publics_by_image.get(&target_image).ok_or_else(|| {
                    format!(
                        "code fixup in {public_name} targets unmapped image offset {target_image:#x}"
                    )
                })?;
                let index = if let Some(index) = external_indices.get(target_name) {
                    *index
                } else {
                    let index = u16::try_from(external_names.len() + 1)
                        .map_err(|_| "too many OMF externals")?;
                    external_names.push(target_name.clone());
                    external_indices.insert(target_name.clone(), index);
                    index
                };
                code.get_mut(start..end)
                    .ok_or("fixup exceeds public bytes")?
                    .fill(0);
                Some(index)
            } else {
                None
            };
            external_targets.insert(linked_offset, external_target.unwrap_or(0));
            Ok((linked_offset, (*fixup).clone()))
        })
        .collect::<Result<Vec<_>, String>>()?;

    let code_name_index =
        u16::try_from(object.names.len() + 1).map_err(|_| "too many OMF names")?;
    let mut output = Vec::new();
    let mut position = 0usize;
    let mut segment_index = 0u16;
    let mut preceding_data_segment = None;
    let mut inserted_code_name = false;
    let mut inserted_externals = false;
    let mut inserted_public_aliases = false;
    let mut inserted_code_data = false;
    while position < input.len() {
        let header = input
            .get(position..position + 3)
            .ok_or("truncated OMF record header")?;
        let record_type = header[0];
        let record_length = usize::from(u16::from_le_bytes([header[1], header[2]]));
        let end = position
            .checked_add(3 + record_length)
            .ok_or("OMF record length overflow")?;
        let bytes = input
            .get(position..end)
            .ok_or_else(|| format!("truncated OMF record at {position:#x}"))?;
        let payload = &bytes[3..bytes.len() - 1];

        if !inserted_code_name && matches!(record_type, 0x98 | 0x99) {
            let mut name_payload = Vec::new();
            push_name(&mut name_payload, original_code_segment_name)?;
            output.extend(record(0x96, &name_payload)?);
            inserted_code_name = true;
        }
        if !inserted_externals && matches!(record_type, 0x90 | 0x91 | 0xa0 | 0xa1 | 0x8a | 0x8b) {
            if external_names.len() > object.externals.len() {
                let mut extdef = Vec::new();
                for name in &external_names[object.externals.len()..] {
                    push_name(&mut extdef, name)?;
                    push_index(&mut extdef, 0);
                }
                output.extend(record(0x8c, &extdef)?);
            }
            inserted_externals = true;
        }
        if !inserted_public_aliases && matches!(record_type, 0xa0 | 0xa1 | 0x8a | 0x8b) {
            let aliases = public_aliases
                .iter()
                .filter(|alias| alias.as_str() != public_name)
                .collect::<Vec<_>>();
            if !aliases.is_empty() {
                let mut pubdef = Vec::new();
                push_index(&mut pubdef, 0);
                push_index(&mut pubdef, code_segment.index);
                for alias in aliases {
                    push_name(&mut pubdef, alias)?;
                    pubdef.extend_from_slice(&0u16.to_le_bytes());
                    push_index(&mut pubdef, 0);
                }
                output.extend(record(0x90, &pubdef)?);
            }
            inserted_public_aliases = true;
        }

        match record_type {
            0x98 | 0x99 => {
                segment_index += 1;
                output.extend(record(
                    record_type,
                    &rewrite_segdef(
                        record_type,
                        payload,
                        segment_index,
                        code_segment.index,
                        code_name_index,
                        code.len() as u32,
                        retain_non_code_segments,
                    )?,
                )?);
            }
            0x90 | 0x91 => {
                if let Some(payload) = rewrite_slice_pubdef(
                    record_type,
                    payload,
                    public_name,
                    code_segment.index,
                    retain_non_code_segments,
                )? {
                    output.extend(record(record_type, &payload)?);
                }
            }
            0xa0 | 0xa1 => {
                let (data_segment, _) = ledata_location(record_type, payload)?;
                preceding_data_segment = Some(data_segment);
                if data_segment == code_segment.index {
                    if !inserted_code_data {
                        let mut chunk_start = 0usize;
                        while chunk_start < code.len() {
                            let mut chunk_end = (chunk_start + 960).min(code.len());
                            for (fixup_offset, fixup) in &code_fixups {
                                let fixup_start = *fixup_offset as usize;
                                let fixup_end = fixup_start + usize::from(fixup.width_bytes);
                                if fixup_start < chunk_end && fixup_end > chunk_end {
                                    chunk_end = fixup_end;
                                }
                            }
                            let mut data_payload = Vec::new();
                            push_index(&mut data_payload, code_segment.index);
                            data_payload.extend_from_slice(
                                &u16::try_from(chunk_start)
                                    .map_err(|_| "code slice offset exceeds 16 bits")?
                                    .to_le_bytes(),
                            );
                            data_payload.extend_from_slice(&code[chunk_start..chunk_end]);
                            output.extend(record(0xa0, &data_payload)?);

                            let mut fixupp = Vec::new();
                            for (fixup_offset, fixup) in &code_fixups {
                                let fixup_offset = *fixup_offset as usize;
                                if chunk_start <= fixup_offset && fixup_offset < chunk_end {
                                    let external =
                                        external_targets
                                            .get(&u32::try_from(fixup_offset).map_err(|_| {
                                                "function fixup offset exceeds 32 bits"
                                            })?)
                                            .copied()
                                            .filter(|index| *index != 0);
                                    encode_fixup(
                                        &mut fixupp,
                                        fixup,
                                        u16::try_from(fixup_offset - chunk_start)
                                            .map_err(|_| "chunk fixup offset exceeds 16 bits")?,
                                        external,
                                    )?;
                                }
                            }
                            if !fixupp.is_empty() {
                                output.extend(record(0x9c, &fixupp)?);
                            }
                            chunk_start = chunk_end;
                        }
                        inserted_code_data = true;
                    }
                } else if retain_non_code_segments {
                    output.extend_from_slice(bytes);
                }
            }
            0x9c | 0x9d => {
                if preceding_data_segment != Some(code_segment.index) && retain_non_code_segments {
                    output.extend_from_slice(bytes);
                }
            }
            _ => output.extend_from_slice(bytes),
        }
        position = end;
    }
    if !inserted_code_data {
        return Err(format!("object has no LEDATA for {public_name}"));
    }
    parse_omf_object(&output)?;
    Ok(output)
}

/// Package an uncovered original CODE range as an explicit OMF contribution.
///
/// This is a layout oracle, not a source-recovery claim. It keeps unknown code
/// visible and byte-counted while neighboring Turbo C publics are reordered.
pub fn opaque_code_gap(
    module_name: &str,
    segment_name: &str,
    bytes: &[u8],
) -> Result<Vec<u8>, String> {
    let mut output = Vec::new();
    let mut header = Vec::new();
    push_name(&mut header, module_name)?;
    output.extend(record(0x80, &header)?);

    let mut names = Vec::new();
    push_name(&mut names, "")?;
    push_name(&mut names, segment_name)?;
    push_name(&mut names, "CODE")?;
    output.extend(record(0x96, &names)?);

    let mut segment = vec![0x28];
    segment.extend_from_slice(
        &u16::try_from(bytes.len())
            .map_err(|_| "opaque CODE gap exceeds 16 bits")?
            .to_le_bytes(),
    );
    push_index(&mut segment, 2);
    push_index(&mut segment, 3);
    push_index(&mut segment, 1);
    output.extend(record(0x98, &segment)?);

    for (index, chunk) in bytes.chunks(960).enumerate() {
        let mut data = Vec::new();
        push_index(&mut data, 1);
        data.extend_from_slice(
            &u16::try_from(index * 960)
                .map_err(|_| "opaque CODE gap offset exceeds 16 bits")?
                .to_le_bytes(),
        );
        data.extend_from_slice(chunk);
        output.extend(record(0xa0, &data)?);
    }
    output.extend(record(0x8a, &[0])?);
    parse_omf_object(&output)?;
    Ok(output)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn record_checksum_is_valid() {
        let bytes = record(0x8c, b"\x03OLD\x00").unwrap();
        assert_eq!(
            bytes.iter().fold(0u8, |sum, byte| sum.wrapping_add(*byte)),
            0
        );
    }

    #[test]
    fn external_names_are_rewritten_without_changing_indices() {
        let input = record(0x8c, b"\x03OLD\x00\x04KEEP\x02").unwrap();
        let aliases = BTreeMap::from([("OLD".into(), "NEW_NAME".into())]);
        let rewritten =
            normalize_link_object(&input, &aliases, &BTreeMap::new(), &BTreeSet::new()).unwrap();
        let payload = &rewritten[3..rewritten.len() - 1];
        let mut reader = Reader::new(payload);
        assert_eq!(reader.name().unwrap(), "NEW_NAME");
        assert_eq!(reader.index().unwrap(), 0);
        assert_eq!(reader.name().unwrap(), "KEEP");
        assert_eq!(reader.index().unwrap(), 2);
    }

    #[test]
    fn public_names_are_rewritten_without_changing_locations() {
        let input = record(0x90, b"\x00\x01\x03OLD\x34\x12\x00").unwrap();
        let aliases = BTreeMap::from([("OLD".into(), "NEW_NAME".into())]);
        let rewritten = normalize_link_object(
            &input,
            &aliases,
            &BTreeMap::new(),
            &BTreeSet::from(["OLD".into()]),
        )
        .unwrap();
        let payload = &rewritten[3..rewritten.len() - 1];
        let mut reader = Reader::new(payload);
        assert_eq!(reader.index().unwrap(), 0);
        assert_eq!(reader.index().unwrap(), 1);
        assert_eq!(reader.name().unwrap(), "NEW_NAME");
        assert_eq!(reader.take(2).unwrap(), [0x34, 0x12]);
        assert_eq!(reader.index().unwrap(), 0);
        assert_eq!(reader.remaining(), 0);
    }

    #[test]
    fn individual_external_fixup_is_retargeted_without_changing_data() {
        let extdef = record(0x8c, b"\x03OLD\x00").unwrap();
        let ledata = record(0xa0, b"\x01\x10\x00\xaa\xbb\xcc\xdd").unwrap();
        // Explicit external target 1 at LEDATA offset 2.  Frame method 5
        // contributes no datum and the secondary-target bit omits displacement.
        let fixupp = record(0x9c, b"\x80\x02\x56\x01").unwrap();
        let mut input = Vec::new();
        input.extend_from_slice(&extdef);
        input.extend_from_slice(&ledata);
        input.extend_from_slice(&fixupp);

        let fixup_aliases = BTreeMap::from([(
            (1, 0x12),
            FixupAlias {
                target_name: "NEW".into(),
            },
        )]);
        let rewritten =
            normalize_link_object(&input, &BTreeMap::new(), &fixup_aliases, &BTreeSet::new())
                .unwrap();

        let mut position = 0;
        let mut external_names = Vec::new();
        let mut rewritten_data = None;
        let mut rewritten_target = None;
        while position < rewritten.len() {
            let record_type = rewritten[position];
            let record_length = usize::from(u16::from_le_bytes([
                rewritten[position + 1],
                rewritten[position + 2],
            ]));
            let end = position + 3 + record_length;
            let payload = &rewritten[position + 3..end - 1];
            match record_type {
                0x8c => {
                    let mut reader = Reader::new(payload);
                    while reader.remaining() != 0 {
                        external_names.push(reader.name().unwrap());
                        let _ = reader.index().unwrap();
                    }
                }
                0xa0 => rewritten_data = Some(payload.to_vec()),
                0x9c => {
                    let mut reader = Reader::new(payload);
                    assert_eq!(reader.byte().unwrap(), 0x80);
                    assert_eq!(reader.byte().unwrap(), 0x02);
                    assert_eq!(reader.byte().unwrap(), 0x56);
                    rewritten_target = Some(reader.index().unwrap());
                }
                _ => {}
            }
            position = end;
        }

        assert_eq!(external_names, ["OLD", "NEW"]);
        assert_eq!(
            rewritten_data.as_deref(),
            Some(&b"\x01\x10\x00\xaa\xbb\xcc\xdd"[..])
        );
        assert_eq!(rewritten_target, Some(2));
    }
}
