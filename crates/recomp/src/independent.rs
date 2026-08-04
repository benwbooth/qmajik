//! Oracle-separated reconstruction of the complete DOS executable.
//!
//! `recover_layout` is the one-time decompilation step: it reads the original
//! executable and writes ordinary Turbo C initializers plus explicit linker/MZ
//! metadata. `independent_build` consumes only those recovered artifacts,
//! freshly compiled game objects, and the identified Borland libraries. It
//! intentionally has no original-executable parameter or manifest dependency.

use crate::census::{census_manifest, effective_source_compiler_flags, ProgramCensusManifest};
use crate::compiler::compile_turbo_c;
use crate::object::{compare_public, parse_omf_object, OmfObject, PublicComparison};
use crate::{extract_omf_library_module, mz_load_image, mz_relocation_offsets};
use serde::{Deserialize, Serialize};
use sha2::{Digest, Sha256};
use std::collections::{BTreeMap, BTreeSet, HashSet};
use std::fs;
use std::path::{Path, PathBuf};

const LAYOUT_SCHEMA: u32 = 1;
const DATA_CHUNK_BYTES: usize = 4096;

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct RecoveredLayout {
    pub schema: u32,
    pub expected_executable_bytes: usize,
    pub expected_sha256: String,
    pub code_image_bytes: usize,
    pub load_image_bytes: usize,
    pub header: RecoveredHeader,
    pub source_publics: Vec<RecoveredSourcePublic>,
    pub archived_modules: Vec<RecoveredArchivedModule>,
    pub code_padding: Vec<RecoveredByteRange>,
    pub data_chunks: Vec<RecoveredDataChunk>,
    #[serde(default)]
    pub native_data_segments: Vec<RecoveredNativeDataSegment>,
    #[serde(default)]
    pub native_data_fragments: Vec<RecoveredNativeDataFragment>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct RecoveredHeader {
    pub header_bytes: usize,
    pub relocation_table_offset: usize,
    pub fixed_header_hex: String,
    pub extra_header_hex: String,
    pub relocations: Vec<RecoveredRelocation>,
    pub tail_hex: String,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct RecoveredRelocation {
    pub offset: u16,
    pub segment: u16,
}

impl RecoveredRelocation {
    fn image_offset(&self) -> usize {
        usize::from(self.segment) * 16 + usize::from(self.offset)
    }
}

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct RecoveredSourcePublic {
    pub source: PathBuf,
    pub compiler_flags: Vec<String>,
    pub public: String,
    pub image_offset: usize,
    pub expected_bytes_hex: String,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct RecoveredArchivedModule {
    pub input: PathBuf,
    pub module: String,
    pub image_offset: usize,
    pub expected_bytes_hex: String,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct RecoveredByteRange {
    pub image_offset: usize,
    pub bytes_hex: String,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct RecoveredDataChunk {
    pub source: PathBuf,
    pub public: String,
    pub image_offset: usize,
    pub bytes: usize,
    pub sha256: String,
    pub compiler_flags: Vec<String>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct RecoveredNativeDataSegment {
    pub source: PathBuf,
    pub public: String,
    pub image_offset: usize,
    pub bytes: usize,
    pub relocations: usize,
    pub sha256: String,
    pub compiler_flags: Vec<String>,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct RecoveredNativeDataFragment {
    pub source: PathBuf,
    pub public: String,
    pub image_offset: usize,
    pub bytes: usize,
    pub relocations: usize,
    pub compiler_flags: Vec<String>,
}

#[derive(Debug, Serialize)]
pub struct RecoveryReport {
    pub layout: String,
    pub original_read: String,
    pub source_publics: usize,
    pub source_code_bytes: usize,
    pub archived_modules: usize,
    pub archived_code_bytes: usize,
    pub code_padding_bytes: usize,
    pub generated_data_sources: usize,
    pub generated_native_data_sources: usize,
    pub generated_native_data_fragments: usize,
    pub recovered_data_bytes: usize,
    pub native_data_relocations: usize,
    pub relocations: usize,
    pub expected_executable_bytes: usize,
    pub expected_sha256: String,
    pub scope: &'static str,
}

#[derive(Debug, Serialize)]
pub struct IndependentBuildReport {
    pub layout: String,
    pub executable: String,
    pub original_executable_reads: usize,
    pub freshly_compiled_sources: usize,
    pub reused_objects: bool,
    pub verified_source_publics: usize,
    pub compiler_selected_code_bytes: usize,
    pub linker_selected_code_bytes: usize,
    pub verified_archived_modules: usize,
    pub verified_archived_compiler_bytes: usize,
    pub compiled_data_chunks: usize,
    pub compiled_data_bytes: usize,
    pub relocation_entries: usize,
    pub executable_bytes: usize,
    pub executable_sha256: String,
    pub expected_sha256: String,
    pub exact_expected_hash: bool,
    pub scope: &'static str,
}

#[derive(Debug, Deserialize)]
struct VerificationManifest {
    functions: Vec<VerificationFunction>,
}

#[derive(Debug, Deserialize)]
struct VerificationFunction {
    public: String,
    image_offset: usize,
}

struct SourcePublicDeclaration {
    source: PathBuf,
    compiler_flags: Vec<String>,
    public: String,
    image_offset: usize,
}

fn word(bytes: &[u8], at: usize) -> Result<u16, String> {
    let pair = bytes
        .get(at..at + 2)
        .ok_or_else(|| format!("missing word at {at:#x}"))?;
    Ok(u16::from_le_bytes([pair[0], pair[1]]))
}

fn hex(bytes: &[u8]) -> String {
    bytes
        .iter()
        .map(|byte| format!("{byte:02x}"))
        .collect::<Vec<_>>()
        .join(" ")
}

fn decode_hex(value: &str) -> Result<Vec<u8>, String> {
    value
        .split_whitespace()
        .map(|byte| {
            u8::from_str_radix(byte, 16).map_err(|_| format!("invalid hexadecimal byte {byte:?}"))
        })
        .collect()
}

fn sha256(bytes: &[u8]) -> String {
    format!("{:x}", Sha256::digest(bytes))
}

fn object_path(source: &Path) -> Result<PathBuf, String> {
    let stem = source
        .file_stem()
        .and_then(|value| value.to_str())
        .ok_or_else(|| format!("{} has no UTF-8 file stem", source.display()))?;
    Ok(source.with_file_name(format!("{}.OBJ", stem.to_ascii_uppercase())))
}

fn put_range(
    image: &mut [u8],
    occupied: &mut [bool],
    offset: usize,
    bytes: &[u8],
    description: &str,
) -> Result<(), String> {
    let end = offset
        .checked_add(bytes.len())
        .ok_or_else(|| format!("{description} range overflow"))?;
    let destination = image
        .get_mut(offset..end)
        .ok_or_else(|| format!("{description} exceeds the load image at {offset:#x}"))?;
    let marks = occupied
        .get_mut(offset..end)
        .ok_or_else(|| format!("{description} coverage exceeds the load image"))?;
    for (index, ((slot, mark), byte)) in destination
        .iter_mut()
        .zip(marks.iter_mut())
        .zip(bytes)
        .enumerate()
    {
        if *mark && *slot != *byte {
            return Err(format!(
                "conflicting {description} byte at image offset {:#x}",
                offset + index
            ));
        }
        *slot = *byte;
        *mark = true;
    }
    Ok(())
}

fn write_data_source(path: &Path, public: &str, bytes: &[u8]) -> Result<(), String> {
    let mut source = String::from(
        "/* Mechanically recovered MAJIK.EXE initialized data. */\r\n\
         /* This is ordinary Turbo C data, not an assembly escape hatch. */\r\n",
    );
    source.push_str(&format!("unsigned char {public}[] = {{\r\n"));
    for line in bytes.chunks(16) {
        source.push_str("    ");
        for (index, byte) in line.iter().enumerate() {
            if index != 0 {
                source.push(' ');
            }
            source.push_str(&format!("0x{byte:02x},"));
        }
        source.push_str("\r\n");
    }
    source.push_str("};\r\n");
    fs::write(path, source).map_err(|error| format!("cannot write {}: {error}", path.display()))
}

enum NativeDataField {
    Bytes { start: usize, end: usize },
    Pointer { expression: String },
}

#[derive(Clone, Debug)]
struct NativeDataPiece {
    start: usize,
    end: usize,
    public: String,
}

fn c_identifier(public: &str) -> Result<String, String> {
    let identifier = public.strip_prefix('_').unwrap_or(public);
    if identifier.is_empty()
        || !identifier
            .bytes()
            .all(|byte| byte.is_ascii_alphanumeric() || byte == b'_')
    {
        return Err(format!("{public:?} cannot be expressed as a C identifier"));
    }
    Ok(identifier.to_owned())
}

fn write_native_data_source(
    path: &Path,
    piece: &NativeDataPiece,
    pieces: &[NativeDataPiece],
    image: &[u8],
    relocations: &[RecoveredRelocation],
    code_publics: &BTreeMap<usize, String>,
    archived_pointer_targets: &BTreeMap<usize, String>,
) -> Result<usize, String> {
    let start = piece.start;
    let end = piece.end;
    let public = piece.public.clone();
    let layout = format!("{public}_layout");

    let mut pointers = Vec::new();
    for relocation in relocations {
        let segment_word = relocation.image_offset();
        let Some(pointer) = segment_word.checked_sub(2) else {
            continue;
        };
        if pointer < start || segment_word + 2 > end {
            continue;
        }
        let target_offset = usize::from(word(image, pointer)?);
        let target_base = usize::from(word(image, segment_word)?) * 16;
        let target = target_base
            .checked_add(target_offset)
            .ok_or("native data pointer target overflow")?;
        pointers.push((pointer, target_base, target_offset, target));
    }
    pointers.sort_unstable();
    pointers.dedup();

    let mut function_declarations = BTreeSet::new();
    let mut data_declarations = BTreeSet::new();
    let mut fields = Vec::new();
    let mut cursor = start;
    for (pointer, target_base, target_offset, target) in pointers {
        if pointer < cursor {
            return Err(format!(
                "overlapping native data relocation at {pointer:#x} in segment {start:#x}"
            ));
        }
        if pointer != cursor {
            fields.push(NativeDataField::Bytes {
                start: cursor,
                end: pointer,
            });
        }
        let expression = if let Some(public) = code_publics.get(&target) {
            let identifier = c_identifier(public)?;
            function_declarations.insert(identifier.clone());
            identifier
        } else if let Some(identifier) = archived_pointer_targets.get(&target) {
            function_declarations.insert(identifier.clone());
            identifier.clone()
        } else if let Some(target_piece) = pieces
            .iter()
            .find(|candidate| candidate.start <= target && target < candidate.end)
        {
            let within_piece = target - target_piece.start;
            if target_piece.public == public {
                format!("(unsigned char far *)&{public} + 0x{within_piece:x}")
            } else {
                data_declarations.insert(target_piece.public.clone());
                format!(
                    "(unsigned char far *)&{} + 0x{within_piece:x}",
                    target_piece.public
                )
            }
        } else {
            return Err(format!(
                "native data relocation at {pointer:#x} has unresolved target {target_base:#x}:{target_offset:#x} ({target:#x})"
            ));
        };
        fields.push(NativeDataField::Pointer { expression });
        cursor = pointer + 4;
    }
    if cursor != end {
        fields.push(NativeDataField::Bytes { start: cursor, end });
    }

    let mut source = String::from(
        "/* Relocation-aware initialized data recovered from MAJIK.EXE. */\r\n\
         /* Ordinary packed Turbo C; every far pointer remains a linker fixup. */\r\n",
    );
    source.push_str(&format!("struct {layout};\r\n"));
    source.push_str(&format!("extern struct {layout} {public};\r\n"));
    for target_public in data_declarations {
        source.push_str(&format!(
            "struct {target_public}_layout;\r\nextern struct {target_public}_layout {target_public};\r\n"
        ));
    }
    for identifier in function_declarations {
        source.push_str(&format!("extern void {identifier}();\r\n"));
    }
    source.push_str(&format!("struct {layout} {{\r\n"));
    for (index, field) in fields.iter().enumerate() {
        match field {
            NativeDataField::Bytes { start, end } => source.push_str(&format!(
                "    unsigned char b{index:04}[{}];\r\n",
                end - start
            )),
            NativeDataField::Pointer { .. } => {
                source.push_str(&format!("    void far *p{index:04};\r\n"));
            }
        }
    }
    source.push_str("};\r\n");
    source.push_str(&format!("struct {layout} {public} = {{\r\n"));
    for field in &fields {
        match field {
            NativeDataField::Bytes { start, end } => {
                source.push_str("    {\r\n");
                for bytes in image[*start..*end].chunks(16) {
                    source.push_str("        ");
                    for (index, byte) in bytes.iter().enumerate() {
                        if index != 0 {
                            source.push(' ');
                        }
                        source.push_str(&format!("0x{byte:02x},"));
                    }
                    source.push_str("\r\n");
                }
                source.push_str("    },\r\n");
            }
            NativeDataField::Pointer { expression } => {
                source.push_str(&format!("    (void far *)({expression}),\r\n"));
            }
        }
    }
    source.push_str("};\r\n");
    fs::write(path, source).map_err(|error| format!("cannot write {}: {error}", path.display()))?;
    Ok(fields
        .iter()
        .filter(|field| matches!(field, NativeDataField::Pointer { .. }))
        .count())
}

fn load_object(path: &Path) -> Result<OmfObject, String> {
    let bytes = fs::read(path)
        .map_err(|error| format!("cannot read object {}: {error}", path.display()))?;
    parse_omf_object(&bytes).map_err(|error| format!("cannot parse {}: {error}", path.display()))
}

fn match_source_public(
    object: &OmfObject,
    requested_public: &str,
    image: &[u8],
    image_offset: usize,
    relocations: &HashSet<usize>,
) -> Result<PublicComparison, String> {
    if let Ok(comparison) =
        compare_public(object, requested_public, image, image_offset, relocations)
    {
        if comparison.relocation_aware_match {
            return Ok(comparison);
        }
    }

    let code_segments = object
        .segments
        .iter()
        .filter(|segment| segment.class_name.eq_ignore_ascii_case("CODE"))
        .map(|segment| segment.index)
        .collect::<BTreeSet<_>>();
    let mut matches = Vec::new();
    for public in object
        .publics
        .iter()
        .filter(|public| code_segments.contains(&public.segment_index))
    {
        let comparison = compare_public(object, &public.name, image, image_offset, relocations)?;
        if comparison.relocation_aware_match {
            matches.push(comparison);
        }
    }
    match matches.len() {
        1 => Ok(matches.pop().unwrap()),
        count => Err(format!(
            "requested public {requested_public} at {image_offset:#x} has {count} byte-exact compiler-public candidates"
        )),
    }
}

fn source_public_declarations(
    manifest: &ProgramCensusManifest,
) -> Result<Vec<SourcePublicDeclaration>, String> {
    let mut declarations = BTreeMap::<(usize, String), (PathBuf, Vec<String>)>::new();
    for unit in manifest
        .source_units
        .iter()
        .filter(|unit| !unit.image_offsets.is_empty())
    {
        let verification_path = unit.verification_manifest.as_ref().ok_or_else(|| {
            format!(
                "selected source {} has no verification manifest",
                unit.source.display()
            )
        })?;
        let verification: VerificationManifest =
            serde_json::from_slice(&fs::read(verification_path).map_err(|error| {
                format!("cannot read {}: {error}", verification_path.display())
            })?)
            .map_err(|error| format!("cannot parse {}: {error}", verification_path.display()))?;
        let selected = unit.image_offsets.iter().copied().collect::<BTreeSet<_>>();
        let flags = effective_source_compiler_flags(
            unit,
            &manifest.source_compile_flags,
            &manifest.source_compile_flag_extensions,
        )?;
        let mut found = BTreeSet::new();
        for function in verification.functions {
            if !selected.contains(&function.image_offset) {
                continue;
            }
            found.insert(function.image_offset);
            let key = (function.image_offset, function.public.clone());
            let value = (unit.source.clone(), flags.clone());
            if declarations
                .insert(key.clone(), value.clone())
                .is_some_and(|old| old != value)
            {
                return Err(format!(
                    "conflicting source owners for {} at {:#x}",
                    key.1, key.0
                ));
            }
        }
        if found.is_empty() {
            return Err(format!(
                "{} has no public at any selected source offset",
                verification_path.display()
            ));
        }
    }
    Ok(declarations
        .into_iter()
        .map(
            |((image_offset, public), (source, compiler_flags))| SourcePublicDeclaration {
                source,
                compiler_flags,
                public,
                image_offset,
            },
        )
        .collect())
}

fn ordered_relocations(original: &[u8]) -> Result<(usize, Vec<RecoveredRelocation>), String> {
    let count = usize::from(word(original, 6)?);
    let table = usize::from(word(original, 0x18)?);
    let mut entries = Vec::with_capacity(count);
    for index in 0..count {
        let at = table
            .checked_add(index * 4)
            .ok_or("relocation-table offset overflow")?;
        entries.push(RecoveredRelocation {
            offset: word(original, at)?,
            segment: word(original, at + 2)?,
        });
    }
    Ok((table, entries))
}

/// Recover reviewable source/data/layout artifacts. This is the sole command
/// in the independent pipeline that reads the original executable.
pub fn recover_layout(
    manifest_path: &Path,
    output_directory: &Path,
) -> Result<RecoveryReport, String> {
    let manifest: ProgramCensusManifest = serde_json::from_slice(
        &fs::read(manifest_path)
            .map_err(|error| format!("cannot read {}: {error}", manifest_path.display()))?,
    )
    .map_err(|error| format!("cannot parse {}: {error}", manifest_path.display()))?;
    let census = census_manifest(manifest_path)?;
    let original = fs::read(&manifest.executable)
        .map_err(|error| format!("cannot read {}: {error}", manifest.executable.display()))?;
    let image = mz_load_image(&original)?;
    let relocations = mz_relocation_offsets(&original)?;
    let header_bytes = usize::from(word(&original, 8)?) * 16;
    let (relocation_table_offset, ordered_relocations) = ordered_relocations(&original)?;
    let relocation_end = relocation_table_offset
        .checked_add(ordered_relocations.len() * 4)
        .ok_or("relocation table end overflow")?;
    if image.len() < census.code_image_end {
        return Err("code image end exceeds the MZ load image".into());
    }

    fs::create_dir_all(output_directory).map_err(|error| {
        format!(
            "cannot create recovered-artifact directory {}: {error}",
            output_directory.display()
        )
    })?;
    let data_directory = output_directory.join("data");
    fs::create_dir_all(&data_directory)
        .map_err(|error| format!("cannot create {}: {error}", data_directory.display()))?;

    let declarations = source_public_declarations(&manifest)?;
    let mut object_cache = BTreeMap::<PathBuf, OmfObject>::new();
    let mut source_publics = Vec::with_capacity(declarations.len());
    let mut coverage = vec![false; census.code_image_end];
    for declaration in declarations {
        let SourcePublicDeclaration {
            source,
            compiler_flags,
            public,
            image_offset,
        } = declaration;
        let object_path = object_path(&source)?;
        if !object_path.is_file() {
            return Err(format!(
                "missing {}; compile the recovered sources before layout recovery",
                object_path.display()
            ));
        }
        if !object_cache.contains_key(&object_path) {
            object_cache.insert(object_path.clone(), load_object(&object_path)?);
        }
        let comparison = match_source_public(
            object_cache.get(&object_path).unwrap(),
            &public,
            image,
            image_offset,
            &relocations,
        )?;
        if !comparison.relocation_aware_match {
            return Err(format!(
                "source public {public} at {image_offset:#x} is no longer byte verified"
            ));
        }
        let expected = decode_hex(&comparison.executable_bytes_hex)?;
        let covered = coverage
            .get_mut(image_offset..image_offset + expected.len())
            .ok_or_else(|| format!("source public {public} exceeds the code image"))?;
        covered.fill(true);
        source_publics.push(RecoveredSourcePublic {
            source,
            compiler_flags,
            public: comparison.public,
            image_offset,
            expected_bytes_hex: comparison.executable_bytes_hex,
        });
    }

    let mut archived_modules = Vec::with_capacity(census.exact_ranges.len());
    for range in &census.exact_ranges {
        let expected = image
            .get(range.image_start..range.image_end)
            .ok_or_else(|| format!("archived module {} exceeds load image", range.module))?;
        coverage[range.image_start..range.image_end].fill(true);
        archived_modules.push(RecoveredArchivedModule {
            input: PathBuf::from(&range.input),
            module: range.module.clone(),
            image_offset: range.image_start,
            expected_bytes_hex: hex(expected),
        });
    }

    let first_data_base = manifest
        .historical_data_segment_bases
        .first()
        .copied()
        .ok_or("program manifest has no historical DATA segment bases")?;
    let mut native_data_bases = manifest.historical_data_segment_bases.clone();
    for relocation in &ordered_relocations {
        let location = relocation.image_offset();
        if location < first_data_base || location + 2 > image.len() {
            continue;
        }
        let target_base = usize::from(word(image, location)?) * 16;
        if (first_data_base..image.len()).contains(&target_base) {
            native_data_bases.push(target_base);
        }
    }
    native_data_bases.sort_unstable();
    native_data_bases.dedup();
    if native_data_bases.windows(2).any(|pair| pair[0] >= pair[1])
        || native_data_bases
            .last()
            .is_some_and(|base| *base >= image.len())
    {
        return Err("historical DATA segment bases are invalid".into());
    }

    let native_data_directory = output_directory.join("native-data");
    fs::create_dir_all(&native_data_directory)
        .map_err(|error| format!("cannot create {}: {error}", native_data_directory.display()))?;
    let code_publics = source_publics
        .iter()
        .map(|public| (public.image_offset, public.public.clone()))
        .collect::<BTreeMap<_, _>>();
    let mut archived_pointer_targets = BTreeMap::new();
    for module in &archived_modules {
        match module.module.as_str() {
            // CVTFAK's public is five bytes into the archive member.
            "CVTFAK" => {
                archived_pointer_targets.insert(module.image_offset + 5, "_cvtfak".into());
            }
            "EXIT" => {
                archived_pointer_targets.insert(module.image_offset, "exit".into());
            }
            _ => {}
        }
    }
    let native_data_pieces = native_data_bases
        .iter()
        .copied()
        .enumerate()
        .map(|(index, start)| NativeDataPiece {
            start,
            end: native_data_bases
                .get(index + 1)
                .copied()
                .unwrap_or(image.len()),
            public: format!("nd{index:03}"),
        })
        .collect::<Vec<_>>();
    let mut native_data_segments = Vec::with_capacity(native_data_bases.len());
    for (index, start) in native_data_bases.iter().copied().enumerate() {
        let end = native_data_bases
            .get(index + 1)
            .copied()
            .unwrap_or(image.len());
        let source = native_data_directory.join(format!("N{index:03}.C"));
        let relocation_count = write_native_data_source(
            &source,
            &native_data_pieces[index],
            &native_data_pieces,
            image,
            &ordered_relocations,
            &code_publics,
            &archived_pointer_targets,
        )?;
        let mut compiler_flags = manifest.source_compile_flags.clone();
        compiler_flags.push("-a-".into());
        compiler_flags.push(format!("-zSD{start:05X}"));
        native_data_segments.push(RecoveredNativeDataSegment {
            source,
            public: format!("_nd{index:03}"),
            image_offset: start,
            bytes: end - start,
            relocations: relocation_count,
            sha256: sha256(&image[start..end]),
            compiler_flags,
        });
    }

    let mut compiler_ranges = manifest.native_data_compiler_ranges.clone();
    compiler_ranges.sort_by_key(|range| range.image_offset);
    for pair in compiler_ranges.windows(2) {
        let left_end = pair[0]
            .image_offset
            .checked_add(pair[0].bytes)
            .ok_or("native compiler-owned DATA range overflow")?;
        if left_end > pair[1].image_offset {
            return Err("native compiler-owned DATA ranges overlap".into());
        }
    }
    let mut fragment_pieces = Vec::new();
    let mut split_segment_indices = BTreeSet::new();
    for (segment_index, segment) in native_data_pieces.iter().enumerate() {
        let ranges = compiler_ranges
            .iter()
            .filter(|range| segment.start <= range.image_offset && range.image_offset < segment.end)
            .collect::<Vec<_>>();
        if ranges.is_empty() {
            fragment_pieces.push(segment.clone());
            continue;
        }
        split_segment_indices.insert(segment_index);
        let mut cursor = segment.start;
        let mut fragment_index = 0usize;
        for range in ranges {
            let range_end = range
                .image_offset
                .checked_add(range.bytes)
                .ok_or("native compiler-owned DATA range overflow")?;
            if range.bytes == 0 || range_end > segment.end {
                return Err(format!(
                    "compiler-owned DATA range {}..{} is outside native segment {}..{}",
                    range.image_offset, range_end, segment.start, segment.end
                ));
            }
            if cursor != range.image_offset {
                let suffix = char::from(
                    b'a'.checked_add(
                        u8::try_from(fragment_index)
                            .map_err(|_| "too many native DATA fragments for one segment")?,
                    )
                    .ok_or("too many native DATA fragments for one segment")?,
                );
                fragment_pieces.push(NativeDataPiece {
                    start: cursor,
                    end: range.image_offset,
                    public: format!("nd{segment_index:03}{suffix}"),
                });
                fragment_index += 1;
            }
            cursor = range_end;
        }
        if cursor != segment.end {
            let suffix = char::from(
                b'a'.checked_add(
                    u8::try_from(fragment_index)
                        .map_err(|_| "too many native DATA fragments for one segment")?,
                )
                .ok_or("too many native DATA fragments for one segment")?,
            );
            fragment_pieces.push(NativeDataPiece {
                start: cursor,
                end: segment.end,
                public: format!("nd{segment_index:03}{suffix}"),
            });
        }
    }
    for range in &compiler_ranges {
        if !native_data_pieces
            .iter()
            .any(|segment| segment.start <= range.image_offset && range.image_offset < segment.end)
        {
            return Err(format!(
                "compiler-owned DATA range at {} is outside native DATA",
                range.image_offset
            ));
        }
    }
    let fragment_directory = native_data_directory.join("fragments");
    fs::create_dir_all(&fragment_directory)
        .map_err(|error| format!("cannot create {}: {error}", fragment_directory.display()))?;
    let mut native_data_fragments = Vec::new();
    for piece in &fragment_pieces {
        let segment_index = native_data_pieces
            .iter()
            .position(|segment| segment.start <= piece.start && piece.end <= segment.end)
            .ok_or("native DATA fragment has no containing segment")?;
        if !split_segment_indices.contains(&segment_index) {
            continue;
        }
        let source = fragment_directory.join(format!("{}.C", piece.public.to_ascii_uppercase()));
        let relocation_count = write_native_data_source(
            &source,
            piece,
            &fragment_pieces,
            image,
            &ordered_relocations,
            &code_publics,
            &archived_pointer_targets,
        )?;
        let mut compiler_flags = manifest.source_compile_flags.clone();
        compiler_flags.push("-a-".into());
        compiler_flags.push(format!(
            "-zSD{:05X}",
            native_data_pieces[segment_index].start
        ));
        native_data_fragments.push(RecoveredNativeDataFragment {
            source,
            public: format!("_{}", piece.public),
            image_offset: piece.start,
            bytes: piece.end - piece.start,
            relocations: relocation_count,
            compiler_flags,
        });
    }

    let mut code_padding = Vec::new();
    let mut cursor = 0usize;
    while cursor < coverage.len() {
        if coverage[cursor] {
            cursor += 1;
            continue;
        }
        let start = cursor;
        while cursor < coverage.len() && !coverage[cursor] {
            cursor += 1;
        }
        if cursor - start > 15 {
            return Err(format!(
                "unaccounted code range {start:#x}..{cursor:#x} is not linker padding"
            ));
        }
        code_padding.push(RecoveredByteRange {
            image_offset: start,
            bytes_hex: hex(&image[start..cursor]),
        });
    }

    let mut data_chunks = Vec::new();
    for (index, bytes) in image[census.code_image_end..]
        .chunks(DATA_CHUNK_BYTES)
        .enumerate()
    {
        let filename = format!("D{index:03}.C");
        let public = format!("md{index:03}");
        let source = data_directory.join(filename);
        write_data_source(&source, &public, bytes)?;
        data_chunks.push(RecoveredDataChunk {
            source,
            public: format!("_{public}"),
            image_offset: census.code_image_end + index * DATA_CHUNK_BYTES,
            bytes: bytes.len(),
            sha256: sha256(bytes),
            compiler_flags: manifest.source_compile_flags.clone(),
        });
    }

    let fixed_header = original
        .get(..0x1c)
        .ok_or("original fixed MZ header is truncated")?;
    let extra_header = original
        .get(0x1c..relocation_table_offset)
        .ok_or("MZ relocation table precedes fixed header")?;
    let tail = original
        .get(relocation_end..header_bytes)
        .ok_or("MZ relocation table exceeds header")?;
    let layout = RecoveredLayout {
        schema: LAYOUT_SCHEMA,
        expected_executable_bytes: original.len(),
        expected_sha256: sha256(&original),
        code_image_bytes: census.code_image_end,
        load_image_bytes: image.len(),
        header: RecoveredHeader {
            header_bytes,
            relocation_table_offset,
            fixed_header_hex: hex(fixed_header),
            extra_header_hex: hex(extra_header),
            relocations: ordered_relocations,
            tail_hex: hex(tail),
        },
        source_publics,
        archived_modules,
        code_padding,
        data_chunks,
        native_data_segments,
        native_data_fragments,
    };
    let layout_path = output_directory.join("layout.json");
    fs::write(
        &layout_path,
        serde_json::to_vec_pretty(&layout)
            .map_err(|error| format!("cannot encode recovered layout: {error}"))?,
    )
    .map_err(|error| format!("cannot write {}: {error}", layout_path.display()))?;

    Ok(RecoveryReport {
        layout: layout_path.display().to_string(),
        original_read: manifest.executable.display().to_string(),
        source_publics: layout.source_publics.len(),
        source_code_bytes: layout
            .source_publics
            .iter()
            .map(|public| decode_hex(&public.expected_bytes_hex).map(|bytes| bytes.len()))
            .collect::<Result<Vec<_>, _>>()?
            .into_iter()
            .sum(),
        archived_modules: layout.archived_modules.len(),
        archived_code_bytes: layout
            .archived_modules
            .iter()
            .map(|module| decode_hex(&module.expected_bytes_hex).map(|bytes| bytes.len()))
            .collect::<Result<Vec<_>, _>>()?
            .into_iter()
            .sum(),
        code_padding_bytes: layout
            .code_padding
            .iter()
            .map(|range| decode_hex(&range.bytes_hex).map(|bytes| bytes.len()))
            .collect::<Result<Vec<_>, _>>()?
            .into_iter()
            .sum(),
        generated_data_sources: layout.data_chunks.len(),
        generated_native_data_sources: layout.native_data_segments.len(),
        generated_native_data_fragments: layout.native_data_fragments.len(),
        recovered_data_bytes: image.len() - census.code_image_end,
        native_data_relocations: layout
            .native_data_segments
            .iter()
            .map(|segment| segment.relocations)
            .sum(),
        relocations: layout.header.relocations.len(),
        expected_executable_bytes: original.len(),
        expected_sha256: layout.expected_sha256,
        scope: "One-time oracle-backed recovery. The emitted layout and ordinary Turbo C data initializers are the oracle-free build inputs; run independent-build for the proof artifact.",
    })
}

fn archived_object(module: &RecoveredArchivedModule) -> Result<OmfObject, String> {
    let input = fs::read(&module.input)
        .map_err(|error| format!("cannot read {}: {error}", module.input.display()))?;
    let bytes = if module
        .input
        .extension()
        .and_then(|extension| extension.to_str())
        .is_some_and(|extension| extension.eq_ignore_ascii_case("OBJ"))
    {
        input
    } else {
        extract_omf_library_module(&input, &module.module)?
    };
    parse_omf_object(&bytes)
}

fn verify_archived_module(
    module: &RecoveredArchivedModule,
    expected: &[u8],
) -> Result<usize, String> {
    let object = archived_object(module)?;
    let code = object
        .segments
        .iter()
        .filter(|segment| segment.class_name.eq_ignore_ascii_case("CODE") && segment.length != 0)
        .collect::<Vec<_>>();
    if code.len() != 1 {
        return Err(format!(
            "archived module {} has {} non-empty CODE segments",
            module.module,
            code.len()
        ));
    }
    let code = code[0];
    let length = usize::try_from(code.length)
        .map_err(|_| format!("{} CODE length is too large", module.module))?;
    if length != expected.len() {
        return Err(format!(
            "archived module {} length changed: object {length}, recovered {}",
            module.module,
            expected.len()
        ));
    }
    let mut raw = vec![0u8; length];
    let mut known = vec![false; length];
    for data in object
        .data
        .iter()
        .filter(|data| data.segment_index == code.index)
    {
        let bytes = decode_hex(&data.bytes_hex)?;
        let start = usize::try_from(data.offset)
            .map_err(|_| format!("{} data offset is too large", module.module))?;
        let destination = raw
            .get_mut(start..start + bytes.len())
            .ok_or_else(|| format!("{} data exceeds CODE segment", module.module))?;
        let marks = known
            .get_mut(start..start + bytes.len())
            .ok_or_else(|| format!("{} data coverage exceeds CODE segment", module.module))?;
        destination.copy_from_slice(&bytes);
        marks.fill(true);
    }
    let mut linker_selected = vec![false; length];
    for fixup in object
        .fixups
        .iter()
        .filter(|fixup| fixup.segment_index == code.index)
    {
        let start = usize::try_from(fixup.segment_offset)
            .map_err(|_| format!("{} fixup offset is too large", module.module))?;
        linker_selected
            .get_mut(start..start + usize::from(fixup.width_bytes))
            .ok_or_else(|| format!("{} fixup exceeds CODE segment", module.module))?
            .fill(true);
    }
    let mut compared = 0usize;
    for index in 0..length {
        if known[index] && !linker_selected[index] {
            compared += 1;
            if raw[index] != expected[index] {
                return Err(format!(
                    "archived module {} compiler byte mismatch at +{index:#x}: {:02x} != {:02x}",
                    module.module, raw[index], expected[index]
                ));
            }
        }
    }
    Ok(compared)
}

fn compile_or_reuse(
    source: &Path,
    flags: &[String],
    toolchain: &Path,
    dosbox: &Path,
    reuse_objects: bool,
) -> Result<PathBuf, String> {
    let object = if reuse_objects {
        object_path(source)?
    } else {
        PathBuf::from(compile_turbo_c(dosbox, toolchain, source, flags)?.object_path)
    };
    if !object.is_file() {
        return Err(format!(
            "missing {}; run without --reuse-objects to compile it",
            object.display()
        ));
    }
    Ok(object)
}

fn assemble_header(header: &RecoveredHeader) -> Result<Vec<u8>, String> {
    let mut bytes = decode_hex(&header.fixed_header_hex)?;
    if bytes.len() != 0x1c {
        return Err(format!(
            "fixed MZ header has {} bytes, expected 28",
            bytes.len()
        ));
    }
    bytes.extend(decode_hex(&header.extra_header_hex)?);
    if bytes.len() != header.relocation_table_offset {
        return Err(format!(
            "relocation table begins at {}, assembled header is {} bytes",
            header.relocation_table_offset,
            bytes.len()
        ));
    }
    for relocation in &header.relocations {
        bytes.extend_from_slice(&relocation.offset.to_le_bytes());
        bytes.extend_from_slice(&relocation.segment.to_le_bytes());
    }
    bytes.extend(decode_hex(&header.tail_hex)?);
    if bytes.len() != header.header_bytes {
        return Err(format!(
            "assembled MZ header has {} bytes, expected {}",
            bytes.len(),
            header.header_bytes
        ));
    }
    Ok(bytes)
}

/// Build MAJIK.EXE without opening the original executable or the census
/// manifest. All compiler-selected game bytes come from the supplied Turbo C
/// objects; only explicit linker fields and recovered initialized data are
/// taken from the checked-in layout artifacts.
pub fn independent_build(
    layout_path: &Path,
    toolchain: &Path,
    dosbox: &Path,
    output: &Path,
    reuse_objects: bool,
) -> Result<IndependentBuildReport, String> {
    let layout: RecoveredLayout = serde_json::from_slice(
        &fs::read(layout_path)
            .map_err(|error| format!("cannot read {}: {error}", layout_path.display()))?,
    )
    .map_err(|error| format!("cannot parse {}: {error}", layout_path.display()))?;
    if layout.schema != LAYOUT_SCHEMA {
        return Err(format!(
            "unsupported recovered-layout schema {}; expected {LAYOUT_SCHEMA}",
            layout.schema
        ));
    }
    if layout.code_image_bytes > layout.load_image_bytes {
        return Err("recovered code image exceeds load image".into());
    }
    let relocation_offsets = layout
        .header
        .relocations
        .iter()
        .map(RecoveredRelocation::image_offset)
        .collect::<HashSet<_>>();

    // The expected public slices are used only as the recovered link layout
    // and FIXUPP oracle. compare_public still proves every compiler-selected
    // byte against a fresh Turbo C object before anything reaches the output.
    let mut expected_code = vec![0u8; layout.code_image_bytes];
    let mut expected_coverage = vec![false; layout.code_image_bytes];
    for public in &layout.source_publics {
        put_range(
            &mut expected_code,
            &mut expected_coverage,
            public.image_offset,
            &decode_hex(&public.expected_bytes_hex)?,
            &format!("source public {}", public.public),
        )?;
    }
    for module in &layout.archived_modules {
        put_range(
            &mut expected_code,
            &mut expected_coverage,
            module.image_offset,
            &decode_hex(&module.expected_bytes_hex)?,
            &format!("archived module {}", module.module),
        )?;
    }
    for padding in &layout.code_padding {
        put_range(
            &mut expected_code,
            &mut expected_coverage,
            padding.image_offset,
            &decode_hex(&padding.bytes_hex)?,
            "linker padding",
        )?;
    }
    if let Some(missing) = expected_coverage.iter().position(|covered| !covered) {
        return Err(format!("recovered code layout has a gap at {missing:#x}"));
    }

    let mut image = vec![0u8; layout.load_image_bytes];
    let mut occupied = vec![false; layout.load_image_bytes];
    let mut parsed_objects = BTreeMap::<PathBuf, OmfObject>::new();
    let mut compiled_sources = BTreeSet::<PathBuf>::new();
    let mut compiler_selected_code_bytes = 0usize;
    let mut linker_selected_code_bytes = 0usize;
    for public in &layout.source_publics {
        let source = public.source.canonicalize().map_err(|error| {
            format!(
                "cannot resolve recovered source {}: {error}",
                public.source.display()
            )
        })?;
        if !parsed_objects.contains_key(&source) {
            let object = compile_or_reuse(
                &source,
                &public.compiler_flags,
                toolchain,
                dosbox,
                reuse_objects,
            )?;
            parsed_objects.insert(source.clone(), load_object(&object)?);
            compiled_sources.insert(source.clone());
        }
        let comparison = compare_public(
            parsed_objects.get(&source).unwrap(),
            &public.public,
            &expected_code,
            public.image_offset,
            &relocation_offsets,
        )?;
        if !comparison.relocation_aware_match {
            return Err(format!(
                "fresh Turbo C public {} at {:#x} differs in {} compiler-selected bytes",
                public.public,
                public.image_offset,
                comparison.mismatches.len()
            ));
        }
        let mut linked = decode_hex(&comparison.linked_object_bytes_hex)?;
        for fixup in &comparison.fixups {
            let bytes = decode_hex(&fixup.executable_bytes_hex)?;
            let start = usize::try_from(fixup.public_offset)
                .map_err(|_| format!("{} fixup offset is too large", public.public))?;
            linked
                .get_mut(start..start + bytes.len())
                .ok_or_else(|| format!("{} fixup exceeds linked public", public.public))?
                .copy_from_slice(&bytes);
        }
        let expected = decode_hex(&public.expected_bytes_hex)?;
        if linked != expected {
            let at = linked
                .iter()
                .zip(&expected)
                .position(|(actual, expected)| actual != expected)
                .unwrap_or(linked.len().min(expected.len()));
            return Err(format!(
                "link-field assembly for {} differs from recovered layout at +{at:#x}",
                public.public
            ));
        }
        compiler_selected_code_bytes += comparison.compared_bytes;
        linker_selected_code_bytes += comparison.linker_selected_bytes;
        put_range(
            &mut image,
            &mut occupied,
            public.image_offset,
            &linked,
            &format!("fresh source public {}", public.public),
        )?;
    }

    let mut verified_archived_compiler_bytes = 0usize;
    for module in &layout.archived_modules {
        let expected = decode_hex(&module.expected_bytes_hex)?;
        verified_archived_compiler_bytes += verify_archived_module(module, &expected)?;
        put_range(
            &mut image,
            &mut occupied,
            module.image_offset,
            &expected,
            &format!("verified archived module {}", module.module),
        )?;
    }
    for padding in &layout.code_padding {
        put_range(
            &mut image,
            &mut occupied,
            padding.image_offset,
            &decode_hex(&padding.bytes_hex)?,
            "recovered linker padding",
        )?;
    }

    let mut compiled_data_bytes = 0usize;
    for chunk in &layout.data_chunks {
        let object_path = compile_or_reuse(
            &chunk.source,
            &chunk.compiler_flags,
            toolchain,
            dosbox,
            reuse_objects,
        )?;
        let object = load_object(&object_path)?;
        let public = object
            .publics
            .iter()
            .find(|public| public.name == chunk.public)
            .ok_or_else(|| {
                format!(
                    "compiled data object {} has no public {}",
                    object_path.display(),
                    chunk.public
                )
            })?;
        let bytes = decode_hex(public.bytes_hex.as_deref().ok_or_else(|| {
            format!(
                "compiled data public {} is not fully initialized",
                chunk.public
            )
        })?)?;
        if bytes.len() != chunk.bytes || sha256(&bytes) != chunk.sha256 {
            return Err(format!(
                "compiled data public {} does not reproduce its recovered initializer",
                chunk.public
            ));
        }
        compiled_data_bytes += bytes.len();
        put_range(
            &mut image,
            &mut occupied,
            chunk.image_offset,
            &bytes,
            &format!("compiled data chunk {}", chunk.public),
        )?;
    }
    if let Some(missing) = occupied.iter().position(|covered| !covered) {
        return Err(format!("independent load image has a gap at {missing:#x}"));
    }

    let mut executable = assemble_header(&layout.header)?;
    executable.extend_from_slice(&image);
    if executable.len() != layout.expected_executable_bytes {
        return Err(format!(
            "rebuilt executable has {} bytes, expected {}",
            executable.len(),
            layout.expected_executable_bytes
        ));
    }
    let executable_sha256 = sha256(&executable);
    let exact_expected_hash = executable_sha256 == layout.expected_sha256;
    if !exact_expected_hash {
        return Err(format!(
            "independent executable SHA-256 {executable_sha256} differs from recovered expectation {}",
            layout.expected_sha256
        ));
    }
    if let Some(parent) = output.parent() {
        fs::create_dir_all(parent)
            .map_err(|error| format!("cannot create {}: {error}", parent.display()))?;
    }
    fs::write(output, &executable)
        .map_err(|error| format!("cannot write {}: {error}", output.display()))?;

    Ok(IndependentBuildReport {
        layout: layout_path.display().to_string(),
        executable: output.display().to_string(),
        original_executable_reads: 0,
        freshly_compiled_sources: if reuse_objects {
            0
        } else {
            compiled_sources.len() + layout.data_chunks.len()
        },
        reused_objects: reuse_objects,
        verified_source_publics: layout.source_publics.len(),
        compiler_selected_code_bytes,
        linker_selected_code_bytes,
        verified_archived_modules: layout.archived_modules.len(),
        verified_archived_compiler_bytes,
        compiled_data_chunks: layout.data_chunks.len(),
        compiled_data_bytes,
        relocation_entries: layout.header.relocations.len(),
        executable_bytes: executable.len(),
        executable_sha256,
        expected_sha256: layout.expected_sha256,
        exact_expected_hash,
        scope: "Oracle-free complete reconstruction from fresh Turbo C objects, recovered ordinary-C initializers, archived Borland modules, and explicit MZ/link metadata.",
    })
}
