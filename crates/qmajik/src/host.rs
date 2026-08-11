//! The native window, GPU presentation, keyboard, and speaker.
//!
//! This layer deliberately knows nothing about DOS, segments, or game rules.
//! It is handed completed RGBA frames and square-wave sample runs, and it
//! hands back normalized keyboard, pointer, redraw, and quit events. wgpu owns
//! visible composition; SDL owns the window, events, timing, and audio.
//! BIOS/BGI compatibility belongs one layer up in [`crate::backend`].

use std::collections::VecDeque;
use std::mem::MaybeUninit;
use std::sync::{Arc, Mutex};
use std::time::{Duration, Instant};

use sdl2::audio::{AudioCallback, AudioDevice, AudioSpecDesired};
use sdl2::event::{Event, WindowEvent};
use sdl2::keyboard::{Keycode, Mod};
use sdl2::mouse::{MouseButton, MouseWheelDirection};
use sdl2::rect::Rect;

use crate::gpu::{GpuBlit, WgpuPresenter};

/// A key press, already translated into the scan-code/ASCII word the BIOS
/// keyboard buffer holds.
pub type BiosKey = u16;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// One point in the unscaled indexed framebuffer.
pub struct FramePoint {
    /// Horizontal source pixel measured from the framebuffer's left edge.
    pub x: u32,
    /// Vertical source pixel measured from the framebuffer's top edge.
    pub y: u32,
}

/// Exact map point beneath the mouse when a camera gesture is sampled.
///
/// Pointer hit testing normally returns an integer framebuffer pixel, which is
/// appropriate for cells and buttons. Camera anchoring retains subpixel source
/// and fixed-presentation coordinates so many small pinch updates cannot
/// accumulate rounding drift away from the cursor.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct MapPointerAnchor {
    /// Horizontal point in the absolute map-atlas source texture.
    pub source_x: f32,
    /// Vertical point in the absolute map-atlas source texture.
    pub source_y: f32,
    /// Horizontal cursor point in fixed 2x logical presentation coordinates.
    pub presentation_x: f32,
    /// Vertical cursor point in fixed 2x logical presentation coordinates.
    pub presentation_y: f32,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Mouse buttons exposed to the native game UI.
pub enum HostMouseButton {
    /// Primary button, used for click-to-walk and menu selection.
    Left,
    /// Secondary button, used to open the map context menu.
    Right,
}

/// What the host wants the machine to do next.
pub enum HostEvent {
    /// A key translated to the BIOS scan-code/ASCII word expected by gameplay.
    Key(BiosKey),
    /// The pointer moved, with `None` representing a letterbox or window exit.
    PointerMoved {
        /// Source-framebuffer coordinate, when the pointer is over the image.
        position: Option<FramePoint>,
        /// Wall-clock instant represented by SDL's event timestamp.
        occurred_at: Instant,
    },
    /// A supported mouse button was pressed at an optional source coordinate.
    PointerPressed {
        /// Which semantic mouse button was pressed.
        button: HostMouseButton,
        /// Source coordinate, or `None` when the click fell in a black border.
        position: Option<FramePoint>,
        /// Wall-clock instant represented by SDL's event timestamp.
        occurred_at: Instant,
    },
    /// A supported mouse button was released at an optional source coordinate.
    PointerReleased {
        /// Which semantic mouse button was released.
        button: HostMouseButton,
        /// Source coordinate, or `None` when release occurred in a black border.
        position: Option<FramePoint>,
        /// Wall-clock instant represented by SDL's event timestamp.
        occurred_at: Instant,
    },
    /// Wheel or two-finger scroll distance in native SDL units.
    Pan {
        /// Positive values move the camera toward larger screen-x map rows.
        /// Distances are logical presentation pixels, not dungeon cells.
        horizontal: f32,
        /// Positive values are SDL's conventional upward wheel motion.
        vertical: f32,
    },
    /// Incremental map-camera magnification requested by a pinch gesture.
    Zoom {
        /// Multiplicative scale change; values above one zoom in.
        factor: f32,
    },
    /// Window size or presentation zoom changed the usable logical surface.
    ViewChanged,
    /// The existing framebuffer must be presented again after a window event.
    Redraw,
    /// The operating system or player requested that the process close.
    Quit,
}

/// How loud the speaker plays, as a fraction of full scale.
///
/// The real thing is a small cone driven square, and piercing. This is quiet
/// enough not to hurt but loud enough to hear, which matters because the game
/// asks for tones around ten kilohertz where hearing is least sensitive.
const SPEAKER_LEVEL: f32 = 0.12;

/// Text and non-map UI prefer two physical pixels per recovered pixel. A
/// smaller full-page window scales uniformly to fit rather than cropping.
pub(crate) const FIXED_PRESENTATION_SCALE: f32 = 2.0;
/// Preserve the direction and multiplicative nature of a host pinch while
/// reducing its travel so small trackpad gestures permit precise framing.
const PINCH_ZOOM_RESPONSE: f32 = 0.75;
/// SDL reports multi-touch distance as a small normalized delta.
const MULTI_GESTURE_ZOOM_SENSITIVITY: f32 = 4.0;
/// Desktop environments commonly encode trackpad pinch as Ctrl+wheel.
const CONTROL_WHEEL_ZOOM_SENSITIVITY: f32 = 0.04;
/// Convert SDL's device-dependent wheel unit into logical screen pixels. A
/// high-resolution trackpad commonly sends small fractions, which remain
/// fractional until the map compositor consumes them.
const WHEEL_PAN_PIXELS_PER_UNIT: f32 = 64.0;

/// SDL3 gesture types that SDL2-compat currently leaves in the SDL2 queue.
///
/// They deliberately use decimal values because these are event identities,
/// not bit masks. Native SDL2 never assigns these values; its user-event band
/// starts much higher at 32,768.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u32)]
enum Sdl3CompatPinchPhase {
    Begin = 1_808,
    Update = 1_809,
    End = 1_810,
}

/// SDL3 pinch prefix after SDL2-compat's `Event3to2()` conversion.
///
/// SDL2-compat writes the event type and a reduced 32-bit millisecond
/// timestamp, then copies everything following SDL3's larger common header
/// down behind SDL2's eight-byte common header. Consequently `scale` begins at
/// byte 8 here even though it begins at byte 16 in public SDL3 structures.
#[derive(Clone, Copy, Debug, PartialEq)]
#[repr(C)]
struct Sdl3CompatPinchEvent {
    event_type: u32,
    timestamp_milliseconds: u32,
    scale: f32,
    window_id: u32,
}

