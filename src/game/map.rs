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

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct GameMap {
    tile_cells: Vec<TileCell>,
    aux_cells: Vec<AuxCell>,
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

    pub fn set_tile_word6(&mut self, position: Position, value: u16) -> bool {
        let Some(index) = Self::tile_index(position) else {
            return false;
        };

        self.tile_cells[index].word6 = value;
        true
    }
}

impl Default for GameMap {
    fn default() -> Self {
        Self::new()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn grid_sizes_match_decompiled_allocations() {
        assert_eq!(TILE_GRID_BYTES, 0x9c40);
        assert_eq!(AUX_GRID_BYTES, 0x2710);
        assert_eq!(TILE_COLUMN_BYTES, 0x190);
        assert_eq!(AUX_COLUMN_BYTES, 0x64);
    }

    #[test]
    fn playable_bounds_match_function_09854() {
        assert!(Position::new(1, 1).is_playable());
        assert!(Position::new(0x62, 0x30).is_playable());

        assert!(!Position::new(0, 1).is_playable());
        assert!(!Position::new(0x63, 1).is_playable());
        assert!(!Position::new(1, 0).is_playable());
        assert!(!Position::new(1, 0x31).is_playable());
    }

    #[test]
    fn game_map_initialization_matches_function_041d3() {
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
    fn set_tile_word6_matches_function_0ba4e_state_change() {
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
    fn clear_aux_glyphs_and_set_flag1_matches_function_0565b() {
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
