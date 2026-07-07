//! Live PC-speaker playback: synthesize each sound effect ON THE FLY when the
//! game triggers it and stream the samples through SDL2's audio queue (the
//! same SDL context the window uses — one cross-platform backend for both).
//! Nothing is pre-rendered or read from disk during play — the WAV export in
//! `main.rs` is only a dev/verification tool.
//!
//! The queue SERIALIZES sounds — one voice, each effect playing to completion
//! before the next — exactly the original PC speaker's behavior (its sounds
//! block; they never mix).

use sdl2::audio::{AudioQueue, AudioSpecDesired};
use sdl2::Sdl;

use crate::game::audio::{synthesize_events, SAMPLE_RATE};
use crate::game::sound::{OriginalSoundEffect, PcSpeakerEvent};

/// The single-voice speaker: one SDL audio queue; effects append, loops
/// re-queue through [`SpeakerAudio::pump`] each frame.
pub struct SpeakerAudio {
    queue: Option<AudioQueue<i16>>,
    /// The device's ACTUAL output rate. The synth generates at
    /// [`SAMPLE_RATE`]; if the device opened at a different rate, PCM must be
    /// resampled or it plays at the wrong pitch/speed (rodio resampled for us;
    /// SDL's AudioQueue does not).
    device_freq: u32,
    /// A gaplessly-looping tune (the title drone), already at `device_freq`:
    /// re-queued by `pump` whenever the device queue runs low.
    loop_pcm: Option<Vec<i16>>,
    /// Advances per effect so successive noise bursts don't reuse the same
    /// pseudo-random stream (the original reseeded from the live game RNG).
    seed: u32,
}

impl SpeakerAudio {
    /// Open the default audio device (mono) from the SHARED SDL context — SDL
    /// forbids a second context, so this must be the same `Sdl` the window
    /// uses. A missing device degrades to silence. We request [`SAMPLE_RATE`]
    /// but honour whatever the device actually opens at (`device_freq`).
    pub fn new(sdl: &Sdl) -> Self {
        let opened = (|| {
            let audio = sdl.audio().ok()?;
            let spec = AudioSpecDesired {
                freq: Some(SAMPLE_RATE as i32),
                channels: Some(1),
                samples: None,
            };
            let queue = audio.open_queue::<i16, _>(None, &spec).ok()?;
            queue.resume();
            let freq = queue.spec().freq.max(1) as u32;
            Some((queue, freq))
        })();
        let (queue, device_freq) = match opened {
            Some((q, f)) => (Some(q), f),
            None => (None, SAMPLE_RATE),
        };
        Self {
            queue,
            device_freq,
            loop_pcm: None,
            seed: 0x51ee_d,
        }
    }

    /// Resample synth PCM (at [`SAMPLE_RATE`]) to the device's rate. A no-op
    /// when they match; a simple linear resample otherwise — ample for the
    /// square/noise PC-speaker timbre.
    fn to_device_rate(&self, pcm: Vec<i16>) -> Vec<i16> {
        if self.device_freq == SAMPLE_RATE || pcm.is_empty() {
            return pcm;
        }
        let out_len = (pcm.len() as u64 * self.device_freq as u64 / SAMPLE_RATE as u64) as usize;
        let mut out = Vec::with_capacity(out_len);
        for i in 0..out_len {
            let src = i as f64 * SAMPLE_RATE as f64 / self.device_freq as f64;
            let j = src as usize;
            let frac = src - j as f64;
            let a = pcm[j.min(pcm.len() - 1)] as f64;
            let b = pcm[(j + 1).min(pcm.len() - 1)] as f64;
            out.push((a + (b - a) * frac).round() as i16);
        }
        out
    }

    /// Keep the looping tune fed: call once per frame. Re-queues the loop
    /// body whenever less than one iteration remains buffered.
    pub fn pump(&mut self) {
        let (Some(queue), Some(pcm)) = (&self.queue, &self.loop_pcm) else {
            return;
        };
        if (queue.size() as usize) < pcm.len() * 2 {
            let _ = queue.queue_audio(pcm);
        }
    }

    /// Start a gaplessly-looping effect (the title drone, selector 0x12).
    /// Replaces any current loop.
    pub fn start_loop(&mut self, selector: u16) {
        self.stop_loop();
        if let Some(effect) = OriginalSoundEffect::from_selector(selector) {
            let seed = self.next_seed();
            let mut pcm = synthesize_events(&effect.events(), seed);
            while pcm.last() == Some(&0) {
                pcm.pop();
            }
            if !pcm.is_empty() {
                self.loop_pcm = Some(self.to_device_rate(pcm));
                self.pump();
            }
        }
    }

    /// Start a gaplessly-looping tune from an explicit `(freq_hz, dur_s)` note
    /// list (the BASIC-`PLAY`-style synth in [`crate::game::mml`]) — used for
    /// the title drone so its tempo is exact. Replaces any current loop.
    pub fn start_loop_notes(&mut self, notes: &[(f32, f32)]) {
        self.stop_loop();
        let mut pcm = crate::game::mml::synth(notes);
        while pcm.last() == Some(&0) {
            pcm.pop();
        }
        if !pcm.is_empty() {
            self.loop_pcm = Some(self.to_device_rate(pcm));
            self.pump();
        }
    }

    /// The title sequence: the one-shots play in order and the drone begins
    /// only after they finish, then loops gaplessly — the queue serializes
    /// them naturally (the speaker is single-voice).
    pub fn play_sequence_then_loop_notes(&mut self, selectors: &[u16], notes: &[(f32, f32)]) {
        self.stop_loop();
        for &selector in selectors {
            if let Some(effect) = OriginalSoundEffect::from_selector(selector) {
                let seed = self.next_seed();
                let pcm = synthesize_events(&effect.events(), seed);
                self.queue_pcm(pcm);
            }
        }
        let mut pcm = crate::game::mml::synth(notes);
        while pcm.last() == Some(&0) {
            pcm.pop();
        }
        if !pcm.is_empty() {
            self.loop_pcm = Some(self.to_device_rate(pcm));
            self.pump();
        }
    }

    /// Stop the looping effect, if any (e.g. the title drone on a keypress),
    /// and cut whatever is still queued.
    pub fn stop_loop(&mut self) {
        self.loop_pcm = None;
        if let Some(queue) = &self.queue {
            queue.clear();
        }
    }

    fn next_seed(&mut self) -> u32 {
        self.seed = self.seed.wrapping_mul(1_103_515_245).wrapping_add(12_345);
        self.seed
    }

    /// Synthesize `events` now and queue them; returns immediately (the
    /// device plays the queue in order).
    pub fn play_events(&mut self, events: &[PcSpeakerEvent]) {
        let seed = self.next_seed();
        let pcm = synthesize_events(events, seed);
        self.queue_pcm(pcm);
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

    /// Resample synth PCM (at [`SAMPLE_RATE`]) to the device rate and queue it.
    fn queue_pcm(&self, pcm: Vec<i16>) {
        if pcm.is_empty() {
            return;
        }
        if let Some(queue) = &self.queue {
            // Bound the backlog: a burst of hits must not build seconds of
            // queued beeps (the original's speaker just retriggers).
            if (queue.size() as usize) > self.device_freq as usize {
                return;
            }
            let _ = queue.queue_audio(&self.to_device_rate(pcm));
        }
    }
}
