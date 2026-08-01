//! Structural and byte-for-byte comparison of DOS MZ executables.

use serde::Serialize;
use sha2::{Digest, Sha256};
use std::collections::BTreeSet;
use std::fs;
use std::path::Path;

const FIXED_HEADER_BYTES: usize = 0x1c;

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct MzHeader {
    pub file_bytes: usize,
    pub header_bytes: usize,
    pub load_image_bytes: usize,
    pub bytes_in_last_page: u16,
    pub pages: u16,
    pub relocation_count: u16,
    pub min_extra_paragraphs: u16,
    pub max_extra_paragraphs: u16,
    pub initial_ss: u16,
    pub initial_sp: u16,
    pub checksum: u16,
    pub initial_ip: u16,
    pub initial_cs: u16,
    pub relocation_table_offset: u16,
    pub overlay_number: u16,
}

#[derive(Clone, Debug, Eq, PartialEq, Ord, PartialOrd, Serialize)]
pub struct MzRelocation {
    pub segment: u16,
    pub offset: u16,
    pub image_offset: usize,
}

#[derive(Clone, Debug, Eq, PartialEq, Serialize)]
pub struct ByteComparison {
    pub left_bytes: usize,
    pub right_bytes: usize,
    pub matching_prefix_bytes: usize,
    pub matching_suffix_bytes: usize,
    pub compared_bytes: usize,
    pub mismatched_bytes: usize,
    pub first_mismatch: Option<usize>,
    pub exact: bool,
}

#[derive(Debug, Serialize)]
pub struct ExecutableDiffReport {
    pub original: String,
    pub rebuilt: String,
    pub original_sha256: String,
    pub rebuilt_sha256: String,
    pub file: ByteComparison,
    pub original_header: MzHeader,
    pub rebuilt_header: MzHeader,
    pub fixed_header: ByteComparison,
    pub header_region: ByteComparison,
    pub load_image: ByteComparison,
    pub original_relocations: usize,
    pub rebuilt_relocations: usize,
    pub shared_relocations: usize,
    pub missing_relocations: usize,
    pub extra_relocations: usize,
    pub relocation_tables_exact: bool,
    pub exact: bool,
    pub scope: &'static str,
}

#[derive(Debug)]
struct MzExecutable<'a> {
    bytes: &'a [u8],
    header: MzHeader,
    relocations: BTreeSet<MzRelocation>,
}

fn word(bytes: &[u8], offset: usize) -> Result<u16, String> {
    let value = bytes
        .get(offset..offset + 2)
        .ok_or_else(|| format!("missing MZ word at file offset {offset:#x}"))?;
    Ok(u16::from_le_bytes([value[0], value[1]]))
}

fn described_file_bytes(bytes_in_last_page: u16, pages: u16) -> Result<usize, String> {
    if pages == 0 {
        return Err("MZ header declares zero pages".into());
    }
    let last_page = usize::from(bytes_in_last_page);
    if last_page > 511 {
        return Err(format!(
            "MZ header declares invalid last-page byte count {last_page}"
        ));
    }
    Ok(usize::from(pages) * 512 - if last_page == 0 { 0 } else { 512 - last_page })
}

