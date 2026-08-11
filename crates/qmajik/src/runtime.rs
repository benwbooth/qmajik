//! Composition of the translated game units with the native SDL backend.
//!
//! Gameplay remains in the file-for-file modules beside this one. This type
//! owns the former translation-unit globals and routes every recovered
//! cross-unit call to its semantic Rust implementation.

pub(crate) mod dispatch;

use std::cmp::Reverse;
use std::collections::{BinaryHeap, VecDeque};
use std::path::PathBuf;
use std::time::{Duration, Instant, SystemTime, UNIX_EPOCH};

use crate::actorsys::{self, ActorGameServices};
use crate::cellrm::{ActorDisplayStyle, CellGameServices, RenderedGlyph};
use crate::commands::{self, CommandGameServices, CommandState};
use crate::deitysys::{DeityGameServices, DeityState};
use crate::display::{self, DisplayBackend, DisplayState, DosColour, PixelPoint, PixelRect};
use crate::effacts::{EffectActionGameServices, EffectActionState};
use crate::fightall::{self, FightGameServices};
use crate::gameinit::{
    self, EffectContext, GameInitServices, GameInitState, PlayerCommand, PlayerPointerAction,
    ViewportCell,
};
use crate::itemall::ItemGameServices;
use crate::itemcmd::{
    self, ItemCommandGameServices, ItemCommandState, MapTargetPointerAction, ObjectMenuPageEntry,
};
use crate::mapall::{MapGameServices, MapState};
use crate::menuall::{self, MenuGameServices, MenuTarget, RenderedMenuEntry};
use crate::model::{
    Actor, ActorAttribute, ActorStateFlags, Dice, Difficulty, Direction, EffectRecord, EffectTag,
    EventCallback, EventRecord, GameInt, GameState, GameWord, Id, Item, ItemClass,
    ItemDescriptorFlags, ItemFlags, MapCell, Position, TerrainKind,
};
use crate::navall::{NavigationEffectTarget, NavigationGameServices};
use crate::parley::ParleyGameServices;
use crate::platform::{
    GameKey, KeyCode, KeyInput, MessageSink, RandomSource, SoundEffect, SoundSink,
};
use crate::poolmem::{allocate_pool_record, free_record_chain, PoolGameServices, PoolState};
use crate::savegame::{self, SaveGame};
use crate::statall::{self, StatGameServices, StatState};
use crate::statview::{MonsterStatusScreen, StatViewGameServices};
use crate::typeall::ActionTarget;
use crate::worldsys::{self, WorldGameServices};

use crate::backend::{spin_delay_milliseconds, NativeBackend, NativeViewInput, PointerButton};
use crate::catalog_symbols::{EffectKindId, EffectTagId};
use crate::host::{MapPointerAnchor, MapPresentation, FIXED_PRESENTATION_SCALE};
use dispatch::DefinitionHandler;
use sdl2::rect::Rect;

/// Compact context-menu geometry in unscaled framebuffer pixels.
const POINTER_MENU_WIDTH: i16 = 144;
const POINTER_MENU_PADDING: i16 = 4;
const POINTER_MENU_ROW_HEIGHT: i16 = 12;
const POINTER_MENU_BORDER_INSET: i16 = 1;
const POINTER_MENU_TEXT_TOP_INSET: i16 = 2;
/// Space between the hovered map cell and its floating inspection tooltip.
const POINTER_TOOLTIP_GAP: i16 = 2;
/// Empty pixels between the tooltip frame and its text.
const POINTER_TOOLTIP_PADDING: i16 = 3;
/// Keep a tooltip from obscuring most of the dungeon viewport.
const POINTER_TOOLTIP_MAX_COLUMNS: usize = 44;
const POINTER_TOOLTIP_MAX_ROWS: usize = 10;
const POINTER_TOOLTIP_MORE_TEXT: &str = "...more details";
/// Require an intentional hover before covering the map with inspection text.
const POINTER_TOOLTIP_DELAY: Duration = Duration::from_millis(1_000);
const ADJACENT_CELL_DISTANCE: u8 = 1;
const POINTER_DELAY_SLICE_MILLISECONDS: u16 = 4;
const PATH_GRID_AXIS: usize = u8::MAX as usize + 1;
const ORTHOGONAL_PATH_COST: u16 = 10;
const DIAGONAL_PATH_COST: u16 = 14;

/// Space retained beside and below a dynamically sized map for the recovered
/// status and five-line message panels.
const NATIVE_STATUS_PANEL_WIDTH: u32 = 140;
const NATIVE_MESSAGE_PANEL_HEIGHT: u32 = 140;
/// One minimap pixel represents one semantic dungeon square. The complete
/// 100-by-50 level therefore fits beneath the sidebar statistics at fixed 2x
/// UI scale without reducing the recovered text size.
const NATIVE_MINIMAP_WIDTH: usize = gameinit::MAP_ROWS;
const NATIVE_MINIMAP_HEIGHT: usize = gameinit::MAP_COLUMNS;
const NATIVE_MINIMAP_TOP_GAP: i16 = 4;
const NATIVE_MINIMAP_FIRST_STATUS_ROW: i16 = 8;
const MINIMUM_NATIVE_VIEW_ROWS: u8 = 8;
const MINIMUM_NATIVE_VIEW_COLUMNS: u8 = 4;
/// Map zoom is independent of the fixed 2x text and panel presentation.
const MINIMUM_NATIVE_MAP_ZOOM: f32 = 1.0;
const INITIAL_NATIVE_MAP_ZOOM: f32 = 2.0;
const MAXIMUM_NATIVE_MAP_ZOOM: f32 = 4.0;
/// A narrow magnetic band makes the native default scale easy to recover
/// without turning continuous trackpad zoom into coarse fixed steps.
const NATIVE_MAP_ZOOM_SNAP_RADIUS: f32 = 0.03;
/// Suppress framebuffer-backed hover decoration while a wheel or pinch
/// gesture is still arriving. The camera remains GPU-only throughout the
/// burst, then hover hit-testing resumes almost immediately after it settles.
const CAMERA_HOVER_SETTLE_DELAY: Duration = Duration::from_millis(75);

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Cell-quantized gameplay surface selected from window size and camera zoom.
struct NativeGameplayGeometry {
    logical_width: u32,
    logical_height: u32,
    frame_width: u32,
    frame_height: u32,
    /// Semantic cells rendered into the overdraw layer. The last cell on
    /// each axis is available to a sub-cell crop and is not always visible.
    view_rows: u8,
    view_columns: u8,
    /// Stable native world-atlas capacity. Every dungeon cell has one fixed
    /// source location, so camera motion never reshuffles framebuffer pixels.
    surface_rows: u8,
    surface_columns: u8,
    /// Number of source map pixels shown before map-only magnification.
    source_map_width: u32,
    source_map_height: u32,
    /// Fixed logical screen rectangle occupied by the magnified map.
    destination_map_width: u32,
    destination_map_height: u32,
    /// Source locations of UI regions relocated by the compositor.
    status_source_x: u32,
    message_source_y: u32,
}

impl NativeGameplayGeometry {
    /// Logical right edge shared by the map, fixed status strip, and message
    /// panel. It equals the window width until the finite map is fully visible
    /// and then stops growing, leaving surplus window pixels genuinely empty.
    fn content_width(self, map_left: u32) -> u32 {
        map_left
            .saturating_add(self.destination_map_width)
            .saturating_add(NATIVE_STATUS_PANEL_WIDTH)
            .min(self.logical_width)
    }
}

fn native_gameplay_geometry(
    desired_width: u32,
    desired_height: u32,
    cell_width: i16,
    cell_height: i16,
    map_zoom: f32,
) -> NativeGameplayGeometry {
    let cell_width = u32::try_from(cell_width.max(1)).unwrap_or(1);
    let cell_height = u32::try_from(cell_height.max(1)).unwrap_or(1);
    let map_zoom = map_zoom.clamp(MINIMUM_NATIVE_MAP_ZOOM, MAXIMUM_NATIVE_MAP_ZOOM);
    let available_map_width = desired_width
        .saturating_sub(NATIVE_STATUS_PANEL_WIDTH + cell_width)
        .max(u32::from(MINIMUM_NATIVE_VIEW_ROWS) * cell_width);
    let available_map_height = desired_height
        .saturating_sub(NATIVE_MESSAGE_PANEL_HEIGHT + cell_height)
        .max(u32::from(MINIMUM_NATIVE_VIEW_COLUMNS) * cell_height);
    // `destination_map_*` is measured in the fixed UI's logical coordinates,
    // while map zoom is the absolute number of physical output pixels per map
    // source pixel. Include the UI presentation scale here so 1x genuinely
    // means one output pixel per recovered map pixel rather than the old 2x
    // floor inherited from the text compositor.
    let source_map_width = ((available_map_width as f32 * FIXED_PRESENTATION_SCALE / map_zoom)
        .ceil() as u32)
        .clamp(cell_width, gameinit::MAP_ROWS as u32 * cell_width);
    let source_map_height = ((available_map_height as f32 * FIXED_PRESENTATION_SCALE / map_zoom)
        .ceil() as u32)
        .clamp(cell_height, gameinit::MAP_COLUMNS as u32 * cell_height);
    // Derive both output axes from the same absolute scale after clamping the
    // source to the finite world. Any surplus window area remains empty; the
    // dungeon is never stretched independently to fill it.
    let destination_map_width = ((source_map_width as f32 * map_zoom / FIXED_PRESENTATION_SCALE)
        .round() as u32)
        .min(available_map_width)
        .max(1);
    let destination_map_height = ((source_map_height as f32 * map_zoom / FIXED_PRESENTATION_SCALE)
        .round() as u32)
        .min(available_map_height)
        .max(1);
    let view_rows = source_map_width
        .div_ceil(cell_width)
        .saturating_add(1)
        .clamp(
            u32::from(MINIMUM_NATIVE_VIEW_ROWS),
            gameinit::MAP_ROWS as u32,
        ) as u8;
    let view_columns = source_map_height
        .div_ceil(cell_height)
        .saturating_add(1)
        .clamp(
            u32::from(MINIMUM_NATIVE_VIEW_COLUMNS),
            gameinit::MAP_COLUMNS as u32,
        ) as u8;
    let surface_rows = gameinit::MAP_ROWS as u8;
    let surface_columns = gameinit::MAP_COLUMNS as u8;
    let status_source_x = (u32::from(surface_rows) + 1) * cell_width;
    let message_source_y = (u32::from(surface_columns) + 1) * cell_height;
    NativeGameplayGeometry {
        logical_width: desired_width,
        logical_height: desired_height,
        frame_width: desired_width.max(status_source_x + NATIVE_STATUS_PANEL_WIDTH),
        frame_height: desired_height.max(message_source_y + NATIVE_MESSAGE_PANEL_HEIGHT),
        view_rows,
        view_columns,
        surface_rows,
        surface_columns,
        source_map_width,
        source_map_height,
        destination_map_width,
        destination_map_height,
        status_source_x,
        message_source_y,
    }
}

fn adjusted_map_zoom(current: f32, factor: f32) -> f32 {
    if !factor.is_finite() || factor <= 0.0 {
        current
    } else {
        let target = (current * factor).clamp(MINIMUM_NATIVE_MAP_ZOOM, MAXIMUM_NATIVE_MAP_ZOOM);
        let crosses_default = (current < INITIAL_NATIVE_MAP_ZOOM
            && target > INITIAL_NATIVE_MAP_ZOOM)
            || (current > INITIAL_NATIVE_MAP_ZOOM && target < INITIAL_NATIVE_MAP_ZOOM);
        let approaches_default = (target - INITIAL_NATIVE_MAP_ZOOM).abs()
            <= NATIVE_MAP_ZOOM_SNAP_RADIUS
            && (current - INITIAL_NATIVE_MAP_ZOOM).abs() > (target - INITIAL_NATIVE_MAP_ZOOM).abs();
        if crosses_default || approaches_default {
            INITIAL_NATIVE_MAP_ZOOM
        } else {
            target
        }
    }
}

/// Reposition a zoomed camera so the same world-atlas pixel remains beneath
/// the stationary cursor. Source and destination rectangles are both needed:
/// the finite map can stop filling a very large window at low magnification.
fn camera_origin_for_pointer_zoom(
    next: MapPresentation,
    anchor: MapPointerAnchor,
    map_atlas_origin: PixelPoint,
) -> Option<(f32, f32)> {
    let anchored_axis = |source: f32,
                         presentation: f32,
                         next_source_extent: u32,
                         next_destination_start: i32,
                         next_destination_extent: u32,
                         atlas_origin: i16| {
        let next_fraction =
            (presentation - next_destination_start as f32) / next_destination_extent.max(1) as f32;
        (0.0..=1.0).contains(&next_fraction).then(|| {
            source - next_fraction * next_source_extent.max(1) as f32 - f32::from(atlas_origin)
        })
    };

    Some((
        anchored_axis(
            anchor.source_x,
            anchor.presentation_x,
            next.map_source.width(),
            next.map_destination.x(),
            next.map_destination.width(),
            map_atlas_origin.x,
        )?,
        anchored_axis(
            anchor.source_y,
            anchor.presentation_y,
            next.map_source.height(),
            next.map_destination.y(),
            next.map_destination.height(),
            map_atlas_origin.y,
        )?,
    ))
}

/// Restore the fractional camera remainder omitted by the integer source
/// rectangle submitted to wgpu. Without this correction, every incremental
/// pinch resamples an already-rounded source and the subpixel errors can add
/// up to a visibly displaced cell over a long gesture.
fn continuous_pointer_zoom_anchor(
    mut anchor: MapPointerAnchor,
    camera_x: f32,
    camera_y: f32,
) -> MapPointerAnchor {
    anchor.source_x += camera_x - camera_x.floor();
    anchor.source_y += camera_y - camera_y.floor();
    anchor
}

/// Palette colour for one remembered minimap square. Unexplored cells remain
/// black and semantic actor/item lists are deliberately ignored, preventing
/// the native convenience view from revealing things the hero cannot see.
fn minimap_cell_colour(game: &GameState, position: Position) -> u8 {
    let cell = game.map.cell(position);
    if matches!(cell.screen.glyph, 0 | b' ') {
        DosColour::Black as u8
    } else if matches!(cell.terrain, TerrainKind::WALLED | TerrainKind::WALL) {
        DosColour::LightGray as u8
    } else {
        DosColour::Blue as u8
    }
}

/// Minimap-space rectangle occupied by the current continuous camera crop.
fn minimap_camera_rect(
    geometry: NativeGameplayGeometry,
    camera_x: f32,
    camera_y: f32,
    cell_width: f32,
    cell_height: f32,
) -> Rect {
    let left = (camera_x / cell_width).floor().max(0.0) as i32;
    let top = (camera_y / cell_height).floor().max(0.0) as i32;
    let right = ((camera_x + geometry.source_map_width as f32) / cell_width)
        .ceil()
        .clamp(1.0, NATIVE_MINIMAP_WIDTH as f32) as i32;
    let bottom = ((camera_y + geometry.source_map_height as f32) / cell_height)
        .ceil()
        .clamp(1.0, NATIVE_MINIMAP_HEIGHT as f32) as i32;
    Rect::new(
        left,
        top,
        u32::try_from((right - left).max(1)).unwrap_or(1),
        u32::try_from((bottom - top).max(1)).unwrap_or(1),
    )
}

/// Build the complete native minimap, including its camera outline and hero
/// marker, without modifying recovered map state.
fn native_minimap_pixels(
    game: &GameState,
    geometry: NativeGameplayGeometry,
    camera_x: f32,
    camera_y: f32,
    cell_width: f32,
    cell_height: f32,
) -> Vec<u8> {
    let mut pixels = vec![DosColour::Black as u8; NATIVE_MINIMAP_WIDTH * NATIVE_MINIMAP_HEIGHT];
    for column in 0..NATIVE_MINIMAP_HEIGHT {
        for row in 0..NATIVE_MINIMAP_WIDTH {
            pixels[column * NATIVE_MINIMAP_WIDTH + row] =
                minimap_cell_colour(game, Position::new(row as u8, column as u8));
        }
    }

    let viewport = minimap_camera_rect(geometry, camera_x, camera_y, cell_width, cell_height);
    let left = viewport.x().max(0) as usize;
    let top = viewport.y().max(0) as usize;
    let right = viewport.right().saturating_sub(1).max(0) as usize;
    let bottom = viewport.bottom().saturating_sub(1).max(0) as usize;
    for row in left..=right.min(NATIVE_MINIMAP_WIDTH - 1) {
        pixels[top.min(NATIVE_MINIMAP_HEIGHT - 1) * NATIVE_MINIMAP_WIDTH + row] =
            DosColour::BrightCyan as u8;
        pixels[bottom.min(NATIVE_MINIMAP_HEIGHT - 1) * NATIVE_MINIMAP_WIDTH + row] =
            DosColour::BrightCyan as u8;
    }
    for column in top..=bottom.min(NATIVE_MINIMAP_HEIGHT - 1) {
        pixels[column * NATIVE_MINIMAP_WIDTH + left.min(NATIVE_MINIMAP_WIDTH - 1)] =
            DosColour::BrightCyan as u8;
        pixels[column * NATIVE_MINIMAP_WIDTH + right.min(NATIVE_MINIMAP_WIDTH - 1)] =
            DosColour::BrightCyan as u8;
    }

    if let Some(hero) = game.hero {
        let position = game.actors.get(hero).position;
        pixels[usize::from(position.column) * NATIVE_MINIMAP_WIDTH + usize::from(position.row)] =
            DosColour::BrightGreen as u8;
    }
    pixels
}

