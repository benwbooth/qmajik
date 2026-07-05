//! Faithful translations of the level-generation routines (`09e77` master and
//! its helpers), plus the renderer-side terrain-code bridges the reimplemented
//! renderer needs. Generation is translated function-for-function from the
//! disassembly, exactly like the rest of the port — NOT reconstructed.

use crate::game::map::{GameMap, Position};
use crate::game::rng::Rng;

/// Open floor terrain code (`word6`); an actor may stand here.
pub const FLOOR: u16 = 2;
/// Soft/diggable wall terrain code.
pub const WALL: u16 = 3;
/// Hard (border) wall terrain code.
pub const HARD_WALL: u16 = 8;

/// Terrain-sheet tile index for wall cells — the solid green-brick tile. Faithful
/// to the DOS renderer: wall codes map to display glyph `0xDB`, which the draw
/// primitive `0x36f9c` blits as terrain tile 5 (`[5194:0x987]`).
pub const WALL_TILE: usize = 5;
/// Number of animated floor tiles. Open floor (word6 2 → glyph `0xFA`) draws
/// across terrain tiles 0..=4, the frame chosen each render by the global shimmer
/// counter `[4057:0x0a]` (rolled `one_to(5)` per frame in the render engine
/// `0aea5`) — all floor cells share one frame, a global floor shimmer.
pub const FLOOR_TILE_FRAMES: usize = 5;

