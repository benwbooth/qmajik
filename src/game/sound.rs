pub const PC_SPEAKER_PIT_CLOCK_HZ: u32 = 1_193_182;
pub const CURRENT_ACTOR_SUCCESSFUL_STEP_SOUND_SELECTOR: u16 = 0;
pub const CURRENT_ACTOR_OCCUPIED_ACTOR_HIT_SOUND_SELECTOR: u16 = 1;
pub const CURRENT_ACTOR_WALL_DIGGING_SOUND_SELECTOR: u16 = 4;
pub const TRAP_DOOR_NEAR_MISS_SOUND_SELECTOR: u16 = 6;
pub const ACTOR_ADVANCEMENT_SOUND_SELECTOR: u16 = 8;
pub const SPECIAL_TERRAIN_SLIDE_SOUND_SELECTOR: u16 = 10;
pub const PLAYER_DEATH_SOUND_SELECTOR: u16 = 20;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OriginalSoundEffect {
    RollingCaveRumble,
    LongRumbleRoll,
    LowHighPulse,
    ShortRumbleRoll,
    ChaoticSparkle,
    LowWarningPulse,
    TrapDoorNearMiss,
    AlarmSweepWithRumble,
    ShortRisingSweep,
    CrashWithScatterTones,
    SustainedHighNoise,
    WidebandStatic,
    SustainedWidebandStatic,
    HighWarble,
    ExtendedRumbleAndStatic,
    ShortRumbleTrapSweep,
    ThreeRisingChirps,
    TripleLowDrone,
    InterruptibleAlarmPulseSequence,
    AlternatingWindRumble,
    InterruptibleDeepPulseSequence,
}

impl OriginalSoundEffect {
    pub fn from_selector(selector: u16) -> Option<Self> {
        match selector {
            CURRENT_ACTOR_SUCCESSFUL_STEP_SOUND_SELECTOR => Some(Self::RollingCaveRumble),
            CURRENT_ACTOR_OCCUPIED_ACTOR_HIT_SOUND_SELECTOR => Some(Self::LongRumbleRoll),
            2 => Some(Self::LowHighPulse),
            3 => Some(Self::ShortRumbleRoll),
            CURRENT_ACTOR_WALL_DIGGING_SOUND_SELECTOR => Some(Self::ChaoticSparkle),
            5 => Some(Self::LowWarningPulse),
            TRAP_DOOR_NEAR_MISS_SOUND_SELECTOR => Some(Self::TrapDoorNearMiss),
            7 => Some(Self::AlarmSweepWithRumble),
            ACTOR_ADVANCEMENT_SOUND_SELECTOR => Some(Self::ShortRisingSweep),
            9 => Some(Self::CrashWithScatterTones),
            SPECIAL_TERRAIN_SLIDE_SOUND_SELECTOR => Some(Self::SustainedHighNoise),
            11 => Some(Self::WidebandStatic),
            12 => Some(Self::SustainedWidebandStatic),
            13 => Some(Self::HighWarble),
            14 => Some(Self::ExtendedRumbleAndStatic),
            15 => Some(Self::ShortRumbleTrapSweep),
            16 => Some(Self::ThreeRisingChirps),
            17 => Some(Self::TripleLowDrone),
            18 => Some(Self::InterruptibleAlarmPulseSequence),
            19 => Some(Self::AlternatingWindRumble),
            PLAYER_DEATH_SOUND_SELECTOR => Some(Self::InterruptibleDeepPulseSequence),
            _ => None,
        }
    }

