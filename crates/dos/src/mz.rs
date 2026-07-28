//! MZ executable loading: header, load image, and relocation fixups.

/// A parsed MZ header.
///
/// Field names follow the DOS convention so they can be checked against the
/// documented layout without a translation step.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct MzHeader {
    /// Bytes used on the last page; zero means the last page is full.
    pub last_page_bytes: u16,
    /// Pages of 512 bytes, including the header, rounding up.
    pub pages: u16,
    pub relocation_count: u16,
    /// Header size in 16-byte paragraphs. The load image starts after it.
    pub header_paragraphs: u16,
    /// Extra paragraphs the program needs beyond its image.
    pub min_alloc: u16,
    pub max_alloc: u16,
    /// Initial stack, relative to the load segment.
    pub ss: u16,
    pub sp: u16,
    /// Initial entry point, relative to the load segment.
    pub ip: u16,
    pub cs: u16,
    /// File offset of the relocation table.
    pub relocation_offset: u16,
    pub overlay: u16,
}

#[derive(Debug)]
pub enum MzError {
    TooShort {
        need: usize,
        got: usize,
    },
    BadMagic([u8; 2]),
    /// The header claims a load image that runs past the end of the file.
    ImageOutOfBounds {
        start: usize,
        end: usize,
        file: usize,
    },
    RelocationOutOfBounds {
        index: usize,
        seg: u16,
        off: u16,
    },
}

impl std::fmt::Display for MzError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            MzError::TooShort { need, got } => {
                write!(f, "MZ file too short: need {need} bytes, got {got}")
            }
            MzError::BadMagic(m) => write!(f, "not an MZ executable: magic {m:02X?}"),
            MzError::ImageOutOfBounds { start, end, file } => write!(
                f,
                "load image {start}..{end} runs past the {file}-byte file"
            ),
            MzError::RelocationOutOfBounds { index, seg, off } => write!(
                f,
                "relocation {index} at {seg:04X}:{off:04X} points outside the load image"
            ),
        }
    }
}

impl std::error::Error for MzError {}

/// Size of one MZ header field block; everything past this is optional.
const HEADER_BYTES: usize = 28;
const PAGE_BYTES: usize = 512;
const PARAGRAPH_BYTES: usize = 16;

fn u16_at(bytes: &[u8], at: usize) -> u16 {
    u16::from_le_bytes([bytes[at], bytes[at + 1]])
}

impl MzHeader {
    pub fn parse(bytes: &[u8]) -> Result<MzHeader, MzError> {
        if bytes.len() < HEADER_BYTES {
            return Err(MzError::TooShort {
                need: HEADER_BYTES,
                got: bytes.len(),
            });
        }
        if &bytes[0..2] != b"MZ" {
            return Err(MzError::BadMagic([bytes[0], bytes[1]]));
        }
        Ok(MzHeader {
            last_page_bytes: u16_at(bytes, 0x02),
            pages: u16_at(bytes, 0x04),
            relocation_count: u16_at(bytes, 0x06),
            header_paragraphs: u16_at(bytes, 0x08),
            min_alloc: u16_at(bytes, 0x0A),
            max_alloc: u16_at(bytes, 0x0C),
            ss: u16_at(bytes, 0x0E),
            sp: u16_at(bytes, 0x10),
            relocation_offset: u16_at(bytes, 0x18),
            ip: u16_at(bytes, 0x14),
            cs: u16_at(bytes, 0x16),
            overlay: u16_at(bytes, 0x1A),
        })
    }

    pub fn header_bytes(&self) -> usize {
        self.header_paragraphs as usize * PARAGRAPH_BYTES
    }

    /// Total bytes the file occupies according to the header.
    ///
    /// `last_page_bytes` counts bytes used in the final page, and zero is the
    /// special case meaning that page is entirely used.
    pub fn image_end(&self) -> usize {
        let pages = self.pages as usize;
        match self.last_page_bytes {
            0 => pages * PAGE_BYTES,
            n => (pages - 1) * PAGE_BYTES + n as usize,
        }
    }

    pub fn load_image_bytes(&self) -> usize {
        self.image_end().saturating_sub(self.header_bytes())
    }
}

/// An executable placed in memory and ready to run.
///
/// `Debug` is written by hand rather than derived: the image is a third of a
/// megabyte, and a derived impl would dump all of it into any failing
/// assertion that happens to mention a `LoadedImage`.
pub struct LoadedImage {
    pub header: MzHeader,
    /// The load image with relocations applied for `load_segment`.
    pub image: Vec<u8>,
    /// Paragraph the image was placed at — one past the program's PSP.
    pub load_segment: u16,
    pub cs: u16,
    pub ip: u16,
    pub ss: u16,
    pub sp: u16,
}

impl std::fmt::Debug for LoadedImage {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.debug_struct("LoadedImage")
            .field("image_bytes", &self.image.len())
            .field("load_segment", &format_args!("{:04X}", self.load_segment))
            .field("entry", &format_args!("{:04X}:{:04X}", self.cs, self.ip))
            .field("stack", &format_args!("{:04X}:{:04X}", self.ss, self.sp))
            .finish()
    }
}

/// Parse an MZ file and relocate its image to `load_segment`.
///
/// Relocations are the reason this cannot be a plain memcpy: the linker leaves
/// every far pointer holding a segment relative to the image start, and each
/// one needs the actual load segment added before the code can run.
pub fn load(file: &[u8], load_segment: u16) -> Result<LoadedImage, MzError> {
    let header = MzHeader::parse(file)?;

    let start = header.header_bytes();
    let end = header.image_end();
    if end > file.len() || start > end {
        return Err(MzError::ImageOutOfBounds {
            start,
            end,
            file: file.len(),
        });
    }

    let mut image = file[start..end].to_vec();

    let table = header.relocation_offset as usize;
    for i in 0..header.relocation_count as usize {
        let entry = table + i * 4;
        if entry + 4 > file.len() {
            return Err(MzError::TooShort {
                need: entry + 4,
                got: file.len(),
            });
        }
        let off = u16_at(file, entry);
        let seg = u16_at(file, entry + 2);
        // The target is a word inside the load image, addressed the same way
        // the program will address it once running.
        let at = (seg as usize) * PARAGRAPH_BYTES + off as usize;
        if at + 2 > image.len() {
            return Err(MzError::RelocationOutOfBounds { index: i, seg, off });
        }
        let patched = u16_at(&image, at).wrapping_add(load_segment);
        image[at..at + 2].copy_from_slice(&patched.to_le_bytes());
    }

    Ok(LoadedImage {
        header,
        image,
        load_segment,
        cs: header.cs.wrapping_add(load_segment),
        ip: header.ip,
        ss: header.ss.wrapping_add(load_segment),
        sp: header.sp,
    })
}
