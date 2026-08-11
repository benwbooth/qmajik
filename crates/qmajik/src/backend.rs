//! Native implementation of the recovered display/platform boundary.
//!
//! Gameplay still talks in BIOS key words, BGI image buffers, EGA palette
//! indexes, PC-speaker tones, and the recovered pseudo-random sequence. This
//! module implements those contracts semantically; the private `host` module
//! owns the SDL window/input/audio objects and wgpu presenter. Keeping the
//! indexed frame until presentation preserves the DOS drawing rules while
//! allowing the native map camera to resize and zoom without changing indexed
//! drawing semantics.

use std::collections::VecDeque;
use std::path::{Path, PathBuf};
use std::time::{Duration, Instant};

use sdl2::rect::Rect;

use crate::display::{
    DisplayBackend, DosColour, GraphicsAdapter, GraphicsMode, PictureBlit, PixelPoint, PixelRect,
};
use crate::host::{
    FramePoint, Host, HostEvent, HostMouseButton, MapPointerAnchor, MapPresentation,
};
use crate::platform::{GameKey, KeyCode, KeyInput, MessageSink};

// Recovered EGA framebuffer and the native window's initial 2x presentation.
const DEFAULT_WIDTH: usize = 640;
const DEFAULT_HEIGHT: usize = 480;
const WINDOW_WIDTH: u32 = 1_280;
// KDE's fractional Wayland scaling can round a requested 960-pixel drawable
// down to 959. Two spare rows keep the initial 640x480 picture at 2x.
const WINDOW_HEIGHT: u32 = 962;

// IBM ROM font geometry and Borland BGI planar-image representation.
const FONT_WIDTH: usize = 8;
const FONT_HEIGHT: usize = 8;
const BGI_ALLOCATION_OVERHEAD_BYTES: usize = 18;
const BGI_PLANE_COUNT: usize = 4;
const BGI_PLANE_COLOUR_BITS: [u8; BGI_PLANE_COUNT] = [1, 4, 2, 8];

// BIOS keyboard-word encoding and the cadence of responsive host waits.
const BIOS_ASCII_MASK: u16 = 255;
const EXTENDED_KEY_BASE: u16 = 256;
const HOST_EVENT_WAIT_INTERVAL: Duration = Duration::from_millis(4);

// Conversion of recovered busy-loop timing into bounded wall-clock delays.
const SPIN_ITERATIONS_PER_MILLISECOND: u32 = 16;
const MAXIMUM_SPIN_DELAY_MILLISECONDS: u32 = 500;

// Queue watermarks keep generated PC-speaker audio ahead of SDL without
// allowing long cues to allocate an unbounded sample timeline.
const AUDIO_QUEUE_CHUNK: usize = 1_024;
const AUDIO_QUEUE_HIGH_WATER: usize = 3_072;
const AUDIO_QUEUE_LOW_WATER: usize = 2_048;
const AUDIO_WAIT_TIMEOUT: Duration = Duration::from_secs(5);

// Recovered tone/noise timing expressed on the reference 48 kHz timeline.
const REFERENCE_AUDIO_SAMPLE_RATE: u64 = 48_000;
const NOISE_SAMPLE_NUMERATOR: u64 = 15;
const NOISE_SAMPLE_DENOMINATOR: u64 = 2;
// Calibrate the modern audio timeline without changing the recovered pitches.
// The SDL title effects otherwise finish about ten percent too soon.
const SPEAKER_TIME_NUMERATOR: u64 = 11;
const SPEAKER_TIME_DENOMINATOR: u64 = 10;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Mouse buttons understood by the native gameplay UI.
pub enum PointerButton {
    /// Primary click-to-walk and menu-selection button.
    Left,
    /// Secondary context-menu button.
    Right,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// One mouse press translated into source-framebuffer coordinates.
pub struct PointerClick {
    /// Semantic button identity.
    pub button: PointerButton,
    /// Clicked source pixel, absent for a click in the letterbox.
    pub position: Option<PixelPoint>,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Current mouse position plus the oldest unconsumed button press.
pub struct PointerInput {
    /// Current source pixel, absent outside the scaled game image.
    pub position: Option<PixelPoint>,
    /// Wall-clock time when the backend most recently observed the pointer
    /// enter a different source pixel.
    pub moved_at: Option<Instant>,
    /// Oldest click waiting for gameplay.
    pub click: Option<PointerClick>,
    /// Whether the primary button remains held after processing host events.
    /// Continuous widgets such as the minimap camera rectangle use this state
    /// instead of manufacturing repeated click events while the mouse moves.
    pub left_button_down: bool,
}

/// Native window-camera changes waiting for the map-aware runtime.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct NativeViewInput {
    /// New logical framebuffer size after a resize or pinch, when changed.
    pub frame_size: Option<(u32, u32)>,
    /// Accumulated horizontal wheel motion.
    pub horizontal_pan: f32,
    /// Accumulated vertical wheel motion.
    pub vertical_pan: f32,
    /// Product of all incremental pinch factors received since the last poll.
    pub zoom_factor: f32,
}

impl Default for NativeViewInput {
    fn default() -> Self {
        Self {
            frame_size: None,
            horizontal_pan: 0.0,
            vertical_pan: 0.0,
            zoom_factor: 1.0,
        }
    }
}

/// Presentation-only native tooltip. It is composited onto a temporary copy
/// of the recovered indexed framebuffer and therefore cannot erase, restore,
/// or otherwise mutate live map pixels.
#[derive(Clone, Debug)]
struct PointerTooltipOverlay {
    bounds: PixelRect,
    text_colour: u8,
    text_rows: Vec<(PixelPoint, String)>,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
enum NativePresentWork {
    None,
    Recompose,
    Upload,
}

const fn native_present_work(
    framebuffer_dirty: bool,
    presentation_dirty: bool,
) -> NativePresentWork {
    if framebuffer_dirty {
        NativePresentWork::Upload
    } else if presentation_dirty {
        NativePresentWork::Recompose
    } else {
        NativePresentWork::None
    }
}

/// Fixed full-screen pages need no semantic layout pass after a window
/// resize, whereas the gameplay compositor must wait for its map-aware
/// runtime reflow before showing the next frame.
const fn resize_can_recompose_immediately(map_presentation_active: bool) -> bool {
    !map_presentation_active
}

impl PointerTooltipOverlay {
    fn draw(&self, frame: &mut IndexedFrame, text_scale: (usize, usize)) {
        frame.fill_rectangle(self.bounds, DosColour::Blue as u8);
        frame.draw_rectangle(self.bounds, DosColour::BrightCyan as u8);
        let cell_width = FONT_WIDTH * text_scale.0;
        for (position, text) in &self.text_rows {
            for (index, character) in text.bytes().enumerate() {
                frame.draw_character(
                    PixelPoint::new(position.x + (index * cell_width) as i16, position.y),
                    character,
                    self.text_colour,
                    text_scale,
                );
            }
        }
    }
}

pub(crate) fn spin_delay_milliseconds(iterations: u16) -> u32 {
    u32::from(iterations)
        .div_ceil(SPIN_ITERATIONS_PER_MILLISECOND)
        .min(MAXIMUM_SPIN_DELAY_MILLISECONDS)
}

/// Canonical RGB expansion of the sixteen IBM EGA palette indexes.
const EGA_PALETTE: [[u8; 3]; 16] = [
    [0, 0, 0],
    [0, 0, 170],
    [0, 170, 0],
    [0, 170, 170],
    [170, 0, 0],
    [170, 0, 170],
    [170, 85, 0],
    [170, 170, 170],
    [85, 85, 85],
    [85, 85, 255],
    [85, 255, 85],
    [85, 255, 255],
    [255, 85, 85],
    [255, 85, 255],
    [255, 255, 85],
    [255, 255, 255],
];

#[derive(Clone, Debug)]
/// Mutable EGA-style surface used as the authoritative game picture.
///
/// Pixels remain four-bit palette indexes until [`IndexedFrame::rgb`]
/// expands a completed frame for SDL. BGI capture and blit therefore operate
/// on exactly the same indexed representation as the recovered code.
struct IndexedFrame {
    /// Current surface width in pixels.
    width: usize,
    /// Current surface height in pixels.
    height: usize,
    /// Row-major EGA palette indexes, one byte per pixel for simple access.
    pixels: Vec<u8>,
}

impl IndexedFrame {
    fn new(width: usize, height: usize) -> Self {
        Self {
            width,
            height,
            pixels: vec![0; width * height],
        }
    }