/// Translate a source-atlas pixel inside the minimap into its one-to-one
/// dungeon coordinate. Right and bottom edges are exclusive, matching SDL's
/// rectangle convention and preventing a click beside the map from wrapping.
fn minimap_position_from_point(bounds: Rect, point: PixelPoint) -> Option<Position> {
    let x = i32::from(point.x);
    let y = i32::from(point.y);
    if x < bounds.x() || y < bounds.y() || x >= bounds.right() || y >= bounds.bottom() {
        return None;
    }
    Some(Position::new(
        u8::try_from(x - bounds.x()).ok()?,
        u8::try_from(y - bounds.y()).ok()?,
    ))
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Signed distance from the grabbed minimap pixel to the camera rectangle's
/// center. Retaining it prevents the view from snapping when an edge or corner
/// of the cyan rectangle is dragged.
struct MinimapDragOffset {
    row: i16,
    column: i16,
}

/// Capture the grab point only when the press starts on the cyan camera
/// rectangle. A press elsewhere keeps the established click-to-center action.
fn minimap_drag_offset(camera: Rect, pressed: Position) -> MinimapDragOffset {
    let row = i32::from(pressed.row);
    let column = i32::from(pressed.column);
    if row < camera.x() || column < camera.y() || row >= camera.right() || column >= camera.bottom()
    {
        return MinimapDragOffset::default();
    }
    MinimapDragOffset {
        row: i16::from(pressed.row) - (camera.x() + camera.width() as i32 / 2) as i16,
        column: i16::from(pressed.column) - (camera.y() + camera.height() as i32 / 2) as i16,
    }
}

/// Convert the current pointer pixel and retained grab offset into the map
/// square that should occupy the main camera's center.
fn minimap_drag_target(pointer: Position, offset: MinimapDragOffset) -> Position {
    Position::new(
        (i16::from(pointer.row) - offset.row).clamp(0, NATIVE_MINIMAP_WIDTH as i16 - 1) as u8,
        (i16::from(pointer.column) - offset.column).clamp(0, NATIVE_MINIMAP_HEIGHT as i16 - 1)
            as u8,
    )
}

/// Reduce a clicked map cell to the eight-way bearing expected by recovered
/// direction prompts. Distance is intentionally irrelevant.
fn direction_toward_pointer(actor: Position, target: Position) -> Option<Direction> {
    gameinit::direction_from_delta(
        GameInt::from(target.row) - GameInt::from(actor.row),
        GameInt::from(target.column) - GameInt::from(actor.column),
    )
}

// Exact recovered new-game menu positions. Native-only choices follow below
// the three DOS lines instead of collapsing their intentionally sparse rows.
const TITLE_MENU_HEADING_ROW: i16 = 1;
const TITLE_MENU_START_ROW: i16 = 3;
const TITLE_MENU_EXIT_ROW: i16 = 5;
const TITLE_MENU_DIFFICULTY_ROW: i16 = 7;
const TITLE_MENU_LOAD_ROW: i16 = 9;
const TITLE_MENU_NOTICE_ROW: i16 = 11;
const TITLE_MENU_PROMPT: &str = "Choose one > ";

/// Tooltips are useful only for explored cells containing more than ordinary
/// empty floor. The highlight remains available for every map cell so aiming
/// and clicking do not inherit the tooltip delay.
fn pointer_cell_can_show_tooltip(cell: &MapCell) -> bool {
    let is_empty_floor = cell.terrain == TerrainKind::FLOOR
        && cell.floor_items.is_none()
        && cell.actor.is_none()
        && cell.effects.is_none();
    cell.screen.glyph != b' ' && !is_empty_floor
}

fn pointer_tooltip_is_due(deadline: Option<Instant>, now: Instant) -> bool {
    deadline.is_some_and(|deadline| now >= deadline)
}

fn pointer_tooltip_deadline(moved_at: Option<Instant>, now: Instant) -> Instant {
    moved_at.filter(|moved_at| *moved_at <= now).unwrap_or(now) + POINTER_TOOLTIP_DELAY
}

fn path_index(position: Position) -> usize {
    usize::from(position.row) * PATH_GRID_AXIS + usize::from(position.column)
}

fn pointer_path_heuristic(position: Position, target: Position) -> u16 {
    let across = u16::from(position.row.abs_diff(target.row));
    let down = u16::from(position.column.abs_diff(target.column));
    let diagonal = across.min(down);
    let straight = across.max(down) - diagonal;
    diagonal * DIAGONAL_PATH_COST + straight * ORTHOGONAL_PATH_COST
}

/// Decide whether A* may enter a known cell. The destination may contain an
/// actor so clicking a visible monster can finish with the ordinary attack
/// step; intermediate actors and every recovered terrain/item blocker remain
/// obstacles.
fn pointer_path_cell_is_open(game: &GameState, position: Position, target: Position) -> bool {
    if !game.map.contains(position) || game.map.cell(position).screen.glyph == b' ' {
        return false;
    }
    let cell = game.map.cell(position);
    if position == target && cell.actor.is_some() {
        return !matches!(cell.terrain, TerrainKind::WALLED | TerrainKind::WALL);
    }
    crate::cellrm::cell_accepts_object(
        game,
        GameInt::from(position.row),
        GameInt::from(position.column),
    )
}

/// Find the shortest known route with an octile-distance A* search. A route
/// contains the origin followed by each destination cell, which lets the
/// caller verify progress after every recovered movement command.
fn find_pointer_path(
    game: &GameState,
    origin: Position,
    target: Position,
) -> Option<VecDeque<Position>> {
    if origin == target {
        return Some(VecDeque::from([origin]));
    }
    if !pointer_path_cell_is_open(game, target, target) {
        return None;
    }

    let node_count = PATH_GRID_AXIS * PATH_GRID_AXIS;
    let mut best_cost = vec![u16::MAX; node_count];
    let mut predecessor = vec![None; node_count];
    let mut open = BinaryHeap::new();
    best_cost[path_index(origin)] = 0;
    open.push(Reverse((
        pointer_path_heuristic(origin, target),
        0_u16,
        origin.row,
        origin.column,
    )));

    while let Some(Reverse((_estimated_total, path_cost, row, column))) = open.pop() {
        let position = Position::new(row, column);
        if path_cost != best_cost[path_index(position)] {
            continue;
        }
        if position == target {
            let mut reversed = Vec::new();
            let mut cursor = target;
            reversed.push(cursor);
            while cursor != origin {
                cursor = predecessor[path_index(cursor)]?;
                reversed.push(cursor);
            }
            reversed.reverse();
            return Some(reversed.into());
        }

        for direction in Direction::ALL {
            let row = i16::from(position.row) + direction.row_step();
            let column = i16::from(position.column) + direction.column_step();
            let Ok(row) = u8::try_from(row) else {
                continue;
            };
            let Ok(column) = u8::try_from(column) else {
                continue;
            };
            let neighbour = Position::new(row, column);
            if !pointer_path_cell_is_open(game, neighbour, target) {
                continue;
            }
            let step_cost = if direction.is_diagonal() {
                DIAGONAL_PATH_COST
            } else {
                ORTHOGONAL_PATH_COST
            };
            let candidate_cost = path_cost.saturating_add(step_cost);
            let index = path_index(neighbour);
            if candidate_cost >= best_cost[index] {
                continue;
            }
            best_cost[index] = candidate_cost;
            predecessor[index] = Some(position);
            open.push(Reverse((
                candidate_cost.saturating_add(pointer_path_heuristic(neighbour, target)),
                candidate_cost,
                neighbour.row,
                neighbour.column,
            )));
        }
    }
    None
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// One semantic action offered by the right-click map menu.
enum PointerMenuAction {
    MoveHere,
    Examine,
    PickUp,
    Operate,
    Kick,
    Bash,
    Jump,
    Inventory,
    Equipment,
    MonsterStatus,
    SaveGame,
    LoadGame,
    Options,
    Help,
    Cancel,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Label and behavior for one clickable context-menu row.
struct PointerMenuEntry {
    label: &'static str,
    action: PointerMenuAction,
}

#[derive(Clone, Debug)]
/// Open right-click menu plus the framebuffer image hidden beneath it.
struct PointerMenu {
    target: Position,
    bounds: PixelRect,
    backing: Vec<u8>,
    entries: Vec<PointerMenuEntry>,
    hovered_row: Option<usize>,
}

#[derive(Clone, Debug)]
/// Floating tile description. The backend composites it only while presenting
/// an SDL frame, so this state never becomes recovered map or message pixels.
struct PointerTooltip {
    bounds: PixelRect,
    lines: Vec<String>,
}

#[derive(Clone, Debug)]
/// One keyboard-compatible choice in a full-page translated text menu.
struct ModalMenuRow {
    key: KeyCode,
    text: String,
    text_origin: PixelPoint,
    bounds: PixelRect,
}

#[derive(Clone, Debug, Default)]
/// Mouse and arrow-key state layered over the recovered keyed menu pages.
struct ModalMenu {
    rows: Vec<ModalMenuRow>,
    selected_row: Option<usize>,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Tabs in the native player-focused character menu.
enum CharacterMenuTab {
    #[default]
    Overview,
    Inventory,
    Equipment,
    Magic,
    Game,
}

impl CharacterMenuTab {
    const ALL: [Self; 5] = [
        Self::Overview,
        Self::Inventory,
        Self::Equipment,
        Self::Magic,
        Self::Game,
    ];

    const fn label(self) -> &'static str {
        match self {
            Self::Overview => "Overview",
            Self::Inventory => "Inventory",
            Self::Equipment => "Equipment",
            Self::Magic => "Magic",
            Self::Game => "Game",
        }
    }

    const fn menu_key(self) -> KeyCode {
        CHARACTER_TAB_KEY_BASE + self as KeyCode
    }

    fn from_menu_key(key: KeyCode) -> Option<Self> {
        Self::ALL
            .into_iter()
            .find(|candidate| candidate.menu_key() == key)
    }

    fn shifted(self, delta: isize) -> Self {
        let index = Self::ALL.iter().position(|tab| *tab == self).unwrap_or(0);
        let count = Self::ALL.len() as isize;
        Self::ALL[((index as isize + delta).rem_euclid(count)) as usize]
    }
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// One action in a character-menu tab, dispatched through its original key.
struct CharacterMenuEntry {
    label: &'static str,
    key: KeyCode,
    target_player: bool,
}

const CHARACTER_TAB_KEY_BASE: KeyCode = 4_096;

/// Native-only pointer interaction state. None of it enters saved game state
/// or the checksum-exact DOS representation.
struct PointerUiState {
    hovered_cell: Option<Position>,
    /// Most recent SDL motion already considered by the hover timer. Keeping
    /// this separate from the cell means motion within one tile does not make
    /// its tooltip perpetually restart.
    observed_motion_at: Option<Instant>,
    /// Wall-clock deadline after which the current cell may show details.
    /// Empty floor and unexplored cells never receive a deadline.
    tooltip_deadline: Option<Instant>,
    /// Remaining A* waypoints. Each waypoint is still executed through the
    /// recovered one-step command, so path following does not bypass gameplay.
    walk_path: VecDeque<Position>,
    menu: Option<PointerMenu>,
    /// Active translated full-page menu. Each row still resolves to the
    /// original key, keeping one gameplay selection path for mouse and keys.
    modal_menu: Option<ModalMenu>,
    pending_direction: Option<Direction>,
    pending_map_target: Option<Position>,
    /// Last cell reported to the modal map-target picker.
    target_pointer_cell: Option<Position>,
    /// Native-only floating description of the currently hovered map cell.
    tooltip: Option<PointerTooltip>,
    /// Continuous camera origin in unscaled map-source pixels.
    camera_x: f32,
    camera_y: f32,
    /// Map-only magnification. Text, panels, and messages remain fixed at 2x.
    map_zoom: f32,
    /// Last computed crop geometry, used to preserve the camera center while
    /// a resize or pinch changes how much of the dungeon is visible.
    camera_geometry: Option<NativeGameplayGeometry>,
    /// Short native-only quiet period before framebuffer-backed hover
    /// decoration is rebuilt after continuous camera input.
    camera_hover_resume_at: Option<Instant>,
    /// Semantic sight or movement updates have changed cells represented by
    /// the native minimap. It is rebuilt once at the next input/present edge,
    /// never once per sight-ray square.
    minimap_dirty: bool,
    /// Grab offset while the primary button drags the cyan minimap camera
    /// rectangle. `None` distinguishes an ordinary map click held down.
    minimap_drag_offset: Option<MinimapDragOffset>,
    /// Wall-clock cursor blink state. It never blocks the native input loop.
    player_cursor_visible: bool,
    player_cursor_toggle_at: Option<Instant>,
}

impl Default for PointerUiState {
    fn default() -> Self {
        Self {
            hovered_cell: None,
            observed_motion_at: None,
            tooltip_deadline: None,
            walk_path: VecDeque::new(),
            menu: None,
            modal_menu: None,
            pending_direction: None,
            pending_map_target: None,
            target_pointer_cell: None,
            tooltip: None,
            camera_x: 0.0,
            camera_y: 0.0,
            map_zoom: INITIAL_NATIVE_MAP_ZOOM,
            camera_geometry: None,
            camera_hover_resume_at: None,
            minimap_dirty: true,
            minimap_drag_offset: None,
            player_cursor_visible: true,
            player_cursor_toggle_at: None,
        }
    }
}

/// The one native process state. The allocator handles embedded in the
/// translated unit states are linked to the same canonical allocator before
/// gameplay starts, mirroring the DOS executable's single set of pool globals.
pub struct NativeRuntime {
    /// Native framebuffer, input queue, files, timing, and sound backend.
    pub backend: NativeBackend,
    /// Persistent state formerly owned by the display translation unit.
    pub display: DisplayState,
    /// Persistent state formerly owned by the effect-action translation unit.
    pub effects: EffectActionState,
    /// Persistent top-level command state.
    pub command: CommandState,
    /// Persistent item-selection and targeting state.
    pub item_command: ItemCommandState,
    /// Deity favour and calendar-system state.
    pub deities: DeityState,
    /// Persistent condition/effect-maintenance state.
    pub stat: StatState,
    game_init: GameInitState,
    /// Hover, click-to-walk, and right-click-menu state for SDL input.
    pointer: PointerUiState,
    /// Dynamic top edge of the recovered five-line message panel.
    message_panel_y: i16,
}

impl NativeRuntime {
    /// Construct the runtime with an optional external resource override.
    ///
    /// With no override, all read-only game data comes from bytes embedded in
    /// the executable. The override exists for resource-format development.
    pub fn new(resource_override: Option<PathBuf>) -> Result<Self, String> {
        Ok(Self {
            backend: NativeBackend::new(resource_override)?,
            display: DisplayState::default(),
            effects: EffectActionState::default(),
            command: CommandState::default(),
            item_command: ItemCommandState::default(),
            deities: DeityState::default(),
            stat: StatState::default(),
            game_init: GameInitState::default(),
            pointer: PointerUiState::default(),
            message_panel_y: 0,
        })
    }

    /// Point every translated unit state at the canonical recovered record
    /// allocator after a game-state replacement.
    pub fn link_allocator(&mut self, state: &GameInitState) {
        self.game_init = state.clone();
        self.relink_allocator_handles(state);
    }

    /// Reconnect deserialized translation-unit states to the one allocator.
    fn relink_allocator_handles(&mut self, state: &GameInitState) {
        let allocator = state.map.stat.fight.item.command.pool.clone();
        self.game_init.map.stat.fight.item.command.pool = allocator.clone();
        self.effects.pool = allocator.clone();
        self.command.pool = allocator.clone();
        self.stat.fight.item.command.pool = allocator;
    }

    /// Capture and atomically replace the native save slot.
    fn save_game_to_disk(
        &self,
        state: &GameInitState,
        game: &GameState,
    ) -> Result<PathBuf, String> {
        let path = savegame::save_path();
        let snapshot = SaveGame::capture(
            game,
            state,
            &self.game_init,
            &self.effects,
            &self.command,
            &self.item_command,
            &self.deities,
            &self.stat,
            self.backend.random_state(),
        );
        savegame::write(&path, &snapshot)?;
        Ok(path)
    }

    /// Validate and install the native save slot without partial mutation.
    fn load_game_from_disk(
        &mut self,
        state: &mut GameInitState,
        game: &mut GameState,
    ) -> Result<PathBuf, String> {
        let path = savegame::save_path();
        let mut snapshot = savegame::read(&path)?;
        snapshot.restore_catalogs();
        *game = snapshot.game;
        *state = snapshot.game_init;
        self.game_init = snapshot.runtime_game_init;
        self.effects = snapshot.effects;
        self.command = snapshot.command;
        self.item_command = snapshot.item_command;
        self.deities = snapshot.deities;
        self.stat = snapshot.stat;
        self.backend.restore_random_state(snapshot.random_state);
        self.pointer = PointerUiState::default();
        self.backend.clear_pointer_tooltip();
        self.relink_allocator_handles(state);
        Ok(path)
    }

    /// Reconstruct presentation pixels from a loaded semantic world.
    fn redraw_loaded_game(&mut self, game: &mut GameState) {
        display::initialize_graphics_text_layout(&mut self.display, &mut self.backend);
        game.map_showing = true;
        crate::statview::draw_dungeon_level_heading(game, self);
        if let Some(hero) = game.hero {
            let focus = game.focus_actor.unwrap_or(hero);
            crate::statview::refresh_creature_panel(game, self, focus);
            self.redraw_native_map_viewport(game, true);
            crate::typeall::refresh_actor_view_edges(game, self, hero);
            crate::statview::draw_time(game, self);
        }
        self.backend.present();
    }

    /// Seed gameplay randomness from `QMAJIK_RANDOM_SEED` or the low 16 bits
    /// of Unix time, matching Turbo C's `unsigned short` `srand` boundary.
    pub fn seed_random_from_system_clock(&mut self) {
        let seed = std::env::var("QMAJIK_RANDOM_SEED")
            .ok()
            .and_then(|value| value.parse::<u16>().ok())
            .unwrap_or_else(|| {
                SystemTime::now()
                    .duration_since(UNIX_EPOCH)
                    .unwrap_or_default()
                    .as_secs() as u16
            });
        // Turbo C declares `srand` with an unsigned-short seed.  Keep that
        // truncation even though the native LCG itself uses a 32-bit state.
        self.backend.seed_random(u32::from(seed));
    }

    fn trace_runtime_marker(marker: &str) {
        if std::env::var_os("QMAJIK_RUNTIME_TRACE").is_some() {
            eprintln!("QMAJIK_RUNTIME {marker}");
        }
    }

    fn allocator(&self) -> PoolState {
        self.command.pool.clone()
    }

    // A translated routine commonly needs both its former translation-unit
    // globals and `&mut NativeRuntime` as the implementation of its service
    // traits. Rust cannot lend a field and its owner mutably at the same time,
    // so these helpers move the unit state out temporarily, invoke the
    // routine, and restore it afterward. Replacement states retain a clone of
    // the canonical pool handle: even a nested cross-unit call must continue
    // allocating from the DOS program's one shared record pool.
    fn with_command_state<T>(
        &mut self,
        action: impl FnOnce(&mut CommandState, &mut Self) -> T,
    ) -> T {
        let allocator = self.command.pool.clone();
        let mut state = std::mem::replace(
            &mut self.command,
            CommandState {
                pool: allocator,
                ..CommandState::default()
            },
        );
        let result = action(&mut state, self);
        self.command = state;
        result
    }

    fn with_effect_state<T>(
        &mut self,
        action: impl FnOnce(&mut EffectActionState, &mut Self) -> T,
    ) -> T {
        let allocator = self.effects.pool.clone();
        let mut state = std::mem::replace(
            &mut self.effects,
            EffectActionState {
                pool: allocator,
                ..EffectActionState::default()
            },
        );
        let result = action(&mut state, self);
        self.effects = state;
        result
    }

    fn with_stat_state<T>(&mut self, action: impl FnOnce(&mut StatState, &mut Self) -> T) -> T {
        let mut replacement = StatState::default();
        replacement.fight.item.command.pool = self.allocator();
        let mut state = std::mem::replace(&mut self.stat, replacement);
        let result = action(&mut state, self);
        self.stat = state;
        result
    }

    fn with_fight_state<T>(
        &mut self,
        action: impl FnOnce(&mut crate::fightall::FightState, &mut Self) -> T,
    ) -> T {
        self.with_stat_state(|state, services| action(&mut state.fight, services))
    }

    fn with_item_state<T>(
        &mut self,
        action: impl FnOnce(&mut crate::itemall::ItemState, &mut Self) -> T,
    ) -> T {
        self.with_stat_state(|state, services| action(&mut state.fight.item, services))
    }

    fn with_game_init_state<T>(
        &mut self,
        action: impl FnOnce(&mut GameInitState, &mut Self) -> T,
    ) -> T {
        // GameInitState embeds snapshots of several subordinate unit states.
        // Clone it here rather than leaving partially default temporary state;
        // nested services may consult those snapshots while `action` runs.
        let mut state = self.game_init.clone();
        let result = action(&mut state, self);
        self.game_init = state;
        result
    }

    fn with_deity_state<T>(&mut self, action: impl FnOnce(&mut DeityState, &mut Self) -> T) -> T {
        let mut state = std::mem::take(&mut self.deities);
        let result = action(&mut state, self);
        self.deities = state;
        result
    }

    fn map_pixel(&self, game: &GameState, position: Position) -> PixelPoint {
        let (across, down) = if self.pointer.camera_geometry.is_some() {
            // Native gameplay keeps one absolute texture atlas for the whole
            // dungeon. A cell never moves in source memory when the camera
            // crosses a tile boundary.
            (i16::from(position.row) + 1, i16::from(position.column) + 1)
        } else {
            (
                i16::from(position.row) - i16::from(game.viewport.top) + 1,
                i16::from(position.column) - i16::from(game.viewport.left) + 1,
            )
        };
        PixelPoint::new(
            across * self.display.step_across,
            down * self.display.step_down,
        )
    }

    /// Convert one framebuffer pixel into the unusual recovered map axes:
    /// dungeon rows run horizontally and dungeon columns run vertically.
    fn map_position_at_pixel(&self, game: &GameState, pixel: PixelPoint) -> Option<Position> {
        if self.display.step_across <= 0 || self.display.step_down <= 0 {
            return None;
        }
        let across = pixel.x.div_euclid(self.display.step_across) - 1;
        let down = pixel.y.div_euclid(self.display.step_down) - 1;
        if across < 0 || down < 0 {
            return None;
        }
        let (row, column) = if self.pointer.camera_geometry.is_some() {
            (across, down)
        } else {
            if across >= i16::from(game.viewport.rows) || down >= i16::from(game.viewport.columns) {
                return None;
            }
            (
                i16::from(game.viewport.top) + across,
                i16::from(game.viewport.left) + down,
            )
        };
        if row < 0 || column < 0 || row > i16::from(u8::MAX) || column > i16::from(u8::MAX) {
            return None;
        }
        let position = Position::new(row as u8, column as u8);
        game.map.contains(position).then_some(position)
    }

    fn configure_native_message_layout(&mut self, view_columns: u8, frame_width: u32) {
        let baseline_width = 640_i32;
        let character_width = i32::from(self.display.character_pixel_width.max(1));
        let extra_characters = (frame_width as i32 - baseline_width) / character_width;
        let adjusted_limit = |baseline: u16| {
            (i32::from(baseline) + extra_characters).clamp(20, i32::from(u16::MAX)) as u16
        };
        self.display.message_line_limit = adjusted_limit(display::DEFAULT_MESSAGE_LINE_LIMIT);
        self.display.run_limit = adjusted_limit(display::STANDARD_RUN_LIMIT);
        self.message_panel_y = (i16::from(view_columns) + 1) * self.display.step_down;
        let line_height = usize::try_from(self.display.character_height / 2 + 5).unwrap_or(1);
        self.backend.configure_message_layout(
            PixelPoint::new(self.display.message_x, self.message_panel_y),
            line_height,
            usize::try_from(self.display.message_x).unwrap_or(1),
            usize::from(self.display.run_limit),
        );
    }

    /// Redraw the map into the native overdraw surface. Its dimensions stay
    /// fixed while zoom changes, unlike the smaller semantic viewport used by
    /// targeting, visibility, and pointer hit-testing.
    fn redraw_native_map_viewport(&mut self, game: &mut GameState, force_redraw: bool) {
        if let Some(geometry) = self.pointer.camera_geometry {
            if force_redraw {
                let drawn_top = game.viewport.top;
                let drawn_left = game.viewport.left;
                gameinit::redraw_map_surface(
                    game,
                    self,
                    0,
                    0,
                    geometry.surface_rows,
                    geometry.surface_columns,
                    true,
                );
                // These fields describe the semantic recovered viewport, not
                // the native atlas origin used only for presentation.
                game.viewport.drawn_top = drawn_top;
                game.viewport.drawn_left = drawn_left;
            } else {
                gameinit::redraw_map_viewport(
                    game,
                    self,
                    game.viewport.top,
                    game.viewport.left,
                    false,
                );
            }
        } else {
            gameinit::redraw_map_viewport(
                game,
                self,
                game.viewport.top,
                game.viewport.left,
                force_redraw,
            );
        }
        if self.pointer.camera_geometry.is_some() {
            self.draw_native_minimap(game);
        }
    }

    fn map_presentation(&self, geometry: NativeGameplayGeometry) -> MapPresentation {
        let cell_width = u32::try_from(self.display.step_across.max(1)).unwrap_or(1);
        let cell_height = u32::try_from(self.display.step_down.max(1)).unwrap_or(1);
        MapPresentation {
            map_source: Rect::new(
                cell_width as i32 + self.pointer.camera_x.floor() as i32,
                cell_height as i32 + self.pointer.camera_y.floor() as i32,
                geometry.source_map_width,
                geometry.source_map_height,
            ),
            map_destination: Rect::new(
                cell_width as i32,
                cell_height as i32,
                geometry.destination_map_width,
                geometry.destination_map_height,
            ),
            status_source_x: geometry.status_source_x as i32,
            status_width: NATIVE_STATUS_PANEL_WIDTH,
            message_source_y: geometry.message_source_y as i32,
            message_height: NATIVE_MESSAGE_PANEL_HEIGHT,
        }
    }

    /// Source-atlas rectangle occupied by the one-pixel-per-square minimap.
    /// The recovered status rows stop immediately above this position.
    fn native_minimap_bounds(&self, geometry: NativeGameplayGeometry) -> Rect {
        let line_height = self.display.character_height / 2 + 5;
        let top = NATIVE_MINIMAP_FIRST_STATUS_ROW * line_height + NATIVE_MINIMAP_TOP_GAP;
        let horizontal_margin = (NATIVE_STATUS_PANEL_WIDTH as usize - NATIVE_MINIMAP_WIDTH) / 2;
        Rect::new(
            geometry.status_source_x as i32 + horizontal_margin as i32,
            i32::from(top),
            NATIVE_MINIMAP_WIDTH as u32,
            NATIVE_MINIMAP_HEIGHT as u32,
        )
    }

    /// Atlas origin currently visible at the upper-left of the native map.
    /// Recovered menus use viewport-local coordinates, while the native map
    /// surface contains the entire level, so their drawing origins must be
    /// translated into the active crop before wgpu can display them.
    fn native_camera_source_offset(&self) -> PixelPoint {
        if self.pointer.camera_geometry.is_some() {
            PixelPoint::new(
                self.pointer.camera_x.floor() as i16,
                self.pointer.camera_y.floor() as i16,
            )
        } else {
            PixelPoint::default()
        }
    }

    /// Rebuild the complete minimap in one atlas upload. Map-cell callbacks
    /// merely mark it dirty, so a visibility sweep cannot trigger 5,000 tiny
    /// redraws while the recovered sight algorithm is still running.
    fn draw_native_minimap(&mut self, game: &GameState) {
        let Some(geometry) = self.pointer.camera_geometry else {
            return;
        };
        let pixels = native_minimap_pixels(
            game,
            geometry,
            self.pointer.camera_x,
            self.pointer.camera_y,
            f32::from(self.display.step_across.max(1)),
            f32::from(self.display.step_down.max(1)),
        );
        let bounds = self.native_minimap_bounds(geometry);
        self.backend.blit_palette_pixels(
            PixelPoint::new(bounds.x() as i16, bounds.y() as i16),
            NATIVE_MINIMAP_WIDTH,
            NATIVE_MINIMAP_HEIGHT,
            &pixels,
        );
        self.pointer.minimap_dirty = false;
    }

    fn minimap_position_at_pixel(&self, point: PixelPoint) -> Option<Position> {
        let geometry = self.pointer.camera_geometry?;
        minimap_position_from_point(self.native_minimap_bounds(geometry), point)
    }

    fn current_minimap_camera_rect(&self) -> Option<Rect> {
        let geometry = self.pointer.camera_geometry?;
        Some(minimap_camera_rect(
            geometry,
            self.pointer.camera_x,
            self.pointer.camera_y,
            f32::from(self.display.step_across.max(1)),
            f32::from(self.display.step_down.max(1)),
        ))
    }

    /// Recenter the native camera on a minimap square. This only changes the
    /// presentation crop: the user can then inspect or click-to-walk through
    /// the ordinary map, preserving visibility and pathfinding rules.
    fn center_native_camera_on(&mut self, game: &mut GameState, target: Position) {
        let Some(geometry) = self.pointer.camera_geometry else {
            return;
        };
        self.pointer.walk_path.clear();
        let cell_width = f32::from(self.display.step_across.max(1));
        let cell_height = f32::from(self.display.step_down.max(1));
        let target_x = (f32::from(target.row) + 0.5) * cell_width;
        let target_y = (f32::from(target.column) + 0.5) * cell_height;
        let current_x = self.pointer.camera_x + geometry.source_map_width as f32 / 2.0;
        let current_y = self.pointer.camera_y + geometry.source_map_height as f32 / 2.0;
        self.apply_native_view_input(
            game,
            NativeViewInput {
                horizontal_pan: (target_x - current_x) * self.pointer.map_zoom,
                vertical_pan: -(target_y - current_y) * self.pointer.map_zoom,
                ..NativeViewInput::default()
            },
        );
    }

    /// Reflow the native-only camera after a window resize, pixel pan, or
    /// pinch. wgpu crops sub-cell pixels immediately; semantic cells are
    /// redrawn only when the crop crosses a cell boundary or needs more
    /// overdraw, keeping the event path independent of recovered DOS pacing.
    fn apply_native_view_input(&mut self, game: &mut GameState, input: NativeViewInput) {
        let cell_width = f32::from(self.display.step_across.max(1));
        let cell_height = f32::from(self.display.step_down.max(1));
        let previous_geometry = self.pointer.camera_geometry;
        let previous_crop = previous_geometry.map(|geometry| {
            (
                (self.pointer.camera_x / cell_width).floor() as u8,
                (self.pointer.camera_y / cell_height).floor() as u8,
                geometry.view_rows,
                geometry.view_columns,
            )
        });
        let zoom_anchor = (input.zoom_factor != 1.0)
            .then(|| self.backend.map_pointer_anchor())
            .flatten()
            .map(|anchor| {
                continuous_pointer_zoom_anchor(anchor, self.pointer.camera_x, self.pointer.camera_y)
            });
        let camera_input = input.frame_size.is_some()
            || input.horizontal_pan != 0.0
            || input.vertical_pan != 0.0
            || input.zoom_factor != 1.0;
        if camera_input {
            // Hover rectangles and tooltips are framebuffer decorations. Drop
            // them once at gesture start so the following camera frames can
            // recompose the unchanged resident texture exclusively on wgpu.
            self.clear_pointer_hover_for_redraw(game);
            self.pointer.camera_hover_resume_at = Some(Instant::now() + CAMERA_HOVER_SETTLE_DELAY);
        }

        // Recovered movement and recenter commands may move the semantic
        // viewport between host events. Adopt that origin before applying a
        // native fractional delta instead of snapping it back afterward.
        if previous_geometry.is_some() {
            let expected_top = (self.pointer.camera_x / cell_width).floor() as u8;
            let expected_left = (self.pointer.camera_y / cell_height).floor() as u8;
            if game.viewport.top != expected_top {
                self.pointer.camera_x = f32::from(game.viewport.top) * cell_width;
            }
            if game.viewport.left != expected_left {
                self.pointer.camera_y = f32::from(game.viewport.left) * cell_height;
            }
        } else {
            self.pointer.camera_x = f32::from(game.viewport.top) * cell_width;
            self.pointer.camera_y = f32::from(game.viewport.left) * cell_height;
        }

        let old_zoom = self.pointer.map_zoom;
        self.pointer.map_zoom = adjusted_map_zoom(old_zoom, input.zoom_factor);
        let zoom_changed = self.pointer.map_zoom != old_zoom;
        let desired_size = input.frame_size.or_else(|| {
            previous_geometry.map(|geometry| (geometry.logical_width, geometry.logical_height))
        });
        let Some((desired_width, desired_height)) = desired_size else {
            return;
        };
        let geometry = native_gameplay_geometry(
            desired_width,
            desired_height,
            self.display.step_across,
            self.display.step_down,
            self.pointer.map_zoom,
        );

        // Keep the world point under a map cursor fixed while pinching. A
        // cursor over the status/message panels retains the established
        // center-preserving behavior. Panning remains measured in destination
        // pixels, then divided by zoom for equal on-screen travel at all scales.
        let anchored_origin = zoom_changed
            .then(|| {
                camera_origin_for_pointer_zoom(
                    self.map_presentation(geometry),
                    zoom_anchor?,
                    PixelPoint::new(cell_width as i16, cell_height as i16),
                )
            })
            .flatten();
        if let Some((camera_x, camera_y)) = anchored_origin {
            self.pointer.camera_x = camera_x;
            self.pointer.camera_y = camera_y;
        } else if let Some(previous) = previous_geometry {
            if previous.source_map_width != geometry.source_map_width {
                self.pointer.camera_x +=
                    (previous.source_map_width as f32 - geometry.source_map_width as f32) / 2.0;
            }
            if previous.source_map_height != geometry.source_map_height {
                self.pointer.camera_y +=
                    (previous.source_map_height as f32 - geometry.source_map_height as f32) / 2.0;
            }
        }
        self.pointer.camera_x += input.horizontal_pan / self.pointer.map_zoom;
        self.pointer.camera_y -= input.vertical_pan / self.pointer.map_zoom;
        let maximum_x =
            (gameinit::MAP_ROWS as f32 * cell_width - geometry.source_map_width as f32).max(0.0);
        let maximum_y = (gameinit::MAP_COLUMNS as f32 * cell_height
            - geometry.source_map_height as f32)
            .max(0.0);
        self.pointer.camera_x = self.pointer.camera_x.clamp(0.0, maximum_x);
        self.pointer.camera_y = self.pointer.camera_y.clamp(0.0, maximum_y);

        let next_origin = (
            (self.pointer.camera_x / cell_width).floor() as u8,
            (self.pointer.camera_y / cell_height).floor() as u8,
        );
        let framebuffer = self.backend.current_viewport();
        let framebuffer_size = (
            u32::try_from(framebuffer.width() + 1).unwrap_or(0),
            u32::try_from(framebuffer.height() + 1).unwrap_or(0),
        );
        let map_left = u32::try_from(self.display.step_across.max(1)).unwrap_or(1);
        let content_width = geometry.content_width(map_left);
        let previous_content_width =
            previous_geometry.map(|previous| previous.content_width(map_left));
        let full_redraw = previous_geometry.is_none_or(|previous| {
            previous.frame_width != geometry.frame_width
                || previous.frame_height != geometry.frame_height
                || previous.surface_rows != geometry.surface_rows
                || previous.surface_columns != geometry.surface_columns
        }) || framebuffer_size != (geometry.frame_width, geometry.frame_height);
        game.viewport.top = next_origin.0;
        game.viewport.left = next_origin.1;
        game.viewport.rows = geometry.view_rows;
        game.viewport.columns = geometry.view_columns;
        self.pointer.camera_geometry = Some(geometry);
        let crop_changed = previous_crop
            != Some((
                game.viewport.top,
                game.viewport.left,
                game.viewport.rows,
                game.viewport.columns,
            ));

        if full_redraw {
            self.backend
                .resize_native_framebuffer(geometry.frame_width, geometry.frame_height);
            self.backend.clear_native_frame();
        }
        if full_redraw || previous_content_width != Some(content_width) {
            self.configure_native_message_layout(geometry.surface_columns, content_width);
        }
        self.backend
            .set_map_presentation(Some(self.map_presentation(geometry)));
        if !full_redraw {
            if crop_changed {
                // Sight changes outside the recovered DOS crop update the
                // remembered glyph but correctly skip its small framebuffer.
                // The native host retains a complete atlas, so repaint the new
                // crop before wgpu exposes it. Hover restoration must never be
                // the first operation that paints an already remembered cell.
                let (top, left, rows, columns) = (
                    game.viewport.top,
                    game.viewport.left,
                    game.viewport.rows,
                    game.viewport.columns,
                );
                gameinit::redraw_map_surface(game, self, top, left, rows, columns, true);
            }
            if camera_input || self.pointer.minimap_dirty {
                self.draw_native_minimap(game);
            }
            self.backend.present();
            return;
        }

        crate::statview::draw_dungeon_level_heading(game, self);
        if let Some(focus) = game.focus_actor.or(game.hero) {
            crate::statview::refresh_creature_panel(game, self, focus);
        }
        self.redraw_native_map_viewport(game, true);
        if let Some(hero) = game.hero {
            crate::typeall::refresh_actor_view_edges(game, self, hero);
        }
        if self.pointer.minimap_dirty {
            self.draw_native_minimap(game);
        }
        crate::statview::draw_time(game, self);
        self.pointer.player_cursor_visible = true;
        self.pointer.player_cursor_toggle_at = None;
        self.backend.present();
    }

    fn redraw_map_position(&mut self, game: &GameState, position: Position) {
        if !gameinit::position_is_in_view(game, position) {
            return;
        }
        let pixel = self.map_pixel(game, position);
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        let glyph = game.map.cell(position).screen.glyph;
        if glyph != b' ' {
            display::draw_game_glyph_at(&self.display, game, &mut self.backend, pixel, glyph);
        }
    }

    fn draw_pointer_hover(&mut self, game: &GameState, position: Position) {
        if !gameinit::position_is_in_view(game, position) {
            return;
        }
        let pixel = self.map_pixel(game, position);
        self.backend.draw_rectangle(
            PixelRect::new(
                pixel.x,
                pixel.y,
                pixel.x + self.display.step_across - 1,
                pixel.y + self.display.step_down - 1,
            ),
            DosColour::BrightCyan as u8,
        );
    }

    fn actor_inspection_name(game: &GameState, actor: Id<Actor>) -> String {
        let record = game.actors.get(actor);
        if let Some(name) = game
            .effects
            .find_by_kind(record.effects, EffectKindId::NameSlot.id())
            .and_then(|effect| {
                game.item_catalog
                    .name_slots
                    .get(game.effects.get(effect).magnitude as usize)
            })
        {
            return name.clone();
        }
        if !record.name.is_empty() {
            return record.name.clone();
        }
        game.bestiary
            .species(record.kind_index)
            .and_then(|species| species.variants.get(usize::from(record.variant.0)))
            .map(|variant| variant.name.to_owned())
            .unwrap_or_else(|| "unknown creature".to_owned())
    }

    fn item_inspection_name(game: &GameState, item: Id<Item>) -> String {
        let record = game.items.get(item);
        if record.is_campaign_artifact() {
            return "Touchstone".to_owned();
        }
        for kind in [EffectKindId::NameSlot, EffectKindId::SecondNameOverride] {
            if let Some(name) = game
                .effects
                .find_by_kind(record.effects, kind.id())
                .and_then(|effect| {
                    game.item_catalog
                        .name_slots
                        .get(game.effects.get(effect).magnitude as usize)
                })
            {
                return name.clone();
            }
        }
        game.item_catalog
            .kind(record.item_class, record.kind)
            .variants
            .get(usize::from(record.variant))
            .map(|variant| variant.name.to_owned())
            .unwrap_or_else(|| "unknown item".to_owned())
    }

    fn dice_summary(dice: Dice) -> Option<String> {
        if dice.count == 0 && dice.faces == 0 && dice.base == 0 {
            return None;
        }
        if dice.count == 0 || dice.faces == 0 {
            return Some(dice.base.to_string());
        }
        let mut text = format!("{}d{}", dice.count, dice.faces);
        if dice.base > 0 {
            text.push_str(&format!("+{}", dice.base));
        } else if dice.base < 0 {
            text.push_str(&dice.base.to_string());
        }
        Some(text)
    }

    fn item_inspection_line(game: &GameState, item: Id<Item>) -> String {
        let record = game.items.get(item);
        let descriptor = &game
            .item_catalog
            .kind(record.item_class, record.kind)
            .variants[usize::from(record.variant)];
        let quantity = game
            .effects
            .find_by_kind(record.effects, EffectKindId::Quantity.id())
            .map(|effect| game.effects.get(effect).magnitude)
            .unwrap_or(1);
        let mut line = if quantity == 1 {
            format!("Item: {}", Self::item_inspection_name(game, item))
        } else {
            format!(
                "Item: {} x{}",
                Self::item_inspection_name(game, item),
                quantity
            )
        };
        if let Some(primary) = Self::dice_summary(descriptor.primary_dice) {
            let label = if descriptor
                .flags
                .contains(ItemDescriptorFlags::HAS_DAMAGE_DICE)
            {
                "damage"
            } else if descriptor
                .flags
                .contains(ItemDescriptorFlags::HAS_ARMOUR_DICE)
            {
                "armour"
            } else {
                "power"
            };
            line.push_str(&format!(" | {label} {primary}"));
        }
        if let Some(secondary) = Self::dice_summary(descriptor.secondary_dice) {
            line.push_str(&format!(" impact {secondary}"));
        }
        line.push_str(&format!(
            " | L{} quality {} wt {} value {}",
            record.level, record.quality, record.grade, descriptor.base_value
        ));
        if game
            .effects
            .find_by_kind(record.effects, EffectKindId::Broken.id())
            .is_some()
        {
            line.push_str(" broken");
        }
        if record.flags.contains(ItemFlags::BLESSED) {
            line.push_str(" blessed");
        }
        if record.flags.contains(ItemFlags::CURSED) {
            line.push_str(" cursed");
        }
        line
    }

    /// Build a read-only summary of what the recovered renderer has actually
    /// revealed at one cell. Live map records outside player knowledge are
    /// deliberately ignored even though the native process can access them.
    fn pointer_inspection_lines(game: &GameState, position: Position) -> Option<Vec<String>> {
        let cell = game.map.cell(position);
        if !pointer_cell_can_show_tooltip(cell) {
            return None;
        }
        let terrain = game
            .item_catalog
            .kinds(ItemClass::TerrainAndFixtures as u8)
            .get(usize::from(cell.terrain.0))
            .map(|kind| kind.name)
            .unwrap_or("unknown terrain");
        let mut lines = vec![format!(
            "[row {}, column {}] {terrain}",
            position.row, position.column
        )];

        let mut has_visible_contents = false;
        if let Some(actor) = cell.actor {
            let record = game.actors.get(actor);
            let hero_sees_hidden = game.hero.is_some_and(|hero| {
                game.actors
                    .get(hero)
                    .state_flags
                    .contains(ActorStateFlags::SEES_HIDDEN)
            });
            let actor_is_revealed = cell.screen.glyph == record.glyph
                && (!record.state_flags.contains(ActorStateFlags::HIDDEN) || hero_sees_hidden);
            if actor_is_revealed {
                has_visible_contents = true;
                let stats = &record.stats;
                lines.push(format!(
                    "{} | L{} HP {}/{} MP {}/{}",
                    Self::actor_inspection_name(game, actor),
                    record.level,
                    stats.hit_points,
                    stats.maximum_hit_points,
                    stats.mana,
                    stats.maximum_mana
                ));
                lines.push(format!(
                    "AC base {} armour {} shield {} hit {} damage {} pace {}",
                    stats.armour_base,
                    record.armour,
                    record.shield,
                    stats.to_hit,
                    stats.damage,
                    stats.working_pace
                ));
                lines.push(format!(
                    "STR {} DEX {} CON {} INT {} WIS {} CHA {}",
                    stats.working_stats[ActorAttribute::Strength.index()],
                    stats.working_stats[ActorAttribute::Dexterity.index()],
                    stats.working_stats[ActorAttribute::Constitution.index()],
                    stats.working_stats[ActorAttribute::Intelligence.index()],
                    stats.working_stats[ActorAttribute::Wisdom.index()],
                    stats.working_stats[ActorAttribute::Charisma.index()]
                ));
            }
        }

        let visible_items = commands::examine_visible_items(game, cell.floor_items);
        has_visible_contents |= !visible_items.is_empty();
        if cell.terrain == TerrainKind::FLOOR && !has_visible_contents && cell.effects.is_none() {
            return None;
        }
        lines.extend(
            visible_items
                .into_iter()
                .map(|item| Self::item_inspection_line(game, item)),
        );
        Some(lines)
    }

    /// Wrap one semantic inspection line without splitting ordinary words.
    /// Oversized protocol/debug tokens are chunked so corrupt recovered data
    /// cannot force the tooltip beyond the viewport.
    fn wrap_pointer_tooltip_line(line: &str, columns: usize) -> Vec<String> {
        let columns = columns.max(1);
        let mut wrapped = Vec::new();
        let mut current = String::new();
        for word in line.split_whitespace() {
            if !current.is_empty() && current.chars().count() + 1 + word.chars().count() <= columns
            {
                current.push(' ');
                current.push_str(word);
                continue;
            }
            if !current.is_empty() {
                wrapped.push(std::mem::take(&mut current));
            }
            let mut remainder = word;
            while remainder.chars().count() > columns {
                let split = remainder
                    .char_indices()
                    .nth(columns)
                    .map(|(index, _)| index)
                    .unwrap_or(remainder.len());
                wrapped.push(remainder[..split].to_owned());
                remainder = &remainder[split..];
            }
            current.push_str(remainder);
        }
        if !current.is_empty() {
            wrapped.push(current);
        }
        if wrapped.is_empty() {
            wrapped.push(String::new());
        }
        wrapped
    }

    fn pointer_tooltip_lines(
        semantic_lines: Vec<String>,
        columns: usize,
        rows: usize,
    ) -> Vec<String> {
        let mut lines: Vec<String> = semantic_lines
            .iter()
            .flat_map(|line| Self::wrap_pointer_tooltip_line(line, columns))
            .collect();
        let rows = rows.max(1);
        if lines.len() > rows {
            lines.truncate(rows);
            lines[rows - 1] = POINTER_TOOLTIP_MORE_TEXT.chars().take(columns).collect();
        }
        lines
    }

    fn map_viewport_pixel_bounds(&self, game: &GameState) -> PixelRect {
        if let Some(geometry) = self.pointer.camera_geometry {
            let source = self.map_presentation(geometry).map_source;
            return PixelRect::new(
                source.x() as i16,
                source.y() as i16,
                source.right().saturating_sub(1) as i16,
                source.bottom().saturating_sub(1) as i16,
            );
        }
        PixelRect::new(
            self.display.step_across,
            self.display.step_down,
            (i16::from(game.viewport.rows) + 1) * self.display.step_across - 1,
            (i16::from(game.viewport.columns) + 1) * self.display.step_down - 1,
        )
    }

    /// Size and place a tooltip beside the selected cell. Right/below is
    /// preferred; near an edge it flips left/up and is finally clamped to the
    /// map viewport so it never covers the status or message panels.
    fn pointer_tooltip_layout(
        &self,
        game: &GameState,
        position: Position,
        semantic_lines: Vec<String>,
    ) -> (PixelRect, Vec<String>) {
        let viewport = self.map_viewport_pixel_bounds(game);
        let character_width = self.display.character_pixel_width.max(1);
        let line_height = self.display.character_height.max(1);
        let viewport_width = viewport.right - viewport.left + 1;
        let viewport_height = viewport.bottom - viewport.top + 1;
        let available_columns = usize::try_from(
            (viewport_width - POINTER_TOOLTIP_PADDING * 2).max(character_width) / character_width,
        )
        .unwrap_or(1);
        let available_rows = usize::try_from(
            (viewport_height - POINTER_TOOLTIP_PADDING * 2).max(line_height) / line_height,
        )
        .unwrap_or(1);
        let columns = available_columns.clamp(1, POINTER_TOOLTIP_MAX_COLUMNS);
        let rows = available_rows.clamp(1, POINTER_TOOLTIP_MAX_ROWS);
        let lines = Self::pointer_tooltip_lines(semantic_lines, columns, rows);
        let used_columns = lines
            .iter()
            .map(|line| line.chars().count())
            .max()
            .unwrap_or(1)
            .max(1);
        let width = i16::try_from(used_columns)
            .unwrap_or(i16::MAX)
            .saturating_mul(character_width)
            .saturating_add(POINTER_TOOLTIP_PADDING * 2)
            .min(viewport_width);
        let height = i16::try_from(lines.len())
            .unwrap_or(i16::MAX)
            .saturating_mul(line_height)
            .saturating_add(POINTER_TOOLTIP_PADDING * 2)
            .min(viewport_height);

        let cell = self.map_pixel(game, position);
        let right_side = cell.x + self.display.step_across + POINTER_TOOLTIP_GAP;
        let left_side = cell.x - POINTER_TOOLTIP_GAP - width;
        let below = cell.y + self.display.step_down + POINTER_TOOLTIP_GAP;
        let above = cell.y - POINTER_TOOLTIP_GAP - height;
        let left = if right_side + width - 1 <= viewport.right {
            right_side
        } else {
            left_side
        }
        .clamp(
            viewport.left,
            (viewport.right - width + 1).max(viewport.left),
        );
        let top = if below + height - 1 <= viewport.bottom {
            below
        } else {
            above
        }
        .clamp(
            viewport.top,
            (viewport.bottom - height + 1).max(viewport.top),
        );
        (
            PixelRect::new(left, top, left + width - 1, top + height - 1),
            lines,
        )
    }

    fn restore_pointer_tooltip(&mut self) {
        self.pointer.tooltip = None;
        self.backend.clear_pointer_tooltip();
    }

    /// Remove native hover pixels without submitting an intermediate frame.
    /// Camera reflow uses this before changing the viewport origin and then
    /// presents once after the replacement cell grid is complete.
    fn clear_pointer_hover_for_redraw(&mut self, game: &GameState) {
        self.pointer.tooltip_deadline = None;
        self.restore_pointer_tooltip();
        if let Some(previous) = self.pointer.hovered_cell.take() {
            self.redraw_map_position(game, previous);
        }
    }

    fn draw_pointer_tooltip(&mut self) {
        let Some(tooltip) = self.pointer.tooltip.as_ref() else {
            return;
        };
        let bounds = tooltip.bounds;
        let lines = tooltip.lines.clone();
        let line_height = self.display.character_height.max(1);
        let text_rows = lines
            .into_iter()
            .enumerate()
            .map(|(row, line)| {
                (
                    PixelPoint::new(
                        bounds.left + POINTER_TOOLTIP_PADDING,
                        bounds.top
                            + POINTER_TOOLTIP_PADDING
                            + i16::try_from(row).unwrap_or(i16::MAX) * line_height,
                    ),
                    line,
                )
            })
            .collect();
        self.backend
            .set_pointer_tooltip(bounds, self.display.text_colour, text_rows);
    }

    /// Build and present the current cell's tooltip once its host-time delay
    /// has elapsed. Returns whether a pending deadline was consumed.
    fn present_due_pointer_tooltip(&mut self, game: &GameState, position: Position) -> bool {
        if !pointer_tooltip_is_due(self.pointer.tooltip_deadline, Instant::now()) {
            return false;
        }
        // Consume the deadline even when the cell resolves to ordinary floor,
        // so an intentionally suppressed tooltip is not rebuilt on every
        // four-millisecond pointer poll.
        self.pointer.tooltip_deadline = None;
        if let Some(semantic_lines) = Self::pointer_inspection_lines(game, position) {
            let (bounds, lines) = self.pointer_tooltip_layout(game, position, semantic_lines);
            self.pointer.tooltip = Some(PointerTooltip { bounds, lines });
            self.draw_pointer_tooltip();
            self.backend.present();
        }
        true
    }

    fn update_pointer_hover(
        &mut self,
        game: &GameState,
        position: Option<Position>,
        moved_at: Option<Instant>,
    ) {
        if let Some(resume_at) = self.pointer.camera_hover_resume_at {
            if Instant::now() < resume_at {
                return;
            }
            self.pointer.camera_hover_resume_at = None;
        }
        let new_motion =
            moved_at.filter(|moved_at| self.pointer.observed_motion_at != Some(*moved_at));
        if let Some(moved_at) = moved_at {
            self.pointer.observed_motion_at = Some(moved_at);
        }
        if self.pointer.hovered_cell == position {
            if let Some(position) = position {
                self.present_due_pointer_tooltip(game, position);
            }
            return;
        }
        self.clear_pointer_hover_for_redraw(game);
        self.pointer.hovered_cell = position;
        if let Some(position) = position {
            self.draw_pointer_hover(game, position);
            let cell = game.map.cell(position);
            if pointer_cell_can_show_tooltip(cell) {
                // SDL may have observed the movement while monsters were
                // acting. Count from that host event so translated turn
                // scheduling cannot turn 2.5 seconds into a 5-10 second wait.
                let now = Instant::now();
                self.pointer.tooltip_deadline = Some(pointer_tooltip_deadline(new_motion, now));
            }
        }
        self.backend.present();
        if let Some(position) = position {
            self.present_due_pointer_tooltip(game, position);
        }
    }

    fn pointer_responsive_spin_delay(&mut self, game: &GameState, iterations: u16) {
        let mut milliseconds = spin_delay_milliseconds(iterations);
        while milliseconds != 0 {
            let interval = milliseconds.min(u32::from(POINTER_DELAY_SLICE_MILLISECONDS)) as u16;
            self.backend.delay_ms(interval);
            let hovered = self
                .backend
                .pointer_position()
                .and_then(|point| self.map_position_at_pixel(game, point));
            let moved_at = self.backend.pointer_moved_at();
            self.update_pointer_hover(game, hovered, moved_at);
            if self.backend.pointer_click_ready() {
                return;
            }
            milliseconds -= u32::from(interval);
        }
    }

    fn pointer_menu_entries(actor_position: Position, target: Position) -> Vec<PointerMenuEntry> {
        let mut entries = Vec::new();
        if target != actor_position {
            entries.push(PointerMenuEntry {
                label: "Move here",
                action: PointerMenuAction::MoveHere,
            });
        }
        entries.push(PointerMenuEntry {
            label: "Examine",
            action: PointerMenuAction::Examine,
        });

        let row_distance = actor_position.row.abs_diff(target.row);
        let column_distance = actor_position.column.abs_diff(target.column);
        if row_distance == 0 && column_distance == 0 {
            entries.push(PointerMenuEntry {
                label: "Pick up",
                action: PointerMenuAction::PickUp,
            });
        } else if row_distance <= ADJACENT_CELL_DISTANCE
            && column_distance <= ADJACENT_CELL_DISTANCE
        {
            entries.extend([
                PointerMenuEntry {
                    label: "Operate",
                    action: PointerMenuAction::Operate,
                },
                PointerMenuEntry {
                    label: "Kick",
                    action: PointerMenuAction::Kick,
                },
                PointerMenuEntry {
                    label: "Bash",
                    action: PointerMenuAction::Bash,
                },
                PointerMenuEntry {
                    label: "Jump",
                    action: PointerMenuAction::Jump,
                },
            ]);
        }
        entries.extend([
            PointerMenuEntry {
                label: "Inventory",
                action: PointerMenuAction::Inventory,
            },
            PointerMenuEntry {
                label: "Equipment",
                action: PointerMenuAction::Equipment,
            },
            PointerMenuEntry {
                label: "Monster status",
                action: PointerMenuAction::MonsterStatus,
            },
            PointerMenuEntry {
                label: "Save game",
                action: PointerMenuAction::SaveGame,
            },
            PointerMenuEntry {
                label: "Load game",
                action: PointerMenuAction::LoadGame,
            },
            PointerMenuEntry {
                label: "Options",
                action: PointerMenuAction::Options,
            },
            PointerMenuEntry {
                label: "Help",
                action: PointerMenuAction::Help,
            },
            PointerMenuEntry {
                label: "Cancel",
                action: PointerMenuAction::Cancel,
            },
        ]);
        entries
    }

    fn pointer_menu_bounds(&self, game: &GameState, anchor: PixelPoint, rows: usize) -> PixelRect {
        let height = POINTER_MENU_PADDING * 2 + POINTER_MENU_ROW_HEIGHT * rows as i16;
        let map_bounds = self.map_viewport_pixel_bounds(game);
        let map_left = map_bounds.left;
        let map_top = map_bounds.top;
        let map_right = map_bounds.right;
        let map_bottom = map_bounds.bottom;
        let left = (anchor.x + POINTER_MENU_PADDING)
            .clamp(map_left, (map_right - POINTER_MENU_WIDTH + 1).max(map_left));
        let top = (anchor.y + POINTER_MENU_PADDING)
            .clamp(map_top, (map_bottom - height + 1).max(map_top));
        PixelRect::new(left, top, left + POINTER_MENU_WIDTH - 1, top + height - 1)
    }

    fn draw_pointer_menu(&mut self, game: &GameState) {
        let Some(menu) = self.pointer.menu.as_ref() else {
            return;
        };
        let bounds = menu.bounds;
        let entries = menu.entries.clone();
        let hovered_row = menu.hovered_row;
        self.backend.fill_rectangle(bounds, DosColour::Blue as u8);
        for (row, entry) in entries.iter().enumerate() {
            let top = bounds.top + POINTER_MENU_PADDING + row as i16 * POINTER_MENU_ROW_HEIGHT;
            if hovered_row == Some(row) {
                self.backend.fill_rectangle(
                    PixelRect::new(
                        bounds.left + POINTER_MENU_BORDER_INSET,
                        top,
                        bounds.right - POINTER_MENU_BORDER_INSET,
                        top + POINTER_MENU_ROW_HEIGHT - 1,
                    ),
                    DosColour::BrightBlue as u8,
                );
            }
            display::draw_game_text_at(
                &self.display,
                game,
                &mut self.backend,
                self.display.text_colour,
                PixelPoint::new(
                    bounds.left + POINTER_MENU_PADDING,
                    top + POINTER_MENU_TEXT_TOP_INSET,
                ),
                entry.label,
            );
        }
        self.backend
            .draw_rectangle(bounds, DosColour::BrightCyan as u8);
        self.backend.present();
    }

    fn pointer_menu_row(menu: &PointerMenu, point: PixelPoint) -> Option<usize> {
        if point.x <= menu.bounds.left
            || point.x >= menu.bounds.right
            || point.y < menu.bounds.top + POINTER_MENU_PADDING
            || point.y > menu.bounds.bottom - POINTER_MENU_PADDING
        {
            return None;
        }
        let row = usize::try_from(
            (point.y - menu.bounds.top - POINTER_MENU_PADDING) / POINTER_MENU_ROW_HEIGHT,
        )
        .ok()?;
        (row < menu.entries.len()).then_some(row)
    }

    fn close_pointer_menu(&mut self) {
        let Some(menu) = self.pointer.menu.take() else {
            return;
        };
        self.backend.blit_bgi_image(
            PixelPoint::new(menu.bounds.left, menu.bounds.top),
            &menu.backing,
        );
        self.backend.present();
    }

    fn open_pointer_menu(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        target: Position,
        anchor: PixelPoint,
    ) {
        self.close_pointer_menu();
        self.update_pointer_hover(game, None, None);
        self.pointer.walk_path.clear();
        let entries = Self::pointer_menu_entries(game.actors.get(actor).position, target);
        let bounds = self.pointer_menu_bounds(game, anchor, entries.len());
        let backing = self.backend.capture_image(bounds);
        self.pointer.menu = Some(PointerMenu {
            target,
            bounds,
            backing,
            entries,
            hovered_row: None,
        });
        self.draw_pointer_menu(game);
    }

    fn next_pointer_step(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
    ) -> Option<PlayerPointerAction> {
        let position = game.actors.get(actor).position;
        while self.pointer.walk_path.front() == Some(&position) {
            self.pointer.walk_path.pop_front();
        }
        let target = self.pointer.walk_path.front().copied()?;
        let direction = gameinit::direction_from_delta(
            GameInt::from(target.row) - GameInt::from(position.row),
            GameInt::from(target.column) - GameInt::from(position.column),
        );
        if direction.is_none() {
            self.pointer.walk_path.clear();
        }
        if let Some(direction) = direction {
            self.update_pointer_hover(game, None, None);
            Some(PlayerPointerAction::Step(direction))
        } else {
            None
        }
    }

    fn start_pointer_walk(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        target: Position,
    ) -> Option<PlayerPointerAction> {
        self.update_pointer_hover(game, None, None);
        let origin = game.actors.get(actor).position;
        let Some(path) = find_pointer_path(game, origin, target) else {
            self.pointer.walk_path.clear();
            MessageSink::write_message_line(self, "no known route to that square");
            return None;
        };
        self.pointer.walk_path = path;
        self.next_pointer_step(game, actor)
    }

    fn select_pointer_menu_action(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        action: PointerMenuAction,
        target: Position,
    ) -> Option<PlayerPointerAction> {
        self.close_pointer_menu();
        let actor_position = game.actors.get(actor).position;
        let direction = gameinit::direction_from_delta(
            GameInt::from(target.row) - GameInt::from(actor_position.row),
            GameInt::from(target.column) - GameInt::from(actor_position.column),
        );
        match action {
            PointerMenuAction::MoveHere => self.start_pointer_walk(game, actor, target),
            PointerMenuAction::Examine => {
                self.pointer.pending_map_target = Some(target);
                Some(PlayerPointerAction::Key(b'x' as KeyCode))
            }
            PointerMenuAction::PickUp => Some(PlayerPointerAction::Key(b'p' as KeyCode)),
            PointerMenuAction::Operate => {
                self.pointer.pending_direction = direction;
                Some(PlayerPointerAction::Key(b'o' as KeyCode))
            }
            PointerMenuAction::Kick => {
                self.pointer.pending_direction = direction;
                Some(PlayerPointerAction::Key(b'k' as KeyCode))
            }
            PointerMenuAction::Bash => {
                self.pointer.pending_direction = direction;
                Some(PlayerPointerAction::Key(b'B' as KeyCode))
            }
            PointerMenuAction::Jump => {
                self.pointer.pending_direction = direction;
                Some(PlayerPointerAction::Key(b'j' as KeyCode))
            }
            PointerMenuAction::Inventory => Some(PlayerPointerAction::Key(b'i' as KeyCode)),
            PointerMenuAction::Equipment => Some(PlayerPointerAction::Key(b'e' as KeyCode)),
            PointerMenuAction::MonsterStatus => Some(PlayerPointerAction::Key(b'S' as KeyCode)),
            PointerMenuAction::SaveGame => Some(PlayerPointerAction::Key(b'v' as KeyCode)),
            PointerMenuAction::LoadGame => Some(PlayerPointerAction::Key(b'L' as KeyCode)),
            PointerMenuAction::Options => Some(PlayerPointerAction::Key(b'O' as KeyCode)),
            PointerMenuAction::Help => Some(PlayerPointerAction::Key(GameKey::QuestionMark.code())),
            PointerMenuAction::Cancel => None,
        }
    }

    fn poll_pointer_action(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
    ) -> Option<PlayerPointerAction> {
        let view_input = self.backend.poll_native_view_input();
        self.apply_native_view_input(game, view_input);
        if self.pointer.camera_geometry.is_some() && self.pointer.minimap_dirty {
            self.draw_native_minimap(game);
            self.backend.present();
        }
        let input = self.backend.poll_pointer_input();
        if !input.left_button_down {
            self.pointer.minimap_drag_offset = None;
        }
        if self.pointer.menu.is_some() {
            let hovered_row = input.position.and_then(|point| {
                Self::pointer_menu_row(self.pointer.menu.as_ref().unwrap(), point)
            });
            if self.pointer.menu.as_ref().unwrap().hovered_row != hovered_row {
                self.pointer.menu.as_mut().unwrap().hovered_row = hovered_row;
                self.draw_pointer_menu(game);
            }
            if let Some(click) = input.click {
                if click.button == PointerButton::Right {
                    self.close_pointer_menu();
                    if let Some(point) = click.position {
                        if let Some(target) = self.map_position_at_pixel(game, point) {
                            self.open_pointer_menu(game, actor, target, point);
                        }
                    }
                    return None;
                }
                let selection = click.position.and_then(|point| {
                    let menu = self.pointer.menu.as_ref().unwrap();
                    Self::pointer_menu_row(menu, point)
                        .map(|row| (menu.entries[row].action, menu.target))
                });
                if let Some((action, target)) = selection {
                    return self.select_pointer_menu_action(game, actor, action, target);
                }
                self.close_pointer_menu();
            }
            return None;
        }

        let minimap_press = input.click.and_then(|click| {
            (click.button == PointerButton::Left)
                .then_some(click.position?)
                .and_then(|point| {
                    self.minimap_position_at_pixel(point)
                        .map(|position| (point, position))
                })
        });
        if let Some((_point, position)) = minimap_press {
            let offset = self
                .current_minimap_camera_rect()
                .map(|camera| minimap_drag_offset(camera, position))
                .unwrap_or_default();
            self.pointer.minimap_drag_offset = input.left_button_down.then_some(offset);
            self.update_pointer_hover(game, None, None);
            self.center_native_camera_on(game, minimap_drag_target(position, offset));
            return None;
        }
        if let (true, Some(offset), Some(position)) = (
            input.left_button_down,
            self.pointer.minimap_drag_offset,
            input
                .position
                .and_then(|point| self.minimap_position_at_pixel(point)),
        ) {
            self.update_pointer_hover(game, None, None);
            self.center_native_camera_on(game, minimap_drag_target(position, offset));
            return None;
        }

        let hovered = input
            .position
            .and_then(|point| self.map_position_at_pixel(game, point));
        self.update_pointer_hover(game, hovered, input.moved_at);
        if let Some(click) = input.click {
            let target = click
                .position
                .and_then(|point| self.map_position_at_pixel(game, point));
            match (click.button, click.position, target) {
                (PointerButton::Left, _, Some(target))
                    if target == game.actors.get(actor).position =>
                {
                    return self.open_character_menu(game, actor);
                }
                (PointerButton::Left, _, Some(target)) => {
                    return self.start_pointer_walk(game, actor, target);
                }
                (PointerButton::Right, Some(point), Some(target)) => {
                    self.open_pointer_menu(game, actor, target, point);
                    return None;
                }
                _ => {
                    self.pointer.walk_path.clear();
                }
            }
        }
        self.next_pointer_step(game, actor)
    }

    /// Extract the recovered keyboard accelerator from a rendered menu row.
    /// Supported forms cover the game's `(s)tart`, `a: item`, and
    /// `a - action` conventions.
    fn text_menu_key(text: &str) -> Option<KeyCode> {
        let text = text.trim_start();
        if text.starts_with("<ESC>") {
            return Some(GameKey::Escape.code());
        }
        let bytes = text.as_bytes();
        if bytes.first() == Some(&b'(') && bytes.get(2) == Some(&b')') {
            return bytes.get(1).copied().map(KeyCode::from);
        }
        let selectable_prefix = bytes.get(1) == Some(&b':') || bytes.get(1..4) == Some(b" - ");
        selectable_prefix
            .then(|| bytes.first().copied())
            .flatten()
            .map(KeyCode::from)
    }

    /// Install hit boxes over a translated text page. Selection always
    /// returns the row's original key, so mouse support cannot fork gameplay.
    fn set_modal_menu_rows(
        &mut self,
        rows: impl IntoIterator<Item = (KeyCode, String, PixelPoint)>,
        row_height: i16,
    ) {
        let rows = rows
            .into_iter()
            .map(|(key, text, text_origin)| {
                let text_width = i16::try_from(text.chars().count())
                    .unwrap_or(i16::MAX)
                    .saturating_mul(self.display.character_pixel_width);
                ModalMenuRow {
                    key,
                    text,
                    text_origin,
                    bounds: PixelRect::new(
                        text_origin.x,
                        text_origin.y,
                        text_origin.x.saturating_add(text_width.max(1)),
                        text_origin.y.saturating_add(row_height.max(1) - 1),
                    ),
                }
            })
            .collect::<Vec<_>>();
        self.pointer.modal_menu = (!rows.is_empty()).then_some(ModalMenu {
            rows,
            selected_row: None,
        });
    }

    fn modal_menu_row_at(&self, point: PixelPoint) -> Option<usize> {
        self.pointer
            .modal_menu
            .as_ref()?
            .rows
            .iter()
            .position(|row| {
                point.x >= row.bounds.left
                    && point.x <= row.bounds.right
                    && point.y >= row.bounds.top
                    && point.y <= row.bounds.bottom
            })
    }

    fn draw_modal_menu_selection(&mut self, selected_row: Option<usize>) {
        let Some(menu) = self.pointer.modal_menu.as_ref() else {
            return;
        };
        let rows = menu.rows.clone();
        let background = self.backend.background_colour();
        let highlight = if background == DosColour::BrightBlue as u8 {
            DosColour::Blue as u8
        } else {
            DosColour::BrightBlue as u8
        };
        for (index, row) in rows.iter().enumerate() {
            self.backend.fill_rectangle(
                row.bounds,
                if selected_row == Some(index) {
                    highlight
                } else {
                    background
                },
            );
            display::draw_game_text_at(
                &self.display,
                &GameState::default(),
                &mut self.backend,
                self.display.text_colour,
                row.text_origin,
                &row.text,
            );
        }
        self.pointer.modal_menu.as_mut().unwrap().selected_row = selected_row;
        self.backend.present();
    }

    /// Wait for one translated menu key while adding mouse hover/click and
    /// Up/Down/Enter navigation to the original single-letter selectors.
    fn read_modal_menu_key(&mut self) -> KeyCode {
        loop {
            if let Some(key) = self.backend.poll_key_code() {
                match GameKey::from_code(key) {
                    Some(GameKey::Up | GameKey::Down)
                        if !self
                            .pointer
                            .modal_menu
                            .as_ref()
                            .unwrap()
                            .rows
                            .iter()
                            .any(|row| row.key == key) =>
                    {
                        let menu = self.pointer.modal_menu.as_ref().unwrap();
                        let count = menu.rows.len();
                        let current = menu.selected_row.unwrap_or_else(|| {
                            if key == GameKey::Up.code() {
                                0
                            } else {
                                count - 1
                            }
                        });
                        let selected = if key == GameKey::Up.code() {
                            (current + count - 1) % count
                        } else {
                            (current + 1) % count
                        };
                        self.draw_modal_menu_selection(Some(selected));
                        continue;
                    }
                    Some(GameKey::Enter) => {
                        if let Some(row) = self
                            .pointer
                            .modal_menu
                            .as_ref()
                            .and_then(|menu| menu.selected_row)
                        {
                            let key = self.pointer.modal_menu.as_ref().unwrap().rows[row].key;
                            self.pointer.modal_menu = None;
                            return key;
                        }
                        continue;
                    }
                    _ => {
                        self.pointer.modal_menu = None;
                        return key;
                    }
                }
            }

            let input = self.backend.poll_pointer_input();
            let hovered = input
                .position
                .and_then(|point| self.modal_menu_row_at(point));
            if self
                .pointer
                .modal_menu
                .as_ref()
                .is_some_and(|menu| menu.selected_row != hovered)
            {
                self.draw_modal_menu_selection(hovered);
            }
            if let Some(click) = input.click {
                if click.button == PointerButton::Right {
                    self.pointer.modal_menu = None;
                    return GameKey::Escape.code();
                }
                if let Some(row) = click
                    .position
                    .and_then(|point| self.modal_menu_row_at(point))
                {
                    let key = self.pointer.modal_menu.as_ref().unwrap().rows[row].key;
                    self.pointer.modal_menu = None;
                    return key;
                }
            }
            self.backend.present_waiting_frame();
            self.backend.delay_ms(POINTER_DELAY_SLICE_MILLISECONDS);
        }
    }

    /// Make the original inline `(y/n)` prompts clickable without replacing
    /// their recovered message text or response keys.
    fn set_inline_prompt_menu(&mut self, line: usize, text: &str) {
        let lowercase = text.to_ascii_lowercase();
        let line_height = self.display.character_height / 2 + 5;
        let message_y = self.message_panel_y;
        let choice = |column: usize, key: KeyCode, label: &str| {
            let column = i16::try_from(column).unwrap_or(i16::MAX);
            (
                key,
                label.to_owned(),
                PixelPoint::new(
                    self.display.message_x
                        + column.saturating_mul(self.display.character_pixel_width),
                    message_y + i16::try_from(line).unwrap_or(i16::MAX) * line_height,
                ),
            )
        };
        if let Some(marker) = lowercase.find("(y/n") {
            self.set_modal_menu_rows(
                [
                    choice(marker + 1, KeyCode::from(b'y'), "y"),
                    choice(marker + 3, KeyCode::from(b'n'), "n"),
                ],
                line_height.max(1),
            );
        } else if let (Some(up), Some(down)) = (lowercase.find("upkey"), lowercase.find("downkey"))
        {
            self.set_modal_menu_rows(
                [
                    choice(up, GameKey::Up.code(), "upkey"),
                    choice(down, GameKey::Down.code(), "downkey"),
                ],
                line_height.max(1),
            );
        }
    }

    /// Modal pages that accept any key also accept a primary click; secondary
    /// click remains the universal native cancel gesture.
    fn read_pointer_aware_key(&mut self) -> KeyCode {
        loop {
            if let Some(key) = self.backend.poll_key_code() {
                return key;
            }
            let input = self.backend.poll_pointer_input();
            if let Some(click) = input.click {
                return match click.button {
                    PointerButton::Left => GameKey::Enter.code(),
                    PointerButton::Right => GameKey::Escape.code(),
                };
            }
            self.backend.present_waiting_frame();
            self.backend.delay_ms(POINTER_DELAY_SLICE_MILLISECONDS);
        }
    }

    /// Read an action direction from either the recovered arrow/corner keys
    /// or a map click. The clicked cell may be any distance away; only its
    /// compass bearing from the actor matters. A secondary click is Escape.
    fn read_player_direction(&mut self, game: &GameState, actor: Id<Actor>) -> Option<Direction> {
        MessageSink::write_message_line(self, "which direction?");
        loop {
            if let Some(key) = self.backend.poll_key_code() {
                if GameKey::from_code(key) == Some(GameKey::Escape) {
                    return None;
                }
                if let Some(direction) = commands::direction_from_input_key(key) {
                    return Some(direction);
                }
                MessageSink::write_message_line(
                    self,
                    "arrows or left click to indicate direction; <esc>/right click cancels",
                );
            }

            let input = self.backend.poll_pointer_input();
            if let Some(click) = input.click {
                if click.button == PointerButton::Right {
                    return None;
                }
                let actor_position = game.actors.get(actor).position;
                let direction = click
                    .position
                    .and_then(|point| self.map_position_at_pixel(game, point))
                    .and_then(|target| direction_toward_pointer(actor_position, target));
                if direction.is_some() {
                    return direction;
                }
                MessageSink::write_message_line(
                    self,
                    "left click a map direction; <esc>/right click cancels",
                );
            }
            self.backend.present_waiting_frame();
            self.backend.delay_ms(POINTER_DELAY_SLICE_MILLISECONDS);
        }
    }

    fn character_menu_entries(tab: CharacterMenuTab) -> &'static [CharacterMenuEntry] {
        const OVERVIEW: &[CharacterMenuEntry] = &[
            CharacterMenuEntry {
                label: "Character status",
                key: b'S' as KeyCode,
                target_player: true,
            },
            CharacterMenuEntry {
                label: "Examine player tile",
                key: b'x' as KeyCode,
                target_player: true,
            },
        ];
        const INVENTORY: &[CharacterMenuEntry] = &[
            CharacterMenuEntry {
                label: "View pack",
                key: b'i' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Get item from pack",
                key: b'g' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Pick up from floor",
                key: b'p' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Stow held item",
                key: b'P' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Drop held item",
                key: b'd' as KeyCode,
                target_player: false,
            },
        ];
        const EQUIPMENT: &[CharacterMenuEntry] = &[
            CharacterMenuEntry {
                label: "View equipment",
                key: b'e' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Wear item",
                key: b'w' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Take off item",
                key: b'T' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Appraise held item",
                key: b'W' as KeyCode,
                target_player: false,
            },
        ];
        const MAGIC: &[CharacterMenuEntry] = &[
            CharacterMenuEntry {
                label: "Cast spell",
                key: b'c' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Invoke item or ability",
                key: b'I' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Read scroll",
                key: b'R' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Zap wand",
                key: b'z' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Quaff potion",
                key: b'q' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Pray or sacrifice",
                key: b'C' as KeyCode,
                target_player: false,
            },
        ];
        const GAME: &[CharacterMenuEntry] = &[
            CharacterMenuEntry {
                label: "Options",
                key: b'O' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Save game",
                key: b'v' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Load game",
                key: b'L' as KeyCode,
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Help",
                key: GameKey::QuestionMark.code(),
                target_player: false,
            },
            CharacterMenuEntry {
                label: "Close menu",
                key: GameKey::Escape.code(),
                target_player: false,
            },
        ];
        match tab {
            CharacterMenuTab::Overview => OVERVIEW,
            CharacterMenuTab::Inventory => INVENTORY,
            CharacterMenuTab::Equipment => EQUIPMENT,
            CharacterMenuTab::Magic => MAGIC,
            CharacterMenuTab::Game => GAME,
        }
    }

    /// Draw a native player sheet whose tabs dispatch the existing recovered
    /// status, inventory, equipment, magic, and game commands.
    fn draw_character_menu_page(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        selected_tab: CharacterMenuTab,
    ) {
        // Submit the complete page once. The recovered `clear_screen` path
        // presents its blank immediately, which visibly flashes between tabs.
        self.backend.set_map_presentation(None);
        self.backend.clear_native_frame();
        display::draw_layered_viewport_border(&self.display, &mut self.backend);
        let actor_record = game.actors.get(actor);
        let name = if actor_record.name.is_empty() {
            "Player"
        } else {
            &actor_record.name
        };
        let armour = fightall::total_actor_effect(
            game,
            self,
            actor,
            EffectTagId::ArmourOrPower.id(),
            GameInt::from(actor_record.stats.armour_base),
        );
        let x = self.display.step_across;
        let line_height = self.display.step_down;
        let summary = [
            format!("CHARACTER: {name}"),
            format!(
                "Level {}   HP {}/{}   Mana {}/{}",
                actor_record.level,
                actor_record.stats.hit_points,
                actor_record.stats.maximum_hit_points,
                actor_record.stats.mana,
                actor_record.stats.maximum_mana
            ),
            format!(
                "Armor Class (AC) {armour}   Experience (EPS) {}",
                actor_record.stats.experience
            ),
        ];
        for (index, text) in summary.iter().enumerate() {
            display::draw_game_text_at(
                &self.display,
                game,
                &mut self.backend,
                self.display.text_colour,
                PixelPoint::new(x, line_height * (index as i16 + 1)),
                text,
            );
        }

        let mut modal_rows = Vec::new();
        let mut tab_x = x;
        let tab_y = line_height * 5;
        for tab in CharacterMenuTab::ALL {
            let text = format!(" {} ", tab.label());
            let width = i16::try_from(text.chars().count())
                .unwrap_or(i16::MAX)
                .saturating_mul(self.display.character_pixel_width);
            let origin = PixelPoint::new(tab_x, tab_y);
            if tab == selected_tab {
                self.backend.fill_rectangle(
                    PixelRect::new(tab_x, tab_y, tab_x + width, tab_y + line_height - 1),
                    DosColour::Blue as u8,
                );
            }
            display::draw_game_text_at(
                &self.display,
                game,
                &mut self.backend,
                self.display.text_colour,
                origin,
                &text,
            );
            modal_rows.push((tab.menu_key(), text, origin));
            tab_x = tab_x.saturating_add(width + self.display.character_pixel_width);
        }

        let entries = Self::character_menu_entries(selected_tab);
        for (index, entry) in entries.iter().enumerate() {
            let text = format!("{}: {}", char::from(entry.key as u8), entry.label);
            let origin = PixelPoint::new(x, line_height * (index as i16 + 7));
            display::draw_game_text_at(
                &self.display,
                game,
                &mut self.backend,
                self.display.text_colour,
                origin,
                &text,
            );
            modal_rows.push((entry.key, text, origin));
        }
        display::draw_game_text_at(
            &self.display,
            game,
            &mut self.backend,
            self.display.text_colour,
            PixelPoint::new(x, line_height * 15),
            "Mouse or arrows + Enter; right click/Esc closes",
        );
        self.set_modal_menu_rows(modal_rows, line_height);
        self.backend.present();
    }

    fn open_character_menu(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
    ) -> Option<PlayerPointerAction> {
        self.update_pointer_hover(game, None, None);
        self.pointer.walk_path.clear();
        let camera_geometry = self.pointer.camera_geometry;
        let fallback_backing = if let Some(geometry) = camera_geometry {
            // Native gameplay keeps the complete dungeon in a large resident
            // atlas. Full-page menus use logical window coordinates instead:
            // presenting the atlas without its camera crop would make this
            // page tiny, mostly black, and apparently unresponsive.
            self.backend.set_map_presentation(None);
            self.backend
                .resize_native_framebuffer(geometry.logical_width, geometry.logical_height);
            None
        } else {
            let bounds = self.backend.current_viewport();
            Some((bounds, self.backend.capture_image(bounds)))
        };
        let mut tab = CharacterMenuTab::Overview;
        loop {
            self.draw_character_menu_page(game, actor, tab);
            let key = self.read_modal_menu_key();
            if let Some(selected_tab) = CharacterMenuTab::from_menu_key(key) {
                tab = selected_tab;
                continue;
            }
            match GameKey::from_code(key) {
                Some(GameKey::Left) => {
                    tab = tab.shifted(-1);
                    continue;
                }
                Some(GameKey::Right) => {
                    tab = tab.shifted(1);
                    continue;
                }
                _ => {}
            }
            if let Some(geometry) = camera_geometry {
                // The framebuffer-size mismatch forces one complete atlas
                // rebuild. `apply_native_view_input` installs the camera crop
                // only after resizing and redraws the map, panels, and clock
                // before presenting, so no intermediate black frame escapes.
                self.apply_native_view_input(
                    game,
                    NativeViewInput {
                        frame_size: Some((geometry.logical_width, geometry.logical_height)),
                        ..NativeViewInput::default()
                    },
                );
            } else if let Some((bounds, backing)) = fallback_backing.as_ref() {
                self.backend
                    .blit_bgi_image(PixelPoint::new(bounds.left, bounds.top), backing);
                self.backend.present();
            }
            let entry = Self::character_menu_entries(tab)
                .iter()
                .find(|entry| entry.key == key)?;
            if entry.target_player {
                self.pointer.pending_map_target = Some(game.actors.get(actor).position);
            }
            return (entry.key != GameKey::Escape.code())
                .then_some(PlayerPointerAction::Key(entry.key));
        }
    }

    fn draw_text_page(&mut self, prompt: &str, entries: impl IntoIterator<Item = String>) {
        let entries = entries.into_iter().collect::<Vec<_>>();
        self.backend.clear_screen();
        display::draw_layered_viewport_border(&self.display, &mut self.backend);
        let x = self.display.step_across;
        let mut y = self.display.step_down;
        display::draw_game_text_at(
            &self.display,
            &GameState::default(),
            &mut self.backend,
            self.display.text_colour,
            PixelPoint::new(x, y),
            prompt,
        );
        y += self.display.step_down;
        let mut modal_rows = Vec::new();
        for entry in entries {
            let origin = PixelPoint::new(x, y);
            display::draw_game_text_at(
                &self.display,
                &GameState::default(),
                &mut self.backend,
                self.display.text_colour,
                origin,
                &entry,
            );
            if let Some(key) = Self::text_menu_key(&entry) {
                modal_rows.push((key, entry, origin));
            }
            y += self.display.step_down;
        }
        self.set_modal_menu_rows(modal_rows, self.display.step_down);
        self.backend.present();
    }

    /// Compose the recovered title menu without moving its original three
    /// lines. Difficulty and loading are native additions placed beneath it.
    fn new_game_menu_lines(difficulty: Difficulty, notice: Option<&str>) -> Vec<(i16, String)> {
        let mut lines = vec![
            (TITLE_MENU_HEADING_ROW, "QUICK MAJIK".to_owned()),
            (TITLE_MENU_START_ROW, "(s)tart the game".to_owned()),
            (TITLE_MENU_EXIT_ROW, "<ESC> out of game".to_owned()),
            (
                TITLE_MENU_DIFFICULTY_ROW,
                format!("(d)ifficulty: {}", difficulty.label()),
            ),
            (TITLE_MENU_LOAD_ROW, "(l)oad saved game".to_owned()),
        ];
        if let Some(notice) = notice {
            lines.push((TITLE_MENU_NOTICE_ROW, notice.to_owned()));
        }
        lines
    }

    /// Draw the title selector using `statview.c::setup_new_game` geometry.
    /// The prompt goes through the recovered message origin so key echo starts
    /// immediately after `Choose one > `, as it does in DOS.
    fn draw_new_game_menu(&mut self, difficulty: Difficulty, notice: Option<&str>) {
        self.backend.clear_screen();
        display::draw_layered_viewport_border(&self.display, &mut self.backend);
        let mut modal_rows = Vec::new();
        for (row, text) in Self::new_game_menu_lines(difficulty, notice) {
            let origin =
                PixelPoint::new(self.display.message_x, self.display.character_height * row);
            display::draw_game_text_at(
                &self.display,
                &GameState::default(),
                &mut self.backend,
                self.display.text_colour,
                origin,
                &text,
            );
            if let Some(key) = Self::text_menu_key(&text) {
                modal_rows.push((key, text, origin));
            }
        }
        self.set_modal_menu_rows(modal_rows, self.display.character_height);
        self.backend.render_message_line(0, TITLE_MENU_PROMPT);
        self.backend.present();
    }

    fn flash_map_glyph(&mut self, game: &GameState, position: Position, glyph: u8, _colour: u8) {
        let pixel = self.map_pixel(game, position);
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        display::draw_game_glyph_at(&self.display, game, &mut self.backend, pixel, glyph);
        self.backend.present();
        self.pointer_responsive_spin_delay(game, self.display.flash_rate);
        let restored = game.map.cell(position).screen.glyph;
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        if restored != b' ' {
            display::draw_game_glyph_at(&self.display, game, &mut self.backend, pixel, restored);
        }
        self.backend.present();
    }
}

impl RandomSource for NativeRuntime {
    fn random_below(&mut self, upper: i16) -> i16 {
        assert!(upper > 0, "random upper bound must be positive");
        i16::try_from(u32::from(self.backend.random_u16()) % upper as u32 + 1)
            .expect("a positive i16 random bound produces an i16 result")
    }
}

impl MessageSink for NativeRuntime {
    fn write_message_line(&mut self, text: &str) {
        let line_limit = usize::from(self.display.message_line_limit);
        let scroll_early = self.display.scroll_early;
        self.with_game_init_state(|state, services| {
            crate::mapall::write_message_line(
                &mut state.map,
                services,
                text,
                line_limit,
                scroll_early,
            );
        });
    }
}

impl KeyInput for NativeRuntime {
    fn read_key_code(&mut self) -> KeyCode {
        if let Some(direction) = self.pointer.pending_direction.take() {
            return gameinit::direction_key(direction);
        }
        if self.pointer.modal_menu.is_some() {
            self.read_modal_menu_key()
        } else {
            self.read_pointer_aware_key()
        }
    }
}

impl SoundSink for NativeRuntime {
    fn play_sound_effect(&mut self, effect: SoundEffect) {
        display::play_sound_effect(&self.display, &mut self.backend, effect);
    }
}

impl crate::display::OptionsBackend for NativeRuntime {
    fn clear_options_message_area(&mut self) {
        self.backend.clear_message_area();
        self.backend.present();
        self.with_game_init_state(|state, _services| {
            state.map.message_line = 0;
            state.map.last_message_length = 0;
        });
    }

    fn echo_options_key(&mut self, key: u8) {
        self.backend.echo_key(key);
        self.backend.present();
    }
}

impl PoolGameServices for NativeRuntime {
    fn gather_square_records(
        &mut self,
        game: &mut GameState,
        collected: &mut Vec<Id<EventRecord>>,
        source: Id<Actor>,
    ) {
        crate::parley::gather_square_records(game, collected, Some(source));
    }

    fn recycle_event(&mut self, game: &mut GameState, event: Id<EventRecord>) {
        gameinit::recycle_event(&mut self.game_init, game, event);
    }

    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: GameWord,
        base: GameInt,
    ) -> GameInt {
        crate::fightall::total_actor_effect(game, self, actor, effect_or_tag, base)
    }

    fn roll_dice_total(&mut self, base: GameInt, count: GameInt, faces: GameInt) -> GameInt {
        gameinit::roll_dice_total(self, base, count, faces)
    }

    fn run_item_impact_effects(
        &mut self,
        game: &mut GameState,
        effects: Option<Id<EffectRecord>>,
        tag: GameWord,
        defender: Id<Actor>,
    ) {
        let _ =
            gameinit::any_effect_handles(game, self, effects, tag, EffectContext::Actor(defender));
    }

    fn apply_material_reaction(
        &mut self,
        game: &mut GameState,
        defender: Id<Actor>,
        item: Id<Item>,
        damage: GameInt,
    ) -> GameInt {
        worldsys::apply_material_reaction(game, self, defender, item, damage)
    }

    fn remove_actor_item(&mut self, game: &mut GameState, item: Id<Item>, announce: bool) {
        self.with_fight_state(|state, services| {
            crate::fightall::remove_actor_record(state, game, services, item, announce);
        });
    }

    fn resolve_actor_attack(
        &mut self,
        game: &mut GameState,
        attacker: Id<Actor>,
        defender: Id<Actor>,
    ) -> bool {
        crate::parley::resolve_actor_attack(game, self, attacker, defender)
    }

    fn dispatch_damage_handler(
        &mut self,
        game: &mut GameState,
        defender: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        let handler = game.effects.get(effect).handler;
        let _ = crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Actor(defender),
            effect,
        );
    }

    fn intercept_damage_with_shield(
        &mut self,
        game: &mut GameState,
        defender: Id<Actor>,
        damage: GameInt,
    ) -> GameInt {
        let allocator = self.command.pool.clone();
        let mut command = std::mem::replace(
            &mut self.command,
            CommandState {
                pool: allocator,
                ..CommandState::default()
            },
        );
        let result = crate::commands::intercept_damage_with_shield(
            &mut command,
            game,
            self,
            defender,
            damage,
        );
        self.command = command;
        result
    }

    fn actor_is_visible_from(
        &mut self,
        game: &GameState,
        viewer_position: Position,
        actor: Id<Actor>,
    ) -> bool {
        CellGameServices::actor_is_visible_from(self, game, viewer_position, actor)
    }

    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
        WorldGameServices::describe_actor(self, game, actor)
    }

    fn visible_actor_reaction(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        crate::typeall::visible_actor_reaction(&mut allocator, game, self, actor);
    }

    fn create_actor_position_record(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        crate::typeall::create_actor_position_record(&mut allocator, game, self, actor);
    }

    fn destroy_actor(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        let _ = actorsys::destroy_actor(&mut allocator, game, self, actor);
    }

    fn detach_and_free_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        let mut state = self.game_init.clone();
        let _ = gameinit::detach_and_free_effect(&mut state, game, self, actor, Some(effect));
        self.game_init = state;
    }

    fn set_actor_state(&mut self, game: &mut GameState, actor: Id<Actor>, state: u8) {
        game.actors
            .get_mut(actor)
            .state_flags
            .set_exclusive_mode(state);
    }
}