    pub fn selector(self) -> u16 {
        match self {
            Self::RollingCaveRumble => CURRENT_ACTOR_SUCCESSFUL_STEP_SOUND_SELECTOR,
            Self::LongRumbleRoll => CURRENT_ACTOR_OCCUPIED_ACTOR_HIT_SOUND_SELECTOR,
            Self::LowHighPulse => 2,
            Self::ShortRumbleRoll => 3,
            Self::ChaoticSparkle => CURRENT_ACTOR_WALL_DIGGING_SOUND_SELECTOR,
            Self::LowWarningPulse => 5,
            Self::TrapDoorNearMiss => TRAP_DOOR_NEAR_MISS_SOUND_SELECTOR,
            Self::AlarmSweepWithRumble => 7,
            Self::ShortRisingSweep => 8,
            Self::CrashWithScatterTones => 9,
            Self::SustainedHighNoise => SPECIAL_TERRAIN_SLIDE_SOUND_SELECTOR,
            Self::WidebandStatic => 11,
            Self::SustainedWidebandStatic => 12,
            Self::HighWarble => 13,
            Self::ExtendedRumbleAndStatic => 14,
            Self::ShortRumbleTrapSweep => 15,
            Self::ThreeRisingChirps => 16,
            Self::TripleLowDrone => 17,
            Self::InterruptibleAlarmPulseSequence => 18,
            Self::AlternatingWindRumble => 19,
            Self::InterruptibleDeepPulseSequence => 20,
        }
    }

    pub fn events(self) -> Vec<PcSpeakerEvent> {
        match self {
            Self::RollingCaveRumble => rolling_cave_rumble_events(),
            Self::LongRumbleRoll => long_rumble_roll_events(),
            Self::LowHighPulse => low_high_pulse_events(),
            Self::ShortRumbleRoll => short_rumble_roll_events(),
            Self::ChaoticSparkle => chaotic_sparkle_events(),
            Self::LowWarningPulse => low_warning_pulse_events(),
            Self::TrapDoorNearMiss => trap_door_near_miss_sound_events(),
            Self::AlarmSweepWithRumble => alarm_sweep_with_rumble_events(),
            Self::ShortRisingSweep => short_rising_sweep_events(),
            Self::CrashWithScatterTones => crash_with_scatter_tones_events(),
            Self::SustainedHighNoise => sustained_high_noise_events(),
            Self::WidebandStatic => wideband_static_events(),
            Self::SustainedWidebandStatic => sustained_wideband_static_events(),
            Self::HighWarble => high_warble_events(),
            Self::ExtendedRumbleAndStatic => extended_rumble_and_static_events(),
            Self::ShortRumbleTrapSweep => short_rumble_trap_sweep_events(),
            Self::ThreeRisingChirps => three_rising_chirps_events(),
            Self::TripleLowDrone => triple_low_drone_events(),
            Self::InterruptibleAlarmPulseSequence => interruptible_alarm_pulse_sequence_events(),
            Self::AlternatingWindRumble => alternating_wind_rumble_events(),
            Self::InterruptibleDeepPulseSequence => interruptible_deep_pulse_sequence_events(),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PcSpeakerDuration {
    Fixed {
        units: u32,
    },
    RandomOffset {
        base_units: u16,
        offset_modulus: u16,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PcSpeakerRepeat {
    Fixed { count: u16 },
    DurationScaled { units: u32 },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PcSpeakerEvent {
    CenteredNoise {
        center_divisor: u16,
        divisor_span: u16,
        duration: PcSpeakerDuration,
    },
    RandomToneRun {
        base_divisor: u16,
        divisor_span: u16,
        repeats: PcSpeakerRepeat,
        delay_units: Option<u16>,
    },
    Tone {
        pit_divisor: u16,
        delay_units: u16,
    },
    Delay {
        delay_units: u16,
    },
    StopIfInputPending,
    Silence,
}

pub fn pc_speaker_frequency_millihz(pit_divisor: u16) -> Option<u32> {
    if pit_divisor == 0 {
        return None;
    }

    Some((PC_SPEAKER_PIT_CLOCK_HZ * 1000) / pit_divisor as u32)
}

pub fn sound_selector_events(selector: u16) -> Option<Vec<PcSpeakerEvent>> {
    OriginalSoundEffect::from_selector(selector).map(OriginalSoundEffect::events)
}

fn rolling_cave_rumble_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_rumble_downshift(&mut events);
    events.push(PcSpeakerEvent::Delay { delay_units: 40 });
    append_rumble_downshift(&mut events);
    push_silence(&mut events);
    events
}

fn long_rumble_roll_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_rumble_roll(&mut events, 10);
    append_centered_noise(&mut events, 10_000, 5_000, fixed_duration(9_000));
    push_silence(&mut events);
    events
}

fn low_high_pulse_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_low_high_pulses(&mut events, 4);
    push_silence(&mut events);
    events
}

fn short_rumble_roll_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_rumble_roll(&mut events, 6);
    push_silence(&mut events);
    events
}

fn chaotic_sparkle_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_random_tone_run(&mut events, 6_000, 7_000, fixed_repeats(150), Some(1));
    push_silence(&mut events);
    events
}

fn low_warning_pulse_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_centered_noise(&mut events, 300, 200, fixed_duration(60));
    append_alternating_tone_pair(&mut events, 20, 50, 50, 3);
    push_silence(&mut events);
    events
}

