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
    AlternatingNoise,
    AlternatingRise,
    BurstDescending,
    CrackleDescending,
    CrackleRising,
    CrackleShort,
    CrashLayered,
    CrashRepeated,
    HissContinuous,
    HissHighRandom,
    HissTimed,
    PatternNoise,
    PatternTones,
    PairsDescending,
    PairsRepeated,
    PulsesRandom,
    SweepDouble,
    SweepsThree,
    PulsesThree,
    NoiseLong,
    RisingComplex,
}

pub trait SoundSink {
    fn play_sound_effect(&mut self, effect: SoundEffect);
}

/// DOS/BIOS key code. Printable keys occupy the low byte; extended cursor
/// keys use the recovered 327..339 values and therefore must not be truncated.
pub type KeyCode = u16;

/// Key input as used by command routines. A concrete SDL implementation maps
/// host key events onto the original game's BIOS-valued command alphabet.
pub trait KeyInput {
    fn read_key_code(&mut self) -> KeyCode;
}