impl MapGameServices for NativeRuntime {
    fn clear_message_panel(&mut self) {
        self.backend.clear_message_area();
        self.backend.present();
    }

    fn scroll_message_panel(&mut self, previous_line_width: usize) {
        self.backend.scroll_message_panel(previous_line_width);
    }

    fn clear_message_run(&mut self, column: GameInt, row: GameInt, expanded: bool) {
        let run_limit = if expanded {
            usize::from(self.display.run_limit.max(62))
        } else {
            usize::from(self.display.run_limit)
        };
        let start = usize::try_from(column.max(0)).unwrap_or_default();
        let line = usize::try_from(row.max(0)).unwrap_or_default();
        self.backend
            .clear_message_cells(start, line, run_limit.saturating_sub(start));
    }

    fn render_message_line(&mut self, line: usize, text: &str) {
        self.backend.render_message_line(line, text);
        self.set_inline_prompt_menu(line, text);
    }

    fn report_map_generation_failure(&mut self, marker: &str) -> ! {
        panic!("map generation invariant failed: {marker}")
    }
}

impl StatViewGameServices for NativeRuntime {
    fn render_status_panel_line(&mut self, game: &GameState, line: u8, text: &str) {
        let x = if let Some(geometry) = self.pointer.camera_geometry {
            let gap_after_source_edge = u32::from(self.display.panel_gap.saturating_sub(1));
            geometry.status_source_x
                + gap_after_source_edge
                    * u32::try_from(self.display.step_across.max(1)).unwrap_or(1)
        } else {
            (u32::from(game.viewport.rows) + u32::from(self.display.panel_gap))
                * u32::try_from(self.display.step_across.max(1)).unwrap_or(1)
        } as i16;
        let line_height = self.display.character_height / 2 + 5;
        let y = i16::from(line) * line_height;
        let clear_left = usize::try_from(x).unwrap_or(0);
        let frame_width = usize::from(
            self.backend
                .current_viewport()
                .left
                .abs_diff(self.backend.current_viewport().right),
        ) + 1;
        self.backend.clear_pixel_region(
            usize::try_from(y).unwrap_or(0),
            usize::try_from(y + line_height).unwrap_or(0),
            clear_left,
            frame_width,
        );
        display::draw_game_text_at(
            &self.display,
            &GameState::default(),
            &mut self.backend,
            self.display.text_colour,
            PixelPoint::new(x, y),
            text,
        );
        self.backend.present();
    }

