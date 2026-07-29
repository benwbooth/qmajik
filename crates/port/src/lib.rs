//! The game, as Rust.
//!
//! Everything here is an ordinary function over ordinary values. There are no
//! registers, no segments, no far pointers and no calling conventions, because
//! none of those are the game -- they are how a 1991 compiler had to express it
//! on the machine it targeted.
//!
//! The layer that knows about all of that lives with the machine and marshals
//! between the two. That separation is the point: when the interpreter goes,
//! this crate is what remains, and it should not have to change.

pub mod dice;
pub mod display;
pub mod map;
pub mod runtime;