fn parse_mz(bytes: &[u8]) -> Result<MzExecutable<'_>, String> {
    if bytes.len() < FIXED_HEADER_BYTES || !matches!(bytes.get(..2), Some(b"MZ" | b"ZM")) {
        return Err("input is not a DOS MZ executable".into());
    }
    let bytes_in_last_page = word(bytes, 0x02)?;
    let pages = word(bytes, 0x04)?;
    let relocation_count = word(bytes, 0x06)?;
    let header_bytes = usize::from(word(bytes, 0x08)?) * 16;
    let described_bytes = described_file_bytes(bytes_in_last_page, pages)?;
    if described_bytes != bytes.len() {
        return Err(format!(
            "MZ header describes {described_bytes} file bytes, but input contains {}",
            bytes.len()
        ));
    }
    if header_bytes < FIXED_HEADER_BYTES || header_bytes > described_bytes {
        return Err(format!("invalid MZ header size {header_bytes}"));
    }
    let relocation_table_offset = word(bytes, 0x18)?;
    let relocation_table_end = usize::from(relocation_table_offset)
        .checked_add(usize::from(relocation_count) * 4)
        .ok_or("MZ relocation table size overflow")?;
    if relocation_table_end > header_bytes {
        return Err(format!(
            "MZ relocation table ends at {relocation_table_end:#x}, after header end {header_bytes:#x}"
        ));
    }

    let mut relocations = BTreeSet::new();
    for index in 0..usize::from(relocation_count) {
        let entry = usize::from(relocation_table_offset) + index * 4;
        let offset = word(bytes, entry)?;
        let segment = word(bytes, entry + 2)?;
        let image_offset = usize::from(segment) * 16 + usize::from(offset);
        if image_offset + 2 > described_bytes - header_bytes {
            return Err(format!(
                "MZ relocation {segment:04x}:{offset:04x} lies outside the load image"
            ));
        }
        relocations.insert(MzRelocation {
            segment,
            offset,
            image_offset,
        });
    }

    Ok(MzExecutable {
        bytes,
        header: MzHeader {
            file_bytes: described_bytes,
            header_bytes,
            load_image_bytes: described_bytes - header_bytes,
            bytes_in_last_page,
            pages,
            relocation_count,
            min_extra_paragraphs: word(bytes, 0x0a)?,
            max_extra_paragraphs: word(bytes, 0x0c)?,
            initial_ss: word(bytes, 0x0e)?,
            initial_sp: word(bytes, 0x10)?,
            checksum: word(bytes, 0x12)?,
            initial_ip: word(bytes, 0x14)?,
            initial_cs: word(bytes, 0x16)?,
            relocation_table_offset,
            overlay_number: word(bytes, 0x1a)?,
        },
        relocations,
    })
}

fn compare_bytes(left: &[u8], right: &[u8]) -> ByteComparison {
    let compared_bytes = left.len().min(right.len());
    let matching_prefix_bytes = left
        .iter()
        .zip(right)
        .take_while(|(left, right)| left == right)
        .count();
    let available_suffix = compared_bytes.saturating_sub(matching_prefix_bytes);
    let matching_suffix_bytes = left
        .iter()
        .rev()
        .zip(right.iter().rev())
        .take(available_suffix)
        .take_while(|(left, right)| left == right)
        .count();
    let mismatched_bytes = left
        .iter()
        .zip(right)
        .filter(|(left, right)| left != right)
        .count()
        + left.len().abs_diff(right.len());
    ByteComparison {
        left_bytes: left.len(),
        right_bytes: right.len(),
        matching_prefix_bytes,
        matching_suffix_bytes,
        compared_bytes,
        mismatched_bytes,
        first_mismatch: (matching_prefix_bytes < left.len().max(right.len()))
            .then_some(matching_prefix_bytes),
        exact: left == right,
    }
}

fn sha256(bytes: &[u8]) -> String {
    format!("{:x}", Sha256::digest(bytes))
}

pub fn compare_executables(
    original_path: &Path,
    rebuilt_path: &Path,
) -> Result<ExecutableDiffReport, String> {
    let original_bytes = fs::read(original_path)
        .map_err(|error| format!("cannot read {}: {error}", original_path.display()))?;
    let rebuilt_bytes = fs::read(rebuilt_path)
        .map_err(|error| format!("cannot read {}: {error}", rebuilt_path.display()))?;
    compare_executable_bytes(
        original_path.display().to_string(),
        rebuilt_path.display().to_string(),
        &original_bytes,
        &rebuilt_bytes,
    )
}

