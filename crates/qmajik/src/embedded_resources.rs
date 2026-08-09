//! Read-only DOS resources compiled into the native Rust executable.
//!
//! The translated game still decodes the original file formats; embedding the
//! bytes only removes the deployment-time dependency on a neighboring DOS
//! data directory. An explicitly supplied resource directory can override
//! these copies for format research and parity testing.

/// Return an original resource by its DOS filename.
///
/// Resource lookup is ASCII case-insensitive because the shipped files use
/// uppercase DOS names while the recovered game constructs lowercase names.
pub(crate) fn get(name: &str) -> Option<&'static [u8]> {
    let file_name = name.rsplit(['/', '\\']).next()?;
    EMBEDDED_RESOURCES
        .iter()
        .find(|(candidate, _)| candidate.eq_ignore_ascii_case(file_name))
        .map(|(_, bytes)| *bytes)
}

/// Files reached by the current VGA runtime.
///
/// `VGAPIC` and `VGATERR` contain gameplay glyphs and terrain tiles; the EGA
/// files contain the two title-dragon halves and logo selected by the original
/// planar-picture path; and `RUMORS.H` is the tavern-rumor text database.
const EMBEDDED_RESOURCES: [(&str, &[u8]); 6] = [
    (
        "VGAPIC",
        include_bytes!("../../../original/game/qmajik/VGAPIC"),
    ),
    (
        "VGATERR",
        include_bytes!("../../../original/game/qmajik/VGATERR"),
    ),
    (
        "DRAG1.EGA",
        include_bytes!("../../../original/game/qmajik/DRAG1.EGA"),
    ),
    (
        "DRAG2.EGA",
        include_bytes!("../../../original/game/qmajik/DRAG2.EGA"),
    ),
    (
        "MAJLOGO.EGA",
        include_bytes!("../../../original/game/qmajik/MAJLOGO.EGA"),
    ),
    (
        "RUMORS.H",
        include_bytes!("../../../original/game/qmajik/RUMORS.H"),
    ),
];

#[cfg(test)]
mod tests {
    use super::get;

    #[test]
    fn embedded_lookup_accepts_recovered_lowercase_names() {
        assert_eq!(get("vgapic").map(<[u8]>::len), Some(16_548));
        assert_eq!(get("path\\drag2.ega").map(<[u8]>::len), Some(14_062));
        assert_eq!(get("RUMORS.H").map(<[u8]>::len), Some(4_097));
        assert!(get("MAJIK.EXE").is_none());
    }
}