    fn echo_input_glyph(&mut self, glyph: u8) {
        self.backend.echo_key(glyph);
        self.backend.present();
    }

    fn erase_input_glyph(&mut self) {
        let mut pen = self.backend.pen_position();
        pen.x -= self.backend.text_size(" ").0;
        self.backend.move_pen(pen);
        self.backend.draw_text(self.display.text_colour, " ");
        self.backend.move_pen(pen);
        self.backend.present();
    }

    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: GameWord,
        base: GameInt,
    ) -> GameInt {
        crate::fightall::total_actor_effect(game, self, actor, effect_or_tag, base)
    }

    fn choose_related_record(&mut self, game: &GameState, actor: Id<Actor>) -> String {
        actorsys::choose_related_record(game, self, actor)
    }

    fn render_monster_status_screen(&mut self, screen: &MonsterStatusScreen) {
        let mut lines =
            Vec::with_capacity(screen.stat_rows.len() + screen.condition_lines.len() + 6);
        for row in &screen.stat_rows {
            lines.push(format!(
                "{}: CUR/MAX {}/{}",
                row.name, row.current, row.maximum
            ));
        }
        lines.push(format!("SPECIE:    {}", screen.species));
        lines.push(format!("TYPE:      {}", screen.creature_type));
        lines.push(format!("LEVEL:     {}", screen.level));
        lines.push(format!("ALIGNMENT: {}", screen.alignment));
        lines.extend(screen.condition_lines.iter().cloned());
        lines.push(screen.continue_prompt.to_owned());
        self.draw_text_page(screen.title, lines);
    }

    fn restore_alternate_text_border(&mut self) {
        display::draw_layered_viewport_border(&self.display, &mut self.backend);
        self.backend.present();
    }

    fn enter_alternate_text_layout(&mut self) {
        display::initialize_alternate_text_layout(&mut self.display, &mut self.backend);
        self.backend.present();
    }

    fn initialize_graphics_text_layout(&mut self) {
        display::initialize_graphics_text_layout(&mut self.display, &mut self.backend);
        self.backend.present();
    }

    fn redraw_map_viewport(&mut self, game: &mut GameState) {
        self.redraw_native_map_viewport(game, true);
    }

    fn render_farewell_panel(&mut self, lines: &[&str; 6]) {
        self.draw_text_page(lines[0], lines[1..].iter().map(|line| (*line).to_owned()));
    }

    fn shutdown_and_exit(&mut self, status: i32) -> ! {
        self.backend.present();
        std::process::exit(status)
    }

    fn insert_inventory_chain(
        &mut self,
        pool: &mut PoolState,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> bool {
        menuall::insert_inventory_chain(pool, game, self, actor, item)
    }

    fn choose_pack_item(
        &mut self,
        game: &mut GameState,
        _actor: Id<Actor>,
        choices: &[Id<Item>],
    ) -> Option<Id<Item>> {
        ItemCommandGameServices::select_item_from_menu(
            self,
            game,
            "Get what from pack?",
            choices,
            true,
        )
    }

    fn clone_item_record(
        &mut self,
        pool: &mut PoolState,
        game: &mut GameState,
        source: Id<Item>,
    ) -> Id<Item> {
        menuall::clone_object_record(pool, game, source)
    }

    fn unlink_inventory_chain(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> bool {
        menuall::unlink_actor_node(game, self, actor, item)
    }

    fn run_item_tag_until_handled(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
    ) -> bool {
        gameinit::run_tag_items(game, self, Some(item), tag)
    }

    fn walk_mutating_item_effects(&mut self, game: &mut GameState, item: Id<Item>, tag: GameWord) {
        let _ = crate::itemall::walk_mutating_effects(game, self, Some(item), tag);
    }

    fn select_held_item(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Id<Item>> {
        let allocator = self.command.pool.clone();
        let mut command = std::mem::replace(
            &mut self.command,
            CommandState {
                pool: allocator,
                ..CommandState::default()
            },
        );
        let selected =
            menuall::select_held_item_by_category(&mut command.menu, game, self, actor, 0);
        self.command = command;
        selected
    }

    fn report_cell_group_failure(&mut self, code: &str) -> ! {
        panic!("cell group invariant failed: {code}")
    }
}

impl ParleyGameServices for NativeRuntime {
    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: GameWord,
        base: GameInt,
    ) -> GameInt {
        crate::fightall::total_actor_effect(game, self, actor, effect_or_tag, base)
    }

    fn dispatch_to_hit_handler(
        &mut self,
        game: &mut GameState,
        target: Id<Actor>,
        effect: Id<EffectRecord>,
        running_to_hit: GameInt,
    ) -> GameInt {
        crate::fightall::FightGameServices::dispatch_total_effect_handler(
            self,
            game,
            target,
            effect,
            running_to_hit,
        )
    }

    fn pace_after_effects(&mut self, game: &GameState, actor: Id<Actor>) -> u16 {
        crate::fightall::pace_after_effects(game, self, actor)
    }

    fn describe_related_owner(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
        let mut allocator = self.allocator();
        actorsys::describe_related_owner(&mut allocator, game, self, actor)
    }

    fn select_applicable_object(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
    ) -> Option<Id<Item>> {
        itemcmd::select_applicable_object(game, self, actor, 0)
    }

    fn item_effects_handle(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
        target: Id<Actor>,
    ) -> bool {
        gameinit::any_effect_handles(
            game,
            self,
            game.items.get(item).effects,
            tag,
            EffectContext::Actor(target),
        )
    }

    fn insert_inventory_chain(
        &mut self,
        pool: &mut PoolState,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> bool {
        menuall::insert_inventory_chain(pool, game, self, actor, item)
    }

    fn unlink_inventory_chain(&mut self, game: &mut GameState, actor: Id<Actor>, item: Id<Item>) {
        if menuall::unlink_actor_node(game, self, actor, item) {
            panic!("inventory chain does not contain item {}", item.index());
        }
    }

    fn read_text_input(&mut self) -> String {
        crate::statview::read_text_input(self)
    }

    fn try_allocate_shared_buffer(&mut self, size: usize) -> Option<Vec<u8>> {
        let mut buffer = Vec::new();
        buffer.try_reserve_exact(size).ok()?;
        buffer.resize(size, 0);
        Some(buffer)
    }

    fn report_cell_group_failure(&mut self, code: &str) -> ! {
        panic!("cell group invariant failed: {code}")
    }
}

impl CommandGameServices for NativeRuntime {
    fn read_player_direction(&mut self, game: &GameState, actor: Id<Actor>) -> Option<Direction> {
        self.pointer
            .pending_direction
            .take()
            .or_else(|| NativeRuntime::read_player_direction(self, game, actor))
    }

    fn recycle_event(&mut self, game: &mut GameState, event: Id<EventRecord>) {
        gameinit::recycle_event(&mut self.game_init, game, event);
    }

    fn report_command_invariant(&mut self, code: &str) -> ! {
        panic!("command invariant failed: {code}")
    }

    fn create_actor_attachment(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        master_variant: GameWord,
    ) {
        self.with_item_state(|state, services| {
            let _ = crate::itemall::create_actor_attachment(
                state,
                game,
                services,
                actor,
                master_variant,
            );
        });
    }

    fn dispatch_pending_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        let handler = game.effects.get(effect).handler;
        let _ = crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Actor(actor),
            effect,
        );
    }

    fn apply_definition_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        self.with_item_state(|state, services| {
            let _ = crate::itemall::apply_definition_effect(state, game, services, actor, effect);
        });
    }

    fn remove_item_record(&mut self, game: &mut GameState, item: Id<Item>, announce: bool) {
        self.with_fight_state(|state, services| {
            crate::fightall::remove_actor_record(state, game, services, item, announce);
        });
    }

    fn move_actor_along_line(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        movement: Id<EffectRecord>,
    ) {
        self.with_item_state(|state, services| {
            let _ = crate::itemall::move_actor_along_line(state, game, services, actor, movement);
        });
    }

    fn blink_visible_actor(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::navall::blink_visible_target(game, self, actor);
    }

    fn is_cga_colour(&self) -> bool {
        self.display.video_class == crate::display::VideoClass::CgaColour
    }

    fn clear_message_area(&mut self) {
        self.backend.clear_message_area();
        self.backend.present();
    }

    fn echo_command_key(&mut self, key: u8) {
        self.backend.echo_key(key);
        self.backend.present();
    }
}