/// Raw queue entry retained without asking rust-sdl2 to interpret an SDL3-only
/// event type as one of its older closed Rust enums.
enum PolledHostEvent {
    Sdl2(Event),
    Sdl3PinchUpdate { scale: f32, window_id: u32 },
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Arbitrarily scaled source rectangle centered inside the drawable window.
struct ScaledViewport {
    /// Left edge of the centered destination rectangle.
    x: i32,
    /// Top edge of the centered destination rectangle.
    y: i32,
    /// Scaled width after applying the current continuous zoom factor.
    width: u32,
    /// Scaled height after applying the current continuous zoom factor.
    height: u32,
}

/// Source and destination rectangles for the native map-only camera.
///
/// The dungeon is cropped and nearest-neighbour scaled independently. The
/// recovered status column and message rows are copied at the fixed 2x UI
/// scale, so camera zoom never changes the DOS font size.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct MapPresentation {
    /// Cropped dungeon pixels in the recovered framebuffer.
    pub map_source: Rect,
    /// Dungeon area in logical 2x-presentation coordinates.
    pub map_destination: Rect,
    /// First source pixel of the fixed-width status-and-gap column.
    pub status_source_x: i32,
    /// Width of the status-and-gap column in recovered pixels.
    pub status_width: u32,
    /// First source row of the fixed-height message panel.
    pub message_source_y: i32,
    /// Height of the message panel in recovered pixels.
    pub message_height: u32,
}

fn scaled_viewport(
    source_width: u32,
    source_height: u32,
    output_width: u32,
    output_height: u32,
    zoom: f32,
) -> ScaledViewport {
    let width = ((source_width as f32 * zoom).round() as u32).max(1);
    let height = ((source_height as f32 * zoom).round() as u32).max(1);
    ScaledViewport {
        x: (i64::from(output_width) - i64::from(width)) as i32 / 2,
        y: (i64::from(output_height) - i64::from(height)) as i32 / 2,
        width,
        height,
    }
}

/// Prefer the native edition's crisp 2x full-page presentation, but fit the
/// complete recovered framebuffer when the player makes the window smaller.
/// Both axes share one factor, so title art and text never stretch.
fn fixed_page_scale(
    source_width: u32,
    source_height: u32,
    output_width: u32,
    output_height: u32,
) -> f32 {
    if source_width == 0 || source_height == 0 || output_width == 0 || output_height == 0 {
        return FIXED_PRESENTATION_SCALE;
    }
    FIXED_PRESENTATION_SCALE.min(
        (output_width as f32 / source_width as f32)
            .min(output_height as f32 / source_height as f32),
    )
}

/// Convert an SDL window coordinate through physical presentation space into
/// a pixel of the source framebuffer. SDL mouse positions use logical window
/// coordinates, while a high-DPI drawable and the wgpu surface use physical
/// output pixels, so both conversions are explicit.
fn framebuffer_point(
    x: i32,
    y: i32,
    window_size: (u32, u32),
    output_size: (u32, u32),
    source_size: (u32, u32),
    zoom: f32,
) -> Option<FramePoint> {
    let (window_width, window_height) = window_size;
    let (output_width, output_height) = output_size;
    let (source_width, source_height) = source_size;
    if x < 0
        || y < 0
        || window_width == 0
        || window_height == 0
        || output_width == 0
        || output_height == 0
        || source_width == 0
        || source_height == 0
    {
        return None;
    }

    let output_x = i64::from(x) * i64::from(output_width) / i64::from(window_width);
    let output_y = i64::from(y) * i64::from(output_height) / i64::from(window_height);
    let viewport = scaled_viewport(
        source_width,
        source_height,
        output_width,
        output_height,
        zoom,
    );
    let local_x = output_x - i64::from(viewport.x);
    let local_y = output_y - i64::from(viewport.y);
    if local_x < 0
        || local_y < 0
        || local_x >= i64::from(viewport.width)
        || local_y >= i64::from(viewport.height)
    {
        return None;
    }

    Some(FramePoint {
        x: (local_x * i64::from(source_width) / i64::from(viewport.width)) as u32,
        y: (local_y * i64::from(source_height) / i64::from(viewport.height)) as u32,
    })
}

fn point_in_rect(x: i64, y: i64, rect: Rect) -> bool {
    x >= i64::from(rect.x())
        && y >= i64::from(rect.y())
        && x < i64::from(rect.x()) + i64::from(rect.width())
        && y < i64::from(rect.y()) + i64::from(rect.height())
}

/// Reverse the map compositor so pointer hit testing follows the cropped map
/// and the relocated fixed-scale panels rather than the uncomposited frame.
fn presented_framebuffer_point(
    x: i32,
    y: i32,
    window_size: (u32, u32),
    output_size: (u32, u32),
    frame_size: (u32, u32),
    layout: MapPresentation,
) -> Option<FramePoint> {
    let (window_width, window_height) = window_size;
    let (output_width, output_height) = output_size;
    if x < 0 || y < 0 || window_width == 0 || window_height == 0 {
        return None;
    }
    let output_x = i64::from(x) * i64::from(output_width) / i64::from(window_width);
    let output_y = i64::from(y) * i64::from(output_height) / i64::from(window_height);
    let map_blit = GpuBlit {
        source: layout.map_source,
        destination: Host::fixed_destination(layout.map_destination),
    };
    if let Some(point) = point_through_blit(output_x, output_y, map_blit) {
        return Some(point);
    }
    if let Some(point) = status_blit(frame_size, layout)
        .and_then(|blit| point_through_blit(output_x, output_y, blit))
    {
        return Some(point);
    }
    message_blit(frame_size, layout).and_then(|blit| point_through_blit(output_x, output_y, blit))
}

/// Capture an unrounded map source point and its corresponding screen point.
/// The half-pixel offset samples the centre of SDL's integer mouse coordinate.
fn presented_map_pointer_anchor(
    x: i32,
    y: i32,
    window_size: (u32, u32),
    output_size: (u32, u32),
    layout: MapPresentation,
) -> Option<MapPointerAnchor> {
    let (window_width, window_height) = window_size;
    let (output_width, output_height) = output_size;
    if x < 0
        || y < 0
        || window_width == 0
        || window_height == 0
        || output_width == 0
        || output_height == 0
    {
        return None;
    }

    let output_x = (x as f64 + 0.5) * f64::from(output_width) / f64::from(window_width);
    let output_y = (y as f64 + 0.5) * f64::from(output_height) / f64::from(window_height);
    let destination = Host::fixed_destination(layout.map_destination);
    let destination_left = f64::from(destination.x());
    let destination_top = f64::from(destination.y());
    let destination_width = f64::from(destination.width());
    let destination_height = f64::from(destination.height());
    if output_x < destination_left
        || output_y < destination_top
        || output_x >= destination_left + destination_width
        || output_y >= destination_top + destination_height
    {
        return None;
    }

    let fraction_x = (output_x - destination_left) / destination_width;
    let fraction_y = (output_y - destination_top) / destination_height;
    Some(MapPointerAnchor {
        source_x: (f64::from(layout.map_source.x())
            + fraction_x * f64::from(layout.map_source.width())) as f32,
        source_y: (f64::from(layout.map_source.y())
            + fraction_y * f64::from(layout.map_source.height())) as f32,
        presentation_x: (output_x / f64::from(FIXED_PRESENTATION_SCALE)) as f32,
        presentation_y: (output_y / f64::from(FIXED_PRESENTATION_SCALE)) as f32,
    })
}

