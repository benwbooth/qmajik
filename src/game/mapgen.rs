//! Faithful translations of the level-generation routines (`09e77` master and
//! its helpers), plus the renderer-side terrain-code bridges the reimplemented
//! renderer needs. Generation is translated function-for-function from the
//! disassembly, exactly like the rest of the port — NOT reconstructed.

use crate::game::map::{GameMap, Position};

/// Open floor terrain code (`word6`); an actor may stand here.
pub const FLOOR: u16 = 2;
/// Soft/diggable wall terrain code.
pub const WALL: u16 = 3;
/// Hard (border) wall terrain code.
pub const HARD_WALL: u16 = 8;

/// Terrain-sheet tile index the reimplemented renderer draws for a `word6` code.
/// (Renderer-side mapping; the original blits terrain via BGI, reimplemented here.)
pub const FLOOR_TILE: usize = 1;
pub const WALL_TILE: usize = 0;

/// Map a tile's terrain code to a decoded terrain-sheet tile index.
pub fn terrain_tile_index(word6: u16) -> usize {
    match word6 {
        WALL | HARD_WALL => WALL_TILE,
        _ => FLOOR_TILE,
    }
}

/// Whether an actor may enter a tile of this terrain code — matches the movement
/// code's blocked-terrain check (`plan_actor_tile_entry`: codes 3 and 8 block).
pub fn passable(word6: u16) -> bool {
    word6 != WALL && word6 != HARD_WALL
}

/// Faithful translation of the border fill `097c6`. It draws a hard-wall
/// (terrain code `8`) border around the full 100×50 tile grid via the tile
/// setter `0af5:0afe` (`set_tile_word6_after_cleanup`):
/// - first loop `si` (x) `0..0x64`: sets `(x, 0)` and `(x, 0x31)` — top/bottom rows;
/// - second loop `si` (y) `0..0x32`: sets `(0, y)` and `(0x63, y)` — left/right cols.
///
/// The setter's 4th DOS argument (`4057:0120`) is not read by `0af5:0afe`, so it
/// is dropped here. On a freshly-built map the word0 cleanup is a no-op.
pub fn border_fill(map: &mut GameMap, word0_table: &mut [Option<usize>]) {
    let mut si: u16 = 0;
    while (si as i16) < 0x64 {
        map.set_tile_word6_after_cleanup(Position { x: si, y: 0 }, 8, word0_table);
        map.set_tile_word6_after_cleanup(Position { x: si, y: 0x31 }, 8, word0_table);
        si = si.wrapping_add(1);
    }
    let mut si: u16 = 0;
    while (si as i16) < 0x32 {
        map.set_tile_word6_after_cleanup(Position { x: 0, y: si }, 8, word0_table);
        map.set_tile_word6_after_cleanup(Position { x: 0x63, y: si }, 8, word0_table);
        si = si.wrapping_add(1);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn code_at(map: &GameMap, x: u16, y: u16) -> u16 {
        map.tile_cell(Position { x, y })
            .map(|c| c.word6)
            .unwrap_or(0)
    }

    #[test]
    fn passable_and_tile_index_match_terrain_model() {
        assert!(passable(FLOOR));
        assert!(!passable(WALL));
        assert!(!passable(HARD_WALL));
        assert_eq!(terrain_tile_index(FLOOR), FLOOR_TILE);
        assert_eq!(terrain_tile_index(WALL), WALL_TILE);
        assert_eq!(terrain_tile_index(HARD_WALL), WALL_TILE);
    }

    #[test]
    fn border_fill_walls_the_full_grid_edge() {
        let mut map = GameMap::new();
        let mut word0_table = vec![None; 0x12c];
        border_fill(&mut map, &mut word0_table);
        // Corners + edges are hard wall (8).
        assert_eq!(code_at(&map, 0, 0), HARD_WALL);
        assert_eq!(code_at(&map, 0x63, 0), HARD_WALL);
        assert_eq!(code_at(&map, 0, 0x31), HARD_WALL);
        assert_eq!(code_at(&map, 0x63, 0x31), HARD_WALL);
        assert_eq!(code_at(&map, 50, 0), HARD_WALL); // top row
        assert_eq!(code_at(&map, 50, 0x31), HARD_WALL); // bottom row
        assert_eq!(code_at(&map, 0, 25), HARD_WALL); // left col
        assert_eq!(code_at(&map, 0x63, 25), HARD_WALL); // right col
                                                        // Interior untouched (still 0 from a fresh map).
        assert_eq!(code_at(&map, 50, 25), 0);
    }
}