impl EffectActionGameServices for NativeRuntime {
    fn create_effect_event(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
        delay: GameInt,
        callback: GameInt,
    ) {
        self.with_game_init_state(|state, _services| {
            gameinit::create_event_record(
                state,
                game,
                0,
                Some(actor),
                None,
                Some(effect),
                delay,
                crate::model::EventCallback::EffectHandler(callback),
                0,
            );
        });
    }

    fn dispatch_item_action(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        action: Id<EffectRecord>,
    ) {
        let _ = crate::typeall::dispatch_item_action(game, self, Some(actor), action);
    }

    fn choose_random_action(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) -> bool {
        let mut allocator = self.allocator();
        crate::navall::choose_random_action(&mut allocator, game, self, actor, Some(effect))
    }

    fn run_actor_ai_turn(&mut self, game: &mut GameState, actor: Id<Actor>) {
        actorsys::object_ai_turn(game, self, actor);
    }

    fn try_actor_direction_fallbacks(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool {
        let mut allocator = self.allocator();
        crate::navall::try_actor_direction_fallbacks(&mut allocator, game, self, actor, direction)
    }

    fn create_actor_position_record(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        crate::typeall::create_actor_position_record(&mut allocator, game, self, actor);
    }

    fn exchange_object(
        &mut self,
        game: &mut GameState,
        source: Id<Actor>,
        destination: Id<Actor>,
    ) -> Option<Id<Item>> {
        let mut allocator = self.allocator();
        crate::parley::exchange_object(&mut allocator, game, self, source, destination)
    }

    fn cast_spell_for(&mut self, game: &mut GameState, actor: Id<Actor>) -> bool {
        self.with_command_state(|state, services| {
            crate::commands::cast_spell(state, game, services, actor)
        })
    }

    fn get_item_from_pack(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        let _ = crate::statview::get_item_from_pack(&mut allocator, game, self, actor);
    }

    fn wear_item_for(&mut self, game: &mut GameState, actor: Id<Actor>) {
        self.with_command_state(|state, services| {
            let mut allocator = state.pool.clone();
            let _ = menuall::wear_item(&mut allocator, &mut state.menu, game, services, actor);
        });
    }

    fn take_off_item_for(&mut self, game: &mut GameState, actor: Id<Actor>) {
        self.with_command_state(|state, services| {
            let mut allocator = state.pool.clone();
            let _ = menuall::take_off_item(&mut allocator, &mut state.menu, game, services, actor);
        });
    }

    fn draw_dungeon_level_heading(&mut self, game: &GameState) {
        crate::statview::draw_dungeon_level_heading(game, self);
    }

    fn redraw_map_viewport(&mut self, game: &mut GameState, force: bool) {
        self.redraw_native_map_viewport(game, force);
    }

    fn adjust_scrolling_view(&mut self, game: &mut GameState, actor: Id<Actor>, mode: GameInt) {
        let position = game.actors.get(actor).position;
        let _ = gameinit::adjust_scrolling_view(game, self, position, 0, mode);
    }

    fn execute_cell_position_callbacks(
        &mut self,
        game: &mut GameState,
        position: Position,
        effect: Id<EffectRecord>,
    ) {
        let _ = crate::typeall::execute_cell_position_callbacks(game, self, position, effect);
    }

    fn cure_poison(&mut self, game: &mut GameState, actor: Id<Actor>, effect: Id<EffectRecord>) {
        self.with_stat_state(|state, services| {
            let _ = statall::cure_poison(state, game, services, actor, effect);
        });
    }
}

impl ItemGameServices for NativeRuntime {
    fn schedule_effect_event(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Option<Id<EffectRecord>>,
        delay: GameInt,
        callback: crate::model::EventCallback,
        argument: GameInt,
    ) {
        self.with_game_init_state(|state, _services| {
            gameinit::create_event_record(
                state,
                game,
                0,
                Some(actor),
                None,
                effect,
                delay,
                callback,
                argument,
            );
        });
    }