    fn resize(&mut self, width: usize, height: usize) {
        self.width = width;
        self.height = height;
        self.pixels.clear();
        self.pixels.resize(width * height, 0);
    }

    fn clear(&mut self, colour: u8) {
        self.pixels.fill(colour & 15);
    }

    fn put(&mut self, point: PixelPoint, colour: u8) {
        let Ok(x) = usize::try_from(point.x) else {
            return;
        };
        let Ok(y) = usize::try_from(point.y) else {
            return;
        };
        if x < self.width && y < self.height {
            self.pixels[y * self.width + x] = colour & 15;
        }
    }

    fn colour(&self, x: isize, y: isize) -> u8 {
        if x < 0 || y < 0 || x as usize >= self.width || y as usize >= self.height {
            0
        } else {
            self.pixels[y as usize * self.width + x as usize]
        }
    }

    fn draw_rectangle(&mut self, bounds: PixelRect, colour: u8) {
        for x in bounds.left..=bounds.right {
            self.put(PixelPoint::new(x, bounds.top), colour);
            self.put(PixelPoint::new(x, bounds.bottom), colour);
        }
        for y in bounds.top..=bounds.bottom {
            self.put(PixelPoint::new(bounds.left, y), colour);
            self.put(PixelPoint::new(bounds.right, y), colour);
        }
    }

    fn fill_rectangle(&mut self, bounds: PixelRect, colour: u8) {
        let left = usize::try_from(bounds.left.min(bounds.right)).unwrap_or(0);
        let right = usize::try_from(bounds.left.max(bounds.right)).unwrap_or(0);
        let top = usize::try_from(bounds.top.min(bounds.bottom)).unwrap_or(0);
        let bottom = usize::try_from(bounds.top.max(bounds.bottom)).unwrap_or(0);
        if left >= self.width || top >= self.height {
            return;
        }
        let right = right.min(self.width - 1);
        let bottom = bottom.min(self.height - 1);
        for y in top..=bottom {
            self.pixels[y * self.width + left..=y * self.width + right].fill(colour & 15);
        }
    }

    fn draw_character(
        &mut self,
        position: PixelPoint,
        character: u8,
        colour: u8,
        scale: (usize, usize),
    ) {
        let Some(glyph) = crate::rom_font::ROM_FONT_8X8.get(
            usize::from(character) * FONT_HEIGHT
                ..usize::from(character) * FONT_HEIGHT + FONT_HEIGHT,
        ) else {
            return;
        };
        let (scale_x, scale_y) = scale;
        for output_y in 0..FONT_HEIGHT * scale_y {
            let source_row = output_y / scale_y;
            for output_x in 0..FONT_WIDTH * scale_x {
                let source_column = output_x / scale_x;
                if glyph[source_row] & (128 >> source_column) != 0 {
                    self.put(
                        PixelPoint::new(position.x + output_x as i16, position.y + output_y as i16),
                        colour,
                    );
                }
            }
        }
    }

    fn capture_bgi(&self, bounds: PixelRect, allocation_size: usize) -> Vec<u8> {
        let left = bounds.left.min(bounds.right);
        let right = bounds.left.max(bounds.right);
        let top = bounds.top.min(bounds.bottom);
        let bottom = bounds.top.max(bounds.bottom);
        let width = usize::try_from(right - left + 1).unwrap_or(1);
        let height = usize::try_from(bottom - top + 1).unwrap_or(1);
        let plane_bytes = width.div_ceil(8);
        let required = 4 + height * plane_bytes * BGI_PLANE_COUNT;
        let mut image = vec![0; allocation_size.max(required)];
        image[0..2].copy_from_slice(&(width as u16 - 1).to_le_bytes());
        image[2..4].copy_from_slice(&(height as u16 - 1).to_le_bytes());
        for y in 0..height {
            let row_offset = 4 + y * plane_bytes * BGI_PLANE_COUNT;
            for x in 0..width {
                let colour = self.colour(
                    isize::from(left) + x as isize,
                    isize::from(top) + y as isize,
                );
                let bit = 7 - (x & 7);
                for (plane, colour_bit) in BGI_PLANE_COLOUR_BITS.iter().enumerate() {
                    if colour & colour_bit != 0 {
                        image[row_offset + plane * plane_bytes + x / 8] |= 1 << bit;
                    }
                }
            }
        }
        image
    }

    fn blit_bgi(&mut self, position: PixelPoint, image: &[u8]) {
        let Some(header) = image.get(..4) else {
            return;
        };
        let width = usize::from(u16::from_le_bytes([header[0], header[1]])) + 1;
        let height = usize::from(u16::from_le_bytes([header[2], header[3]])) + 1;
        let plane_bytes = width.div_ceil(8);
        let required = 4 + height * plane_bytes * BGI_PLANE_COUNT;
        if image.len() < required {
            return;
        }
        for y in 0..height {
            let row_offset = 4 + y * plane_bytes * BGI_PLANE_COUNT;
            for x in 0..width {
                let bit = 7 - (x & 7);
                let mut colour = 0;
                for (plane, colour_bit) in BGI_PLANE_COLOUR_BITS.iter().enumerate() {
                    if image[row_offset + plane * plane_bytes + x / 8] & (1 << bit) != 0 {
                        colour |= colour_bit;
                    }
                }
                self.put(
                    PixelPoint::new(position.x + x as i16, position.y + y as i16),
                    colour,
                );
            }
        }
    }

