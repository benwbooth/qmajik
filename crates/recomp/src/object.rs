//! Intel OMF object parsing for compiler-generated code comparisons.
//!
//! Turbo C emits OMF rather than a modern object format.  The important
//! distinction for recompilation work is between bytes selected by the
//! compiler and bytes that the linker is expected to rewrite.  This module
//! therefore keeps LEDATA, public-symbol boundaries, and FIXUPP locations
//! together instead of presenting an unexplained byte dump.

use serde::Serialize;
use std::collections::HashSet;

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct OmfSegment {
    pub index: u16,
    pub name: String,
    pub class_name: String,
    pub overlay_name: String,
    pub length: u32,
    pub alignment: u8,
    pub combination: u8,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct OmfExternal {
    pub index: u16,
    pub name: String,
    pub type_index: u16,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct OmfData {
    pub segment_index: u16,
    pub offset: u32,
    pub bytes_hex: String,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct OmfFixup {
    pub segment_index: u16,
    pub segment_offset: u32,
    pub data_record_offset: u16,
    pub self_relative: bool,
    pub location: String,
    pub width_bytes: u8,
    pub frame: String,
    pub frame_datum: Option<u16>,
    pub target: String,
    pub target_datum: Option<u16>,
    pub target_name: Option<String>,
    pub target_displacement: Option<u32>,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct OmfPublic {
    pub name: String,
    pub group_index: u16,
    pub segment_index: u16,
    pub offset: u32,
    pub type_index: u16,
    pub end_offset: u32,
    pub bytes_hex: Option<String>,
    pub fixups: Vec<OmfFixup>,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct OmfComment {
    pub class: u8,
    pub bytes_hex: String,
    pub printable: String,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct OmfObject {
    pub module_name: String,
    pub comments: Vec<OmfComment>,
    pub names: Vec<String>,
    pub segments: Vec<OmfSegment>,
    pub externals: Vec<OmfExternal>,
    pub publics: Vec<OmfPublic>,
    pub data: Vec<OmfData>,
    pub fixups: Vec<OmfFixup>,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct ComparedFixup {
    pub public_offset: u32,
    pub image_offset: usize,
    pub segment_index: u16,
    pub segment_offset: u32,
    pub width_bytes: u8,
    pub self_relative: bool,
    pub location: String,
    pub target: String,
    pub target_datum: Option<u16>,
    pub target_name: Option<String>,
    pub target_displacement: Option<u32>,
    pub object_bytes_hex: String,
    pub executable_bytes_hex: String,
    pub executable_value_le: u32,
    pub mz_relocation_offsets: Vec<usize>,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct ByteMismatch {
    pub public_offset: u32,
    pub object_byte: String,
    pub executable_byte: String,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct PublicComparison {
    pub public: String,
    pub image_offset: usize,
    pub bytes: usize,
    pub compared_bytes: usize,
    pub linker_selected_bytes: usize,
    pub relocation_aware_match: bool,
    pub object_bytes_hex: String,
    /// Compiler-selected bytes after reproducing TLINK's size-changing
    /// relaxations, but before linker-selected FIXUPP fields are applied.
    pub linked_object_bytes_hex: String,
    pub executable_bytes_hex: String,
    pub fixups: Vec<ComparedFixup>,
    pub mismatches: Vec<ByteMismatch>,
}

#[derive(Clone, Debug)]
struct PublicDefinition {
    name: String,
    group_index: u16,
    segment_index: u16,
    offset: u32,
    type_index: u16,
}

#[derive(Clone, Debug)]
struct DataRecord {
    segment_index: u16,
    offset: u32,
    bytes: Vec<u8>,
}

struct PayloadReader<'a> {
    payload: &'a [u8],
    position: usize,
}

impl<'a> PayloadReader<'a> {
    fn new(payload: &'a [u8]) -> Self {
        Self {
            payload,
            position: 0,
        }
    }

    fn remaining(&self) -> usize {
        self.payload.len().saturating_sub(self.position)
    }

    fn byte(&mut self) -> Result<u8, String> {
        let byte = self
            .payload
            .get(self.position)
            .copied()
            .ok_or("unexpected end of OMF record")?;
        self.position += 1;
        Ok(byte)
    }

    fn word(&mut self) -> Result<u16, String> {
        let low = self.byte()?;
        let high = self.byte()?;
        Ok(u16::from_le_bytes([low, high]))
    }

    fn dword(&mut self) -> Result<u32, String> {
        let low = self.word()?;
        let high = self.word()?;
        Ok(u32::from(low) | (u32::from(high) << 16))
    }

    fn index(&mut self) -> Result<u16, String> {
        let first = self.byte()?;
        if first & 0x80 == 0 {
            Ok(u16::from(first))
        } else {
            let second = self.byte()?;
            Ok((u16::from(first & 0x7f) << 8) | u16::from(second))
        }
    }

    fn name(&mut self) -> Result<String, String> {
        let length = usize::from(self.byte()?);
        let end = self
            .position
            .checked_add(length)
            .ok_or("OMF name length overflow")?;
        let bytes = self
            .payload
            .get(self.position..end)
            .ok_or("truncated OMF name")?;
        self.position = end;
        Ok(String::from_utf8_lossy(bytes).into_owned())
    }

    fn rest(&mut self) -> &'a [u8] {
        let rest = &self.payload[self.position..];
        self.position = self.payload.len();
        rest
    }
}

fn hex(bytes: &[u8]) -> String {
    bytes
        .iter()
        .map(|byte| format!("{byte:02x}"))
        .collect::<Vec<_>>()
        .join(" ")
}

fn indexed_name(names: &[String], index: u16) -> Result<String, String> {
    if index == 0 {
        return Ok(String::new());
    }
    names
        .get(usize::from(index - 1))
        .cloned()
        .ok_or_else(|| format!("OMF name index {index} is undefined"))
}

fn printable(bytes: &[u8]) -> String {
    bytes
        .iter()
        .map(|byte| {
            if byte.is_ascii_graphic() || *byte == b' ' {
                char::from(*byte)
            } else {
                '.'
            }
        })
        .collect()
}

fn datum(reader: &mut PayloadReader<'_>, method: u8) -> Result<u16, String> {
    if method == 3 {
        reader.word()
    } else {
        reader.index()
    }
}

fn fixup_location(location: u8) -> (&'static str, u8) {
    match location {
        0 => ("low_byte", 1),
        1 => ("offset", 2),
        2 => ("base", 2),
        3 => ("pointer", 4),
        4 => ("high_byte", 1),
        5 => ("loader_resolved_offset", 2),
        _ => ("unknown", 0),
    }
}

fn frame_method(method: u8) -> &'static str {
    match method {
        0 => "segment",
        1 => "group",
        2 => "external",
        3 => "absolute_frame",
        4 => "location",
        5 => "target",
        6 => "none",
        _ => "unknown",
    }
}

fn target_method(method: u8) -> &'static str {
    match method {
        0 => "segment",
        1 => "group",
        2 => "external",
        3 => "absolute_frame",
        _ => "unknown",
    }
}

fn parse_fixupp(
    payload: &[u8],
    data: &DataRecord,
    externals: &[OmfExternal],
) -> Result<Vec<OmfFixup>, String> {
    let mut reader = PayloadReader::new(payload);
    let mut fixups = Vec::new();
    while reader.remaining() != 0 {
        let first = reader.byte()?;
        if first & 0x80 == 0 {
            // A thread defines a reusable frame/target expression.  It does
            // not itself modify data, but its optional datum must be consumed.
            let is_frame = first & 0x40 != 0;
            let method = (first >> 2) & 0x07;
            if (!is_frame || method <= 3) && method <= 6 {
                let _ = datum(&mut reader, method)?;
            } else if method > 6 {
                return Err(format!("invalid OMF thread method {method}"));
            }
            continue;
        }

        let second = reader.byte()?;
        let self_relative = first & 0x40 == 0;
        let location_code = (first >> 2) & 0x07;
        let data_record_offset = (u16::from(first & 0x03) << 8) | u16::from(second);
        let (location, width_bytes) = fixup_location(location_code);
        if width_bytes == 0 {
            return Err(format!("unsupported OMF fixup location {location_code}"));
        }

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
        let target_displacement = if secondary_target {
            None
        } else {
            Some(u32::from(reader.word()?))
        };
        let target_name = (!target_thread && target_code == 2)
            .then(|| {
                target_datum.and_then(|index| {
                    externals
                        .get(usize::from(index.saturating_sub(1)))
                        .map(|external| external.name.clone())
                })
            })
            .flatten();
        let segment_offset = data
            .offset
            .checked_add(u32::from(data_record_offset))
            .ok_or("OMF fixup offset overflow")?;
        if u32::from(data_record_offset) + u32::from(width_bytes) > data.bytes.len() as u32 {
            return Err(format!(
                "OMF fixup at {data_record_offset:#x} exceeds preceding LEDATA"
            ));
        }

        fixups.push(OmfFixup {
            segment_index: data.segment_index,
            segment_offset,
            data_record_offset,
            self_relative,
            location: location.into(),
            width_bytes,
            frame: if frame_thread {
                format!("thread_{}", frame_code & 3)
            } else {
                frame_method(frame_code).into()
            },
            frame_datum,
            target: if target_thread {
                format!("thread_{target_code}")
            } else {
                target_method(target_code).into()
            },
            target_datum,
            target_name,
            target_displacement,
        });
    }
    Ok(fixups)
}

fn materialize_publics(
    definitions: Vec<PublicDefinition>,
    segments: &[OmfSegment],
    data: &[DataRecord],
    fixups: &[OmfFixup],
) -> Result<Vec<OmfPublic>, String> {
    let mut result = Vec::with_capacity(definitions.len());
    for definition in &definitions {
        let segment = segments
            .get(usize::from(definition.segment_index.saturating_sub(1)))
            .ok_or_else(|| {
                format!(
                    "public {} refers to undefined segment {}",
                    definition.name, definition.segment_index
                )
            })?;
        let end_offset = definitions
            .iter()
            .filter(|other| {
                other.segment_index == definition.segment_index && other.offset > definition.offset
            })
            .map(|other| other.offset)
            .min()
            .unwrap_or(segment.length);
        if end_offset > segment.length || definition.offset > end_offset {
            return Err(format!(
                "public {} has invalid range {:#x}..{end_offset:#x}",
                definition.name, definition.offset
            ));
        }

        let length = usize::try_from(end_offset - definition.offset)
            .map_err(|_| "public range does not fit in memory")?;
        let mut bytes = vec![None; length];
        for record in data
            .iter()
            .filter(|record| record.segment_index == definition.segment_index)
        {
            let record_end = record.offset + record.bytes.len() as u32;
            let overlap_start = record.offset.max(definition.offset);
            let overlap_end = record_end.min(end_offset);
            if overlap_start >= overlap_end {
                continue;
            }
            for at in overlap_start..overlap_end {
                bytes[usize::try_from(at - definition.offset).unwrap()] =
                    Some(record.bytes[usize::try_from(at - record.offset).unwrap()]);
            }
        }
        let bytes_hex = bytes
            .into_iter()
            .collect::<Option<Vec<_>>>()
            .map(|bytes| hex(&bytes));
        let public_fixups = fixups
            .iter()
            .filter(|fixup| {
                fixup.segment_index == definition.segment_index
                    && fixup.segment_offset >= definition.offset
                    && fixup.segment_offset < end_offset
            })
            .cloned()
            .collect();
        result.push(OmfPublic {
            name: definition.name.clone(),
            group_index: definition.group_index,
            segment_index: definition.segment_index,
            offset: definition.offset,
            type_index: definition.type_index,
            end_offset,
            bytes_hex,
            fixups: public_fixups,
        });
    }
    result.sort_by(|left, right| {
        left.segment_index
            .cmp(&right.segment_index)
            .then(left.offset.cmp(&right.offset))
            .then(left.name.cmp(&right.name))
    });
    Ok(result)
}

fn decode_hex(bytes: &str) -> Result<Vec<u8>, String> {
    bytes
        .split_ascii_whitespace()
        .map(|byte| {
            u8::from_str_radix(byte, 16)
                .map_err(|error| format!("invalid byte {byte:?} in OMF byte string: {error}"))
        })
        .collect()
}

fn normalize_relaxed_relative_branches(
    object: &[u8],
    linked: &mut [u8],
    executable: &[u8],
    object_to_linked: &[Option<usize>],
    fixup_starts: &HashSet<usize>,
) {
    for object_at in 0..object.len() {
        let Some(linked_at) = object_to_linked[object_at] else {
            continue;
        };
        let opcode = object[object_at];
        let short_relative = matches!(opcode, 0x70..=0x7f | 0xe0..=0xe3 | 0xeb);
        if short_relative && !fixup_starts.contains(&(object_at + 1)) {
            let Some(raw_displacement) = object.get(object_at + 1).copied() else {
                continue;
            };
            let raw_target = object_at as i64 + 2 + i64::from(raw_displacement as i8);
            let Ok(raw_target) = usize::try_from(raw_target) else {
                continue;
            };
            let Some(Some(linked_target)) = object_to_linked.get(raw_target) else {
                continue;
            };
            let linked_displacement = *linked_target as i64 - (linked_at as i64 + 2);
            let Ok(linked_displacement) = i8::try_from(linked_displacement) else {
                continue;
            };
            if linked_displacement as u8 != raw_displacement
                && executable.get(linked_at) == Some(&opcode)
                && executable.get(linked_at + 1) == Some(&(linked_displacement as u8))
            {
                linked[linked_at + 1] = linked_displacement as u8;
            }
        }

        if matches!(opcode, 0xe8 | 0xe9) && !fixup_starts.contains(&(object_at + 1)) {
            let Some(raw_pair) = object.get(object_at + 1..object_at + 3) else {
                continue;
            };
            let raw_displacement = i16::from_le_bytes([raw_pair[0], raw_pair[1]]);
            let raw_target = object_at as i64 + 3 + i64::from(raw_displacement);
            let Ok(raw_target) = usize::try_from(raw_target) else {
                continue;
            };
            let Some(Some(linked_target)) = object_to_linked.get(raw_target) else {
                continue;
            };
            let linked_displacement = *linked_target as i64 - (linked_at as i64 + 3);
            let Ok(linked_displacement) = i16::try_from(linked_displacement) else {
                continue;
            };
            let linked_pair = linked_displacement.to_le_bytes();
            if linked_pair != raw_pair
                && executable.get(linked_at) == Some(&opcode)
                && executable.get(linked_at + 1..linked_at + 3) == Some(linked_pair.as_slice())
            {
                linked[linked_at + 1..linked_at + 3].copy_from_slice(&linked_pair);
            }
        }
    }
}

/// Compare compiler-selected bytes from one OMF public with the executable.
///
/// Bytes covered by OMF FIXUPP records are reported but not compared: the
/// linker, rather than the compiler, selects their final values. Turbo Link
/// can also relax an external huge-model `CALL ptr16:16` (`9a` plus a
/// four-byte pointer fixup) to `PUSH CS; CALL rel16` when the definition lands
/// in the same code segment. After shortening calls, TLINK also folds the
/// five-byte `Jcc +3; JMP rel16` form emitted for an initially out-of-range
/// conditional branch into the opposite two-byte short branch when its target
/// now fits. Those linked forms are normalized here while retaining external
/// target names and resolved image offsets.
pub fn compare_public(
    object: &OmfObject,
    public_name: &str,
    image: &[u8],
    image_offset: usize,
    mz_relocations: &HashSet<usize>,
) -> Result<PublicComparison, String> {
    let public = object
        .publics
        .iter()
        .find(|public| public.name == public_name)
        .ok_or_else(|| format!("OMF object has no public symbol {public_name}"))?;
    let object_bytes = decode_hex(
        public
            .bytes_hex
            .as_deref()
            .ok_or_else(|| format!("public {public_name} is not fully initialized"))?,
    )?;
    let mut object_to_linked = vec![None; object_bytes.len() + 1];
    let mut linked_bytes = Vec::with_capacity(object_bytes.len());
    let mut mask = Vec::with_capacity(object_bytes.len());
    let mut compared_fixups = Vec::new();

    let fixup_starts: HashSet<_> = public
        .fixups
        .iter()
        .filter_map(|fixup| {
            fixup
                .segment_offset
                .checked_sub(public.offset)
                .and_then(|offset| usize::try_from(offset).ok())
        })
        .collect();

    let mut relaxed_fixup_starts = HashSet::new();
    let mut relaxed_conditional_jumps = Vec::new();
    let mut object_at = 0usize;
    while object_at < object_bytes.len() {
        let linked_at = linked_bytes.len();

        // Turbo C emits an inverse short condition over a near JMP when the
        // destination is not known to fit in rel8. TLINK removes the JMP once
        // its other relaxations bring the destination into range. Recognize
        // the executable's opposite condition here so subsequent calls stay
        // aligned, then prove its destination after the full object-to-linked
        // map has been built.
        let conditional_opcode = object_bytes.get(object_at).copied();
        let executable_condition = image.get(image_offset + linked_at).copied();
        if conditional_opcode.is_some_and(|opcode| matches!(opcode, 0x70..=0x7f))
            && object_bytes.get(object_at + 1) == Some(&0x03)
            && object_bytes.get(object_at + 2) == Some(&0xe9)
            && !fixup_starts.contains(&(object_at + 1))
            && !fixup_starts.contains(&(object_at + 3))
            && executable_condition == conditional_opcode.map(|opcode| opcode ^ 1)
        {
            let displacement = object_bytes
                .get(object_at + 3..object_at + 5)
                .ok_or_else(|| format!("truncated conditional jump in {public_name}"))?;
            let raw_target = object_at as i64
                + 5
                + i64::from(i16::from_le_bytes([displacement[0], displacement[1]]));
            let raw_target = usize::try_from(raw_target)
                .map_err(|_| format!("conditional jump leaves public {public_name}"))?;
            let linked_condition = image
                .get(image_offset + linked_at..image_offset + linked_at + 2)
                .ok_or_else(|| format!("executable ends in a relaxed branch for {public_name}"))?;
            object_to_linked[object_at] = Some(linked_at);
            linked_bytes.extend_from_slice(linked_condition);
            mask.extend_from_slice(&[false; 2]);
            relaxed_conditional_jumps.push((linked_at, raw_target));
            object_at += 5;
            continue;
        }

        let relaxed = public.fixups.iter().find_map(|fixup| {
            let fixup_start =
                usize::try_from(fixup.segment_offset.checked_sub(public.offset)?).ok()?;
            (fixup_start == object_at + 1
                && fixup.location == "pointer"
                && fixup.width_bytes == 4
                && fixup.target == "external"
                && object_bytes.get(object_at) == Some(&0x9a))
            .then_some((fixup, fixup_start))
        });
        let executable_call = image.get(image_offset + linked_at..image_offset + linked_at + 4);
        if let (Some((fixup, fixup_start)), Some(call)) = (relaxed, executable_call) {
            if call[0] == 0x0e
                && call[1] == 0xe8
                && !(0..4)
                    .any(|relative| mz_relocations.contains(&(image_offset + linked_at + relative)))
            {
                let displacement = i16::from_le_bytes([call[2], call[3]]) as i64;
                let call_end = i64::try_from(image_offset + linked_at + 4)
                    .map_err(|_| "linked call address does not fit in i64")?;
                let target = call_end
                    .checked_add(displacement)
                    .ok_or("linked call target overflow")?;
                let target = u32::try_from(target)
                    .map_err(|_| "linked call target lies outside the load image")?;
                if usize::try_from(target)
                    .ok()
                    .is_some_and(|target| target < image.len())
                {
                    object_to_linked[object_at] = Some(linked_at);
                    linked_bytes.extend_from_slice(call);
                    mask.extend_from_slice(&[true; 4]);
                    let raw_end = fixup_start + usize::from(fixup.width_bytes);
                    let raw_call = object_bytes
                        .get(object_at..raw_end)
                        .ok_or_else(|| format!("relaxed call exceeds public {public_name}"))?;
                    compared_fixups.push(ComparedFixup {
                        public_offset: u32::try_from(linked_at)
                            .map_err(|_| "linked public offset is too large")?,
                        image_offset: image_offset + linked_at,
                        segment_index: fixup.segment_index,
                        segment_offset: fixup.segment_offset,
                        width_bytes: 4,
                        self_relative: fixup.self_relative,
                        location: "relaxed_far_call".into(),
                        target: fixup.target.clone(),
                        target_datum: fixup.target_datum,
                        target_name: fixup.target_name.clone(),
                        target_displacement: fixup.target_displacement,
                        object_bytes_hex: hex(raw_call),
                        executable_bytes_hex: hex(call),
                        executable_value_le: target,
                        mz_relocation_offsets: Vec::new(),
                    });
                    relaxed_fixup_starts.insert(fixup_start);
                    object_at = raw_end;
                    continue;
                }
            }
        }

        object_to_linked[object_at] = Some(linked_at);
        linked_bytes.push(object_bytes[object_at]);
        mask.push(false);
        object_at += 1;
    }
    object_to_linked[object_bytes.len()] = Some(linked_bytes.len());

    for (linked_at, raw_target) in relaxed_conditional_jumps {
        let linked_target = object_to_linked
            .get(raw_target)
            .and_then(|target| *target)
            .ok_or_else(|| format!("relaxed conditional jump leaves public {public_name}"))?;
        let displacement = linked_target as i64 - (linked_at as i64 + 2);
        let displacement = i8::try_from(displacement).map_err(|_| {
            format!("relaxed conditional jump still does not fit in rel8 in {public_name}")
        })?;
        if linked_bytes.get(linked_at + 1) != Some(&(displacement as u8)) {
            return Err(format!(
                "relaxed conditional jump has the wrong target in {public_name}"
            ));
        }
    }

    let executable_bytes = image
        .get(image_offset..image_offset + linked_bytes.len())
        .ok_or_else(|| {
            format!("executable image ends before {public_name} range at {image_offset:#x}")
        })?;

    normalize_relaxed_relative_branches(
        &object_bytes,
        &mut linked_bytes,
        executable_bytes,
        &object_to_linked,
        &fixup_starts,
    );

    for fixup in &public.fixups {
        let public_offset = fixup
            .segment_offset
            .checked_sub(public.offset)
            .ok_or("fixup precedes its public symbol")?;
        let object_start =
            usize::try_from(public_offset).map_err(|_| "fixup offset is too large")?;
        if relaxed_fixup_starts.contains(&object_start) {
            continue;
        }
        let start = object_to_linked
            .get(object_start)
            .and_then(|offset| *offset)
            .ok_or("fixup has no linked-image offset")?;
        let object_end = object_start
            .checked_add(usize::from(fixup.width_bytes))
            .ok_or("fixup range overflow")?;
        let end = start
            .checked_add(usize::from(fixup.width_bytes))
            .ok_or("linked fixup range overflow")?;
        let object_region = object_bytes
            .get(object_start..object_end)
            .ok_or_else(|| format!("fixup exceeds public {public_name}"))?;
        let executable_region = executable_bytes
            .get(start..end)
            .ok_or_else(|| format!("fixup exceeds executable range for {public_name}"))?;
        mask[start..end].fill(true);
        let mut mz_relocation_offsets = Vec::new();
        for relative in 0..usize::from(fixup.width_bytes) {
            let absolute = image_offset + start + relative;
            if mz_relocations.contains(&absolute) {
                mz_relocation_offsets.push(absolute);
            }
        }
        let executable_value_le = executable_region
            .iter()
            .enumerate()
            .fold(0u32, |value, (shift, byte)| {
                value | (u32::from(*byte) << (shift * 8))
            });
        compared_fixups.push(ComparedFixup {
            public_offset: u32::try_from(start).map_err(|_| "linked fixup offset is too large")?,
            image_offset: image_offset + start,
            segment_index: fixup.segment_index,
            segment_offset: fixup.segment_offset,
            width_bytes: fixup.width_bytes,
            self_relative: fixup.self_relative,
            location: fixup.location.clone(),
            target: fixup.target.clone(),
            target_datum: fixup.target_datum,
            target_name: fixup.target_name.clone(),
            target_displacement: fixup.target_displacement,
            object_bytes_hex: hex(object_region),
            executable_bytes_hex: hex(executable_region),
            executable_value_le,
            mz_relocation_offsets,
        });
    }
    compared_fixups.sort_by_key(|fixup| fixup.public_offset);

    let mismatches = linked_bytes
        .iter()
        .zip(executable_bytes)
        .enumerate()
        .filter(|(index, (object, executable))| !mask[*index] && object != executable)
        .map(|(index, (object, executable))| ByteMismatch {
            public_offset: index as u32,
            object_byte: format!("{object:02x}"),
            executable_byte: format!("{executable:02x}"),
        })
        .collect::<Vec<_>>();
    let linker_selected_bytes = mask.iter().filter(|masked| **masked).count();
    Ok(PublicComparison {
        public: public_name.into(),
        image_offset,
        bytes: linked_bytes.len(),
        compared_bytes: linked_bytes.len() - linker_selected_bytes,
        linker_selected_bytes,
        relocation_aware_match: mismatches.is_empty(),
        object_bytes_hex: hex(&object_bytes),
        linked_object_bytes_hex: hex(&linked_bytes),
        executable_bytes_hex: hex(executable_bytes),
        fixups: compared_fixups,
        mismatches,
    })
}

/// Parse one standalone Intel OMF object produced by Turbo C.
pub fn parse_omf_object(bytes: &[u8]) -> Result<OmfObject, String> {
    let mut position = 0usize;
    let mut module_name = None;
    let mut comments = Vec::new();
    let mut names = Vec::new();
    let mut segments = Vec::new();
    let mut externals = Vec::new();
    let mut public_definitions = Vec::new();
    let mut data = Vec::new();
    let mut fixups = Vec::new();
    let mut ended = false;

    while position < bytes.len() {
        let header = bytes
            .get(position..position + 3)
            .ok_or_else(|| format!("truncated OMF record header at {position:#x}"))?;
        let record_type = header[0];
        let record_length = usize::from(u16::from_le_bytes([header[1], header[2]]));
        if record_length == 0 {
            return Err(format!("empty OMF record at {position:#x}"));
        }
        let record_end = position
            .checked_add(3 + record_length)
            .ok_or("OMF record length overflow")?;
        let record = bytes
            .get(position..record_end)
            .ok_or_else(|| format!("truncated OMF record at {position:#x}"))?;
        if record.iter().fold(0u8, |sum, byte| sum.wrapping_add(*byte)) != 0 {
            return Err(format!("invalid OMF checksum at {position:#x}"));
        }
        let payload = &record[3..record.len() - 1];
        let is_32_bit = record_type & 1 != 0;
        let mut reader = PayloadReader::new(payload);

        match record_type {
            0x80 => {
                if module_name.is_some() {
                    return Err(format!("duplicate THEADR at {position:#x}"));
                }
                module_name = Some(reader.name()?);
            }
            0x88 => {
                if reader.remaining() < 2 {
                    return Err(format!("malformed COMENT at {position:#x}"));
                }
                let _attributes = reader.byte()?;
                let class = reader.byte()?;
                let contents = reader.rest();
                comments.push(OmfComment {
                    class,
                    bytes_hex: hex(contents),
                    printable: printable(contents),
                });
            }
            0x8c => {
                while reader.remaining() != 0 {
                    let name = reader.name()?;
                    let type_index = reader.index()?;
                    externals.push(OmfExternal {
                        index: u16::try_from(externals.len() + 1)
                            .map_err(|_| "too many OMF external names")?,
                        name,
                        type_index,
                    });
                }
            }
            0x90 | 0x91 => {
                let group_index = reader.index()?;
                let segment_index = reader.index()?;
                if group_index == 0 && segment_index == 0 {
                    let _frame = reader.word()?;
                }
                while reader.remaining() != 0 {
                    public_definitions.push(PublicDefinition {
                        name: reader.name()?,
                        group_index,
                        segment_index,
                        offset: if is_32_bit {
                            reader.dword()?
                        } else {
                            u32::from(reader.word()?)
                        },
                        type_index: reader.index()?,
                    });
                }
            }
            0x96 => {
                while reader.remaining() != 0 {
                    names.push(reader.name()?);
                }
            }
            0x98 | 0x99 => {
                let attributes = reader.byte()?;
                let alignment = attributes >> 5;
                let combination = (attributes >> 2) & 0x07;
                if matches!(alignment, 0 | 5) {
                    let _frame = reader.word()?;
                    let _offset = reader.byte()?;
                }
                if alignment == 6 {
                    return Err("LTL OMF segments are not supported".into());
                }
                let mut length = if is_32_bit {
                    reader.dword()?
                } else {
                    u32::from(reader.word()?)
                };
                if attributes & 0x02 != 0 && length == 0 {
                    length = if is_32_bit { u32::MAX } else { 65536 };
                }
                let name_index = reader.index()?;
                let class_index = reader.index()?;
                let overlay_index = reader.index()?;
                segments.push(OmfSegment {
                    index: u16::try_from(segments.len() + 1)
                        .map_err(|_| "too many OMF segments")?,
                    name: indexed_name(&names, name_index)?,
                    class_name: indexed_name(&names, class_index)?,
                    overlay_name: indexed_name(&names, overlay_index)?,
                    length,
                    alignment,
                    combination,
                });
            }
            0xa0 | 0xa1 => {
                let segment_index = reader.index()?;
                let offset = if is_32_bit {
                    reader.dword()?
                } else {
                    u32::from(reader.word()?)
                };
                data.push(DataRecord {
                    segment_index,
                    offset,
                    bytes: reader.rest().to_vec(),
                });
            }
            0x9c | 0x9d => {
                let preceding = data
                    .last()
                    .ok_or_else(|| format!("FIXUPP at {position:#x} has no preceding LEDATA"))?;
                fixups.extend(parse_fixupp(payload, preceding, &externals)?);
            }
            0x8a | 0x8b => {
                ended = true;
                position = record_end;
                break;
            }
            _ => {}
        }
        position = record_end;
    }

    if !ended {
        return Err("OMF object has no MODEND record".into());
    }
    if position != bytes.len() {
        return Err(format!(
            "unexpected bytes after MODEND at {position:#x} (object length {:#x})",
            bytes.len()
        ));
    }
    let module_name = module_name.ok_or("OMF object has no THEADR record")?;
    let publics = materialize_publics(public_definitions, &segments, &data, &fixups)?;
    let serializable_data = data
        .iter()
        .map(|record| OmfData {
            segment_index: record.segment_index,
            offset: record.offset,
            bytes_hex: hex(&record.bytes),
        })
        .collect();
    Ok(OmfObject {
        module_name,
        comments,
        names,
        segments,
        externals,
        publics,
        data: serializable_data,
        fixups,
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

    #[test]
    fn parses_public_ranges_and_external_pointer_fixup() {
        let mut object = Vec::new();
        object.extend(record(0x80, b"\x03x.c"));
        object.extend(record(0x96, b"\x00\x04TEXT\x04CODE"));
        object.extend(record(0x98, b"\x28\x08\x00\x02\x03\x01"));
        object.extend(record(0x8c, b"\x04CALL\x00"));
        object.extend(record(0x90, b"\x00\x01\x02_f\x00\x00\x00"));
        object.extend(record(
            0xa0,
            b"\x01\x00\x00\x9a\x00\x00\x00\x00\xcb\x90\x90",
        ));
        // Segment-relative 4-byte pointer at LEDATA offset one, frame=target,
        // secondary target=external #1.
        object.extend(record(0x9c, b"\xcc\x01\x56\x01"));
        object.extend(record(0x8a, b"\x00"));

        let parsed = parse_omf_object(&object).unwrap();
        assert_eq!(parsed.module_name, "x.c");
        assert_eq!(parsed.segments[0].name, "TEXT");
        assert_eq!(parsed.externals[0].name, "CALL");
        assert_eq!(parsed.publics[0].name, "_f");
        assert_eq!(
            parsed.publics[0].bytes_hex.as_deref(),
            Some("9a 00 00 00 00 cb 90 90")
        );
        assert_eq!(parsed.publics[0].fixups[0].segment_offset, 1);
        assert_eq!(parsed.publics[0].fixups[0].width_bytes, 4);
        assert_eq!(
            parsed.publics[0].fixups[0].target_name.as_deref(),
            Some("CALL")
        );
    }

    #[test]
    fn comparison_masks_only_declared_fixup_bytes() {
        let mut object = Vec::new();
        object.extend(record(0x80, b"\x03x.c"));
        object.extend(record(0x96, b"\x00\x04TEXT\x04CODE"));
        object.extend(record(0x98, b"\x28\x08\x00\x02\x03\x01"));
        object.extend(record(0x8c, b"\x04CALL\x00"));
        object.extend(record(0x90, b"\x00\x01\x02_f\x00\x00\x00"));
        object.extend(record(
            0xa0,
            b"\x01\x00\x00\x9a\x00\x00\x00\x00\xcb\x90\x90",
        ));
        object.extend(record(0x9c, b"\xcc\x01\x56\x01"));
        object.extend(record(0x8a, b"\x00"));
        let parsed = parse_omf_object(&object).unwrap();

        let image = [0x9a, 0x11, 0x22, 0x33, 0x44, 0xcb, 0x90, 0x90];
        let comparison = compare_public(&parsed, "_f", &image, 0, &HashSet::from([3])).unwrap();
        assert!(comparison.relocation_aware_match);
        assert_eq!(comparison.compared_bytes, 4);
        assert_eq!(comparison.linker_selected_bytes, 4);
        assert_eq!(comparison.fixups[0].executable_value_le, 0x4433_2211);
        assert_eq!(comparison.fixups[0].mz_relocation_offsets, vec![3]);

        let mut mismatch = image;
        mismatch[5] = 0xc3;
        let comparison = compare_public(&parsed, "_f", &mismatch, 0, &HashSet::new()).unwrap();
        assert!(!comparison.relocation_aware_match);
        assert_eq!(comparison.mismatches[0].public_offset, 5);
    }

    #[test]
    fn comparison_normalizes_tlink_same_segment_far_call_relaxation() {
        let mut object = Vec::new();
        object.extend(record(0x80, b"\x03x.c"));
        object.extend(record(0x96, b"\x00\x04TEXT\x04CODE"));
        object.extend(record(0x98, b"\x28\x08\x00\x02\x03\x01"));
        object.extend(record(0x8c, b"\x04CALL\x00"));
        object.extend(record(0x90, b"\x00\x01\x02_f\x00\x00\x00"));
        object.extend(record(
            0xa0,
            b"\x01\x00\x00\x55\x9a\x00\x00\x00\x00\xcb\x90",
        ));
        // Pointer field at public offset two, immediately after CALL ptr16:16.
        object.extend(record(0x9c, b"\xcc\x02\x56\x01"));
        object.extend(record(0x8a, b"\x00"));
        let parsed = parse_omf_object(&object).unwrap();

        // TLINK has shortened the five-byte far call to a four-byte
        // same-segment far call. The rel16 target is image offset seven.
        let image = [0x55, 0x0e, 0xe8, 0x02, 0x00, 0xcb, 0x90, 0xcc];
        let comparison = compare_public(&parsed, "_f", &image, 0, &HashSet::new()).unwrap();
        assert!(comparison.relocation_aware_match);
        assert_eq!(comparison.bytes, 7);
        assert_eq!(comparison.compared_bytes, 3);
        assert_eq!(comparison.linker_selected_bytes, 4);
        assert_eq!(comparison.object_bytes_hex, "55 9a 00 00 00 00 cb 90");
        assert_eq!(comparison.executable_bytes_hex, "55 0e e8 02 00 cb 90");
        assert_eq!(comparison.fixups.len(), 1);
        assert_eq!(comparison.fixups[0].public_offset, 1);
        assert_eq!(comparison.fixups[0].location, "relaxed_far_call");
        assert_eq!(comparison.fixups[0].target_name.as_deref(), Some("CALL"));
        assert_eq!(comparison.fixups[0].executable_value_le, 7);
    }

    #[test]
    fn relaxation_updates_a_short_branch_that_crosses_the_removed_byte() {
        let mut object = Vec::new();
        object.extend(record(0x80, b"\x03x.c"));
        object.extend(record(0x96, b"\x00\x04TEXT\x04CODE"));
        object.extend(record(0x98, b"\x28\x08\x00\x02\x03\x01"));
        object.extend(record(0x8c, b"\x04CALL\x00"));
        object.extend(record(0x90, b"\x00\x01\x02_f\x00\x00\x00"));
        object.extend(record(
            0xa0,
            b"\x01\x00\x00\x74\x05\x9a\x00\x00\x00\x00\xcb",
        ));
        object.extend(record(0x9c, b"\xcc\x03\x56\x01"));
        object.extend(record(0x8a, b"\x00"));
        let parsed = parse_omf_object(&object).unwrap();

        // The branch originally skipped a five-byte far call. After TLINK
        // removes one byte, it skips four bytes instead.
        let image = [0x74, 0x04, 0x0e, 0xe8, 0x01, 0x00, 0xcb, 0x90];
        let comparison = compare_public(&parsed, "_f", &image, 0, &HashSet::new()).unwrap();
        assert!(comparison.relocation_aware_match);
        assert_eq!(comparison.executable_bytes_hex, "74 04 0e e8 01 00 cb");
        assert!(comparison.mismatches.is_empty());
    }

    #[test]
    fn comparison_normalizes_tlink_conditional_jump_shortening() {
        let mut object = Vec::new();
        object.extend(record(0x80, b"\x03x.c"));
        object.extend(record(0x96, b"\x00\x04TEXT\x04CODE"));
        object.extend(record(0x98, b"\x28\x0b\x00\x02\x03\x01"));
        object.extend(record(0x8c, b"\x04CALL\x00"));
        object.extend(record(0x90, b"\x00\x01\x02_f\x00\x00\x00"));
        object.extend(record(
            0xa0,
            b"\x01\x00\x00\x7e\x03\xe9\x05\x00\x9a\x00\x00\x00\x00\xcb",
        ));
        // Pointer field at public offset six, immediately after CALL ptr16:16.
        object.extend(record(0x9c, b"\xcc\x06\x56\x01"));
        object.extend(record(0x8a, b"\x00"));
        let parsed = parse_omf_object(&object).unwrap();

        // The near JMP originally targets RET at object offset ten. TLINK
        // shortens both the conditional sequence (five bytes to two) and the
        // far call (five bytes to four), putting RET at linked offset six.
        let image = [0x7f, 0x04, 0x0e, 0xe8, 0x01, 0x00, 0xcb, 0xcc];
        let comparison = compare_public(&parsed, "_f", &image, 0, &HashSet::new()).unwrap();
        assert!(comparison.relocation_aware_match);
        assert_eq!(comparison.bytes, 7);
        assert_eq!(comparison.compared_bytes, 3);
        assert_eq!(comparison.linker_selected_bytes, 4);
        assert_eq!(comparison.executable_bytes_hex, "7f 04 0e e8 01 00 cb");
        assert!(comparison.mismatches.is_empty());
    }
}