fn logical_frame_size(output_width: u32, output_height: u32, zoom: f32) -> (u32, u32) {
    (
        ((output_width as f32 / zoom).floor() as u32).max(1),
        ((output_height as f32 / zoom).floor() as u32).max(1),
    )
}

fn accelerated_wheel_pan(horizontal: f32, vertical: f32) -> (f32, f32) {
    (
        horizontal * WHEEL_PAN_PIXELS_PER_UNIT,
        vertical * WHEEL_PAN_PIXELS_PER_UNIT,
    )
}

/// Dampen a multiplicative zoom factor in logarithmic space. Raising both an
/// inward factor and its reciprocal to the same exponent keeps zoom-in and
/// zoom-out symmetric instead of biasing one gesture direction.
fn damped_pinch_factor(factor: f32) -> f32 {
    if factor.is_finite() && factor > 0.0 {
        factor.powf(PINCH_ZOOM_RESPONSE)
    } else {
        factor
    }
}

/// Clip the fixed status strip to the vertical extent of the presented map.
fn status_blit(frame_size: (u32, u32), layout: MapPresentation) -> Option<GpuBlit> {
    let (frame_width, frame_height) = frame_size;
    let source_x = u32::try_from(layout.status_source_x.max(0)).unwrap_or(0);
    let width = layout
        .status_width
        .min(frame_width.saturating_sub(source_x));
    // The status strip belongs beside the map, not below it. The previous
    // atlas-sized height exposed its border and stale UI pixels after a finite
    // dungeon became smaller than a zoomed-out window.
    let height = u32::try_from(layout.map_destination.bottom().max(0))
        .unwrap_or(0)
        .min(frame_height);
    (width != 0 && height != 0).then(|| GpuBlit {
        source: Rect::new(source_x as i32, 0, width, height),
        destination: Rect::new(
            Host::fixed_destination(layout.map_destination).right(),
            0,
            width * FIXED_PRESENTATION_SCALE as u32,
            height * FIXED_PRESENTATION_SCALE as u32,
        ),
    })
}

/// Clip the fixed message panel to the combined map-and-status content width.
fn message_blit(frame_size: (u32, u32), layout: MapPresentation) -> Option<GpuBlit> {
    let (frame_width, frame_height) = frame_size;
    let source_y = u32::try_from(layout.message_source_y.max(0)).unwrap_or(0);
    let status_width = status_blit(frame_size, layout).map_or(0, |blit| blit.source.width());
    // At ordinary window sizes map + status fills the logical width. Once the
    // complete finite map is visible, stop the message panel at that same
    // content edge and leave all surplus output black.
    let width = u32::try_from(layout.map_destination.right().max(0))
        .unwrap_or(0)
        .saturating_add(status_width)
        .min(frame_width);
    let height = layout
        .message_height
        .min(frame_height.saturating_sub(source_y));
    (width != 0 && height != 0).then(|| GpuBlit {
        source: Rect::new(0, source_y as i32, width, height),
        destination: Rect::new(
            0,
            Host::fixed_destination(layout.map_destination).bottom(),
            width * FIXED_PRESENTATION_SCALE as u32,
            height * FIXED_PRESENTATION_SCALE as u32,
        ),
    })
}

/// Reverse one compositor rectangle for pixel-accurate mouse hit testing.
fn point_through_blit(output_x: i64, output_y: i64, blit: GpuBlit) -> Option<FramePoint> {
    if !point_in_rect(output_x, output_y, blit.destination) {
        return None;
    }
    let local_x = output_x - i64::from(blit.destination.x());
    let local_y = output_y - i64::from(blit.destination.y());
    Some(FramePoint {
        x: blit.source.x() as u32
            + (local_x * i64::from(blit.source.width()) / i64::from(blit.destination.width()))
                as u32,
        y: blit.source.y() as u32
            + (local_y * i64::from(blit.source.height()) / i64::from(blit.destination.height()))
                as u32,
    })
}

/// Age of a queued SDL event in its wrapping 32-bit millisecond clock.
const fn event_age_milliseconds(current_ticks: u32, event_ticks: u32) -> u32 {
    current_ticks.wrapping_sub(event_ticks)
}

/// The PC speaker: one square wave, on or off.
pub struct Speaker {
    /// Frequency of the live square wave in hertz.
    pub frequency: f32,
    /// Whether the live tone is audible after queued samples are exhausted.
    pub enabled: bool,
    /// Position within the current cycle, from zero to one.
    phase: f32,
    /// Precomputed samples used for the original game's CPU-timed noise.
    /// A tight run of DOS `sound()` calls changes pitch faster than an SDL
    /// callback can observe shared state, so those changes must be queued.
    queued: VecDeque<f32>,
}

impl Speaker {
    fn queue_tone_samples(&mut self, frequency: f32, sample_rate: f32, sample_count: usize) {
        let step = frequency / sample_rate;
        for _ in 0..sample_count {
            let level = if frequency < 20.0 {
                0.0
            } else if self.phase < 0.5 {
                SPEAKER_LEVEL
            } else {
                -SPEAKER_LEVEL
            };
            self.queued.push_back(level);
            self.phase += step;
            if self.phase >= 1.0 {
                self.phase -= 1.0;
            }
        }
    }
}

/// SDL audio callback state shared with the game thread's speaker controls.
struct SpeakerCallback {
    /// Locked oscillator and precomputed recovered-noise timeline.
    state: Arc<Mutex<Speaker>>,
    /// Actual device rate selected by SDL, in frames per second.
    sample_rate: f32,
    /// However many channels the device actually gave us. A device is free to
    /// hand back a different layout from the one asked for, and the buffer is
    /// interleaved, so one frame is this many consecutive samples.
    channels: usize,
}

impl AudioCallback for SpeakerCallback {
    type Channel = f32;

