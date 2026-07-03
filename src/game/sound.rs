pub const PC_SPEAKER_PIT_CLOCK_HZ: u32 = 1_193_182;
pub const TRAP_DOOR_NEAR_MISS_SOUND_SELECTOR: u16 = 6;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PcSpeakerEvent {
    Tone { pit_divisor: u16, delay_units: u16 },
    Silence,
}

pub fn pc_speaker_frequency_millihz(pit_divisor: u16) -> Option<u32> {
    if pit_divisor == 0 {
        return None;
    }

    Some((PC_SPEAKER_PIT_CLOCK_HZ * 1000) / pit_divisor as u32)
}

pub fn sound_selector_events(selector: u16) -> Option<Vec<PcSpeakerEvent>> {
    match selector {
        TRAP_DOOR_NEAR_MISS_SOUND_SELECTOR => Some(trap_door_near_miss_sound_events()),
        _ => None,
    }
}

pub fn trap_door_near_miss_sound_events() -> Vec<PcSpeakerEvent> {
    let mut events = Vec::new();
    let mut low_divisor = 0x03e8;
    while low_divisor < 0x36b0 {
        append_alternating_tone_pair(&mut events, low_divisor, low_divisor + 0x03e8, 2, 10);
        low_divisor += 0x07d0;
    }
    events.push(PcSpeakerEvent::Silence);
    events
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

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn pit_divisor_converts_to_millihertz_without_floating_point() {
        assert_eq!(pc_speaker_frequency_millihz(1000), Some(1_193_182));
        assert_eq!(pc_speaker_frequency_millihz(0), None);
    }

    #[test]
    fn unknown_selectors_have_no_translated_sound_plan_yet() {
        assert_eq!(sound_selector_events(0), None);
        assert_eq!(sound_selector_events(0x15), None);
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
}