    fn mark_terrain_grid(&mut self, game: &mut GameState) {
        gameinit::mark_terrain_grid(game);
    }

    fn draw_hit_points(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_hit_points(game, self, actor);
    }

    fn dispatch_mutating_item_handler(
        &mut self,
        game: &mut GameState,
        handler: GameInt,
        owner: Id<Item>,
        effect: Id<EffectRecord>,
    ) -> GameInt {
        crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Item(owner),
            effect,
        )
    }

    fn run_item_effects_for_actor(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
        actor: Id<Actor>,
    ) -> bool {
        gameinit::any_effect_handles(
            game,
            self,
            game.items.get(item).effects,
            tag,
            EffectContext::Actor(actor),
        )
    }

    fn resolve_actor_collision(
        &mut self,
        game: &mut GameState,
        moving: Id<Actor>,
        occupant: Id<Actor>,
    ) {
        self.with_fight_state(|state, services| {
            let _ =
                crate::fightall::resolve_actor_collision(state, game, services, moving, occupant);
        });
    }

    fn apply_position_damage(&mut self, game: &mut GameState, actor: Id<Actor>, feature: Id<Item>) {
        self.with_fight_state(|state, services| {
            let _ = crate::fightall::apply_position_damage(state, game, services, actor, feature);
        });
    }

    fn animate_projectile_step(&mut self, game: &mut GameState, position: Position, glyph: u8) {
        self.flash_map_glyph(game, position, glyph, self.display.effect_glyph_colour);
    }

    fn record_is_in_view(&mut self, game: &GameState, actor: Id<Actor>) -> bool {
        gameinit::record_is_in_view(game, actor)
    }

    fn adjust_view_after_forced_move(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        margin: GameInt,
    ) {
        let position = game.actors.get(actor).position;
        let _ = gameinit::adjust_scrolling_view(game, self, position, 0, margin);
    }
}

impl FightGameServices for NativeRuntime {
    fn dispatch_total_effect_handler(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
        running_total: GameInt,
    ) -> GameInt {
        match game.effects.get(effect).handler {
            131 => statall::record_value_plus(game, effect, running_total),
            144 => statall::add_high_level_value(game, self, actor, effect, running_total),
            145 => statall::add_low_level_value(game, self, actor, effect, running_total),
            handler => panic!(
                "handler {handler} is not valid in the total-effect dispatcher for record {}",
                effect.index()
            ),
        }
    }

    fn place_current_linked_target(&mut self, game: &mut GameState, actor: Id<Actor>) {
        itemcmd::place_current_linked_target(game, self, actor);
    }

    fn flash_visible_impact(
        &mut self,
        game: &GameState,
        position: Position,
        true_glyph: RenderedGlyph,
        restored_character: u8,
    ) {
        let pixel = self.map_pixel(game, position);
        display::draw_game_glyph_at(
            &self.display,
            game,
            &mut self.backend,
            pixel,
            true_glyph.character,
        );
        self.backend.present();
        self.backend.spin_delay(self.display.flash_rate);
        display::draw_game_glyph_at(
            &self.display,
            game,
            &mut self.backend,
            pixel,
            restored_character,
        );
        self.backend.present();
    }

    fn blink_map_item(
        &mut self,
        game: &GameState,
        position: Position,
        glyph: u8,
        effect_coloured: bool,
    ) {
        let colour = if effect_coloured {
            self.display.effect_glyph_colour
        } else {
            0
        };
        self.flash_map_glyph(game, position, glyph, colour);
    }

    fn deep_border_colour(&self) -> u8 {
        self.display.deep_border_colour
    }
}

impl StatGameServices for NativeRuntime {
    fn apply_pool_immersion(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        source: Id<EffectRecord>,
    ) {
        let mut allocator = self.allocator();
        let _ = crate::navall::apply_pool_immersion(&mut allocator, game, self, actor, source);
    }

    fn run_leaving_handlers(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        effect: Id<EffectRecord>,
    ) {
        self.with_game_init_state(|state, services| {
            let _ = gameinit::run_leaving_handlers(state, game, services, item, Some(effect));
        });
    }
}

impl NavigationGameServices for NativeRuntime {
    fn draw_hit_points(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_hit_points(game, self, actor);
    }

    fn draw_mana(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_mana(game, self, actor);
    }

    fn refresh_actor_view_edges(&mut self, game: &mut GameState, actor: Id<Actor>) {
        crate::typeall::refresh_actor_view_edges(game, self, actor);
    }

    fn move_toward_linked_actor(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        movement: Id<EffectRecord>,
    ) {
        let mut allocator = self.allocator();
        let _ = itemcmd::move_toward_linked_actor(&mut allocator, game, self, actor, movement);
    }

    fn move_actor_along_line(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        movement: Id<EffectRecord>,
    ) {
        self.with_item_state(|state, services| {
            let _ = crate::itemall::move_actor_along_line(state, game, services, actor, movement);
        });
    }

    fn object_attempt_step(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool {
        menuall::object_attempt_step(game, self, actor, direction)
    }

    fn run_item_tag_until_handled(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: EffectTag,
    ) -> bool {
        gameinit::run_tag_items(game, self, Some(item), tag)
    }

    fn item_effects_handle(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: EffectTag,
        target: NavigationEffectTarget,
    ) -> bool {
        let context = match target {
            NavigationEffectTarget::Actor(actor) => EffectContext::Actor(actor),
            NavigationEffectTarget::Item(item) => EffectContext::Item(item),
        };
        gameinit::any_effect_handles(game, self, game.items.get(item).effects, tag, context)
    }

    fn walk_mutating_item_effects(&mut self, game: &mut GameState, item: Id<Item>, tag: EffectTag) {
        let _ = crate::itemall::walk_mutating_effects(game, self, Some(item), tag);
    }

    fn choose_inventory_item(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        wearable_only: bool,
    ) -> Option<Id<Item>> {
        self.with_command_state(|state, services| {
            menuall::select_filtered_pack_item(
                &mut state.menu,
                game,
                services,
                actor,
                if wearable_only {
                    crate::model::ItemCategoryFlags::WEARABLE_OR_EDIBLE.bits()
                } else {
                    0
                },
            )
        })
    }

    fn choose_worn_item(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Id<Item>> {
        self.with_command_state(|state, services| {
            menuall::select_held_item_by_category(&mut state.menu, game, services, actor, 0)
        })
    }

    fn choose_pin_anchor_slot(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<usize> {
        self.with_command_state(|state, services| {
            menuall::select_pin_anchor_slot(&mut state.menu, game, services, actor)
        })
    }

    fn find_free_equipment_slot(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> Option<usize> {
        menuall::find_free_equipment_slot(game, actor, item)
    }

    fn blink_map_position(&mut self, game: &GameState, glyph: u8, position: Position) {
        self.flash_map_glyph(game, position, glyph, self.display.effect_glyph_colour);
    }

    fn enter_parley_screen(&mut self) {
        display::initialize_alternate_text_layout(&mut self.display, &mut self.backend);
        self.backend.clear_screen();
    }

    fn draw_parley_menu(&mut self, title: &str, actions: &[&str]) {
        self.draw_text_page(title, actions.iter().map(|action| (*action).to_owned()));
    }

    fn restore_game_screen(&mut self) {
        display::initialize_graphics_text_layout(&mut self.display, &mut self.backend);
        self.backend.present();
    }

    fn show_random_rumor(&mut self) -> &'static str {
        crate::statview::show_random_rumor(self)
    }

    fn give_parley_change(&mut self, game: &mut GameState, actor: Id<Actor>, amount: GameInt) {
        let mut allocator = self.allocator();
        crate::parley::give_parley_change(&mut allocator, game, self, actor, amount);
    }

    fn remove_item_record(
        &mut self,
        _pool: &mut PoolState,
        game: &mut GameState,
        item: Id<Item>,
        announce: bool,
    ) {
        self.with_fight_state(|state, services| {
            crate::fightall::remove_actor_record(state, game, services, item, announce);
        });
    }
}

impl DeityGameServices for NativeRuntime {
    fn refresh_creature_panel(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::refresh_creature_panel(game, self, actor);
    }

    fn execute_cell_effect(
        &mut self,
        game: &mut GameState,
        position: Position,
        effect: EffectRecord,
    ) {
        let mut allocator = self.allocator();
        let source = allocate_pool_record(&mut allocator, game);
        *game.effects.get_mut(source) = effect;
        let _ = crate::typeall::execute_cell_position_callbacks(game, self, position, source);
        free_record_chain(&mut allocator, &mut game.effects, Some(source));
    }

    fn drop_hoard(
        &mut self,
        game: &mut GameState,
        level: GameInt,
        count: GameInt,
        position: Position,
    ) {
        worldsys::drop_hoard(game, self, level, count, position);
    }

    fn resolve_strike_damage(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: EffectRecord,
    ) {
        let mut allocator = self.allocator();
        let source = allocate_pool_record(&mut allocator, game);
        *game.effects.get_mut(source) = effect;
        self.with_item_state(|state, services| {
            let _ = crate::itemall::resolve_strike_damage(state, game, services, actor, source);
        });
        free_record_chain(&mut allocator, &mut game.effects, Some(source));
    }

    fn create_creature(&mut self, game: &mut GameState, level: GameInt) -> Option<Id<Actor>> {
        let mut allocator = self.allocator();
        actorsys::create_creature(&mut allocator, game, self, None, None, None, level)
    }

    fn find_open_position(&mut self, game: &GameState, origin: Position) -> Position {
        actorsys::find_open_position(game, self, origin).unwrap_or(origin)
    }

    fn place_actor(&mut self, game: &mut GameState, actor: Id<Actor>, position: Position) {
        crate::cellrm::add_actor_to_cell(game, self, position, actor);
    }

    fn actor_is_visible(&mut self, game: &GameState, actor: Id<Actor>) -> bool {
        game.hero.is_some_and(|hero| {
            CellGameServices::actor_is_visible_from(
                self,
                game,
                game.actors.get(hero).position,
                actor,
            )
        })
    }

    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
        WorldGameServices::describe_actor(self, game, actor)
    }

    fn choose_sacrifice(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Id<Item>> {
        itemcmd::select_applicable_object(game, self, actor, 0)
    }

    fn unlink_actor_item(&mut self, game: &mut GameState, actor: Id<Actor>, item: Id<Item>) {
        if menuall::unlink_actor_node(game, self, actor, item) {
            panic!("sacrifice item {} was not in actor inventory", item.index());
        }
    }

    fn run_item_tag(&mut self, game: &mut GameState, item: Option<Id<Item>>, tag: GameWord) {
        let _ = gameinit::run_tag_items(game, self, item, tag);
    }

    fn place_item(&mut self, game: &mut GameState, item: Id<Item>, position: Position) {
        crate::cellrm::place_on_map(game, self, Some(position), Some(item));
    }

    fn remove_actor_record(&mut self, game: &mut GameState, item: Id<Item>, announce: bool) {
        self.with_fight_state(|state, services| {
            crate::fightall::remove_actor_record(state, game, services, item, announce);
        });
    }

    fn pace_after_effects(&mut self, game: &GameState, actor: Id<Actor>) -> u16 {
        crate::fightall::pace_after_effects(game, self, actor)
    }
}

impl CellGameServices for NativeRuntime {
    fn run_item_tag(&mut self, game: &mut GameState, first_item: Id<Item>, tag: EffectTag) {
        let _ = gameinit::run_tag_items(game, self, Some(first_item), tag);
    }

    fn run_actor_tag(&mut self, game: &mut GameState, actor: Id<Actor>, tag: EffectTag) {
        gameinit::run_tag_holder(game, self, actor, tag);
    }

    fn run_effect_tag(
        &mut self,
        game: &mut GameState,
        effects: Option<Id<EffectRecord>>,
        tag: EffectTag,
        actor: Id<Actor>,
    ) {
        let _ = gameinit::any_effect_handles(game, self, effects, tag, EffectContext::Actor(actor));
    }

    fn actor_is_visible_from(
        &mut self,
        game: &GameState,
        viewer_position: Position,
        actor: Id<Actor>,
    ) -> bool {
        gameinit::find_visible_actor(game, self, viewer_position, game.actors.get(actor).position)
            .is_some()
    }

    fn can_see_coordinate(
        &mut self,
        game: &GameState,
        viewer: Id<Actor>,
        position: Position,
    ) -> bool {
        gameinit::can_see_coordinate(game, self, viewer, position)
    }

    fn position_is_in_view(&mut self, game: &GameState, position: Position) -> bool {
        gameinit::position_is_in_view(game, position)
    }

    fn map_cell_glyph(&mut self, game: &GameState, position: Position) -> RenderedGlyph {
        RenderedGlyph {
            character: worldsys::map_cell_glyph(game, self, position) as u8,
            // Map symbols use the recovered packed-glyph/tile renderer.  The
            // text colour is its sentinel for ordinary ROM-font text.
            colour: 0,
        }
    }

    fn draw_actor(
        &mut self,
        game: &GameState,
        position: Position,
        glyph: u8,
        _style: ActorDisplayStyle,
    ) {
        let pixel = self.map_pixel(game, position);
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        display::draw_game_glyph_at(&self.display, game, &mut self.backend, pixel, glyph);
        if self.pointer.hovered_cell == Some(position) {
            self.draw_pointer_hover(game, position);
        }
        self.pointer.minimap_dirty = true;
    }

    fn draw_map_cell(&mut self, game: &GameState, position: Position, glyph: RenderedGlyph) {
        let pixel = self.map_pixel(game, position);
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        if glyph.character != b' ' {
            display::draw_game_glyph_at(
                &self.display,
                game,
                &mut self.backend,
                pixel,
                glyph.character,
            );
        }
        if self.pointer.hovered_cell == Some(position) {
            self.draw_pointer_hover(game, position);
        }
        self.pointer.minimap_dirty = true;
    }
}

impl WorldGameServices for NativeRuntime {
    fn position_in_bounds(&mut self, _game: &GameState, position: Position) -> bool {
        crate::mapall::position_in_bounds(
            GameInt::from(position.row),
            GameInt::from(position.column),
        )
    }

    fn place_item(&mut self, game: &mut GameState, item: Id<Item>, position: Option<Position>) {
        crate::cellrm::place_on_map(game, self, position, Some(item));
    }

    fn can_see_coordinate(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        position: Position,
    ) -> bool {
        gameinit::can_see_coordinate(game, self, actor, position)
    }

    fn activate_special_object(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let allocator = self.effects.pool.clone();
        let mut state = std::mem::replace(
            &mut self.effects,
            EffectActionState {
                pool: allocator,
                ..EffectActionState::default()
            },
        );
        let _ = crate::effacts::activate_special_object(&mut state, game, self, actor);
        self.effects = state;
    }

    fn format_corpse_name(
        &mut self,
        game: &GameState,
        _item: Id<Item>,
        effect: Id<EffectRecord>,
    ) -> String {
        actorsys::format_corpse_name(game, effect)
    }

    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
        let mut allocator = self.allocator();
        actorsys::describe_related_owner(&mut allocator, game, self, actor)
    }

    fn apply_poison(&mut self, game: &mut GameState, actor: Id<Actor>, effect: EffectRecord) {
        let mut allocator = self.allocator();
        let source = allocate_pool_record(&mut allocator, game);
        *game.effects.get_mut(source) = effect;
        self.with_stat_state(|state, services| {
            let _ = statall::apply_poison(state, game, services, actor, source);
        });
        free_record_chain(&mut allocator, &mut game.effects, Some(source));
    }

    fn roll_dice_total(&mut self, base: GameInt, count: GameInt, faces: GameInt) -> GameInt {
        gameinit::roll_dice_total(self, base, count, faces)
    }
}

impl ActorGameServices for NativeRuntime {
    fn draw_level(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_level(game, self, actor);
    }

    fn draw_experience(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_experience(game, self, actor);
    }

    fn refresh_creature_panel(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::refresh_creature_panel(game, self, actor);
    }

    fn draw_six_line_panel(&mut self, _game: &GameState) {
        crate::statview::draw_six_line_panel(self)
    }

    fn pace_after_effects(&mut self, game: &GameState, actor: Id<Actor>) -> GameWord {
        crate::fightall::pace_after_effects(game, self, actor)
    }

    fn update_actor_rest(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        let _ = crate::navall::update_actor_rest(&mut allocator, game, self, actor);
    }

    fn update_actor_awareness(&mut self, game: &mut GameState, actor: Id<Actor>) -> bool {
        gameinit::update_actor_awareness(game, self, actor)
    }

    fn run_ai_action(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        action: Id<EffectRecord>,
    ) -> bool {
        let handler = game.effects.get(action).handler;
        crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Actor(actor),
            action,
        ) != 0
    }

    fn pick_map_target(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Position> {
        self.pointer
            .pending_map_target
            .take()
            .or_else(|| itemcmd::pick_map_target(game, self, actor))
    }
}

impl ItemCommandGameServices for NativeRuntime {
    fn render_object_menu_page(&mut self, prompt: &str, entries: &[ObjectMenuPageEntry]) {
        self.draw_text_page(
            prompt,
            entries
                .iter()
                .map(|entry| format!("{}: {}", char::from(entry.key), entry.text)),
        );
    }

    fn select_item_from_menu(
        &mut self,
        game: &mut GameState,
        prompt: &str,
        choices: &[Id<Item>],
        open_full_page_immediately: bool,
    ) -> Option<Id<Item>> {
        let allocator = self.command.pool.clone();
        let mut command = std::mem::replace(
            &mut self.command,
            CommandState {
                pool: allocator,
                ..CommandState::default()
            },
        );
        menuall::clear_screen_entries(&mut command.menu);
        for item in choices {
            menuall::add_text_list_entry(&mut command.menu, game, MenuTarget::Item(*item), None);
        }
        let selected = menuall::select_menu_list_record(
            &mut command.menu,
            game,
            self,
            prompt,
            open_full_page_immediately,
        );
        self.command = command;
        selected.map(|target| match target {
            MenuTarget::Item(item) => item,
            other => panic!("item menu returned incompatible target {other:?}"),
        })
    }

    fn select_effect_from_menu(
        &mut self,
        game: &mut GameState,
        prompt: &str,
        choices: &[Id<EffectRecord>],
        show_details: bool,
    ) -> Option<Id<EffectRecord>> {
        let allocator = self.command.pool.clone();
        let mut command = std::mem::replace(
            &mut self.command,
            CommandState {
                pool: allocator,
                ..CommandState::default()
            },
        );
        menuall::clear_screen_entries(&mut command.menu);
        for effect in choices {
            menuall::add_text_list_entry(
                &mut command.menu,
                game,
                MenuTarget::Effect(*effect),
                None,
            );
        }
        let selected =
            menuall::select_ability_from_menu(&mut command.menu, game, self, prompt, show_details);
        self.command = command;
        selected
    }

    fn echo_menu_key(&mut self, key: u8) {
        self.backend.echo_key(key);
    }

    fn target_key_ready(&mut self) -> bool {
        self.backend.key_ready()
    }

    fn begin_map_target_pointer(&mut self, game: &GameState) {
        self.pointer.target_pointer_cell = None;
        self.pointer.walk_path.clear();
        self.update_pointer_hover(game, None, None);
    }

    fn poll_map_target_pointer(&mut self, game: &GameState) -> Option<MapTargetPointerAction> {
        let input = self.backend.poll_pointer_input();
        let hovered = input
            .position
            .and_then(|point| self.map_position_at_pixel(game, point));
        self.update_pointer_hover(game, hovered, input.moved_at);
        if let Some(click) = input.click {
            match click.button {
                PointerButton::Left => {
                    if let Some(position) = click
                        .position
                        .and_then(|point| self.map_position_at_pixel(game, point))
                    {
                        self.pointer.target_pointer_cell = Some(position);
                        return Some(MapTargetPointerAction::Select(position));
                    }
                }
                PointerButton::Right => return Some(MapTargetPointerAction::Cancel),
            }
        }
        if self.pointer.target_pointer_cell != hovered {
            self.pointer.target_pointer_cell = hovered;
            return hovered.map(MapTargetPointerAction::Hover);
        }
        None
    }

    fn end_map_target_pointer(&mut self, game: &GameState) {
        self.pointer.target_pointer_cell = None;
        self.update_pointer_hover(game, None, None);
    }

    fn flash_target_cursor(&mut self, game: &GameState, position: Position) {
        self.flash_map_glyph(game, position, b'+', 0);
        self.pointer_responsive_spin_delay(game, self.display.dwell_rate);
    }

    fn redraw_map_viewport(&mut self, game: &mut GameState) {
        self.redraw_native_map_viewport(game, true);
    }

    fn run_item_tag_until_handled(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
    ) -> bool {
        gameinit::run_tag_items(game, self, Some(item), tag)
    }

    fn blink_map_position(&mut self, game: &GameState, glyph: u8, position: Position) {
        self.flash_map_glyph(game, position, glyph, self.display.effect_glyph_colour);
    }

    fn release_bound_actor(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        record: Id<EffectRecord>,
    ) {
        let allocator = self.effects.pool.clone();
        let mut state = std::mem::replace(
            &mut self.effects,
            EffectActionState {
                pool: allocator,
                ..EffectActionState::default()
            },
        );
        let _ = crate::effacts::release_bound_actor(&mut state, game, self, actor, Some(record));
        self.effects = state;
    }

    fn actor_weight(&mut self, game: &GameState, actor: Id<Actor>) -> GameInt {
        menuall::actor_weight(game, self, actor)
    }

    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: GameWord,
        base: GameInt,
    ) -> GameInt {
        crate::fightall::total_actor_effect(game, self, actor, effect_or_tag, base)
    }

    fn object_attempt_step(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool {
        menuall::object_attempt_step(game, self, actor, direction)
    }

    fn dispatch_invoke_handler(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        let handler = game.effects.get(effect).handler;
        let _ = crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Actor(actor),
            effect,
        );
    }

    fn action_blocked_message(&self) -> &str {
        "Hey! NO horsing around near my shop!"
    }
}

impl MenuGameServices for NativeRuntime {
    fn prefer_visible_menu_page(&self) -> bool {
        true
    }

