//! The window, the keyboard and the speaker.
//!
//! This layer deliberately knows nothing about DOS, segments, or the game. It
//! is handed finished RGB frames and square-wave tones, and it hands back key
//! events. Keeping it ignorant is what stops display details leaking into
//! game logic later, when drawing code starts being ported.

use std::collections::VecDeque;
use std::f32::consts::TAU;
use std::sync::{Arc, Mutex};

use sdl2::audio::{AudioCallback, AudioDevice, AudioSpecDesired};
use sdl2::event::Event;
use sdl2::keyboard::{Keycode, Mod};
use sdl2::pixels::PixelFormatEnum;

/// A key press, already translated into the scan-code/ASCII word the BIOS
/// keyboard buffer holds.
pub type BiosKey = u16;

/// What the host wants the machine to do next.
pub enum HostEvent {
    Key(BiosKey),
    Quit,
}

/// The PC speaker: one square wave, on or off.
pub struct Speaker {
    pub frequency: f32,
    pub enabled: bool,
    phase: f32,
}

struct SpeakerCallback {
    state: Arc<Mutex<Speaker>>,
    sample_rate: f32,
}

impl AudioCallback for SpeakerCallback {
    type Channel = f32;

    fn callback(&mut self, out: &mut [f32]) {
        let mut speaker = self.state.lock().unwrap();
        if !speaker.enabled || speaker.frequency < 20.0 {
            for sample in out.iter_mut() {
                *sample = 0.0;
            }
            return;
        }
        let step = speaker.frequency * TAU / self.sample_rate;
        // A square wave rather than a sine, because that is what a speaker
        // driven by a timer output actually produces. Kept quiet: the real
        // thing is piercing.
        for sample in out.iter_mut() {
            *sample = if speaker.phase.sin() >= 0.0 {
                0.06
            } else {
                -0.06
            };
            speaker.phase += step;
            if speaker.phase > TAU {
                speaker.phase -= TAU;
            }
        }
    }
}

pub struct Host {
    canvas: sdl2::render::Canvas<sdl2::video::Window>,
    texture_creator: sdl2::render::TextureCreator<sdl2::video::WindowContext>,
    events: sdl2::EventPump,
    speaker: Arc<Mutex<Speaker>>,
    _audio: Option<AudioDevice<SpeakerCallback>>,
    width: u32,
    height: u32,
    pending: VecDeque<HostEvent>,
}

impl Host {
    /// Open a window showing a `width` by `height` display.
    ///
    /// The window size is given separately because the source pixels are not
    /// square: an EGA 640x350 picture was shown on a 4:3 screen, so scaling
    /// both axes equally leaves it visibly squashed.
    pub fn new(
        title: &str,
        width: u32,
        height: u32,
        window_width: u32,
        window_height: u32,
    ) -> Result<Host, String> {
        let sdl = sdl2::init()?;
        let video = sdl.video()?;
        let window = video
            .window(title, window_width, window_height)
            .position_centered()
            .resizable()
            .build()
            .map_err(|e| e.to_string())?;
        let canvas = window.into_canvas().build().map_err(|e| e.to_string())?;
        let texture_creator = canvas.texture_creator();
        let events = sdl.event_pump()?;

        let speaker = Arc::new(Mutex::new(Speaker {
            frequency: 0.0,
            enabled: false,
            phase: 0.0,
        }));

        // Audio is a nicety: if the host has no working device, the game
        // should still be playable.
        let audio = sdl.audio().ok().and_then(|audio| {
            let want = AudioSpecDesired {
                freq: Some(44_100),
                channels: Some(1),
                samples: Some(1024),
            };
            let state = Arc::clone(&speaker);
            audio
                .open_playback(None, &want, |spec| SpeakerCallback {
                    state,
                    sample_rate: spec.freq as f32,
                })
                .ok()
        });
        match &audio {
            Some(device) => device.resume(),
            // Worth saying out loud rather than leaving the user wondering why
            // it is silent.
            None => eprintln!("no audio device available; the speaker will be silent"),
        }

        Ok(Host {
            canvas,
            texture_creator,
            events,
            speaker,
            _audio: audio,
            width,
            height,
            pending: VecDeque::new(),
        })
    }

    /// Change the size of the picture being shown. The window itself keeps
    /// its shape; only the source dimensions change.
    pub fn resize(&mut self, width: u32, height: u32) -> Result<(), String> {
        self.width = width;
        self.height = height;
        Ok(())
    }

    /// Present one frame. `rgb` is `width * height * 3` bytes.
    pub fn present(&mut self, rgb: &[u8]) -> Result<(), String> {
        let mut texture = self
            .texture_creator
            .create_texture_streaming(PixelFormatEnum::RGB24, self.width, self.height)
            .map_err(|e| e.to_string())?;
        texture
            .update(None, rgb, self.width as usize * 3)
            .map_err(|e| e.to_string())?;
        self.canvas.clear();
        self.canvas.copy(&texture, None, None)?;
        self.canvas.present();
        Ok(())
    }

    /// Set the speaker's tone. A frequency of zero silences it.
    pub fn set_tone(&mut self, frequency: f32, enabled: bool) {
        let mut speaker = self.speaker.lock().unwrap();
        speaker.frequency = frequency;
        speaker.enabled = enabled;
    }

