//! Direct translation of `recomp/source/display.c`.
//!
//! The recovered unit combines graphics-mode setup, picture and packed-glyph
//! loading, the options and title screens, and the PC-speaker sequencer.  The
//! native port keeps those decisions here while a [`DisplayBackend`] owns SDL,
//! files, timing, pixels, keyboard events, and audio-device access.

use std::fmt;

use crate::model::{GameState, TerrainGlyph};
use crate::platform::{GameKey, KeyCode, KeyInput, MessageSink, SoundEffect};

const GLYPH_KIND_COUNT: usize = 70;
const GLYPH_PLANE_COUNT: usize = 3;
const TILE_IMAGE_COUNT: usize = 6;

/// Recovered maximum message width for the standard 640-pixel display.
pub const DEFAULT_MESSAGE_LINE_LIMIT: u16 = 60;
const DEFAULT_PANEL_GAP: u16 = 2;
const DEFAULT_OPTION_DELAY: u16 = 2_000;
const DEFAULT_GLYPH_PLANE_COLOURS: [u8; GLYPH_PLANE_COUNT] = [
    DosColour::White as u8,
    DosColour::Red as u8,
    DosColour::Blue as u8,
];
const CGA_COLOUR_MESSAGE_LINE_LIMIT: u16 = 35;
const CGA_COLOUR_VIEWPORT: PixelRect = PixelRect::new(17, 10, 114, 44);
const CGA_MONOCHROME_VIEWPORT: PixelRect = PixelRect::new(18, 10, 48, 44);
const CGA_COLOUR_RUN_LIMIT: u16 = 78;
/// Recovered backing-image text run for the standard 640-pixel display.
pub const STANDARD_RUN_LIMIT: u16 = 53;
const CGA_COLOUR_REGION_SQUARES: u16 = 35;
const CGA_MONOCHROME_REGION_SQUARES: u16 = 30;
const PLANAR_REGION_SQUARES: u16 = 31;
const CGA_CELL_PIXELS: i16 = 9;
const CGA_MONOCHROME_STEP_ACROSS: i16 = 21;
const PLANAR_FRAME_LEFT: i16 = 17;
const PLANAR_FRAME_RIGHT: i16 = 48;
const PLANAR_FRAME_TOP: i16 = 6;
const EGA_FRAME_BOTTOM: i16 = 15;
const VGA_FRAME_BOTTOM: i16 = 10;
const EGA_STEP_DOWN: i16 = 16;
const VGA_STEP_DOWN: i16 = 23;
const PLANAR_STEP_ACROSS: i16 = 20;
const TEXT_WIDTH_DIVISOR: i16 = 2;
const MESSAGE_TOP_PADDING: i16 = 5;
const MESSAGE_REGION_LINES: i16 = 5;
const CALIBRATION_SPINS_PER_PASS: u32 = 50_000;
const CALIBRATION_PASSES: u8 = 5;
const SLOWEST_TICK_THRESHOLD: u16 = 20;
const SLOW_TICK_THRESHOLD: u16 = 16;
const MEDIUM_TICK_THRESHOLD: u16 = 12;
const FAST_TICK_THRESHOLD: u16 = 7;
const FASTER_TICK_THRESHOLD: u16 = 3;
const CGA_COLOUR_GLYPH_PLANE_COLOURS: [u8; GLYPH_PLANE_COUNT] = [
    DosColour::Cyan as u8,
    DosColour::Green as u8,
    DosColour::Blue as u8,
];
const SERIALIZED_WORD_BYTES: usize = 2;
const BITS_PER_PACKED_BYTE: usize = 8;
const PACKED_HIGH_BIT: u8 = 128;
const PACKED_BIT_INDEX_MASK: usize = 7;
const ACCENT_BORDER_INSETS: [i16; 2] = [2, 3];
const DEEP_BORDER_INSETS: [i16; 2] = [4, 5];
const TITLE_VIDEO_MODE_ROW: i16 = 6;
const TITLE_ALTERNATE_MODE_ROW: i16 = 7;
const TITLE_COPYRIGHT_ROW: i16 = 9;
const TITLE_RIGHTS_ROW: i16 = 10;
const TITLE_COMPANY_ROW: i16 = 11;
const TITLE_ADDRESS_ROW: i16 = 12;
const TITLE_CITY_ROW: i16 = 13;
const TITLE_CONTINUE_ROW: i16 = 15;

/// Exact sparse mapping from game character codes to entries in `*pic`.
/// The numbers are resource record identities, not memory offsets.
const GRAPHICS_CHARACTER_MAP: [u8; 256] = [
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 14, 15, 16, 0, 0, 0, 0, 0, 0, 0, 0, 17, 18,
    19, 20, 21, 22, 23, 0, 0, 0, 24, 0, 25, 26, 27, 28, 0, 0, 29, 0, 0, 30, 0, 0, 0, 0, 31, 32, 33,
    34, 0, 0, 35, 36, 37, 38, 39, 0, 0, 40, 41, 0, 0, 42, 43, 44, 0, 45, 46, 0, 0, 47, 0, 0, 48, 0,
    49, 0, 0, 0, 50, 51, 0, 0, 0, 52, 53, 54, 55, 0, 0, 0, 56, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 57, 58, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    59, 60, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 61, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 62, 0, 0,
    63, 0, 0, 0, 0, 0, 0, 64, 65, 66, 67, 68, 0, 0, 0, 69, 0, 0, 0,
    // C leaves its final array element implicitly zero-initialized.
    0, 0,
];

