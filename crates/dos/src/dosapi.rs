//! DOS (INT 21h) services.
//!
//! Only what the game actually calls is implemented. Anything else stops the
//! machine with the function number, so the binary decides what gets written
//! next instead of us guessing at a plausible subset.
//!
//! Two rules keep runs reproducible, which the whole verification scheme
//! depends on: the clock is fixed rather than read from the host, and writes
//! land in an in-memory overlay rather than on the real filesystem. The game's
//! own data files are read from disk, but it can never modify them.

use std::collections::HashMap;
use std::path::PathBuf;

/// DOS version the game is told it is running under. Turbo C 2.0 programs are
/// happy with anything from 2.0 up; 3.30 was the common contemporary release.
const DOS_VERSION_MAJOR: u8 = 3;
const DOS_VERSION_MINOR: u8 = 30;

/// Handles 0-4 are the standard devices DOS opens for every program.
const FIRST_FILE_HANDLE: u16 = 5;

/// Error codes, from the DOS function reference.
pub const ERR_FILE_NOT_FOUND: u16 = 0x02;
pub const ERR_INVALID_HANDLE: u16 = 0x06;
pub const ERR_INSUFFICIENT_MEMORY: u16 = 0x08;

pub struct OpenFile {
    pub name: String,
    pub data: Vec<u8>,
    pub position: usize,
    pub writable: bool,
}

pub struct Dos {
    /// Directory the game's data files are read from.
    pub root: PathBuf,
    /// Next free paragraph for AH=48h. A bump allocator is enough: the game
    /// allocates during startup and never frees in a pattern that would
    /// fragment.
    pub next_free_segment: u16,
    pub top_segment: u16,
    files: HashMap<u16, OpenFile>,
    next_handle: u16,
    /// Files the game wrote. Nothing here reaches the real filesystem.
    overlay: HashMap<String, Vec<u8>>,
    /// Anything the program printed to stdout/stderr.
    pub console: Vec<u8>,
    /// Fixed, because the game seeds its RNG from it.
    pub clock: Clock,
}

impl Dos {
    pub fn new(root: PathBuf, first_free_segment: u16, top_segment: u16) -> Dos {
        Dos {
            root,
            next_free_segment: first_free_segment,
            top_segment,
            files: HashMap::new(),
            next_handle: FIRST_FILE_HANDLE,
            overlay: HashMap::new(),
            console: Vec::new(),
            clock: Clock::default(),
        }
    }

    /// Paragraphs still available to AH=48h.
    pub fn free_paragraphs(&self) -> u16 {
        self.top_segment.saturating_sub(self.next_free_segment)
    }

    pub fn allocate(&mut self, paragraphs: u16) -> Result<u16, u16> {
        if paragraphs > self.free_paragraphs() {
            return Err(self.free_paragraphs());
        }
        let at = self.next_free_segment;
        self.next_free_segment += paragraphs;
        Ok(at)
    }

    /// Resolve a DOS path onto the game directory.
    ///
    /// DOS is case-insensitive and the shipped files are uppercase, so a
    /// lookup that fails on the literal name retries case-insensitively rather
    /// than reporting a missing file that is plainly there.
    pub fn resolve(&self, dos_path: &str) -> Option<PathBuf> {
        if std::env::var_os("QMAJIK_TRACE_FILES").is_some() {
            eprintln!("stat {dos_path}");
        }
        let name = dos_path
            .rsplit(['\\', '/', ':'])
            .next()
            .unwrap_or(dos_path)
            .to_ascii_uppercase();
        if name.is_empty() {
            return None;
        }
        let direct = self.root.join(&name);
        if direct.is_file() {
            return Some(direct);
        }
        let entries = std::fs::read_dir(&self.root).ok()?;
        for entry in entries.flatten() {
            let candidate = entry.file_name();
            let candidate = candidate.to_string_lossy();
            if candidate.eq_ignore_ascii_case(&name) {
                return Some(entry.path());
            }
        }
        None
    }

    pub fn open(&mut self, dos_path: &str, writable: bool) -> Result<u16, u16> {
        let name = file_key(dos_path);
        if std::env::var_os("QMAJIK_TRACE_FILES").is_some() {
            eprintln!("open {name}");
        }

        let data = if let Some(bytes) = self.overlay.get(&name) {
            bytes.clone()
        } else {
            match self.resolve(dos_path) {
                Some(p) => std::fs::read(p).map_err(|_| ERR_FILE_NOT_FOUND)?,
                None => return Err(ERR_FILE_NOT_FOUND),
            }
        };

        let handle = self.next_handle;
        self.next_handle += 1;
        self.files.insert(
            handle,
            OpenFile {
                name,
                data,
                position: 0,
                writable,
            },
        );
        Ok(handle)
    }

    /// Create (or truncate) a file. It exists only in the overlay.
    pub fn create(&mut self, dos_path: &str) -> u16 {
        let name = file_key(dos_path);
        self.overlay.insert(name.clone(), Vec::new());
        let handle = self.next_handle;
        self.next_handle += 1;
        self.files.insert(
            handle,
            OpenFile {
                name,
                data: Vec::new(),
                position: 0,
                writable: true,
            },
        );
        handle
    }

    pub fn close(&mut self, handle: u16) -> Result<(), u16> {
        match self.files.remove(&handle) {
            Some(f) => {
                if f.writable {
                    self.overlay.insert(f.name, f.data);
                }
                Ok(())
            }
            None => Err(ERR_INVALID_HANDLE),
        }
    }

    pub fn file_mut(&mut self, handle: u16) -> Result<&mut OpenFile, u16> {
        self.files.get_mut(&handle).ok_or(ERR_INVALID_HANDLE)
    }

    pub fn version() -> (u8, u8) {
        (DOS_VERSION_MAJOR, DOS_VERSION_MINOR)
    }
}

/// Files are keyed by bare uppercase name: the game only ever works in its own
/// directory, and this keeps `A:FOO.DAT` and `foo.dat` from becoming two files.
fn file_key(dos_path: &str) -> String {
    dos_path
        .rsplit(['\\', '/', ':'])
        .next()
        .unwrap_or(dos_path)
        .to_ascii_uppercase()
}

/// Read a NUL-terminated string out of guest memory.
pub fn read_cstr(ram: &[u8], at: u32, limit: usize) -> String {
    let start = at as usize;
    let end = (start + limit).min(ram.len());
    let bytes = &ram[start..end];
    let n = bytes.iter().position(|&b| b == 0).unwrap_or(bytes.len());
    String::from_utf8_lossy(&bytes[..n]).into_owned()
}

/// A deterministic clock.
///
/// The game seeds its random number generator from the time, so this value
/// decides the entire shape of a run. It is fixed rather than read from the
/// host precisely so that a recorded run replays identically.
pub struct Clock {
    pub hour: u8,
    pub minute: u8,
    pub second: u8,
    pub hundredths: u8,
    pub year: u16,
    pub month: u8,
    pub day: u8,
}

impl Default for Clock {
    fn default() -> Self {
        Clock {
            hour: 12,
            minute: 0,
            second: 0,
            hundredths: 0,
            year: 1991,
            month: 6,
            day: 15,
        }
    }
}