fn compare_executable_bytes(
    original_name: String,
    rebuilt_name: String,
    original_bytes: &[u8],
    rebuilt_bytes: &[u8],
) -> Result<ExecutableDiffReport, String> {
    let original = parse_mz(original_bytes)?;
    let rebuilt = parse_mz(rebuilt_bytes)?;
    let shared_relocations = original
        .relocations
        .intersection(&rebuilt.relocations)
        .count();
    let relocation_tables_exact = original.relocations == rebuilt.relocations;
    let file = compare_bytes(original.bytes, rebuilt.bytes);
    let fixed_header = compare_bytes(
        &original.bytes[..FIXED_HEADER_BYTES],
        &rebuilt.bytes[..FIXED_HEADER_BYTES],
    );
    let header_region = compare_bytes(
        &original.bytes[..original.header.header_bytes],
        &rebuilt.bytes[..rebuilt.header.header_bytes],
    );
    let load_image = compare_bytes(
        &original.bytes[original.header.header_bytes..],
        &rebuilt.bytes[rebuilt.header.header_bytes..],
    );
    let exact = file.exact;
    Ok(ExecutableDiffReport {
        original: original_name,
        rebuilt: rebuilt_name,
        original_sha256: sha256(original_bytes),
        rebuilt_sha256: sha256(rebuilt_bytes),
        file,
        original_header: original.header,
        rebuilt_header: rebuilt.header,
        fixed_header,
        header_region,
        load_image,
        original_relocations: original.relocations.len(),
        rebuilt_relocations: rebuilt.relocations.len(),
        shared_relocations,
        missing_relocations: original.relocations.len() - shared_relocations,
        extra_relocations: rebuilt.relocations.len() - shared_relocations,
        relocation_tables_exact,
        exact,
        scope: "A structural MZ comparison and byte-for-byte identity check. Only exact=true establishes an identical rebuilt executable.",
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn mz(image: &[u8], relocations: &[(u16, u16)]) -> Vec<u8> {
        let header_bytes = 64usize;
        let file_bytes = header_bytes + image.len();
        let pages = file_bytes.div_ceil(512) as u16;
        let last_page = (file_bytes % 512) as u16;
        let mut bytes = vec![0u8; header_bytes];
        bytes[0..2].copy_from_slice(b"MZ");
        bytes[2..4].copy_from_slice(&last_page.to_le_bytes());
        bytes[4..6].copy_from_slice(&pages.to_le_bytes());
        bytes[6..8].copy_from_slice(&(relocations.len() as u16).to_le_bytes());
        bytes[8..10].copy_from_slice(&4u16.to_le_bytes());
        bytes[0x18..0x1a].copy_from_slice(&0x1cu16.to_le_bytes());
        for (index, (offset, segment)) in relocations.iter().enumerate() {
            let at = 0x1c + index * 4;
            bytes[at..at + 2].copy_from_slice(&offset.to_le_bytes());
            bytes[at + 2..at + 4].copy_from_slice(&segment.to_le_bytes());
        }
        bytes.extend_from_slice(image);
        bytes
    }

    #[test]
    fn identical_executables_are_exact() {
        let bytes = mz(&[1, 2, 3, 4], &[(2, 0)]);
        let report = compare_executable_bytes("a".into(), "b".into(), &bytes, &bytes).unwrap();
        assert!(report.exact);
        assert!(report.relocation_tables_exact);
        assert_eq!(report.shared_relocations, 1);
    }

    #[test]
    fn reports_image_and_relocation_differences() {
        let left = mz(&[1, 2, 3, 4], &[(2, 0)]);
        let right = mz(&[1, 9, 3, 4, 5], &[(0, 0)]);
        let report = compare_executable_bytes("a".into(), "b".into(), &left, &right).unwrap();
        assert!(!report.exact);
        assert_eq!(report.load_image.first_mismatch, Some(1));
        assert_eq!(report.load_image.mismatched_bytes, 2);
        assert_eq!(report.shared_relocations, 0);
        assert_eq!(report.missing_relocations, 1);
        assert_eq!(report.extra_relocations, 1);
    }
}
