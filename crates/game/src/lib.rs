//! Native Rust translation of the recovered 64-bit C game.
//!
//! The gameplay translation follows the nineteen C translation units in
//! `recomp/source` one-for-one. Shared C headers become the semantic Rust
//! model in [`model`]; platform calls are explicit traits rather than global
//! DOS or SDL functions. Every compiled C function has a tagged Rust
//! counterpart; the totality check in `tools/check_native_rust_port.py` keeps
//! that correspondence machine-verifiable.

pub mod actorsys;
pub mod catalogs;
pub mod cellrm;
pub mod commands;
pub mod deitysys;
pub mod display;
pub mod effacts;
pub mod fightall;
pub mod gameinit;
pub mod itemall;
pub mod itemcmd;
pub mod mapall;
pub mod menuall;
pub mod model;
pub mod navall;
pub mod parley;
pub mod platform;
pub mod poolmem;
pub mod source_units;
pub mod statall;
pub mod statview;
pub mod typeall;
pub mod worldsys;
