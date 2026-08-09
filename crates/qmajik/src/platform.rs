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
    /// Alternate noise bands for a rough two-tone impact.
    AlternatingNoise,
    /// Alternate two rising tones.
    AlternatingRise,
    /// Descending burst used for a short falling impact.
    BurstDescending,
    /// Randomized crackle whose pitch trends downward.
    CrackleDescending,
    /// Randomized crackle whose pitch trends upward.
    CrackleRising,
    /// Compact randomized crackle.
    CrackleShort,
    /// Several overlapping noise layers for a heavy crash.
    CrashLayered,
    /// Repeated crash pulses.
    CrashRepeated,
    /// Sustained broad-band hiss.
    HissContinuous,
    /// High-pitched randomized hiss.
    HissHighRandom,
    /// Hiss envelope with a recovered fixed duration.
    HissTimed,
    /// Recovered rhythmic noise pattern.
    PatternNoise,
    /// Recovered rhythmic pitched-tone pattern.
    PatternTones,
    /// Pairs of tones descending in pitch.
    PairsDescending,
    /// Repeated pairs of fixed tones.
    PairsRepeated,
    /// Pulses whose frequencies are selected pseudo-randomly.
    PulsesRandom,
    /// Two consecutive frequency sweeps.
    SweepDouble,
    /// Three consecutive frequency sweeps.
    SweepsThree,
    /// Three distinct pitched pulses.
    PulsesThree,
    /// Long-form randomized noise envelope.
    NoiseLong,
    /// Multi-stage rising tone used for the most elaborate cue.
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
