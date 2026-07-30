//! The machine's address space and its I/O ports.

use video::Ega;
use x86::{Bus, MEM_SIZE};

/// Conventional memory ends here; 0xA000 upward is video and ROM.
pub const CONVENTIONAL_TOP_SEGMENT: u16 = 0xA000;

/// Instructions between flips of the RAM-refresh bit in port 0x61.
///
/// Refresh runs at roughly 66 kHz against about 477,000 instructions a second,
/// so the bit changes every seven or so. Timing loops watch this bit, and a
/// value that never changes hangs them outright.
const INSTRUCTIONS_PER_REFRESH_FLIP: u64 = 7;

/// Instructions in one full display frame.
///
/// 70 Hz against roughly 477,000 instructions a second.
const INSTRUCTIONS_PER_FRAME: u64 = 6_800;

/// Fraction of a frame spent in vertical retrace, near enough for code that
/// only waits for the blanking interval to start.
const RETRACE_FRACTION: u64 = 5;

/// The timer chip's input clock, from which every speaker tone is divided.
pub const PIT_FREQUENCY: f32 = 1_193_182.0;

/// One megabyte of RAM, plus a record of every port the program touched.
///
/// Port writes are captured rather than acted on here. The PC speaker is
/// driven entirely through ports 0x42/0x43/0x61, so this log *is* the audio
/// track; turning it into sound is the host layer's job.
pub struct Memory {
    pub ram: Vec<u8>,
    pub port_writes: Vec<PortWrite>,
    /// Ports read that no device answers, recorded so an unimplemented device
    /// shows up as a question rather than as mysterious behaviour.
    pub unhandled_port_reads: Vec<u16>,
    /// Instructions retired, mirrored from the machine. Several ports report
    /// values that must change over time or the program never stops polling
    /// them.
    pub instructions: u64,
    /// Last value written to the keyboard controller / speaker port.
    port_61: u8,
    /// The display adapter. Memory at A000 belongs to it, not to RAM.
    pub ega: Ega,
    /// Diagnostic: record reads from the ROM segment.
    pub watch_rom_reads: bool,
    pub rom_reads: Vec<u32>,
    /// Records every RAM write as (address, previous, new) while running a
    /// call that is going to be rewound.
    journal: Option<Vec<(u32, u8, u8)>>,
    /// Whether display memory was written since journalling began. Those
    /// writes go through the adapter's latches rather than RAM, so they cannot
    /// be rewound and a comparison that ignored them would be worthless.
    pub touched_video: bool,
    /// Timer channel 2 drives the speaker. Its divisor arrives one byte at a
    /// time, low then high.
    pit_channel2: u16,
    pit_high_byte_next: bool,
}

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct PortWrite {
    pub port: u16,
    pub value: u8,
    /// When it happened, so the speaker log can be turned into timed audio.
    pub at_instruction: u64,
}

impl Memory {
    pub fn new() -> Memory {
        Memory {
            ram: vec![0; MEM_SIZE],
            port_writes: Vec::new(),
            unhandled_port_reads: Vec::new(),
            instructions: 0,
            port_61: 0,
            ega: Ega::new(),
            watch_rom_reads: std::env::var_os("QMAJIK_WATCH_ROM").is_some(),
            rom_reads: Vec::new(),
            journal: None,
            touched_video: false,
            pit_channel2: 0,
            pit_high_byte_next: false,
        }
    }

    /// The single place RAM is modified, so journalling cannot be bypassed.
    fn store(&mut self, at: u32, value: u8) {
        let at = (at as usize) & (MEM_SIZE - 1);
        if let Some(journal) = &mut self.journal {
            journal.push((at as u32, self.ram[at], value));
        }
        self.ram[at] = value;
    }

    pub fn write_bytes(&mut self, at: u32, bytes: &[u8]) {
        for (i, byte) in bytes.iter().enumerate() {
            self.store(at + i as u32, *byte);
        }
    }

    pub fn read16(&self, at: u32) -> u16 {
        // Reads wrap at the megabyte as writes already do: the machine being
        // imitated has twenty address lines, and arithmetic past the top comes
        // back in at the bottom rather than faulting. A shim that computes a
        // wild address reads what the hardware would have read.
        let at = (at as usize) & (MEM_SIZE - 1);
        let next = (at + 1) & (MEM_SIZE - 1);
        u16::from_le_bytes([self.ram[at], self.ram[next]])
    }

    /// One byte of RAM.
    ///
    /// This is plain memory, unlike the `Bus` read the CPU makes: that one
    /// takes `&mut self` because reading display memory loads the adapter's
    /// latches, which is a side effect a port has no business causing by
    /// looking at a byte.
    pub fn read8(&self, at: u32) -> u8 {
        self.ram[(at as usize) & (MEM_SIZE - 1)]
    }