    fn clear_menu_rows(&mut self, rows: usize) {
        let offset = self.native_camera_source_offset();
        for row in 1..=rows {
            for column in 0..24 {
                self.backend.blit_bgi_image(
                    PixelPoint::new(
                        offset.x + self.display.step_across * (column + 1),
                        offset.y + self.display.step_down * row as i16,
                    ),
                    &self.display.view_wipe_image,
                );
            }
        }
        self.backend.present();
    }

    fn render_menu_page(&mut self, prompt: &str, entries: &[RenderedMenuEntry]) {
        let line_height = self.display.character_height / 2 + 5;
        let offset = self.native_camera_source_offset();
        let mut modal_rows = Vec::new();
        for (index, entry) in entries.iter().enumerate() {
            let text = format!("{}{}", entry.caption, entry.detail);
            let origin = PixelPoint::new(
                offset.x + self.display.step_across,
                offset.y + self.display.step_down + line_height * (index as i16 + 1),
            );
            display::draw_game_text_at(
                &self.display,
                &GameState::default(),
                &mut self.backend,
                self.display.text_colour,
                origin,
                &text,
            );
            modal_rows.push((KeyCode::from(entry.key), text, origin));
        }
        MessageSink::write_message_line(self, prompt);
        self.set_modal_menu_rows(modal_rows, line_height);
        self.backend.present();
    }

    fn restore_menu_rows(&mut self, game: &GameState, rows: usize, saved_cells: &[Vec<u8>]) {
        let offset = self.native_camera_source_offset();
        for row in 0..rows {
            for column in 0..24 {
                let position = PixelPoint::new(
                    offset.x + self.display.step_across * (column as i16 + 1),
                    offset.y + self.display.step_down * (row as i16 + 1),
                );
                self.backend
                    .blit_bgi_image(position, &self.display.view_wipe_image);
                let glyph = saved_cells
                    .get(column)
                    .and_then(|cells| cells.get(row))
                    .copied()
                    .unwrap_or(b' ');
                if glyph != b' ' {
                    display::draw_game_glyph_at(
                        &self.display,
                        game,
                        &mut self.backend,
                        position,
                        glyph,
                    );
                }
            }
        }
        self.backend.present();
    }

    fn echo_menu_key(&mut self, key: u8) {
        self.backend.echo_key(key);
    }

    fn resolve_actor_attack(
        &mut self,
        game: &mut GameState,
        attacker: Id<Actor>,
        defender: Id<Actor>,
    ) -> bool {
        crate::parley::resolve_actor_attack(game, self, attacker, defender)
    }

    fn melee_apply_hit_damage(
        &mut self,
        game: &mut GameState,
        attacker: Id<Actor>,
        defender: Id<Actor>,
    ) {
        crate::poolmem::melee_apply_hit_damage(game, self, attacker, defender);
    }

    fn attack_speed_tier(&mut self, game: &GameState, actor: Id<Actor>) -> GameWord {
        crate::parley::attack_speed_tier(game, self, actor) as GameWord
    }

    fn scan_actor_cell_objects(&mut self, game: &mut GameState, actor: Id<Actor>) -> bool {
        crate::itemall::scan_actor_cell_objects(game, self, actor)
    }

    fn trigger_cell_transition(&mut self, game: &mut GameState, position: Position) {
        let _ = crate::itemall::trigger_cell_transition(game, self, position);
    }

    fn show_wall_collision_message(&mut self, _game: &GameState, _actor: Id<Actor>) {
        crate::mapall::show_wall_collision_message(self);
    }

    fn inspect_current_cell(&mut self, game: &mut GameState, item: Id<Item>) {
        worldsys::inspect_current_cell(game, self, Some(item));
    }

    fn start_item_flight(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
        target: Position,
    ) {
        self.with_fight_state(|state, services| {
            let _ = crate::fightall::start_item_flight(state, game, services, actor, item, target);
        });
    }

    fn refresh_actor_view_edges(&mut self, game: &mut GameState, actor: Id<Actor>) {
        crate::typeall::refresh_actor_view_edges(game, self, actor);
    }

    fn noticing_roll(&mut self, game: &GameState, position: Position) -> GameInt {
        statall::noticing_roll(game, position)
    }

    fn effective_seeing(&mut self, game: &GameState, actor: Id<Actor>) -> GameInt {
        crate::parley::effective_seeing(game, self, actor)
    }

    fn read_text_input(&mut self, maximum_bytes: usize) -> String {
        let mut text = crate::statview::read_text_input(self);
        text.truncate(maximum_bytes);
        text
    }

    fn walk_mutating_item_effects(&mut self, game: &mut GameState, item: Id<Item>, tag: GameWord) {
        let _ = crate::itemall::walk_mutating_effects(game, self, Some(item), tag);
    }

    fn check_gem_win_condition(&mut self, game: &mut GameState, _actor: Id<Actor>, item: Id<Item>) {
        let _ = worldsys::check_gem_win_condition(game, item, self);
    }

    fn show_cursed_item_message(&mut self) {
        let _ = crate::mapall::show_cursed_item_message(self);
    }

    fn apply_item_effect_to_actor(
        &mut self,
        game: &mut GameState,
        source: MenuTarget,
        _actor: Id<Actor>,
    ) {
        let item = match source {
            MenuTarget::Item(item) => item,
            other => panic!("actor-effect menu requires an item, received {other:?}"),
        };
        let Some(effect) = game.items.get(item).effects else {
            return;
        };
        self.with_item_state(|state, services| {
            let _ = crate::itemall::apply_actor_effect(state, game, services, item, effect);
        });
    }

    fn apply_mode_four_action(&mut self, game: &mut GameState, source: MenuTarget, item: Id<Item>) {
        let owner = match source {
            MenuTarget::Item(owner) => owner,
            other => panic!("mode-four action requires an item, received {other:?}"),
        };
        let _ = crate::commands::apply_mode_four_action(game, self, owner, item);
    }
}

impl GameInitServices for NativeRuntime {
    fn game_loop_should_continue(&mut self) -> bool {
        !self.backend.quit_requested()
    }

    fn initialize_graphics_resources(&mut self) {
        display::initialize_graphics_resources(&mut self.display, &mut self.backend)
            .unwrap_or_else(|error| panic!("cannot initialize native graphics resources: {error}"));
        self.configure_native_message_layout(
            gameinit::VIEW_COLUMNS as u8,
            self.backend.current_viewport().width() as u32 + 1,
        );
    }

    fn clear_screen(&mut self) {
        self.backend.clear_screen();
    }

    fn startup_delay(&mut self, milliseconds: u32) {
        let milliseconds = u16::try_from(milliseconds)
            .expect("the recovered startup delay must fit the host timer");
        self.backend.delay_ms(milliseconds);
    }

    fn seed_random_from_clock(&mut self) {
        self.seed_random_from_system_clock();
    }

    fn run_modal_wait(&mut self) {
        display::run_modal_wait(&self.display, &mut self.backend);
    }

    fn show_title_information(&mut self) {
        display::show_title_information(&self.display, &GameState::default(), &mut self.backend);
    }

    fn set_background_colour(&mut self, colour: u8) {
        self.backend.set_background_colour(colour);
    }

    fn setup_new_game(&mut self, state: &mut GameInitState, game: &mut GameState) -> bool {
        self.link_allocator(state);
        let mut difficulty = Difficulty::default();
        let mut notice = None;
        display::initialize_alternate_text_layout(&mut self.display, &mut self.backend);
        loop {
            let displayed_notice = notice.take();
            self.draw_new_game_menu(difficulty, displayed_notice.as_deref());
            let key = self.read_key_code() as u8;
            if key != GameKey::Escape.code() as u8 {
                self.backend.echo_key(key);
                self.backend.present();
            }
            match key {
                b'd' => difficulty = difficulty.next(),
                b'l' => match self.load_game_from_disk(state, game) {
                    Ok(_) => {
                        display::initialize_graphics_text_layout(
                            &mut self.display,
                            &mut self.backend,
                        );
                        Self::trace_runtime_marker("saved-game-loaded");
                        return true;
                    }
                    Err(error) => notice = Some(format!("Load failed: {error}")),
                },
                b's' => break,
                key if key == GameKey::Escape.code() as u8 => {
                    crate::statview::draw_six_line_panel(self)
                }
                _ => {}
            }
        }

        game.difficulty = difficulty;
        let pool = &mut state.map.stat.fight.item.command.pool;
        self.with_effect_state(|effects, services| {
            crate::statview::setup_new_game(pool, game, &mut effects.parley, services);
        });
        // The new-game prompt is emitted through MessageSink while this
        // translated setup call owns `state`.  Carry its canonical message
        // cursor back into that same translation-unit state before the outer
        // game loop resumes.
        state.map.message_line = self.game_init.map.message_line;
        state.map.last_message_length = self.game_init.map.last_message_length;
        self.game_init = state.clone();
        Self::trace_runtime_marker("new-game-ready");
        false
    }

    fn save_game(&mut self, state: &GameInitState, game: &GameState) -> bool {
        match self.save_game_to_disk(state, game) {
            Ok(path) => {
                self.write_message_line(&format!("game saved to {}", path.display()));
                Self::trace_runtime_marker("game-saved");
                true
            }
            Err(error) => {
                self.write_message_line(&format!("save failed: {error}"));
                false
            }
        }
    }

    fn load_game(&mut self, state: &mut GameInitState, game: &mut GameState) -> bool {
        match self.load_game_from_disk(state, game) {
            Ok(path) => {
                self.redraw_loaded_game(game);
                self.write_message_line(&format!("game loaded from {}", path.display()));
                state.map.message_line = self.game_init.map.message_line;
                state.map.last_message_length = self.game_init.map.last_message_length;
                Self::trace_runtime_marker("saved-game-loaded");
                true
            }
            Err(error) => {
                self.write_message_line(&format!("load failed: {error}"));
                false
            }
        }
    }

    fn advance_calendar_clock(&mut self, game: &mut GameState) {
        crate::deitysys::advance_calendar_clock(game, self);
    }

    fn draw_dungeon_level_heading(&mut self, game: &GameState) {
        crate::statview::draw_dungeon_level_heading(game, self);
    }

    fn refresh_creature_panel(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::refresh_creature_panel(game, self, actor);
    }

    fn generate_level_map(&mut self, state: &mut MapState, game: &mut GameState) {
        crate::mapall::generate_level_map(state, game, self);
        Self::trace_runtime_marker("level-generated");
    }

    fn create_level_fixture(
        &mut self,
        game: &mut GameState,
        kind: crate::model::TerrainFixtureKind,
    ) -> Option<Position> {
        let depth = game.dungeon_level;
        let fixture = crate::worldsys::manufacture_item(
            game,
            self,
            crate::worldsys::ItemManufactureRequest {
                item_class: ItemClass::TerrainAndFixtures as u8,
                kind: Some(kind as usize),
                variant: None,
                level: depth,
                enchantment: None,
                property_group: None,
            },
        );
        crate::cellrm::place_on_unoccupied_map(game, self, None, fixture)
    }

    fn prepare_party_for_level_transition(&mut self, game: &mut GameState, hero: Id<Actor>) {
        self.with_effect_state(|effects, services| {
            crate::parley::collect_party(&mut effects.parley, game, hero);
            crate::parley::detach_party_for_transit(&mut effects.parley, game, services);
        });
    }

    fn replant_party(&mut self, game: &mut GameState, offset: Position) {
        self.with_effect_state(|effects, services| {
            crate::parley::replant_party(
                &mut effects.parley,
                game,
                services,
                GameInt::from(offset.row),
                GameInt::from(offset.column),
            );
        });
    }

    fn refresh_actor_view_edges(&mut self, game: &mut GameState, actor: Id<Actor>) {
        crate::typeall::refresh_actor_view_edges(game, self, actor);
    }

    fn draw_hit_points(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_hit_points(game, self, actor);
    }

    fn draw_mana(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_mana(game, self, actor);
    }

    fn draw_time(&mut self, game: &GameState) {
        crate::statview::draw_time(game, self);
    }

    fn pace_after_effects(&mut self, game: &mut GameState, actor: Id<Actor>) -> GameWord {
        crate::fightall::pace_after_effects(game, self, actor)
    }

    fn effective_seeing(&mut self, game: &GameState, actor: Id<Actor>) -> GameInt {
        crate::parley::effective_seeing(game, self, actor)
    }

    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
        WorldGameServices::describe_actor(self, game, actor)
    }

    fn object_ai_turn(&mut self, game: &mut GameState, actor: Id<Actor>) {
        crate::actorsys::object_ai_turn(game, self, actor);
    }

