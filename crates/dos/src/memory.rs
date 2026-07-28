//! The machine's address space.

use x86::{Bus, MEM_SIZE};

/// Conventional memory ends here; 0xA000 upward is video and ROM.
pub const CONVENTIONAL_TOP_SEGMENT: u16 = 0xA000;

/// One megabyte of RAM, plus a record of every port the program touched.
///
/// Port writes are captured rather than acted on. The PC speaker is driven
/// entirely through ports 0x42/0x43/0x61, so this log *is* the audio track;
/// turning it into sound is the host layer's job, not this crate's.
pub struct Memory {
    pub ram: Vec<u8>,
    pub port_writes: Vec<PortWrite>,
    /// Ports read but never written by us, recorded so an unimplemented device
    /// shows up as a question rather than as mysterious behaviour.
    pub unhandled_port_reads: Vec<u16>,
}

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct PortWrite {
    pub port: u16,
    pub value: u8,
}

impl Memory {
    pub fn new() -> Memory {
        Memory {
            ram: vec![0; MEM_SIZE],
            port_writes: Vec::new(),
            unhandled_port_reads: Vec::new(),
        }
    }

    pub fn write_bytes(&mut self, at: u32, bytes: &[u8]) {
        let at = at as usize;
        self.ram[at..at + bytes.len()].copy_from_slice(bytes);
    }

    pub fn read16(&self, at: u32) -> u16 {
        u16::from_le_bytes([self.ram[at as usize], self.ram[at as usize + 1]])
    }

    pub fn write16(&mut self, at: u32, v: u16) {
        self.ram[at as usize..at as usize + 2].copy_from_slice(&v.to_le_bytes());
    }
}

impl Default for Memory {
    fn default() -> Self {
        Memory::new()
    }
}

impl Bus for Memory {
    fn read8(&mut self, addr: u32) -> u8 {
        self.ram[(addr as usize) & (MEM_SIZE - 1)]
    }

    fn write8(&mut self, addr: u32, val: u8) {
        self.ram[(addr as usize) & (MEM_SIZE - 1)] = val;
    }

    fn in8(&mut self, port: u16) -> u8 {
        self.unhandled_port_reads.push(port);
        // Unmapped ports float high on real hardware.
        0xFF
    }

    fn out8(&mut self, port: u16, val: u8) {
        self.port_writes.push(PortWrite { port, value: val });
    }
}