    /// Drain input, translating it into BIOS keystrokes.
    pub fn poll(&mut self) -> Vec<HostEvent> {
        for event in self.events.poll_iter() {
            match event {
                Event::Quit { .. } => self.pending.push_back(HostEvent::Quit),
                Event::KeyDown {
                    keycode: Some(code),
                    keymod,
                    ..
                } => {
                    if let Some(key) = translate(code, keymod) {
                        self.pending.push_back(HostEvent::Key(key));
                    }
                }
                _ => {}
            }
        }
        self.pending.drain(..).collect()
    }
}

/// Turn an SDL key into the scan-code/ASCII word the BIOS would deliver.
///
/// The high byte is the scan code and the low byte the ASCII value; keys with
/// no ASCII form leave it zero, which is how programs recognise them.
fn translate(code: Keycode, modifiers: Mod) -> Option<BiosKey> {
    let shift = modifiers.intersects(Mod::LSHIFTMOD | Mod::RSHIFTMOD);

    let letter = |scan: u8, lower: u8, upper: u8| {
        Some(((scan as u16) << 8) | if shift { upper as u16 } else { lower as u16 })
    };

    match code {
        Keycode::A => letter(0x1E, b'a', b'A'),
        Keycode::B => letter(0x30, b'b', b'B'),
        Keycode::C => letter(0x2E, b'c', b'C'),
        Keycode::D => letter(0x20, b'd', b'D'),
        Keycode::E => letter(0x12, b'e', b'E'),
        Keycode::F => letter(0x21, b'f', b'F'),
        Keycode::G => letter(0x22, b'g', b'G'),
        Keycode::H => letter(0x23, b'h', b'H'),
        Keycode::I => letter(0x17, b'i', b'I'),
        Keycode::J => letter(0x24, b'j', b'J'),
        Keycode::K => letter(0x25, b'k', b'K'),
        Keycode::L => letter(0x26, b'l', b'L'),
        Keycode::M => letter(0x32, b'm', b'M'),
        Keycode::N => letter(0x31, b'n', b'N'),
        Keycode::O => letter(0x18, b'o', b'O'),
        Keycode::P => letter(0x19, b'p', b'P'),
        Keycode::Q => letter(0x10, b'q', b'Q'),
        Keycode::R => letter(0x13, b'r', b'R'),
        Keycode::S => letter(0x1F, b's', b'S'),
        Keycode::T => letter(0x14, b't', b'T'),
        Keycode::U => letter(0x16, b'u', b'U'),
        Keycode::V => letter(0x2F, b'v', b'V'),
        Keycode::W => letter(0x11, b'w', b'W'),
        Keycode::X => letter(0x2D, b'x', b'X'),
        Keycode::Y => letter(0x15, b'y', b'Y'),
        Keycode::Z => letter(0x2C, b'z', b'Z'),

        Keycode::Num0 => letter(0x0B, b'0', b')'),
        Keycode::Num1 => letter(0x02, b'1', b'!'),
        Keycode::Num2 => letter(0x03, b'2', b'@'),
        Keycode::Num3 => letter(0x04, b'3', b'#'),
        Keycode::Num4 => letter(0x05, b'4', b'$'),
        Keycode::Num5 => letter(0x06, b'5', b'%'),
        Keycode::Num6 => letter(0x07, b'6', b'^'),
        Keycode::Num7 => letter(0x08, b'7', b'&'),
        Keycode::Num8 => letter(0x09, b'8', b'*'),
        Keycode::Num9 => letter(0x0A, b'9', b'('),

        Keycode::Return | Keycode::KpEnter => Some(0x1C0D),
        Keycode::Escape => Some(0x011B),
        Keycode::Space => Some(0x3920),
        Keycode::Backspace => Some(0x0E08),
        Keycode::Tab => Some(0x0F09),
        Keycode::Period => letter(0x34, b'.', b'>'),
        Keycode::Comma => letter(0x33, b',', b'<'),
        Keycode::Slash => letter(0x35, b'/', b'?'),
        Keycode::Minus => letter(0x0C, b'-', b'_'),
        Keycode::Equals => letter(0x0D, b'=', b'+'),

        // Extended keys carry a zero ASCII byte.
        Keycode::Up => Some(0x4800),
        Keycode::Down => Some(0x5000),
        Keycode::Left => Some(0x4B00),
        Keycode::Right => Some(0x4D00),
        Keycode::Home => Some(0x4700),
        Keycode::End => Some(0x4F00),
        Keycode::PageUp => Some(0x4900),
        Keycode::PageDown => Some(0x5100),
        Keycode::Insert => Some(0x5200),
        Keycode::Delete => Some(0x5300),

        Keycode::F1 => Some(0x3B00),
        Keycode::F2 => Some(0x3C00),
        Keycode::F3 => Some(0x3D00),
        Keycode::F4 => Some(0x3E00),
        Keycode::F5 => Some(0x3F00),
        Keycode::F6 => Some(0x4000),
        Keycode::F7 => Some(0x4100),
        Keycode::F8 => Some(0x4200),
        Keycode::F9 => Some(0x4300),
        Keycode::F10 => Some(0x4400),

        _ => None,
    }
}