    fn callback(&mut self, out: &mut [f32]) {
        let mut speaker = self.state.lock().unwrap();
        // Square directly from the phase rather than through a sine. At the
        // frequencies this game uses there are only about four samples per
        // cycle, and taking the sign of a sine at that rate throws most of the
        // waveform away.
        //
        // The phase advances once per frame, not once per sample: advancing it
        // per sample on a stereo device doubles every pitch, which put the
        // game's ten-kilohertz effects an octave up and out of earshot.
        let step = speaker.frequency / self.sample_rate;
        for frame in out.chunks_mut(self.channels) {
            let queued = speaker.queued.pop_front();
            let level = if let Some(queued) = queued {
                queued
            } else if !speaker.enabled || speaker.frequency < 20.0 {
                0.0
            } else if speaker.phase < 0.5 {
                SPEAKER_LEVEL
            } else {
                -SPEAKER_LEVEL
            };
            frame.fill(level);
            if queued.is_none() && speaker.enabled && speaker.frequency >= 20.0 {
                speaker.phase += step;
                if speaker.phase >= 1.0 {
                    speaker.phase -= 1.0;
                }
            }
        }
    }
}

/// Ownership boundary for the native SDL window, event pump, and audio device.
///
/// `Host` presents pixels and transports events; it never interprets game
/// state. The higher-level backend retains the indexed framebuffer and all
/// recovered I/O conventions.
pub struct Host {
    /// GPU compositor. It is declared before `window` so its surface is
    /// destroyed while the raw SDL window handles are still valid. The dummy
    /// SDL test driver has no native surface and deliberately leaves it empty.
    presenter: Option<WgpuPresenter>,
    /// SDL owns the native window while wgpu owns all visible presentation.
    window: sdl2::video::Window,
    /// Keeps SDL's process event subsystem alive for the lifetime of the host.
    _events: sdl2::EventPump,
    /// Keeps SDL's tick clock alive so queued pointer timestamps can be mapped
    /// back to the instant at which the movement actually happened.
    timer: sdl2::TimerSubsystem,
    /// Audio state written by gameplay and consumed by SDL's callback thread.
    speaker: Arc<Mutex<Speaker>>,
    /// Playback device; retaining it keeps callback delivery active.
    _audio: Option<AudioDevice<SpeakerCallback>>,
    /// Actual playback rate negotiated with the host device.
    audio_sample_rate: u32,
    /// Width of the source framebuffer currently presented.
    width: u32,
    /// Height of the source framebuffer currently presented.
    height: u32,
    /// Optional map-only crop. Full-screen pages leave this unset and use the
    /// ordinary fixed 2x presentation path.
    map_presentation: Option<MapPresentation>,
    /// Translated events not yet drained by the backend.
    pending: VecDeque<HostEvent>,
}

impl Host {
    /// Open a window showing a `width` by `height` display.
    ///
    /// The window size is given separately from the emulated framebuffer.
    /// Presentation starts at 2x, accepts continuous trackpad zoom, and
    /// centers the nearest-neighbor result in black borders.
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
        let presenter = if video.current_video_driver() == "dummy" {
            None
        } else {
            Some(WgpuPresenter::new(&window)?)
        };
        let events = sdl.event_pump()?;
        let timer = sdl.timer()?;

        let speaker = Arc::new(Mutex::new(Speaker {
            frequency: 0.0,
            enabled: false,
            phase: 0.0,
            queued: VecDeque::new(),
        }));

        // Audio is a nicety: if the host has no working device, the game
        // should still be playable.
        let audio = sdl.audio().ok().and_then(|audio| {
            let want = AudioSpecDesired {
                freq: Some(48_000),
                channels: Some(1),
                // A short buffer, because the tone is only sampled between
                // buffers. The game's effects alternate between two pitches
                // about every ten milliseconds, and a longer buffer swallows
                // the alternation and leaves a flat beep.
                samples: Some(256),
            };
            let state = Arc::clone(&speaker);
            audio
                .open_playback(None, &want, |spec| SpeakerCallback {
                    state,
                    sample_rate: spec.freq as f32,
                    channels: spec.channels as usize,
                })
                .ok()
        });
        // SDL will happily open a null backend if it cannot reach a real sound
        // server, and playback then succeeds while producing silence. Naming
        // the driver makes that visible instead of leaving it a mystery.
        if let Ok(audio) = sdl.audio() {
            match audio.current_audio_driver() {
                "dummy" | "disk" => eprintln!(
                    "audio driver is \"{}\", which produces no sound; \
                     set SDL_AUDIODRIVER to one of the real backends",
                    audio.current_audio_driver()
                ),
                name => eprintln!("audio driver: {name}"),
            }
        }
        match &audio {
            Some(device) => device.resume(),
            // Worth saying out loud rather than leaving the user wondering why
            // it is silent.
            None => eprintln!("no audio device available; the speaker will be silent"),
        }

