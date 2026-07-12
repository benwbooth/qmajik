//! PC-speaker audio synthesis.
//!
//! Turns the [`crate::game::sound`] `PcSpeakerEvent` lists into mono PCM
//! square-wave samples — the same thing the original produced by driving PIT
//! channel 2 through Borland's `sound()`/`delay()`. The square-wave core is
//! adapted from the castleadv port; the event→tone mapping and the timing
//! calibration below are qmajik-specific.
//!
//! ## Calibration (confirmed from the original routines)
//! - Tone routine `3f46:0005` is Borland `sound(freq)`: it loads `1193181/arg`
//!   as the PIT divisor, so the emitted frequency EQUALS `arg`. The values in
//!   `sound.rs` (`pit_divisor`, `center_divisor`, `base_divisor`) are therefore
//!   FREQUENCIES IN HZ, not PIT divisors — the `sound.rs` naming/`pc_speaker_
//!   frequency_millihz` helper invert this and should be corrected.
//! - Delay routine `3ec8:0002` is Borland `delay(ms)` (busy-waits against the
//!   BIOS 18.2 Hz tick at `0040:006c`): one delay/duration unit = 1 millisecond.
//! - The noise loop `37eb6` changes to a fresh random frequency every iteration
//!   with no per-tone delay, `duration / [5194:001c]` (scale = 1) times; its
//!   wall-clock length was CPU-speed dependent, so [`NOISE_TONE_SECONDS`] models
//!   one tone-change slice and is the one tunable knob.

use crate::game::sound::{PcSpeakerDuration, PcSpeakerEvent, PcSpeakerRepeat};

/// Output sample rate (mono). 22.05 kHz is plenty for square waves.
pub const SAMPLE_RATE: u32 = 22_050;
/// One original delay/duration unit in seconds (Borland `delay` → 1 ms/unit).
pub const UNIT_SECONDS: f32 = 0.001;
/// Wall-clock cost of ONE requested iteration of the noise loop `37eb6`.
/// The original divides every requested duration by the CPU-speed
/// calibration `[5194:0x1c]` (a representative ~6 on period hardware),
/// so this folds that divide into the raw per-iteration cost (0.00003 s)
/// — models keep the binary's RAW duration arguments and this is the one
/// playback calibration knob for noise texture/length.
/// Per-iteration wall time of the original's CPU-bound noise loop
/// (`0x37EB6`: rand + div + Borland sound() per step, no delay call —
/// duration is MACHINE-SPEED dependent, calibration word [5194:0x1c]).
/// 10 microseconds matches Ben's DOSBox reference (his live report: the
/// intro drone ran ~2x slower than the port's previous 5 microsecond
/// assumption).
pub const NOISE_ITERATION_SECONDS: f32 = 0.000_010;
/// Hard cap on a single effect's rendered length. The `Interruptible*Sequence`
/// effects loop until a keypress; without input they run indefinitely, so a
/// one-shot render is clamped here.
pub const MAX_EFFECT_SECONDS: f32 = 8.0;
/// Square-wave peak amplitude.
pub const AMPLITUDE: i16 = 8_000;
/// Lowest frequency we will emit (guards against sub-audible/DC from noise math).
const MIN_FREQ_HZ: i32 = 20;

/// Tiny deterministic LCG so synthesis is reproducible and testable. The original
/// used the shared game RNG for its noise jitter; a fixed stream is fine here.
struct Lcg(u32);

impl Lcg {
    fn next_u16(&mut self) -> u32 {
        self.0 = self.0.wrapping_mul(1_103_515_245).wrapping_add(12_345);
        (self.0 >> 16) & 0xffff
    }
}

/// Append `dur_seconds` of a square wave at `freq_hz` (`<= 0` = silence) to `pcm`,
/// with short attack/release fades to avoid click artifacts at edges.
fn push_tone(pcm: &mut Vec<i16>, freq_hz: f32, dur_seconds: f32) {
    let n_samples = (dur_seconds * SAMPLE_RATE as f32) as usize;
    for n in 0..n_samples {
        let sample = if freq_hz <= 0.0 {
            0
        } else {
            let phase = (n as f32 * freq_hz / SAMPLE_RATE as f32).fract();
            let amp = if phase < 0.5 { AMPLITUDE } else { -AMPLITUDE };
            let fade = (n.min(n_samples.saturating_sub(n)) as f32 / 48.0).min(1.0);
            (amp as f32 * fade) as i16
        };
        pcm.push(sample);
    }
}

