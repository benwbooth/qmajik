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

/// The original packed map-glyph sheet.
const VGA_PICTURE_DATA: &[u8; 16_548] = include_bytes!("../../../original/game/qmajik/VGAPIC");
/// The original packed terrain-tile sheet.
const VGA_TERRAIN_DATA: &[u8; 1_836] = include_bytes!("../../../original/game/qmajik/VGATERR");
/// Upper portion of the title dragon in the original planar image format.
const TITLE_DRAGON_UPPER_DATA: &[u8; 33_486] =
    include_bytes!("../../../original/game/qmajik/DRAG1.EGA");
/// Lower portion of the title dragon in the original planar image format.
const TITLE_DRAGON_LOWER_DATA: &[u8; 14_062] =
    include_bytes!("../../../original/game/qmajik/DRAG2.EGA");
/// MajiK wordmark displayed beneath the title dragon.
const TITLE_LOGO_DATA: &[u8; 23_130] = include_bytes!("../../../original/game/qmajik/MAJLOGO.EGA");

/// Files reached by the current VGA runtime.
///
/// `VGAPIC` and `VGATERR` contain gameplay glyphs and terrain tiles; the EGA
/// files contain the two title-dragon halves and logo selected by the original
/// planar-picture path. Tavern rumors are decoded into [`crate::rumors`].
const EMBEDDED_RESOURCES: [(&str, &[u8]); 5] = [
    ("VGAPIC", VGA_PICTURE_DATA),
    ("VGATERR", VGA_TERRAIN_DATA),
    ("DRAG1.EGA", TITLE_DRAGON_UPPER_DATA),
    ("DRAG2.EGA", TITLE_DRAGON_LOWER_DATA),
    ("MAJLOGO.EGA", TITLE_LOGO_DATA),
];

#[cfg(test)]
mod tests {
    use super::get;

    #[test]
    fn embedded_lookup_accepts_recovered_lowercase_names() {
        assert_eq!(get("vgapic").map(<[u8]>::len), Some(16_548));
        assert_eq!(get("path\\drag2.ega").map(<[u8]>::len), Some(14_062));
        assert!(get("RUMORS.H").is_none());
        assert!(get("MAJIK.EXE").is_none());
    }
}
