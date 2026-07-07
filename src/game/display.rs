//! Live EGA/CGA window.
//!
//! Blits the [`crate::game::render::Framebuffer`] to an SDL2 window each frame and
//! returns player input. Feature-gated behind `display` (needs libSDL2) so the
//! pure-Rust compositor still builds and tests without it — the mirror of
//! `playback.rs` on the audio side. The window is integer-scaled so the low-res
//! EGA image stays crisp.

use sdl2::keyboard::Keycode;
use sdl2::pixels::PixelFormatEnum;
use sdl2::render::{Canvas, Texture, TextureCreator};
use sdl2::video::{Window, WindowContext};
use sdl2::{EventPump, Sdl};

use crate::game::render::Framebuffer;

/// One decoded input for the game loop (keypad-style movement matches the
/// original's 8-direction stepping).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Input {
    /// Step by `(dx, dy)` in map cells (diagonals included).
    Move(i16, i16),
    /// `(shift arrows) move Map` (`0x40813`): pan the viewport.
    Pan(i16, i16),
    /// `(INSERT KEY) center screen` (`0x4082b`).
    CenterView,
    /// A typed command/menu key.
    Key(char),
    Confirm,
    Cancel,
    Quit,
}

/// An SDL2 window that presents framebuffers and drains input. It shares the
/// caller-provided [`Sdl`] context so audio can be opened from the SAME
/// context (SDL forbids two live contexts at once).
pub struct Display {
    canvas: Canvas<Window>,
    /// One streaming texture, reused every frame. Creating a texture per
    /// present() churns driver resources and eventually stalls (freezes) —
    /// so it is allocated once. Its `'static` lifetime comes from a leaked
    /// creator that lives for the program's duration.
    texture: Texture<'static>,
    pump: EventPump,
    width: u32,
}

impl Display {
    /// Open a window `width x height` framebuffer pixels, scaled up by `scale`,
    /// from the shared SDL context.
    pub fn new(sdl: &Sdl, width: u32, height: u32, scale: u32) -> Result<Self, String> {
        let video = sdl.video()?;
        let window = video
            .window("Quick Majik", width * scale, height * scale)
            .position_centered()
            .build()
            .map_err(|e| e.to_string())?;
        let mut canvas = window.into_canvas().build().map_err(|e| e.to_string())?;
        // Nearest-neighbour scale so EGA pixels stay sharp.
        canvas
            .set_logical_size(width, height)
            .map_err(|e| e.to_string())?;
        // Leak the creator so its `Texture` can be `'static` and cached in the
        // struct — the Display lives for the whole program, so this is a
        // one-time bounded allocation, not a growing leak.
        let creator: &'static TextureCreator<WindowContext> =
            Box::leak(Box::new(canvas.texture_creator()));
        let texture = creator
            .create_texture_streaming(PixelFormatEnum::RGB24, width, height)
            .map_err(|e| e.to_string())?;
        let pump = sdl.event_pump()?;
        Ok(Self {
            canvas,
            texture,
            pump,
            width,
        })
    }

    /// Upload `fb` (RGBA) into the cached RGB24 texture and present it.
    pub fn present(&mut self, fb: &Framebuffer) -> Result<(), String> {
        let rgb = rgba_to_rgb24(&fb.pixels);
        self.texture
            .update(None, &rgb, self.width as usize * 3)
            .map_err(|e| e.to_string())?;
        self.canvas.clear();
        self.canvas.copy(&self.texture, None, None)?;
        self.canvas.present();
        Ok(())
    }