        let audio_sample_rate = audio
            .as_ref()
            .map_or(48_000, |device| device.spec().freq as u32);
        Ok(Host {
            presenter,
            window,
            _events: events,
            timer,
            speaker,
            _audio: audio,
            audio_sample_rate,
            width,
            height,
            map_presentation: None,
            pending: VecDeque::new(),
        })
    }

    /// Change the size of the picture being shown. The window itself keeps
    /// its shape; only the source dimensions change.
    pub fn resize_framebuffer(&mut self, width: u32, height: u32) {
        self.width = width;
        self.height = height;
    }

    /// Select a map-only camera crop, or restore ordinary full-frame output.
    /// Returns whether GPU composition must be refreshed.
    pub fn set_map_presentation(&mut self, presentation: Option<MapPresentation>) -> bool {
        let changed = self.map_presentation != presentation;
        self.map_presentation = presentation;
        changed
    }

    /// Report whether the GPU is composing the gameplay map crop rather than
    /// one fixed full-screen page. Fixed title, story, and menu pages can be
    /// safely recomposed immediately when the native window changes size;
    /// gameplay waits for the runtime to reflow its semantic map geometry.
    pub fn map_presentation_active(&self) -> bool {
        self.map_presentation.is_some()
    }

    /// Re-evaluate the live pointer after a presentation-only camera change;
    /// SDL does not emit motion when the world moves beneath a stationary
    /// cursor.
    pub fn current_pointer_position(&self) -> Option<FramePoint> {
        let mouse = self._events.mouse_state();
        self.pointer_position(mouse.x(), mouse.y())
    }

    /// Sample the live mouse against the current map compositor without the
    /// integer quantization used by ordinary hit testing.
    pub fn current_map_pointer_anchor(&self) -> Option<MapPointerAnchor> {
        let layout = self.map_presentation?;
        let mouse = self._events.mouse_state();
        presented_map_pointer_anchor(
            mouse.x(),
            mouse.y(),
            self.window.size(),
            self.window.drawable_size(),
            layout,
        )
    }

    fn fixed_destination(rect: Rect) -> Rect {
        Rect::new(
            (rect.x() as f32 * FIXED_PRESENTATION_SCALE).round() as i32,
            (rect.y() as f32 * FIXED_PRESENTATION_SCALE).round() as i32,
            (rect.width() as f32 * FIXED_PRESENTATION_SCALE).round() as u32,
            (rect.height() as f32 * FIXED_PRESENTATION_SCALE).round() as u32,
        )
    }

    /// Present one frame. `rgba`, when supplied, remains a tightly packed
    /// complete backing buffer while `upload_region` selects the changed rows
    /// and columns sent to the GPU. Camera-only refreshes pass neither and
    /// reuse the texture already resident on the GPU.
    pub fn present(
        &mut self,
        rgba: Option<&[u8]>,
        upload_region: Option<Rect>,
    ) -> Result<(), String> {
        let (output_width, output_height) = self.window.drawable_size();
        if output_width == 0 || output_height == 0 {
            return Ok(());
        }
        let mut blits = Vec::with_capacity(3);
        if let Some(layout) = self.map_presentation {
            // Gameplay uses three explicit regions. The render pass clears
            // everything outside them to black; copying the entire world
            // atlas here would both waste fill rate and expose a second map
            // behind the camera crop in a large window.
            let map_destination = Self::fixed_destination(layout.map_destination);
            blits.push(GpuBlit {
                source: layout.map_source,
                destination: map_destination,
            });
            blits.extend(status_blit((self.width, self.height), layout));
            blits.extend(message_blit((self.width, self.height), layout));
        } else {
            let scale = fixed_page_scale(self.width, self.height, output_width, output_height);
            let viewport =
                scaled_viewport(self.width, self.height, output_width, output_height, scale);
            let destination = Rect::new(viewport.x, viewport.y, viewport.width, viewport.height);
            blits.push(GpuBlit {
                source: Rect::new(0, 0, self.width, self.height),
                destination,
            });
        }
        match self.presenter.as_mut() {
            Some(presenter) => presenter.present(
                rgba,
                upload_region,
                (self.width, self.height),
                (output_width, output_height),
                &blits,
            ),
            None => Ok(()),
        }
    }

    /// Set the speaker's tone. A frequency of zero silences it.
    pub fn set_tone(&mut self, frequency: f32, enabled: bool) {
        let mut speaker = self.speaker.lock().unwrap();
        speaker.frequency = frequency;
        speaker.enabled = enabled;
    }

    /// Whether SDL opened a playback device for the PC-speaker stream.
    pub fn audio_available(&self) -> bool {
        self._audio.is_some()
    }

    /// Append a finite square-wave run to the playback timeline.
    pub fn queue_tone_samples(&mut self, frequency: f32, sample_count: usize) {
        if self._audio.is_none() || sample_count == 0 {
            return;
        }
        let mut speaker = self.speaker.lock().unwrap();
        speaker.queue_tone_samples(frequency, self.audio_sample_rate as f32, sample_count);
    }

    /// Convert a wall-clock duration using the playback device's actual rate
    /// rather than assuming SDL accepted the requested format unchanged.
    pub fn sample_count_for_milliseconds(&self, duration_ms: u16) -> usize {
        (u64::from(duration_ms) * u64::from(self.audio_sample_rate) / 1_000) as usize
    }

    /// Return the playback device's negotiated sample rate.
    pub fn audio_sample_rate(&self) -> u32 {
        self.audio_sample_rate
    }

    /// Return the number of precomputed mono samples awaiting playback.
    pub fn queued_sample_count(&self) -> usize {
        self.speaker.lock().unwrap().queued.len()
    }

    fn pointer_position(&self, x: i32, y: i32) -> Option<FramePoint> {
        let window_size = self.window.size();
        let output_size = self.window.drawable_size();
        if let Some(layout) = self.map_presentation {
            return presented_framebuffer_point(
                x,
                y,
                window_size,
                output_size,
                (self.width, self.height),
                layout,
            );
        }
        let scale = fixed_page_scale(self.width, self.height, output_size.0, output_size.1);
        framebuffer_point(
            x,
            y,
            window_size,
            output_size,
            (self.width, self.height),
            scale,
        )
    }

    /// Logical framebuffer that fills the current drawable output at the
    /// selected zoom. Gameplay quantizes the map portion to complete cells.
    pub fn desired_frame_size(&self) -> (u32, u32) {
        let output = self.window.drawable_size();
        logical_frame_size(output.0, output.1, FIXED_PRESENTATION_SCALE)
    }

    fn retain_game_event(&mut self, event: PolledHostEvent) {
        let event = match event {
            PolledHostEvent::Sdl2(event) => event,
            PolledHostEvent::Sdl3PinchUpdate { scale, window_id } => {
                let belongs_to_window = window_id == 0 || window_id == self.window.id();
                if belongs_to_window && scale.is_finite() && scale > 0.0 {
                    self.pending.push_back(HostEvent::Zoom {
                        factor: damped_pinch_factor(scale),
                    });
                }
                return;
            }
        };
        let translated = match event {
            Event::MouseMotion {
                timestamp, x, y, ..
            } => Some(HostEvent::PointerMoved {
                position: self.pointer_position(x, y),
                occurred_at: self.event_instant(timestamp),
            }),
            Event::MouseButtonDown {
                timestamp,
                mouse_btn,
                x,
                y,
                ..
            } => {
                let button = match mouse_btn {
                    MouseButton::Left => HostMouseButton::Left,
                    MouseButton::Right => HostMouseButton::Right,
                    _ => return,
                };
                Some(HostEvent::PointerPressed {
                    button,
                    position: self.pointer_position(x, y),
                    occurred_at: self.event_instant(timestamp),
                })
            }
            Event::MouseButtonUp {
                timestamp,
                mouse_btn,
                x,
                y,
                ..
            } => {
                let button = match mouse_btn {
                    MouseButton::Left => HostMouseButton::Left,
                    MouseButton::Right => HostMouseButton::Right,
                    _ => return,
                };
                Some(HostEvent::PointerReleased {
                    button,
                    position: self.pointer_position(x, y),
                    occurred_at: self.event_instant(timestamp),
                })
            }
            Event::MouseWheel {
                x,
                y,
                direction,
                precise_x,
                precise_y,
                ..
            } => {
                let mut horizontal = if precise_x == 0.0 {
                    x as f32
                } else {
                    precise_x
                };
                let mut vertical = if precise_y == 0.0 {
                    y as f32
                } else {
                    precise_y
                };
                if direction == MouseWheelDirection::Flipped {
                    horizontal = -horizontal;
                    vertical = -vertical;
                }
                // SAFETY: SDL_GetModState reads process-global input state and
                // requires no pointer, initialization, or lifetime contract.
                let modifiers =
                    unsafe { Mod::from_bits_truncate(sdl2::sys::SDL_GetModState() as u16) };
                if modifiers.intersects(Mod::LCTRLMOD | Mod::RCTRLMOD) {
                    Some(HostEvent::Zoom {
                        factor: damped_pinch_factor(
                            (vertical * CONTROL_WHEEL_ZOOM_SENSITIVITY).exp(),
                        ),
                    })
                } else {
                    let (horizontal, vertical) = accelerated_wheel_pan(horizontal, vertical);
                    Some(HostEvent::Pan {
                        horizontal,
                        vertical,
                    })
                }
            }
            Event::MultiGesture { d_dist, .. } => Some(HostEvent::Zoom {
                factor: damped_pinch_factor((d_dist * MULTI_GESTURE_ZOOM_SENSITIVITY).exp()),
            }),
            Event::Window {
                timestamp,
                win_event: WindowEvent::Leave,
                ..
            } => Some(HostEvent::PointerMoved {
                position: None,
                occurred_at: self.event_instant(timestamp),
            }),
            Event::Window {
                win_event:
                    WindowEvent::Resized(_, _)
                    | WindowEvent::SizeChanged(_, _)
                    | WindowEvent::Maximized
                    | WindowEvent::Restored,
                ..
            } => {
                self.pending.push_back(HostEvent::ViewChanged);
                None
            }
            event => translate_event(event),
        };
        if let Some(event) = translated {
            self.pending.push_back(event);
        }
    }

    /// Convert SDL's wrapping millisecond tick into a Rust wall-clock instant.
    /// SDL retains the original timestamp while an event waits in its queue.
    fn event_instant(&self, timestamp: u32) -> Instant {
        let age = event_age_milliseconds(self.timer.ticks(), timestamp);
        let now = Instant::now();
        now.checked_sub(Duration::from_millis(u64::from(age)))
            .unwrap_or(now)
    }

    /// Drain keyboard, pointer, window, and quit input.
    pub fn poll(&mut self) -> Vec<HostEvent> {
        // Poll the C event union first and only ask rust-sdl2 to decode event
        // kinds used by the game.  Newer SDL2 releases can emit events (for
        // example, additional mouse events) whose numeric values predate the
        // rust-sdl2 0.37 EventType enum.  Its generic poll iterator attempts
        // to transmute every value into that enum and aborts on those newer
        // values. Window events are retained so static DOS frames are
        // re-presented while the native window is resized or exposed.
        while let Some(event) = poll_game_event() {
            self.retain_game_event(event);
        }
        self.pending.drain(..).collect()
    }

    /// Sleep until a game-relevant SDL event arrives or the timeout expires.
    /// This keeps input waits responsive without waking the CPU just to poll.
    pub fn wait(&mut self, timeout: Duration) -> Vec<HostEvent> {
        if let Some(event) = wait_for_game_event(timeout) {
            self.retain_game_event(event);
        }
        while let Some(event) = poll_game_event() {
            self.retain_game_event(event);
        }
        self.pending.drain(..).collect()
    }
}