fn alarm_sweep_with_rumble_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_alternating_tone_pair(&mut events, 2_000, 5_000, 50, 2);
    append_alternating_tone_pair(&mut events, 6_000, 9_000, 50, 4);
    append_tone_sweep(&mut events, 6_000, 7_000, 5, 40);
    // The staircase ends with nosound BEFORE the closing static
    // (selector-7 capture: ..., 6960, nosound, noise, nosound).
    push_silence(&mut events);
    append_centered_noise(&mut events, 7_000, 250, fixed_duration(18_000));
    push_silence(&mut events);
    events
}

fn short_rising_sweep_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_tone_sweep(&mut events, 500, 1_000, 10, 100);
    // Each ramp closes with its own nosound (selector-8 capture:
    // 500..900, nosound, 1000..1150, nosound, nosound).
    push_silence(&mut events);
    append_tone_sweep(&mut events, 1_000, 1_200, 20, 50);
    // The dispatcher double-closes: the selector routine's nosound plus
    // the shared epilogue's (push_silence dedupes, so push directly).
    push_silence(&mut events);
    events.push(PcSpeakerEvent::Silence);
    events
}

fn crash_with_scatter_tones_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_rumble_downshift(&mut events);
    events.push(PcSpeakerEvent::Delay { delay_units: 50 });
    append_random_tone_run(&mut events, 2_000, 8_000, fixed_repeats(100), Some(1));
    push_silence(&mut events);
    events.push(PcSpeakerEvent::Delay { delay_units: 20 });
    append_random_tone_run(&mut events, 200, 4_000, fixed_repeats(100), Some(1));
    push_silence(&mut events);
    events
}

fn sustained_high_noise_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_centered_noise(&mut events, 10_000, 3_000, fixed_duration(30_000));
    push_silence(&mut events);
    events
}

fn wideband_static_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_random_tone_run(
        &mut events,
        21,
        31_000,
        duration_scaled_repeats(2_400),
        Some(1),
    );
    push_silence(&mut events);
    events
}

fn sustained_wideband_static_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_random_tone_run(
        &mut events,
        21,
        31_000,
        duration_scaled_repeats(24_000),
        None,
    );
    push_silence(&mut events);
    events
}

fn high_warble_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_alternating_tone_pair(&mut events, 9_500, 10_000, 10, 35);
    append_alternating_tone_pair(&mut events, 9_000, 9_500, 10, 35);
    push_silence(&mut events);
    events
}

fn extended_rumble_and_static_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_centered_noise(&mut events, 500, 200, fixed_duration(120));
    events.push(PcSpeakerEvent::Delay { delay_units: 40 });
    append_centered_noise(&mut events, 200, 100, fixed_duration(180));
    events.push(PcSpeakerEvent::Delay { delay_units: 40 });
    append_centered_noise(&mut events, 100, 50, fixed_duration(300));
    events.push(PcSpeakerEvent::Delay { delay_units: 40 });
    append_centered_noise(&mut events, 100, 50, fixed_duration(300));
    events.push(PcSpeakerEvent::Delay { delay_units: 40 });
    append_low_high_pulses(&mut events, 8);
    append_random_tone_run(
        &mut events,
        21,
        31_000,
        duration_scaled_repeats(30_000),
        None,
    );
    append_centered_noise(&mut events, 9_000, 4_000, fixed_duration(15_000));
    push_silence(&mut events);
    events
}

