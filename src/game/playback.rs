//! Live PC-speaker playback: synthesize each sound effect ON THE FLY when the
//! game triggers it and stream the samples straight to the audio device via
//! rodio/cpal. Nothing is pre-rendered or read from disk during play — the WAV
//! export in `main.rs` is only a dev/verification tool.
//!
//! Feature-gated behind `audio` so the pure-Rust synthesis core
//! ([`crate::game::audio`]) still builds and tests without system audio libs.

use rodio::buffer::SamplesBuffer;
use rodio::{OutputStream, OutputStreamHandle, Sink, Source};

use crate::game::audio::{synthesize_events, SAMPLE_RATE};
use crate::game::sound::{OriginalSoundEffect, PcSpeakerEvent};

/// Holds the output device handle. Effects are fire-and-forget and mix together,
/// matching how the original just kicked the speaker and moved on.
pub struct SpeakerAudio {
    stream: Option<(OutputStream, OutputStreamHandle)>,
    /// Advances per effect so successive noise bursts don't reuse the same
    /// pseudo-random stream (the original reseeded from the live game RNG).
    seed: u32,
    /// A dedicated sink for a continuously-looping effect (the title drone), so it
    /// can be stopped on a keypress — mirroring the original's title wait loop
    /// (`sound(0x12); if no key -> replay`), which drones gaplessly until a key.
    loop_sink: Option<Sink>,
}

impl SpeakerAudio {
    /// Open the default output device. Returns a silent instance if none is
    /// available (headless/no-audio), so callers never have to special-case it.
    pub fn new() -> Self {
        Self {
            stream: OutputStream::try_default().ok(),
            seed: 0x51ee_d,
            loop_sink: None,
        }
    }

    /// Start a gaplessly-looping effect (the title drone, selector 0x12). Replaces
    /// any current loop. The synthesized buffer is trimmed of trailing silence so
    /// the repeat has no seam.
    pub fn start_loop(&mut self, selector: u16) {
        self.stop_loop();
        let Some(effect) = OriginalSoundEffect::from_selector(selector) else {
            return;
        };
        let seed = self.next_seed();
        let Some((_, handle)) = &self.stream else {
            return;
        };
        let mut pcm = synthesize_events(&effect.events(), seed);
        while pcm.last() == Some(&0) {
            pcm.pop();
        }
        if pcm.is_empty() {
            return;
        }
        if let Ok(sink) = Sink::try_new(handle) {
            let source = SamplesBuffer::new(1, SAMPLE_RATE, pcm)
                .convert_samples::<f32>()
                .repeat_infinite();
            sink.append(source);
            self.loop_sink = Some(sink);
        }
    }

    /// Start a gaplessly-looping tune from an explicit `(freq_hz, dur_s)` note list
    /// (the BASIC-`PLAY`-style synth in [`crate::game::mml`]) — used for the title
    /// drone so its tempo is exact. Replaces any current loop.
    pub fn start_loop_notes(&mut self, notes: &[(f32, f32)]) {
        self.stop_loop();
        let Some((_, handle)) = &self.stream else {
            return;
        };
        let mut pcm = crate::game::mml::synth(notes);
        while pcm.last() == Some(&0) {
            pcm.pop();
        }
        if pcm.is_empty() {
            return;
        }
        if let Ok(sink) = Sink::try_new(handle) {
            let source = SamplesBuffer::new(1, SAMPLE_RATE, pcm)
                .convert_samples::<f32>()
                .repeat_infinite();
            sink.append(source);
            self.loop_sink = Some(sink);
        }
    }

    /// The title sequence on ONE sink (the PC speaker is single-voice
    /// and each original sound BLOCKS): the one-shots play in order and
    /// the drone begins only after they finish, then loops gaplessly.
    /// The capture-derived title audio: the one-shot intro events, then
    /// the drone period looped gaplessly (all at the true sample rate —
    /// the event data is the original's own timing).
    pub fn play_title_intro(&mut self) {
        use crate::game::sound::{title_drone_loop_events, title_intro_events};
        self.stop_loop();
        let Some((_, handle)) = &self.stream else {
            return;
        };
        let Ok(sink) = Sink::try_new(handle) else {
            return;
        };
        let seed = self.next_seed();
        let pcm = synthesize_events(&title_intro_events(), seed);
        if !pcm.is_empty() {
            sink.append(SamplesBuffer::new(1, SAMPLE_RATE, pcm).convert_samples::<f32>());
        }
        let seed = self.next_seed();
        let mut drone = synthesize_events(&title_drone_loop_events(), seed);
        while drone.last() == Some(&0) {
            drone.pop();
        }
        if !drone.is_empty() {
            sink.append(
                SamplesBuffer::new(1, SAMPLE_RATE, drone)
                    .convert_samples::<f32>()
                    .repeat_infinite(),
            );
        }
        self.loop_sink = Some(sink);
    }

    pub fn play_sequence_then_loop_notes(&mut self, selectors: &[u16], notes: &[(f32, f32)]) {
        self.stop_loop();
        let Some((_, handle)) = &self.stream else {
            return;
        };
        let Ok(sink) = Sink::try_new(handle) else {
            return;
        };
        for &selector in selectors {
            if let Some(effect) = OriginalSoundEffect::from_selector(selector) {
                let seed = self.next_seed();
                let pcm = synthesize_events(&effect.events(), seed);
                if !pcm.is_empty() {
                    // The intro one-shots (the slash/screech) play at 2x speed —
                    // declaring the buffer at twice the rate makes rodio play it
                    // twice as fast. The drone below stays at the true rate.
                    sink.append(
                        SamplesBuffer::new(1, SAMPLE_RATE * 2, pcm).convert_samples::<f32>(),
                    );
                }
            }
        }
        let mut pcm = crate::game::mml::synth(notes);
        while pcm.last() == Some(&0) {
            pcm.pop();
        }
        if !pcm.is_empty() {
            sink.append(
                SamplesBuffer::new(1, SAMPLE_RATE, pcm)
                    .convert_samples::<f32>()
                    .repeat_infinite(),
            );
        }
        self.loop_sink = Some(sink);
    }

    /// Stop the looping effect, if any (e.g. the title drone on a keypress).
    pub fn stop_loop(&mut self) {
        if let Some(sink) = self.loop_sink.take() {
            sink.stop();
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