fn duration_units(duration: PcSpeakerDuration, rng: &mut Lcg) -> u32 {
    match duration {
        PcSpeakerDuration::Fixed { units } => units,
        PcSpeakerDuration::RandomOffset {
            base_units,
            offset_modulus,
        } => {
            base_units as u32
                + if offset_modulus == 0 {
                    0
                } else {
                    rng.next_u16() % offset_modulus as u32
                }
        }
    }
}

fn repeat_count(repeat: PcSpeakerRepeat) -> u32 {
    match repeat {
        PcSpeakerRepeat::Fixed { count } => count as u32,
        PcSpeakerRepeat::DurationScaled { units } => units,
    }
}

fn jittered(center: u16, span: u16, rng: &mut Lcg) -> f32 {
    let jitter = if span == 0 {
        0
    } else {
        (rng.next_u16() % span as u32) as i32 - (span as i32 / 2)
    };
    (center as i32 + jitter).max(MIN_FREQ_HZ) as f32
}

/// Render `steps` iterations of the delay-less noise loop as a phase-continuous
/// square wave whose frequency is re-randomized around `center ± span/2` every
/// sample — the original changed the divisor faster than one output sample, so
/// the audible result is band-limited noise, not distinct tones. `phase` carries
/// across calls to stay click-free. Returns when the effect cap is reached.
fn push_noise(
    pcm: &mut Vec<i16>,
    phase: &mut f32,
    center: u16,
    span: u16,
    steps: u32,
    rng: &mut Lcg,
) {
    let total_seconds = steps as f32 * NOISE_ITERATION_SECONDS;
    let n_samples = (total_seconds * SAMPLE_RATE as f32) as usize;
    let cap = (MAX_EFFECT_SECONDS * SAMPLE_RATE as f32) as usize;
    for n in 0..n_samples {
        if pcm.len() >= cap {
            break;
        }
        let freq = jittered(center, span, rng);
        *phase = (*phase + freq / SAMPLE_RATE as f32).fract();
        let amp = if *phase < 0.5 { AMPLITUDE } else { -AMPLITUDE };
        let fade = (n.min(n_samples.saturating_sub(n)) as f32 / 48.0).min(1.0);
        pcm.push((amp as f32 * fade) as i16);
    }
}

/// Synthesize one effect's event list into mono `i16` PCM at [`SAMPLE_RATE`].
/// `seed` selects the deterministic noise stream.
pub fn synthesize_events(events: &[PcSpeakerEvent], seed: u32) -> Vec<i16> {
    let mut pcm = Vec::new();
    let mut rng = Lcg(seed | 1);
    let mut phase = 0.0f32;
    let cap = (MAX_EFFECT_SECONDS * SAMPLE_RATE as f32) as usize;
    for event in events {
        if pcm.len() >= cap {
            break;
        }
        match *event {
            PcSpeakerEvent::Tone {
                pit_divisor,
                delay_units,
            } => push_tone(
                &mut pcm,
                pit_divisor as f32,
                delay_units as f32 * UNIT_SECONDS,
            ),
            PcSpeakerEvent::Delay { delay_units } => {
                push_tone(&mut pcm, 0.0, delay_units as f32 * UNIT_SECONDS)
            }
            PcSpeakerEvent::CenteredNoise {
                center_divisor,
                divisor_span,
                duration,
            } => {
                let steps = duration_units(duration, &mut rng);
                push_noise(
                    &mut pcm,
                    &mut phase,
                    center_divisor,
                    divisor_span,
                    steps,
                    &mut rng,
                );
            }
            PcSpeakerEvent::RandomToneRun {
                base_divisor,
                divisor_span,
                repeats,
                delay_units,
            } => {
                let count = repeat_count(repeats);
                match delay_units {
                    // No per-tone delay: a rapid run = band noise `[base, base+span)`,
                    // rendered with the phase-accumulator model (centered so the
                    // range matches `base ..= base+span`).
                    None => {
                        let center = base_divisor.saturating_add(divisor_span / 2);
                        push_noise(&mut pcm, &mut phase, center, divisor_span, count, &mut rng);
                    }
                    // A real per-tone delay: distinct tones held `delay` ms each.
                    Some(delay) => {
                        let slice = delay as f32 * UNIT_SECONDS;
                        for _ in 0..count {
                            if pcm.len() >= cap {
                                break;
                            }
                            let freq = base_divisor as f32
                                + if divisor_span == 0 {
                                    0.0
                                } else {
                                    (rng.next_u16() % divisor_span as u32) as f32
                                };
                            push_tone(&mut pcm, freq.max(MIN_FREQ_HZ as f32), slice);
                        }
                    }
                }
            }
            PcSpeakerEvent::StopIfInputPending | PcSpeakerEvent::Silence => {}
        }
    }
    pcm
}