    fn dispatch_phase_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) -> GameInt {
        let handler = game.effects.get(effect).handler;
        crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Actor(actor),
            effect,
        )
    }

    fn dispatch_pending_action(&mut self, game: &mut GameState, actor: Id<Actor>) -> GameInt {
        GameInt::from(crate::commands::apply_entity_pending_command(
            game, self, actor,
        ))
    }

    fn dispatch_event(&mut self, game: &mut GameState, event: Id<EventRecord>) -> GameInt {
        let record = game.event_records.get(event).clone();
        match record.callback {
            EventCallback::LevelPeriodic => {
                self.with_deity_state(|deities, services| {
                    crate::deitysys::deity_favor_tick(game, deities, services);
                });
                0
            }
            EventCallback::LevelDeep => GameInt::from(self.with_item_state(|state, services| {
                crate::itemall::spawn_random_single_record(state, game, services)
            })),
            EventCallback::SpellCompletion => {
                let actor = record
                    .held_actor
                    .expect("spell-completion event requires its casting actor");
                GameInt::from(crate::commands::apply_entity_pending_command(
                    game, self, actor,
                ))
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::ClearOtherFlags.id() =>
            {
                let actor = record
                    .held_actor
                    .expect("release-flags event requires an actor");
                GameInt::from(crate::itemall::clear_other_flags(
                    game,
                    actor,
                    record.integer_argument as u8,
                ))
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::DecayPositionRecord.id() =>
            {
                let effect = record
                    .held_effect
                    .expect("position-decay event requires an effect record");
                GameInt::from(self.with_fight_state(|state, services| {
                    crate::fightall::decay_position_record(state, game, services, effect)
                }))
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::UpdateDecayingRecord.id() =>
            {
                let effect = record
                    .held_effect
                    .expect("field-upkeep event requires an effect record");
                GameInt::from(self.with_fight_state(|state, services| {
                    crate::fightall::update_decaying_record(state, game, services, effect)
                }))
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::DeityFavorTick.id() =>
            {
                self.with_deity_state(|deities, services| {
                    crate::deitysys::deity_favor_tick(game, deities, services);
                });
                0
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::SpawnRandomSingleRecord.id() =>
            {
                GameInt::from(self.with_item_state(|state, services| {
                    crate::itemall::spawn_random_single_record(state, game, services)
                }))
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::UpdateTimedEffect.id() =>
            {
                let actor = record
                    .held_actor
                    .expect("timed-effect event requires an actor");
                let effect = record
                    .held_effect
                    .expect("timed-effect event requires an effect record");
                GameInt::from(self.with_item_state(|state, services| {
                    crate::itemall::update_timed_effect(
                        state,
                        game,
                        services,
                        actor,
                        effect,
                        record.integer_argument,
                    )
                }))
            }
            EventCallback::EffectHandler(handler) => {
                let effect = record
                    .held_effect
                    .unwrap_or_else(|| panic!("event handler {handler} requires an effect record"));
                let target = match (record.held_actor, record.held_item) {
                    (Some(actor), None) => ActionTarget::Actor(actor),
                    (None, Some(item)) => ActionTarget::Item(item),
                    (Some(_), Some(_)) => {
                        panic!("event handler {handler} has two incompatible owners")
                    }
                    (None, None) => {
                        panic!("event handler {handler} requires a semantic owner")
                    }
                };
                crate::typeall::TypeGameServices::dispatch_definition_handler(
                    self, game, handler, target, effect,
                )
            }
        }
    }

    fn dispatch_effect_handler(
        &mut self,
        game: &mut GameState,
        context: EffectContext,
        effect: Id<EffectRecord>,
    ) -> GameInt {
        let handler = game.effects.get(effect).handler;
        let target = match context {
            EffectContext::Actor(actor) => ActionTarget::Actor(actor),
            EffectContext::Item(item) => ActionTarget::Item(item),
        };
        crate::typeall::TypeGameServices::dispatch_definition_handler(
            self, game, handler, target, effect,
        )
    }

    fn execute_player_command(
        &mut self,
        state: &mut GameInitState,
        game: &mut GameState,
        actor: Id<Actor>,
        command: PlayerCommand,
    ) -> bool {
        let command_state = &mut state.map.stat.fight.item.command;
        let result = match command {
            PlayerCommand::NameTarget => {
                crate::commands::name_target(command_state, game, self, actor)
            }
            PlayerCommand::PickUp => {
                crate::commands::pick_up_item(command_state, game, self, actor)
            }
            PlayerCommand::Throw => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::throw_item(pool, menu, game, self, actor)
            }
            PlayerCommand::ReadScroll => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::read_scroll(pool, menu, game, self, actor)
            }
            PlayerCommand::Eat => crate::commands::eat_item(command_state, game, self, actor),
            PlayerCommand::Bash => {
                crate::commands::bash_direction(command_state, game, self, actor)
            }
            PlayerCommand::Kick => {
                crate::commands::kick_direction(command_state, game, self, actor)
            }
            PlayerCommand::Jump => crate::commands::jump_actor(command_state, game, self, actor),
            PlayerCommand::Invoke => crate::itemcmd::invoke_item_or_ability(game, self, actor),
            PlayerCommand::Wear => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::wear_item(pool, menu, game, self, actor)
            }
            PlayerCommand::Appraise => crate::itemcmd::appraise_actor(game, self, actor),
            PlayerCommand::TakeOff => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::take_off_item(pool, menu, game, self, actor)
            }
            PlayerCommand::Yell => self.with_effect_state(|effects, services| {
                let _ = effects;
                crate::effacts::yell_at_tamed_monster(game, services, actor)
            }),
            PlayerCommand::Zap => {
                crate::menuall::zap_held_wand(&mut command_state.menu, game, self, actor)
            }
            PlayerCommand::Operate => {
                crate::commands::operate_adjacent_object(command_state, game, self, actor)
            }
            PlayerCommand::Quaff => {
                crate::itemcmd::quaff_item(&mut command_state.pool, game, self, actor)
            }
            PlayerCommand::ListPack => {
                crate::menuall::list_pack(&mut command_state.menu, game, self, actor);
                false
            }
            PlayerCommand::StowHeldItem => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::stow_held_item(pool, menu, game, self, actor)
            }
            PlayerCommand::Cast => crate::commands::cast_spell(command_state, game, self, actor),
            PlayerCommand::PrayOrSacrifice => self.with_deity_state(|deities, services| {
                crate::deitysys::pray_or_sacrifice(game, deities, actor, services)
            }),
            PlayerCommand::Search => crate::commands::search_surroundings(game, self, actor),
            PlayerCommand::Examine => {
                crate::commands::examine_map_cell(command_state, game, self, actor)
            }
            PlayerCommand::MonsterStatus => {
                crate::statview::show_monster_status(&mut command_state.pool, game, self, actor);
                false
            }
            PlayerCommand::Options => {
                let mut display_state = self.display.clone();
                display::open_options_menu(&mut display_state, game, self);
                self.display = display_state;
                false
            }
            PlayerCommand::GetFromPack => {
                crate::statview::get_item_from_pack(&mut command_state.pool, game, self, actor)
            }
            PlayerCommand::ListEquipment => {
                crate::menuall::list_equipment(&mut command_state.menu, game, self, actor);
                false
            }
            PlayerCommand::Drop => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::drop_item(pool, menu, game, self, actor)
            }
            PlayerCommand::Disarm => crate::commands::disarm_trap(command_state, game, self, actor),
            PlayerCommand::Parley => {
                crate::navall::parley_with_monster(&mut command_state.pool, game, self, actor)
            }
        };
        // A command can reject the action before asking for its target (for
        // example, operating while flying). Never let that abandoned mouse
        // target leak into a later keyboard command.
        self.pointer.pending_direction = None;
        self.pointer.pending_map_target = None;
        result
    }

    fn choose_actor_direction(&mut self, game: &GameState, actor: Id<Actor>) -> Option<Direction> {
        crate::commands::choose_actor_direction(game, self, actor)
    }

    fn update_actor_directed_walk(
        &mut self,
        state: &mut GameInitState,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        let _ = crate::typeall::update_actor_directed_walk(
            &mut state.map.stat.fight.item.command.pool,
            game,
            self,
            actor,
            effect,
        );
    }

    fn object_attempt_step(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool {
        let moved = crate::menuall::object_attempt_step(game, self, actor, direction);
        Self::trace_runtime_marker("player-step-complete");
        moved
    }

    fn update_actor_rest(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut pool = self.allocator();
        let _ = crate::navall::update_actor_rest(&mut pool, game, self, actor);
        Self::trace_runtime_marker("player-rest-complete");
    }

    fn keyboard_key_ready(&mut self) -> bool {
        self.backend.key_ready()
    }

    fn poll_player_pointer(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
    ) -> Option<PlayerPointerAction> {
        self.poll_pointer_action(game, actor)
    }

    fn player_pointer_ui_active(&self) -> bool {
        self.pointer.menu.is_some()
    }

    fn cancel_player_pointer_input(&mut self, game: &GameState) {
        self.pointer.walk_path.clear();
        self.pointer.pending_direction = None;
        self.pointer.pending_map_target = None;
        self.close_pointer_menu();
        self.update_pointer_hover(game, None, None);
    }

    fn finish_player_pointer_step(&mut self, moved: bool) {
        if !moved {
            self.pointer.walk_path.clear();
        }
    }

    fn blink_player_cursor(&mut self, game: &GameState, actor: Id<Actor>) {
        let now = Instant::now();
        let Some(toggle_at) = self.pointer.player_cursor_toggle_at else {
            self.pointer.player_cursor_visible = true;
            self.pointer.player_cursor_toggle_at = Some(
                now + Duration::from_millis(u64::from(spin_delay_milliseconds(
                    self.display.dwell_rate,
                ))),
            );
            return;
        };
        if now < toggle_at {
            return;
        }

        let position = game.actors.get(actor).position;
        let pixel = self.map_pixel(game, position);
        let delay = if self.pointer.player_cursor_visible {
            self.backend
                .blit_bgi_image(pixel, &self.display.view_wipe_image);
            self.pointer.player_cursor_visible = false;
            self.display.flash_rate
        } else {
            let glyph = game.map.cell(position).screen.glyph;
            if glyph != b' ' {
                display::draw_game_glyph_at(&self.display, game, &mut self.backend, pixel, glyph);
            }
            self.pointer.player_cursor_visible = true;
            self.display.dwell_rate
        };
        if self.pointer.hovered_cell == Some(position) {
            self.draw_pointer_hover(game, position);
        }
        self.backend.present();
        self.pointer.player_cursor_toggle_at =
            Some(now + Duration::from_millis(u64::from(spin_delay_milliseconds(delay))));
    }

    fn present_completed_frame(&mut self) {
        self.backend.present();
    }

    fn clear_message_area(&mut self, state: &mut MapState) {
        crate::mapall::clear_message_area(state, self);
    }

    fn render_viewport_cell(
        &mut self,
        game: &GameState,
        screen: ViewportCell,
        map_position: Option<Position>,
        glyph: Option<u8>,
    ) {
        if let Some(geometry) = self.pointer.camera_geometry {
            self.backend
                .set_map_presentation(Some(self.map_presentation(geometry)));
        }
        let pixel = if self.pointer.camera_geometry.is_some() {
            let Some(position) = map_position else {
                // Cells beyond the finite absolute atlas have no source
                // pixels and are naturally clipped by the camera bounds.
                return;
            };
            self.map_pixel(game, position)
        } else {
            PixelPoint::new(
                (i16::from(screen.across) + 1) * self.display.step_across,
                (i16::from(screen.down) + 1) * self.display.step_down,
            )
        };
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        if let Some(glyph) = glyph {
            display::draw_game_glyph_at(&self.display, game, &mut self.backend, pixel, glyph);
        }
        if let Some(position) = map_position {
            self.pointer.minimap_dirty = true;
            if self.pointer.hovered_cell == Some(position) {
                self.draw_pointer_hover(game, position);
            }
        }
    }

    fn draw_layered_viewport_border(&mut self) {
        display::draw_layered_viewport_border(&self.display, &mut self.backend);
    }

    fn render_help_screen(&mut self, title: &str, entries: &[&str]) {
        display::initialize_alternate_text_layout(&mut self.display, &mut self.backend);
        let game = GameState::default();
        display::draw_game_text_at(
            &self.display,
            &game,
            &mut self.backend,
            self.display.text_colour,
            PixelPoint::new(self.display.message_x * 20, self.display.step_down),
            title,
        );
        for (row, pair) in entries.chunks(2).enumerate() {
            let y = self.display.character_height * row as i16
                + (self.display.character_height / 2 + 5) * 2;
            display::draw_game_text_at(
                &self.display,
                &game,
                &mut self.backend,
                self.display.text_colour,
                PixelPoint::new(self.display.message_x * 6, y),
                pair[0],
            );
            if let Some(right) = pair.get(1) {
                display::draw_game_text_at(
                    &self.display,
                    &game,
                    &mut self.backend,
                    self.display.text_colour,
                    PixelPoint::new(self.display.message_x * 32, y),
                    right,
                );
            }
        }
        self.backend.present();
    }

    fn render_continue_prompt(&mut self, prompt: &str) {
        self.backend.write_message_line(prompt);
    }

    fn terminate_game(&mut self, _game: &GameState) -> ! {
        Self::trace_runtime_marker("quit-confirmed");
        crate::statview::draw_six_line_panel(self)
    }

    fn show_victory_ending(&mut self, _game: &GameState) -> ! {
        Self::trace_runtime_marker("campaign-complete");
        crate::statview::draw_victory_panel(self)
    }

    fn out_of_memory(&mut self, message: &str) -> ! {
        panic!("native game ran out of memory: {message}")
    }

    fn report_event_failure(&mut self, code: &str) -> ! {
        panic!("deferred-event invariant failed: {code}")
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::MapGrid;

    fn known_floor_map() -> GameState {
        let mut game = GameState {
            map: MapGrid::new(20, 20),
            ..GameState::default()
        };
        for row in 1..20 {
            for column in 1..20 {
                let cell = game.map.cell_mut(Position::new(row, column));
                cell.terrain = TerrainKind::PLAIN;
                cell.screen.glyph = b'.';
            }
        }
        game
    }

    #[test]
    fn native_camera_reveals_complete_cells_as_the_window_grows() {
        let initial = native_gameplay_geometry(640, 481, 20, 20, INITIAL_NATIVE_MAP_ZOOM);
        assert_eq!((initial.logical_width, initial.logical_height), (640, 481));
        assert_eq!((initial.frame_width, initial.frame_height), (2_160, 1_160));
        assert_eq!((initial.view_rows, initial.view_columns), (25, 18));
        assert_eq!((initial.surface_rows, initial.surface_columns), (100, 50));
        assert_eq!(
            (initial.source_map_width, initial.source_map_height),
            (480, 321)
        );
        assert_eq!(initial.content_width(20), 640);

        let larger = native_gameplay_geometry(800, 500, 20, 20, INITIAL_NATIVE_MAP_ZOOM);
        assert_eq!((larger.frame_width, larger.frame_height), (2_160, 1_160));
        assert_eq!((larger.view_rows, larger.view_columns), (33, 18));
        assert_eq!((larger.surface_rows, larger.surface_columns), (100, 50));
        assert_eq!(
            (larger.source_map_width, larger.source_map_height),
            (640, 340)
        );
        assert_eq!(larger.content_width(20), 800);
    }

    #[test]
    fn native_camera_keeps_panels_and_clamps_to_the_complete_map() {
        let minimum = native_gameplay_geometry(200, 100, 20, 20, INITIAL_NATIVE_MAP_ZOOM);
        assert_eq!((minimum.frame_width, minimum.frame_height), (2_160, 1_160));
        assert_eq!((minimum.view_rows, minimum.view_columns), (9, 5));
        assert_eq!((minimum.surface_rows, minimum.surface_columns), (100, 50));

        let complete = native_gameplay_geometry(4_000, 3_000, 20, 20, INITIAL_NATIVE_MAP_ZOOM);
        assert_eq!(
            (complete.frame_width, complete.frame_height),
            (4_000, 3_000)
        );
        assert_eq!(
            (complete.view_rows, complete.view_columns),
            (gameinit::MAP_ROWS as u8, gameinit::MAP_COLUMNS as u8)
        );
        assert_eq!(
            (complete.source_map_width, complete.source_map_height),
            (2_000, 1_000)
        );
        assert_eq!(
            (
                complete.destination_map_width,
                complete.destination_map_height
            ),
            (2_000, 1_000)
        );
        assert_eq!(
            complete.destination_map_width * complete.source_map_height,
            complete.destination_map_height * complete.source_map_width,
            "a world-clamped zoom must preserve the map aspect ratio"
        );
        assert_eq!(complete.content_width(20), 2_160);
    }

    #[test]
    fn map_zoom_changes_only_the_map_crop_and_never_drops_below_one_x() {
        let one_x = native_gameplay_geometry(640, 480, 20, 20, 1.0);
        let two_x = native_gameplay_geometry(640, 480, 20, 20, 2.0);
        assert_eq!(
            (one_x.logical_width, one_x.logical_height),
            (two_x.logical_width, two_x.logical_height)
        );
        assert_eq!(
            (two_x.destination_map_width, two_x.destination_map_height),
            (one_x.destination_map_width, one_x.destination_map_height)
        );
        assert_eq!(two_x.source_map_width, one_x.source_map_width / 2);
        assert_eq!(
            (one_x.frame_width, one_x.frame_height),
            (two_x.frame_width, two_x.frame_height)
        );
        assert_eq!(
            (one_x.surface_rows, one_x.surface_columns),
            (two_x.surface_rows, two_x.surface_columns)
        );
        assert_eq!(PointerUiState::default().map_zoom, 2.0);
        assert_eq!(adjusted_map_zoom(1.0, 0.01), MINIMUM_NATIVE_MAP_ZOOM);
        assert_eq!(adjusted_map_zoom(2.0, 1.125), 2.25);
        assert_eq!(adjusted_map_zoom(4.0, 2.0), MAXIMUM_NATIVE_MAP_ZOOM);
        assert_eq!(adjusted_map_zoom(1.95, 1.02), INITIAL_NATIVE_MAP_ZOOM);
        assert_eq!(adjusted_map_zoom(2.05, 0.98), INITIAL_NATIVE_MAP_ZOOM);
        assert_eq!(adjusted_map_zoom(1.8, 1.2), INITIAL_NATIVE_MAP_ZOOM);
        assert_eq!(adjusted_map_zoom(2.0, 0.99), 1.98);
    }

    #[test]
    fn pointer_zoom_keeps_the_world_pixel_under_the_cursor() {
        let previous = MapPresentation {
            map_source: Rect::new(220, 120, 480, 320),
            map_destination: Rect::new(20, 20, 960, 640),
            status_source_x: 2_020,
            status_width: 140,
            message_source_y: 1_020,
            message_height: 140,
        };
        let next = MapPresentation {
            map_source: Rect::new(220, 120, 240, 160),
            map_destination: Rect::new(20, 20, 960, 640),
            ..previous
        };
        let origin = camera_origin_for_pointer_zoom(
            next,
            MapPointerAnchor {
                source_x: 459.5,
                source_y: 279.5,
                presentation_x: 499.0,
                presentation_y: 339.0,
            },
            PixelPoint::new(20, 20),
        )
        .expect("the cursor is over the old and new map destinations");
        assert!((origin.0 - 319.75).abs() < 0.001);
        assert!((origin.1 - 179.75).abs() < 0.001);
        assert_eq!(
            camera_origin_for_pointer_zoom(
                next,
                MapPointerAnchor {
                    source_x: 459.5,
                    source_y: 279.5,
                    presentation_x: 2_050.0,
                    presentation_y: 100.0,
                },
                PixelPoint::new(20, 20),
            ),
            None
        );
    }

    #[test]
    fn repeated_pointer_zoom_does_not_accumulate_integer_crop_drift() {
        let presentation_x = 499.0;
        let presentation_y = 339.0;
        let destination = Rect::new(20, 20, 960, 640);
        let fraction_x = (presentation_x - destination.x() as f32) / destination.width() as f32;
        let fraction_y = (presentation_y - destination.y() as f32) / destination.height() as f32;
        let atlas_origin = PixelPoint::new(20, 20);
        let mut camera_x: f32 = 200.25;
        let mut camera_y: f32 = 100.75;
        let initial_width = 480;
        let initial_height = 320;
        let expected_source_x =
            f32::from(atlas_origin.x) + camera_x + fraction_x * initial_width as f32;
        let expected_source_y =
            f32::from(atlas_origin.y) + camera_y + fraction_y * initial_height as f32;

        for step in 1..=100 {
            let source_width = initial_width - step * 2;
            let source_height = initial_height - step;
            let rendered_anchor = MapPointerAnchor {
                source_x: f32::from(atlas_origin.x)
                    + camera_x.floor()
                    + fraction_x * (source_width + 2) as f32,
                source_y: f32::from(atlas_origin.y)
                    + camera_y.floor()
                    + fraction_y * (source_height + 1) as f32,
                presentation_x,
                presentation_y,
            };
            let continuous = continuous_pointer_zoom_anchor(rendered_anchor, camera_x, camera_y);
            assert!((continuous.source_x - expected_source_x).abs() < 0.001);
            assert!((continuous.source_y - expected_source_y).abs() < 0.001);
            let next = MapPresentation {
                map_source: Rect::new(0, 0, source_width, source_height),
                map_destination: destination,
                status_source_x: 0,
                status_width: 0,
                message_source_y: 0,
                message_height: 0,
            };
            (camera_x, camera_y) =
                camera_origin_for_pointer_zoom(next, continuous, atlas_origin).unwrap();
        }
    }

    #[test]
    fn minimap_shows_only_remembered_terrain_and_the_hero() {
        let mut game = GameState {
            map: MapGrid::new(gameinit::MAP_ROWS, gameinit::MAP_COLUMNS),
            ..GameState::default()
        };
        let remembered_floor = Position::new(70, 40);
        let remembered_wall = Position::new(71, 40);
        let hero_position = Position::new(72, 40);
        game.map.cell_mut(remembered_floor).terrain = TerrainKind::FLOOR;
        game.map.cell_mut(remembered_floor).screen.glyph = b'.';
        game.map.cell_mut(remembered_wall).terrain = TerrainKind::WALL;
        game.map.cell_mut(remembered_wall).screen.glyph = b'#';
        game.map.cell_mut(hero_position).screen.glyph = b'@';
        let hero = game.actors.insert(Actor {
            position: hero_position,
            ..Actor::default()
        });
        game.hero = Some(hero);

        let pixels = native_minimap_pixels(
            &game,
            native_gameplay_geometry(640, 480, 20, 20, INITIAL_NATIVE_MAP_ZOOM),
            200.0,
            100.0,
            20.0,
            20.0,
        );
        let colour_at = |position: Position| {
            pixels[usize::from(position.column) * NATIVE_MINIMAP_WIDTH + usize::from(position.row)]
        };
        assert_eq!(colour_at(Position::new(80, 40)), DosColour::Black as u8);
        assert_eq!(colour_at(remembered_floor), DosColour::Blue as u8);
        assert_eq!(colour_at(remembered_wall), DosColour::LightGray as u8);
        assert_eq!(colour_at(hero_position), DosColour::BrightGreen as u8);
    }

    #[test]
    fn minimap_camera_outline_tracks_the_continuous_crop() {
        let geometry = native_gameplay_geometry(640, 480, 20, 20, INITIAL_NATIVE_MAP_ZOOM);
        assert_eq!(
            minimap_camera_rect(geometry, 200.0, 100.0, 20.0, 20.0),
            Rect::new(10, 5, 24, 16)
        );
    }

    #[test]
    fn minimap_clicks_map_one_to_one_and_exclude_adjacent_pixels() {
        let bounds = Rect::new(
            2_040,
            132,
            NATIVE_MINIMAP_WIDTH as u32,
            NATIVE_MINIMAP_HEIGHT as u32,
        );
        assert_eq!(
            minimap_position_from_point(bounds, PixelPoint::new(2_075, 149)),
            Some(Position::new(35, 17))
        );
        assert_eq!(
            minimap_position_from_point(bounds, PixelPoint::new(2_140, 149)),
            None
        );
        assert_eq!(
            minimap_position_from_point(bounds, PixelPoint::new(2_075, 182)),
            None
        );
    }

    #[test]
    fn minimap_drag_preserves_the_grabbed_camera_corner() {
        let camera = Rect::new(10, 5, 24, 16);
        let offset = minimap_drag_offset(camera, Position::new(10, 5));
        assert_eq!(
            offset,
            MinimapDragOffset {
                row: -12,
                column: -8
            }
        );
        assert_eq!(
            minimap_drag_target(Position::new(20, 10), offset),
            Position::new(32, 18)
        );

        assert_eq!(
            minimap_drag_offset(camera, Position::new(2, 2)),
            MinimapDragOffset::default()
        );
        assert_eq!(
            minimap_drag_target(
                Position::new(99, 49),
                MinimapDragOffset {
                    row: -12,
                    column: -8,
                },
            ),
            Position::new(99, 49)
        );
    }

    #[test]
    fn direction_prompt_click_uses_the_targets_compass_bearing() {
        let actor = Position::new(50, 25);
        assert_eq!(
            direction_toward_pointer(actor, Position::new(80, 10)),
            Some(Direction::NorthEast)
        );
        assert_eq!(
            direction_toward_pointer(actor, Position::new(10, 25)),
            Some(Direction::West)
        );
        assert_eq!(direction_toward_pointer(actor, actor), None);
    }

    #[test]
    fn pointer_path_routes_around_a_known_wall() {
        let mut game = known_floor_map();
        let origin = Position::new(10, 10);
        let target = Position::new(12, 10);
        game.map.cell_mut(Position::new(11, 10)).terrain = TerrainKind::WALL;

        let path =
            find_pointer_path(&game, origin, target).expect("a route exists around the wall");

        assert_eq!(path.front(), Some(&origin));
        assert_eq!(path.back(), Some(&target));
        assert!(!path.contains(&Position::new(11, 10)));
        assert!(path.iter().zip(path.iter().skip(1)).all(|(first, second)| {
            first.row.abs_diff(second.row) <= 1 && first.column.abs_diff(second.column) <= 1
        }));
    }

    #[test]
    fn pointer_path_does_not_cross_unexplored_cells() {
        let mut game = known_floor_map();
        let origin = Position::new(10, 10);
        let target = Position::new(12, 10);
        for row in 1..20 {
            for column in 1..20 {
                game.map.cell_mut(Position::new(row, column)).screen.glyph = b' ';
            }
        }
        game.map.cell_mut(origin).screen.glyph = b'@';
        game.map.cell_mut(target).screen.glyph = b'.';

        assert_eq!(find_pointer_path(&game, origin, target), None);
    }

    #[test]
    fn pointer_tooltips_ignore_empty_floor_and_unexplored_cells() {
        let empty_floor = MapCell {
            terrain: TerrainKind::FLOOR,
            screen: crate::model::ScreenCell {
                glyph: b'.',
                ..crate::model::ScreenCell::default()
            },
            ..MapCell::default()
        };
        let unexplored_wall = MapCell {
            terrain: TerrainKind::WALL,
            screen: crate::model::ScreenCell {
                glyph: b' ',
                ..crate::model::ScreenCell::default()
            },
            ..MapCell::default()
        };
        let explored_wall = MapCell {
            screen: crate::model::ScreenCell {
                glyph: b'#',
                ..crate::model::ScreenCell::default()
            },
            ..unexplored_wall.clone()
        };

        assert!(!pointer_cell_can_show_tooltip(&empty_floor));
        assert!(!pointer_cell_can_show_tooltip(&unexplored_wall));
        assert!(pointer_cell_can_show_tooltip(&explored_wall));
    }

    #[test]
    fn pointer_tooltips_wait_for_the_complete_hover_delay() {
        let hover_started = Instant::now();
        let deadline = hover_started + POINTER_TOOLTIP_DELAY;

        assert_eq!(POINTER_TOOLTIP_DELAY, Duration::from_millis(1_000));
        assert!(!pointer_tooltip_is_due(None, deadline));
        assert!(!pointer_tooltip_is_due(
            Some(deadline),
            deadline - Duration::from_millis(1)
        ));
        assert!(pointer_tooltip_is_due(Some(deadline), deadline));
    }

    #[test]
    fn pointer_tooltip_delay_counts_from_the_observed_sdl_motion() {
        let now = Instant::now();
        let moved_during_monster_turn = now - Duration::from_secs(4);
        let deadline = pointer_tooltip_deadline(Some(moved_during_monster_turn), now);

        assert!(pointer_tooltip_is_due(Some(deadline), now));
        assert_eq!(
            pointer_tooltip_deadline(None, now),
            now + POINTER_TOOLTIP_DELAY
        );
    }

    #[test]
    fn new_game_menu_preserves_the_recovered_dos_lines_and_rows() {
        let lines = NativeRuntime::new_game_menu_lines(Difficulty::default(), None);

        assert_eq!(lines[0], (1, "QUICK MAJIK".to_owned()));
        assert_eq!(lines[1], (3, "(s)tart the game".to_owned()));
        assert_eq!(lines[2], (5, "<ESC> out of game".to_owned()));
        assert_eq!(TITLE_MENU_PROMPT, "Choose one > ");
        assert_eq!(lines[3], (7, "(d)ifficulty: Original".to_owned()));
        assert_eq!(lines[4], (9, "(l)oad saved game".to_owned()));
    }

    #[test]
    fn native_text_menus_recognize_every_recovered_accelerator_style() {
        assert_eq!(NativeRuntime::text_menu_key("(s)tart"), Some(b's'.into()));
        assert_eq!(NativeRuntime::text_menu_key("a: sword"), Some(b'a'.into()));
        assert_eq!(NativeRuntime::text_menu_key("g - give"), Some(b'g'.into()));
        assert_eq!(
            NativeRuntime::text_menu_key("<ESC> out of game"),
            Some(GameKey::Escape.code())
        );
        assert_eq!(NativeRuntime::text_menu_key("A story line"), None);
    }

    #[test]
    fn player_character_menu_tabs_dispatch_existing_game_commands() {
        for tab in CharacterMenuTab::ALL {
            assert!(!NativeRuntime::character_menu_entries(tab).is_empty());
            assert_eq!(CharacterMenuTab::from_menu_key(tab.menu_key()), Some(tab));
        }
        let overview = NativeRuntime::character_menu_entries(CharacterMenuTab::Overview);
        assert!(overview
            .iter()
            .any(|entry| entry.key == KeyCode::from(b'S') && entry.target_player));
        let inventory = NativeRuntime::character_menu_entries(CharacterMenuTab::Inventory);
        assert!(inventory
            .iter()
            .any(|entry| entry.key == KeyCode::from(b'i')));
        let equipment = NativeRuntime::character_menu_entries(CharacterMenuTab::Equipment);
        assert!(equipment
            .iter()
            .any(|entry| entry.key == KeyCode::from(b'e')));
    }

    #[test]
    fn pointer_tooltip_wraps_words_and_marks_clipped_details() {
        assert_eq!(
            NativeRuntime::pointer_tooltip_lines(
                vec!["ancient wooden chest with iron fittings".to_owned()],
                12,
                3,
            ),
            ["ancient", "wooden chest", "...more deta"]
        );
    }

    #[test]
    fn pointer_tooltip_splits_an_oversized_recovered_token() {
        assert_eq!(
            NativeRuntime::wrap_pointer_tooltip_line("abcdefghijkl", 5),
            ["abcde", "fghij", "kl"]
        );
    }
}