    /// Palette-expand only one damaged rectangle while retaining a complete
    /// tightly packed RGBA backing buffer for strided `Queue::write_texture`.
    fn write_rgba_region(&self, rgba: &mut Vec<u8>, bounds: PixelRect) {
        rgba.resize(self.pixels.len() * 4, u8::MAX);
        let left = usize::try_from(bounds.left.max(0))
            .unwrap_or(0)
            .min(self.width);
        let top = usize::try_from(bounds.top.max(0))
            .unwrap_or(0)
            .min(self.height);
        let right = usize::try_from(bounds.right.max(bounds.left).max(0))
            .unwrap_or(0)
            .min(self.width.saturating_sub(1));
        let bottom = usize::try_from(bounds.bottom.max(bounds.top).max(0))
            .unwrap_or(0)
            .min(self.height.saturating_sub(1));
        if left > right || top > bottom {
            return;
        }
        for y in top..=bottom {
            for x in left..=right {
                let colour = self.pixels[y * self.width + x];
                let destination = (y * self.width + x) * 4;
                rgba[destination..destination + 3]
                    .copy_from_slice(&EGA_PALETTE[usize::from(colour & 15)]);
                rgba[destination + 3] = u8::MAX;
            }
        }
    }

    fn scroll_rows(&mut self, top: usize, line_height: usize, lines: usize, width: usize) {
        let bottom = (top + line_height * lines).min(self.height);
        let right = width.min(self.width);
        if top + line_height >= bottom || right == 0 {
            return;
        }
        for y in top..bottom - line_height {
            let source = (y + line_height) * self.width;
            let destination = y * self.width;
            self.pixels.copy_within(source..source + right, destination);
        }
    }
}

/// Native implementation of the display, input, random, timing, and sound
/// services expected by the translated game.
///
/// The game still draws into a 16-colour indexed framebuffer. Presentation
/// expands that buffer to RGBA and gives it to a nearest-neighbour wgpu pass,
/// so host scaling cannot reinterpret the recovered pixel operations.
pub struct NativeBackend {
    /// SDL window/input/audio and wgpu presentation owner.
    host: Host,
    /// Authoritative indexed game framebuffer.
    frame: IndexedFrame,
    /// Reused palette-expanded GPU upload buffer for allocation-free refreshes.
    rgba_frame: Vec<u8>,
    /// Optional directory consulted before embedded resources.
    resource_override: Option<PathBuf>,
    /// Scripted and host key presses waiting for the game loop.
    keys: VecDeque<KeyCode>,
    /// Latest pointer position in unscaled framebuffer pixels.
    pointer_position: Option<PixelPoint>,
    /// Time at which SDL most recently reported a different pointer pixel.
    /// Runtime hover timers use the event time rather than the later player
    /// turn on which translated gameplay happens to inspect it.
    pointer_moved_at: Option<Instant>,
    /// Mouse presses waiting for the native gameplay UI.
    pointer_clicks: VecDeque<PointerClick>,
    /// Current primary-button latch, cleared only by the matching release.
    left_button_down: bool,
    /// Whether window size or zoom changed since gameplay last reflowed.
    view_changed: bool,
    /// Wheel motion retained until the map-aware runtime can pan semantic cells.
    horizontal_pan: f32,
    vertical_pan: f32,
    /// Pinch updates coalesced without quantizing their multiplicative scale.
    zoom_factor: f32,
    /// Native hover text composited only while preparing a host frame.
    pointer_tooltip: Option<PointerTooltipOverlay>,
    /// Latch set by the SDL close event or an explicit quit command.
    quit_requested: bool,
    /// Bounding rectangle of indexed pixels changed since their last GPU
    /// upload. Small glyph/cursor changes remain small even with a full-world
    /// native map atlas.
    framebuffer_damage: Option<PixelRect>,
    /// Whether the cached GPU frame needs recomposition at a new crop, scale,
    /// or output size without another CPU conversion or texture upload.
    presentation_dirty: bool,
    /// BGI-compatible current text/graphics cursor.
    pen: PixelPoint,
    /// Integer BGI glyph enlargement along each axis.
    text_scale: (usize, usize),
    /// Upper-left pixel of the scrolling five-line message panel.
    message_origin: PixelPoint,
    /// Pixel height reserved for one message row.
    message_line_height: usize,
    /// Pixel width reserved for one message character.
    message_cell_width: usize,
    /// Maximum visible message characters before clipping.
    message_run_limit: usize,
    /// State of the Turbo-C-compatible linear congruential generator.
    random_state: u32,
    /// Palette index used when clearing text and graphics regions.
    background_colour: u8,
    /// Last requested PC-speaker frequency, or zero while silent.
    current_tone: u16,
    /// Fractional sample accumulator retained across tone segments.
    sound_sample_remainder: u64,
    /// Whether adjacent tone segments belong to one uninterrupted cue.
    audio_timeline_active: bool,
    /// Test mode that skips human-facing waits without changing game rules.
    automated_fast: bool,
    /// Optional one-shot framebuffer capture used by parity tests.
    frame_dump_path: Option<PathBuf>,
    /// Prevents a requested parity frame from being overwritten later.
    frame_dumped: bool,
}

impl NativeBackend {
    /// Construct the native backend with an optional resource override.
    ///
    /// Passing `None` uses only the original resources compiled into the Rust
    /// executable. A directory is useful when testing replacement files; any
    /// resource absent there falls back to the embedded copy.
    pub fn new(resource_override: Option<PathBuf>) -> Result<Self, String> {
        let keys = scripted_key_queue()?;
        let host = Host::new(
            "Quik Majik Adventure - Native Rust",
            DEFAULT_WIDTH as u32,
            DEFAULT_HEIGHT as u32,
            WINDOW_WIDTH,
            WINDOW_HEIGHT,
        )?;
        Ok(Self {
            host,
            frame: IndexedFrame::new(DEFAULT_WIDTH, DEFAULT_HEIGHT),
            rgba_frame: Vec::with_capacity(DEFAULT_WIDTH * DEFAULT_HEIGHT * 4),
            resource_override,
            keys,
            pointer_position: None,
            pointer_moved_at: None,
            pointer_clicks: VecDeque::new(),
            left_button_down: false,
            view_changed: true,
            horizontal_pan: 0.0,
            vertical_pan: 0.0,
            zoom_factor: 1.0,
            pointer_tooltip: None,
            quit_requested: false,
            framebuffer_damage: Some(PixelRect::new(
                0,
                0,
                DEFAULT_WIDTH as i16 - 1,
                DEFAULT_HEIGHT as i16 - 1,
            )),
            presentation_dirty: true,
            pen: PixelPoint::default(),
            text_scale: (1, 1),
            message_origin: PixelPoint::default(),
            message_line_height: FONT_HEIGHT,
            message_cell_width: FONT_WIDTH,
            message_run_limit: 60,
            random_state: 1,
            background_colour: 0,
            current_tone: 0,
            sound_sample_remainder: 0,
            audio_timeline_active: false,
            automated_fast: std::env::var_os("QMAJIK_AUTOMATED_FAST").is_some(),
            frame_dump_path: std::env::var_os("QMAJIK_FRAME_DUMP").map(PathBuf::from),
            frame_dumped: false,
        })
    }

