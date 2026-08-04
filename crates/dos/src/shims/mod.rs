//! Adapting the original's calling conventions to the port.
//!
//! This is where registers, segments, far pointers and stack layouts live. The
//! game logic is in `crates/port` and knows none of it; everything here exists
//! to marshal between the two.
//!
//! Much of what follows still computes as well as marshals -- reading fields
//! out of the game's memory and acting on them in place. That is work in
//! progress: each of those is a port waiting to be split into a pure function
//! over marshalled state and a shim that does nothing but move values.

pub mod bgi;
pub mod dos;
pub mod driver;
pub mod glyph;
pub mod machine;
pub mod map;
pub mod mapgen;
pub mod panel;
pub mod records;
pub mod rules;
pub mod speaker;
pub mod strings;
pub mod table;
pub mod tables;
pub mod turbo_c;
pub mod video;

pub use machine::{Flag, Machine, Ref, Reg};
pub use table::{
    PortedFunction, Returns, DRIVER_FRAME_EXITS, NEVER_RETURNS, PORTED, SEED_RANDOM_IMAGE,
};