fn translate_event(event: Event) -> Option<HostEvent> {
    match event {
        Event::Quit { .. } => Some(HostEvent::Quit),
        Event::Window {
            win_event: WindowEvent::Close,
            ..
        } => Some(HostEvent::Quit),
        Event::Window {
            win_event: WindowEvent::Shown | WindowEvent::Exposed,
            ..
        } => Some(HostEvent::Redraw),
        Event::KeyDown {
            keycode: Some(code),
            keymod,
            ..
        } => translate(code, keymod).map(HostEvent::Key),
        _ => None,
    }
}

fn is_game_event(event_type: u32) -> bool {
    event_type == sdl2::sys::SDL_EventType::SDL_QUIT as u32
        || event_type == sdl2::sys::SDL_EventType::SDL_WINDOWEVENT as u32
        || event_type == sdl2::sys::SDL_EventType::SDL_KEYDOWN as u32
        || event_type == sdl2::sys::SDL_EventType::SDL_MOUSEMOTION as u32
        || event_type == sdl2::sys::SDL_EventType::SDL_MOUSEBUTTONDOWN as u32
        || event_type == sdl2::sys::SDL_EventType::SDL_MOUSEBUTTONUP as u32
        || event_type == sdl2::sys::SDL_EventType::SDL_MOUSEWHEEL as u32
        || event_type == sdl2::sys::SDL_EventType::SDL_MULTIGESTURE as u32
}

/// Decode a raw queue entry while handling the SDL3 pinch event that
/// SDL2-compat cannot express through SDL2's public event enumeration.
fn decode_raw_host_event(raw: sdl2::sys::SDL_Event) -> Option<PolledHostEvent> {
    // SAFETY: `type_` is the common first field of every SDL event union
    // member, including the compatibility prefix described above.
    let event_type = unsafe { raw.type_ };
    if event_type == Sdl3CompatPinchPhase::Update as u32 {
        // SAFETY: SDL2-compat's `Event3to2()` writes this compressed prefix at
        // the start of the initialized SDL2 event union.
        // `read_unaligned` avoids assuming the generated union's alignment.
        let pinch = unsafe {
            std::ptr::read_unaligned(
                (&raw as *const sdl2::sys::SDL_Event).cast::<Sdl3CompatPinchEvent>(),
            )
        };
        return Some(PolledHostEvent::Sdl3PinchUpdate {
            scale: pinch.scale,
            window_id: pinch.window_id,
        });
    }
    if event_type == Sdl3CompatPinchPhase::Begin as u32
        || event_type == Sdl3CompatPinchPhase::End as u32
    {
        return None;
    }
    is_game_event(event_type).then(|| PolledHostEvent::Sdl2(Event::from_ll(raw)))
}

/// Return the next keyboard, pointer, window, or quit event, discarding unrelated SDL
/// events without asking rust-sdl2 to decode event kinds it does not know.
fn poll_game_event() -> Option<PolledHostEvent> {
    loop {
        let mut raw = MaybeUninit::<sdl2::sys::SDL_Event>::uninit();
        // SAFETY: SDL_PollEvent initializes the complete SDL_Event union when
        // it returns one.  We inspect the common leading type field before
        // passing only enum values known by this rust-sdl2 release onward.
        if unsafe { sdl2::sys::SDL_PollEvent(raw.as_mut_ptr()) } != 1 {
            return None;
        }
        // SAFETY: established by SDL_PollEvent's successful return above.
        let raw = unsafe { raw.assume_init() };
        if let Some(event) = decode_raw_host_event(raw) {
            return Some(event);
        }
    }
}

