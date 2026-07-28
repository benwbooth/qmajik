//! The interpreter's view of the outside world: memory and port I/O.

use crate::MEM_SIZE;

/// Everything the CPU can reach.
///
/// Accessors take `&mut self` deliberately. A bus implementation needs to
/// record which addresses an instruction touched — that access log is what
/// later lets the harness prove a ported function's declared footprint is
/// complete, and a `&self` signature would rule it out.
pub trait Bus {
    fn read8(&mut self, addr: u32) -> u8;
    fn write8(&mut self, addr: u32, val: u8);

    /// Unmapped ports float high on real hardware.
    fn in8(&mut self, _port: u16) -> u8 {
        0xFF
    }

    fn out8(&mut self, _port: u16, _val: u8) {}
}

/// A plain 1 MiB address space with no devices.
///
/// Used by the conformance harness, where the hardware-derived vectors expect
/// RAM everywhere and never touch a port.
pub struct FlatBus {
    pub mem: Vec<u8>,
}

impl FlatBus {
    pub fn new() -> FlatBus {
        FlatBus {
            mem: vec![0; MEM_SIZE],
        }
    }
}

impl Default for FlatBus {
    fn default() -> Self {
        FlatBus::new()
    }
}

impl Bus for FlatBus {
    fn read8(&mut self, addr: u32) -> u8 {
        self.mem[(addr as usize) & (MEM_SIZE - 1)]
    }

    fn write8(&mut self, addr: u32, val: u8) {
        self.mem[(addr as usize) & (MEM_SIZE - 1)] = val;
    }
}
