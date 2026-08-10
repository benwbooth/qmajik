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

/// Recognized keys in the original BIOS-valued command alphabet.
///
/// [`KeyCode`] remains an open host-input value because printable command
/// letters are data. This enum names the closed set of control and extended
/// keys that gameplay compares directly, eliminating duplicated numeric key
/// constants without rejecting other input.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u16)]
pub enum GameKey {
    /// Backspace editing key.
    Backspace = 8,
    /// Enter/Return confirmation key.
    Enter = 13,
    /// Control-T debug/display command.
    ControlT = 20,
    /// Escape/cancel key.
    Escape = 27,
    /// Space, used to advance paginated text.
    Space = b' ' as u16,
    /// Minus, used to move to a previous page.
    Minus = b'-' as u16,
    /// Period/wait command.
    Period = b'.' as u16,
    /// Question mark/full-page command.
    QuestionMark = b'?' as u16,
    /// Lowercase S on the title screen.
    Start = b's' as u16,
    /// Extended Home/northwest key.
    Home = 327,
    /// Extended Up/north key.
    Up = 328,
    /// Extended Page Up/northeast key.
    PageUp = 329,
    /// Extended Left/west key.
    Left = 331,
    /// Extended Right/east key.
    Right = 333,
    /// Extended End/southwest key.
    End = 335,
    /// Extended Down/south key.
    Down = 336,
    /// Extended Page Down/southeast key.
    PageDown = 337,
    /// Extended Insert/recenter key.
    Insert = 338,
    /// Extended Delete key.
    Delete = 339,
}

impl GameKey {
    /// Return the BIOS-compatible key code consumed by translated gameplay.
    pub const fn code(self) -> KeyCode {
        self as KeyCode
    }

    /// Decode a raw input value when it belongs to the named control-key set.
    pub const fn from_code(code: KeyCode) -> Option<Self> {
        match code {
            8 => Some(Self::Backspace),
            13 => Some(Self::Enter),
            20 => Some(Self::ControlT),
            27 => Some(Self::Escape),
            32 => Some(Self::Space),
            45 => Some(Self::Minus),
            46 => Some(Self::Period),
            63 => Some(Self::QuestionMark),
            115 => Some(Self::Start),
            327 => Some(Self::Home),
            328 => Some(Self::Up),
            329 => Some(Self::PageUp),
            331 => Some(Self::Left),
            333 => Some(Self::Right),
            335 => Some(Self::End),
            336 => Some(Self::Down),
            337 => Some(Self::PageDown),
            338 => Some(Self::Insert),
            339 => Some(Self::Delete),
            _ => None,
        }
    }
}

/// Key input as used by command routines. A concrete SDL implementation maps
/// host key events onto the original game's BIOS-valued command alphabet.
pub trait KeyInput {
    /// Read key code.
    fn read_key_code(&mut self) -> KeyCode;
}