    /// Pump pending host events and report whether native execution must stop.
    pub fn quit_requested(&mut self) -> bool {
        self.pump_events();
        self.quit_requested
    }

    fn full_frame_bounds(&self) -> PixelRect {
        PixelRect::new(
            0,
            0,
            self.frame.width.saturating_sub(1) as i16,
            self.frame.height.saturating_sub(1) as i16,
        )
    }

    fn damage_frame(&mut self, bounds: PixelRect) {
        let frame = self.full_frame_bounds();
        let left = bounds.left.min(bounds.right).clamp(frame.left, frame.right);
        let right = bounds.left.max(bounds.right).clamp(frame.left, frame.right);
        let top = bounds.top.min(bounds.bottom).clamp(frame.top, frame.bottom);
        let bottom = bounds.top.max(bounds.bottom).clamp(frame.top, frame.bottom);
        let damage = PixelRect::new(left, top, right, bottom);
        self.framebuffer_damage = Some(match self.framebuffer_damage {
            Some(previous) => PixelRect::new(
                previous.left.min(damage.left),
                previous.top.min(damage.top),
                previous.right.max(damage.right),
                previous.bottom.max(damage.bottom),
            ),
            None => damage,
        });
    }

    fn damage_complete_frame(&mut self) {
        self.framebuffer_damage = Some(self.full_frame_bounds());
    }

    /// Upload changed pixels or cheaply recompose an unchanged GPU frame.
    pub fn present(&mut self) {
        let damage = self.framebuffer_damage;
        let rgba = match native_present_work(damage.is_some(), self.presentation_dirty) {
            NativePresentWork::None => return,
            NativePresentWork::Recompose => None,
            NativePresentWork::Upload => Some({
                let damage = damage.expect("upload work requires framebuffer damage");
                if let Some(tooltip) = &self.pointer_tooltip {
                    let mut composited = self.frame.clone();
                    tooltip.draw(&mut composited, self.text_scale);
                    composited.write_rgba_region(&mut self.rgba_frame, damage);
                } else {
                    self.frame.write_rgba_region(&mut self.rgba_frame, damage);
                }
                self.rgba_frame.as_slice()
            }),
        };
        let upload_region = damage.map(|bounds| {
            Rect::new(
                i32::from(bounds.left),
                i32::from(bounds.top),
                u32::from(bounds.left.abs_diff(bounds.right)) + 1,
                u32::from(bounds.top.abs_diff(bounds.bottom)) + 1,
            )
        });
        self.host
            .present(rgba, upload_region)
            .expect("the native host must present the game framebuffer");
        self.framebuffer_damage = None;
        self.presentation_dirty = false;
    }

    /// Seed the recovered pseudo-random sequence.
    pub fn seed_random(&mut self, seed: u32) {
        self.random_state = seed;
    }

    /// Return the complete deterministic gameplay generator state for saves.
    pub(crate) const fn random_state(&self) -> u32 {
        self.random_state
    }

    /// Resume the deterministic gameplay generator at a saved state.
    pub(crate) fn restore_random_state(&mut self, state: u32) {
        self.random_state = state;
    }

    /// Pump SDL and return the current pointer plus one queued button press.
    /// Motion is state rather than a queue so a burst of events cannot make
    /// hover rendering lag behind the actual cursor.
    pub fn poll_pointer_input(&mut self) -> PointerInput {
        self.pump_events();
        PointerInput {
            position: self.pointer_position,
            moved_at: self.pointer_moved_at,
            click: self.pointer_clicks.pop_front(),
            left_button_down: self.left_button_down,
        }
    }

    /// Pump SDL and drain camera changes. The backend transports pixels and
    /// deltas; only the runtime knows how many complete dungeon cells fit.
    pub fn poll_native_view_input(&mut self) -> NativeViewInput {
        self.pump_events();
        let frame_size = self.view_changed.then(|| self.host.desired_frame_size());
        self.view_changed = false;
        NativeViewInput {
            frame_size,
            horizontal_pan: std::mem::take(&mut self.horizontal_pan),
            vertical_pan: std::mem::take(&mut self.vertical_pan),
            zoom_factor: std::mem::replace(&mut self.zoom_factor, 1.0),
        }
    }

    /// Configure the presentation-only crop used for smooth native map
    /// panning and map-only zoom. Changing it dirties presentation pixels but
    /// does not redraw the semantic dungeon cells.
    pub fn set_map_presentation(&mut self, presentation: Option<MapPresentation>) {
        self.presentation_dirty |= self.host.set_map_presentation(presentation);
        let pointer_position = self.host.current_pointer_position().and_then(pixel_point);
        if self.pointer_position != pointer_position {
            self.pointer_position = pointer_position;
            self.pointer_moved_at = Some(Instant::now());
        }
    }

    /// Replace the indexed gameplay surface after a native camera reflow.
    /// The caller redraws every semantic cell and panel immediately afterward.
    pub fn resize_native_framebuffer(&mut self, width: u32, height: u32) {
        let width = usize::try_from(width).expect("native framebuffer width fits usize");
        let height = usize::try_from(height).expect("native framebuffer height fits usize");
        if self.frame.width == width && self.frame.height == height {
            return;
        }
        self.frame.resize(width, height);
        self.host.resize_framebuffer(width as u32, height as u32);
        self.pointer_position = None;
        self.pointer_moved_at = Some(Instant::now());
        self.pointer_clicks.clear();
        self.left_button_down = false;
        self.pointer_tooltip = None;
        self.pen = PixelPoint::default();
        self.damage_complete_frame();
    }

    /// Clear a native surface without presenting the intermediate blank
    /// frame. Camera reflow and native modal pages redraw their complete
    /// contents before submitting one completed frame.
    pub fn clear_native_frame(&mut self) {
        self.frame.clear(self.background_colour);
        self.pointer_tooltip = None;
        self.pen = PixelPoint::default();
        self.damage_complete_frame();
    }

    /// Return the latest pointer position without consuming a queued click.
    /// Event-pacing calls update this value, which lets cursor animation
    /// repaint hover feedback without stealing a press from gameplay.
    pub fn pointer_position(&self) -> Option<PixelPoint> {
        self.pointer_position
    }

    /// Return a fresh subpixel map/screen pair for cursor-anchored zoom.
    pub fn map_pointer_anchor(&self) -> Option<MapPointerAnchor> {
        self.host.current_map_pointer_anchor()
    }

    /// Return when SDL most recently moved the pointer to another source
    /// pixel. This remains stable while the pointer is stationary.
    pub fn pointer_moved_at(&self) -> Option<Instant> {
        self.pointer_moved_at
    }