/// Return the packed `VGAPIC` record selected by an original DOS glyph byte.
///
/// Game definitions store character codes, while the VGA resource stores a
/// compact list of pictures. The recovered renderer uses this sparse table to
/// bridge those two namespaces. Exposing the lookup also lets documentation
/// tools render the exact in-game picture without duplicating display logic.
pub const fn packed_glyph_kind(character: u8) -> usize {
    GRAPHICS_CHARACTER_MAP[character as usize] as usize
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Coordinate used by pixel operations.
pub struct PixelPoint {
    /// Horizontal pixel coordinate measured from the framebuffer's left edge.
    pub x: i16,
    /// Vertical pixel coordinate measured from the framebuffer's top edge.
    pub y: i16,
}

impl PixelPoint {
    /// Construct an absolute framebuffer coordinate.
    pub const fn new(x: i16, y: i16) -> Self {
        Self { x, y }
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Half-open pixel rectangle used for capture, clearing, and drawing.
pub struct PixelRect {
    /// Inclusive left edge.
    pub left: i16,
    /// Inclusive top edge.
    pub top: i16,
    /// Exclusive right edge.
    pub right: i16,
    /// Exclusive bottom edge.
    pub bottom: i16,
}

impl PixelRect {
    /// Construct a rectangle from its four framebuffer edges.
    pub const fn new(left: i16, top: i16, right: i16, bottom: i16) -> Self {
        Self {
            left,
            top,
            right,
            bottom,
        }
    }

    /// Return the horizontal extent without normalizing reversed edges.
    pub const fn width(self) -> i16 {
        self.right - self.left
    }

    /// Return the vertical extent without normalizing reversed edges.
    pub const fn height(self) -> i16 {
        self.bottom - self.top
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Memory/layout family selected by the original BGI setup logic.
pub enum VideoClass {
    /// One-bit CGA-compatible rendering and compact text layout.
    CgaMonochrome,
    #[default]
    /// Shared EGA/VGA planar resource and viewport layout.
    Planar,
    /// Four-colour CGA rendering with its wider message panel.
    CgaColour,
}

/// Standard sixteen-colour DOS/EGA palette index.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u8)]
pub enum DosColour {
    /// Black.
    #[default]
    Black = 0,
    /// Blue.
    Blue = 1,
    /// Green.
    Green = 2,
    /// Cyan.
    Cyan = 3,
    /// Red.
    Red = 4,
    /// Magenta.
    Magenta = 5,
    /// Brown/dark yellow.
    Brown = 6,
    /// Light gray.
    LightGray = 7,
    /// Dark gray.
    DarkGray = 8,
    /// Bright blue.
    BrightBlue = 9,
    /// Bright green.
    BrightGreen = 10,
    /// Bright cyan.
    BrightCyan = 11,
    /// Bright red.
    BrightRed = 12,
    /// Bright magenta.
    BrightMagenta = 13,
    /// Yellow.
    Yellow = 14,
    /// White.
    White = 15,
}

/// Recovered machine-speed calibration class used by PC-speaker timing.
///
/// These six values are identities selected by threshold tests, not arbitrary
/// rates. Their discriminants preserve the historical delay divisor.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u16)]
pub enum MachinePace {
    /// Fastest calibrated host class.
    #[default]
    Fastest = 1,
    /// Second-fastest host class.
    Faster = 2,
    /// Fast host class.
    Fast = 3,
    /// Middle host class.
    Medium = 5,
    /// Slow host class.
    Slow = 17,
    /// Slowest calibrated host class.
    Slowest = 20,
}

impl MachinePace {
    /// Historical divisor applied to generated tone/noise sample counts.
    const fn divisor(self) -> u16 {
        self as u16
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Physical adapter classes detected by the DOS build and emulated by SDL.
pub enum GraphicsAdapter {
    /// IBM Color Graphics Adapter.
    Cga,
    /// Hercules monochrome graphics.
    Hercules,
    /// Standard-resolution Enhanced Graphics Adapter.
    EgaStandard,
    /// High-resolution EGA mode with 640-pixel horizontal output.
    EgaHighResolution,
    #[default]
    /// VGA 640x480 mode used by the modern native executable.
    VgaStandard,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Concrete framebuffer geometry/layout requested from the host backend.
pub enum GraphicsMode {
    /// 640x200 host surface carrying the colour-CGA logical image.
    CgaColour,
    /// 640x200 host surface carrying the monochrome-CGA logical image.
    CgaMonochrome,
    /// Temporary CGA-compatible layout used by menus and status sheets.
    CgaAlternateText,
    /// Standard EGA gameplay layout.
    EgaStandard,
    /// High-resolution EGA gameplay layout.
    EgaHighResolution,
    #[default]
    /// Native 640x480 VGA gameplay layout.
    VgaStandard,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Decoder/palette treatment required by one original splash resource.
pub enum PictureStyle {
    /// Copy the saved BGI image without title-specific palette repair.
    Standard,
    /// Decode the compact CGA title-dragon layout.
    CgaDragon,
    /// Decode the compact CGA logo layout.
    CgaLogo,
    /// Restore the EGA dragon planes and VGA title colours.
    PlanarDragon,
    /// Preserve all palette planes used by full-screen artwork.
    FullPalette,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Named illustration requested by the recovered title/death UI.
pub enum SplashPicture {
    /// Two-piece dragon and Majik logo.
    Title,
    /// Optional fourth story illustration.
    IllustrationFour,
    /// Optional death-screen artwork.
    Death,
    /// Optional menu/background artwork.
    Background,
    /// Optional first story illustration.
    IllustrationZero,
}

/// Image identities in the six-tile `VGATERR` terrain resource.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(usize)]
pub enum TerrainTile {
    /// First floor/rubble terrain variation.
    VariationOne = 0,
    /// Second floor/rubble terrain variation.
    VariationTwo = 1,
    /// Third floor/rubble terrain variation.
    VariationThree = 2,
    /// Fourth floor/rubble terrain variation.
    VariationFour = 3,
    /// Rubble/debris tile.
    Rubble = 4,
    /// Solid stone-wall tile.
    Wall = 5,
}

const HERCULES_DRAGON_LEFT: PixelPoint = PixelPoint::new(150, 10);
const HERCULES_DRAGON_RIGHT: PixelPoint = PixelPoint::new(389, 0);
const HERCULES_LOGO: PixelPoint = PixelPoint::new(140, 242);
const PLANAR_DRAGON_LEFT: PixelPoint = PixelPoint::new(130, 30);
const PLANAR_DRAGON_RIGHT: PixelPoint = PixelPoint::new(369, 20);
const PLANAR_CGA_LOGO: PixelPoint = PixelPoint::new(170, 270);
const PLANAR_VGA_LOGO: PixelPoint = PixelPoint::new(120, 300);
const CGA_DRAGON: PixelPoint = PixelPoint::new(35, 0);
const CGA_LOGO: PixelPoint = PixelPoint::new(30, 134);
const BORDERED_CGA_DRAGON: PixelPoint = PixelPoint::new(50, 25);
const BORDERED_CGA_LOGO: PixelPoint = PixelPoint::new(325, 50);
const PLANAR_ILLUSTRATION_FOUR: PixelPoint = PixelPoint::new(215, 38);
const CGA_ILLUSTRATION_FOUR: PixelPoint = PixelPoint::new(221, 25);
const PLANAR_DEATH_ART: PixelPoint = PixelPoint::new(215, 23);
const CGA_DEATH_ART: PixelPoint = PixelPoint::new(220, 10);
const PLANAR_BACKGROUND_ART: PixelPoint = PixelPoint::new(215, 20);
const CGA_BACKGROUND_ART: PixelPoint = PixelPoint::new(220, 10);
const PLANAR_ILLUSTRATION_ZERO: PixelPoint = PixelPoint::new(215, 20);
const CGA_ILLUSTRATION_ZERO: PixelPoint = PixelPoint::new(220, 4);

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// One monochrome plane decoded from a `*PIC` glyph record.
pub struct PackedBitmap {
    /// Glyph width in source pixels.
    pub width: u16,
    /// Glyph height in source pixels.
    pub height: u16,
    /// Row-major, most-significant-bit-first packed pixels.
    pub bits: Vec<u8>,
}

#[derive(Clone, Debug, Eq, PartialEq)]
/// Complete request to decode and draw one original picture resource.
pub struct PictureBlit<'a> {
    /// Immutable bytes read from the embedded or overridden DOS resource.
    pub bytes: &'a [u8],
    /// Destination pixel coordinate.
    pub position: PixelPoint,
    /// Format/palette interpretation for these bytes.
    pub style: PictureStyle,
}

#[derive(Clone, Debug, Eq, PartialEq)]
/// Structural failures detected while decoding original graphics resources.
pub enum DisplayError {
    /// No recovered layout exists for the selected adapter.
    UnsupportedAdapter,
    /// Required DOS resource was neither overridden nor embedded.
    MissingResource(String),
    /// Resource ended before a complete tile or glyph could be read.
    TruncatedResource(String),
    /// Packed glyph declares a zero width or height.
    InvalidGlyphDimensions {
        /// Filename containing the malformed record.
        resource: String,
        /// Packed-glyph record index.
        kind: usize,
        /// Colour-plane index inside that record.
        plane: usize,
    },
}

impl fmt::Display for DisplayError {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::UnsupportedAdapter => formatter.write_str(
                "graphics mode is unavailable; VGA 640x480, EGA high resolution, or CGA is required",
            ),
            Self::MissingResource(name) => write!(formatter, "{name} is unavailable"),
            Self::TruncatedResource(name) => write!(formatter, "{name} is truncated"),
            Self::InvalidGlyphDimensions {
                resource,
                kind,
                plane,
            } => write!(
                formatter,
                "{resource} glyph {kind} plane {plane} has invalid dimensions"
            ),
        }
    }
}

impl std::error::Error for DisplayError {}

/// Host operations corresponding to BGI, DOS files, BIOS key polling, and
/// the PC speaker. SDL implementations consume semantic rectangles, pixels,
/// and complete resource buffers; gameplay never sees an address or byte
/// offset into DOS memory.
pub trait DisplayBackend: MessageSink + KeyInput {
    /// Return the host timing calibration used by recovered delay loops.
    fn calibration_ticks(&mut self, spins_per_pass: u32, passes: u8) -> u16;
    /// Report whether the host can synthesize PC-speaker cues.
    fn audio_available(&self) -> bool;
    /// Return the adapter mode selected for recovered palette decisions.
    fn graphics_adapter(&self) -> GraphicsAdapter;
    /// Set graphics mode.
    fn set_graphics_mode(&mut self, mode: GraphicsMode);
    /// Clear screen.
    fn clear_screen(&mut self);
    /// Clear message area.
    fn clear_message_area(&mut self);
    /// Select BGI-compatible text direction, scale, and justification.
    fn configure_text(&mut self, horizontal_scale: (i16, i16), vertical_scale: (i16, i16));
    /// Measure the pixel bounds of text under the current BGI settings.
    fn text_size(&self, text: &str) -> (i16, i16);
    /// Return the storage required for a captured indexed bitmap region.
    fn image_byte_size(&self, bounds: PixelRect) -> usize;
    /// Copy a rectangular framebuffer region into a packed bitmap.
    fn capture_image(&mut self, bounds: PixelRect) -> Vec<u8>;
    /// Read resource.
    fn read_resource(&mut self, name: &str) -> Option<Vec<u8>>;
    /// Draw a captured BGI bitmap using the requested raster operation.
    fn blit_bgi_image(&mut self, position: PixelPoint, bytes: &[u8]);
    /// Draw an embedded packed picture with recovered clipping rules.
    fn blit_picture(&mut self, picture: PictureBlit<'_>);
    /// Draw text.
    fn draw_text(&mut self, colour: u8, text: &str);
    /// Draw text at.
    fn draw_text_at(&mut self, colour: u8, position: PixelPoint, text: &str);
    /// Return the current BGI graphics/text cursor.
    fn pen_position(&self) -> PixelPoint;
    /// Move pen.
    fn move_pen(&mut self, position: PixelPoint);
    /// Write one palette index into the indexed framebuffer.
    fn put_pixel(&mut self, position: PixelPoint, colour: u8);
    /// Return the active clipping viewport in framebuffer coordinates.
    fn current_viewport(&self) -> PixelRect;
    /// Draw rectangle.
    fn draw_rectangle(&mut self, bounds: PixelRect, colour: u8);
    /// Report whether a key is waiting without blocking.
    fn key_ready(&mut self) -> bool;
    /// Echo a typed key at the current text cursor.
    fn echo_key(&mut self, key: u8);
    /// Choose a random u16.
    fn random_u16(&mut self) -> u16;
    /// Set tone.
    fn set_tone(&mut self, frequency_hz: u16);
    /// End the current PC-speaker tone and flush its audio timeline.
    fn silence(&mut self);
    /// Wait for a duration while continuing to service native events.
    fn delay_ms(&mut self, duration_ms: u16);
}

/// The small semantic host surface used by the recovered options menu.
/// Keeping it separate from graphics drawing lets the composed runtime route
/// messages through `mapall.c`'s canonical scrolling state while the SDL
/// backend continues to own keys and pixels.
pub trait OptionsBackend: MessageSink + KeyInput {
    /// Clear options message area.
    fn clear_options_message_area(&mut self);
    /// Echo a key in the graphics/options calibration prompt.
    fn echo_options_key(&mut self, key: u8);
}

#[derive(Clone, Debug, Eq, PartialEq)]
/// Persistent state for display operations.
pub struct DisplayState {
    /// Maximum glyph columns accepted by one scrolling message line.
    pub message_line_limit: u16,
    /// Blank-column separation between the viewport and status panel.
    pub panel_gap: u16,
    /// User-configurable delay used by transient glyph flashes.
    pub flash_rate: u16,
    /// User-configurable delay between animated projectile cells.
    pub dwell_rate: u16,
    /// Whether viewport tracking begins before the hero reaches the edge.
    pub scroll_early: bool,
    /// Master switch for translated PC-speaker effects.
    pub sound_enabled: bool,
    /// Master switch for title and story illustrations.
    pub pictures_enabled: bool,
    /// Recovered calibration class used to scale busy-loop-era delays.
    pub machine_pace: MachinePace,
    /// Palette index assigned to each of the three packed glyph planes.
    pub glyph_plane_colours: [u8; GLYPH_PLANE_COUNT],
    /// Insets used when converting map-cell positions to framebuffer pixels.
    pub viewport_scale: PixelRect,
    /// Resource/layout family chosen during graphics initialization.
    pub video_class: VideoClass,
    /// Horizontal pixel pitch of one dungeon cell.
    pub step_across: i16,
    /// Vertical pixel pitch of one dungeon cell.
    pub step_down: i16,
    /// Number of cells captured by the reusable message/view backing region.
    pub region_squares: u16,
    /// Left pixel coordinate of the scrolling message panel.
    pub message_x: i16,
    /// Rendered DOS-font width including inter-character spacing.
    pub character_pixel_width: i16,
    /// Rendered DOS-font line pitch for the active mode.
    pub character_height: i16,
    /// Palette index used for temporary spell/effect glyphs.
    pub effect_glyph_colour: u8,
    /// Outermost dark viewport-border palette index.
    pub deep_border_colour: u8,
    /// Default UI and message-text palette index.
    pub text_colour: u8,
    /// Inner dark viewport-border palette index.
    pub inner_border_colour: u8,
    /// Highlight palette index for the layered viewport frame.
    pub accent_border_colour: u8,
    /// Maximum text run preserved in the BGI-compatible backing image.
    pub run_limit: u16,
    /// Lowercase DOS resource prefix (`vga`, `ega`, or `cga`).
    pub tile_set_name: String,
    /// Decoded `*PIC` records indexed by glyph kind and colour plane.
    pub packed_glyphs: Vec<[PackedBitmap; GLYPH_PLANE_COUNT]>,
    /// Six fixed terrain-cell images decoded from the `*TERR` resource.
    pub tile_images: Vec<Vec<u8>>,
    /// Blank gameplay cell captured for restoring transient animation.
    pub view_wipe_image: Vec<u8>,
    /// Blank text-run fragment captured for message-area erasure.
    pub view_run_image: Vec<u8>,
    /// Gameplay-mode BGI buffer sized for a complete scrollable region.
    pub view_region_buffer: Vec<u8>,
    /// Equivalent blank cell for the alternate text/menu layout.
    pub alternate_wipe_image: Vec<u8>,
    /// Equivalent blank text run for the alternate layout.
    pub alternate_run_image: Vec<u8>,
    /// Alternate-layout backing store swapped in during menus/status screens.
    pub alternate_region_buffer: Vec<u8>,
}

impl Default for DisplayState {
    fn default() -> Self {
        Self {
            message_line_limit: DEFAULT_MESSAGE_LINE_LIMIT,
            panel_gap: DEFAULT_PANEL_GAP,
            flash_rate: DEFAULT_OPTION_DELAY,
            dwell_rate: DEFAULT_OPTION_DELAY,
            scroll_early: false,
            sound_enabled: true,
            pictures_enabled: true,
            machine_pace: MachinePace::Fastest,
            glyph_plane_colours: DEFAULT_GLYPH_PLANE_COLOURS,
            viewport_scale: PixelRect::default(),
            video_class: VideoClass::Planar,
            step_across: 0,
            step_down: 0,
            region_squares: 0,
            message_x: 0,
            character_pixel_width: 0,
            character_height: 0,
            effect_glyph_colour: 0,
            deep_border_colour: 0,
            text_colour: 0,
            inner_border_colour: 0,
            accent_border_colour: 0,
            run_limit: 0,
            tile_set_name: String::new(),
            packed_glyphs: vec![
                [
                    PackedBitmap::default(),
                    PackedBitmap::default(),
                    PackedBitmap::default()
                ];
                GLYPH_KIND_COUNT
            ],
            tile_images: Vec::new(),
            view_wipe_image: Vec::new(),
            view_run_image: Vec::new(),
            view_region_buffer: Vec::new(),
            alternate_wipe_image: Vec::new(),
            alternate_run_image: Vec::new(),
            alternate_region_buffer: Vec::new(),
        }
    }
}

fn pace_class(calibration_ticks: u16) -> MachinePace {
    if calibration_ticks >= SLOWEST_TICK_THRESHOLD {
        MachinePace::Slowest
    } else if calibration_ticks >= SLOW_TICK_THRESHOLD {
        MachinePace::Slow
    } else if calibration_ticks >= MEDIUM_TICK_THRESHOLD {
        MachinePace::Medium
    } else if calibration_ticks >= FAST_TICK_THRESHOLD {
        MachinePace::Fast
    } else if calibration_ticks >= FASTER_TICK_THRESHOLD {
        MachinePace::Faster
    } else {
        MachinePace::Fastest
    }
}

fn configure_text(backend: &mut impl DisplayBackend, state: &DisplayState) {
    backend.configure_text(
        (state.viewport_scale.left, state.viewport_scale.right),
        (state.viewport_scale.top, state.viewport_scale.bottom),
    );
}

fn configure_cga_colour(
    state: &mut DisplayState,
    backend: &mut impl DisplayBackend,
) -> Result<(), DisplayError> {
    state.panel_gap = 1;
    backend.write_message_line("turn on CGA color?(y/n)");
    if backend.read_key_code() == u16::from(b'y') {
        state.message_line_limit = CGA_COLOUR_MESSAGE_LINE_LIMIT;
        backend.set_graphics_mode(GraphicsMode::CgaColour);
        state.viewport_scale = CGA_COLOUR_VIEWPORT;
        state.video_class = VideoClass::CgaColour;
        state.run_limit = CGA_COLOUR_RUN_LIMIT;
        state.region_squares = CGA_COLOUR_REGION_SQUARES;
        state.step_down = CGA_CELL_PIXELS;
        state.step_across = CGA_CELL_PIXELS;
        initialize_graph_backing_buffers(state, backend);
        state.tile_set_name = "cga".to_owned();
        state.glyph_plane_colours = CGA_COLOUR_GLYPH_PLANE_COLOURS;
    } else {
        state.viewport_scale = CGA_MONOCHROME_VIEWPORT;
        state.run_limit = STANDARD_RUN_LIMIT;
        state.region_squares = CGA_MONOCHROME_REGION_SQUARES;
        state.step_down = CGA_CELL_PIXELS;
        state.step_across = CGA_MONOCHROME_STEP_ACROSS;
        state.video_class = VideoClass::CgaMonochrome;
        backend.set_graphics_mode(GraphicsMode::CgaMonochrome);
        state.tile_set_name = "cgah".to_owned();
        state.glyph_plane_colours = [1, 1, 1];
    }
    load_packed_pictures(state, backend)
}

fn configure_planar(state: &mut DisplayState, backend: &mut impl DisplayBackend) {
    state.video_class = VideoClass::Planar;
    state.viewport_scale.left = PLANAR_FRAME_LEFT;
    state.viewport_scale.right = PLANAR_FRAME_RIGHT;
    state.viewport_scale.top = PLANAR_FRAME_TOP;
    state.viewport_scale.bottom = match backend.graphics_adapter() {
        GraphicsAdapter::EgaStandard | GraphicsAdapter::EgaHighResolution => EGA_FRAME_BOTTOM,
        _ => VGA_FRAME_BOTTOM,
    };
    state.text_colour = match backend.graphics_adapter() {
        GraphicsAdapter::EgaStandard => 1,
        _ => 15,
    };
    match backend.graphics_adapter() {
        GraphicsAdapter::EgaStandard => {
            backend.set_graphics_mode(GraphicsMode::EgaStandard);
        }
        GraphicsAdapter::EgaHighResolution => {
            backend.set_graphics_mode(GraphicsMode::EgaHighResolution);
            state.step_down = EGA_STEP_DOWN;
            state.step_across = PLANAR_STEP_ACROSS;
            state.tile_set_name = "ega".to_owned();
        }
        _ => {
            backend.set_graphics_mode(GraphicsMode::VgaStandard);
            state.step_down = VGA_STEP_DOWN;
            state.step_across = PLANAR_STEP_ACROSS;
            state.tile_set_name = "vga".to_owned();
        }
    }
    state.run_limit = STANDARD_RUN_LIMIT;
    state.region_squares = PLANAR_REGION_SQUARES;
}

/// One-time display setup: time five fixed spin loops against clock()
/// to class the machine's speed, start the BGI driver, pick geometry
/// and colours for the detected adapter (CGA mono/colour or EGA/VGA),
/// load the packed pictures and the six map tiles from `"<set>terr"`,
/// and allocate the wipe-tile, wipe-image, and region buffers.
/// C: `display.c::initialize_graphics_resources`.
// @c-function initialize_graphics_resources
pub fn initialize_graphics_resources(
    state: &mut DisplayState,
    backend: &mut impl DisplayBackend,
) -> Result<(), DisplayError> {
    state.machine_pace =
        pace_class(backend.calibration_ticks(CALIBRATION_SPINS_PER_PASS, CALIBRATION_PASSES));
    match backend.graphics_adapter() {
        GraphicsAdapter::Cga => configure_cga_colour(state, backend)?,
        GraphicsAdapter::EgaStandard
        | GraphicsAdapter::EgaHighResolution
        | GraphicsAdapter::VgaStandard
        | GraphicsAdapter::Hercules => {
            configure_planar(state, backend);
            if !state.tile_set_name.is_empty() {
                load_packed_pictures(state, backend)?;
            }
        }
    }
    configure_text(backend, state);
    state.character_height = state.step_down;
    state.message_x = if state.video_class == VideoClass::CgaColour {
        state.step_across
    } else {
        state.step_across / TEXT_WIDTH_DIVISOR
    };
    backend.clear_screen();

    let tile_bounds = PixelRect::new(0, 0, state.step_across, state.step_down);
    let tile_bytes = backend.image_byte_size(tile_bounds);
    let tile_name = format!("{}terr", state.tile_set_name);
    let tile_resource = backend
        .read_resource(&tile_name)
        .ok_or_else(|| DisplayError::MissingResource(tile_name.clone()))?;
    if tile_resource.len() < tile_bytes * TILE_IMAGE_COUNT {
        return Err(DisplayError::TruncatedResource(tile_name));
    }
    state.tile_images = tile_resource
        .chunks_exact(tile_bytes)
        .take(TILE_IMAGE_COUNT)
        .map(<[u8]>::to_vec)
        .collect();
    state.view_wipe_image =
        backend.capture_image(PixelRect::new(1, 1, state.step_across, state.step_down));
    state.view_run_image = backend.capture_image(PixelRect::new(
        1,
        1,
        state.message_x,
        state.character_height / TEXT_WIDTH_DIVISOR + MESSAGE_TOP_PADDING,
    ));
    state.character_pixel_width = backend.text_size("A").0 + 1;
    state.region_squares = match state.video_class {
        VideoClass::CgaMonochrome => CGA_MONOCHROME_REGION_SQUARES,
        VideoClass::CgaColour => CGA_COLOUR_REGION_SQUARES,
        VideoClass::Planar => PLANAR_REGION_SQUARES,
    };
    let region_bounds = PixelRect::new(
        0,
        0,
        state.step_across * state.region_squares as i16,
        (state.character_height / TEXT_WIDTH_DIVISOR + MESSAGE_TOP_PADDING) * MESSAGE_REGION_LINES
            - 1,
    );
    state.view_region_buffer = vec![0; backend.image_byte_size(region_bounds)];
    Ok(())
}

/// CGA-colour companion to initialize_graphics_resources: switch to
/// graph mode 4 (the 640x200 layout), measure the character cell from
/// the sample letters, allocate the wipe-tile, 9x9 cell, and region
/// images for that layout, then return to mode 0 with the 9x9 cell.
/// C: `display.c::initialize_graph_backing_buffers`.
// @c-function initialize_graph_backing_buffers
pub fn initialize_graph_backing_buffers(
    state: &mut DisplayState,
    backend: &mut impl DisplayBackend,
) {
    backend.set_graphics_mode(GraphicsMode::CgaAlternateText);
    state.viewport_scale.left = CGA_MONOCHROME_VIEWPORT.left;
    state.viewport_scale.right = CGA_MONOCHROME_VIEWPORT.right;
    configure_text(backend, state);
    let (sample_width, sample_height) = backend.text_size("A");
    state.step_down = sample_height + 1;
    state.step_across = sample_width + 1;
    state.character_height = state.step_down;
    state.message_x = state.step_across;
    state.alternate_wipe_image =
        backend.capture_image(PixelRect::new(1, 1, CGA_CELL_PIXELS, CGA_CELL_PIXELS));
    state.alternate_run_image = backend.capture_image(PixelRect::new(
        1,
        1,
        state.message_x,
        state.character_height / TEXT_WIDTH_DIVISOR + MESSAGE_TOP_PADDING,
    ));
    let region_bounds = PixelRect::new(
        0,
        0,
        state.message_x * CGA_MONOCHROME_REGION_SQUARES as i16,
        (state.character_height / TEXT_WIDTH_DIVISOR + MESSAGE_TOP_PADDING) * MESSAGE_REGION_LINES
            - 1,
    );
    state.alternate_region_buffer = vec![0; backend.image_byte_size(region_bounds)];

    backend.set_graphics_mode(GraphicsMode::CgaColour);
    state.viewport_scale.left = CGA_COLOUR_VIEWPORT.left;
    state.viewport_scale.right = CGA_COLOUR_VIEWPORT.right;
    configure_text(backend, state);
    state.step_down = CGA_CELL_PIXELS;
    state.step_across = CGA_CELL_PIXELS;
}

fn read_u16(resource_name: &str, bytes: &[u8], cursor: &mut usize) -> Result<u16, DisplayError> {
    let Some(word) = bytes.get(*cursor..*cursor + SERIALIZED_WORD_BYTES) else {
        return Err(DisplayError::TruncatedResource(resource_name.to_owned()));
    };
    *cursor += SERIALIZED_WORD_BYTES;
    Ok(u16::from_le_bytes([word[0], word[1]]))
}

/// Load the `"<tile set>pic"` file into the glyph layer table: for each
/// of seventy glyph kinds (SHAPE_KINDS 0x46) read up to three planes,
/// each a size word, width, height, and packed bits.  Running out of
/// size words ends the load; on video class 0 (CGA mono) only the
/// first plane of each kind is read.
/// C: `display.c::load_packed_pictures`.
// @c-function load_packed_pictures
pub fn load_packed_pictures(
    state: &mut DisplayState,
    backend: &mut impl DisplayBackend,
) -> Result<(), DisplayError> {
    let resource_name = format!("{}pic", state.tile_set_name);
    let bytes = backend
        .read_resource(&resource_name)
        .ok_or_else(|| DisplayError::MissingResource(resource_name.clone()))?;
    let mut cursor = 0usize;
    state.packed_glyphs = vec![
        [
            PackedBitmap::default(),
            PackedBitmap::default(),
            PackedBitmap::default(),
        ];
        GLYPH_KIND_COUNT
    ];
    for kind in 0..GLYPH_KIND_COUNT {
        for plane in 0..GLYPH_PLANE_COUNT {
            if cursor == bytes.len() {
                return Ok(());
            }
            let byte_count = usize::from(read_u16(&resource_name, &bytes, &mut cursor)?);
            if byte_count != 0 {
                let width = read_u16(&resource_name, &bytes, &mut cursor)?;
                let height = read_u16(&resource_name, &bytes, &mut cursor)?;
                if width == 0 || height == 0 {
                    return Err(DisplayError::InvalidGlyphDimensions {
                        resource: resource_name,
                        kind,
                        plane,
                    });
                }
                let Some(bits) = bytes.get(cursor..cursor + byte_count) else {
                    return Err(DisplayError::TruncatedResource(resource_name));
                };
                state.packed_glyphs[kind][plane] = PackedBitmap {
                    width,
                    height,
                    bits: bits.to_vec(),
                };
                cursor += byte_count;
            }
            if state.video_class == VideoClass::CgaMonochrome {
                break;
            }
        }
    }
    Ok(())
}

fn rubble_tile_index(chosen_rubble_glyph: u8) -> usize {
    match chosen_rubble_glyph {
        glyph if glyph == TerrainGlyph::RubbleOne.code() => TerrainTile::VariationOne as usize,
        glyph if glyph == TerrainGlyph::RubbleTwo.code() => TerrainTile::VariationTwo as usize,
        glyph if glyph == TerrainGlyph::RubbleThree.code() => TerrainTile::VariationThree as usize,
        glyph if glyph == TerrainGlyph::RubbleFour.code() => TerrainTile::VariationFour as usize,
        _ => TerrainTile::Rubble as usize,
    }
}

/// Composite the three packed bitmap planes for one DOS glyph code.
/// C: `display.c::draw_packed_glyph`.
// @c-function draw_packed_glyph
pub fn draw_packed_glyph(
    state: &DisplayState,
    backend: &mut impl DisplayBackend,
    position: PixelPoint,
    character: u8,
) {
    let kind = packed_glyph_kind(character);
    for (plane, bitmap) in state.packed_glyphs[kind].iter().enumerate() {
        if bitmap.bits.is_empty() {
            continue;
        }
        let row_bytes = usize::from(bitmap.width).div_ceil(BITS_PER_PACKED_BYTE);
        let padded_row_bytes = row_bytes + (row_bytes & 1);
        for row in 0..usize::from(bitmap.height) {
            let row_start = row * padded_row_bytes;
            for column in 0..usize::from(bitmap.width) {
                let byte = bitmap
                    .bits
                    .get(row_start + column / BITS_PER_PACKED_BYTE)
                    .copied()
                    .unwrap_or(0);
                if byte & (PACKED_HIGH_BIT >> (column & PACKED_BIT_INDEX_MASK)) != 0 {
                    backend.put_pixel(
                        PixelPoint::new(position.x + column as i16, position.y + row as i16),
                        state.glyph_plane_colours[plane],
                    );
                }
            }
        }
        if state.video_class == VideoClass::CgaMonochrome {
            break;
        }
    }
}

/// Draw one game map symbol without converting its original byte identity to
/// UTF-8.  DOS glyph codes above 127 are resource selectors, not Unicode text.
pub fn draw_game_glyph_at(
    state: &DisplayState,
    game: &GameState,
    backend: &mut impl DisplayBackend,
    position: PixelPoint,
    character: u8,
) {
    let tile = if TerrainGlyph::is_rubble_code(character) {
        Some(rubble_tile_index(game.chosen_rubble_glyph))
    } else if character == TerrainGlyph::Wall.code() {
        Some(TerrainTile::Wall as usize)
    } else {
        None
    };
    if let Some(tile) = tile {
        if let Some(image) = state.tile_images.get(tile) {
            backend.blit_bgi_image(position, image);
        }
    } else {
        draw_packed_glyph(state, backend, position, character);
    }
}

fn draw_game_text_at_position(
    state: &DisplayState,
    game: &GameState,
    backend: &mut impl DisplayBackend,
    colour: u8,
    position: PixelPoint,
    text: &str,
) {
    if colour == state.text_colour {
        backend.draw_text_at(colour, position, text);
        return;
    }
    draw_game_glyph_at(
        state,
        game,
        backend,
        position,
        text.as_bytes().first().copied().unwrap_or(0),
    );
}

/// Draw a string at the current pen position.  A colour equal to the
/// text colour means ordinary BGI text; any other colour marks a map
/// symbol: the rubble characters (0xfa, 0xf2..0xf5) become the tile
/// the chosen-rubble word selects, 0xdb the wall tile, and anything
/// else a packed glyph.
/// C: `display.c::draw_game_text`.
// @c-function draw_game_text
pub fn draw_game_text(
    state: &DisplayState,
    game: &GameState,
    backend: &mut impl DisplayBackend,
    colour: u8,
    text: &str,
) {
    if colour == state.text_colour {
        backend.draw_text(colour, text);
    } else {
        let position = backend.pen_position();
        draw_game_text_at_position(state, game, backend, colour, position, text);
    }
}

/// The same dispatch as draw_game_text, at an explicit position.
/// C: `display.c::draw_game_text_at`.
// @c-function draw_game_text_at
pub fn draw_game_text_at(
    state: &DisplayState,
    game: &GameState,
    backend: &mut impl DisplayBackend,
    colour: u8,
    position: PixelPoint,
    text: &str,
) {
    draw_game_text_at_position(state, game, backend, colour, position, text);
}

/// Frame the current viewport: rectangles in the outer and inner
/// colours on every adapter; on EGA/VGA (video class 1) four more
/// rings in the accent and deep colours.
/// C: `display.c::draw_layered_viewport_border`.
// @c-function draw_layered_viewport_border
pub fn draw_layered_viewport_border(state: &DisplayState, backend: &mut impl DisplayBackend) {
    let viewport = backend.current_viewport();
    let bounds = PixelRect::new(0, 0, viewport.width(), viewport.height());
    backend.draw_rectangle(bounds, state.text_colour);
    backend.draw_rectangle(
        PixelRect::new(1, 1, bounds.right - 1, bounds.bottom - 1),
        state.inner_border_colour,
    );
    if state.video_class == VideoClass::Planar {
        for inset in ACCENT_BORDER_INSETS {
            backend.draw_rectangle(
                PixelRect::new(inset, inset, bounds.right - inset, bounds.bottom - inset),
                state.accent_border_colour,
            );
        }
        for inset in DEEP_BORDER_INSETS {
            backend.draw_rectangle(
                PixelRect::new(inset, inset, bounds.right - inset, bounds.bottom - inset),
                state.deep_border_colour,
            );
        }
    }
}

fn swap_graphics_buffers(state: &mut DisplayState) {
    std::mem::swap(&mut state.view_wipe_image, &mut state.alternate_wipe_image);
    std::mem::swap(&mut state.view_run_image, &mut state.alternate_run_image);
    std::mem::swap(
        &mut state.view_region_buffer,
        &mut state.alternate_region_buffer,
    );
}

/// When the video class is CGA colour, switch the text layout to graph
/// mode 0 (320x200 colour): 35-character lines, fixed 9x9 cell,
/// measured text metrics, and swap the game's run/region/wipe images
/// for the mode-local set kept in gfxinit.c.
/// C: `display.c::initialize_graphics_text_layout`.
// @c-function initialize_graphics_text_layout
pub fn initialize_graphics_text_layout(
    state: &mut DisplayState,
    backend: &mut impl DisplayBackend,
) {
    if state.video_class != VideoClass::CgaColour {
        return;
    }
    backend.set_graphics_mode(GraphicsMode::CgaColour);
    state.message_line_limit = CGA_COLOUR_MESSAGE_LINE_LIMIT;
    state.viewport_scale.left = CGA_COLOUR_VIEWPORT.left;
    state.viewport_scale.right = CGA_COLOUR_VIEWPORT.right;
    configure_text(backend, state);
    state.step_down = CGA_CELL_PIXELS;
    state.step_across = CGA_CELL_PIXELS;
    state.character_height = backend.text_size("E").1 + 1;
    state.message_x = backend.text_size("A").0 + 1;
    swap_graphics_buffers(state);
    state.region_squares = CGA_COLOUR_REGION_SQUARES;
    state.run_limit = CGA_COLOUR_RUN_LIMIT;
}

/// The reverse switch: back to graph mode 4 (640x200), 60-character
/// lines, cell measured from the sample letters, the image sets
/// swapped back, and the layered border redrawn
/// (draw_layered_viewport_border is draw_layered_viewport_border).
/// C: `display.c::initialize_alternate_text_layout`.
// @c-function initialize_alternate_text_layout
pub fn initialize_alternate_text_layout(
    state: &mut DisplayState,
    backend: &mut impl DisplayBackend,
) {
    if state.video_class != VideoClass::CgaColour {
        return;
    }
    backend.set_graphics_mode(GraphicsMode::CgaAlternateText);
    state.message_line_limit = DEFAULT_MESSAGE_LINE_LIMIT;
    state.viewport_scale.left = CGA_MONOCHROME_VIEWPORT.left;
    state.viewport_scale.right = CGA_MONOCHROME_VIEWPORT.right;
    configure_text(backend, state);
    state.step_down = backend.text_size("E").1 + 1;
    state.step_across = backend.text_size("A").0 + 1;
    state.character_height = state.step_down;
    state.message_x = state.step_across;
    swap_graphics_buffers(state);
    state.region_squares = CGA_MONOCHROME_REGION_SQUARES;
    state.run_limit = STANDARD_RUN_LIMIT;
    draw_layered_viewport_border(state, backend);
}

fn reaction_extension(state: &DisplayState, backend: &impl DisplayBackend) -> &'static str {
    match state.video_class {
        VideoClass::Planar if backend.graphics_adapter() == GraphicsAdapter::Hercules => "hrc",
        VideoClass::Planar => "ega",
        VideoClass::CgaColour => "cga",
        VideoClass::CgaMonochrome => "cgb",
    }
}

/// Load the full-screen picture `"<name>.<ext>"` for the current video
/// class ("hrc" or "ega" on class 1 by driver, "cga" on class 2,
/// "cgb" on class 0) and put it on screen.  The style and mode select
/// the historical resource-loader entry but are not used after selection.
/// C: `display.c::load_reaction_resource`.
// @c-function load_reaction_resource
pub fn load_reaction_resource(
    state: &DisplayState,
    backend: &mut impl DisplayBackend,
    name: &str,
    position: PixelPoint,
    style: PictureStyle,
) -> bool {
    let resource_name = format!("{name}.{}", reaction_extension(state, backend));
    let Some(bytes) = backend.read_resource(&resource_name) else {
        return false;
    };
    backend.blit_picture(PictureBlit {
        bytes: &bytes,
        position,
        style,
    });
    true
}

fn read_and_echo_key(backend: &mut impl OptionsBackend) -> KeyCode {
    let key = backend.read_key_code();
    if let Ok(character) = u8::try_from(key) {
        backend.echo_options_key(character);
    }
    key
}

fn choose_rate(
    backend: &mut impl OptionsBackend,
    rate: &mut u16,
    value_label: &str,
    key_help: &str,
) {
    let mut key = u16::from(b'y');
    loop {
        backend.write_message_line(&format!("{value_label} {rate}"));
        if key == GameKey::Escape.code() {
            break;
        }
        backend.write_message_line(key_help);
        key = backend.read_key_code();
        match GameKey::from_code(key) {
            Some(GameKey::Up) => *rate = rate.wrapping_add(1_000),
            Some(GameKey::Down) => *rate = rate.wrapping_sub(1_000),
            _ => {}
        }
    }
}

/// The uppercase-O options command: walk the message-screen, flash-
/// rate, dwell-rate, spellcast, sound, and pictures settings, each
/// behind a y/n prompt; escape leaves early.  Up/down arrows step the two
/// rates by a thousand.
/// C: `display.c::open_options_menu`.
// @c-function open_options_menu
pub fn open_options_menu(
    state: &mut DisplayState,
    game: &mut GameState,
    backend: &mut impl OptionsBackend,
) {
    backend.write_message_line("toggle message screen type? (y/n)");
    match backend.read_key_code() {
        key if key == u16::from(b'y') => state.scroll_early = !state.scroll_early,
        key if key == GameKey::Escape.code() => return,
        _ => {}
    }

    backend.clear_options_message_area();
    backend.write_message_line("set flashrate? (y/n)");
    match backend.read_key_code() {
        key if key == u16::from(b'y') => choose_rate(
            backend,
            &mut state.flash_rate,
            "flashrate is",
            "upkey for slower, downkey for faster flash <esc>",
        ),
        key if key == GameKey::Escape.code() => return,
        _ => {}
    }

    backend.write_message_line("set dwellrate? (y/n)");
    match backend.read_key_code() {
        key if key == u16::from(b'y') => choose_rate(
            backend,
            &mut state.dwell_rate,
            "dwellrate is",
            "upkey for longer, downkey for shorter dwell <esc>",
        ),
        key if key == GameKey::Escape.code() => return,
        _ => {}
    }

    backend.write_message_line(if game.prompt_for_spell_level {
        "default spellcast level is OFF"
    } else {
        "default spellcast level is ON"
    });
    backend.write_message_line("toggle spellcast option? (y/n)");
    match backend.read_key_code() {
        key if key == u16::from(b'y') => {
            game.prompt_for_spell_level = !game.prompt_for_spell_level;
        }
        key if key == GameKey::Escape.code() => return,
        _ => {}
    }

    backend.write_message_line("Toggle Sound? (y/n)");
    match read_and_echo_key(backend) {
        key if key == u16::from(b'y') => state.sound_enabled = !state.sound_enabled,
        key if key == GameKey::Escape.code() => return,
        _ => {}
    }

    backend.write_message_line("Toggle Pictures? (y/n)");
    if read_and_echo_key(backend) == u16::from(b'y') {
        state.pictures_enabled = !state.pictures_enabled;
    }
    backend.write_message_line("option set done");
}

fn draw_splash_resource(
    state: &DisplayState,
    backend: &mut impl DisplayBackend,
    name: &str,
    position: PixelPoint,
    style: PictureStyle,
) {
    load_reaction_resource(state, backend, name, position, style);
}

/// Draw one of the five full-screen pictures when pictures are on:
/// 0 the title (the two dragon halves, sound effect 7, and the logo),
/// 1 illustration "ill4", 2 the death picture "deth", 3 the background
/// "mbackc", 4 illustration "ill0".  Each case picks the resource
/// variant and placement for the current video class; the Hercules
/// driver gets its own title placement.
/// C: `display.c::show_splash_art`.
// @c-function show_splash_art
pub fn show_splash_art(
    state: &DisplayState,
    backend: &mut impl DisplayBackend,
    picture: SplashPicture,
) {
    if !state.pictures_enabled {
        return;
    }
    match picture {
        SplashPicture::Title => match state.video_class {
            VideoClass::Planar if backend.graphics_adapter() == GraphicsAdapter::Hercules => {
                draw_splash_resource(
                    state,
                    backend,
                    "drag1",
                    HERCULES_DRAGON_LEFT,
                    PictureStyle::Standard,
                );
                draw_splash_resource(
                    state,
                    backend,
                    "drag2",
                    HERCULES_DRAGON_RIGHT,
                    PictureStyle::Standard,
                );
                play_sound_effect(state, backend, SoundEffect::RisingComplex);
                draw_splash_resource(
                    state,
                    backend,
                    "majlogo",
                    HERCULES_LOGO,
                    PictureStyle::Standard,
                );
            }
            VideoClass::Planar => {
                let vga_title = backend.graphics_adapter() == GraphicsAdapter::VgaStandard;
                if vga_title {
                    draw_layered_viewport_border(state, backend);
                }
                draw_splash_resource(
                    state,
                    backend,
                    "drag1",
                    PLANAR_DRAGON_LEFT,
                    PictureStyle::PlanarDragon,
                );
                draw_splash_resource(
                    state,
                    backend,
                    "drag2",
                    PLANAR_DRAGON_RIGHT,
                    PictureStyle::PlanarDragon,
                );
                play_sound_effect(state, backend, SoundEffect::RisingComplex);
                if vga_title {
                    draw_splash_resource(
                        state,
                        backend,
                        "majlogo",
                        PLANAR_VGA_LOGO,
                        PictureStyle::FullPalette,
                    );
                } else {
                    draw_splash_resource(
                        state,
                        backend,
                        "mlogocga",
                        PLANAR_CGA_LOGO,
                        PictureStyle::FullPalette,
                    );
                }
            }
            VideoClass::CgaColour => {
                draw_splash_resource(
                    state,
                    backend,
                    "drag1cga",
                    CGA_DRAGON,
                    PictureStyle::CgaDragon,
                );
                play_sound_effect(state, backend, SoundEffect::RisingComplex);
                draw_splash_resource(state, backend, "mlogocga", CGA_LOGO, PictureStyle::CgaLogo);
            }
            VideoClass::CgaMonochrome => {
                draw_layered_viewport_border(state, backend);
                draw_splash_resource(
                    state,
                    backend,
                    "drag1cga",
                    BORDERED_CGA_DRAGON,
                    PictureStyle::Standard,
                );
                play_sound_effect(state, backend, SoundEffect::RisingComplex);
                draw_splash_resource(
                    state,
                    backend,
                    "mlogocga",
                    BORDERED_CGA_LOGO,
                    PictureStyle::Standard,
                );
            }
        },
        SplashPicture::IllustrationFour => {
            if state.video_class == VideoClass::Planar {
                draw_splash_resource(
                    state,
                    backend,
                    "ill4",
                    PLANAR_ILLUSTRATION_FOUR,
                    PictureStyle::FullPalette,
                );
            } else {
                draw_splash_resource(
                    state,
                    backend,
                    "ill4cga",
                    CGA_ILLUSTRATION_FOUR,
                    PictureStyle::FullPalette,
                );
            }
        }
        SplashPicture::Death => {
            if state.video_class == VideoClass::Planar {
                draw_splash_resource(
                    state,
                    backend,
                    "deth",
                    PLANAR_DEATH_ART,
                    PictureStyle::FullPalette,
                );
            } else {
                draw_splash_resource(
                    state,
                    backend,
                    "dethcga",
                    CGA_DEATH_ART,
                    PictureStyle::FullPalette,
                );
            }
        }
        SplashPicture::Background => {
            if state.video_class == VideoClass::Planar {
                draw_splash_resource(
                    state,
                    backend,
                    "mbackc",
                    PLANAR_BACKGROUND_ART,
                    PictureStyle::FullPalette,
                );
            } else {
                draw_splash_resource(
                    state,
                    backend,
                    "mbackcga",
                    CGA_BACKGROUND_ART,
                    PictureStyle::FullPalette,
                );
            }
        }
        SplashPicture::IllustrationZero => {
            if state.video_class == VideoClass::Planar {
                draw_splash_resource(
                    state,
                    backend,
                    "ill0",
                    PLANAR_ILLUSTRATION_ZERO,
                    PictureStyle::FullPalette,
                );
            } else {
                draw_splash_resource(
                    state,
                    backend,
                    "ill0cga",
                    CGA_ILLUSTRATION_ZERO,
                    PictureStyle::FullPalette,
                );
            }
        }
    }
}

/// The title wait: clear the screen, play sound effect 13, redraw
/// splash picture 0 (the title art; show_splash_art is show_splash_art
/// in the umbrella TU), then replay effect 18 until a key arrives and
/// consume that key.
/// C: `display.c::run_modal_wait`.
// @c-function run_modal_wait
pub fn run_modal_wait(state: &DisplayState, backend: &mut impl DisplayBackend) {
    backend.clear_screen();
    play_sound_effect(state, backend, SoundEffect::PairsDescending);
    show_splash_art(state, backend, SplashPicture::Title);
    while !backend.key_ready() {
        play_sound_effect(state, backend, SoundEffect::PatternNoise);
    }
    backend.read_key_code();
}

/// The mode/copyright screen: border art, the supported-modes lines,
/// the NEUROSPORT copyright block, then wait for a key while replaying
/// sound effect 18.
/// C: `display.c::show_title_information`.
// @c-function show_title_information
pub fn show_title_information(
    state: &DisplayState,
    game: &GameState,
    backend: &mut impl DisplayBackend,
) {
    backend.clear_screen();
    draw_layered_viewport_border(state, backend);
    const LINES: [(i16, &str); 8] = [
        (TITLE_VIDEO_MODE_ROW, "VGA STD 640x480"),
        (TITLE_ALTERNATE_MODE_ROW, "CGA AND EGA HI ONLY"),
        (TITLE_COPYRIGHT_ROW, "  MAJIK (c) copyright 1990/1991"),
        (TITLE_RIGHTS_ROW, "  all rights reserved"),
        (TITLE_COMPANY_ROW, "  NEUROSPORT (tm)"),
        (TITLE_ADDRESS_ROW, "  4206 Scott Dr."),
        (TITLE_CITY_ROW, "  Rowlett, TX"),
        (TITLE_CONTINUE_ROW, "HIT ANY KEY TO CONTINUE"),
    ];
    for (line, text) in LINES {
        backend.move_pen(PixelPoint::new(
            state.message_x,
            state.character_height * line,
        ));
        draw_game_text(state, game, backend, state.text_colour, text);
    }
    while !backend.key_ready() {
        play_sound_effect(state, backend, SoundEffect::PatternNoise);
    }
    backend.read_key_code();
}

#[derive(Clone, Copy)]
/// Parameters for one pseudo-random PC-speaker noise segment.
struct NoiseBurst {
    /// Center frequency of the randomized band, in hertz.
    base_hz: u16,
    /// Width of the randomized frequency band, in hertz.
    width_hz: u16,
    /// Recovered busy-loop duration divided by the calibrated machine pace.
    duration: u32,
}

// Named building blocks used by the recovered composite sound-effect recipes.
const DESCENT_HIGH: NoiseBurst = NoiseBurst {
    base_hz: 500,
    width_hz: 200,
    duration: 120,
};
const DESCENT_MIDDLE: NoiseBurst = NoiseBurst {
    base_hz: 200,
    width_hz: 100,
    duration: 180,
};
const DESCENT_LOW: NoiseBurst = NoiseBurst {
    base_hz: 100,
    width_hz: 50,
    duration: 300,
};
const CRACKLE: NoiseBurst = NoiseBurst {
    base_hz: 20,
    width_hz: 1,
    duration: 300,
};
const CRASH_HIGH: NoiseBurst = NoiseBurst {
    base_hz: 10_000,
    width_hz: 3_000,
    duration: 300,
};
const CRASH_MIDDLE: NoiseBurst = NoiseBurst {
    base_hz: 5_000,
    width_hz: 500,
    duration: 300,
};
const CRASH_TAIL: NoiseBurst = NoiseBurst {
    base_hz: 10_000,
    width_hz: 5_000,
    duration: 9_000,
};
const ALTERNATING_NOISE: NoiseBurst = NoiseBurst {
    base_hz: 300,
    width_hz: 200,
    duration: 60,
};
const COMPLEX_NOISE: NoiseBurst = NoiseBurst {
    base_hz: 7_000,
    width_hz: 250,
    duration: 18_000,
};
const LONG_NOISE: NoiseBurst = NoiseBurst {
    base_hz: 10_000,
    width_hz: 3_000,
    duration: 30_000,
};
const DESCENDING_CRASH: NoiseBurst = NoiseBurst {
    base_hz: 9_000,
    width_hz: 4_000,
    duration: 15_000,
};
const TRIPLE_PULSE: NoiseBurst = NoiseBurst {
    base_hz: 500,
    width_hz: 500,
    duration: 3_600,
};
const PATTERN_LOW: NoiseBurst = NoiseBurst {
    base_hz: 40,
    width_hz: 4,
    duration: 30_000,
};
const PATTERN_LOW_OPENING: NoiseBurst = NoiseBurst {
    duration: 42_000,
    ..PATTERN_LOW
};
const PATTERN_MIDDLE: NoiseBurst = NoiseBurst {
    base_hz: 100,
    width_hz: 4,
    duration: 30_000,
};
const PATTERN_MIDDLE_OPENING: NoiseBurst = NoiseBurst {
    duration: 42_000,
    ..PATTERN_MIDDLE
};
const PAIR_FIRST: NoiseBurst = NoiseBurst {
    base_hz: 5_800,
    width_hz: 3_000,
    duration: 1_500,
};
const PAIR_SECOND: NoiseBurst = NoiseBurst {
    base_hz: 6_400,
    width_hz: 2_000,
    duration: 1_500,
};

const DESCENDING_PAUSE_MS: u16 = 40;
const ONE_TICK_MS: u16 = 1;
const PULSE_PAUSE_MS: u16 = 50;
const SHORT_PULSE_PAUSE_MS: u16 = 20;
const TRIPLE_PULSE_PAUSE_MS: u16 = 110;
const RANDOM_CRACKLE_RANGE: u16 = 10;
const RANDOM_CRACKLE_BASE: u16 = 20;
const LONG_CRACKLE_WIDTH: u16 = 5;
const LONG_CRACKLE_DURATION: u32 = 3_000;
const WIDE_HISS_RANGE: u16 = 31_000;
const WIDE_HISS_BASE: u16 = 21;
const PATTERN_WIDTH: u16 = 4;
const PATTERN_OPENING_DURATION: u32 = 42_000;
const PATTERN_DURATION: u32 = 30_000;
const PATTERN_MIDDLE_DURATION: u32 = 36_000;
const PATTERN_LONG_DURATION: u32 = 60_000;
const LAYERED_CRASH_REPETITIONS: u8 = 10;
const REPEATED_CRASH_REPETITIONS: u8 = 6;
const SHORT_CRACKLE_REPETITIONS: u8 = 4;
const LONG_CRACKLE_REPETITIONS: u8 = 8;
const RISING_CRACKLE_REPETITIONS: u8 = 2;
const HIGH_HISS_SAMPLES: u16 = 150;
const RANDOM_PULSE_SAMPLES: u16 = 100;
const REPEATED_PAIR_COUNT: u8 = 15;
const PATTERN_SECTION_REPEATS: u8 = 3;
const PATTERN_MIDDLE_REPEATS: u8 = 2;
const HIGH_HISS_RANGE: u16 = 7_000;
const HIGH_HISS_BASE: u16 = 6_000;
const FIRST_PULSE_RANGE: u16 = 8_000;
const FIRST_PULSE_BASE: u16 = 2_000;
const SECOND_PULSE_RANGE: u16 = 4_000;
const SECOND_PULSE_BASE: u16 = 200;
const TIMED_HISS_SAMPLES: u16 = 2_400;
const CONTINUOUS_HISS_SAMPLES: u16 = 24_000;
const DESCENDING_HISS_SAMPLES: u16 = 30_000;
const RISE_START_FREQUENCY: u16 = 1_000;
const RISE_END_FREQUENCY: u16 = 14_000;
const RISE_FREQUENCY_STEP: u16 = 2_000;
const RISE_SECOND_TONE_OFFSET: u16 = 1_000;
const ALTERNATING_LOW_FREQUENCY: u16 = 20;
const ALTERNATING_HIGH_FREQUENCY: u16 = 50;
const ALTERNATING_DELAY_MS: u16 = 50;
const ALTERNATING_REPETITIONS: u16 = 3;
const RISE_TONE_DELAY_MS: u16 = 2;
const RISE_TONE_REPETITIONS: u16 = 10;
const COMPLEX_FIRST_LOW: u16 = 2_000;
const COMPLEX_FIRST_HIGH: u16 = 5_000;
const COMPLEX_FIRST_DELAY_MS: u16 = 50;
const COMPLEX_FIRST_REPETITIONS: u16 = 2;
const COMPLEX_SECOND_LOW: u16 = 6_000;
const COMPLEX_SECOND_HIGH: u16 = 9_000;
const COMPLEX_SECOND_REPETITIONS: u16 = 4;
const COMPLEX_SWEEP_END: u16 = 7_000;
const COMPLEX_SWEEP_DELAY_MS: u16 = 5;
const COMPLEX_SWEEP_STEP: u16 = 40;
const DOUBLE_SWEEP_FIRST_START: u16 = 500;
const DOUBLE_SWEEP_FIRST_END: u16 = 1_000;
const DOUBLE_SWEEP_FIRST_DELAY_MS: u16 = 10;
const DOUBLE_SWEEP_FIRST_STEP: u16 = 100;
const DOUBLE_SWEEP_SECOND_END: u16 = 1_200;
const DOUBLE_SWEEP_SECOND_DELAY_MS: u16 = 20;
const DOUBLE_SWEEP_SECOND_STEP: u16 = 50;
const PAIR_DESCENT_HIGH_LOW: u16 = 9_500;
const PAIR_DESCENT_HIGH_HIGH: u16 = 10_000;
const PAIR_DESCENT_LOW_LOW: u16 = 9_000;
const PAIR_DESCENT_DELAY_MS: u16 = 10;
const PAIR_DESCENT_REPETITIONS: u16 = 35;
const TRIPLE_SWEEP_START: u16 = 60;
const TRIPLE_SWEEP_FIRST_END: u16 = 100;
const TRIPLE_SWEEP_SECOND_END: u16 = 200;
const TRIPLE_SWEEP_THIRD_END: u16 = 300;
const TRIPLE_SWEEP_DELAY_MS: u16 = 10;
const TRIPLE_SWEEP_STEP: u16 = 10;
const PATTERN_C_BASE: u16 = 130;
const PATTERN_F_BASE: u16 = 174;
const PATTERN_A_BASE: u16 = 220;

fn random_mod(backend: &mut impl DisplayBackend, range: u16) -> u16 {
    backend.random_u16() % range
}

fn set_random_tone(backend: &mut impl DisplayBackend, base_hz: u16, range_hz: u16) {
    let frequency_hz = random_mod(backend, range_hz) + base_hz;
    backend.set_tone(frequency_hz);
}

fn play_burst(state: &DisplayState, backend: &mut impl DisplayBackend, burst: NoiseBurst) {
    play_random_noise(
        state,
        backend,
        burst.base_hz,
        burst.width_hz,
        burst.duration,
    );
}

fn play_random_crackle(state: &DisplayState, backend: &mut impl DisplayBackend, duration: u32) {
    let base = random_mod(backend, RANDOM_CRACKLE_RANGE) + RANDOM_CRACKLE_BASE;
    play_random_noise(state, backend, base, LONG_CRACKLE_WIDTH, duration);
}

/// Random speaker noise: duration/divisor samples drawn uniformly from
/// [base - width/2, base - width/2 + width), then silence.  The divisor
/// is the machine-speed class from the boot calibration.
/// C: `display.c::play_random_noise`.
// @c-function play_random_noise
pub fn play_random_noise(
    state: &DisplayState,
    backend: &mut impl DisplayBackend,
    base_hz: u16,
    width_hz: u16,
    duration: u32,
) {
    let sample_count = duration / u32::from(state.machine_pace.divisor());
    for _ in 0..sample_count {
        let frequency = random_mod(backend, width_hz)
            .wrapping_add(base_hz)
            .wrapping_sub(width_hz >> 1);
        backend.set_tone(frequency);
    }
    backend.silence();
}

/// Sweep the speaker from one frequency toward another in fixed steps.
/// C: `display.c::play_tone_sweep`.
// @c-function play_tone_sweep
pub fn play_tone_sweep(
    backend: &mut impl DisplayBackend,
    mut frequency_hz: u16,
    end_hz: u16,
    duration_ms: u16,
    step_hz: u16,
) {
    assert!(step_hz != 0, "a tone sweep must advance");
    while frequency_hz < end_hz {
        backend.set_tone(frequency_hz);
        backend.delay_ms(duration_ms);
        frequency_hz = frequency_hz.wrapping_add(step_hz);
    }
    backend.silence();
}

/// Alternate two speaker tones a fixed number of times.
/// C: `display.c::play_alternating_tones`.
// @c-function play_alternating_tones
pub fn play_alternating_tones(
    backend: &mut impl DisplayBackend,
    first_frequency_hz: u16,
    second_frequency_hz: u16,
    duration_ms: u16,
    repeats: u16,
) {
    for _ in 0..repeats {
        backend.set_tone(first_frequency_hz);
        backend.delay_ms(duration_ms);
        backend.set_tone(second_frequency_hz);
        backend.delay_ms(duration_ms);
    }
    backend.silence();
}

fn play_descending_burst(state: &DisplayState, backend: &mut impl DisplayBackend) {
    play_burst(state, backend, DESCENT_HIGH);
    play_burst(state, backend, DESCENT_MIDDLE);
    play_burst(state, backend, DESCENT_LOW);
}

fn play_pattern_tone_group(
    state: &DisplayState,
    backend: &mut impl DisplayBackend,
    tail_base_hz: u16,
    tail_duration: u32,
    tail_repeats: u8,
) {
    play_random_noise(
        state,
        backend,
        PATTERN_C_BASE,
        PATTERN_WIDTH,
        PATTERN_OPENING_DURATION,
    );
    backend.silence();
    backend.delay_ms(PULSE_PAUSE_MS);
    play_random_noise(
        state,
        backend,
        PATTERN_F_BASE,
        PATTERN_WIDTH,
        PATTERN_DURATION,
    );
    for _ in 0..tail_repeats {
        play_random_noise(state, backend, tail_base_hz, PATTERN_WIDTH, tail_duration);
    }
}

/// Play PC-speaker effect 0..20, each built from random-noise bursts
/// (play_random_noise), tone sweeps, and alternating tones.  Effects
/// 11, 12, and 14 divide their length by the machine-speed class;
/// 18 and 20 poll the keyboard so a keypress cuts them short.
/// C: `display.c::play_sound_effect`.
// @c-function play_sound_effect
pub fn play_sound_effect(
    state: &DisplayState,
    backend: &mut impl DisplayBackend,
    effect: SoundEffect,
) {
    if !state.sound_enabled || !backend.audio_available() {
        return;
    }

    match effect {
        SoundEffect::BurstDescending => {
            play_descending_burst(state, backend);
            backend.delay_ms(DESCENDING_PAUSE_MS);
            play_descending_burst(state, backend);
        }
        SoundEffect::CrashLayered => {
            for _ in 0..LAYERED_CRASH_REPETITIONS {
                play_random_crackle(state, backend, CRACKLE.duration);
                play_burst(state, backend, CRASH_HIGH);
                play_burst(state, backend, CRASH_MIDDLE);
            }
            play_burst(state, backend, CRASH_TAIL);
        }
        SoundEffect::CrackleShort => {
            for _ in 0..SHORT_CRACKLE_REPETITIONS {
                play_burst(state, backend, CRACKLE);
                play_random_crackle(state, backend, LONG_CRACKLE_DURATION);
            }
        }
        SoundEffect::CrashRepeated => {
            for _ in 0..REPEATED_CRASH_REPETITIONS {
                play_random_crackle(state, backend, CRACKLE.duration);
                play_burst(state, backend, CRASH_HIGH);
                play_burst(state, backend, CRASH_MIDDLE);
            }
        }
        SoundEffect::HissHighRandom => {
            for _ in 0..HIGH_HISS_SAMPLES {
                set_random_tone(backend, HIGH_HISS_BASE, HIGH_HISS_RANGE);
                backend.delay_ms(ONE_TICK_MS);
            }
        }
        SoundEffect::AlternatingNoise => {
            play_burst(state, backend, ALTERNATING_NOISE);
            play_alternating_tones(
                backend,
                ALTERNATING_LOW_FREQUENCY,
                ALTERNATING_HIGH_FREQUENCY,
                ALTERNATING_DELAY_MS,
                ALTERNATING_REPETITIONS,
            );
        }
        SoundEffect::AlternatingRise => {
            for first_hz in
                (RISE_START_FREQUENCY..RISE_END_FREQUENCY).step_by(usize::from(RISE_FREQUENCY_STEP))
            {
                play_alternating_tones(
                    backend,
                    first_hz,
                    first_hz + RISE_SECOND_TONE_OFFSET,
                    RISE_TONE_DELAY_MS,
                    RISE_TONE_REPETITIONS,
                );
            }
        }
        SoundEffect::RisingComplex => {
            play_alternating_tones(
                backend,
                COMPLEX_FIRST_LOW,
                COMPLEX_FIRST_HIGH,
                COMPLEX_FIRST_DELAY_MS,
                COMPLEX_FIRST_REPETITIONS,
            );
            play_alternating_tones(
                backend,
                COMPLEX_SECOND_LOW,
                COMPLEX_SECOND_HIGH,
                COMPLEX_FIRST_DELAY_MS,
                COMPLEX_SECOND_REPETITIONS,
            );
            play_tone_sweep(
                backend,
                COMPLEX_SECOND_LOW,
                COMPLEX_SWEEP_END,
                COMPLEX_SWEEP_DELAY_MS,
                COMPLEX_SWEEP_STEP,
            );
            play_burst(state, backend, COMPLEX_NOISE);
        }
        SoundEffect::SweepDouble => {
            play_tone_sweep(
                backend,
                DOUBLE_SWEEP_FIRST_START,
                DOUBLE_SWEEP_FIRST_END,
                DOUBLE_SWEEP_FIRST_DELAY_MS,
                DOUBLE_SWEEP_FIRST_STEP,
            );
            play_tone_sweep(
                backend,
                DOUBLE_SWEEP_FIRST_END,
                DOUBLE_SWEEP_SECOND_END,
                DOUBLE_SWEEP_SECOND_DELAY_MS,
                DOUBLE_SWEEP_SECOND_STEP,
            );
        }
        SoundEffect::PulsesRandom => {
            play_descending_burst(state, backend);
            backend.delay_ms(PULSE_PAUSE_MS);
            for _ in 0..RANDOM_PULSE_SAMPLES {
                set_random_tone(backend, FIRST_PULSE_BASE, FIRST_PULSE_RANGE);
                backend.delay_ms(ONE_TICK_MS);
            }
            backend.silence();
            backend.delay_ms(SHORT_PULSE_PAUSE_MS);
            for _ in 0..RANDOM_PULSE_SAMPLES {
                set_random_tone(backend, SECOND_PULSE_BASE, SECOND_PULSE_RANGE);
                backend.delay_ms(ONE_TICK_MS);
            }
        }
        SoundEffect::NoiseLong => play_burst(state, backend, LONG_NOISE),
        SoundEffect::HissTimed => {
            for _ in 0..TIMED_HISS_SAMPLES / state.machine_pace.divisor() {
                set_random_tone(backend, WIDE_HISS_BASE, WIDE_HISS_RANGE);
                backend.delay_ms(ONE_TICK_MS);
            }
        }
        SoundEffect::HissContinuous => {
            for _ in 0..CONTINUOUS_HISS_SAMPLES / state.machine_pace.divisor() {
                set_random_tone(backend, WIDE_HISS_BASE, WIDE_HISS_RANGE);
            }
        }
        SoundEffect::PairsDescending => {
            play_alternating_tones(
                backend,
                PAIR_DESCENT_HIGH_LOW,
                PAIR_DESCENT_HIGH_HIGH,
                PAIR_DESCENT_DELAY_MS,
                PAIR_DESCENT_REPETITIONS,
            );
            play_alternating_tones(
                backend,
                PAIR_DESCENT_LOW_LOW,
                PAIR_DESCENT_HIGH_LOW,
                PAIR_DESCENT_DELAY_MS,
                PAIR_DESCENT_REPETITIONS,
            );
        }
        SoundEffect::CrackleDescending => {
            for burst in [DESCENT_HIGH, DESCENT_MIDDLE, DESCENT_LOW, DESCENT_LOW] {
                play_burst(state, backend, burst);
                backend.delay_ms(DESCENDING_PAUSE_MS);
            }
            for _ in 0..LONG_CRACKLE_REPETITIONS {
                play_burst(state, backend, CRACKLE);
                play_random_crackle(state, backend, LONG_CRACKLE_DURATION);
            }
            for _ in 0..DESCENDING_HISS_SAMPLES / state.machine_pace.divisor() {
                set_random_tone(backend, WIDE_HISS_BASE, WIDE_HISS_RANGE);
            }
            play_burst(state, backend, DESCENDING_CRASH);
        }
        SoundEffect::CrackleRising => {
            for _ in 0..RISING_CRACKLE_REPETITIONS {
                play_burst(state, backend, CRACKLE);
                play_random_crackle(state, backend, LONG_CRACKLE_DURATION);
            }
            for first_hz in
                (RISE_START_FREQUENCY..RISE_END_FREQUENCY).step_by(usize::from(RISE_FREQUENCY_STEP))
            {
                play_alternating_tones(
                    backend,
                    first_hz,
                    first_hz + RISE_SECOND_TONE_OFFSET,
                    RISE_TONE_DELAY_MS,
                    RISE_TONE_REPETITIONS,
                );
            }
        }
        SoundEffect::SweepsThree => {
            play_tone_sweep(
                backend,
                TRIPLE_SWEEP_START,
                TRIPLE_SWEEP_FIRST_END,
                TRIPLE_SWEEP_DELAY_MS,
                TRIPLE_SWEEP_STEP,
            );
            backend.delay_ms(SHORT_PULSE_PAUSE_MS);
            play_tone_sweep(
                backend,
                TRIPLE_SWEEP_START,
                TRIPLE_SWEEP_SECOND_END,
                TRIPLE_SWEEP_DELAY_MS,
                TRIPLE_SWEEP_STEP,
            );
            backend.delay_ms(SHORT_PULSE_PAUSE_MS);
            play_tone_sweep(
                backend,
                TRIPLE_SWEEP_START,
                TRIPLE_SWEEP_THIRD_END,
                TRIPLE_SWEEP_DELAY_MS,
                TRIPLE_SWEEP_STEP,
            );
        }
        SoundEffect::PulsesThree => {
            play_burst(state, backend, TRIPLE_PULSE);
            backend.silence();
            backend.delay_ms(TRIPLE_PULSE_PAUSE_MS);
            play_burst(state, backend, TRIPLE_PULSE);
            backend.silence();
            backend.delay_ms(TRIPLE_PULSE_PAUSE_MS);
            play_burst(state, backend, TRIPLE_PULSE);
        }
        SoundEffect::PatternNoise => {
            play_burst(state, backend, PATTERN_LOW_OPENING);
            play_burst(state, backend, PATTERN_MIDDLE_OPENING);
            for _ in 0..PATTERN_SECTION_REPEATS {
                play_burst(state, backend, PATTERN_LOW);
            }
            if !backend.key_ready() {
                for _ in 0..PATTERN_SECTION_REPEATS {
                    play_burst(state, backend, PATTERN_MIDDLE);
                }
                if !backend.key_ready() {
                    for _ in 0..PATTERN_SECTION_REPEATS {
                        play_burst(state, backend, PATTERN_LOW);
                    }
                }
            }
        }
        SoundEffect::PairsRepeated => {
            for _ in 0..REPEATED_PAIR_COUNT {
                play_burst(state, backend, PAIR_FIRST);
                play_burst(state, backend, PAIR_SECOND);
            }
        }
        SoundEffect::PatternTones => {
            play_pattern_tone_group(
                state,
                backend,
                PATTERN_F_BASE,
                PATTERN_LONG_DURATION,
                PATTERN_SECTION_REPEATS,
            );
            if !backend.key_ready() {
                play_pattern_tone_group(
                    state,
                    backend,
                    PATTERN_A_BASE,
                    PATTERN_LONG_DURATION,
                    PATTERN_SECTION_REPEATS,
                );
                if !backend.key_ready() {
                    play_pattern_tone_group(
                        state,
                        backend,
                        PATTERN_A_BASE,
                        PATTERN_MIDDLE_DURATION,
                        PATTERN_MIDDLE_REPEATS,
                    );
                    if !backend.key_ready() {
                        play_pattern_tone_group(
                            state,
                            backend,
                            PATTERN_A_BASE,
                            PATTERN_MIDDLE_DURATION,
                            PATTERN_MIDDLE_REPEATS,
                        );
                        if !backend.key_ready() {
                            play_pattern_tone_group(
                                state,
                                backend,
                                PATTERN_A_BASE,
                                PATTERN_LONG_DURATION,
                                PATTERN_SECTION_REPEATS,
                            );
                        }
                    }
                }
            }
        }
    }
    backend.silence();
}

#[cfg(test)]
mod tests {
    use std::collections::{HashMap, VecDeque};

    use super::*;

    #[derive(Clone, Debug, Eq, PartialEq)]
    enum AudioEvent {
        Tone(u16),
        Silence,
        Delay(u16),
    }

    #[derive(Default)]
    struct TestBackend {
        adapter: GraphicsAdapter,
        audio_available: bool,
        keys: VecDeque<KeyCode>,
        random_values: VecDeque<u16>,
        messages: Vec<String>,
        echoed: Vec<u8>,
        resources: HashMap<String, Vec<u8>>,
        pictures: Vec<(Vec<u8>, PixelPoint, PictureStyle)>,
        bgi_images: Vec<(PixelPoint, Vec<u8>)>,
        pixels: Vec<(PixelPoint, u8)>,
        text: Vec<(u8, Option<PixelPoint>, String)>,
        rectangles: Vec<(PixelRect, u8)>,
        audio: Vec<AudioEvent>,
        mode: GraphicsMode,
        pen: PixelPoint,
        viewport: PixelRect,
    }

    impl MessageSink for TestBackend {
        fn write_message_line(&mut self, text: &str) {
            self.messages.push(text.to_owned());
        }
    }

    impl KeyInput for TestBackend {
        fn read_key_code(&mut self) -> KeyCode {
            self.keys.pop_front().expect("test key queue exhausted")
        }
    }

    impl DisplayBackend for TestBackend {
        fn calibration_ticks(&mut self, _spins_per_pass: u32, _passes: u8) -> u16 {
            1
        }

        fn audio_available(&self) -> bool {
            self.audio_available
        }

        fn graphics_adapter(&self) -> GraphicsAdapter {
            self.adapter
        }

        fn set_graphics_mode(&mut self, mode: GraphicsMode) {
            self.mode = mode;
        }

        fn clear_screen(&mut self) {}

        fn clear_message_area(&mut self) {}

        fn configure_text(&mut self, _horizontal_scale: (i16, i16), _vertical_scale: (i16, i16)) {}

        fn text_size(&self, text: &str) -> (i16, i16) {
            (text.len() as i16 * 8, 8)
        }

        fn image_byte_size(&self, bounds: PixelRect) -> usize {
            usize::try_from(bounds.width() * bounds.height()).unwrap_or(0)
        }

        fn capture_image(&mut self, bounds: PixelRect) -> Vec<u8> {
            vec![0; self.image_byte_size(bounds)]
        }

        fn read_resource(&mut self, name: &str) -> Option<Vec<u8>> {
            self.resources.get(name).cloned()
        }

        fn blit_bgi_image(&mut self, position: PixelPoint, bytes: &[u8]) {
            self.bgi_images.push((position, bytes.to_vec()));
        }

        fn blit_picture(&mut self, picture: PictureBlit<'_>) {
            self.pictures
                .push((picture.bytes.to_vec(), picture.position, picture.style));
        }

        fn draw_text(&mut self, colour: u8, text: &str) {
            self.text.push((colour, None, text.to_owned()));
        }

        fn draw_text_at(&mut self, colour: u8, position: PixelPoint, text: &str) {
            self.text.push((colour, Some(position), text.to_owned()));
        }

        fn pen_position(&self) -> PixelPoint {
            self.pen
        }

        fn move_pen(&mut self, position: PixelPoint) {
            self.pen = position;
        }

        fn put_pixel(&mut self, position: PixelPoint, colour: u8) {
            self.pixels.push((position, colour));
        }

        fn current_viewport(&self) -> PixelRect {
            self.viewport
        }

        fn draw_rectangle(&mut self, bounds: PixelRect, colour: u8) {
            self.rectangles.push((bounds, colour));
        }

        fn key_ready(&mut self) -> bool {
            !self.keys.is_empty()
        }

        fn echo_key(&mut self, key: u8) {
            self.echoed.push(key);
        }

        fn random_u16(&mut self) -> u16 {
            self.random_values.pop_front().unwrap_or(0)
        }

        fn set_tone(&mut self, frequency_hz: u16) {
            self.audio.push(AudioEvent::Tone(frequency_hz));
        }

        fn silence(&mut self) {
            self.audio.push(AudioEvent::Silence);
        }

        fn delay_ms(&mut self, duration_ms: u16) {
            self.audio.push(AudioEvent::Delay(duration_ms));
        }
    }

    impl OptionsBackend for TestBackend {
        fn clear_options_message_area(&mut self) {
            DisplayBackend::clear_message_area(self);
        }

        fn echo_options_key(&mut self, key: u8) {
            DisplayBackend::echo_key(self, key);
        }
    }

    #[test]
    fn calibration_ticks_map_to_the_recovered_pace_classes() {
        assert_eq!(pace_class(25), MachinePace::Slowest);
        assert_eq!(pace_class(16), MachinePace::Slow);
        assert_eq!(pace_class(12), MachinePace::Medium);
        assert_eq!(pace_class(7), MachinePace::Fast);
        assert_eq!(pace_class(3), MachinePace::Faster);
        assert_eq!(pace_class(2), MachinePace::Fastest);
    }

    #[test]
    fn options_follow_the_original_prompt_and_rate_flow() {
        let mut state = DisplayState::default();
        let mut game = GameState::default();
        let mut backend = TestBackend {
            keys: VecDeque::from([
                u16::from(b'y'),
                u16::from(b'y'),
                GameKey::Up.code(),
                GameKey::Down.code(),
                GameKey::Escape.code(),
                u16::from(b'y'),
                GameKey::Up.code(),
                GameKey::Escape.code(),
                u16::from(b'y'),
                u16::from(b'y'),
                u16::from(b'y'),
            ]),
            ..TestBackend::default()
        };

        open_options_menu(&mut state, &mut game, &mut backend);

        assert!(state.scroll_early);
        assert_eq!(state.flash_rate, 2_000);
        assert_eq!(state.dwell_rate, 3_000);
        assert!(game.prompt_for_spell_level);
        assert!(!state.sound_enabled);
        assert!(!state.pictures_enabled);
        assert_eq!(backend.echoed, [b'y', b'y']);
        assert_eq!(backend.messages.last().unwrap(), "option set done");
    }

    #[test]
    fn reaction_resources_use_the_semantic_video_extension_and_style() {
        let state = DisplayState::default();
        let mut backend = TestBackend {
            adapter: GraphicsAdapter::VgaStandard,
            resources: HashMap::from([("ill0.ega".to_owned(), vec![1, 2, 3])]),
            ..TestBackend::default()
        };

        assert!(load_reaction_resource(
            &state,
            &mut backend,
            "ill0",
            PixelPoint::new(215, 20),
            PictureStyle::FullPalette,
        ));
        assert_eq!(
            backend.pictures,
            [(
                vec![1, 2, 3],
                PixelPoint::new(215, 20),
                PictureStyle::FullPalette
            )]
        );
    }

    #[test]
    fn vga_title_uses_the_full_majik_logo_resource() {
        let state = DisplayState::default();
        let mut backend = TestBackend {
            adapter: GraphicsAdapter::VgaStandard,
            viewport: PixelRect::new(0, 0, 639, 479),
            resources: HashMap::from([
                ("drag1.ega".to_owned(), vec![1]),
                ("drag2.ega".to_owned(), vec![2]),
                ("majlogo.ega".to_owned(), vec![3]),
                ("mlogocga.ega".to_owned(), vec![4]),
            ]),
            ..TestBackend::default()
        };

        show_splash_art(&state, &mut backend, SplashPicture::Title);

        assert_eq!(
            backend.pictures,
            [
                (vec![1], PLANAR_DRAGON_LEFT, PictureStyle::PlanarDragon),
                (vec![2], PLANAR_DRAGON_RIGHT, PictureStyle::PlanarDragon),
                (vec![3], PLANAR_VGA_LOGO, PictureStyle::FullPalette),
            ]
        );
        assert!(!backend.rectangles.is_empty());
    }

    #[test]
    fn packed_glyph_rows_decode_bits_to_semantic_pixels() {
        let mut state = DisplayState::default();
        let glyph_kind = usize::from(GRAPHICS_CHARACTER_MAP[usize::from(b'@')]);
        state.packed_glyphs[glyph_kind][0] = PackedBitmap {
            width: 9,
            height: 2,
            bits: vec![128, 128, 64, 0],
        };
        let mut backend = TestBackend::default();

        draw_packed_glyph(&state, &mut backend, PixelPoint::new(10, 20), b'@');

        assert_eq!(
            backend.pixels,
            [
                (PixelPoint::new(10, 20), 15),
                (PixelPoint::new(18, 20), 15),
                (PixelPoint::new(11, 21), 15),
            ]
        );
    }

    #[test]
    fn tone_primitives_preserve_frequency_delay_order() {
        let mut backend = TestBackend::default();
        play_tone_sweep(&mut backend, 60, 90, 10, 10);
        assert_eq!(
            backend.audio,
            [
                AudioEvent::Tone(60),
                AudioEvent::Delay(10),
                AudioEvent::Tone(70),
                AudioEvent::Delay(10),
                AudioEvent::Tone(80),
                AudioEvent::Delay(10),
                AudioEvent::Silence,
            ]
        );

        backend.audio.clear();
        play_alternating_tones(&mut backend, 20, 50, 3, 2);
        assert_eq!(
            backend.audio,
            [
                AudioEvent::Tone(20),
                AudioEvent::Delay(3),
                AudioEvent::Tone(50),
                AudioEvent::Delay(3),
                AudioEvent::Tone(20),
                AudioEvent::Delay(3),
                AudioEvent::Tone(50),
                AudioEvent::Delay(3),
                AudioEvent::Silence,
            ]
        );
    }

    #[test]
    fn random_noise_keeps_turbo_unsigned_frequency_wrapping() {
        let state = DisplayState {
            machine_pace: MachinePace::Faster,
            ..DisplayState::default()
        };
        let mut backend = TestBackend {
            random_values: VecDeque::from([0, 1]),
            ..TestBackend::default()
        };

        play_random_noise(&state, &mut backend, 21, 31_000, 4);

        assert_eq!(
            backend.audio,
            [
                AudioEvent::Tone(50_057),
                AudioEvent::Tone(50_058),
                AudioEvent::Silence,
            ]
        );
    }
}
