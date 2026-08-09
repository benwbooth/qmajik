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

/// Original PC-speaker selector. The semantic variants retain the recovered
/// waveform names instead of leaking selector numbers through gameplay code.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum SoundEffect {
    AlternatingRise,
    BurstDescending,
    CrashLayered,
    HissHighRandom,
    HissTimed,
    PatternTones,
    PairsDescending,
    PairsRepeated,
    SweepDouble,
    SweepsThree,
}

pub trait SoundSink {
    fn play_sound_effect(&mut self, effect: SoundEffect);
}

/// Key input as used by command routines. A concrete SDL implementation maps
/// host key events onto the original game's byte-valued command alphabet.
pub trait KeyInput {
    fn read_key_code(&mut self) -> u8;
}