    /// Report whether a mouse press is waiting for gameplay. Native cursor
    /// animation uses this to end its delay as promptly as keyboard input.
    pub fn pointer_click_ready(&self) -> bool {
        !self.pointer_clicks.is_empty()
    }

    /// Pump host input and remove the oldest translated key without blocking.
    pub fn poll_key_code(&mut self) -> Option<KeyCode> {
        self.pump_events();
        self.keys
            .pop_front()
            .or_else(|| self.quit_requested.then_some(GameKey::Escape.code()))
    }

    /// Present a modal frame and honor the one-shot parity capture hook used
    /// by headless native smoke tests.
    pub fn present_waiting_frame(&mut self) {
        self.dump_frame_once();
        self.present();
    }

    /// Replace the native floating tooltip shown above the next SDL frame.
    /// Text positions are already resolved by the runtime's map-aware layout.
    pub fn set_pointer_tooltip(
        &mut self,
        bounds: PixelRect,
        text_colour: u8,
        text_rows: Vec<(PixelPoint, String)>,
    ) {
        if let Some(previous) = self.pointer_tooltip.take() {
            self.damage_frame(previous.bounds);
        }
        self.pointer_tooltip = Some(PointerTooltipOverlay {
            bounds,
            text_colour,
            text_rows,
        });
        self.damage_frame(bounds);
    }

    /// Remove the presentation-only hover tooltip without touching map data.
    pub fn clear_pointer_tooltip(&mut self) {
        if let Some(previous) = self.pointer_tooltip.take() {
            self.damage_frame(previous.bounds);
        }
    }

    /// Fill an inclusive rectangle in the indexed framebuffer.
    pub fn fill_rectangle(&mut self, bounds: PixelRect, colour: u8) {
        self.frame.fill_rectangle(bounds, colour);
        self.damage_frame(bounds);
    }

    /// Copy a tightly packed rectangle of EGA palette indexes into the native
    /// atlas and record one combined damage region. Native UI layers such as
    /// the minimap can update thousands of tiny pixels without issuing one
    /// damage merge per pixel.
    pub fn blit_palette_pixels(
        &mut self,
        position: PixelPoint,
        width: usize,
        height: usize,
        pixels: &[u8],
    ) {
        assert_eq!(
            pixels.len(),
            width.saturating_mul(height),
            "palette rectangle dimensions must match its pixels"
        );
        if width == 0 || height == 0 {
            return;
        }
        for y in 0..height {
            for x in 0..width {
                self.frame.put(
                    PixelPoint::new(position.x + x as i16, position.y + y as i16),
                    pixels[y * width + x],
                );
            }
        }
        self.damage_frame(PixelRect::new(
            position.x,
            position.y,
            position.x.saturating_add(width as i16 - 1),
            position.y.saturating_add(height as i16 - 1),
        ));
    }

    /// Set background colour.
    pub fn set_background_colour(&mut self, colour: u8) {
        self.background_colour = colour & 15;
    }

    /// Current indexed background used when modal text rows are repainted.
    pub const fn background_colour(&self) -> u8 {
        self.background_colour
    }

    /// Render message line.
    pub fn render_message_line(&mut self, line: usize, text: &str) {
        if line >= 5 {
            return;
        }
        self.clear_message_cells(0, line, self.message_run_limit);
        self.draw_text_internal(
            15,
            PixelPoint::new(
                self.message_origin.x,
                self.message_origin.y + (line * self.message_line_height) as i16,
            ),
            text,
        );
        self.present();
    }

    /// Move existing message rows upward and clear space for the next line.
    pub fn scroll_message_panel(&mut self, previous_line_width: usize) {
        self.frame.scroll_rows(
            usize::try_from(self.message_origin.y).unwrap_or(0),
            self.message_line_height,
            5,
            usize::try_from(self.message_origin.x).unwrap_or(0)
                + self.message_cell_width * self.message_run_limit,
        );
        let left = usize::try_from(self.message_origin.x).unwrap_or(0);
        let top = usize::try_from(self.message_origin.y).unwrap_or(0);
        let right = (left + self.message_cell_width * self.message_run_limit).min(self.frame.width);
        let bottom = (top + self.message_line_height * 5).min(self.frame.height);
        if left < right && top < bottom {
            self.damage_frame(PixelRect::new(
                left as i16,
                top as i16,
                right.saturating_sub(1) as i16,
                bottom.saturating_sub(1) as i16,
            ));
        }
        self.clear_message_cells(0, 4, previous_line_width + 3);
        self.present();
    }

    /// Clear message cells.
    pub fn clear_message_cells(&mut self, column: usize, line: usize, count: usize) {
        if line >= 5 {
            return;
        }
        let left =
            usize::try_from(self.message_origin.x).unwrap_or(0) + column * self.message_cell_width;
        let right = (left + count * self.message_cell_width).min(self.frame.width);
        let top =
            usize::try_from(self.message_origin.y).unwrap_or(0) + line * self.message_line_height;
        let bottom = (top + self.message_line_height).min(self.frame.height);
        for y in top..bottom {
            self.frame.pixels[y * self.frame.width + left..y * self.frame.width + right]
                .fill(self.background_colour);
        }
        if left < right && top < bottom {
            self.damage_frame(PixelRect::new(
                left as i16,
                top as i16,
                right.saturating_sub(1) as i16,
                bottom.saturating_sub(1) as i16,
            ));
        }
        self.present();
    }

    /// Configure the pixel geometry used by message scrolling and clearing.
    pub fn configure_message_layout(
        &mut self,
        origin: PixelPoint,
        line_height: usize,
        cell_width: usize,
        run_limit: usize,
    ) {
        self.message_origin = origin;
        self.message_line_height = line_height;
        self.message_cell_width = cell_width;
        self.message_run_limit = run_limit;
    }

    /// Clear pixel region.
    pub fn clear_pixel_region(&mut self, top: usize, bottom: usize, left: usize, right: usize) {
        let bottom = bottom.min(self.frame.height);
        let left = left.min(self.frame.width);
        let right = right.min(self.frame.width).max(left);
        for y in top.min(bottom)..bottom {
            self.frame.pixels[y * self.frame.width + left..y * self.frame.width + right].fill(0);
        }
        if left < right && top < bottom {
            self.damage_frame(PixelRect::new(
                left as i16,
                top.min(bottom) as i16,
                right.saturating_sub(1) as i16,
                bottom.saturating_sub(1) as i16,
            ));
        }
    }

