//! Host services consumed by gameplay code.
//!
//! SDL, files, keyboard input, timing, and PC-speaker audio belong behind
//! traits in this module. Gameplay modules therefore translate the recovered
//! decisions directly without depending on a particular windowing backend.

/// The original `random_below` contract: return a value in `1..=upper`.
pub trait RandomSource {
    /// Choose a random below.
    fn random_below(&mut self, upper: i16) -> i16;
}

/// Player-facing message output used by logic that can complete a game.
pub trait MessageSink {
    /// Write message line.
    fn write_message_line(&mut self, text: &str);
}

/// Original PC-speaker selector. The semantic variants retain the recovered
/// waveform names instead of leaking selector numbers through gameplay code.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum SoundEffect {
    /// Use the alternating noise case.
    AlternatingNoise,
    /// Use the alternating rise case.
    AlternatingRise,
    /// Use the burst descending case.
    BurstDescending,
    /// Use the crackle descending case.
    CrackleDescending,
    /// Use the crackle rising case.
    CrackleRising,
    /// Use the crackle short case.
    CrackleShort,
    /// Use the crash layered case.
    CrashLayered,
    /// Use the crash repeated case.
    CrashRepeated,
    /// Use the hiss continuous case.
    HissContinuous,
    /// Use the hiss high random case.
    HissHighRandom,
    /// Use the hiss timed case.
    HissTimed,
    /// Use the pattern noise case.
    PatternNoise,
    /// Use the pattern tones case.
    PatternTones,
    /// Use the pairs descending case.
    PairsDescending,
    /// Use the pairs repeated case.
    PairsRepeated,
    /// Use the pulses random case.
    PulsesRandom,
    /// Use the sweep double case.
    SweepDouble,
    /// Use the sweeps three case.
    SweepsThree,
    /// Use the pulses three case.
    PulsesThree,
    /// Use the noise long case.
    NoiseLong,
    /// Use the rising complex case.
    RisingComplex,
}

/// Host and cross-module services required by sound sink.
pub trait SoundSink {
    /// Play sound effect.
    fn play_sound_effect(&mut self, effect: SoundEffect);
}

/// DOS/BIOS key code. Printable keys occupy the low byte; extended cursor
/// keys use the recovered 327..339 values and therefore must not be truncated.
pub type KeyCode = u16;

/// Key input as used by command routines. A concrete SDL implementation maps
/// host key events onto the original game's BIOS-valued command alphabet.
pub trait KeyInput {
    /// Read key code.
    fn read_key_code(&mut self) -> KeyCode;
}
