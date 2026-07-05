//! Live PC-speaker playback: synthesize each sound effect ON THE FLY when the
//! game triggers it and stream the samples straight to the audio device via
//! rodio/cpal. Nothing is pre-rendered or read from disk during play — the WAV
//! export in `main.rs` is only a dev/verification tool.
//!
//! Feature-gated behind `audio` so the pure-Rust synthesis core
//! ([`crate::game::audio`]) still builds and tests without system audio libs.

use rodio::buffer::SamplesBuffer;
use rodio::{OutputStream, OutputStreamHandle, Source};

use crate::game::audio::{synthesize_events, SAMPLE_RATE};
use crate::game::sound::{OriginalSoundEffect, PcSpeakerEvent};

/// Holds the output device handle. Effects are fire-and-forget and mix together,
/// matching how the original just kicked the speaker and moved on.
pub struct SpeakerAudio {
    stream: Option<(OutputStream, OutputStreamHandle)>,
    /// Advances per effect so successive noise bursts don't reuse the same
    /// pseudo-random stream (the original reseeded from the live game RNG).
    seed: u32,
}

impl SpeakerAudio {
    /// Open the default output device. Returns a silent instance if none is
    /// available (headless/no-audio), so callers never have to special-case it.
    pub fn new() -> Self {
        Self {
            stream: OutputStream::try_default().ok(),
            seed: 0x51ee_d,
        }
    }

    fn next_seed(&mut self) -> u32 {
        self.seed = self.seed.wrapping_mul(1_103_515_245).wrapping_add(12_345);
        self.seed
    }

    /// Synthesize `events` now and stream them; returns immediately.
    pub fn play_events(&mut self, events: &[PcSpeakerEvent]) {
        let seed = self.next_seed();
        let pcm = synthesize_events(events, seed);
        self.stream_pcm(pcm);
    }

    /// Play the effect for a sound selector (`0..=20`); no-op for unknown ones.
    pub fn play_selector(&mut self, selector: u16) {
        if let Some(effect) = OriginalSoundEffect::from_selector(selector) {
            self.play_effect(effect);
        }
    }

    /// Play a named PC-speaker effect.
    pub fn play_effect(&mut self, effect: OriginalSoundEffect) {
        let events = effect.events();
        self.play_events(&events);
    }

    fn stream_pcm(&self, pcm: Vec<i16>) {
        if pcm.is_empty() {
            return;
        }
        if let Some((_, handle)) = &self.stream {
            let source = SamplesBuffer::new(1, SAMPLE_RATE, pcm).convert_samples::<f32>();
            let _ = handle.play_raw(source);
        }
    }
}

impl Default for SpeakerAudio {
    fn default() -> Self {
        Self::new()
    }
}
