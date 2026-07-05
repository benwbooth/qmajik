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

/// Keypad direction deltas (`4057:0010` dy / `4057:0024` dx), indexed 0..=9.
const KEYPAD_DY: [i16; 10] = [0, 1, 1, 1, 0, 0, 0, -1, -1, -1];
const KEYPAD_DX: [i16; 10] = [0, -1, 0, 1, -1, 0, 1, -1, 0, 1];

/// `word6` of the tile at `(x, y)`; `0` (no terrain) out of the 100×50 grid — the
/// walk stays in-bounds, so this only guards the edge fan reads.
fn word6_at(map: &GameMap, x: i16, y: i16) -> u16 {
    if x < 0 || y < 0 {
        return 0;
    }
    map.tile_cell(Position {
        x: x as u16,
        y: y as u16,
    })
    .map(|c| c.word6)
    .unwrap_or(0)
}

/// Faithful translation of the walk collision check `0af5:1663`. Given a walk
/// position `(x, y)`, keypad `direction`, and the corridor terrain `code` being
/// carved, returns `true` (DOS `ax = 1`) when any relevant neighbour tile's
/// `word6` already equals `code` or the hard wall `8` — i.e. the step would touch
/// an existing corridor/wall — and `false` (DOS `ax = 0`) when the way is clear.
///
/// The direction delta is used at ×2 (the `shl` on the loaded delta), so
/// neighbours are probed two cells ahead, giving corridor spacing. Diagonals
/// (`1/3/7/9`) check the three cells of the `y + 2·dy` row AND the three of the
/// `x + 2·dx` column; verticals (`8/2`) only the `y + 2·dy` row; horizontals
/// (`6/4`) only the `x + 2·dx` column; other directions are always clear.
pub fn walk_step_blocked(map: &GameMap, x: i16, y: i16, direction: u16, code: u16) -> bool {
    let d = direction as usize & 0x0f;
    if d > 9 {
        return false;
    }
    let dx2 = KEYPAD_DX[d] * 2;
    let dy2 = KEYPAD_DY[d] * 2;
    let hits = |cx: i16, cy: i16| {
        let w = word6_at(map, cx, cy);
        w == code || w == HARD_WALL
    };
    match direction {
        1 | 3 | 7 | 9 => {
            for nx in [x - 1, x, x + 1] {
                if hits(nx, y + dy2) {
                    return true;
                }
            }
            for ny in [y - 1, y, y + 1] {
                if hits(x + dx2, ny) {
                    return true;
                }
            }
            false
        }
        8 | 2 => [x - 1, x, x + 1].iter().any(|&nx| hits(nx, y + dy2)),
        6 | 4 => [y - 1, y, y + 1].iter().any(|&ny| hits(x + dx2, ny)),
        _ => false,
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
    fn walk_step_blocked_detects_code_and_hard_wall_neighbors() {
        let mut map = GameMap::new();
        // Fresh map is all word6=0: a vertical step (dir 8, up) into empty space is
        // clear.
        assert!(!walk_step_blocked(&map, 50, 25, 8, WALL));
        // Put the carve code two cells up (y + 2*dy = 25 - 2 = 23) at x: now blocked.
        map.set_tile_word6(Position { x: 50, y: 23 }, WALL);
        assert!(walk_step_blocked(&map, 50, 25, 8, WALL));
        // A hard wall in the fan also blocks (dir 6, right: x + 2 = 52 column).
        let mut map2 = GameMap::new();
        assert!(!walk_step_blocked(&map2, 50, 25, 6, WALL));
        map2.set_tile_word6(Position { x: 52, y: 26 }, HARD_WALL);
        assert!(walk_step_blocked(&map2, 50, 25, 6, WALL));
        // Direction 5 (center) is always clear.
        assert!(!walk_step_blocked(&map2, 50, 25, 5, WALL));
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