    pub fn write8(&mut self, at: u32, v: u8) {
        self.store(at, v);
    }

    /// Begin recording writes so they can be undone.
    pub fn begin_journal(&mut self) {
        self.journal = Some(Vec::new());
        self.touched_video = false;
    }

    pub fn take_journal(&mut self) -> Vec<(u32, u8, u8)> {
        self.journal.take().unwrap_or_default()
    }

    /// Undo a recorded run, restoring the values that were there before.
    ///
    /// Replayed backwards so an address written more than once ends up with
    /// its earliest value.
    pub fn rollback(&mut self, journal: &[(u32, u8, u8)]) {
        for (at, previous, _) in journal.iter().rev() {
            self.ram[*at as usize] = *previous;
        }
    }

    /// Start recording adapter operations, for tracing one drawing sequence.
    pub fn start_ega_log(&mut self, limit: usize) {
        self.ega.log.clear();
        self.ega.log_limit = limit;
        self.ega.logging = true;
    }

    pub fn stop_ega_log(&mut self) {
        self.ega.logging = false;
    }

    pub fn write16(&mut self, at: u32, v: u16) {
        self.store(at, v as u8);
        self.store(at + 1, (v >> 8) as u8);
    }

    /// The tone the speaker is currently set to, in hertz.
    pub fn speaker_frequency(&self) -> f32 {
        if self.pit_channel2 == 0 {
            return 0.0;
        }
        PIT_FREQUENCY / self.pit_channel2 as f32
    }

    /// Both gate bits must be set for the timer output to reach the speaker.
    pub fn speaker_enabled(&self) -> bool {
        self.port_61 & 0b11 == 0b11
    }
}

impl Default for Memory {
    fn default() -> Self {
        Memory::new()
    }
}

impl Bus for Memory {
    fn read8(&mut self, addr: u32) -> u8 {
        // Diagnostic: note reads from the ROM area, to find where a program
        // expects the character generator to live.
        if self.watch_rom_reads && addr >= 0xF_0000 {
            self.rom_reads.push(addr);
        }
        // Display memory is not RAM: reading it also loads the adapter's
        // latches, which is the side effect nearly all drawing depends on.
        if (video::VIDEO_BASE..video::VIDEO_END).contains(&addr) {
            return self.ega.read((addr - video::VIDEO_BASE) as usize);
        }
        self.ram[(addr as usize) & (MEM_SIZE - 1)]
    }

    fn write8(&mut self, addr: u32, val: u8) {
        if (video::VIDEO_BASE..video::VIDEO_END).contains(&addr) {
            self.touched_video = true;
            self.ega.write((addr - video::VIDEO_BASE) as usize, val);
            return;
        }
        self.store(addr, val);
    }

    fn in8(&mut self, port: u16) -> u8 {
        match port {
            // Keyboard controller port B. Bits 0 and 1 gate the speaker and
            // read back as written. Bit 4 is the RAM-refresh signal, which
            // flips continuously — timing loops spin on it, so it has to move.
            0x61 => {
                let refresh = ((self.instructions / INSTRUCTIONS_PER_REFRESH_FLIP) & 1) as u8;
                (self.port_61 & 0x0F) | (refresh << 4)
            }
            // CRT controller status. Bit 3 marks vertical retrace and bit 0
            // marks display blanking; drawing code waits on both to avoid
            // tearing, and neither may be constant.
            0x3DA | 0x3BA => {
                // Reading status also resynchronises the attribute
                // controller's index/data flip-flop.
                self.ega.status_read();
                let into_frame = self.instructions % INSTRUCTIONS_PER_FRAME;
                let retracing = into_frame > INSTRUCTIONS_PER_FRAME / RETRACE_FRACTION * 4;
                let mut status = 0u8;
                if retracing {
                    status |= 0b0000_1001;
                }
                status
            }
            _ => {
                self.unhandled_port_reads.push(port);
                // Unmapped ports float high on real hardware.
                0xFF
            }
        }
    }

    fn out8(&mut self, port: u16, val: u8) {
        match port {
            0x61 => self.port_61 = val,
            // Channel 2's divisor is written as two bytes through one port.
            0x42 => {
                if self.pit_high_byte_next {
                    self.pit_channel2 = (self.pit_channel2 & 0x00FF) | ((val as u16) << 8);
                } else {
                    self.pit_channel2 = (self.pit_channel2 & 0xFF00) | val as u16;
                }
                self.pit_high_byte_next = !self.pit_high_byte_next;
            }
            // A command selecting channel 2 restarts the two-byte sequence.
            0x43 if val >> 6 == 2 => self.pit_high_byte_next = false,
            _ => {}
        }
        self.ega.write_port(port, val);
        self.port_writes.push(PortWrite {
            port,
            value: val,
            at_instruction: self.instructions,
        });
    }
}