/// Wrap mono `i16` PCM in a minimal 44-byte canonical WAV (PCM, 16-bit, mono).
pub fn to_wav(samples: &[i16], sample_rate: u32) -> Vec<u8> {
    let data_len = (samples.len() * 2) as u32;
    let byte_rate = sample_rate * 2;
    let mut wav = Vec::with_capacity(44 + data_len as usize);
    wav.extend_from_slice(b"RIFF");
    wav.extend_from_slice(&(36 + data_len).to_le_bytes());
    wav.extend_from_slice(b"WAVE");
    wav.extend_from_slice(b"fmt ");
    wav.extend_from_slice(&16u32.to_le_bytes()); // fmt chunk size
    wav.extend_from_slice(&1u16.to_le_bytes()); // PCM
    wav.extend_from_slice(&1u16.to_le_bytes()); // mono
    wav.extend_from_slice(&sample_rate.to_le_bytes());
    wav.extend_from_slice(&byte_rate.to_le_bytes());
    wav.extend_from_slice(&2u16.to_le_bytes()); // block align
    wav.extend_from_slice(&16u16.to_le_bytes()); // bits/sample
    wav.extend_from_slice(b"data");
    wav.extend_from_slice(&data_len.to_le_bytes());
    for &s in samples {
        wav.extend_from_slice(&s.to_le_bytes());
    }
    wav
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::game::sound::OriginalSoundEffect;

    #[test]
    fn tone_and_delay_lengths_match_millisecond_calibration() {
        // 440 Hz for 100 ms, then 50 ms of silence -> 150 ms total at 22050 Hz.
        let events = [
            PcSpeakerEvent::Tone {
                pit_divisor: 440,
                delay_units: 100,
            },
            PcSpeakerEvent::Delay { delay_units: 50 },
        ];
        let pcm = synthesize_events(&events, 1);
        let expected = (0.150 * SAMPLE_RATE as f32) as usize;
        assert_eq!(pcm.len(), expected);
        // The 440 Hz section is non-silent; the delay tail is pure silence.
        assert!(pcm[..2000].iter().any(|&s| s != 0));
        assert!(pcm[pcm.len() - 500..].iter().all(|&s| s == 0));
    }

    #[test]
    fn every_original_effect_synthesizes_nonempty_audio() {
        for selector in 0..=20u16 {
            if let Some(effect) = OriginalSoundEffect::from_selector(selector) {
                let pcm = synthesize_events(&effect.events(), 0x1234);
                assert!(
                    !pcm.is_empty(),
                    "effect {effect:?} (selector {selector}) produced no samples"
                );
            }
        }
    }

    #[test]
    fn wav_header_is_well_formed() {
        let pcm = vec![0i16, 1000, -1000, 0];
        let wav = to_wav(&pcm, SAMPLE_RATE);
        assert_eq!(&wav[0..4], b"RIFF");
        assert_eq!(&wav[8..12], b"WAVE");
        assert_eq!(&wav[36..40], b"data");
        assert_eq!(wav.len(), 44 + pcm.len() * 2);
    }
}
