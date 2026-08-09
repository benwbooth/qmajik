//! EGA display hardware.
//!
//! The EGA does not present a framebuffer the CPU can simply write to. Memory
//! at A000 is four parallel 64 KB planes, one per colour bit, and every access
//! passes through logic the program configures via I/O ports. A byte read
//! loads all four planes into latches and returns only the selected one; a byte
//! written is combined with those latches under a bit mask, an ALU operation
//! and a per-plane write enable.
//!
//! Emulating this is not optional. The standard way to plot one pixel is to
//! read the byte containing it and write it straight back — the CPU value is
//! discarded, and the colour comes from the set/reset register while the bit
//! mask picks the pixel. Treat that memory as ordinary RAM and the write-back
//! stores the zero it just read, so nothing ever appears on screen.
//!
//! This crate knows nothing about DOS, the game, or the host. It models the
//! chip and decodes its planes into indexed pixels.

pub mod rom_font;

/// The EGA's four colour planes, each 64 KB.
pub const PLANE_BYTES: usize = 0x10000;
pub const PLANES: usize = 4;

/// Where the planes appear in the address space for the graphics modes.
pub const VIDEO_BASE: u32 = 0xA_0000;
pub const VIDEO_END: u32 = 0xB_0000;

/// Sequencer register indices (port 0x3C4).
mod sequencer {
    pub const MAP_MASK: u8 = 2;
}

/// Graphics controller register indices (port 0x3CE).
mod graphics {
    pub const SET_RESET: u8 = 0;
    pub const ENABLE_SET_RESET: u8 = 1;
    pub const COLOR_COMPARE: u8 = 2;
    pub const DATA_ROTATE: u8 = 3;
    pub const READ_MAP_SELECT: u8 = 4;
    pub const MODE: u8 = 5;
    pub const COLOR_DONT_CARE: u8 = 7;
    pub const BIT_MASK: u8 = 8;
}

/// One recorded adapter operation, for tracing a single drawing sequence.
#[derive(Clone, Debug)]
pub enum EgaEvent {
    Port {
        port: u16,
        value: u8,
    },
    Read {
        offset: u32,
        returned: u8,
        latches: [u8; 4],
    },
    Write {
        offset: u32,
        cpu: u8,
        mode: u8,
        map_mask: u8,
        enable_set_reset: u8,
        set_reset: u8,
        bit_mask: u8,
        planes_after: [u8; 4],
    },
}

/// How a written value is combined with the latched contents.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
enum Operation {
    Replace,
    And,
    Or,
    Xor,
}

impl Operation {
    fn from_bits(bits: u8) -> Operation {
        match bits & 3 {
            0 => Operation::Replace,
            1 => Operation::And,
            2 => Operation::Or,
            _ => Operation::Xor,
        }
    }

    fn apply(self, value: u8, latch: u8) -> u8 {
        match self {
            Operation::Replace => value,
            Operation::And => value & latch,
            Operation::Or => value | latch,
            Operation::Xor => value ^ latch,
        }
    }
}

pub struct Ega {
    /// Plane-major: `planes[plane][offset]`.
    pub planes: [Vec<u8>; PLANES],
    /// Loaded from all four planes by every read, and the source of most of
    /// what gets written back.
    latches: [u8; PLANES],

    sequencer_index: u8,
    graphics_index: u8,
    attribute_index: u8,
    /// The attribute controller shares one port for index and data, flipping
    /// between them on each write.
    attribute_expecting_data: bool,

    map_mask: u8,
    set_reset: u8,
    enable_set_reset: u8,
    color_compare: u8,
    color_dont_care: u8,
    data_rotate: u8,
    read_map_select: u8,
    mode: u8,
    bit_mask: u8,

    /// Sixteen attribute registers mapping pixel value to display colour.
    pub palette: [u8; 16],
    pub mode_number: u8,

    /// Diagnostic only: which register combinations drawing actually uses.
    pub trace: bool,
    pub trace_counts: std::collections::BTreeMap<(u8, u8, u8, u8, u8), usize>,

    /// Diagnostic only: a bounded recording of individual operations, for
    /// following one drawing sequence step by step.
    pub logging: bool,
    pub log: Vec<EgaEvent>,
    pub log_limit: usize,
}

impl Default for Ega {
    fn default() -> Self {
        Ega::new()
    }
}