    /// Drain pending events into game inputs.
    ///
    /// Polls the raw SDL event queue via the FFI directly rather than the sdl2
    /// crate's safe `poll_iter`, because that iterator converts *every* event
    /// through `Event::from_ll`, which panics ("invalid value 0x207") on event
    /// types the installed SDL2 emits but this crate version doesn't map. We only
    /// need quit + key-down, so we read those fields off the raw union and ignore
    /// everything else — immune to unknown event types.
    pub fn poll(&mut self) -> Vec<Input> {
        let mut inputs = Vec::new();
        // Pump the OS queue into SDL (does not do the panicking enum conversion).
        self.pump.pump_events();
        let mut raw: sdl2::sys::SDL_Event = unsafe { std::mem::zeroed() };
        while unsafe { sdl2::sys::SDL_PollEvent(&mut raw) } == 1 {
            let etype = unsafe { raw.type_ };
            if etype == sdl2::sys::SDL_EventType::SDL_QUIT as u32 {
                inputs.push(Input::Quit);
            } else if etype == sdl2::sys::SDL_EventType::SDL_KEYDOWN as u32 {
                let sym = unsafe { raw.key.keysym.sym };
                // Shift state — the game distinguishes case heavily (`p` pickup vs
                // `P` put, `q` quaff vs `Q` quit, `?` help = shift-/, `<`/`>` stairs).
                let modifiers = unsafe { raw.key.keysym.mod_ };
                let shift = modifiers & 0x0003 != 0; // KMOD_LSHIFT | KMOD_RSHIFT
                                                     // Emit an input for EVERY key-down, so "press any key" works even
                                                     // for keys with no game-specific mapping (space, tab, …); unmapped
                                                     // keys fall back to `Key('\0')`, a no-op outside the title.
                let input = Keycode::from_i32(sym)
                    .and_then(|k| map_key(k, shift))
                    .unwrap_or(Input::Key('\0'));
                inputs.push(input);
            }
        }
        inputs
    }
}

/// Map a key to a game input — arrows + keypad diagonals like the original.
/// Fully-qualified variant paths (not a `Keycode::*` glob) so each arm is
/// unambiguously a variant, never a catch-all binding.
fn map_key(key: Keycode, shift: bool) -> Option<Input> {
    Some(match key {
        Keycode::Up | Keycode::Kp8 if shift => Input::Pan(0, -1),
        Keycode::Down | Keycode::Kp2 if shift => Input::Pan(0, 1),
        Keycode::Left | Keycode::Kp4 if shift => Input::Pan(-1, 0),
        Keycode::Right | Keycode::Kp6 if shift => Input::Pan(1, 0),
        Keycode::Insert | Keycode::Kp0 => Input::CenterView,
        Keycode::Up | Keycode::Kp8 => Input::Move(0, -1),
        Keycode::Down | Keycode::Kp2 => Input::Move(0, 1),
        Keycode::Left | Keycode::Kp4 => Input::Move(-1, 0),
        Keycode::Right | Keycode::Kp6 => Input::Move(1, 0),
        Keycode::Kp7 | Keycode::Home => Input::Move(-1, -1),
        Keycode::Kp9 | Keycode::PageUp => Input::Move(1, -1),
        Keycode::Kp1 | Keycode::End => Input::Move(-1, 1),
        Keycode::Kp3 | Keycode::PageDown => Input::Move(1, 1),
        Keycode::Return | Keycode::Kp5 => Input::Confirm,
        Keycode::Escape => Input::Cancel,
        // Note: `Q`/`q` is NOT a hard quit here — the game uses `q` (quaff) and
        // `Q` (quit) as commands; the session decides. Window-close (SDL_QUIT)
        // still yields `Input::Quit`.
        other => Input::Key(keycode_char(other, shift)?),
    })
}

/// Map a physical key + shift state to the character the game command layer sees.
/// Letters honour case; the shifted punctuation the game uses (`?` `<` `>` `!`) is
/// produced from its unshifted key.
fn keycode_char(key: Keycode, shift: bool) -> Option<char> {
    let name = key.name();
    let mut chars = name.chars();
    let base = match (chars.next(), chars.next()) {
        (Some(c), None) => c, // single-char key name (letter, digit, punctuation)
        _ => return None,     // multi-char names (Space, Tab, …) aren't commands
    };
    if base.is_ascii_alphabetic() {
        return Some(if shift {
            base.to_ascii_uppercase()
        } else {
            base.to_ascii_lowercase()
        });
    }
    Some(if shift {
        match base {
            '/' => '?',
            '.' => '>',
            ',' => '<',
            '1' => '!',
            other => other,
        }
    } else {
        base
    })
}

/// Drop the alpha channel: RGBA → RGB24 (SDL streaming-texture format).
fn rgba_to_rgb24(rgba: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(rgba.len() / 4 * 3);
    for px in rgba.chunks_exact(4) {
        out.extend_from_slice(&px[0..3]);
    }
    out
}