    fn process_events(&mut self, events: Vec<HostEvent>) {
        let mut redraw_requested = false;
        let mut fixed_page_resized = false;
        for event in events {
            match event {
                HostEvent::Key(key) => self.keys.push_back(game_key_code(key)),
                HostEvent::PointerMoved {
                    position,
                    occurred_at,
                } => {
                    let position = position.and_then(pixel_point);
                    if self.pointer_position != position {
                        self.pointer_position = position;
                        self.pointer_moved_at = Some(occurred_at);
                    }
                }
                HostEvent::PointerPressed {
                    button,
                    position,
                    occurred_at,
                } => {
                    let position = position.and_then(pixel_point);
                    if self.pointer_position != position {
                        self.pointer_position = position;
                        self.pointer_moved_at = Some(occurred_at);
                    }
                    self.pointer_clicks.push_back(PointerClick {
                        button: match button {
                            HostMouseButton::Left => PointerButton::Left,
                            HostMouseButton::Right => PointerButton::Right,
                        },
                        position,
                    });
                    if button == HostMouseButton::Left {
                        self.left_button_down = true;
                    }
                }
                HostEvent::PointerReleased {
                    button,
                    position,
                    occurred_at,
                } => {
                    let position = position.and_then(pixel_point);
                    if self.pointer_position != position {
                        self.pointer_position = position;
                        self.pointer_moved_at = Some(occurred_at);
                    }
                    if button == HostMouseButton::Left {
                        self.left_button_down = false;
                    }
                }
                HostEvent::Pan {
                    horizontal,
                    vertical,
                } => {
                    self.horizontal_pan += horizontal;
                    self.vertical_pan += vertical;
                }
                HostEvent::Zoom { factor } => {
                    if factor.is_finite() && factor > 0.0 {
                        self.zoom_factor *= factor;
                    }
                }
                HostEvent::ViewChanged => {
                    self.view_changed = true;
                    fixed_page_resized |=
                        resize_can_recompose_immediately(self.host.map_presentation_active());
                }
                HostEvent::Redraw => redraw_requested = true,
                HostEvent::Quit => {
                    self.quit_requested = true;
                    self.host.set_tone(0.0, false);
                    std::process::exit(0);
                }
            }
        }
        // Title, story, and other full-screen pages have fixed framebuffer
        // geometry, so resizing only requires a cheap GPU recomposition. The
        // gameplay map instead waits for the runtime to consume `view_changed`
        // and choose its new cell-complete map geometry, avoiding one stale
        // crop at the new output size.
        if fixed_page_resized || (redraw_requested && !self.view_changed) {
            self.presentation_dirty = true;
            self.present();
        }
    }

    fn pump_events(&mut self) {
        let events = self.host.poll();
        self.process_events(events);
    }

    fn wait_for_events(&mut self, timeout: Duration) {
        let events = self.host.wait(timeout);
        self.process_events(events);
    }

    /// Pace a recovered empty CPU loop without treating its iteration count
    /// as milliseconds. The wait is split into input-sized slices so a key
    /// interrupts the cursor blink as promptly as it does in the DOS loop.
    pub fn spin_delay(&mut self, iterations: u16) {
        let mut milliseconds = spin_delay_milliseconds(iterations);
        while milliseconds != 0 {
            let interval = milliseconds.min(HOST_EVENT_WAIT_INTERVAL.as_millis() as u32) as u16;
            self.delay_ms(interval);
            if !self.keys.is_empty() || !self.pointer_clicks.is_empty() || self.quit_requested {
                return;
            }
            milliseconds -= u32::from(interval);
        }
    }

    fn scaled_component(numerator: i16, denominator: i16) -> usize {
        if numerator <= 0 || denominator <= 0 {
            1
        } else {
            usize::try_from((numerator + denominator - 1) / denominator)
                .unwrap_or(1)
                .max(1)
        }
    }

    fn text_cell_size(&self) -> (usize, usize) {
        (
            FONT_WIDTH * self.text_scale.0,
            FONT_HEIGHT * self.text_scale.1,
        )
    }

    fn draw_text_internal(&mut self, colour: u8, position: PixelPoint, text: &str) {
        let (cell_width, cell_height) = self.text_cell_size();
        for (index, character) in text.bytes().enumerate() {
            self.frame.draw_character(
                PixelPoint::new(position.x + (index * cell_width) as i16, position.y),
                character,
                colour,
                self.text_scale,
            );
        }
        self.pen = PixelPoint::new(position.x + (text.len() * cell_width) as i16, position.y);
        if !text.is_empty() {
            self.damage_frame(PixelRect::new(
                position.x,
                position.y,
                position.x + (text.len() * cell_width) as i16 - 1,
                position.y + cell_height as i16 - 1,
            ));
        }
    }

    fn bgi_bounds(position: PixelPoint, bytes: &[u8]) -> Option<PixelRect> {
        let header = bytes.get(..4)?;
        let width = i32::from(u16::from_le_bytes([header[0], header[1]])) + 1;
        let height = i32::from(u16::from_le_bytes([header[2], header[3]])) + 1;
        Some(PixelRect::new(
            position.x,
            position.y,
            (i32::from(position.x) + width - 1).clamp(i32::from(i16::MIN), i32::from(i16::MAX))
                as i16,
            (i32::from(position.y) + height - 1).clamp(i32::from(i16::MIN), i32::from(i16::MAX))
                as i16,
        ))
    }

    fn resource_path(&self, name: &str) -> Option<PathBuf> {
        let game_root = self.resource_override.as_ref()?;
        let normalized = name.replace('\\', "/");
        let direct = game_root.join(&normalized);
        if direct.is_file() {
            return Some(direct);
        }
        let requested = Path::new(&normalized).file_name()?.to_string_lossy();
        std::fs::read_dir(game_root)
            .ok()?
            .filter_map(Result::ok)
            .find(|entry| {
                entry
                    .file_name()
                    .to_string_lossy()
                    .eq_ignore_ascii_case(&requested)
            })
            .map(|entry| entry.path())
    }

    fn queue_noise_sample_run(&mut self, frequency: u16) {
        if self.automated_fast || !self.host.audio_available() {
            return;
        }
        self.audio_timeline_active = true;
        let denominator =
            NOISE_SAMPLE_DENOMINATOR * SPEAKER_TIME_DENOMINATOR * REFERENCE_AUDIO_SAMPLE_RATE;
        self.sound_sample_remainder += NOISE_SAMPLE_NUMERATOR
            * SPEAKER_TIME_NUMERATOR
            * u64::from(self.host.audio_sample_rate());
        let samples = (self.sound_sample_remainder / denominator) as usize;
        self.sound_sample_remainder %= denominator;
        self.host.queue_tone_samples(f32::from(frequency), samples);
        if self.host.queued_sample_count() > AUDIO_QUEUE_HIGH_WATER {
            self.wait_for_audio_below(AUDIO_QUEUE_LOW_WATER);
        }
    }

    fn queue_tone_duration(&mut self, frequency: u16, duration_ms: u16) {
        let mut samples = self.host.sample_count_for_milliseconds(duration_ms)
            * SPEAKER_TIME_NUMERATOR as usize
            / SPEAKER_TIME_DENOMINATOR as usize;
        while samples != 0 {
            let chunk = samples.min(AUDIO_QUEUE_CHUNK);
            self.host.queue_tone_samples(f32::from(frequency), chunk);
            samples -= chunk;
            if self.host.queued_sample_count() > AUDIO_QUEUE_HIGH_WATER {
                self.wait_for_audio_below(AUDIO_QUEUE_LOW_WATER);
            }
        }
    }

