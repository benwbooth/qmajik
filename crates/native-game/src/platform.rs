//! Host services consumed by gameplay code.
//!
//! SDL, files, keyboard input, timing, and PC-speaker audio belong behind
//! traits in this module. Gameplay modules therefore translate the recovered
//! decisions directly without depending on a particular windowing backend.

/// The original `random_below` contract: return a value in `1..=upper`.
pub trait RandomSource {
    fn random_below(&mut self, upper: i16) -> i16;
}

/// Player-facing message output used by logic that can complete a game.
pub trait MessageSink {
    fn write_message_line(&mut self, text: &str);
}
