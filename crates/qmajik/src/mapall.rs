//! Direct translation of `recomp/source/mapall.c`.
//!
//! The recovered unit owns message-panel wrapping and the complete dungeon
//! generation pipeline.  The native representation operates on semantic map
//! cells and typed arena records; the DOS grid/list-table byte layout is not
//! reproduced here.  Random draws intentionally remain in recovered order so
//! a seeded service can compare complete generated maps with the C build.

use crate::actorsys::{
    create_chained_cell_entity, create_level_cell_entity, populate_level_actors, ActorGameServices,
};
use crate::campaign::{depth_contains_sapphire, unlocked_sapphire_count};
use crate::catalog_symbols::{EffectKindId, EffectTagId};
use crate::cellrm::{
    add_node_chain_to_cell, mark_square as mark_map_square, matching_cell_near_step, place_on_map,
    place_on_unoccupied_map, remove_creature_at, remove_map_cell_link, reset_square,
    set_square_kind,
};
use crate::model::{
    Direction, EffectFlags, EffectRecord, GameInt, GameState, GameWord, GemVariant, ItemClass,
    ItemFlags, Position, TerrainFixtureKind, TerrainGlyph, TerrainKind, TreasureKind,
};
use crate::platform::{GameKey, MessageSink, RandomSource, SoundEffect};
use crate::poolmem::{rebuild_related_references, PoolGameServices, PoolState};
use crate::runtime::dispatch::DefinitionHandler;
use crate::statall::{insert_node_after, make_record, StatState};
use crate::worldsys::{
    drop_hoard, manufacture_item, place_door, populate_generated_items, ItemManufactureRequest,
};

const MAP_ROWS: GameInt = 100;
const MAP_COLUMNS: GameInt = 50;
const FIRST_INTERIOR: GameInt = 1;
const LAST_INTERIOR_ROW: GameInt = 98;
const LAST_INTERIOR_COLUMN: GameInt = 48;
const LAST_MAP_ROW: GameInt = 99;
const LAST_MAP_COLUMN: GameInt = 49;

const EARLY_SCROLL_LINE: usize = 4;
const NORMAL_SCROLL_LINE: usize = 5;

const FIELD_UPKEEP_MAGNITUDE: GameInt = 167;

const CORRIDOR_SWEEP_DIRECTIONS: [u8; 10] = [0, 2, 3, 6, 1, 5, 9, 4, 7, 8];

/// Persistent data that belonged to the map translation unit in the DOS
/// executable.  Message cursor state and record allocation are semantic
/// values rather than offsets into one initialized data segment.
#[derive(Clone, Debug, Default, serde::Deserialize, serde::Serialize)]
pub struct MapState {
    /// Nested status/combat state used while generation invokes item effects.
    pub stat: StatState,
    /// Next row in the five-line scrolling message panel.
    pub message_line: usize,
    /// Width of the prior line, needed to erase stale trailing glyphs.
    pub last_message_length: usize,
}

fn pool(state: &mut MapState) -> &mut PoolState {
    &mut state.stat.fight.item.command.pool
}