    fn wait_for_audio_below(&mut self, target: usize) {
        if self.automated_fast {
            return;
        }
        let deadline = Instant::now() + AUDIO_WAIT_TIMEOUT;
        while self.host.queued_sample_count() > target && Instant::now() < deadline {
            self.pump_events();
            self.present();
            self.wait_for_events(Duration::from_millis(1));
        }
    }

    fn dump_frame_once(&mut self) {
        if self.frame_dumped {
            return;
        }
        let Some(path) = self.frame_dump_path.as_ref() else {
            return;
        };
        let mut bytes =
            format!("P5\n{} {}\n255\n", self.frame.width, self.frame.height).into_bytes();
        bytes.extend_from_slice(&self.frame.pixels);
        std::fs::write(path, bytes)
            .unwrap_or_else(|error| panic!("cannot write frame dump {}: {error}", path.display()));
        self.frame_dumped = true;
    }
}

fn parse_scripted_key_codes(input: &str) -> Result<VecDeque<KeyCode>, String> {
    input
        .split(',')
        .filter(|field| !field.trim().is_empty())
        .map(|field| {
            field.trim().parse::<KeyCode>().map_err(|error| {
                format!("invalid QMAJIK_AUTOMATED_KEY_CODES value {field:?}: {error}")
            })
        })
        .collect()
}

fn scripted_key_queue() -> Result<VecDeque<KeyCode>, String> {
    if let Ok(input) = std::env::var("QMAJIK_AUTOMATED_KEY_CODES") {
        parse_scripted_key_codes(&input)
    } else {
        Ok(std::env::var("QMAJIK_AUTOMATED_INPUT")
            .map(|input| input.bytes().map(KeyCode::from).collect())
            .unwrap_or_default())
    }
}

fn game_key_code(bios_key: u16) -> KeyCode {
    let ascii = bios_key & BIOS_ASCII_MASK;
    if ascii != 0 {
        ascii
    } else {
        (bios_key >> 8).wrapping_add(EXTENDED_KEY_BASE)
    }
}

fn pixel_point(point: FramePoint) -> Option<PixelPoint> {
    Some(PixelPoint::new(
        i16::try_from(point.x).ok()?,
        i16::try_from(point.y).ok()?,
    ))
}

impl MessageSink for NativeBackend {
    fn write_message_line(&mut self, text: &str) {
        self.render_message_line(0, text);
    }
}

impl KeyInput for NativeBackend {
    fn read_key_code(&mut self) -> KeyCode {
        loop {
            self.pump_events();
            if let Some(key) = self.keys.pop_front() {
                return key;
            }
            if self.quit_requested {
                return 27;
            }
            // Permit parity captures at any modal input screen, including the
            // recovered new-game selector. Scripted gameplay captures still
            // occur only after their queued keys have all been consumed.
            self.dump_frame_once();
            self.present();
            self.wait_for_events(HOST_EVENT_WAIT_INTERVAL);
        }
    }
}

impl DisplayBackend for NativeBackend {
    fn calibration_ticks(&mut self, _spins_per_pass: u32, _passes: u8) -> u16 {
        20
    }

    fn audio_available(&self) -> bool {
        self.host.audio_available()
    }

    fn graphics_adapter(&self) -> GraphicsAdapter {
        GraphicsAdapter::VgaStandard
    }

    fn set_graphics_mode(&mut self, mode: GraphicsMode) {
        let (width, height) = match mode {
            GraphicsMode::VgaStandard => (640, 480),
            GraphicsMode::EgaStandard | GraphicsMode::EgaHighResolution => (640, 350),
            GraphicsMode::CgaColour
            | GraphicsMode::CgaMonochrome
            | GraphicsMode::CgaAlternateText => (640, 200),
        };
        self.frame.resize(width, height);
        self.host.resize_framebuffer(width as u32, height as u32);
        self.pen = PixelPoint::default();
        self.damage_complete_frame();
    }

    fn clear_screen(&mut self) {
        self.host.set_map_presentation(None);
        self.frame.clear(self.background_colour);
        self.pen = PixelPoint::default();
        self.damage_complete_frame();
        self.present();
    }

    fn clear_message_area(&mut self) {
        for line in 0..5 {
            self.clear_message_cells(0, line, self.message_run_limit);
        }
    }

    fn configure_text(&mut self, horizontal_scale: (i16, i16), vertical_scale: (i16, i16)) {
        self.text_scale = (
            Self::scaled_component(horizontal_scale.0, horizontal_scale.1),
            Self::scaled_component(vertical_scale.0, vertical_scale.1),
        );
    }

    fn text_size(&self, text: &str) -> (i16, i16) {
        let (width, height) = self.text_cell_size();
        ((text.len() * width) as i16, height as i16)
    }

    fn image_byte_size(&self, bounds: PixelRect) -> usize {
        let width = usize::from(bounds.left.abs_diff(bounds.right)).max(1);
        let height = usize::from(bounds.top.abs_diff(bounds.bottom)).max(1);
        BGI_ALLOCATION_OVERHEAD_BYTES + height * width.div_ceil(8) * BGI_PLANE_COUNT
    }

    fn capture_image(&mut self, bounds: PixelRect) -> Vec<u8> {
        self.frame.capture_bgi(bounds, self.image_byte_size(bounds))
    }

    fn read_resource(&mut self, name: &str) -> Option<Vec<u8>> {
        self.resource_path(name)
            .and_then(|path| std::fs::read(path).ok())
            .or_else(|| crate::embedded_resources::get(name).map(<[u8]>::to_vec))
    }

    fn blit_bgi_image(&mut self, position: PixelPoint, bytes: &[u8]) {
        self.frame.blit_bgi(position, bytes);
        if let Some(bounds) = Self::bgi_bounds(position, bytes) {
            self.damage_frame(bounds);
        }
    }

    fn blit_picture(&mut self, picture: PictureBlit<'_>) {
        self.frame.blit_bgi(picture.position, picture.bytes);
        if let Some(bounds) = Self::bgi_bounds(picture.position, picture.bytes) {
            self.damage_frame(bounds);
        }
        self.present();
    }

    fn draw_text(&mut self, colour: u8, text: &str) {
        self.draw_text_internal(colour, self.pen, text);
    }

    fn draw_text_at(&mut self, colour: u8, position: PixelPoint, text: &str) {
        self.draw_text_internal(colour, position, text);
    }

    fn pen_position(&self) -> PixelPoint {
        self.pen
    }

    fn move_pen(&mut self, position: PixelPoint) {
        self.pen = position;
    }

    fn put_pixel(&mut self, position: PixelPoint, colour: u8) {
        self.frame.put(position, colour);
        self.damage_frame(PixelRect::new(
            position.x, position.y, position.x, position.y,
        ));
    }

    fn current_viewport(&self) -> PixelRect {
        PixelRect::new(
            0,
            0,
            self.frame.width as i16 - 1,
            self.frame.height as i16 - 1,
        )
    }