fn short_rumble_trap_sweep_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_low_high_pulses(&mut events, 2);
    append_trap_door_near_miss_sweep(&mut events);
    push_silence(&mut events);
    events
}

fn three_rising_chirps_events() -> Vec<PcSpeakerEvent> {
    // Each chirp closes with nosound before the inter-chirp gap; the
    // final chirp double-closes (selector-16 capture).
    let mut events = Vec::new();
    append_tone_sweep(&mut events, 60, 100, 10, 10);
    push_silence(&mut events);
    events.push(PcSpeakerEvent::Delay { delay_units: 20 });
    append_tone_sweep(&mut events, 60, 200, 10, 10);
    push_silence(&mut events);
    events.push(PcSpeakerEvent::Delay { delay_units: 20 });
    append_tone_sweep(&mut events, 60, 300, 10, 10);
    push_silence(&mut events);
    events.push(PcSpeakerEvent::Silence);
    events
}

fn triple_low_drone_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_centered_noise(&mut events, 500, 500, fixed_duration(3_600));
    push_silence(&mut events);
    events.push(PcSpeakerEvent::Delay { delay_units: 110 });
    append_centered_noise(&mut events, 500, 500, fixed_duration(3_600));
    push_silence(&mut events);
    events.push(PcSpeakerEvent::Delay { delay_units: 110 });
    append_centered_noise(&mut events, 500, 500, fixed_duration(3_600));
    push_silence(&mut events);
    events
}

fn interruptible_alarm_pulse_sequence_events() -> Vec<PcSpeakerEvent> {
    // The title low-note drone (sound-service selector 0x12), RAW capture
    // values — the CPU-speed calibration divide (`dur / [5194:0x1c]`) is
    // applied uniformly by the playback conversion (audio.rs
    // NOISE_ITERATION_SECONDS), not baked per selector.
    let mut events = Vec::new();
    append_centered_noise(&mut events, 40, 4, fixed_duration(42_000));
    append_centered_noise(&mut events, 100, 4, fixed_duration(42_000));
    for _ in 0..3 {
        append_centered_noise(&mut events, 40, 4, fixed_duration(30_000));
    }
    events.push(PcSpeakerEvent::StopIfInputPending);
    for _ in 0..3 {
        append_centered_noise(&mut events, 100, 4, fixed_duration(30_000));
    }
    events.push(PcSpeakerEvent::StopIfInputPending);
    for _ in 0..3 {
        append_centered_noise(&mut events, 40, 4, fixed_duration(30_000));
    }
    push_silence(&mut events);
    events
}

fn alternating_wind_rumble_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    for _ in 0..15 {
        append_centered_noise(&mut events, 5_800, 3_000, fixed_duration(1_500));
        append_centered_noise(&mut events, 6_400, 2_000, fixed_duration(1_500));
    }
    push_silence(&mut events);
    events
}

fn interruptible_deep_pulse_sequence_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();

    append_deep_pulse_opening(&mut events, 130, 42_000);
    append_centered_noise(&mut events, 130, 4, fixed_duration(30_000));
    append_repeated_centered_noise(&mut events, 174, 4, 60_000, 3);
    events.push(PcSpeakerEvent::StopIfInputPending);

    append_deep_pulse_opening(&mut events, 130, 42_000);
    append_centered_noise(&mut events, 174, 4, fixed_duration(30_000));
    append_repeated_centered_noise(&mut events, 220, 4, 60_000, 3);
    events.push(PcSpeakerEvent::StopIfInputPending);

    for _ in 0..2 {
        append_deep_pulse_opening(&mut events, 130, 42_000);
        append_centered_noise(&mut events, 174, 4, fixed_duration(30_000));
        append_repeated_centered_noise(&mut events, 220, 4, 36_000, 2);
        events.push(PcSpeakerEvent::StopIfInputPending);
    }

    append_deep_pulse_opening(&mut events, 130, 42_000);
    append_centered_noise(&mut events, 174, 4, fixed_duration(30_000));
    append_repeated_centered_noise(&mut events, 220, 4, 60_000, 3);
    push_silence(&mut events);
    events
}