/// Wait for a keyboard, pointer, window, or quit event while safely discarding host
/// event kinds unknown to this rust-sdl2 release.
fn wait_for_game_event(timeout: Duration) -> Option<PolledHostEvent> {
    let deadline = Instant::now() + timeout;
    loop {
        let remaining = deadline.saturating_duration_since(Instant::now());
        if remaining.is_zero() {
            return None;
        }
        let timeout_ms = remaining.as_millis().max(1).min(i32::MAX as u128) as i32;
        let mut raw = MaybeUninit::<sdl2::sys::SDL_Event>::uninit();
        // SAFETY: SDL_WaitEventTimeout initializes the complete event union
        // when it returns one. It blocks the calling thread without spinning.
        if unsafe { sdl2::sys::SDL_WaitEventTimeout(raw.as_mut_ptr(), timeout_ms) } != 1 {
            return None;
        }
        // SAFETY: established by SDL_WaitEventTimeout's successful return.
        let raw = unsafe { raw.assume_init() };
        if let Some(event) = decode_raw_host_event(raw) {
            return Some(event);
        }
    }
}

/// Turn an SDL key into the scan-code/ASCII word the BIOS would deliver.
///
/// The high byte is the scan code and the low byte the ASCII value; keys with
/// no ASCII form leave it zero, which is how programs recognise them.
fn translate(code: Keycode, modifiers: Mod) -> Option<BiosKey> {
    let shift = modifiers.intersects(Mod::LSHIFTMOD | Mod::RSHIFTMOD);
    let control = modifiers.intersects(Mod::LCTRLMOD | Mod::RCTRLMOD);

    let letter = |scan: u8, lower: u8, upper: u8| {
        let character = if control && lower.is_ascii_lowercase() {
            u16::from(lower - b'a' + 1)
        } else if shift {
            u16::from(upper)
        } else {
            u16::from(lower)
        };
        Some((u16::from(scan) << 8) | character)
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
        Keycode::LeftBracket => letter(0x1A, b'[', b'{'),
        Keycode::RightBracket => letter(0x1B, b']', b'}'),
        Keycode::Backslash => letter(0x2B, b'\\', b'|'),
        Keycode::Semicolon => letter(0x27, b';', b':'),
        Keycode::Quote => letter(0x28, b'\'', b'"'),
        Keycode::Backquote => letter(0x29, b'`', b'~'),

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
        Keycode::Kp7 => Some(0x4700),
        Keycode::Kp8 => Some(0x4800),
        Keycode::Kp9 => Some(0x4900),
        Keycode::Kp4 => Some(0x4B00),
        Keycode::Kp6 => Some(0x4D00),
        Keycode::Kp1 => Some(0x4F00),
        Keycode::Kp2 => Some(0x5000),
        Keycode::Kp3 => Some(0x5100),
        Keycode::Kp0 => Some(0x5200),
        Keycode::KpPeriod => Some(0x5300),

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

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn arbitrary_scaling_centers_the_source_at_the_selected_zoom() {
        assert_eq!(
            scaled_viewport(640, 480, 1_280, 960, 2.0),
            ScaledViewport {
                x: 0,
                y: 0,
                width: 1_280,
                height: 960,
            }
        );
        assert_eq!(
            scaled_viewport(640, 350, 1_280, 960, 2.0),
            ScaledViewport {
                x: 0,
                y: 130,
                width: 1_280,
                height: 700,
            }
        );
        assert_eq!(
            scaled_viewport(640, 350, 1_920, 1_080, 1.5),
            ScaledViewport {
                x: 480,
                y: 277,
                width: 960,
                height: 525,
            }
        );
        assert_eq!(
            scaled_viewport(640, 480, 1_000, 800, 1.25),
            ScaledViewport {
                x: 100,
                y: 100,
                width: 800,
                height: 600,
            }
        );
    }

    #[test]
    fn fixed_pages_prefer_two_x_but_shrink_uniformly_to_fit() {
        assert_eq!(fixed_page_scale(640, 480, 1_280, 962), 2.0);
        assert_eq!(fixed_page_scale(640, 480, 1_920, 1_080), 2.0);
        assert_eq!(fixed_page_scale(640, 480, 900, 700), 1.40625);
        assert_eq!(
            scaled_viewport(640, 480, 900, 700, fixed_page_scale(640, 480, 900, 700),),
            ScaledViewport {
                x: 0,
                y: 12,
                width: 900,
                height: 675,
            }
        );
    }

    #[test]
    fn mouse_coordinates_reverse_arbitrary_scaling_and_reject_letterboxes() {
        assert_eq!(
            framebuffer_point(40, 46, (1_280, 960), (1_280, 960), (640, 480), 2.0),
            Some(FramePoint { x: 20, y: 23 })
        );
        assert_eq!(
            framebuffer_point(0, 130, (1_280, 960), (1_280, 960), (640, 350), 2.0),
            Some(FramePoint { x: 0, y: 0 })
        );
        assert_eq!(
            framebuffer_point(639, 129, (1_280, 960), (1_280, 960), (640, 350), 2.0),
            None
        );
        assert_eq!(
            framebuffer_point(900, 400, (1_000, 800), (1_000, 800), (640, 480), 1.25),
            None
        );
    }

    #[test]
    fn two_x_output_size_becomes_the_logical_framebuffer_size() {
        assert_eq!(logical_frame_size(1_280, 962, 2.0), (640, 481));
        assert_eq!(logical_frame_size(1_600, 1_000, 2.0), (800, 500));
    }

    #[test]
    fn high_resolution_wheel_motion_is_accelerated_without_losing_fractions() {
        assert_eq!(accelerated_wheel_pan(0.25, -0.5), (16.0, -32.0));
    }

    #[test]
    fn pinch_response_is_slower_and_symmetric() {
        let inward = damped_pinch_factor(1.21);
        let outward = damped_pinch_factor(1.0 / 1.21);
        assert!(inward > 1.0 && inward < 1.21);
        assert!(outward > 1.0 / 1.21 && outward < 1.0);
        assert!((inward * outward - 1.0).abs() < f32::EPSILON * 4.0);
    }

    #[test]
    fn pointer_coordinates_reverse_the_map_crop_and_fixed_panels() {
        let layout = MapPresentation {
            map_source: Rect::new(25, 30, 240, 160),
            map_destination: Rect::new(20, 23, 480, 320),
            status_source_x: 280,
            status_width: 140,
            message_source_y: 200,
            message_height: 140,
        };
        assert_eq!(
            presented_framebuffer_point(40, 46, (1_280, 960), (1_280, 960), (640, 480), layout,),
            Some(FramePoint { x: 25, y: 30 })
        );
        assert_eq!(
            presented_framebuffer_point(1_000, 100, (1_280, 960), (1_280, 960), (640, 480), layout,),
            Some(FramePoint { x: 280, y: 50 })
        );
        // The top-left border is outside all three composited regions.  This
        // used to panic while eagerly calculating a negative message row.
        assert_eq!(
            presented_framebuffer_point(0, 0, (1_280, 960), (1_280, 960), (640, 480), layout,),
            None
        );
    }

    #[test]
    fn map_zoom_anchor_retains_subpixel_source_and_screen_coordinates() {
        let layout = MapPresentation {
            map_source: Rect::new(220, 120, 480, 320),
            map_destination: Rect::new(20, 20, 480, 321),
            status_source_x: 2_020,
            status_width: 140,
            message_source_y: 1_020,
            message_height: 140,
        };
        let anchor = presented_map_pointer_anchor(250, 150, (640, 481), (1_280, 962), layout)
            .expect("the high-DPI pointer lies inside the map destination");

        assert!((anchor.presentation_x - 250.5).abs() < f32::EPSILON);
        assert!((anchor.presentation_y - 150.5).abs() < f32::EPSILON);
        let fraction_x = (anchor.presentation_x - layout.map_destination.x() as f32)
            / layout.map_destination.width() as f32;
        let fraction_y = (anchor.presentation_y - layout.map_destination.y() as f32)
            / layout.map_destination.height() as f32;
        assert!(
            (anchor.source_x
                - (layout.map_source.x() as f32 + fraction_x * layout.map_source.width() as f32))
                .abs()
                < f32::EPSILON * 8.0
        );
        assert!(
            (anchor.source_y
                - (layout.map_source.y() as f32 + fraction_y * layout.map_source.height() as f32))
                .abs()
                < f32::EPSILON * 8.0
        );
        assert_eq!(
            presented_map_pointer_anchor(10, 10, (640, 481), (1_280, 962), layout),
            None
        );
    }

    #[test]
    fn finite_map_panels_stop_at_the_composed_content_edges() {
        let layout = MapPresentation {
            map_source: Rect::new(20, 20, 2_000, 1_000),
            map_destination: Rect::new(20, 20, 1_000, 500),
            status_source_x: 2_020,
            status_width: 140,
            message_source_y: 1_020,
            message_height: 140,
        };
        let frame_size = (2_160, 1_160);
        let status = status_blit(frame_size, layout).unwrap();
        let message = message_blit(frame_size, layout).unwrap();

        assert_eq!(status.destination, Rect::new(2_040, 0, 280, 1_040));
        assert_eq!(message.destination, Rect::new(0, 1_040, 2_320, 280));
        assert_eq!(status.source.right(), frame_size.0 as i32);
        assert_eq!(message.source.bottom(), frame_size.1 as i32);

        // A tall or wide window can contain surplus space once the complete
        // finite dungeon is visible. Neither fixed panel may claim it.
        assert_eq!(
            presented_framebuffer_point(
                2_400,
                1_100,
                (2_560, 1_600),
                (2_560, 1_600),
                frame_size,
                layout,
            ),
            None
        );
        assert_eq!(
            presented_framebuffer_point(
                2_200,
                1_400,
                (2_560, 1_600),
                (2_560, 1_600),
                frame_size,
                layout,
            ),
            None
        );
    }

    #[test]
    fn sdl3_compat_pinch_update_preserves_incremental_scale_and_window() {
        assert_eq!(std::mem::offset_of!(Sdl3CompatPinchEvent, scale), 8);
        assert_eq!(std::mem::offset_of!(Sdl3CompatPinchEvent, window_id), 12);
        assert_eq!(std::mem::size_of::<Sdl3CompatPinchEvent>(), 16);
        let pinch = Sdl3CompatPinchEvent {
            event_type: Sdl3CompatPinchPhase::Update as u32,
            timestamp_milliseconds: 123,
            scale: 1.125,
            window_id: 42,
        };
        let mut raw = MaybeUninit::<sdl2::sys::SDL_Event>::zeroed();
        // SAFETY: the destination is large enough for the tested prefix and
        // remains fully initialized because it began zeroed.
        unsafe {
            raw.as_mut_ptr().cast::<Sdl3CompatPinchEvent>().write(pinch);
        }
        // SAFETY: the complete union was initialized above.
        let decoded = decode_raw_host_event(unsafe { raw.assume_init() });
        assert!(matches!(
            decoded,
            Some(PolledHostEvent::Sdl3PinchUpdate {
                scale: 1.125,
                window_id: 42
            })
        ));
    }

    #[test]
    fn queued_event_age_survives_the_sdl_tick_wrap() {
        assert_eq!(event_age_milliseconds(5_000, 4_125), 875);
        assert_eq!(event_age_milliseconds(100, u32::MAX - 49), 150);
    }

    #[test]
    fn mouse_button_release_is_retained_for_continuous_drag_state() {
        assert!(is_game_event(
            sdl2::sys::SDL_EventType::SDL_MOUSEBUTTONUP as u32
        ));
    }

    #[test]
    fn sdl_quit_and_window_close_events_request_immediate_shutdown() {
        assert!(matches!(
            translate_event(Event::Quit { timestamp: 0 }),
            Some(HostEvent::Quit)
        ));
        assert!(matches!(
            translate_event(Event::Window {
                timestamp: 0,
                window_id: 1,
                win_event: WindowEvent::Close,
            }),
            Some(HostEvent::Quit)
        ));
    }

    #[test]
    fn queued_tone_runs_share_phase_without_implicit_silent_gaps() {
        let mut speaker = Speaker {
            frequency: 0.0,
            enabled: false,
            phase: 0.0,
            queued: VecDeque::new(),
        };
        speaker.queue_tone_samples(12_000.0, 48_000.0, 4);
        speaker.queue_tone_samples(6_000.0, 48_000.0, 4);

        assert_eq!(speaker.queued.len(), 8);
        assert!(speaker.queued.iter().all(|sample| *sample != 0.0));
        assert_eq!(
            speaker.queued.iter().copied().take(4).collect::<Vec<_>>(),
            vec![SPEAKER_LEVEL, SPEAKER_LEVEL, -SPEAKER_LEVEL, -SPEAKER_LEVEL,]
        );
    }
}