/// Host operations at the boundary of the recovered map unit. Each method is
/// a concrete presentation or fatal-error action used by the native game.
pub trait MapGameServices: ActorGameServices + PoolGameServices {
    /// Clear message panel.
    fn clear_message_panel(&mut self);
    /// Move existing message rows upward and clear space for the next line.
    fn scroll_message_panel(&mut self, previous_line_width: usize);
    /// Clear message run.
    fn clear_message_run(&mut self, column: GameInt, row: GameInt, expanded: bool);
    /// Render message line.
    fn render_message_line(&mut self, line: usize, text: &str);
    /// Abort after a procedural-generation invariant cannot be satisfied.
    fn report_map_generation_failure(&mut self, marker: &str) -> !;
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Direction set used while carving one procedural dungeon vein.
pub enum VeinStyle {
    /// Permit only orthogonal movement.
    Rook,
    /// Permit only diagonal movement.
    Bishop,
    /// Permit all eight neighbouring cells.
    AllDirections,
}

fn position(row: GameInt, column: GameInt) -> Position {
    Position::new(row as u8, column as u8)
}

fn direction_from_index(index: GameInt) -> Option<Direction> {
    match index {
        1 => Some(Direction::SouthWest),
        2 => Some(Direction::South),
        3 => Some(Direction::SouthEast),
        4 => Some(Direction::West),
        6 => Some(Direction::East),
        7 => Some(Direction::NorthWest),
        8 => Some(Direction::North),
        9 => Some(Direction::NorthEast),
        _ => None,
    }
}

fn step(index: GameInt) -> (GameInt, GameInt) {
    direction_from_index(index)
        .map(|direction| (direction.row_step(), direction.column_step()))
        .unwrap_or((0, 0))
}

fn left_turn(index: GameInt) -> GameInt {
    match index {
        1 => 2,
        2 => 3,
        3 => 6,
        4 => 1,
        5 => 5,
        6 => 9,
        7 => 4,
        8 => 7,
        9 => 8,
        _ => 0,
    }
}

fn random_zero_based(services: &mut impl RandomSource, upper: GameInt) -> GameInt {
    services.random_below(upper) - 1
}

fn terrain_at(game: &GameState, row: GameInt, column: GameInt) -> TerrainKind {
    game.map.cell(position(row, column)).terrain
}

fn carve_if_not_occupied(
    state: &mut MapState,
    game: &mut GameState,
    row: GameInt,
    column: GameInt,
) {
    let at = position(row, column);
    if game.map.cell(at).terrain != TerrainKind::OCCUPIED {
        reset_square(pool(state), game, at);
    }
}

/// Wipe all five message lines below the view with the wipe tile and
/// rewind the message-line counter.
/// C: `mapall.c::clear_message_area`.
// @c-function clear_message_area
pub fn clear_message_area(state: &mut MapState, services: &mut impl MapGameServices) {
    services.clear_message_panel();
    state.message_line = 0;
    state.last_message_length = 0;
}

/// Make room for another message (MAJIK+0x0757E): on the early-scroll
/// style, hold `"<spacebar for more>"` until spacebar dismisses it and wipe
/// the whole area; otherwise lift the lower lines up one with a
/// saved-region blit and wipe the freed line.
/// C: `mapall.c::scroll_message_area`.
// @c-function scroll_message_area
pub fn scroll_message_area(
    state: &mut MapState,
    services: &mut impl MapGameServices,
    scroll_early: bool,
) {
    if scroll_early {
        loop {
            services.render_message_line(EARLY_SCROLL_LINE, "<spacebar for more>");
            if services.read_key_code() == GameKey::Space.code() {
                break;
            }
        }
        clear_message_area(state, services);
    } else {
        state.message_line = state.message_line.saturating_sub(1);
        services.scroll_message_panel(state.last_message_length);
    }
}

/// Run the wipe tile across a panel line from the given cell to the run
/// limit (MAJIK+0x0774E; the shims' draw_image_run). The 53-column
/// style widens the run to 62 past the panel limit.
/// C: `mapall.c::draw_image_run`.
// @c-function draw_image_run
pub fn draw_image_run(
    services: &mut impl MapGameServices,
    column: GameInt,
    row: GameInt,
    view_rows: GameInt,
    standard_run_width: bool,
) {
    services.clear_message_run(column, row, standard_run_width && view_rows <= column);
}

fn split_message(text: &str, line_limit: usize) -> (&str, Option<&str>) {
    if text.len() < line_limit {
        return (text, None);
    }
    let split = text
        .as_bytes()
        .get(..=line_limit.min(text.len() - 1))
        .and_then(|prefix| prefix.iter().rposition(|byte| *byte == b' '));
    split
        .map(|index| (&text[..index], Some(&text[index..])))
        .unwrap_or((text, None))
}

fn ensure_message_room(
    state: &mut MapState,
    services: &mut impl MapGameServices,
    scroll_early: bool,
) {
    let limit = if scroll_early {
        EARLY_SCROLL_LINE
    } else {
        NORMAL_SCROLL_LINE
    };
    if state.message_line == limit {
        scroll_message_area(state, services, scroll_early);
    }
}

/// Print one message line (MAJIK+0x077EB; the shims' show_message). A
/// line at or past the character limit is broken at the last space and
/// the tail printed as its own line; the area scrolls when full - at
/// line 4 on the early-scroll style, at line 5 otherwise.
/// C: `mapall.c::write_message_line`.
// @c-function write_message_line
pub fn write_message_line(
    state: &mut MapState,
    services: &mut impl MapGameServices,
    text: &str,
    line_limit: usize,
    scroll_early: bool,
) {
    let (first, continuation) = split_message(text, line_limit);
    ensure_message_room(state, services, scroll_early);
    services.render_message_line(state.message_line, first);
    state.message_line += 1;
    state.last_message_length = first.len().min(line_limit.saturating_sub(1));

    if let Some(continuation) = continuation {
        ensure_message_room(state, services, scroll_early);
        services.render_message_line(state.message_line, continuation);
        state.message_line += 1;
        state.last_message_length = continuation.len();
    }
}

/// Beep (sound effect 5) and show "You run into the wall!".
/// C: `mapall.c::show_wall_collision_message`.
// @c-function show_wall_collision_message
pub fn show_wall_collision_message(services: &mut impl MapGameServices) {
    services.play_sound_effect(SoundEffect::AlternatingNoise);
    MessageSink::write_message_line(services, "You run into the wall!");
}

/// Beep (sound effect 5) and show "The door is closed!".
/// C: `mapall.c::show_closed_door_message`.
// @c-function show_closed_door_message
pub fn show_closed_door_message(services: &mut impl MapGameServices) {
    services.play_sound_effect(SoundEffect::AlternatingNoise);
    MessageSink::write_message_line(services, "The door is closed!");
}

/// Show "A trap went off!", silently.
/// C: `mapall.c::show_triggered_trap_message`.
// @c-function show_triggered_trap_message
pub fn show_triggered_trap_message(services: &mut impl MapGameServices) {
    MessageSink::write_message_line(services, "A trap went off!");
}

/// Play sound effect 1 and report a cursed, irremovable item; answers 1
/// where the other messages answer 0.
/// C: `mapall.c::show_cursed_item_message`.
// @c-function show_cursed_item_message
pub fn show_cursed_item_message(services: &mut impl MapGameServices) -> bool {
    services.play_sound_effect(SoundEffect::CrashLayered);
    MessageSink::write_message_line(services, "it's cursed and can't be removed");
    true
}

/// The die roll everything draws from (MAJIK+0x07A53): 1..upper, and an
/// upper of nought answers 1.
/// C: `mapall.c::random_below`.
// @c-function random_below
pub fn random_below(services: &mut impl RandomSource, upper: GameInt) -> GameInt {
    services.random_below(upper)
}

/// A roll of the given width centred on base (MAJIK+0x07A8D).
/// C: `mapall.c::centred_roll`.
// @c-function centred_roll
pub fn centred_roll(services: &mut impl RandomSource, base: GameInt, width: GameInt) -> GameInt {
    services.random_below(width) + base - width / 2
}

/// Initialize a pool record's semantic fields and clear both chain links.
/// C: `mapall.c::prepare_record`.
// @c-function prepare_record
pub fn prepare_record(
    record: &mut EffectRecord,
    kind: GameWord,
    strength: GameInt,
    magnitude: GameInt,
    tag: GameWord,
    handler: GameInt,
) {
    record.kind = kind;
    record.strength = strength;
    record.magnitude = magnitude;
    record.tag = tag;
    record.handler = handler;
    record.next = None;
    record.previous = None;
}

/// The give-up path: print `"PNC!-<marker>"` through the shared buffer,
/// wait for a key, and exit.
/// C: `mapall.c::report_cell_group_failure`.
// @c-function report_cell_group_failure
pub fn report_cell_group_failure(services: &mut impl MapGameServices, name: &str) -> ! {
    MessageSink::write_message_line(services, &format!("PNC!-{name}"));
    let _ = services.read_key_code();
    services.report_map_generation_failure(name)
}

/// Test whether coordinates lie inside the playable border wall.
/// C: `mapall.c::position_in_bounds`.
// @c-function position_in_bounds
pub const fn position_in_bounds(row: GameInt, column: GameInt) -> bool {
    row >= FIRST_INTERIOR
        && row <= LAST_INTERIOR_ROW
        && column >= FIRST_INTERIOR
        && column <= LAST_INTERIOR_COLUMN
}

/// Flood the whole 100x50 grid open: mark_square marks every square
/// occupied floor (kind 2); its extra argument is ignored by the
/// callee.
/// C: `mapall.c::clear_all_cells`.
// @c-function clear_all_cells
pub fn clear_all_cells(game: &mut GameState) {
    for row in 0..MAP_ROWS {
        for column in 0..MAP_COLUMNS {
            mark_map_square(game, position(row, column));
        }
    }
}

/// Wall the border (MAJIK+0x097C6; the shims' wall_the_border, the
/// mapall TU's set_map_border_walls): write the carved-wall kind (8)
/// along all four edges. The dungeon level rides along as an extra
/// argument the callee ignores.
/// C: `mapall.c::wall_the_border`.
// @c-function wall_the_border
pub fn wall_the_border(state: &mut MapState, game: &mut GameState) {
    for row in 0..MAP_ROWS {
        set_square_kind(pool(state), game, position(row, 0), TerrainKind::WALL);
        set_square_kind(
            pool(state),
            game,
            position(row, LAST_MAP_COLUMN),
            TerrainKind::WALL,
        );
    }
    for column in 0..MAP_COLUMNS {
        set_square_kind(pool(state), game, position(0, column), TerrainKind::WALL);
        set_square_kind(
            pool(state),
            game,
            position(LAST_MAP_ROW, column),
            TerrainKind::WALL,
        );
    }
}

/// Blank the semantic screen grid and force every cell to redraw. The DOS
/// build emits this shared helper from `gameinit.c`.
pub fn clear_terrain_grid(game: &mut GameState) {
    for row in 0..MAP_ROWS {
        for column in 0..MAP_COLUMNS {
            let screen = &mut game.map.cell_mut(position(row, column)).screen;
            screen.glyph = b' ';
            screen.display_dirty = true;
        }
    }
}

/// Force every semantic screen cell to redraw without changing its glyph.
/// The DOS build emits this shared helper from `gameinit.c`.
pub fn mark_terrain_grid(game: &mut GameState) {
    for row in 0..MAP_ROWS {
        for column in 0..MAP_COLUMNS {
            game.map
                .cell_mut(position(row, column))
                .screen
                .display_dirty = true;
        }
    }
}

fn is_wall_like(terrain: TerrainKind) -> bool {
    matches!(terrain, TerrainKind::WALLED | TerrainKind::WALL)
}

/// Detect an open north/south or east/west passage through a candidate cell.
/// C: `mapall.c::map_has_opposite_open_neighbors`.
// @c-function map_has_opposite_open_neighbors
pub fn map_has_opposite_open_neighbors(game: &GameState, row: GameInt, column: GameInt) -> bool {
    (is_wall_like(terrain_at(game, row + 1, column))
        && is_wall_like(terrain_at(game, row - 1, column)))
        || (is_wall_like(terrain_at(game, row, column + 1))
            && is_wall_like(terrain_at(game, row, column - 1)))
}

/// Rewrite every kind-6 (plain) square to kind 2.
/// C: `mapall.c::normalize_map_state_six`.
// @c-function normalize_map_state_six
pub fn normalize_map_state_six(game: &mut GameState) {
    for row in 0..MAP_ROWS {
        for column in 0..MAP_COLUMNS {
            let cell = game.map.cell_mut(position(row, column));
            if cell.terrain == TerrainKind::PLAIN {
                cell.terrain = TerrainKind::OCCUPIED;
            }
        }
    }
}

/// Rewrite every kind-8 square inside the map border to kind 3.
/// C: `mapall.c::normalize_inner_map_state_eight`.
// @c-function normalize_inner_map_state_eight
pub fn normalize_inner_map_state_eight(game: &mut GameState) {
    for row in FIRST_INTERIOR..LAST_MAP_ROW {
        for column in FIRST_INTERIOR..LAST_MAP_COLUMN {
            let cell = game.map.cell_mut(position(row, column));
            if cell.terrain == TerrainKind::WALL {
                cell.terrain = TerrainKind::WALLED;
            }
        }
    }
}

/// Raze the map (MAJIK+0x095AB; the shims' raze_the_map, the mapall TU's
/// initialize_map_grid): write the walled kind (3) over every square and
/// release whatever hangs off it - the floor chain, the room-slot record
/// chain, and the creature entry, each through its own list table - then
/// let rebuild_related_references settle what pointed at them.
/// C: `mapall.c::raze_the_map`.
// @c-function raze_the_map
pub fn raze_the_map(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
) {
    for row in 0..MAP_ROWS {
        for column in 0..MAP_COLUMNS {
            let at = position(row, column);
            set_square_kind(pool(state), game, at, TerrainKind::WALLED);
            if game.map.cell(at).effects.is_some() {
                remove_map_cell_link(pool(state), game, at);
            }
            if game.map.cell(at).actor.is_some() {
                remove_creature_at(pool(state), game, services, at);
            }
        }
    }
    rebuild_related_references(pool(state), game, services, &[None]);
}

/// Choose the level's rubble glyph (MAJIK+0x0AEA5; the shims'
/// choose_rubble_glyph): a d5 picks one of the five recovered rubble glyphs
/// and stores it in the runtime presentation state. The fixture catalog stays
/// immutable; [`GameState::chosen_rubble_glyph`] is the semantic per-level
/// override used by the renderer and concealment rules.
/// C: `mapall.c::choose_rubble_glyph`.
// @c-function choose_rubble_glyph
pub fn choose_rubble_glyph(game: &mut GameState, services: &mut impl RandomSource) -> u8 {
    let glyph = TerrainGlyph::RUBBLE_CHOICES
        [(services.random_below(TerrainGlyph::RUBBLE_CHOICES.len() as GameInt) - 1) as usize]
        .code();
    game.chosen_rubble_glyph = glyph;
    glyph
}

fn mirrored_positions(
    center: Position,
    row_delta: GameInt,
    column_delta: GameInt,
) -> [Position; 4] {
    let row = GameInt::from(center.row);
    let column = GameInt::from(center.column);
    [
        position(row + row_delta, column + column_delta),
        position(row - row_delta, column + column_delta),
        position(row + row_delta, column - column_delta),
        position(row - row_delta, column - column_delta),
    ]
}

fn carve_mirrored_disk_point(
    state: &mut MapState,
    game: &mut GameState,
    center: Position,
    row_delta: GameInt,
    column_delta: GameInt,
) -> bool {
    let mut hit = false;
    for candidate in mirrored_positions(center, row_delta, column_delta) {
        let row = GameInt::from(candidate.row);
        let column = GameInt::from(candidate.column);
        if position_in_bounds(row, column) {
            if game.map.cell(candidate).terrain == TerrainKind::OCCUPIED {
                hit = true;
            }
            reset_square(pool(state), game, candidate);
        }
    }
    hit
}

/// Carve a rectangular room around a point (MAJIK+0x07F04; the mapall
/// TU's carve_random_room): each edge spreads by its own d7+2, clamped
/// to the map, and every square inside is reset to plain. Answers
/// whether any square was already marked (kind 2). A depth roll (d30
/// under the dungeon level) turns on pillar scatter: one inner square in
/// ten is written carved (kind 8) instead, which the closing passes turn
/// into a wall standing in the room.
/// C: `mapall.c::carve_random_map_rectangle`.
// @c-function carve_random_map_rectangle
pub fn carve_random_map_rectangle(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl RandomSource,
    center: Position,
) -> bool {
    const EDGE_ROLL_FACES: GameInt = 7;
    const MINIMUM_HALF_SPAN: GameInt = 2;
    const PILLAR_DENSITY_ROLL_FACES: GameInt = 30;
    const PILLAR_CELL_ROLL_FACES: GameInt = 10;

    let scatter_pillars =
        random_zero_based(services, PILLAR_DENSITY_ROLL_FACES) < game.dungeon_level;
    let center_row = GameInt::from(center.row);
    let center_column = GameInt::from(center.column);
    let maximum_row =
        (random_zero_based(services, EDGE_ROLL_FACES) + center_row + MINIMUM_HALF_SPAN)
            .min(LAST_INTERIOR_ROW);
    let minimum_row =
        (center_row - MINIMUM_HALF_SPAN - random_zero_based(services, EDGE_ROLL_FACES))
            .max(FIRST_INTERIOR);
    let maximum_column =
        (random_zero_based(services, EDGE_ROLL_FACES) + center_column + MINIMUM_HALF_SPAN)
            .min(LAST_INTERIOR_COLUMN);
    let minimum_column =
        (center_column - MINIMUM_HALF_SPAN - random_zero_based(services, EDGE_ROLL_FACES))
            .max(FIRST_INTERIOR);

    let mut found_occupied = false;
    for row in minimum_row..=maximum_row {
        for column in minimum_column..=maximum_column {
            let at = position(row, column);
            found_occupied |= game.map.cell(at).terrain == TerrainKind::OCCUPIED;
            reset_square(pool(state), game, at);
            if scatter_pillars
                && row > minimum_row
                && row < maximum_row
                && column > minimum_column
                && column < maximum_column
                && random_zero_based(services, PILLAR_CELL_ROLL_FACES) < 1
            {
                set_square_kind(pool(state), game, at, TerrainKind::WALL);
            }
        }
    }
    found_occupied
}

/// Blast a circle around a point (MAJIK+0x08063; the shims'
/// blast_wide_circle, the mapall TU's carve_circular_room). The reach is
/// four to nine squares, or ten to nineteen one time in twenty. One
/// quadrant is walked and mirrored into four - the same squared distance
/// decides all four sides - resetting every square inside to plain;
/// already-marked squares (kind 2) set the answer without stopping the
/// pass. The scatter block at the end is dead in the original: the loop
/// indices have already passed the radius when its guard is read, so it
/// can never run - but the density roll before the loops still moves the
/// shared generator on, which is why it is kept.
/// C: `mapall.c::blast_wide_circle`.
// @c-function blast_wide_circle
pub fn blast_wide_circle(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl RandomSource,
    center: Position,
) -> bool {
    const COMMON_ROLL_FACES: GameInt = 20;
    const COMMON_ROLL_UNDER: GameInt = 19;
    const COMMON_RADIUS_FACES: GameInt = 6;
    const COMMON_RADIUS_BASE: GameInt = 4;
    const RARE_RADIUS_FACES: GameInt = 10;
    const RARE_RADIUS_BASE: GameInt = 10;
    const DENSITY_ROLL_FACES: GameInt = 30;

    let radius = if random_zero_based(services, COMMON_ROLL_FACES) < COMMON_ROLL_UNDER {
        random_zero_based(services, COMMON_RADIUS_FACES) + COMMON_RADIUS_BASE
    } else {
        random_zero_based(services, RARE_RADIUS_FACES) + RARE_RADIUS_BASE
    };
    // This draw fed a dead scatter block in the recovered program.  It still
    // advances the generator and is therefore deliberately retained.
    let _would_scatter = random_zero_based(services, DENSITY_ROLL_FACES) < game.dungeon_level;
    let mut hit_something = false;
    for row_delta in 0..=radius {
        for column_delta in 0..=radius {
            if row_delta * row_delta + column_delta * column_delta <= radius * radius {
                hit_something |=
                    carve_mirrored_disk_point(state, game, center, row_delta, column_delta);
            }
        }
    }
    hit_something
}

/// Blast a circle around a point (MAJIK+0x083A2; the shims'
/// blast_circle, the mapall TU's carve_disk_with_pillars). Two passes
/// over two radii, each walking one quadrant and mirroring it into four
/// in a fixed order - every mirrored square draws, so the order is part
/// of the seed sequence. The first pass (radius d5+4, bound inclusive)
/// resets every square inside to plain, noting already-marked squares
/// (kind 2). The second rolls a smaller radius within the first less
/// three - falling back to one rather than dividing by zero - and
/// rewrites that inner circle carved (kind 8, bound exclusive: the two
/// passes really do disagree, as the original does). What is seen is
/// always at least as wide as what is rewritten.
/// C: `mapall.c::blast_circle`.
// @c-function blast_circle
pub fn blast_circle(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl RandomSource,
    center: Position,
) -> bool {
    const OUTER_RADIUS_FACES: GameInt = 5;
    const OUTER_RADIUS_BASE: GameInt = 4;
    const INNER_RADIUS_REDUCTION: GameInt = 3;

    let mut radius = random_zero_based(services, OUTER_RADIUS_FACES) + OUTER_RADIUS_BASE;
    let mut hit_something = false;
    for row_delta in 0..=radius {
        for column_delta in 0..=radius {
            if row_delta * row_delta + column_delta * column_delta <= radius * radius {
                hit_something |=
                    carve_mirrored_disk_point(state, game, center, row_delta, column_delta);
            }
        }
    }

    radius = if radius - INNER_RADIUS_REDUCTION <= 0 {
        1
    } else {
        random_zero_based(services, radius - INNER_RADIUS_REDUCTION) + 1
    };
    for row_delta in 0..radius {
        for column_delta in 0..radius {
            if row_delta * row_delta + column_delta * column_delta <= radius * radius {
                for at in mirrored_positions(center, row_delta, column_delta) {
                    if position_in_bounds(GameInt::from(at.row), GameInt::from(at.column)) {
                        set_square_kind(pool(state), game, at, TerrainKind::WALL);
                    }
                }
            }
        }
    }
    hit_something
}

/// Carve a room around a point (MAJIK+0x0869B; the shims' carve_room,
/// the mapall TU's carve_rect_room_with_block). Three passes whose draw
/// order is what makes a seed reproduce a dungeon: the widest extent -
/// four separate d6+2 draws, one per edge - is reset to plain, noting
/// any square already marked (kind 2); each edge then shrinks back by
/// its own roll; and what is left is filled carved (kind 8). The area
/// cleared is therefore always at least as large as the area carved.
/// C: `mapall.c::carve_room`.
// @c-function carve_room
pub fn carve_room(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl RandomSource,
    center: Position,
) -> bool {
    const EDGE_ROLL_FACES: GameInt = 6;
    const EDGE_BASE: GameInt = 2;

    let center_row = GameInt::from(center.row);
    let center_column = GameInt::from(center.column);
    let mut maximum_row = random_zero_based(services, EDGE_ROLL_FACES) + center_row + EDGE_BASE;
    let mut minimum_row = center_row - EDGE_BASE - random_zero_based(services, EDGE_ROLL_FACES);
    let mut maximum_column =
        random_zero_based(services, EDGE_ROLL_FACES) + center_column + EDGE_BASE;
    let mut minimum_column =
        center_column - EDGE_BASE - random_zero_based(services, EDGE_ROLL_FACES);
    let mut found_occupied = false;

    for row in minimum_row..=maximum_row {
        for column in minimum_column..=maximum_column {
            if position_in_bounds(row, column) {
                let at = position(row, column);
                found_occupied |= game.map.cell(at).terrain == TerrainKind::OCCUPIED;
                reset_square(pool(state), game, at);
            }
        }
    }

    maximum_row = maximum_row - services.random_below(maximum_row - center_row) - 1;
    minimum_row = center_row - services.random_below(center_row - minimum_row) + 1;
    maximum_column = services.random_below(maximum_column - center_column) + center_column - 1;
    minimum_column = center_column - services.random_below(center_column - minimum_column) + 1;
    for row in minimum_row..=maximum_row {
        for column in minimum_column..=maximum_column {
            if position_in_bounds(row, column) {
                set_square_kind(pool(state), game, position(row, column), TerrainKind::WALL);
            }
        }
    }
    found_occupied
}

/// Blast a small circle around a point (MAJIK+0x087E9; the shims'
/// blast_close_circle, the mapall TU's carve_small_circular_room).
/// Reach is d4+3; one quadrant is walked and mirrored into four,
/// resetting every square inside to plain and noting already-marked
/// squares (kind 2). The spread only stretches the column loop's bound -
/// the squared-distance test still cuts at the radius, so the shape
/// stays a circle - and, like the density roll, is otherwise only read
/// by the scatter block at the end, which is dead in the original: its
/// guard is read after the loop indices have passed their bounds. Both
/// rolls still move the shared generator on, which is why they are
/// kept.
/// C: `mapall.c::blast_close_circle`.
// @c-function blast_close_circle
pub fn blast_close_circle(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl RandomSource,
    center: Position,
) -> bool {
    const RADIUS_FACES: GameInt = 4;
    const RADIUS_BASE: GameInt = 3;
    const DENSITY_FACES: GameInt = 30;
    const SPREAD_FACES: GameInt = 3;
    const SPREAD_BASE: GameInt = 2;

    let radius = random_zero_based(services, RADIUS_FACES) + RADIUS_BASE;
    let _would_scatter = random_zero_based(services, DENSITY_FACES) < game.dungeon_level;
    let spread = services.random_below(SPREAD_FACES) + SPREAD_BASE;
    let mut hit_something = false;
    for row_delta in 0..=radius {
        for column_delta in 0..=spread * radius {
            if row_delta * row_delta + column_delta * column_delta <= radius * radius {
                hit_something |=
                    carve_mirrored_disk_point(state, game, center, row_delta, column_delta);
            }
        }
    }
    hit_something
}

/// Dig a corridor (MAJIK+0x08BCA; the shims' dig_corridor, the mapall
/// TU's carve_directional_wedge). Direction and size are optional: a
/// direction of nought is rolled from eighteen faces halved, and a size
/// of nought rolls the segment reach and the segment count separately
/// (d10+10 each); a given size fixes them at twice the size and the
/// size. Segment origins step in the asked direction while each segment
/// sweeps in the sub-direction the table gives, two squares shorter per
/// segment - which is what makes the dig bend. Squares already marked
/// (kind 2) set the answer and are left alone; everything else along the
/// way is reset to plain.
/// C: `mapall.c::dig_corridor`.
// @c-function dig_corridor
pub fn dig_corridor(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl RandomSource,
    start: Position,
    mut direction: GameInt,
    size: GameInt,
) -> bool {
    const RANDOM_DIRECTION_FACES: GameInt = 18;
    const RANDOM_SIZE_FACES: GameInt = 10;
    const RANDOM_SIZE_BASE: GameInt = 10;

    if direction == 0 {
        direction = services.random_below(RANDOM_DIRECTION_FACES) / 2;
    }
    let (segment_reach, segment_count) = if size != 0 {
        (size * 2, size)
    } else {
        (
            services.random_below(RANDOM_SIZE_FACES) + RANDOM_SIZE_BASE,
            services.random_below(RANDOM_SIZE_FACES) + RANDOM_SIZE_BASE,
        )
    };
    let sweep_direction = GameInt::from(CORRIDOR_SWEEP_DIRECTIONS[direction as usize]);
    let mut origin_row = GameInt::from(start.row);
    let mut origin_column = GameInt::from(start.column);
    let mut hit_something = false;

    if position_in_bounds(origin_row, origin_column) {
        hit_something |= terrain_at(game, origin_row, origin_column) == TerrainKind::OCCUPIED;
        carve_if_not_occupied(state, game, origin_row, origin_column);
    }

    let mut segment = 0;
    while segment < segment_count {
        let (sweep_row, sweep_column) = step(sweep_direction);
        let mut scan_row = origin_row + sweep_row;
        let mut scan_column = origin_column + sweep_column;
        let mut remaining = segment_reach - segment * 2;
        loop {
            remaining -= 2;
            if remaining <= 0 {
                break;
            }
            if position_in_bounds(scan_row, scan_column) {
                hit_something |= terrain_at(game, scan_row, scan_column) == TerrainKind::OCCUPIED;
                carve_if_not_occupied(state, game, scan_row, scan_column);
            }
            scan_row += sweep_row;
            scan_column += sweep_column;
        }
        let (row_step, column_step) = step(direction);
        origin_row += row_step;
        origin_column += column_step;
        if !position_in_bounds(origin_row, origin_column) {
            break;
        }
        segment += 1;
    }
    hit_something
}

/// Dig four corridors out of a point at right angles and drop a hoard
/// there (the mapall TU's carve_radial_wedges_and_scatter). The reach is
/// d5+5 and the first direction a d9 with the middle rerolled; each
/// further arm is the ring's next-of-next. The hoard (drop_hoard,
/// the dropper at 1511:172C) is level/20+1 pieces made at level+2.
/// Answers whether any arm met something already marked.
/// C: `mapall.c::place_surrounding_map_features`.
// @c-function place_surrounding_map_features
pub fn place_surrounding_map_features(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
    center: Position,
) -> bool {
    const REACH_FACES: GameInt = 5;
    const REACH_BASE: GameInt = 5;
    const DIRECTION_FACES: GameInt = 9;
    const CENTER_DIRECTION: GameInt = 5;
    const ARM_COUNT: usize = 4;
    const HOARD_LEVEL_BONUS: GameInt = 2;
    const HOARD_DEPTH_DIVISOR: GameInt = 20;

    let reach = services.random_below(REACH_FACES) + REACH_BASE;
    let mut direction = loop {
        let choice = services.random_below(DIRECTION_FACES);
        if choice != CENTER_DIRECTION {
            break choice;
        }
    };
    let mut hit_something = false;
    for _ in 0..ARM_COUNT {
        hit_something |= dig_corridor(state, game, services, center, direction, reach);
        direction = left_turn(left_turn(direction));
    }
    drop_hoard(
        game,
        services,
        game.dungeon_level + HOARD_LEVEL_BONUS,
        game.dungeon_level / HOARD_DEPTH_DIVISOR + 1,
        center,
    );
    hit_something
}

fn random_non_center_direction(services: &mut impl RandomSource) -> GameInt {
    loop {
        let direction = services.random_below(9);
        if direction != 5 {
            return direction;
        }
    }
}

/// Blast the squares around a point (MAJIK+0x08DE5; the shims'
/// blast_around, the mapall TU's carve_spoke_room). The shape is rolled:
/// the three-by-three core always goes - and is reset without a bounds
/// check, exactly as the original does it - then one coin decides
/// whether the blast runs out along the axes or the diagonals (an X or a
/// cross, never both), over a reach of d5+4. A second coin has every
/// in-bounds square throw two sparks into neighbouring squares (d9
/// direction, the middle rerolled; a spark that would land off the map
/// is rerolled rather than dropped). Already-marked squares (kind 2)
/// set the answer without being rewritten.
/// C: `mapall.c::blast_around`.
// @c-function blast_around
pub fn blast_around(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl RandomSource,
    center: Position,
) -> bool {
    const SHAPE_ROLL_FACES: GameInt = 20;
    const AXES_ROLL_UNDER: GameInt = 11;
    const SPARK_ROLL_UNDER: GameInt = 11;
    const RADIUS_ROLL_FACES: GameInt = 5;
    const RADIUS_BASE: GameInt = 4;
    const CORE_LIMIT: GameInt = 2;
    const SPARKS_PER_SQUARE: usize = 2;

    let along_axes = services.random_below(SHAPE_ROLL_FACES) >= AXES_ROLL_UNDER;
    let throws_sparks = services.random_below(SHAPE_ROLL_FACES) >= SPARK_ROLL_UNDER;
    let radius = services.random_below(RADIUS_ROLL_FACES) + RADIUS_BASE;
    let center_row = GameInt::from(center.row);
    let center_column = GameInt::from(center.column);
    let mut hit_something = false;

    for row_delta in -radius..radius {
        for column_delta in -radius..radius {
            let row = center_row + row_delta;
            let column = center_column + column_delta;
            let inside_core = column_delta < CORE_LIMIT
                && column_delta > -CORE_LIMIT
                && row_delta < CORE_LIMIT
                && row_delta > -CORE_LIMIT;
            if inside_core {
                hit_something |= terrain_at(game, row, column) == TerrainKind::OCCUPIED;
                carve_if_not_occupied(state, game, row, column);
            }
            if !position_in_bounds(row, column) {
                continue;
            }
            let on_arm = if along_axes {
                row_delta == 0 || column_delta == 0
            } else {
                row_delta.abs() == column_delta.abs()
            };
            if on_arm {
                hit_something |= terrain_at(game, row, column) == TerrainKind::OCCUPIED;
                carve_if_not_occupied(state, game, row, column);
            }
            if throws_sparks {
                for _ in 0..SPARKS_PER_SQUARE {
                    let direction = loop {
                        let candidate = random_non_center_direction(services);
                        let (row_step, column_step) = step(candidate);
                        if position_in_bounds(row + row_step, column + column_step) {
                            break candidate;
                        }
                    };
                    let (row_step, column_step) = step(direction);
                    reset_square(
                        pool(state),
                        game,
                        position(row + row_step, column + column_step),
                    );
                }
            }
        }
    }
    hit_something
}

/// Dig a corridor from start to target, stepping one square at a time
/// along the longer remaining axis (the mapall TU's
/// carve_bresenham_corridor). Carving - marking each square occupied
/// (kind 2) - only begins once the path first crosses a walled square
/// (kind 3). Doors (place_door, the placer at 1511:000D) go
/// on the first axis-flanked square, on one flanked walled square in
/// door_rarity, and on the last flanked square when the path meets
/// stop_kind and ends early. One walk in twenty also throws two sparks
/// (d9 direction, 5 rerolled) beside every carved step.
/// C: `mapall.c::generate_terrain_path`.
// @c-function generate_terrain_path
pub fn generate_terrain_path(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
    start: Position,
    target: Position,
    stop_kind: Option<TerrainKind>,
) {
    const SPARK_WALK_ROLL_FACES: GameInt = 20;
    const SPARK_WALK_ROLL_UNDER: GameInt = 2;
    const SHALLOW_LEVEL_LIMIT: GameInt = 10;
    const MIDDLE_LEVEL_LIMIT: GameInt = 20;
    const SHALLOW_DOOR_RARITY: GameInt = 200;
    const MIDDLE_DOOR_RARITY: GameInt = 400;
    const DEEP_DOOR_RARITY: GameInt = 2_000;
    const DOOR_ROLL_UNDER: GameInt = 2;
    const SPARKS_PER_STEP: usize = 2;

    let mut row = GameInt::from(start.row);
    let mut column = GameInt::from(start.column);
    let target_row = GameInt::from(target.row);
    let target_column = GameInt::from(target.column);
    if !position_in_bounds(row, column) || !position_in_bounds(target_row, target_column) {
        return;
    }
    let throws_sparks = services.random_below(SPARK_WALK_ROLL_FACES) < SPARK_WALK_ROLL_UNDER;
    let door_rarity = if game.dungeon_level < SHALLOW_LEVEL_LIMIT {
        SHALLOW_DOOR_RARITY
    } else if game.dungeon_level < MIDDLE_LEVEL_LIMIT {
        MIDDLE_DOOR_RARITY
    } else {
        DEEP_DOOR_RARITY
    };
    let mut carving = false;
    let mut flanked = None;
    let mut row_difference = target_row - row;
    let mut column_difference = target_column - column;

    while row_difference != 0 || column_difference != 0 {
        if carving && map_has_opposite_open_neighbors(game, row, column) {
            if flanked.is_none() {
                place_door(game, services, position(row, column), game.dungeon_level);
            }
            flanked = Some(position(row, column));
        }
        if carving && stop_kind.is_some_and(|kind| terrain_at(game, row, column) == kind) {
            if let Some(at) = flanked {
                place_door(game, services, at, game.dungeon_level);
            }
            return;
        }
        if !carving && terrain_at(game, row, column) == TerrainKind::WALLED {
            carving = true;
        }
        if carving
            && services.random_below(door_rarity) < DOOR_ROLL_UNDER
            && terrain_at(game, row, column) == TerrainKind::WALLED
            && map_has_opposite_open_neighbors(game, row, column)
        {
            place_door(game, services, position(row, column), game.dungeon_level);
        }
        if carving {
            mark_map_square(game, position(row, column));
        }
        if throws_sparks && carving {
            for _ in 0..SPARKS_PER_STEP {
                let direction = loop {
                    let candidate = random_non_center_direction(services);
                    let (row_step, column_step) = step(candidate);
                    if position_in_bounds(row + row_step, column + column_step) {
                        break candidate;
                    }
                };
                let (row_step, column_step) = step(direction);
                reset_square(
                    pool(state),
                    game,
                    position(row + row_step, column + column_step),
                );
            }
        }

        if column_difference == 0 || (row_difference * 2) / column_difference != 0 {
            row += row_difference.signum();
        }
        if row_difference == 0 || (column_difference * 2) / row_difference != 0 {
            column += column_difference.signum();
        }
        row_difference = target_row - row;
        column_difference = target_column - column;
    }
}

fn find_rarity(depth: GameInt) -> GameInt {
    const SHALLOW_LEVEL_LIMIT: GameInt = 10;
    const MIDDLE_LEVEL_LIMIT: GameInt = 20;
    const SHALLOW_RARITY: GameInt = 100;
    const MIDDLE_RARITY: GameInt = 200;
    const DEEP_RARITY: GameInt = 6_000;
    if depth < SHALLOW_LEVEL_LIMIT {
        SHALLOW_RARITY
    } else if depth < MIDDLE_LEVEL_LIMIT {
        MIDDLE_RARITY
    } else {
        DEEP_RARITY
    }
}

/// Carve a bouncing corridor maze (MAJIK+0x093B0; the generator's style
/// one). From (1,25) it walks runs of d20/level+1 steps, marking each
/// square occupied (kind 2) and burying a find (place_door,
/// the placer at 1511:000D) one step in 100/200/6000 by depth. Hitting
/// the border ends the run and advances the bounce direction through the
/// reflection table; after each run the walk alternates between that
/// bounce direction and a fresh roll.
/// C: `mapall.c::generate_expanding_map_paths`.
// @c-function generate_expanding_map_paths
pub fn generate_expanding_map_paths(game: &mut GameState, services: &mut impl MapGameServices) {
    const STEPS_PER_LEVEL: GameInt = 30;
    const BASE_STEPS: GameInt = 10;
    const RUN_ROLL_FACES: GameInt = 20;
    const START_ROW: GameInt = 1;
    const START_COLUMN: GameInt = 25;
    const INITIAL_DIRECTION_FACES: GameInt = 18;
    const RANDOM_DIRECTION_FACES: GameInt = 81;
    const FIND_SUCCESS_COUNT: GameInt = 2;
    const REFLECTION: [GameInt; 10] = [5, 6, 9, 8, 3, 1, 7, 2, 1, 4];

    let step_budget = game.dungeon_level * STEPS_PER_LEVEL + BASE_STEPS;
    let mut row = START_ROW;
    let mut column = START_COLUMN;
    mark_map_square(game, position(row, column));
    let mut direction = (services.random_below(INITIAL_DIRECTION_FACES) % 3) * 3;
    let mut run_length = services.random_below(RUN_ROLL_FACES) / game.dungeon_level + 1;
    let mut bounce_direction = GameInt::from(Direction::East as u8);
    let mut use_bounce = true;
    let mut steps_taken = 0;

    while steps_taken < step_budget {
        for _ in 0..run_length {
            let (row_step, column_step) = step(direction);
            let new_row = row + row_step;
            let new_column = column + column_step;
            if new_column == 0
                || new_column == LAST_MAP_COLUMN
                || new_row == 0
                || new_row == LAST_MAP_ROW
            {
                bounce_direction = REFLECTION[bounce_direction as usize];
                break;
            }
            row = new_row;
            column = new_column;
            if services.random_below(find_rarity(game.dungeon_level)) < FIND_SUCCESS_COUNT
                && terrain_at(game, row, column) != TerrainKind::PLAIN
            {
                place_door(game, services, position(row, column), game.dungeon_level);
            }
            mark_map_square(game, position(row, column));
            steps_taken += 1;
        }
        if use_bounce {
            use_bounce = false;
            direction = bounce_direction;
        } else {
            use_bounce = true;
            direction = services.random_below(RANDOM_DIRECTION_FACES) % 9;
        }
        run_length = services.random_below(RUN_ROLL_FACES) / game.dungeon_level + 1;
        steps_taken += 1;
    }
}

fn roll_vein_direction(services: &mut impl MapGameServices, style: VeinStyle) -> GameInt {
    const DIRECTION_CHOICES: GameInt = 4;
    match style {
        VeinStyle::Rook => random_zero_based(services, DIRECTION_CHOICES) * 2 + 2,
        VeinStyle::Bishop => loop {
            let direction = random_zero_based(services, DIRECTION_CHOICES) * 2 + 1;
            if direction != 5 {
                break direction;
            }
        },
        VeinStyle::AllDirections => loop {
            let direction = random_zero_based(services, 9) + 1;
            if direction != 5 {
                break direction;
            }
        },
    }
}

/// Trace a vein (MAJIK+0x09073; the shims' trace_veins): a self-avoiding
/// walk from the grid's centre (50,25) marking squares occupied until
/// the budget - level*50+100 unless a count was asked - runs out. Each
/// step is probed first (matching_cell_near_step, 0x0C5B3): a blocked step
/// marks nothing, re-rolls the direction in the caller's style, and
/// still counts. Every seventeenth blocked step in total drops the
/// walker onto a random marked square whose floor slot is empty, burying
/// a find there when the count was defaulted. A taken step marks the
/// square, rolls the level's find rarity (100/200/6000) to bury a find,
/// and re-aims three draws in ten. Styles: 1 rook-wise (even
/// directions), 2 bishop-wise (odd, middle rerolled), 3 any of the nine
/// (middle rerolled).
/// C: `mapall.c::trace_veins`.
// @c-function trace_veins
pub fn trace_veins(
    game: &mut GameState,
    services: &mut impl MapGameServices,
    style: VeinStyle,
    requested_marks: Option<GameInt>,
) {
    const STEPS_PER_LEVEL: GameInt = 50;
    const BASE_STEPS: GameInt = 100;
    const START_ROW: GameInt = 50;
    const START_COLUMN: GameInt = 25;
    const RELOCATION_AFTER: GameInt = 16;
    const RELOCATION_ROWS: GameInt = 96;
    const RELOCATION_COLUMNS: GameInt = 46;
    const RELOCATION_INSET: GameInt = 2;
    const TURN_ROLL_FACES: GameInt = 10;
    const TURN_ROLL_MAXIMUM: GameInt = 2;
    const FIND_SUCCESS_COUNT: GameInt = 2;

    let marks_budget = requested_marks.unwrap_or(game.dungeon_level * STEPS_PER_LEVEL + BASE_STEPS);
    let mut steps = 0;
    let mut blocked_steps = 0;
    let mut row = START_ROW;
    let mut column = START_COLUMN;
    let mut direction = roll_vein_direction(services, style);

    while steps < marks_budget {
        let (row_step, column_step) = step(direction);
        let candidate_row = row + row_step;
        let candidate_column = column + column_step;
        let blocked = direction_from_index(direction).is_none_or(|semantic_direction| {
            matching_cell_near_step(
                game,
                position(candidate_row, candidate_column),
                semantic_direction,
                TerrainKind::OCCUPIED,
            )
        });
        if blocked {
            direction = roll_vein_direction(services, style);
            blocked_steps += 1;
            if blocked_steps > RELOCATION_AFTER {
                blocked_steps = 0;
                loop {
                    row = random_zero_based(services, RELOCATION_ROWS) + RELOCATION_INSET;
                    column = random_zero_based(services, RELOCATION_COLUMNS) + RELOCATION_INSET;
                    let at = position(row, column);
                    if game.map.cell(at).terrain == TerrainKind::OCCUPIED
                        && game.map.cell(at).floor_items.is_none()
                    {
                        break;
                    }
                }
                if requested_marks.is_none() && terrain_at(game, row, column) != TerrainKind::PLAIN
                {
                    place_door(game, services, position(row, column), game.dungeon_level);
                }
            }
        } else {
            row = candidate_row;
            column = candidate_column;
            mark_map_square(game, position(row, column));
            if services.random_below(find_rarity(game.dungeon_level)) < FIND_SUCCESS_COUNT
                && terrain_at(game, row, column) != TerrainKind::PLAIN
            {
                place_door(game, services, position(row, column), game.dungeon_level);
            }
            if random_zero_based(services, TURN_ROLL_FACES) <= TURN_ROLL_MAXIMUM {
                direction = roll_vein_direction(services, style);
            }
        }
        steps += 1;
    }
}

/// Wall an eleven-by-eleven enclosure around a point (MAJIK+0x099E4; the
/// shims' wall_enclosure): the outer box is written walled (kind 3) and
/// the nine-by-nine inside reset to plain, so the wall that remains is
/// the one-square ring between them; carved squares (kind 8) are left
/// alone by both passes. On the first dungeon level only, an entrance
/// (place_door, the placer at 1511:000D) lands in the middle
/// of a side wall - column plus five when entrance_side is nought, minus
/// five otherwise.
/// C: `mapall.c::wall_enclosure`.
// @c-function wall_enclosure
pub fn wall_enclosure(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
    center: Position,
    entrance_on_right: bool,
) {
    const OUTER_RADIUS: GameInt = 5;
    const INNER_RADIUS: GameInt = 4;
    let center_row = GameInt::from(center.row);
    let center_column = GameInt::from(center.column);
    for row in center_row - OUTER_RADIUS..=center_row + OUTER_RADIUS {
        for column in center_column - OUTER_RADIUS..=center_column + OUTER_RADIUS {
            if position_in_bounds(row, column) && terrain_at(game, row, column) != TerrainKind::WALL
            {
                set_square_kind(
                    pool(state),
                    game,
                    position(row, column),
                    TerrainKind::WALLED,
                );
            }
        }
    }
    for row in center_row - INNER_RADIUS..=center_row + INNER_RADIUS {
        for column in center_column - INNER_RADIUS..=center_column + INNER_RADIUS {
            if position_in_bounds(row, column) && terrain_at(game, row, column) != TerrainKind::WALL
            {
                reset_square(pool(state), game, position(row, column));
            }
        }
    }
    if game.dungeon_level == 1 {
        let entrance_column = if entrance_on_right {
            center_column - OUTER_RADIUS
        } else {
            center_column + OUTER_RADIUS
        };
        place_door(
            game,
            services,
            position(center_row, entrance_column),
            game.dungeon_level,
        );
    }
}

/// Populate an enclosed room with its depth-scaled actors, hoard, and fixtures.
/// C: `mapall.c::stock_enclosure_room`.
// @c-function stock_enclosure_room
pub fn stock_enclosure_room(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
    center: Position,
) -> bool {
    const CONTENT_ROLL_FACES: GameInt = 7;
    const ITEM_COUNT: usize = 7;
    const ROW_RADIUS: GameInt = 4;
    const ROW_ROLL_FACES: GameInt = 8;
    const COLUMN_RADIUS: GameInt = 3;
    const COLUMN_ROLL_FACES: GameInt = 6;

    if !position_in_bounds(GameInt::from(center.row), GameInt::from(center.column)) {
        report_cell_group_failure(services, "bds1");
    }
    wall_enclosure(state, game, services, center, false);
    create_level_cell_entity(pool(state), game, services, center);

    let content_roll = services.random_below(CONTENT_ROLL_FACES);
    let (item_class, kind) = match content_roll {
        1 => (6, None),
        2 => (5, None),
        3 => (1, None),
        4 | 5 => (1, Some(14)),
        6 => (1, Some(0)),
        _ => (1, Some(8)),
    };
    for _ in 0..ITEM_COUNT {
        let level = game.dungeon_level;
        if let Some(item) = manufacture_item(
            game,
            services,
            ItemManufactureRequest {
                item_class,
                kind,
                variant: None,
                level,
                enchantment: None,
                property_group: None,
            },
        ) {
            game.items.get_mut(item).flags.insert(ItemFlags::SHOP_STOCK);
            let center_row = GameInt::from(center.row);
            let center_column = GameInt::from(center.column);
            let destination = loop {
                let row = ROW_RADIUS - services.random_below(ROW_ROLL_FACES) + center_row;
                let column =
                    center_column + COLUMN_RADIUS - services.random_below(COLUMN_ROLL_FACES);
                if position_in_bounds(row, column) {
                    break position(row, column);
                }
            };
            place_on_map(game, services, Some(destination), Some(item));
        }
    }
    false
}

/// Scatter three-record chains over twenty-five open-floor squares (the
/// mapall TU's scatter_random_object_groups; run for the rare
/// floor-scatter maps only). Each chain - built by make_record
/// with (kind, strength, magnitude, tag, handler) - is a map-field
/// record (tag QMAJIK_TAG_MAP_FIELD, map-field handler, magnitude d10), a
/// position record
/// whose magnitude packs the square as (row << 8) | column, and a
/// field-upkeep record with the recovered upkeep magnitude and tag; the
/// first two get their low flag bit set as they attach. Past dungeon
/// level twenty, half the squares also get a chained cell entity.
/// C: `mapall.c::populate_random_linked_records`.
// @c-function populate_random_linked_records
pub fn populate_random_linked_records(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
) {
    const GROUP_COUNT: usize = 25;
    const FIELD_STRENGTH_FACES: GameInt = 10;
    const CHAINED_ACTOR_LEVEL_LIMIT: GameInt = 20;
    const CHAINED_ACTOR_ROLL_FACES: GameInt = 20;
    const CHAINED_ACTOR_ROLL_UNDER: GameInt = 10;
    const PACKED_ROW_SHIFT: u32 = 8;

    for _ in 0..GROUP_COUNT {
        let at = loop {
            let row = services.random_below(LAST_INTERIOR_ROW) + 1;
            let column = services.random_below(LAST_INTERIOR_COLUMN) + 1;
            let candidate = position(row, column);
            if game.map.cell(candidate).terrain == TerrainKind::OCCUPIED {
                break candidate;
            }
        };
        let primary = make_record(
            &mut state.stat,
            game,
            EffectKindId::MapField.id(),
            0,
            services.random_below(FIELD_STRENGTH_FACES),
            EffectTagId::MapField.id(),
            DefinitionHandler::ApplyPoolImmersion.id(),
        );
        game.effects
            .get_mut(primary)
            .flags
            .insert(EffectFlags::CHAINED);
        let packed_position =
            ((GameWord::from(at.row) << PACKED_ROW_SHIFT) | GameWord::from(at.column)) as GameInt;
        let position_record = make_record(
            &mut state.stat,
            game,
            EffectKindId::FieldPosition.id(),
            0,
            packed_position,
            0,
            0,
        );
        insert_node_after(game, primary, position_record);
        game.effects
            .get_mut(position_record)
            .flags
            .insert(EffectFlags::CHAINED);
        let guard = make_record(
            &mut state.stat,
            game,
            EffectKindId::FieldUpkeep.id(),
            0,
            FIELD_UPKEEP_MAGNITUDE,
            EffectTagId::FieldUpkeep.id(),
            0,
        );
        insert_node_after(game, position_record, guard);
        add_node_chain_to_cell(game, at, primary);

        if game.dungeon_level > CHAINED_ACTOR_LEVEL_LIMIT
            && services.random_below(CHAINED_ACTOR_ROLL_FACES) < CHAINED_ACTOR_ROLL_UNDER
        {
            create_chained_cell_entity(pool(state), game, services, at);
        }
    }
}

/// Make ten class-9, kind-7 things at the dungeon level - the maker's
/// variant and both choices left to it (-1) - and set each down on the
/// map; row and column nought let the placement search roam.
/// C: `mapall.c::place_ten_generated_items`.
// @c-function place_ten_generated_items
pub fn place_ten_generated_items(game: &mut GameState, services: &mut impl MapGameServices) {
    const ITEM_COUNT: usize = 10;
    for _ in 0..ITEM_COUNT {
        if let Some(item) = manufacture_item(
            game,
            services,
            ItemManufactureRequest {
                item_class: ItemClass::TerrainAndFixtures as u8,
                kind: Some(TerrainFixtureKind::Debris as usize),
                variant: None,
                level: game.dungeon_level,
                enchantment: None,
                property_group: None,
            },
        ) {
            place_on_map(game, services, None, Some(item));
        }
    }
}

/// Darken the dungeon's rooms (MAJIK+0x09C9F; the shims' darken_rooms;
/// its one caller only enters past dungeon level twenty). One region per
/// twenty levels plus one: each region rolls the whole map for a plain
/// (kind 6) base square, then lands regions-times-three marks on plain,
/// in-bounds squares within the region's band of the base. A mark finds
/// the square's cell-light record on the room-slot chain
/// (find_record_by_kind walks the kind word) - making and attaching an
/// empty one when there is none, and sinks its magnitude by 120 per ten
/// levels of depth. Both search loops look at square (0,0) before their
/// first roll, exactly as the original jumps straight to its tests.
/// C: `mapall.c::darken_rooms`.
// @c-function darken_rooms
pub fn darken_rooms(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
) {
    const DEPTH_BAND: GameInt = 20;
    const LIGHT_DEPTH_DIVISOR: GameInt = 10;
    const LIGHT_REDUCTION: GameInt = 120;
    const BASE_ROW_CHOICES: GameInt = 96;
    const BASE_COLUMN_CHOICES: GameInt = 46;
    const BASE_INSET: GameInt = 2;
    const MARKS_PER_BAND: GameInt = 3;

    let region_count = game.dungeon_level / DEPTH_BAND + 1;
    for _ in 0..region_count {
        let mut base_row = 0;
        let mut base_column = 0;
        while terrain_at(game, base_row, base_column) != TerrainKind::PLAIN {
            base_row = services.random_below(BASE_ROW_CHOICES) + BASE_INSET;
            base_column = services.random_below(BASE_COLUMN_CHOICES) + BASE_INSET;
        }
        for _ in 0..region_count * MARKS_PER_BAND {
            let mut row = 0;
            let mut column = 0;
            while terrain_at(game, row, column) != TerrainKind::PLAIN
                || !position_in_bounds(row, column)
            {
                row = region_count + base_row - services.random_below(region_count * 2);
                column = region_count + base_column - services.random_below(region_count * 2);
            }
            let at = position(row, column);
            let light = if let Some(light) = game
                .effects
                .find_by_kind(game.map.cell(at).effects, EffectKindId::CellLight.id())
            {
                light
            } else {
                let light = make_record(
                    &mut state.stat,
                    game,
                    EffectKindId::CellLight.id(),
                    0,
                    0,
                    0,
                    0,
                );
                add_node_chain_to_cell(game, at, light);
                light
            };
            let reduction = (game.dungeon_level / LIGHT_DEPTH_DIVISOR) * LIGHT_REDUCTION;
            game.effects.get_mut(light).magnitude =
                game.effects.get(light).magnitude.wrapping_sub(reduction);
        }
    }
}

/// Write the walled kind (3) over the fixed sixteen-by-fifteen block at
/// rows 46..61, columns 6..20. No caller survives in the recovered
/// source; the pass is kept because the original binary carries it.
/// C: `mapall.c::wall_fixed_map_rectangle`.
// @c-function wall_fixed_map_rectangle
pub fn wall_fixed_map_rectangle(state: &mut MapState, game: &mut GameState) {
    const TOP_ROW: GameInt = 46;
    const BOTTOM_ROW_EXCLUSIVE: GameInt = 62;
    const LEFT_COLUMN: GameInt = 6;
    const RIGHT_COLUMN_EXCLUSIVE: GameInt = 21;
    for row in TOP_ROW..BOTTOM_ROW_EXCLUSIVE {
        for column in LEFT_COLUMN..RIGHT_COLUMN_EXCLUSIVE {
            set_square_kind(
                pool(state),
                game,
                position(row, column),
                TerrainKind::WALLED,
            );
        }
    }
}

/// Make four class-9 things at the given level - two of kind 6 and two
/// of kind 5, the maker's variant and both choices left to it (-1) - and
/// set each down on the map; row and column nought let the placement
/// search roam. Runs once per generated level, after the actors.
/// C: `mapall.c::spawn_level_supplies`.
// @c-function spawn_level_supplies
pub fn spawn_level_supplies(
    game: &mut GameState,
    services: &mut impl MapGameServices,
    dungeon_level: GameInt,
) {
    for kind in [
        TerrainFixtureKind::Upstairs,
        TerrainFixtureKind::Upstairs,
        TerrainFixtureKind::Downstairs,
        TerrainFixtureKind::Downstairs,
    ] {
        let item = manufacture_item(
            game,
            services,
            ItemManufactureRequest {
                item_class: ItemClass::TerrainAndFixtures as u8,
                kind: Some(kind as usize),
                variant: None,
                level: dungeon_level,
                enchantment: None,
                property_group: None,
            },
        );
        place_on_unoccupied_map(game, services, None, item);
    }
}

/// Place the restored campaign's sapphire for this depth, when applicable.
///
/// The shareware executable contains the thirteen-sapphire victory predicate
/// but no reachable campaign distribution. Depths 2 through 14 each receive
/// one identified sapphire. Each floor is generated only on its first visit;
/// the cumulative live-item allowance prevents later depths from duplicating
/// rewards already held by the party or retained on a parked floor.
pub fn spawn_campaign_sapphire(
    game: &mut GameState,
    services: &mut impl MapGameServices,
    dungeon_level: GameInt,
) -> Option<Position> {
    if !depth_contains_sapphire(dungeon_level)
        || active_quest_sapphire_count(game) >= unlocked_sapphire_count(dungeon_level)
    {
        return None;
    }
    let sapphire = manufacture_item(
        game,
        services,
        ItemManufactureRequest {
            item_class: ItemClass::Treasure as u8,
            kind: Some(TreasureKind::Gem as usize),
            variant: Some(GemVariant::Sapphire as usize),
            level: dungeon_level,
            enchantment: None,
            property_group: Some(usize::MAX),
        },
    )?;
    game.items
        .get_mut(sapphire)
        .flags
        .insert(ItemFlags::IDENTIFIED | ItemFlags::APPRAISED);
    place_on_map(game, services, None, Some(sapphire))
}

/// Count live Sapphire records wherever they currently are: on the floor, in
/// a pack, or fastened to the Touchstone. Freed pool slots do not count.
fn active_quest_sapphire_count(game: &GameState) -> usize {
    game.items
        .iter()
        .filter(|(_, item)| {
            !item.flags.contains(ItemFlags::FREED)
                && item.item_class == ItemClass::Treasure as u8
                && item.kind == TreasureKind::Gem as u8
                && item.variant == GemVariant::Sapphire as u8
        })
        .count()
}

#[derive(Clone, Copy)]
/// Precomputed edges and midpoints for one rectangular dungeon building.
struct BuildingDimensions {
    /// Number of rows visited from the feature's base coordinate.
    row_span: GameInt,
    /// Number of columns visited from the feature's base coordinate.
    column_span: GameInt,
    /// Offset of the far wall from the base row.
    last_row: GameInt,
    /// Offset of the far wall from the base column.
    last_column: GameInt,
    /// Row offset used for a forced fallback door.
    middle_row: GameInt,
    /// Column offset used for a forced fallback door.
    middle_column: GameInt,
}

fn outline_building(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
    base: Position,
    dimensions: BuildingDimensions,
    rolled_door_depth: GameInt,
) -> bool {
    const EDGE_INSET: GameInt = 1;
    const DOOR_ROLL_FACES: GameInt = 20;
    const DOOR_ROLL_UNDER: GameInt = 2;
    let base_row = GameInt::from(base.row);
    let base_column = GameInt::from(base.column);
    let mut placed_a_door = false;
    for row in base_row + EDGE_INSET..base_row + dimensions.row_span {
        for column in base_column + EDGE_INSET..base_column + dimensions.column_span {
            let boundary_tests = [
                row == base_row + EDGE_INSET,
                column == base_column + EDGE_INSET,
                row == base_row + dimensions.last_row,
                column == base_column + dimensions.last_column,
            ];
            for is_boundary in boundary_tests {
                if is_boundary {
                    let at = position(row, column);
                    set_square_kind(pool(state), game, at, TerrainKind::WALLED);
                    if services.random_below(DOOR_ROLL_FACES) < DOOR_ROLL_UNDER {
                        place_door(game, services, at, rolled_door_depth);
                        placed_a_door = true;
                    }
                }
            }
        }
    }
    placed_a_door
}

fn place_four_fallback_doors(
    game: &mut GameState,
    services: &mut impl MapGameServices,
    base: Position,
    dimensions: BuildingDimensions,
) {
    const EDGE_INSET: GameInt = 1;
    const FORCED_DOOR_DEPTH: GameInt = 39;
    let base_row = GameInt::from(base.row);
    let base_column = GameInt::from(base.column);
    let doors = [
        position(
            base_row + EDGE_INSET,
            base_column + dimensions.middle_column,
        ),
        position(
            base_row + dimensions.last_row,
            base_column + dimensions.middle_column,
        ),
        position(base_row + dimensions.middle_row, base_column + EDGE_INSET),
        position(
            base_row + dimensions.middle_row,
            base_column + dimensions.last_column,
        ),
    ];
    for door in doors {
        place_door(game, services, door, FORCED_DOOR_DEPTH);
    }
}

/// Outline a ten-by-ten building: its walls are written walled (kind 3)
/// and each wall square rolls a d20 under 2 for a forced-depth door.
/// A doorless building gets one forced into the middle of each wall.
/// C: `mapall.c::build_square_map_feature`.
// @c-function build_square_map_feature
pub fn build_square_map_feature(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
    base: Position,
) {
    const FORCED_DOOR_DEPTH: GameInt = 39;
    const SQUARE: BuildingDimensions = BuildingDimensions {
        row_span: 10,
        column_span: 10,
        last_row: 9,
        last_column: 9,
        middle_row: 5,
        middle_column: 5,
    };
    if !outline_building(state, game, services, base, SQUARE, FORCED_DOOR_DEPTH) {
        place_four_fallback_doors(game, services, base, SQUARE);
    }
}

/// Outline a twenty-by-ten building the same way, but its wall doors are
/// rolled at depth 41 - past the placer's deep threshold, so some are
/// skipped - while the four fallback doors use the forced depth.
/// C: `mapall.c::build_large_map_feature`.
// @c-function build_large_map_feature
pub fn build_large_map_feature(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
    base: Position,
) {
    const OPTIONAL_DOOR_DEPTH: GameInt = 41;
    const LARGE: BuildingDimensions = BuildingDimensions {
        row_span: 20,
        column_span: 10,
        last_row: 19,
        last_column: 9,
        middle_row: 10,
        middle_column: 5,
    };
    if !outline_building(state, game, services, base, LARGE, OPTIONAL_DOOR_DEPTH) {
        place_four_fallback_doors(game, services, base, LARGE);
    }
}

/// Outline a six-by-six building with optional wall doors and one forced
/// fallback door, then drop a hoard (drop_hoard, the
/// dropper at 1511:172C) of level/5+1 pieces made at the dungeon level
/// in its middle.
/// C: `mapall.c::build_small_map_feature`.
// @c-function build_small_map_feature
pub fn build_small_map_feature(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
    base: Position,
) {
    const OPTIONAL_DOOR_DEPTH: GameInt = 41;
    const FORCED_DOOR_DEPTH: GameInt = 39;
    const HOARD_DIVISOR: GameInt = 5;
    const SMALL: BuildingDimensions = BuildingDimensions {
        row_span: 6,
        column_span: 6,
        last_row: 5,
        last_column: 5,
        middle_row: 3,
        middle_column: 3,
    };
    if !outline_building(state, game, services, base, SMALL, OPTIONAL_DOOR_DEPTH) {
        place_door(
            game,
            services,
            position(
                GameInt::from(base.row) + SMALL.middle_row,
                GameInt::from(base.column) + SMALL.last_column,
            ),
            FORCED_DOOR_DEPTH,
        );
    }
    drop_hoard(
        game,
        services,
        game.dungeon_level,
        game.dungeon_level / HOARD_DIVISOR + 1,
        position(
            GameInt::from(base.row) + SMALL.middle_row,
            GameInt::from(base.column) + SMALL.middle_column,
        ),
    );
}

/// Build the structured map (the mapall TU's build_structured_map): wall
/// the border, then walk a four-by-nine lattice of ten-square blocks.
/// Six in ten blocks (while the column allows the double width) take a
/// large twenty-by-ten building - sometimes with a small one inside and
/// another in the next block, which is skipped. The rest roll for a
/// square building (sixteen in twenty) and a small one (eight in
/// twenty). Plain squares (kind 6) are folded back to open floor at the
/// end.
/// C: `mapall.c::scatter_small_map_features`.
// @c-function scatter_small_map_features
pub fn scatter_small_map_features(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
) {
    const LATTICE_ROWS: GameInt = 4;
    const LATTICE_COLUMNS: GameInt = 9;
    const BLOCK_SPACING: GameInt = 10;
    const BUILDING_OFFSET: GameInt = 5;
    const SMALL_OFFSET: GameInt = 7;
    const LAST_DOUBLE_WIDTH_COLUMN: GameInt = 7;
    const LARGE_ROLL: GameInt = 10;
    const LARGE_LIMIT: GameInt = 6;
    const SMALL_ROLL: GameInt = 20;
    const SMALL_LIMIT: GameInt = 8;
    const ADJACENT_SMALL_LIMIT: GameInt = 13;
    const SQUARE_ROLL: GameInt = 20;
    const SQUARE_LIMIT: GameInt = 16;

    wall_the_border(state, game);
    for short_axis in 0..LATTICE_ROWS {
        let mut long_axis = 0;
        while long_axis < LATTICE_COLUMNS {
            let base = position(
                long_axis * BLOCK_SPACING + BUILDING_OFFSET,
                short_axis * BLOCK_SPACING + BUILDING_OFFSET,
            );
            if services.random_below(LARGE_ROLL) < LARGE_LIMIT
                && long_axis <= LAST_DOUBLE_WIDTH_COLUMN
            {
                build_large_map_feature(state, game, services, base);
                if services.random_below(SMALL_ROLL) < SMALL_LIMIT {
                    build_small_map_feature(
                        state,
                        game,
                        services,
                        position(
                            long_axis * BLOCK_SPACING + SMALL_OFFSET,
                            short_axis * BLOCK_SPACING + SMALL_OFFSET,
                        ),
                    );
                    if services.random_below(SMALL_ROLL) < ADJACENT_SMALL_LIMIT {
                        build_small_map_feature(
                            state,
                            game,
                            services,
                            position(
                                (long_axis + 1) * BLOCK_SPACING + SMALL_OFFSET,
                                short_axis * BLOCK_SPACING + SMALL_OFFSET,
                            ),
                        );
                    }
                }
                long_axis += 2;
            } else {
                if services.random_below(SQUARE_ROLL) < SQUARE_LIMIT {
                    build_square_map_feature(state, game, services, base);
                }
                if services.random_below(SMALL_ROLL) < SMALL_LIMIT {
                    build_small_map_feature(
                        state,
                        game,
                        services,
                        position(
                            long_axis * BLOCK_SPACING + SMALL_OFFSET,
                            short_axis * BLOCK_SPACING + SMALL_OFFSET,
                        ),
                    );
                }
                long_axis += 1;
            }
        }
    }
    normalize_map_state_six(game);
}

/// Dig level+10 corridors between random in-bounds points (no stop
/// kind), then fold the plain squares (kind 6) back to open floor. The
/// corridor-only layout is built from this alone.
/// C: `mapall.c::create_random_map_paths`.
// @c-function create_random_map_paths
pub fn create_random_map_paths(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
) {
    const BASE_PATHS: GameInt = 10;
    const ROW_CHOICES: GameInt = 96;
    const COLUMN_CHOICES: GameInt = 46;
    for _ in 0..game.dungeon_level + BASE_PATHS {
        let first = position(
            services.random_below(ROW_CHOICES) + 1,
            services.random_below(COLUMN_CHOICES) + 1,
        );
        let second = position(
            services.random_below(ROW_CHOICES) + 1,
            services.random_below(COLUMN_CHOICES) + 1,
        );
        generate_terrain_path(state, game, services, first, second, None);
    }
    normalize_map_state_six(game);
}

/// Build the varied dungeon (the mapall TU's build_varied_map). After
/// the border, a d4 picks the corridor pass: the bouncing maze, or a
/// vein walk in one of its three styles (rook-wise, bishop-wise, any of
/// nine). A centred roll of twenty around twenty plans that many rooms
/// on the five-by-eight lattice (duplicates collapse); each planned room
/// clamps its position into the map and rolls a d9 shape - rectangle,
/// wide circle blast, two-pass circle, bent corridor, carve-and-shrink
/// room, star blast, four corridor arms with a hoard, close circle
/// blast, or (past level seven) the stocked enclosure. Every shape
/// answers whether it touched something already dug; if none did, the
/// first planned room is tied by corridor to a random marked square,
/// and every untouched room is then tied to its nearest connected
/// neighbour. The closing passes darken rooms past level twenty
/// (darken_rooms binds to the darkening pass), fold
/// plain squares to open floor, open the inner carved walls, and - past
/// level ten, three times in forty - scatter the floor object groups.
/// C: `mapall.c::generate_large_map`.
// @c-function generate_large_map
pub fn generate_large_map(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
) {
    const LATTICE_ROWS: usize = 5;
    const LATTICE_COLUMNS: usize = 8;
    const ROOM_CAPACITY: usize = LATTICE_ROWS * LATTICE_COLUMNS;
    const ROW_SPACING: GameInt = 9;
    const COLUMN_SPACING: GameInt = 13;
    const MINIMUM_ROOM_CENTER: GameInt = 6;
    const MAXIMUM_ROW_CENTER: GameInt = 44;
    const MAXIMUM_COLUMN_CENTER: GameInt = 94;
    const RANDOM_ROW_RANGE: GameInt = 96;
    const RANDOM_COLUMN_RANGE: GameInt = 46;
    const RANDOM_POSITION_BASE: GameInt = 2;
    const ROOM_PLAN_CENTER: GameInt = 20;
    const ROOM_PLAN_WIDTH: GameInt = 20;
    const ROOM_SHAPE_ROLL: GameInt = 9;
    const POPULATED_ROOM_MINIMUM_LEVEL: GameInt = 7;
    const DARK_ROOM_MINIMUM_LEVEL: GameInt = 20;
    const FLOOR_SCATTER_MINIMUM_LEVEL: GameInt = 10;
    const FLOOR_SCATTER_ROLL: GameInt = 40;
    const FLOOR_SCATTER_LIMIT: GameInt = 4;

    wall_the_border(state, game);
    game.floor_scatter_enabled = false;
    match services.random_below(4) {
        1 => generate_expanding_map_paths(game, services),
        2 => trace_veins(game, services, VeinStyle::Rook, None),
        3 => trace_veins(game, services, VeinStyle::Bishop, None),
        _ => trace_veins(game, services, VeinStyle::AllDirections, None),
    }

    let mut room_planned = [false; ROOM_CAPACITY];
    let mut room_connected = [false; ROOM_CAPACITY];
    let mut room_positions = [Position::default(); ROOM_CAPACITY];
    let planned_draws = centred_roll(services, ROOM_PLAN_CENTER, ROOM_PLAN_WIDTH);
    for _ in 0..planned_draws {
        let row = random_zero_based(services, LATTICE_ROWS as GameInt) as usize;
        let column = random_zero_based(services, LATTICE_COLUMNS as GameInt) as usize;
        room_planned[row * LATTICE_COLUMNS + column] = true;
    }

    for lattice_row in 0..LATTICE_ROWS {
        for lattice_column in 0..LATTICE_COLUMNS {
            let index = lattice_row * LATTICE_COLUMNS + lattice_column;
            if !room_planned[index] {
                continue;
            }
            let short_axis = ((lattice_row as GameInt) * ROW_SPACING)
                .clamp(MINIMUM_ROOM_CENTER, MAXIMUM_ROW_CENTER);
            let long_axis = ((lattice_column as GameInt) * COLUMN_SPACING)
                .clamp(MINIMUM_ROOM_CENTER, MAXIMUM_COLUMN_CENTER);
            let center = position(long_axis, short_axis);
            room_positions[index] = center;
            let shape = services.random_below(ROOM_SHAPE_ROLL);
            room_connected[index] = match shape {
                1 => carve_random_map_rectangle(state, game, services, center),
                2 => blast_wide_circle(state, game, services, center),
                3 => blast_circle(state, game, services, center),
                4 => dig_corridor(state, game, services, center, 0, 0),
                5 => carve_room(state, game, services, center),
                6 => blast_around(state, game, services, center),
                7 => place_surrounding_map_features(state, game, services, center),
                8 => blast_close_circle(state, game, services, center),
                _ if game.dungeon_level > POPULATED_ROOM_MINIMUM_LEVEL => {
                    stock_enclosure_room(state, game, services, center)
                }
                _ => blast_wide_circle(state, game, services, center),
            };
        }
    }

    if !(0..ROOM_CAPACITY).any(|index| room_planned[index] && room_connected[index]) {
        if let Some(first) = (0..ROOM_CAPACITY).find(|index| room_planned[*index]) {
            let destination = loop {
                let candidate = position(
                    random_zero_based(services, RANDOM_ROW_RANGE) + RANDOM_POSITION_BASE,
                    random_zero_based(services, RANDOM_COLUMN_RANGE) + RANDOM_POSITION_BASE,
                );
                if game.map.cell(candidate).terrain == TerrainKind::OCCUPIED {
                    break candidate;
                }
            };
            generate_terrain_path(
                state,
                game,
                services,
                room_positions[first],
                destination,
                Some(TerrainKind::OCCUPIED),
            );
            room_connected[first] = true;
        }
    }

    for room_index in 0..ROOM_CAPACITY {
        if !room_planned[room_index] || room_connected[room_index] {
            continue;
        }
        let nearest = (0..ROOM_CAPACITY)
            .filter(|candidate| room_planned[*candidate] && room_connected[*candidate])
            .min_by_key(|candidate| {
                let room = room_positions[room_index];
                let other = room_positions[*candidate];
                (GameInt::from(other.row) - GameInt::from(room.row)).abs()
                    + (GameInt::from(other.column) - GameInt::from(room.column)).abs()
            })
            .expect("the first planned room is connected before isolated rooms");
        generate_terrain_path(
            state,
            game,
            services,
            room_positions[room_index],
            room_positions[nearest],
            Some(TerrainKind::OCCUPIED),
        );
    }

    if game.dungeon_level > DARK_ROOM_MINIMUM_LEVEL {
        darken_rooms(state, game, services);
    }
    normalize_map_state_six(game);
    normalize_inner_map_state_eight(game);
    if game.dungeon_level > FLOOR_SCATTER_MINIMUM_LEVEL
        && services.random_below(FLOOR_SCATTER_ROLL) < FLOOR_SCATTER_LIMIT
    {
        game.floor_scatter_enabled = true;
        populate_random_linked_records(state, game, services);
    }
}

/// Roll which of the three layouts this level gets, and build it. Two in
/// twenty: the structured town - rubble forced to the primary rubble glyph,
/// (raze_the_map binds to the razing pass), every square flooded
/// open, and the walled buildings laid out. Otherwise two in twenty of
/// the rest: the corridor web over a razed map. Everything else: the
/// varied dungeon (generate_large_map binds to generate_large_map). Each
/// path stocks the level's items - the structured town skips
/// populate_generated_items and passes mode 1 to the stocker - and
/// every path ends by placing the four origin things.
/// C: `mapall.c::generate_level_map`.
// @c-function generate_level_map
pub fn generate_level_map(
    state: &mut MapState,
    game: &mut GameState,
    services: &mut impl MapGameServices,
) {
    const LAYOUT_ROLL_FACES: GameInt = 20;
    const RARE_LAYOUT_LIMIT: GameInt = 3;
    let depth = game.dungeon_level;
    let actor_population_mode;

    if services.random_below(LAYOUT_ROLL_FACES) < RARE_LAYOUT_LIMIT {
        let glyph = TerrainGlyph::Rubble.code();
        game.chosen_rubble_glyph = glyph;
        raze_the_map(state, game, services);
        clear_all_cells(game);
        scatter_small_map_features(state, game, services);
        actor_population_mode = true;
    } else if services.random_below(LAYOUT_ROLL_FACES) < RARE_LAYOUT_LIMIT {
        choose_rubble_glyph(game, services);
        raze_the_map(state, game, services);
        create_random_map_paths(state, game, services);
        populate_generated_items(game, services, depth);
        actor_population_mode = true;
    } else {
        choose_rubble_glyph(game, services);
        raze_the_map(state, game, services);
        generate_large_map(state, game, services);
        populate_generated_items(game, services, depth);
        actor_population_mode = false;
    }

    populate_level_actors(pool(state), game, services, depth, actor_population_mode);
    spawn_level_supplies(game, services, depth);
    let _ = spawn_campaign_sapphire(game, services, depth);
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::MapGrid;
    use std::collections::VecDeque;

    struct SequenceRandom {
        values: VecDeque<GameInt>,
    }

    impl SequenceRandom {
        fn new(values: impl IntoIterator<Item = GameInt>) -> Self {
            Self {
                values: values.into_iter().collect(),
            }
        }
    }

    impl RandomSource for SequenceRandom {
        fn random_below(&mut self, upper: GameInt) -> GameInt {
            let value = self.values.pop_front().expect("missing random draw");
            assert!((1..=upper).contains(&value));
            value
        }
    }

    fn map_game(terrain: TerrainKind) -> GameState {
        let mut game = GameState {
            map: MapGrid::new(MAP_ROWS as usize, MAP_COLUMNS as usize),
            ..GameState::default()
        };
        for row in 0..MAP_ROWS {
            for column in 0..MAP_COLUMNS {
                game.map.cell_mut(position(row, column)).terrain = terrain;
            }
        }
        game
    }

    #[test]
    fn record_preparation_replaces_every_semantic_field() {
        let mut record = EffectRecord {
            next: Some(crate::model::Id::from_index(4)),
            previous: Some(crate::model::Id::from_index(2)),
            flags: EffectFlags(9),
            ..EffectRecord::default()
        };
        prepare_record(&mut record, 71, 3, 12, 1_043, 17);
        assert_eq!(record.next, None);
        assert_eq!(record.previous, None);
        assert_eq!(record.flags, EffectFlags(9));
        assert_eq!((record.kind, record.strength), (71, 3));
        assert_eq!(
            (record.magnitude, record.tag, record.handler),
            (12, 1_043, 17)
        );
    }

    #[test]
    fn terrain_flood_border_and_normalization_use_semantic_cells() {
        let mut game = map_game(TerrainKind::PLAIN);
        let mut state = MapState::default();
        clear_all_cells(&mut game);
        assert_eq!(
            game.map.cell(Position::new(40, 20)).terrain,
            TerrainKind::OCCUPIED
        );
        wall_the_border(&mut state, &mut game);
        assert_eq!(
            game.map.cell(Position::new(0, 20)).terrain,
            TerrainKind::WALL
        );
        assert_eq!(
            game.map.cell(Position::new(40, 0)).terrain,
            TerrainKind::WALL
        );
        assert_eq!(
            game.map.cell(Position::new(40, 20)).terrain,
            TerrainKind::OCCUPIED
        );

        game.map.cell_mut(Position::new(4, 4)).terrain = TerrainKind::PLAIN;
        game.map.cell_mut(Position::new(5, 5)).terrain = TerrainKind::WALL;
        normalize_map_state_six(&mut game);
        normalize_inner_map_state_eight(&mut game);
        assert_eq!(
            game.map.cell(Position::new(4, 4)).terrain,
            TerrainKind::OCCUPIED
        );
        assert_eq!(
            game.map.cell(Position::new(5, 5)).terrain,
            TerrainKind::WALLED
        );
    }

    #[test]
    fn rectangle_carve_preserves_preexisting_open_floor() {
        let mut game = map_game(TerrainKind::WALLED);
        let mut state = MapState::default();
        let center = Position::new(50, 25);
        game.map.cell_mut(center).terrain = TerrainKind::OCCUPIED;
        // No pillars; all four edge draws take their zero-based minimum.
        let mut random = SequenceRandom::new([1, 1, 1, 1, 1]);
        assert!(carve_random_map_rectangle(
            &mut state,
            &mut game,
            &mut random,
            center,
        ));
        assert_eq!(game.map.cell(center).terrain, TerrainKind::OCCUPIED);
        assert_eq!(
            game.map.cell(Position::new(48, 23)).terrain,
            TerrainKind::PLAIN
        );
        assert_eq!(
            game.map.cell(Position::new(52, 27)).terrain,
            TerrainKind::PLAIN
        );
        assert_eq!(
            game.map.cell(Position::new(47, 23)).terrain,
            TerrainKind::WALLED
        );
    }

    #[test]
    fn two_pass_circle_leaves_a_semantic_inner_wall() {
        let mut game = map_game(TerrainKind::WALLED);
        let mut state = MapState::default();
        let center = Position::new(50, 25);
        let mut random = SequenceRandom::new([1, 1]);
        assert!(!blast_circle(&mut state, &mut game, &mut random, center));
        assert_eq!(game.map.cell(center).terrain, TerrainKind::WALL);
        assert_eq!(
            game.map.cell(Position::new(54, 25)).terrain,
            TerrainKind::PLAIN
        );
        assert_eq!(
            game.map.cell(Position::new(55, 25)).terrain,
            TerrainKind::WALLED
        );
    }

    #[test]
    fn message_split_keeps_the_recovered_leading_space() {
        assert_eq!(split_message("alpha beta", 7), ("alpha", Some(" beta")));
        assert_eq!(split_message("unbroken", 4), ("unbroken", None));
    }

    #[test]
    fn sapphire_generation_allowance_counts_only_live_matching_quest_gems() {
        let mut game = GameState::default();
        game.items.insert(crate::model::Item {
            item_class: ItemClass::Treasure as u8,
            kind: TreasureKind::Gem as u8,
            variant: GemVariant::Sapphire as u8,
            ..crate::model::Item::default()
        });
        game.items.insert(crate::model::Item {
            item_class: ItemClass::Treasure as u8,
            kind: TreasureKind::Gem as u8,
            variant: GemVariant::Sapphire as u8,
            flags: ItemFlags(ItemFlags::FREED),
            ..crate::model::Item::default()
        });
        game.items.insert(crate::model::Item {
            item_class: ItemClass::Treasure as u8,
            kind: TreasureKind::Gem as u8,
            variant: GemVariant::Ruby as u8,
            ..crate::model::Item::default()
        });

        assert_eq!(active_quest_sapphire_count(&game), 1);
    }
}