impl Ega {
    pub fn new() -> Ega {
        Ega {
            planes: std::array::from_fn(|_| vec![0u8; PLANE_BYTES]),
            latches: [0; PLANES],
            sequencer_index: 0,
            graphics_index: 0,
            attribute_index: 0,
            attribute_expecting_data: false,
            // A freshly reset EGA enables every plane and every bit.
            map_mask: 0x0F,
            set_reset: 0,
            enable_set_reset: 0,
            color_compare: 0,
            color_dont_care: 0x0F,
            data_rotate: 0,
            read_map_select: 0,
            mode: 0,
            bit_mask: 0xFF,
            palette: DEFAULT_PALETTE,
            mode_number: 0x03,
            trace: std::env::var_os("QMAJIK_TRACE_EGA").is_some(),
            trace_counts: std::collections::BTreeMap::new(),
            logging: false,
            log: Vec::new(),
            log_limit: 4000,
        }
    }

    /// Visible pixels for the current mode.
    ///
    /// The planar layout is the same across these; only the extent differs.
    pub fn resolution(&self) -> (usize, usize) {
        match self.mode_number {
            0x0D => (320, 200),
            0x0E => (640, 200),
            0x0F | 0x10 => (640, 350),
            0x11 | 0x12 => (640, 480),
            // Text modes have no planar picture to show; report the size the
            // graphics modes use so callers still have something sane.
            _ => (640, 350),
        }
    }

    /// Restore the palette a mode set installs.
    pub fn reset_palette(&mut self) {
        self.palette = DEFAULT_PALETTE;
    }

    fn write_mode(&self) -> u8 {
        self.mode & 3
    }

    fn read_mode(&self) -> u8 {
        (self.mode >> 3) & 1
    }

    fn operation(&self) -> Operation {
        Operation::from_bits(self.data_rotate >> 3)
    }

    fn rotate_count(&self) -> u32 {
        (self.data_rotate & 7) as u32
    }

    /// Read a byte of display memory.
    ///
    /// Every read loads all four planes into the latches, whatever value is
    /// actually returned. Code relies on that side effect far more than on the
    /// value itself.
    pub fn read(&mut self, offset: usize) -> u8 {
        let offset = offset % PLANE_BYTES;
        for plane in 0..PLANES {
            self.latches[plane] = self.planes[plane][offset];
        }

        if self.read_mode() == 0 {
            let returned = self.planes[(self.read_map_select & 3) as usize][offset];
            if self.logging && self.log.len() < self.log_limit {
                self.log.push(EgaEvent::Read {
                    offset: offset as u32,
                    returned,
                    latches: self.latches,
                });
            }
            returned
        } else {
            // Colour compare: each returned bit says whether that pixel
            // matches the reference colour across the planes we care about.
            let mut result = 0u8;
            for bit in 0..8 {
                let mut matches = true;
                for plane in 0..PLANES {
                    if self.color_dont_care & (1 << plane) == 0 {
                        continue;
                    }
                    let pixel = (self.planes[plane][offset] >> (7 - bit)) & 1;
                    let want = (self.color_compare >> plane) & 1;
                    if pixel != want {
                        matches = false;
                        break;
                    }
                }
                if matches {
                    result |= 1 << (7 - bit);
                }
            }
            result
        }
    }

    /// Write a byte of display memory through the configured logic.
    pub fn write(&mut self, offset: usize, value: u8) {
        let offset = offset % PLANE_BYTES;
        if self.trace {
            let key = (
                self.write_mode(),
                self.map_mask,
                self.enable_set_reset,
                self.set_reset,
                self.data_rotate,
            );
            *self.trace_counts.entry(key).or_insert(0) += 1;
        }

        match self.write_mode() {
            // Mode 1 copies the latches straight through, ignoring the CPU
            // value entirely. It is how block copies move whole pixels.
            1 => {
                for plane in 0..PLANES {
                    if self.map_mask & (1 << plane) != 0 {
                        self.planes[plane][offset] = self.latches[plane];
                    }
                }
            }

            // Mode 2 treats the low four bits of the CPU value as a colour,
            // expanding each bit across its plane.
            2 => {
                let op = self.operation();
                for plane in 0..PLANES {
                    if self.map_mask & (1 << plane) == 0 {
                        continue;
                    }
                    let expanded = if value & (1 << plane) != 0 {
                        0xFF
                    } else {
                        0x00
                    };
                    let combined = op.apply(expanded, self.latches[plane]);
                    self.planes[plane][offset] =
                        (combined & self.bit_mask) | (self.latches[plane] & !self.bit_mask);
                }
            }

            // Mode 0 is the general case, and the one that makes plain-RAM
            // emulation fail: with set/reset enabled the CPU value is
            // discarded and the colour comes from the register instead.
            _ => {
                let rotated = value.rotate_right(self.rotate_count());
                let op = self.operation();
                for plane in 0..PLANES {
                    if self.map_mask & (1 << plane) == 0 {
                        continue;
                    }
                    let source = if self.enable_set_reset & (1 << plane) != 0 {
                        if self.set_reset & (1 << plane) != 0 {
                            0xFF
                        } else {
                            0x00
                        }
                    } else {
                        rotated
                    };
                    let combined = op.apply(source, self.latches[plane]);
                    self.planes[plane][offset] =
                        (combined & self.bit_mask) | (self.latches[plane] & !self.bit_mask);
                }
            }
        }

        self.record_write(offset, value);
    }

