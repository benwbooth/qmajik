//! Native Rust translation with wgpu video and SDL input/audio for Quik Majik
//! Adventure.
//!
//! The crate has three deliberately separate layers:
//!
//! - the same-named gameplay modules translate the recovered C translation
//!   units and preserve their rules;
//! - [`model`] and [`catalogs`] give recovered records and static game data
//!   semantic Rust types; and
//! - [`runtime`] composes those units over the SDL implementation in
//!   [`backend`]. The host uploads completed frames through wgpu while SDL
//!   retains window creation, events, timing, and speaker audio.
//!
//! [`source_units`] records the file-for-file C-to-Rust mapping used by the
//! completeness checks. The original DOS sources remain a separate,
//! checksum-preserving build and are not compiled into this crate.

#![warn(missing_docs)]

pub mod actorsys;
pub mod backend;
pub mod campaign;
mod catalog_symbols;
pub mod catalogs;
pub mod cellrm;
pub mod commands;
pub mod deitysys;
pub mod display;
pub mod effacts;
mod embedded_resources;
pub mod fightall;
pub mod gameinit;
mod gpu;
mod host;
pub mod itemall;
pub mod itemcmd;
pub mod mapall;
pub mod menuall;
pub mod model;
pub mod navall;
pub mod parley;
pub mod platform;
pub mod poolmem;
pub mod rom_font;
pub mod rumors;
pub mod runtime;
mod savegame;
pub mod source_units;
pub mod statall;
pub mod statview;
pub mod typeall;
pub mod worldsys;
