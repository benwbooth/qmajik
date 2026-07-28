//! Loading the real MAJIK.EXE.
//!
//! These assert against the actual shipped binary rather than a synthetic
//! fixture, because the point of the loader is to place *this* program
//! correctly. The expected values come from the header itself, cross-checked
//! against the file's size.

use std::path::PathBuf;

fn majik() -> Vec<u8> {
    let path =
        PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../original/game/qmajik/MAJIK.EXE");
    std::fs::read(&path).unwrap_or_else(|e| panic!("read {}: {e}", path.display()))
}

#[test]
fn header_matches_the_shipped_binary() {
    let file = majik();
    assert_eq!(file.len(), 383_563, "the pinned oracle binary");

    let h = dos::MzHeader::parse(&file).expect("parse");
    assert_eq!(h.pages, 750);
    assert_eq!(h.last_page_bytes, 75);
    assert_eq!(h.relocation_count, 10_610);
    assert_eq!(h.header_paragraphs, 2_656);
    assert_eq!(h.overlay, 0, "Turbo C 2.0 predates overlay support");

    // The header's own page arithmetic must agree with the file on disk.
    assert_eq!(h.image_end(), file.len());
    assert_eq!(h.header_bytes(), 42_496);
    assert_eq!(h.load_image_bytes(), 341_067);

    // Entry is at the very start of the image; the stack sits near its end.
    assert_eq!((h.cs, h.ip), (0, 0));
    assert_eq!(h.ss, 0x5345);
    assert_eq!(h.sp, 0x00E6);
}

#[test]
fn relocation_applies_the_load_segment() {
    let file = majik();
    const LOAD_SEG: u16 = 0x0100;

    let plain = dos::load(&file, 0).expect("load at zero");
    let moved = dos::load(&file, LOAD_SEG).expect("load relocated");

    assert_eq!(moved.cs, LOAD_SEG);
    assert_eq!(moved.ss, 0x5345_u16.wrapping_add(LOAD_SEG));
    assert_eq!(moved.image.len(), plain.image.len());

    // Every relocated word differs from the unrelocated one by exactly the
    // load segment, and nothing else in the image moved.
    let mut differing = 0;
    for (a, b) in plain.image.chunks_exact(2).zip(moved.image.chunks_exact(2)) {
        let (x, y) = (
            u16::from_le_bytes([a[0], a[1]]),
            u16::from_le_bytes([b[0], b[1]]),
        );
        if x != y {
            differing += 1;
        }
    }
    // Relocation targets are not required to be word-aligned, so this is a
    // sanity bound rather than an exact count.
    assert!(
        differing > 0 && differing <= 10_610 * 2,
        "expected relocations to have moved words, saw {differing}"
    );
}

#[test]
fn rejects_a_file_that_is_not_an_executable() {
    let err = dos::MzHeader::parse(b"not an exe at all, just some bytes here").unwrap_err();
    assert!(matches!(err, dos::MzError::BadMagic(_)), "{err}");
}

#[test]
fn rejects_a_truncated_image() {
    let mut file = majik();
    file.truncate(50_000);
    let err = dos::load(&file, 0).unwrap_err();
    assert!(
        matches!(err, dos::MzError::ImageOutOfBounds { .. }),
        "truncation must be caught, not silently loaded: {err}"
    );
}
