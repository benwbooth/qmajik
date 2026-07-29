//! The DOS machine around the interpreter.
//!
//! This crate owns everything the game believes is "the PC": the loaded
//! executable, the program segment prefix, the BIOS data area, the interrupt
//! vector table, and Rust implementations of the DOS and BIOS calls the game
//! makes. It is also the last layer that is allowed to think in segments —
//! see the workspace README for the dependency rule that enforces that.
//!
//! Everything here is deterministic. The clock advances with executed
//! instructions rather than wall time, keyboard input comes from a script, and
//! writes to disk land in an overlay instead of the real filesystem. Without
//! that, a recorded run could not be replayed, and replay is what the whole
//! verification scheme rests on.

pub mod mz;

pub mod golden;
pub mod shims;
pub use mz::{load, LoadedImage, MzError, MzHeader};

pub mod dosapi;
pub mod hooks;
pub mod machine;
pub mod memory;
pub mod rom_font;

pub use machine::{Machine, PortLog, PortMode, Stop, INSTRUCTIONS_PER_TICK};
pub use memory::Memory;
pub use shims::{PortedFunction, Returns, PORTED};
