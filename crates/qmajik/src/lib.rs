//! Native Rust translation and SDL runtime for Quik Majik Adventure.

#![warn(missing_docs)]

pub mod actorsys;
pub mod backend;
pub mod catalogs;
pub mod cellrm;
pub mod commands;
pub mod deitysys;
pub mod display;
pub mod effacts;
mod embedded_resources;
pub mod fightall;
pub mod gameinit;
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
pub mod runtime;
pub mod source_units;
pub mod statall;
pub mod statview;
pub mod typeall;
pub mod worldsys;