    fn draw_rectangle(&mut self, bounds: PixelRect, colour: u8) {
        self.frame.draw_rectangle(bounds, colour);
        self.damage_frame(bounds);
    }

    fn key_ready(&mut self) -> bool {
        self.pump_events();
        if self.keys.is_empty() && !self.quit_requested && !self.automated_fast {
            self.wait_for_events(HOST_EVENT_WAIT_INTERVAL);
        }
        if self.keys.is_empty() {
            self.dump_frame_once();
        }
        !self.keys.is_empty() || self.quit_requested
    }

    fn echo_key(&mut self, key: u8) {
        self.draw_text_internal(15, self.pen, &char::from(key).to_string());
    }

    fn random_u16(&mut self) -> u16 {
        self.random_state = self.random_state.wrapping_mul(22_695_477).wrapping_add(1);
        ((self.random_state >> 16) & 32_767) as u16
    }

    fn set_tone(&mut self, frequency_hz: u16) {
        self.current_tone = frequency_hz;
        self.queue_noise_sample_run(frequency_hz);
    }

    fn silence(&mut self) {
        self.current_tone = 0;
        self.host.set_tone(0.0, false);
    }

    fn delay_ms(&mut self, duration_ms: u16) {
        if self.automated_fast {
            self.pump_events();
            self.present();
            return;
        }
        if self.host.audio_available() && self.audio_timeline_active {
            if self.current_tone != 0 || self.host.queued_sample_count() != 0 {
                self.queue_tone_duration(self.current_tone, duration_ms);
                self.pump_events();
                self.present();
                return;
            }
            self.audio_timeline_active = false;
        }
        let deadline = Instant::now() + Duration::from_millis(u64::from(duration_ms));
        while Instant::now() < deadline {
            self.pump_events();
            self.present();
            self.wait_for_events(
                HOST_EVENT_WAIT_INTERVAL.min(deadline.saturating_duration_since(Instant::now())),
            );
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn bios_extended_keys_become_the_recovered_game_key_codes() {
        assert_eq!(game_key_code(0x4800), 328);
        assert_eq!(game_key_code(0x5000), 336);
        assert_eq!(game_key_code(0x4B00), 331);
        assert_eq!(game_key_code(0x4D00), 333);
        assert_eq!(game_key_code(0x1474), u16::from(b't'));
    }

    #[test]
    fn scripted_key_codes_accept_bios_style_extended_game_keys() {
        assert_eq!(
            parse_scripted_key_codes("120, 328,333").unwrap(),
            VecDeque::from([120, 328, 333])
        );
        assert!(parse_scripted_key_codes("120,north").is_err());
    }

    #[test]
    fn recovered_cursor_spin_counts_are_not_millisecond_delays() {
        assert_eq!(spin_delay_milliseconds(0), 0);
        assert_eq!(spin_delay_milliseconds(2_000), 125);
        assert_eq!(spin_delay_milliseconds(u16::MAX), 500);
    }

    #[test]
    fn camera_only_damage_recomposes_without_a_framebuffer_upload() {
        assert_eq!(native_present_work(false, false), NativePresentWork::None);
        assert_eq!(
            native_present_work(false, true),
            NativePresentWork::Recompose
        );
        assert_eq!(native_present_work(true, false), NativePresentWork::Upload);
        assert_eq!(native_present_work(true, true), NativePresentWork::Upload);
    }

    #[test]
    fn fixed_intro_pages_resize_immediately_but_gameplay_waits_for_reflow() {
        assert!(resize_can_recompose_immediately(false));
        assert!(!resize_can_recompose_immediately(true));
    }

    #[test]
    fn bgi_capture_and_blit_preserve_all_four_colour_bits() {
        let mut source = IndexedFrame::new(16, 2);
        for colour in 0..16 {
            source.put(PixelPoint::new(colour, 0), colour as u8);
        }
        let image = source.capture_bgi(PixelRect::new(0, 0, 15, 1), 0);
        let mut destination = IndexedFrame::new(20, 4);
        destination.blit_bgi(PixelPoint::new(2, 1), &image);
        for colour in 0..16 {
            assert_eq!(destination.colour(colour + 2, 1), colour as u8);
        }
    }

    #[test]
    fn dos_font_renderer_draws_crisp_unfiltered_pixels() {
        let mut frame = IndexedFrame::new(8, 8);
        frame.draw_character(PixelPoint::default(), b'A', 15, (1, 1));
        assert!(frame.pixels.contains(&15));
        assert!(frame.pixels.contains(&0));
        assert!(frame.pixels.iter().all(|pixel| *pixel == 0 || *pixel == 15));
    }

    #[test]
    fn palette_expansion_updates_only_the_damaged_rectangle() {
        let mut frame = IndexedFrame::new(4, 3);
        frame.put(PixelPoint::new(0, 0), DosColour::Red as u8);
        frame.put(PixelPoint::new(2, 1), DosColour::BrightGreen as u8);
        let mut rgba = vec![17; frame.width * frame.height * 4];

        frame.write_rgba_region(&mut rgba, PixelRect::new(2, 1, 2, 1));

        assert_eq!(&rgba[..4], &[17; 4], "undamaged pixels remain cached");
        let changed = (frame.width + 2) * 4;
        assert_eq!(
            &rgba[changed..changed + 4],
            &[85, 255, 85, 255],
            "the damaged palette index is expanded in place"
        );
    }

    #[test]
    fn pointer_tooltip_composites_without_mutating_the_map_frame() {
        let frame = IndexedFrame::new(40, 24);
        let mut composited = frame.clone();
        PointerTooltipOverlay {
            bounds: PixelRect::new(2, 2, 37, 20),
            text_colour: DosColour::White as u8,
            text_rows: vec![(PixelPoint::new(5, 5), "chest".to_owned())],
        }
        .draw(&mut composited, (1, 1));

        assert!(frame.pixels.iter().all(|pixel| *pixel == 0));
        assert_eq!(composited.colour(2, 2), DosColour::BrightCyan as u8);
        assert_eq!(composited.colour(3, 3), DosColour::Blue as u8);
        assert!(composited.pixels.contains(&(DosColour::White as u8)));
    }

    #[test]
    fn message_scroll_moves_complete_pixel_rows_and_preserves_the_last_line() {
        let mut frame = IndexedFrame::new(4, 14);
        for row in 0..frame.height {
            frame.pixels[row * frame.width..(row + 1) * frame.width].fill(row as u8);
        }

        frame.scroll_rows(4, 2, 5, 4);

        for row in 0..12 {
            let expected = if row < 4 { row as u8 } else { (row + 2) as u8 };
            assert!(frame.pixels[row * frame.width..(row + 1) * frame.width]
                .iter()
                .all(|pixel| *pixel == expected));
        }
        for row in 12..14 {
            assert!(frame.pixels[row * frame.width..(row + 1) * frame.width]
                .iter()
                .all(|pixel| *pixel == row as u8));
        }
    }
}
