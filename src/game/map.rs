#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Position {
    pub x: u16,
    pub y: u16,
}

pub const MAP_WIDTH: u16 = 100;
pub const MAP_HEIGHT: u16 = 50;
pub const TILE_CELL_BYTES: usize = 8;
pub const AUX_CELL_BYTES: usize = 2;

pub const TILE_GRID_BYTES: usize = MAP_WIDTH as usize * MAP_HEIGHT as usize * TILE_CELL_BYTES;
pub const AUX_GRID_BYTES: usize = MAP_WIDTH as usize * MAP_HEIGHT as usize * AUX_CELL_BYTES;
pub const TILE_COLUMN_BYTES: usize = MAP_HEIGHT as usize * TILE_CELL_BYTES;
pub const AUX_COLUMN_BYTES: usize = MAP_HEIGHT as usize * AUX_CELL_BYTES;

pub const PLAYABLE_X_MIN: u16 = 1;
pub const PLAYABLE_X_MAX: u16 = 0x62;
pub const PLAYABLE_Y_MIN: u16 = 1;
pub const PLAYABLE_Y_MAX: u16 = 0x30;
pub const AUX_FLAG_01: u8 = 0x01;

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct TileCell {
    pub word0: u16,
    pub word2: u16,
    pub word4: u16,
    pub word6: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AuxCell {
    pub glyph: u8,
    pub flags: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TileWord0ServiceUpdate {
    pub slot: usize,
    pub detached_head: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TileWord4ServiceUpdate {
    pub slot: usize,
    pub detached_head: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TileWord6SetResult {
    pub word0_service_update: Option<TileWord0ServiceUpdate>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct GameMap {
    tile_cells: Vec<TileCell>,
    aux_cells: Vec<AuxCell>,
    /// Per-cell room kind-0x25 light-child magnitude (the `0x9c9f`
    /// darkener's accumulation; 0 = no room child). The original stores
    /// these on per-cell room records ([40ac:0x12] via `word4`); the sum
    /// with the depth ambient is the `0x23760` cell light score.
    pub room_light: Vec<i16>,
}

impl Position {
    pub const fn new(x: u16, y: u16) -> Self {
        Self { x, y }
    }

    pub const fn is_playable(self) -> bool {
        self.x >= PLAYABLE_X_MIN
            && self.x <= PLAYABLE_X_MAX
            && self.y >= PLAYABLE_Y_MIN
            && self.y <= PLAYABLE_Y_MAX
    }
}

impl Default for AuxCell {
    fn default() -> Self {
        Self {
            glyph: b' ',
            flags: 0,
        }
    }
}

impl GameMap {
    pub fn new() -> Self {
        let cell_count = MAP_WIDTH as usize * MAP_HEIGHT as usize;
        Self {
            tile_cells: vec![TileCell::default(); cell_count],
            aux_cells: vec![AuxCell::default(); cell_count],
            room_light: vec![0; cell_count],
        }
    }

    pub fn tile_cells(&self) -> &[TileCell] {
        &self.tile_cells
    }

    pub fn tile_cells_mut(&mut self) -> &mut [TileCell] {
        &mut self.tile_cells
    }

    pub fn aux_cells(&self) -> &[AuxCell] {
        &self.aux_cells
    }

    pub fn aux_cells_mut(&mut self) -> &mut [AuxCell] {
        &mut self.aux_cells
    }

    pub fn clear_aux_glyphs_and_set_flag1(&mut self) {
        for cell in &mut self.aux_cells {
            cell.glyph = b' ';
            cell.flags |= AUX_FLAG_01;
        }
    }

    /// Translation of the aux-flag set `06bb4`. It scans the full `100x50` aux
    /// grid (columns `0..0x64`, rows `0..0x32`) and sets flag bit `0x1` on every
    /// cell, leaving the glyph byte untouched (unlike the aux overlay reset
    /// `0565b`). The DOS routine returns `0`.
    pub fn set_all_aux_flag1(&mut self) {
        for cell in &mut self.aux_cells {
            cell.flags |= AUX_FLAG_01;
        }
    }

    pub fn tile_index(position: Position) -> Option<usize> {
        if position.x < MAP_WIDTH && position.y < MAP_HEIGHT {
            Some(position.x as usize * MAP_HEIGHT as usize + position.y as usize)
        } else {
            None
        }
    }

    pub fn tile_cell(&self, position: Position) -> Option<&TileCell> {
        Self::tile_index(position).map(|index| &self.tile_cells[index])
    }

    pub fn set_tile_word0(&mut self, position: Position, value: u16) -> bool {
        let Some(index) = Self::tile_index(position) else {
            return false;
        };
        self.tile_cells[index].word0 = value;
        true
    }

    pub fn set_tile_word6(&mut self, position: Position, value: u16) -> bool {
        let Some(index) = Self::tile_index(position) else {
            return false;
        };

        #[cfg(test)]
        if value == 2 || value == 6 {
            if let Ok(path) = std::env::var("QMAJIK_FLOORLOG") {
                use std::io::Write;
                let mut f = std::fs::OpenOptions::new()
                    .create(true)
                    .append(true)
                    .open(path)
                    .unwrap();
                let seed = std::env::var("QMAJIK_SEEDLOG_HOOK").ok();
                let _ = seed;
                writeln!(f, "{},{}", position.x, position.y).unwrap();
            }
        }
        self.tile_cells[index].word6 = value;
        true
    }

    pub fn set_tile_word6_after_cleanup(
        &mut self,
        position: Position,
        value: u16,
        word0_table: &mut [Option<usize>],
    ) -> Option<TileWord6SetResult> {
        let Some(index) = Self::tile_index(position) else {
            return None;
        };

        #[cfg(test)]
        if value == 2 {
            if let Ok(path) = std::env::var("QMAJIK_FLOORLOG") {
                use std::io::Write;
                let mut f = std::fs::OpenOptions::new()
                    .create(true)
                    .append(true)
                    .open(path)
                    .unwrap();
                let seed = std::env::var("QMAJIK_SEEDLOG_HOOK").ok();
                let _ = seed;
                writeln!(f, "{},{}", position.x, position.y).unwrap();
            }
        }
        let word0_service_update =
            if map_tile_object_chain_head(&self.tile_cells[index], word0_table).is_some() {
                crate::game::mapgen::purge_pending_drops_at(position.x, position.y);
                clear_map_tile_object_chain(&mut self.tile_cells[index], word0_table)
            } else {
                None
            };
        self.tile_cells[index].word6 = value;
        Some(TileWord6SetResult {
            word0_service_update,
        })
    }
}

impl Default for GameMap {
    fn default() -> Self {
        Self::new()
    }
}

pub fn map_tile_object_chain_head(tile: &TileCell, word0_table: &[Option<usize>]) -> Option<usize> {
    word0_table.get(tile.word0 as usize).copied().flatten()
}

pub fn map_tile_feature_chain_head(
    tile: &TileCell,
    word4_table: &[Option<usize>],
) -> Option<usize> {
    word4_table.get(tile.word4 as usize).copied().flatten()
}

pub fn clear_map_tile_object_chain(
    tile: &mut TileCell,
    word0_table: &mut [Option<usize>],
) -> Option<TileWord0ServiceUpdate> {
    if tile.word0 == 0 {
        return None;
    }

    let slot = tile.word0 as usize;
    let table_slot = word0_table.get_mut(slot)?;
    let detached_head = table_slot.take();
    tile.word0 = 0;

    Some(TileWord0ServiceUpdate {
        slot,
        detached_head,
    })
}

pub fn clear_map_tile_feature_chain(
    tile: &mut TileCell,
    word4_table: &mut [Option<usize>],
) -> Option<TileWord4ServiceUpdate> {
    if tile.word4 == 0 {
        return None;
    }

    let slot = tile.word4 as usize;
    let table_slot = word4_table.get_mut(slot)?;
    let detached_head = table_slot.take();
    tile.word4 = 0;

    Some(TileWord4ServiceUpdate {
        slot,
        detached_head,
    })
}

/// Terrain code that blocks object placement in `0d01:000d`.
pub const OBJECT_PLACEMENT_BLOCK_CODE: u16 = 8;

/// Translation of the placement precondition in the object-placement helper
/// `0d01:000d`: an object may be placed at a position only when it passes the
/// bounds check `09854` (`is_playable`) and the target tile is not terrain code
/// `8` (`word6 != 8`). When either fails the DOS routine returns without placing.
pub fn object_placement_allowed(is_playable: bool, tile_word6: u16) -> bool {
    is_playable && tile_word6 != OBJECT_PLACEMENT_BLOCK_CODE
}

/// Translation of the bounds gate at the head of `0987f`: the position is
/// processed only when [`Position::is_playable`] (`09854`) succeeds. Out-of-
/// bounds paths emit message `0xd4` then continue; in-bounds paths skip that
/// message. Returns whether the playable check passed.
/// Full body is [`crate::game::mapgen::place_monster_lair`].
pub fn playable_position_gate(x: u16, y: u16) -> bool {
    Position::new(x, y).is_playable()
}

/// Translation of the given-position gate in the actor placement routine
/// `0af5:1f73`. The supplied `(given_x, given_y)` is used only when both are
/// non-zero and the target tile is empty (`word2 == 0`); otherwise the routine
/// falls back to a random empty tile (using the same roll-and-retry as
/// [`resolve_placement_position`], but with an empty-tile predicate).
pub fn placement_can_use_given_position(given_x: i16, given_y: i16, tile_word2: u16) -> bool {
    given_x != 0 && given_y != 0 && tile_word2 == 0
}

/// Roll limits for the random-position fallback in the placement helper
/// `0af5:1e4d`: x `one_to_inclusive(0x63)`, y `one_to_inclusive(0x31)`.
pub const PLACEMENT_ROLL_X_LIMIT: u16 = 0x63;
pub const PLACEMENT_ROLL_Y_LIMIT: u16 = 0x31;

/// Translation of the position-resolution core of the placement helper
/// `0af5:1e4d`. When both `given_x` and `given_y` are non-zero it uses that
/// position as-is; otherwise (a `(0,0)` "random" request) it rolls a position
/// (`roll_x` = `one_to_inclusive(0x63)` → `1..=99`, `roll_y` =
/// `one_to_inclusive(0x31)` → `1..=49`) and retries while `is_playable` (the
/// bounds check `09854`) rejects it, returning the first valid rolled position.
pub fn resolve_placement_position(
    given_x: i16,
    given_y: i16,
    mut roll_x: impl FnMut() -> u16,
    mut roll_y: impl FnMut() -> u16,
    is_playable: impl Fn(u16, u16) -> bool,
) -> (u16, u16) {
    if given_x != 0 && given_y != 0 {
        return (given_x as u16, given_y as u16);
    }

    loop {
        let x = roll_x();
        let y = roll_y();
        if is_playable(x, y) {
            return (x, y);
        }
    }
}

/// Translation of the position picker inside object place `0xcd9d`. When both
/// given coords are non-zero it uses them; otherwise it rolls
/// `one_to(0x63)`/`one_to(0x31)` until the tile is playable, `word6 == 2`, and
/// `no_blocker` reports no `0x45c` marker on the word0 actor chain. The caller
/// then stamps coords and attaches via [`place_map_tile_object_chain`] /
/// `0xb27c`.
pub fn resolve_object_placement_position(
    given_x: i16,
    given_y: i16,
    mut roll_x: impl FnMut() -> u16,
    mut roll_y: impl FnMut() -> u16,
    is_playable: impl Fn(u16, u16) -> bool,
    tile_word6: impl Fn(u16, u16) -> u16,
    no_blocker: impl Fn(u16, u16) -> bool,
) -> (u16, u16) {
    if given_x != 0 && given_y != 0 {
        return (given_x as u16, given_y as u16);
    }

    loop {
        let x = roll_x();
        let y = roll_y();
        if !is_playable(x, y) {
            continue;
        }
        if tile_word6(x, y) != 2 {
            continue;
        }
        if !no_blocker(x, y) {
            continue;
        }
        return (x, y);
    }
}

/// Inputs for the tile display-code resolver `0xdeff`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TileDisplayResolveInput {
    /// Current actor `+0x2d` flags (from `4057:0143`); `None` if no actor.
    pub actor_flags_2d: Option<u8>,
    /// Feature-list head via tile `word4` / `40ac:0012` with marker `0x413`.
    pub feature_display_code: Option<u16>,
    /// Empty-object / actor-list head via tile `word2` / `40ac:000e`.
    pub empty_object_glyph: Option<u8>,
    pub empty_object_flags_2d: Option<u8>,
    pub empty_object_nested_display_code: Option<u16>,
    /// First word0-chain record (via `40ac:000a`) with `+0x10 & 0x10 == 0` and
    /// a nested `0x413` marker whose code is not `0xfa`.
    pub word0_display_code: Option<u16>,
    /// Category-table lead byte when word0 falls through to `0x55`/`category`.
    pub word0_category_glyph: Option<u8>,
    /// Terrain type-table byte at `40ae:40cc + word6*0xb`.
    pub terrain_type_glyph: u8,
    /// Replacement glyph for display code `0xfa` (`40ae:40e2`).
    pub fa_replacement: u8,
}

/// Translation of the tile display-code resolver `0xdeff`.
///
/// Priority: actor shimmer (`+0x2d & 0x10` → `one_to(0x3a)+0x40`), feature list
/// `0x413` code, empty-object glyph (gated by defender `+0x2d & 0x20` vs actor
/// `+0x2d & 0x40`), word0 nested `0x413` / category glyph, else terrain type
/// table. Code `0xfa` is rewritten via `fa_replacement`.
pub fn resolve_tile_display_code(
    input: TileDisplayResolveInput,
    mut shimmer_roll: impl FnMut() -> u16,
) -> u16 {
    if input.actor_flags_2d.map(|f| f & 0x10 != 0).unwrap_or(false) {
        return shimmer_roll().wrapping_add(0x40);
    }

    if let Some(code) = input.feature_display_code {
        return if code == 0xfa {
            u16::from(input.fa_replacement)
        } else {
            code
        };
    }

    if let (Some(glyph), Some(flags)) = (input.empty_object_glyph, input.empty_object_flags_2d) {
        let gated =
            flags & 0x20 != 0 && input.actor_flags_2d.map(|f| f & 0x40 == 0).unwrap_or(true);
        let mut si = if gated { 0u16 } else { u16::from(glyph) };
        if let Some(nested) = input.empty_object_nested_display_code {
            if si != 0 {
                si = if nested == 0xfa {
                    u16::from(input.fa_replacement)
                } else {
                    nested
                };
            }
        }
        if si != 0 {
            return si;
        }
    }

    if let Some(code) = input.word0_display_code {
        if code != 0xfa {
            return code;
        }
    }
    if let Some(glyph) = input.word0_category_glyph {
        return u16::from(glyph);
    }

    u16::from(input.terrain_type_glyph)
}

/// Outcome of empty-object placement position resolve `0xcec3`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EmptyObjectPlacementResolve {
    /// Given coords were nonzero and `word2 == 0` — attach immediately via `0xb478`.
    UseGiven { x: u16, y: u16 },
    /// Rolled a playable floor-2 empty tile with no `0x45c` blocker.
    Rolled { x: u16, y: u16 },
}

/// Translation of the position picker inside empty-object place `0xcec3`.
/// When both given coords are nonzero and `given_word2 == 0`, returns
/// [`EmptyObjectPlacementResolve::UseGiven`]. Otherwise rolls
/// `one_to(0x63)`/`one_to(0x31)` until playable, `word6 == 2`, `word2 == 0`,
/// and `no_blocker`. The caller attaches via [`place_map_tile_empty_object`] /
/// `0xb478`.
pub fn resolve_empty_object_placement_position(
    given_x: i16,
    given_y: i16,
    given_word2: u16,
    mut roll_x: impl FnMut() -> u16,
    mut roll_y: impl FnMut() -> u16,
    is_playable: impl Fn(u16, u16) -> bool,
    tile_word6: impl Fn(u16, u16) -> u16,
    tile_word2: impl Fn(u16, u16) -> u16,
    no_blocker: impl Fn(u16, u16) -> bool,
) -> EmptyObjectPlacementResolve {
    if given_x != 0 && given_y != 0 && given_word2 == 0 {
        return EmptyObjectPlacementResolve::UseGiven {
            x: given_x as u16,
            y: given_y as u16,
        };
    }

    loop {
        let x = roll_x();
        let y = roll_y();
        if !is_playable(x, y) {
            continue;
        }
        if tile_word6(x, y) != 2 {
            continue;
        }
        if tile_word2(x, y) != 0 {
            continue;
        }
        if !no_blocker(x, y) {
            continue;
        }
        return EmptyObjectPlacementResolve::Rolled { x, y };
    }
}

/// Half-extent of the outer 11x11 block scanned by the area-effect helper
/// `099e4` (`center-5 ..= center+5` on both axes).
pub const AREA_EFFECT_RADIUS: i16 = 5;
/// Half-extent of the inner 9x9 follow-up pass in `099e4`.
pub const AREA_EFFECT_INNER_RADIUS: i16 = 4;
/// Terrain code an area-effect tile must NOT hold to be affected (`099e4`).
pub const AREA_EFFECT_SKIP_CODE: u16 = 8;

/// Collect playable, non-code-8 tiles in the inclusive square
/// `center ± radius` (x-major), matching the visitation order of `099e4`.
pub fn plan_area_effect_positions_with_radius(
    map: &GameMap,
    center: Position,
    radius: i16,
) -> Vec<Position> {
    let mut positions = Vec::new();
    let cx = center.x as i16;
    let cy = center.y as i16;

    for x in (cx - radius)..=(cx + radius) {
        for y in (cy - radius)..=(cy + radius) {
            if x < 0 || y < 0 {
                continue;
            }
            let position = Position::new(x as u16, y as u16);
            if !position.is_playable() {
                continue;
            }
            if let Some(cell) = map.tile_cell(position) {
                if cell.word6 != AREA_EFFECT_SKIP_CODE {
                    positions.push(position);
                }
            }
        }
    }

    positions
}

/// Translation of the outer pass of the area-effect helper `099e4` (also
/// documented historically as `099f4`). Over the 11x11 block around `center`
/// it collects every tile that passes `09854` and whose `word6` is not `8` —
/// the tiles the DOS routine then sets via `0af5:0afe` (boundary).
pub fn plan_area_effect_positions(map: &GameMap, center: Position) -> Vec<Position> {
    plan_area_effect_positions_with_radius(map, center, AREA_EFFECT_RADIUS)
}

/// Inner follow-up pass of `099e4` (`center ± 4`), feeding `0af5:0a63`.
pub fn plan_area_effect_inner_positions(map: &GameMap, center: Position) -> Vec<Position> {
    plan_area_effect_positions_with_radius(map, center, AREA_EFFECT_INNER_RADIUS)
}

/// Extra regions seeded beyond the room count by the map-generation region
/// seeder `0ad6c` (`[4057:0120] + 0x0a`).
pub const RANDOM_REGION_EXTRA_COUNT: u16 = 0x0a;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RandomRegionSeed {
    /// First `one_to_inclusive(0x60) + 1` roll (range `2..=97`).
    pub coord_a: u16,
    /// First `one_to_inclusive(0x2e) + 1` roll (range `2..=47`).
    pub coord_b: u16,
    /// Second `one_to_inclusive(0x60) + 1` roll.
    pub coord_c: u16,
    /// Second `one_to_inclusive(0x2e) + 1` roll.
    pub coord_d: u16,
}

/// Translation of the map-generation region seeder `0ad6c`. It generates
/// `room_count + 0x0a` region seeds, each four rolls in order — `roll_96 + 1`,
/// `roll_46 + 1`, `roll_96 + 1`, `roll_46 + 1` (`07a53` on limits `0x60`/`0x2e`) —
/// which the DOS routine feeds to the region placement `07b44`. After seeding it
/// runs the terrain reset `096ea` (`reset_terrain_code_6_to_2`). Here the rolls
/// are supplied by `roll_96`/`roll_46` (each returning a `1..=limit` value) and
/// the seeds are returned for the caller to place.
pub fn plan_random_region_seeds(
    room_count: u16,
    mut roll_96: impl FnMut() -> u16,
    mut roll_46: impl FnMut() -> u16,
) -> Vec<RandomRegionSeed> {
    let region_count = room_count.wrapping_add(RANDOM_REGION_EXTRA_COUNT);

    let mut seeds = Vec::new();
    let mut index: u16 = 0;
    while (index as i16) < region_count as i16 {
        seeds.push(RandomRegionSeed {
            coord_a: roll_96().wrapping_add(1),
            coord_b: roll_46().wrapping_add(1),
            coord_c: roll_96().wrapping_add(1),
            coord_d: roll_46().wrapping_add(1),
        });
        index = index.wrapping_add(1);
    }

    seeds
}

/// Upper bound (exclusive) of the tile feature-slot table scanned by the attach
/// helper `0xb0ee`: usable slot indices are `1..0x3e6`.
pub const TILE_FEATURE_SLOT_LIMIT: usize = 0x3e6;

/// Translation of the free-slot search inside the tile-object attach helper
/// `0xb0ee`. It scans the global feature-slot table (`40ac:0012`, far-pointer
/// list heads indexed by `tile.word4`) for the first free slot in the range
/// `1..0x3e6` and returns its index, or `None` when no free slot exists (the DOS
/// routine reports table-full as an error). Slot `0` means "no slot assigned".
pub fn find_free_tile_feature_slot(slot_table: &[Option<usize>]) -> Option<usize> {
    (1..TILE_FEATURE_SLOT_LIMIT).find(|&slot| matches!(slot_table.get(slot), Some(None)))
}

/// Outcome of attaching an object onto a tile's feature-slot chain (`0xb0ee`).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AttachTileFeatureObject {
    /// Empty bucket: assigned a free slot and stored the object as its head.
    AssignedSlot { slot: usize },
    /// Non-empty bucket: prepended `object` onto the existing chain head.
    Prepended { slot: usize, previous_head: usize },
    /// No free slot in `1..0x3e6` (DOS OOM path).
    TableFull,
    /// Out-of-range tile.
    OutOfBounds,
}

/// Translation of tile feature-object attach `0xb0ee` without the fog dirty bit
/// (callers can OR [`AUX_FLAG_01`] separately). Empty `tile.word4` allocates via
/// [`find_free_tile_feature_slot`]; otherwise prepends onto the existing head.
pub fn attach_tile_feature_object(
    map: &mut GameMap,
    position: Position,
    slot_table: &mut [Option<usize>],
    object: usize,
) -> AttachTileFeatureObject {
    let Some(index) = GameMap::tile_index(position) else {
        return AttachTileFeatureObject::OutOfBounds;
    };
    let tile = &mut map.tile_cells_mut()[index];
    if tile.word4 == 0 {
        let Some(slot) = find_free_tile_feature_slot(slot_table) else {
            return AttachTileFeatureObject::TableFull;
        };
        tile.word4 = slot as u16;
        slot_table[slot] = Some(object);
        return AttachTileFeatureObject::AssignedSlot { slot };
    }
    let slot = tile.word4 as usize;
    let previous_head = slot_table.get(slot).copied().flatten();
    slot_table[slot] = Some(object);
    AttachTileFeatureObject::Prepended {
        slot,
        previous_head: previous_head.unwrap_or(object),
    }
}

/// Mark aux overlay flag bit 0 at `position` — the dirty stamp shared by
/// `0xb0ee` / `0xb27c` after attaching an object.
pub fn mark_aux_dirty(map: &mut GameMap, position: Position) -> bool {
    let Some(index) = GameMap::tile_index(position) else {
        return false;
    };
    map.aux_cells_mut()[index].flags |= AUX_FLAG_01;
    true
}

/// Full-grid coordinate clamp maxima: x `0..=0x63` (`20b97`), y `0..=0x31`
/// (`20bc4`) — one less than `MAP_WIDTH`/`MAP_HEIGHT`, i.e. the whole grid
/// including the border (unlike the playable range `1..=0x62`/`1..=0x30`).
pub const GRID_X_MAX: i16 = 0x63;
pub const GRID_Y_MAX: i16 = 0x31;

/// Translation of the grid-x clamp `20b97`. It clamps a signed coordinate to
/// `0..=0x63`: negatives become `0`, values above `0x63` become `0x63`.
pub fn clamp_grid_x(value: i16) -> i16 {
    let value = if value < 0 { 0 } else { value };
    if value > GRID_X_MAX {
        GRID_X_MAX
    } else {
        value
    }
}

/// Translation of the grid-y clamp `20bc4`. It clamps a signed coordinate to
/// `0..=0x31`: negatives become `0`, values above `0x31` become `0x31`.
pub fn clamp_grid_y(value: i16) -> i16 {
    let value = if value < 0 { 0 } else { value };
    if value > GRID_Y_MAX {
        GRID_Y_MAX
    } else {
        value
    }
}

/// Terrain code every tile in the 3x3 block must hold for `2e64c` to return `1`.
pub const SURROUNDING_TERRAIN_MATCH_CODE: u16 = 3;

/// Terrain code counted by the code-2 neighbor counter `1e26a`.
pub const CODE_2_NEIGHBOR_TERRAIN: u16 = 2;

/// The eight surrounding-tile deltas in the ring order the DOS chain visits them
/// (segment `4057` chain `+0x38`: dirs 1,2,3,6,9,8,7,4), decoded to the keypad
/// dx/dy tables `+0x24`/`+0x10` — the same deltas as [`crate::game::direction`].
const CODE_2_NEIGHBOR_RING: [(i16, i16); 8] = [
    (-1, 1),
    (0, 1),
    (1, 1),
    (1, 0),
    (1, -1),
    (0, -1),
    (-1, -1),
    (-1, 0),
];

/// Translation of the exactly-four-code-2-neighbors predicate `1e315`. It shares
/// the ring walk of the code-2 neighbor counter `1e26a` but returns `1` only when
/// the center tile is code 2 and *exactly* four of its eight neighbors are also
/// code 2 (`cmp di,4`), else `0`.
pub fn tile_is_code_2_with_four_code_2_neighbors(map: &GameMap, center: Position) -> i16 {
    if count_code_2_neighbors_of_code_2_tile(map, center) == 4 {
        1
    } else {
        0
    }
}

/// Keypad-direction deltas indexed 1..=9 (0 and out-of-range unused), decoded
/// from the segment `4057` dx/dy tables — matches [`crate::game::direction`].
const KEYPAD_DELTAS: [(i16, i16); 10] = [
    (0, 0),   // 0 unused
    (-1, 1),  // 1 down-left
    (0, 1),   // 2 down
    (1, 1),   // 3 down-right
    (-1, 0),  // 4 left
    (0, 0),   // 5 center
    (1, 0),   // 6 right
    (-1, -1), // 7 up-left
    (0, -1),  // 8 up
    (1, -1),  // 9 up-right
];

fn code_2_quad_at_offset(map: &GameMap, center: Position, dx: i16, dy: i16) -> i16 {
    let x = center.x as i16 + dx;
    let y = center.y as i16 + dy;
    if x < 0 || y < 0 {
        return 0;
    }
    tile_is_code_2_with_four_code_2_neighbors(map, Position::new(x as u16, y as u16))
}

/// Translation of the axis code-2-quad check `1e452`. For a `direction` keypad
/// index it evaluates the exactly-four-code-2-neighbors predicate (`1e315`) at
/// three tiles — the center, the neighbor one step along `direction`, and the
/// neighbor one step along the opposite direction (`10 - direction`, decoded from
/// the segment `4ca5` chain `+0x19cd`) — sums the three results, and returns `1`
/// when the sum is `>= 2`, else `0`.
pub fn tile_axis_code_2_quad_majority(map: &GameMap, center: Position, direction: usize) -> i16 {
    let (dx, dy) = KEYPAD_DELTAS[direction];
    let (odx, ody) = KEYPAD_DELTAS[10 - direction];

    let sum = tile_is_code_2_with_four_code_2_neighbors(map, center)
        + code_2_quad_at_offset(map, center, dx, dy)
        + code_2_quad_at_offset(map, center, odx, ody);

    if sum >= 2 {
        1
    } else {
        0
    }
}

/// Translation of the code-2 neighbor counter `1e26a`. When the center tile is
/// terrain code 2 it counts how many of the eight surrounding tiles are also code
/// 2 and returns that count; otherwise it returns `0`. The DOS routine rings the
/// eight neighbors through the segment `4057` direction-delta tables and the
/// traversal chain `+0x38` (both decoded and confirmed to be the keypad deltas
/// visiting each neighbor exactly once, so the ring order does not affect the
/// count). Out-of-range neighbors are treated as non-matching.
pub fn count_code_2_neighbors_of_code_2_tile(map: &GameMap, center: Position) -> i16 {
    if map.tile_cell(center).map(|cell| cell.word6) != Some(CODE_2_NEIGHBOR_TERRAIN) {
        return 0;
    }

    let x = center.x as i16;
    let y = center.y as i16;
    let mut count = 0;
    for (dx, dy) in CODE_2_NEIGHBOR_RING {
        let nx = x + dx;
        let ny = y + dy;
        if nx < 0 || ny < 0 {
            continue;
        }
        if map
            .tile_cell(Position::new(nx as u16, ny as u16))
            .map(|cell| cell.word6)
            == Some(CODE_2_NEIGHBOR_TERRAIN)
        {
            count += 1;
        }
    }

    count
}

fn tile_word6_is_3_or_8(map: &GameMap, x: i16, y: i16) -> bool {
    if x < 0 || y < 0 {
        return false;
    }
    match map.tile_cell(Position::new(x as u16, y as u16)) {
        Some(cell) => cell.word6 == 3 || cell.word6 == 8,
        None => false,
    }
}

/// Translation of the aligned-neighbor terrain check `07e2e`. It returns `1` when
/// the tile has both horizontal neighbors (E `[x+1][y]` and W `[x-1][y]`) holding
/// terrain code 3 or 8, or both vertical neighbors (S `[x][y+1]` and N
/// `[x][y-1]`) holding terrain code 3 or 8; otherwise `0` — a corridor/alignment
/// test. The DOS routine indexes the tile grid without bounds checks; the port
/// treats an out-of-range neighbor as not matching.
pub fn tile_has_aligned_terrain_3_or_8_pair(map: &GameMap, center: Position) -> i16 {
    let x = center.x as i16;
    let y = center.y as i16;

    let horizontal = tile_word6_is_3_or_8(map, x + 1, y) && tile_word6_is_3_or_8(map, x - 1, y);
    let vertical = tile_word6_is_3_or_8(map, x, y + 1) && tile_word6_is_3_or_8(map, x, y - 1);

    if horizontal || vertical {
        1
    } else {
        0
    }
}

/// Translation of the 3x3 terrain check `2e64c`. It reads the nine tile cells in
/// the `x-1..=x+1` by `y-1..=y+1` block around `center` and returns `1` only when
/// every one has `word6 == 3`, otherwise `0`. The DOS routine indexes the tile
/// grid directly without bounds checks; here an out-of-range neighbor makes the
/// check fail (returns `0`), matching callers that only test interior centers.
pub fn all_surrounding_tiles_match_code_3(map: &GameMap, center: Position) -> i16 {
    for dx in -1..=1i16 {
        for dy in -1..=1i16 {
            let x = center.x as i16 + dx;
            let y = center.y as i16 + dy;
            if x < 0 || y < 0 {
                return 0;
            }

            let position = Position::new(x as u16, y as u16);
            match map.tile_cell(position) {
                Some(cell) if cell.word6 == SURROUNDING_TERRAIN_MATCH_CODE => {}
                _ => return 0,
            }
        }
    }

    1
}

/// Terrain codes for the full-grid reset `096ea`: `word6 == 6` becomes `2`.
pub const TERRAIN_RESET_FROM_CODE: u16 = 6;
pub const TERRAIN_RESET_TO_CODE: u16 = 2;

/// Translation of the full-grid terrain reset `096ea`. It scans every tile cell
/// in the `100x50` grid (`si` `0..0x64` columns, `di` `0..0x32` rows) and
/// rewrites `word6 == 6` to `word6 == 2`. The DOS routine returns `0`; this
/// returns the number of tiles changed.
pub fn reset_terrain_code_6_to_2(map: &mut GameMap) -> usize {
    let mut changed = 0;
    for cell in map.tile_cells_mut() {
        if cell.word6 == TERRAIN_RESET_FROM_CODE {
            cell.word6 = TERRAIN_RESET_TO_CODE;
            changed += 1;
        }
    }
    changed
}

/// Translation of the full-grid terrain fill `096b7`. It calls the direct tile
/// reset `0b980` (unconditional `word6 = 2`) for every cell of the `100x50` grid
/// (columns `0..0x64`, rows `0..0x32`), i.e. it sets every tile's `word6` to `2`.
/// The DOS routine returns `0`.
pub fn fill_all_tiles_terrain_2(map: &mut GameMap) {
    for cell in map.tile_cells_mut() {
        cell.word6 = 2;
    }
}

/// Translation of the single-tile floor write `0xb980`: set `word6 = 2` at
/// `(x, y)`. Returns whether the position was in-bounds (DOS always returns 0).
pub fn set_tile_terrain_floor(map: &mut GameMap, position: Position) -> bool {
    map.set_tile_word6(position, 2)
}

/// Terrain codes for the playable-area reset `09757`: `word6 == 8` becomes `3`.
pub const TERRAIN_PLAYABLE_RESET_FROM_CODE: u16 = 8;
pub const TERRAIN_PLAYABLE_RESET_TO_CODE: u16 = 3;

/// Translation of the playable-area terrain reset `09757`. Unlike the full-grid
/// `096ea`, it scans only the playable region (columns `1..=0x62`, rows
/// `1..=0x30`) and rewrites `word6 == 8` to `word6 == 3`, returning the number of
/// tiles changed (DOS returns `0`).
pub fn reset_playable_terrain_code_8_to_3(map: &mut GameMap) -> usize {
    let mut changed = 0;
    for x in PLAYABLE_X_MIN..=PLAYABLE_X_MAX {
        for y in PLAYABLE_Y_MIN..=PLAYABLE_Y_MAX {
            let Some(index) = GameMap::tile_index(Position::new(x, y)) else {
                continue;
            };
            let cells = map.tile_cells_mut();
            if cells[index].word6 == TERRAIN_PLAYABLE_RESET_FROM_CODE {
                cells[index].word6 = TERRAIN_PLAYABLE_RESET_TO_CODE;
                changed += 1;
            }
        }
    }
    changed
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn all_surrounding_tiles_match_code_3_detects_full_block() {
        let mut map = GameMap::new();
        for x in 9..=11 {
            for y in 9..=11 {
                assert!(map.set_tile_word6(Position::new(x, y), 3));
            }
        }

        assert_eq!(
            all_surrounding_tiles_match_code_3(&map, Position::new(10, 10)),
            1
        );

        // A single mismatching neighbor fails the check.
        map.set_tile_word6(Position::new(11, 11), 2);
        assert_eq!(
            all_surrounding_tiles_match_code_3(&map, Position::new(10, 10)),
            0
        );
    }

    #[test]
    fn reset_terrain_code_6_to_2_rewrites_only_matching_tiles() {
        let mut map = GameMap::new();
        map.set_tile_word6(Position::new(5, 5), 6);
        map.set_tile_word6(Position::new(6, 6), 6);
        map.set_tile_word6(Position::new(7, 7), 4); // untouched
        map.set_tile_word6(Position::new(99, 49), 6); // last cell

        let changed = reset_terrain_code_6_to_2(&mut map);

        assert_eq!(changed, 3);
        assert_eq!(map.tile_cell(Position::new(5, 5)).unwrap().word6, 2);
        assert_eq!(map.tile_cell(Position::new(6, 6)).unwrap().word6, 2);
        assert_eq!(map.tile_cell(Position::new(7, 7)).unwrap().word6, 4);
        assert_eq!(map.tile_cell(Position::new(99, 49)).unwrap().word6, 2);
    }

    #[test]
    fn object_placement_allowed_requires_bounds_and_not_code_8() {
        assert!(object_placement_allowed(true, 2));
        assert!(!object_placement_allowed(false, 2)); // out of bounds
        assert!(!object_placement_allowed(true, 8)); // blocked terrain
    }

    #[test]
    fn playable_position_gate_matches_playable_bounds() {
        assert!(playable_position_gate(1, 1));
        assert!(playable_position_gate(0x62, 0x30));
        assert!(!playable_position_gate(0, 1));
        assert!(!playable_position_gate(1, 0));
        assert!(!playable_position_gate(0x63, 1));
        assert!(!playable_position_gate(1, 0x31));
    }

    #[test]
    fn placement_can_use_given_position_requires_nonzero_and_empty_tile() {
        assert!(placement_can_use_given_position(10, 20, 0)); // nonzero + empty
        assert!(!placement_can_use_given_position(0, 20, 0)); // zero x
        assert!(!placement_can_use_given_position(10, 0, 0)); // zero y
        assert!(!placement_can_use_given_position(10, 20, 5)); // tile occupied
    }

    #[test]
    fn resolve_placement_position_uses_given_or_rolls_valid() {
        // Given non-zero position is used as-is.
        assert_eq!(
            resolve_placement_position(10, 20, || 5, || 5, |_, _| true),
            (10, 20)
        );
        // (0,0) rolls; first roll (99, 49) is out of playable bounds, retries to
        // the next roll (50, 25) which is valid.
        let xs = [99u16, 50];
        let ys = [49u16, 25];
        let mut xi = 0;
        let mut yi = 0;
        let pos = resolve_placement_position(
            0,
            0,
            || {
                let v = xs[xi];
                xi += 1;
                v
            },
            || {
                let v = ys[yi];
                yi += 1;
                v
            },
            |x, y| Position::new(x, y).is_playable(),
        );
        assert_eq!(pos, (50, 25));
    }

    #[test]
    fn resolve_tile_display_code_prefers_shimmer_then_feature_then_terrain() {
        let base = TileDisplayResolveInput {
            actor_flags_2d: Some(0x10),
            feature_display_code: Some(0x41),
            empty_object_glyph: Some(b'@'),
            empty_object_flags_2d: Some(0),
            empty_object_nested_display_code: None,
            word0_display_code: Some(0x20),
            word0_category_glyph: None,
            terrain_type_glyph: 0xfa,
            fa_replacement: 0x2e,
        };
        assert_eq!(resolve_tile_display_code(base, || 5), 0x45);

        let mut no_shimmer = base;
        no_shimmer.actor_flags_2d = Some(0);
        assert_eq!(resolve_tile_display_code(no_shimmer, || 5), 0x41);

        no_shimmer.feature_display_code = Some(0xfa);
        assert_eq!(resolve_tile_display_code(no_shimmer, || 5), 0x2e);

        no_shimmer.feature_display_code = None;
        no_shimmer.empty_object_glyph = None;
        no_shimmer.word0_display_code = None;
        assert_eq!(resolve_tile_display_code(no_shimmer, || 5), 0xfa);
    }

    #[test]
    fn resolve_object_placement_position_requires_floor_and_no_blocker() {
        assert_eq!(
            resolve_object_placement_position(7, 8, || 1, || 1, |_, _| true, |_, _| 2, |_, _| true),
            (7, 8)
        );
        let xs = [10u16, 20];
        let ys = [10u16, 20];
        let mut xi = 0;
        let mut yi = 0;
        let pos = resolve_object_placement_position(
            0,
            0,
            || {
                let v = xs[xi.min(xs.len() - 1)];
                xi += 1;
                v
            },
            || {
                let v = ys[yi.min(ys.len() - 1)];
                yi += 1;
                v
            },
            |x, y| Position::new(x, y).is_playable(),
            |x, _| if x == 10 { 3 } else { 2 },
            |x, _| x != 10,
        );
        assert_eq!(pos, (20, 20));
    }

    #[test]
    fn resolve_empty_object_placement_position_prefers_given_or_rolls() {
        assert_eq!(
            resolve_empty_object_placement_position(
                4,
                5,
                0,
                || 1,
                || 1,
                |_, _| true,
                |_, _| 2,
                |_, _| 0,
                |_, _| true,
            ),
            EmptyObjectPlacementResolve::UseGiven { x: 4, y: 5 }
        );
        assert_eq!(
            resolve_empty_object_placement_position(
                4,
                5,
                1, // occupied given tile → fall through to roll
                || 30,
                || 20,
                |x, y| Position::new(x, y).is_playable(),
                |_, _| 2,
                |_, _| 0,
                |_, _| true,
            ),
            EmptyObjectPlacementResolve::Rolled { x: 30, y: 20 }
        );
    }

    #[test]
    fn plan_area_effect_positions_covers_block_skipping_code_8_and_out_of_bounds() {
        let mut map = GameMap::new();
        let center = Position::new(10, 10);
        // Mark one tile in the block as code 8 (skipped).
        map.set_tile_word6(Position::new(8, 8), AREA_EFFECT_SKIP_CODE);

        let positions = plan_area_effect_positions(&map, center);

        // 11x11 = 121 tiles, all playable here, minus the one code-8 tile.
        assert_eq!(positions.len(), 121 - 1);
        assert!(!positions.contains(&Position::new(8, 8)));
        assert!(positions.contains(&Position::new(10, 10)));

        // Center near the border: out-of-playable tiles are excluded.
        let edge = plan_area_effect_positions(&map, Position::new(2, 2));
        assert!(edge.iter().all(|p| p.is_playable()));
        // x in 1..=7, y in 1..=7 -> 7*7 = 49 playable tiles (x=0/y=0 excluded).
        assert_eq!(edge.len(), 49);
    }

    #[test]
    fn plan_random_region_seeds_generates_room_count_plus_ten() {
        let mut x_rolls = (1..).map(|n| (n % 96) + 1); // deterministic 1..=96 sequence
        let mut y_rolls = (1..).map(|n| (n % 46) + 1);
        let seeds =
            plan_random_region_seeds(2, || x_rolls.next().unwrap(), || y_rolls.next().unwrap());

        // room_count 2 + 0x0a -> 12 regions.
        assert_eq!(seeds.len(), 12);
        // First region: coord_a = first x roll (2) +1 = 3, coord_b = first y roll (2)+1 = 3.
        assert_eq!(seeds[0].coord_a, 3);
        assert_eq!(seeds[0].coord_b, 3);
    }

    #[test]
    fn find_free_tile_feature_slot_returns_first_free() {
        // Slot 0 is skipped; slots 1,2 occupied, slot 3 free.
        let mut slots = vec![None; 10];
        slots[1] = Some(100);
        slots[2] = Some(200);
        assert_eq!(find_free_tile_feature_slot(&slots), Some(3));

        // Fully occupied within range -> None.
        let full: Vec<Option<usize>> = (0..TILE_FEATURE_SLOT_LIMIT + 1).map(|i| Some(i)).collect();
        assert_eq!(find_free_tile_feature_slot(&full), None);
    }

    #[test]
    fn attach_tile_feature_object_assigns_and_prepends() {
        let mut map = GameMap::new();
        let mut slots = vec![None; 16];
        let pos = Position::new(3, 4);

        assert_eq!(
            attach_tile_feature_object(&mut map, pos, &mut slots, 10),
            AttachTileFeatureObject::AssignedSlot { slot: 1 }
        );
        assert_eq!(map.tile_cell(pos).unwrap().word4, 1);
        assert_eq!(slots[1], Some(10));

        assert_eq!(
            attach_tile_feature_object(&mut map, pos, &mut slots, 20),
            AttachTileFeatureObject::Prepended {
                slot: 1,
                previous_head: 10
            }
        );
        assert_eq!(slots[1], Some(20));
        assert!(mark_aux_dirty(&mut map, pos));
        assert_ne!(
            map.aux_cells()[GameMap::tile_index(pos).unwrap()].flags & AUX_FLAG_01,
            0
        );
    }

    #[test]
    fn clamp_grid_coordinates_bound_full_grid() {
        assert_eq!(clamp_grid_x(-5), 0);
        assert_eq!(clamp_grid_x(50), 50);
        assert_eq!(clamp_grid_x(0x63), 0x63);
        assert_eq!(clamp_grid_x(200), 0x63);

        assert_eq!(clamp_grid_y(-1), 0);
        assert_eq!(clamp_grid_y(25), 25);
        assert_eq!(clamp_grid_y(0x31), 0x31);
        assert_eq!(clamp_grid_y(100), 0x31);
    }

    #[test]
    fn count_code_2_neighbors_counts_matching_ring() {
        let mut map = GameMap::new();
        let center = Position::new(20, 20);
        map.set_tile_word6(center, 2);
        // Three of the eight neighbors are code 2.
        map.set_tile_word6(Position::new(21, 20), 2);
        map.set_tile_word6(Position::new(19, 21), 2);
        map.set_tile_word6(Position::new(20, 19), 2);
        map.set_tile_word6(Position::new(21, 21), 5); // non-matching

        assert_eq!(count_code_2_neighbors_of_code_2_tile(&map, center), 3);
    }

    #[test]
    fn tile_axis_code_2_quad_majority_counts_direction_and_opposite() {
        let mut map = GameMap::new();
        // Make the down-neighbor (20,21) and up-neighbor (20,19) each a code-2
        // tile with exactly four code-2 (diagonal) neighbors; leave center empty.
        for p in [
            (20, 21),
            (20, 19), // the two quad centers
            (19, 20),
            (21, 20), // shared diagonals
            (19, 22),
            (21, 22), // (20,21) diagonals
            (19, 18),
            (21, 18), // (20,19) diagonals
        ] {
            map.set_tile_word6(Position::new(p.0, p.1), 2);
        }

        // direction 2 = down; opposite 8 = up. Center not a quad center, but both
        // the down and up neighbors are -> sum 2 -> returns 1.
        assert_eq!(
            tile_axis_code_2_quad_majority(&map, Position::new(20, 20), 2),
            1
        );

        // Empty map -> no quad centers -> 0.
        let empty = GameMap::new();
        assert_eq!(
            tile_axis_code_2_quad_majority(&empty, Position::new(20, 20), 2),
            0
        );
    }

    #[test]
    fn tile_is_code_2_with_four_neighbors_predicate() {
        let mut map = GameMap::new();
        let center = Position::new(20, 20);
        map.set_tile_word6(center, 2);
        // Exactly four code-2 neighbors.
        map.set_tile_word6(Position::new(21, 20), 2);
        map.set_tile_word6(Position::new(19, 20), 2);
        map.set_tile_word6(Position::new(20, 21), 2);
        map.set_tile_word6(Position::new(20, 19), 2);
        assert_eq!(tile_is_code_2_with_four_code_2_neighbors(&map, center), 1);

        // Five neighbors -> predicate fails (needs exactly four).
        map.set_tile_word6(Position::new(21, 21), 2);
        assert_eq!(tile_is_code_2_with_four_code_2_neighbors(&map, center), 0);
    }

    #[test]
    fn count_code_2_neighbors_requires_code_2_center() {
        let mut map = GameMap::new();
        let center = Position::new(20, 20);
        map.set_tile_word6(center, 5); // center not code 2
        map.set_tile_word6(Position::new(21, 20), 2);

        assert_eq!(count_code_2_neighbors_of_code_2_tile(&map, center), 0);
    }

    #[test]
    fn tile_has_aligned_terrain_pair_detects_corridors() {
        let mut map = GameMap::new();
        let center = Position::new(20, 20);

        // Horizontal pair: E and W both terrain 3.
        map.set_tile_word6(Position::new(21, 20), 3);
        map.set_tile_word6(Position::new(19, 20), 3);
        assert_eq!(tile_has_aligned_terrain_3_or_8_pair(&map, center), 1);

        // Remove the horizontal pair; add a vertical pair with code 8.
        map.set_tile_word6(Position::new(21, 20), 0);
        map.set_tile_word6(Position::new(20, 21), 8);
        map.set_tile_word6(Position::new(20, 19), 8);
        assert_eq!(tile_has_aligned_terrain_3_or_8_pair(&map, center), 1);
    }

    #[test]
    fn tile_has_aligned_terrain_pair_requires_both_sides() {
        let mut map = GameMap::new();
        let center = Position::new(20, 20);

        // Only one horizontal neighbor and one vertical neighbor match.
        map.set_tile_word6(Position::new(21, 20), 3);
        map.set_tile_word6(Position::new(20, 21), 8);
        assert_eq!(tile_has_aligned_terrain_3_or_8_pair(&map, center), 0);
    }

    #[test]
    fn set_all_aux_flag1_sets_flag_without_touching_glyphs() {
        let mut map = GameMap::new();
        // Seed a distinct glyph and a cell that already has other flag bits.
        map.aux_cells_mut()[0].glyph = b'X';
        map.aux_cells_mut()[10].flags = 0x02;

        map.set_all_aux_flag1();

        assert!(map.aux_cells().iter().all(|c| c.flags & AUX_FLAG_01 != 0));
        assert_eq!(map.aux_cells()[0].glyph, b'X'); // glyph preserved
        assert_eq!(map.aux_cells()[10].flags, 0x03); // pre-existing bit kept
    }

    #[test]
    fn fill_all_tiles_terrain_2_sets_every_cell() {
        let mut map = GameMap::new();
        map.set_tile_word6(Position::new(0, 0), 6);
        map.set_tile_word6(Position::new(50, 25), 8);
        map.set_tile_word6(Position::new(99, 49), 0);

        fill_all_tiles_terrain_2(&mut map);

        assert!(map.tile_cells().iter().all(|c| c.word6 == 2));
    }

    #[test]
    fn set_tile_terrain_floor_writes_word6_two() {
        let mut map = GameMap::new();
        let pos = Position::new(12, 8);
        map.set_tile_word6(pos, 6);
        assert!(set_tile_terrain_floor(&mut map, pos));
        assert_eq!(map.tile_cell(pos).unwrap().word6, 2);
        assert!(!set_tile_terrain_floor(
            &mut map,
            Position::new(MAP_WIDTH, 0)
        ));
    }

    #[test]
    fn reset_playable_terrain_code_8_to_3_skips_border_tiles() {
        let mut map = GameMap::new();
        map.set_tile_word6(Position::new(1, 1), 8); // playable corner
        map.set_tile_word6(Position::new(0x62, 0x30), 8); // playable far corner
        map.set_tile_word6(Position::new(0, 0), 8); // border, must stay 8
        map.set_tile_word6(Position::new(0x63, 0x30), 8); // outside x, stays 8
        map.set_tile_word6(Position::new(10, 10), 5); // non-matching code

        let changed = reset_playable_terrain_code_8_to_3(&mut map);

        assert_eq!(changed, 2);
        assert_eq!(map.tile_cell(Position::new(1, 1)).unwrap().word6, 3);
        assert_eq!(map.tile_cell(Position::new(0x62, 0x30)).unwrap().word6, 3);
        assert_eq!(map.tile_cell(Position::new(0, 0)).unwrap().word6, 8);
        assert_eq!(map.tile_cell(Position::new(0x63, 0x30)).unwrap().word6, 8);
        assert_eq!(map.tile_cell(Position::new(10, 10)).unwrap().word6, 5);
    }

    #[test]
    fn all_surrounding_tiles_match_code_3_rejects_edge_center() {
        let mut map = GameMap::new();
        for x in 0..=1 {
            for y in 0..=1 {
                map.set_tile_word6(Position::new(x, y), 3);
            }
        }

        // Center (0, 0) has out-of-range neighbors, so the check fails.
        assert_eq!(
            all_surrounding_tiles_match_code_3(&map, Position::new(0, 0)),
            0
        );
    }

    #[test]
    fn grid_sizes_match_decompiled_allocations() {
        assert_eq!(TILE_GRID_BYTES, 0x9c40);
        assert_eq!(AUX_GRID_BYTES, 0x2710);
        assert_eq!(TILE_COLUMN_BYTES, 0x190);
        assert_eq!(AUX_COLUMN_BYTES, 0x64);
    }

    #[test]
    fn playable_bounds_match_original() {
        assert!(Position::new(1, 1).is_playable());
        assert!(Position::new(0x62, 0x30).is_playable());

        assert!(!Position::new(0, 1).is_playable());
        assert!(!Position::new(0x63, 1).is_playable());
        assert!(!Position::new(1, 0).is_playable());
        assert!(!Position::new(1, 0x31).is_playable());
    }

    #[test]
    fn game_map_initialization_matches_original() {
        let map = GameMap::new();
        let cell_count = MAP_WIDTH as usize * MAP_HEIGHT as usize;

        assert_eq!(map.tile_cells().len(), cell_count);
        assert_eq!(map.aux_cells().len(), cell_count);

        assert!(map
            .tile_cells()
            .iter()
            .all(|cell| *cell == TileCell::default()));
        assert!(map
            .aux_cells()
            .iter()
            .all(|cell| *cell == AuxCell::default()));
    }

    #[test]
    fn tile_index_matches_column_major_assembly_addressing() {
        assert_eq!(GameMap::tile_index(Position::new(0, 0)), Some(0));
        assert_eq!(GameMap::tile_index(Position::new(0, 1)), Some(1));
        assert_eq!(GameMap::tile_index(Position::new(1, 0)), Some(50));
        assert_eq!(GameMap::tile_index(Position::new(99, 49)), Some(4_999));

        assert_eq!(GameMap::tile_index(Position::new(100, 0)), None);
        assert_eq!(GameMap::tile_index(Position::new(0, 50)), None);
    }

    #[test]
    fn set_tile_word6_matches_original_state_change() {
        let mut map = GameMap::new();
        let position = Position::new(7, 9);

        assert!(map.set_tile_word6(position, 0x1234));
        assert_eq!(map.tile_cell(position).unwrap().word6, 0x1234);
        assert_eq!(map.tile_cell(position).unwrap().word0, 0);
        assert_eq!(map.tile_cell(position).unwrap().word2, 0);
        assert_eq!(map.tile_cell(position).unwrap().word4, 0);

        assert!(!map.set_tile_word6(Position::new(MAP_WIDTH, 0), 1));
    }

    #[test]
    fn set_tile_word6_after_cleanup_applies_tile_object_service_before_state_change() {
        let mut map = GameMap::new();
        let position = Position::new(7, 9);
        let tile_index = GameMap::tile_index(position).unwrap();
        let mut word0_table = vec![None; 0x012c];
        word0_table[4] = Some(99);
        map.tile_cells_mut()[tile_index] = TileCell {
            word0: 4,
            word2: 2,
            word4: 3,
            word6: 8,
        };

        assert_eq!(
            map.set_tile_word6_after_cleanup(position, 0x1234, &mut word0_table),
            Some(TileWord6SetResult {
                word0_service_update: Some(TileWord0ServiceUpdate {
                    slot: 4,
                    detached_head: Some(99),
                }),
            })
        );
        assert_eq!(
            map.tile_cell(position).unwrap(),
            &TileCell {
                word0: 0,
                word2: 2,
                word4: 3,
                word6: 0x1234,
            }
        );
        assert_eq!(word0_table[4], None);
    }

    #[test]
    fn set_tile_word6_after_cleanup_skips_tile_object_service_when_table_head_is_null() {
        let mut map = GameMap::new();
        let position = Position::new(7, 9);
        let tile_index = GameMap::tile_index(position).unwrap();
        let mut word0_table = vec![None; 0x012c];
        map.tile_cells_mut()[tile_index] = TileCell {
            word0: 4,
            ..TileCell::default()
        };

        assert_eq!(
            map.set_tile_word6_after_cleanup(position, 6, &mut word0_table),
            Some(TileWord6SetResult {
                word0_service_update: None,
            })
        );
        assert_eq!(map.tile_cell(position).unwrap().word0, 4);
        assert_eq!(map.tile_cell(position).unwrap().word6, 6);
    }

    #[test]
    fn set_tile_word6_after_cleanup_rejects_out_of_bounds_position() {
        let mut map = GameMap::new();
        let mut word0_table = vec![Some(1); 0x012c];

        assert_eq!(
            map.set_tile_word6_after_cleanup(Position::new(MAP_WIDTH, 0), 6, &mut word0_table),
            None
        );
        assert!(map
            .tile_cells()
            .iter()
            .all(|cell| *cell == TileCell::default()));
        assert!(word0_table.iter().all(|head| *head == Some(1)));
    }

    #[test]
    fn set_tile_word6_after_cleanup_overwrites_floor_terrain() {
        let mut map = GameMap::new();
        let position = Position::new(7, 9);
        let tile_index = GameMap::tile_index(position).unwrap();
        let mut word0_table = vec![None; 0x012c];
        map.tile_cells_mut()[tile_index] = TileCell {
            word6: 2,
            ..TileCell::default()
        };

        assert_eq!(
            map.set_tile_word6_after_cleanup(position, 6, &mut word0_table),
            Some(TileWord6SetResult {
                word0_service_update: None,
            })
        );
        assert_eq!(map.tile_cell(position).unwrap().word6, 6);
    }

    #[test]
    fn clear_map_tile_object_chain_clears_tile_and_table_slot() {
        let mut tile = TileCell {
            word0: 4,
            word2: 2,
            word4: 3,
            word6: 8,
        };
        let mut word0_table = vec![None; 0x012c];
        word0_table[4] = Some(99);

        assert_eq!(
            clear_map_tile_object_chain(&mut tile, &mut word0_table),
            Some(TileWord0ServiceUpdate {
                slot: 4,
                detached_head: Some(99),
            })
        );
        assert_eq!(
            tile,
            TileCell {
                word0: 0,
                word2: 2,
                word4: 3,
                word6: 8,
            }
        );
        assert_eq!(word0_table[4], None);
    }

    #[test]
    fn clear_map_tile_object_chain_returns_when_object_chain_is_zero() {
        let mut tile = TileCell::default();
        let mut word0_table = vec![None; 0x012c];
        word0_table[0] = Some(99);

        assert_eq!(
            clear_map_tile_object_chain(&mut tile, &mut word0_table),
            None
        );
        assert_eq!(tile, TileCell::default());
        assert_eq!(word0_table[0], Some(99));
    }

    #[test]
    fn clear_map_tile_feature_chain_clears_tile_and_table_slot() {
        let mut tile = TileCell {
            word0: 1,
            word2: 2,
            word4: 4,
            word6: 8,
        };
        let mut word4_table = vec![None; 0x03e8];
        word4_table[4] = Some(99);

        assert_eq!(
            clear_map_tile_feature_chain(&mut tile, &mut word4_table),
            Some(TileWord4ServiceUpdate {
                slot: 4,
                detached_head: Some(99),
            })
        );
        assert_eq!(
            tile,
            TileCell {
                word0: 1,
                word2: 2,
                word4: 0,
                word6: 8,
            }
        );
        assert_eq!(word4_table[4], None);
    }

    #[test]
    fn clear_map_tile_feature_chain_returns_when_feature_chain_is_zero() {
        let mut tile = TileCell::default();
        let mut word4_table = vec![None; 0x03e8];
        word4_table[0] = Some(99);

        assert_eq!(
            clear_map_tile_feature_chain(&mut tile, &mut word4_table),
            None
        );
        assert_eq!(tile, TileCell::default());
        assert_eq!(word4_table[0], Some(99));
    }

    #[test]
    fn clear_map_tile_feature_chain_clears_tile_when_table_slot_is_null() {
        let mut tile = TileCell {
            word4: 4,
            ..TileCell::default()
        };
        let mut word4_table = vec![None; 0x03e8];

        assert_eq!(
            clear_map_tile_feature_chain(&mut tile, &mut word4_table),
            Some(TileWord4ServiceUpdate {
                slot: 4,
                detached_head: None,
            })
        );
        assert_eq!(tile.word4, 0);
        assert_eq!(word4_table[4], None);
    }

    #[test]
    fn clear_map_tile_feature_chain_accepts_last_table_slot() {
        let mut tile = TileCell {
            word4: 0x03e7,
            ..TileCell::default()
        };
        let mut word4_table = vec![None; 0x03e8];
        word4_table[0x03e7] = Some(99);

        assert_eq!(
            clear_map_tile_feature_chain(&mut tile, &mut word4_table),
            Some(TileWord4ServiceUpdate {
                slot: 0x03e7,
                detached_head: Some(99),
            })
        );
        assert_eq!(tile.word4, 0);
        assert_eq!(word4_table[0x03e7], None);
    }

    #[test]
    fn clear_aux_glyphs_and_set_flag1_matches_original() {
        let mut map = GameMap::new();
        let first = Position::new(0, 0);
        let last = Position::new(99, 49);

        let first_index = GameMap::tile_index(first).unwrap();
        let last_index = GameMap::tile_index(last).unwrap();

        map.aux_cells_mut()[first_index] = AuxCell {
            glyph: b'@',
            flags: 0,
        };
        map.aux_cells_mut()[last_index] = AuxCell {
            glyph: b'X',
            flags: 0x80,
        };

        map.clear_aux_glyphs_and_set_flag1();

        assert_eq!(map.aux_cells()[first_index].glyph, b' ');
        assert_eq!(map.aux_cells()[first_index].flags, 0x01);
        assert_eq!(map.aux_cells()[last_index].glyph, b' ');
        assert_eq!(map.aux_cells()[last_index].flags, 0x81);
        assert!(map
            .aux_cells()
            .iter()
            .all(|cell| cell.glyph == b' ' && cell.flags & AUX_FLAG_01 != 0));
    }
}