/// Terrain-sheet tile index the renderer draws for a `word6` code at the current
/// floor-shimmer `frame`. Faithful two-stage mapping (word6 → display glyph via
/// the 11-byte table at `40ae:0x40cc`, then glyph → tile in `0x36f9c`): word6 2
/// (open floor) → animated floor tile `frame % 5`; word6 3/8 (wall) → tile 5.
pub fn terrain_tile_index(word6: u16, frame: usize) -> usize {
    match word6 {
        WALL | HARD_WALL => WALL_TILE,
        _ => frame % FLOOR_TILE_FRAMES,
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

/// Roll a fresh walk direction for a generation `style`, faithful to `0x9073`'s
/// per-style direction picks (`3eff:1e` random `%` a modulus, scaled):
/// - style 1: `(r % 4) * 2 + 2` → `{2,4,6,8}` (cardinal-heavy even steps);
/// - style 2: `(r % 4) * 2 + 1`, re-rolled if it lands on 5 → `{1,3,7}`;
/// - style 3: `(r % 9) + 1`, re-rolled if 5 → `{1,2,3,4,6,7,8,9}`.
fn roll_walk_direction(style: u16, rng: &mut Rng) -> u16 {
    match style {
        1 => (rng.next_raw() % 4) * 2 + 2,
        2 => loop {
            let s = (rng.next_raw() % 4) * 2 + 1;
            if s != 5 {
                return s;
            }
        },
        3 => loop {
            let s = (rng.next_raw() % 9) + 1;
            if s != 5 {
                return s;
            }
        },
        _ => 0,
    }
}

/// Faithful translation of the region generator `0x9073` — a corridor-carving
/// random walk that produces the level's floor. Terrain effect only; the
/// `0d01:000d` object placements it also performs are the object subsystem (a
/// boundary, wired separately), and the `3eff:1e` random source is the port's
/// seeded [`Rng`].
///
/// `style` (1/2/3) selects the direction distribution; `count_param` is the walk
/// length (`0` → derived `map_size_param * 0x32 + 0x64`). The walk starts at
/// `(50, 25)`. Each step it probes the next cell with [`walk_step_blocked`]: if
/// clear it advances by the keypad delta and carves floor (`word6 = 2`); if
/// blocked it re-rolls the direction and, after 16 consecutive blocks, teleports
/// to a random existing-floor tile with no object chain (re-anchoring to branch
/// the corridor). Runs `count` steps.
pub fn region_walk(
    map: &mut GameMap,
    word0_table: &[Option<usize>],
    rng: &mut Rng,
    style: u16,
    count_param: u16,
    map_size_param: u16,
) {
    let count = if count_param != 0 {
        count_param as i32
    } else {
        map_size_param as i32 * 0x32 + 0x64
    };
    let mut x: i16 = 0x32; // di
    let mut y: i16 = 0x19; // bp-0xc
    let mut stuck: i32 = 0; // bp-0xa
    let mut dir = roll_walk_direction(style, rng);
    let mut steps: i32 = 0;

    while steps < count {
        let next_x = x + KEYPAD_DX[(dir as usize) & 0xf];
        let next_y = y + KEYPAD_DY[(dir as usize) & 0xf];
        if walk_step_blocked(map, next_x, next_y, dir, FLOOR) {
            // Blocked: re-roll and count toward a stuck teleport.
            dir = roll_walk_direction(style, rng);
            stuck += 1;
            if stuck > 0x10 {
                stuck = 0;
                // Teleport to a random floor tile with no object chain.
                loop {
                    let tx = (rng.next_raw() % 0x60) as i16 + 2;
                    let ty = (rng.next_raw() % 0x2e) as i16 + 2;
                    let on_floor = word6_at(map, tx, ty) == FLOOR;
                    let has_object = map
                        .tile_cell(Position {
                            x: tx as u16,
                            y: ty as u16,
                        })
                        .map(|c| {
                            crate::game::map::map_tile_object_chain_head(c, word0_table).is_some()
                        })
                        .unwrap_or(false);
                    if on_floor && !has_object {
                        x = tx;
                        y = ty;
                        break;
                    }
                }
                // (object placement `0d01:000d` here is the object subsystem)
            }
        } else {
            // Clear: advance and carve floor.
            x += KEYPAD_DX[(dir as usize) & 0xf];
            y += KEYPAD_DY[(dir as usize) & 0xf];
            if let (Ok(ux), Ok(uy)) = (u16::try_from(x), u16::try_from(y)) {
                map.set_tile_word6(Position { x: ux, y: uy }, FLOOR);
            }
            // (probabilistic object placement `0d01:000d` here, scaled by map size)
            dir = roll_walk_direction(style, rng);
        }
        steps += 1;
    }
}

/// Faithful translation of the full-grid wall fill `095ab` — the level reset,
/// called before `09e77`. Over the entire 100×50 grid it sets each tile to
/// terrain `3` (soft wall) via `0af5:0afe` (`set_tile_word6_after_cleanup`) and
/// clears any existing object (`+0x00` chain), feature (`+0x04`), and word2
/// (`+0x02`) chains on the tile; on a freshly-built map those chain clears are
/// no-ops. The DOS routine ends with a record-pool reset (`337f:0b6f`, boundary).
pub fn fill_grid_wall(map: &mut GameMap, word0_table: &mut [Option<usize>]) {
    let mut si: u16 = 0;
    while (si as i16) < 0x64 {
        let mut di: u16 = 0;
        while (di as i16) < 0x32 {
            map.set_tile_word6_after_cleanup(Position { x: si, y: di }, 3, word0_table);
            // (feature `+0x04` and word2 `+0x02` chain clears here are no-ops on a
            //  freshly-built map; the object `+0x00` clear is done by the setter.)
            di = di.wrapping_add(1);
        }
        si = si.wrapping_add(1);
    }
}

/// Faithful translation of the master level generator `09e77` (in progress). It
/// fills the hard-wall border (`097c6` → [`border_fill`]), rolls `one_to(4)` and
/// dispatches through `09e77`'s jump table to select a corridor style — roll 1 =
/// none, rolls 2/3/4 = walk styles 1/2/3 — then runs the corridor walk (`0x9073`
/// → [`region_walk`]) with `count_param = 0` (so the walk length derives from
/// `map_size_param`).
///
/// The subsequent `09e77` passes — ~13 feature/room/object placement helpers
/// (`07f04`, `08063`, `083a2`, `0869b`, `08bca`, `08de5`, `987f`, `87e9`, `8b1e`,
/// `9c9f`, `96ea`, `9757`, and the region placer `07b44`) plus the CA smoothing —
/// are being translated separately and layered in here as each is finished. The
/// border + walk alone already yield a navigable corridor level.
pub fn generate_map(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    map_size_param: u16,
) {
    // The generation caller (0xae6a) fills the whole grid with wall (095ab)
    // before 09e77 carves through it; sequence it here for a self-contained cave.
    fill_grid_wall(map, word0_table);
    border_fill(map, word0_table);
    // one_to(4) -> jump table [cs:0x29cc]: roll 1 = no walk, 2/3/4 = style 1/2/3.
    let style = match rng.one_to(4) {
        2 => 1,
        3 => 2,
        4 => 3,
        _ => 0,
    };
    if style != 0 {
        // Snapshot the word0 table for the walk's teleport object-chain check
        // (the walk does not mutate it).
        let snapshot = word0_table.to_vec();
        region_walk(map, &snapshot, rng, style, 0, map_size_param);
    }
    // Pending faithful passes: feature/room/object placement + CA smoothing.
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
        // Floor animates across tiles 0..=4 by the shimmer frame; walls are tile 5.
        assert_eq!(terrain_tile_index(FLOOR, 0), 0);
        assert_eq!(terrain_tile_index(FLOOR, 3), 3);
        assert_eq!(terrain_tile_index(FLOOR, 7), 2); // 7 % 5
        assert_eq!(terrain_tile_index(WALL, 0), WALL_TILE);
        assert_eq!(terrain_tile_index(HARD_WALL, 3), WALL_TILE);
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
    fn region_walk_carves_connected_floor() {
        use crate::game::rng::Rng;
        let mut map = GameMap::new();
        let mut word0_table = vec![None; 0x12c];
        let mut rng = Rng::new(0x9073);
        // The master runs the border fill first, which contains the walk.
        border_fill(&mut map, &mut word0_table);
        // Walk carves floor (2) starting from (50,25).
        region_walk(&mut map, &word0_table, &mut rng, 3, 600, 0x14);
        let floor = (2u16..0x62)
            .flat_map(|x| (2u16..0x30).map(move |y| (x, y)))
            .filter(|&(x, y)| code_at(&map, x, y) == FLOOR)
            .count();
        assert!(floor > 50, "walk should carve floor corridors, got {floor}");
        // The start cell region is floor (carved on first clear step).
        // Flood from a known-carved cell reaches a connected corridor.
        let start = (2u16..0x62)
            .flat_map(|x| (2u16..0x30).map(move |y| (x, y)))
            .find(|&(x, y)| code_at(&map, x, y) == FLOOR)
            .expect("some floor carved");
        let mut seen = std::collections::HashSet::new();
        let mut stack = vec![start];
        while let Some((px, py)) = stack.pop() {
            if !seen.insert((px, py)) {
                continue;
            }
            // 8-connectivity: the walk carves diagonal corridors and the game
            // allows diagonal movement.
            for dx in -1i16..=1 {
                for dy in -1i16..=1 {
                    let nx = px as i16 + dx;
                    let ny = py as i16 + dy;
                    if nx >= 0 && ny >= 0 && code_at(&map, nx as u16, ny as u16) == FLOOR {
                        stack.push((nx as u16, ny as u16));
                    }
                }
            }
        }
        assert!(seen.len() > 20, "carved floor should be connected");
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