pub fn trap_door_near_miss_sound_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    append_trap_door_near_miss_sweep(&mut events);
    push_silence(&mut events);
    events
}

fn append_trap_door_near_miss_sweep(events: &mut Vec<PcSpeakerEvent>) {
    let mut low_divisor = 0x03e8;
    while low_divisor < 0x36b0 {
        append_alternating_tone_pair(events, low_divisor, low_divisor + 0x03e8, 2, 10);
        low_divisor += 0x07d0;
    }
}

fn append_alternating_tone_pair(
    events: &mut Vec<PcSpeakerEvent>,
    first_divisor: u16,
    second_divisor: u16,
    delay_units: u16,
    repeats: u16,
) {
    for _ in 0..repeats {
        events.push(PcSpeakerEvent::Tone {
            pit_divisor: first_divisor,
            delay_units,
        });
        events.push(PcSpeakerEvent::Tone {
            pit_divisor: second_divisor,
            delay_units,
        });
    }
}

fn append_rumble_downshift(events: &mut Vec<PcSpeakerEvent>) {
    append_centered_noise(events, 500, 200, fixed_duration(120));
    append_centered_noise(events, 200, 100, fixed_duration(180));
    append_centered_noise(events, 100, 50, fixed_duration(300));
}

fn append_rumble_roll(events: &mut Vec<PcSpeakerEvent>, repeats: u16) {
    for _ in 0..repeats {
        append_centered_noise(events, 300, 5, random_offset_duration(20, 10));
        append_centered_noise(events, 10_000, 3_000, fixed_duration(300));
        append_centered_noise(events, 5_000, 500, fixed_duration(300));
    }
}

fn append_low_high_pulses(events: &mut Vec<PcSpeakerEvent>, repeats: u16) {
    for _ in 0..repeats {
        append_centered_noise(events, 20, 1, fixed_duration(300));
        append_centered_noise(events, 3_000, 5, random_offset_duration(20, 10));
    }
}

fn append_deep_pulse_opening(events: &mut Vec<PcSpeakerEvent>, center_divisor: u16, duration: u32) {
    append_centered_noise(events, center_divisor, 4, fixed_duration(duration));
    push_silence(events);
    events.push(PcSpeakerEvent::Delay { delay_units: 50 });
}

fn append_repeated_centered_noise(
    events: &mut Vec<PcSpeakerEvent>,
    center_divisor: u16,
    divisor_span: u16,
    duration_units: u32,
    repeats: u16,
) {
    for _ in 0..repeats {
        append_centered_noise(
            events,
            center_divisor,
            divisor_span,
            fixed_duration(duration_units),
        );
    }
}

fn append_centered_noise(
    events: &mut Vec<PcSpeakerEvent>,
    center_divisor: u16,
    divisor_span: u16,
    duration: PcSpeakerDuration,
) {
    events.push(PcSpeakerEvent::CenteredNoise {
        center_divisor,
        divisor_span,
        duration,
    });
}

fn append_random_tone_run(
    events: &mut Vec<PcSpeakerEvent>,
    base_divisor: u16,
    divisor_span: u16,
    repeats: PcSpeakerRepeat,
    delay_units: Option<u16>,
) {
    events.push(PcSpeakerEvent::RandomToneRun {
        base_divisor,
        divisor_span,
        repeats,
        delay_units,
    });
}

fn append_tone_sweep(
    events: &mut Vec<PcSpeakerEvent>,
    start_divisor: u16,
    end_divisor: u16,
    delay_units: u16,
    step: u16,
) {
    let mut pit_divisor = start_divisor;
    while pit_divisor < end_divisor {
        events.push(PcSpeakerEvent::Tone {
            pit_divisor,
            delay_units,
        });
        pit_divisor += step;
    }
}