    fn record_write(&mut self, offset: usize, cpu: u8) {
        if !self.logging || self.log.len() >= self.log_limit {
            return;
        }
        let planes_after = [
            self.planes[0][offset],
            self.planes[1][offset],
            self.planes[2][offset],
            self.planes[3][offset],
        ];
        self.log.push(EgaEvent::Write {
            offset: offset as u32,
            cpu,
            mode: self.write_mode(),
            map_mask: self.map_mask,
            enable_set_reset: self.enable_set_reset,
            set_reset: self.set_reset,
            bit_mask: self.bit_mask,
            planes_after,
        });
    }

    /// Handle a write to one of the adapter's I/O ports.
    ///
    /// Returns whether the port belonged to this device.
    pub fn write_port(&mut self, port: u16, value: u8) -> bool {
        if self.logging
            && self.log.len() < self.log_limit
            && matches!(port, 0x3C0 | 0x3C4 | 0x3C5 | 0x3CE | 0x3CF)
        {
            self.log.push(EgaEvent::Port { port, value });
        }
        match port {
            0x3C4 => self.sequencer_index = value,
            0x3C5 => {
                if self.sequencer_index == sequencer::MAP_MASK {
                    self.map_mask = value & 0x0F;
                }
            }
            0x3CE => self.graphics_index = value,
            0x3CF => match self.graphics_index {
                graphics::SET_RESET => self.set_reset = value & 0x0F,
                graphics::ENABLE_SET_RESET => self.enable_set_reset = value & 0x0F,
                graphics::COLOR_COMPARE => self.color_compare = value & 0x0F,
                graphics::DATA_ROTATE => self.data_rotate = value,
                graphics::READ_MAP_SELECT => self.read_map_select = value & 3,
                graphics::MODE => self.mode = value,
                graphics::COLOR_DONT_CARE => self.color_dont_care = value & 0x0F,
                graphics::BIT_MASK => self.bit_mask = value,
                _ => {}
            },
            // The attribute controller alternates between taking an index and
            // taking data on the same port.
            0x3C0 => {
                if self.attribute_expecting_data {
                    if (self.attribute_index & 0x1F) < 16 {
                        self.palette[(self.attribute_index & 0x0F) as usize] = value & 0x3F;
                    }
                    self.attribute_expecting_data = false;
                } else {
                    self.attribute_index = value;
                    self.attribute_expecting_data = true;
                }
            }
            _ => return false,
        }
        true
    }

    /// Reading the status register resets the attribute controller's
    /// index/data flip-flop. Programs rely on this to resynchronise.
    pub fn status_read(&mut self) {
        self.attribute_expecting_data = false;
    }

    /// Decode the planes into one byte per pixel, each holding a 4-bit colour.
    pub fn to_indexed(&self, width: usize, height: usize) -> Vec<u8> {
        let mut out = vec![0u8; width * height];
        let stride = width / 8;
        for y in 0..height {
            for xb in 0..stride {
                let offset = y * stride + xb;
                if offset >= PLANE_BYTES {
                    break;
                }
                let bytes = [
                    self.planes[0][offset],
                    self.planes[1][offset],
                    self.planes[2][offset],
                    self.planes[3][offset],
                ];
                for bit in 0..8 {
                    let shift = 7 - bit;
                    let colour = ((bytes[0] >> shift) & 1)
                        | (((bytes[1] >> shift) & 1) << 1)
                        | (((bytes[2] >> shift) & 1) << 2)
                        | (((bytes[3] >> shift) & 1) << 3);
                    out[y * width + xb * 8 + bit] = colour;
                }
            }
        }
        out
    }
}

/// The sixteen default EGA attribute values, in the adapter's 6-bit
/// `rgbRGB` encoding.
const DEFAULT_PALETTE: [u8; 16] = [
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x14, 0x07, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
];

/// Expand a 6-bit EGA attribute value into 8-bit red, green and blue.
///
/// The bits are two levels per channel — a high bit and a secondary bit — so
/// each channel takes one of four intensities.
pub fn attribute_to_rgb(attribute: u8) -> (u8, u8, u8) {
    let level = |high: u8, low: u8| -> u8 {
        match (high, low) {
            (0, 0) => 0x00,
            (0, 1) => 0x55,
            (1, 0) => 0xAA,
            _ => 0xFF,
        }
    };
    let r = level((attribute >> 2) & 1, (attribute >> 5) & 1);
    let g = level((attribute >> 1) & 1, (attribute >> 4) & 1);
    let b = level(attribute & 1, (attribute >> 3) & 1);
    (r, g, b)
}