/// The `0x37f2e` two-tone alternator: `count` pairs of (a, b) tones at
/// `delay_ms` each, ended by the fn's own nosound.
fn append_alternator(
    events: &mut Vec<PcSpeakerEvent>,
    freq_a: u16,
    freq_b: u16,
    delay_ms: u16,
    count: u16,
) {
    for _ in 0..count {
        events.push(PcSpeakerEvent::Tone {
            pit_divisor: freq_a,
            delay_units: delay_ms,
        });
        events.push(PcSpeakerEvent::Tone {
            pit_divisor: freq_b,
            delay_units: delay_ms,
        });
    }
    events.push(PcSpeakerEvent::Silence);
}

/// The title INTRO one-shot, DATA-EXACT from the booted original's audio
/// event capture (the 0x3f465/0x37eb6/0x37f2e stub log, 2026-07-11):
/// two fast high trills (35x 9500/10000 Hz then 35x 9000/9500 Hz, 10 ms),
/// two slow two-tone calls (2x 2000/5000 Hz, 4x 6000/9000 Hz, 50 ms), a
/// 25-step rising staircase (6000..6960 Hz, +40 Hz per 5 ms), and a high
/// noise burst (7000 +/- 125, 18000 iterations).
pub fn title_intro_events() -> Vec<PcSpeakerEvent> {
    let mut events = vec![PcSpeakerEvent::Delay { delay_units: 1 }];
    append_alternator(&mut events, 9500, 10000, 10, 35);
    append_alternator(&mut events, 9000, 9500, 10, 35);
    events.push(PcSpeakerEvent::Silence);
    append_alternator(&mut events, 2000, 5000, 50, 2);
    append_alternator(&mut events, 6000, 9000, 50, 4);
    for step in 0..25u16 {
        events.push(PcSpeakerEvent::Tone {
            pit_divisor: 6000 + step * 40,
            delay_units: 5,
        });
    }
    events.push(PcSpeakerEvent::Silence);
    events.push(PcSpeakerEvent::CenteredNoise {
        center_divisor: 7000,
        divisor_span: 250,
        duration: PcSpeakerDuration::Fixed { units: 18_000 },
    });
    events.push(PcSpeakerEvent::Silence);
    events
}

/// One period of the title key-wait DRONE (capture-derived, 12 events):
/// low 40/100 Hz noise phrases alternating in a 2+9 pattern.
pub fn title_drone_loop_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    let phrases: [(u16, u32); 11] = [
        (40, 42_000),
        (100, 42_000),
        (40, 30_000),
        (40, 30_000),
        (40, 30_000),
        (100, 30_000),
        (100, 30_000),
        (100, 30_000),
        (40, 30_000),
        (40, 30_000),
        (40, 30_000),
    ];
    for (center, units) in phrases {
        events.push(PcSpeakerEvent::CenteredNoise {
            center_divisor: center,
            divisor_span: 4,
            duration: PcSpeakerDuration::Fixed { units },
        });
    }
    events.push(PcSpeakerEvent::Silence);
    events
}

fn push_silence(events: &mut Vec<PcSpeakerEvent>) {
    if !matches!(events.last(), Some(PcSpeakerEvent::Silence)) {
        events.push(PcSpeakerEvent::Silence);
    }
}

fn fixed_duration(units: u32) -> PcSpeakerDuration {
    PcSpeakerDuration::Fixed { units }
}

fn random_offset_duration(base_units: u16, offset_modulus: u16) -> PcSpeakerDuration {
    PcSpeakerDuration::RandomOffset {
        base_units,
        offset_modulus,
    }
}

fn fixed_repeats(count: u16) -> PcSpeakerRepeat {
    PcSpeakerRepeat::Fixed { count }
}

fn duration_scaled_repeats(units: u32) -> PcSpeakerRepeat {
    PcSpeakerRepeat::DurationScaled { units }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn pit_divisor_converts_to_millihertz_without_floating_point() {
        assert_eq!(pc_speaker_frequency_millihz(1000), Some(1_193_182));
        assert_eq!(pc_speaker_frequency_millihz(0), None);
    }

    #[test]
    fn all_recovered_sound_selectors_have_named_plans() {
        for selector in 0..=20 {
            let effect = OriginalSoundEffect::from_selector(selector).unwrap();
            assert_eq!(effect.selector(), selector);
            assert_eq!(sound_selector_events(selector), Some(effect.events()));
        }

        assert_eq!(sound_selector_events(0x15), None);
    }

    #[test]
    fn current_actor_successful_step_sound_selector_maps_to_recovered_rumble() {
        assert_eq!(
            OriginalSoundEffect::from_selector(CURRENT_ACTOR_SUCCESSFUL_STEP_SOUND_SELECTOR),
            Some(OriginalSoundEffect::RollingCaveRumble)
        );
    }

    #[test]
    fn current_actor_occupied_actor_hit_sound_selector_maps_to_recovered_rumble() {
        assert_eq!(
            OriginalSoundEffect::from_selector(CURRENT_ACTOR_OCCUPIED_ACTOR_HIT_SOUND_SELECTOR),
            Some(OriginalSoundEffect::LongRumbleRoll)
        );
    }

    #[test]
    fn current_actor_wall_digging_sound_selector_maps_to_recovered_sparkle() {
        assert_eq!(
            OriginalSoundEffect::from_selector(CURRENT_ACTOR_WALL_DIGGING_SOUND_SELECTOR),
            Some(OriginalSoundEffect::ChaoticSparkle)
        );
    }

    #[test]
    fn player_death_sound_selector_maps_to_recovered_deep_pulse() {
        assert_eq!(
            OriginalSoundEffect::from_selector(PLAYER_DEATH_SOUND_SELECTOR),
            Some(OriginalSoundEffect::InterruptibleDeepPulseSequence)
        );
    }

    #[test]
    fn rolling_cave_rumble_matches_original_downshift_pattern() {
        let events =
            sound_selector_events(OriginalSoundEffect::RollingCaveRumble.selector()).unwrap();

        assert_eq!(
            events,
            [
                centered_noise(500, 200, fixed_duration(120)),
                centered_noise(200, 100, fixed_duration(180)),
                centered_noise(100, 50, fixed_duration(300)),
                PcSpeakerEvent::Delay { delay_units: 40 },
                centered_noise(500, 200, fixed_duration(120)),
                centered_noise(200, 100, fixed_duration(180)),
                centered_noise(100, 50, fixed_duration(300)),
                PcSpeakerEvent::Silence,
            ]
        );
    }

    #[test]
    fn random_tone_selectors_preserve_repeat_and_duration_sources() {
        assert_eq!(
            sound_selector_events(OriginalSoundEffect::ChaoticSparkle.selector()).unwrap(),
            [
                random_tone_run(6_000, 7_000, fixed_repeats(150), Some(1)),
                PcSpeakerEvent::Silence,
            ]
        );
        assert_eq!(
            sound_selector_events(OriginalSoundEffect::SustainedWidebandStatic.selector()).unwrap(),
            [
                random_tone_run(21, 31_000, duration_scaled_repeats(24_000), None),
                PcSpeakerEvent::Silence,
            ]
        );
    }

    #[test]
    fn trap_door_near_miss_sound_matches_original_selector_six_sweep() {
        let events = sound_selector_events(TRAP_DOOR_NEAR_MISS_SOUND_SELECTOR).unwrap();

        assert_eq!(events.len(), 141);
        assert_eq!(
            &events[..4],
            [
                PcSpeakerEvent::Tone {
                    pit_divisor: 1000,
                    delay_units: 2,
                },
                PcSpeakerEvent::Tone {
                    pit_divisor: 2000,
                    delay_units: 2,
                },
                PcSpeakerEvent::Tone {
                    pit_divisor: 1000,
                    delay_units: 2,
                },
                PcSpeakerEvent::Tone {
                    pit_divisor: 2000,
                    delay_units: 2,
                },
            ]
        );
        assert_eq!(
            &events[20..24],
            [
                PcSpeakerEvent::Tone {
                    pit_divisor: 3000,
                    delay_units: 2,
                },
                PcSpeakerEvent::Tone {
                    pit_divisor: 4000,
                    delay_units: 2,
                },
                PcSpeakerEvent::Tone {
                    pit_divisor: 3000,
                    delay_units: 2,
                },
                PcSpeakerEvent::Tone {
                    pit_divisor: 4000,
                    delay_units: 2,
                },
            ]
        );
        assert_eq!(
            &events[138..],
            [
                PcSpeakerEvent::Tone {
                    pit_divisor: 13000,
                    delay_units: 2,
                },
                PcSpeakerEvent::Tone {
                    pit_divisor: 14000,
                    delay_units: 2,
                },
                PcSpeakerEvent::Silence,
            ]
        );
        assert_eq!(
            events
                .iter()
                .filter(|event| matches!(event, PcSpeakerEvent::Tone { .. }))
                .count(),
            140
        );
    }

    #[test]
    fn alarm_sweep_with_rumble_keeps_alternating_sweep_and_noise_tail() {
        let events =
            sound_selector_events(OriginalSoundEffect::AlarmSweepWithRumble.selector()).unwrap();

        assert_eq!(events.len(), 40);
        assert_eq!(
            &events[..4],
            [
                PcSpeakerEvent::Tone {
                    pit_divisor: 2_000,
                    delay_units: 50,
                },
                PcSpeakerEvent::Tone {
                    pit_divisor: 5_000,
                    delay_units: 50,
                },
                PcSpeakerEvent::Tone {
                    pit_divisor: 2_000,
                    delay_units: 50,
                },
                PcSpeakerEvent::Tone {
                    pit_divisor: 5_000,
                    delay_units: 50,
                },
            ]
        );
        assert_eq!(
            &events[36..],
            [
                PcSpeakerEvent::Tone {
                    pit_divisor: 6_960,
                    delay_units: 5,
                },
                // The staircase's own nosound precedes the closing static
                // (selector-7 capture — verified by tools/audiolog_diff.py).
                PcSpeakerEvent::Silence,
                centered_noise(7_000, 250, fixed_duration(18_000)),
                PcSpeakerEvent::Silence,
            ]
        );
    }

    #[test]
    fn interruptible_deep_pulse_sequence_preserves_abort_checks() {
        let events =
            sound_selector_events(OriginalSoundEffect::InterruptibleDeepPulseSequence.selector())
                .unwrap();

        assert_eq!(
            events
                .iter()
                .filter(|event| matches!(event, PcSpeakerEvent::StopIfInputPending))
                .count(),
            4
        );
        assert_eq!(
            &events[..3],
            [
                centered_noise(130, 4, fixed_duration(42_000)),
                PcSpeakerEvent::Silence,
                PcSpeakerEvent::Delay { delay_units: 50 },
            ]
        );
        assert_eq!(
            &events[events.len() - 4..],
            [
                centered_noise(220, 4, fixed_duration(60_000)),
                centered_noise(220, 4, fixed_duration(60_000)),
                centered_noise(220, 4, fixed_duration(60_000)),
                PcSpeakerEvent::Silence,
            ]
        );
    }

    fn centered_noise(
        center_divisor: u16,
        divisor_span: u16,
        duration: PcSpeakerDuration,
    ) -> PcSpeakerEvent {
        PcSpeakerEvent::CenteredNoise {
            center_divisor,
            divisor_span,
            duration,
        }
    }

    fn random_tone_run(
        base_divisor: u16,
        divisor_span: u16,
        repeats: PcSpeakerRepeat,
        delay_units: Option<u16>,
    ) -> PcSpeakerEvent {
        PcSpeakerEvent::RandomToneRun {
            base_divisor,
            divisor_span,
            repeats,
            delay_units,
        }
    }
}
