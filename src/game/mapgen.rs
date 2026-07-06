//! Faithful translations of the level-generation routines (`09e77` master and
//! its helpers), plus the renderer-side terrain-code bridges the reimplemented
//! renderer needs. Generation is translated function-for-function from the
//! disassembly, exactly like the rest of the port — NOT reconstructed.

use crate::game::map::{
    reset_playable_terrain_code_8_to_3, reset_terrain_code_6_to_2, GameMap, Position,
    PLAYABLE_X_MAX, PLAYABLE_X_MIN, PLAYABLE_Y_MAX, PLAYABLE_Y_MIN,
};
use crate::game::rng::Rng;

/// Open floor terrain code (`word6`); an actor may stand here.
pub const FLOOR: u16 = 2;
/// Soft/diggable wall terrain code.
pub const WALL: u16 = 3;
/// Hard (border) wall terrain code.
pub const HARD_WALL: u16 = 8;
/// Transient "room floor material" (`word6 = 6`) laid by the feature generators
/// (`0af5:0a63`); normalized to floor `2` by `reset_terrain_code_6_to_2` at the end.
pub const FLOOR_MATERIAL: u16 = 6;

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

/// Maximum sight range (`052f8`'s per-axis delta gate `cmp ax,0x0c`).
pub const SIGHT_RADIUS: i32 = 12;

/// Line-of-sight trace `052f8` — is cell `(cx, cy)` visible from `(px, py)`? The
/// original gates on a per-axis delta `<= 0x0c` (radius 12), then walks the line
/// from the viewer to the cell; an intermediate tile whose `word6` is a wall
/// (`3` soft or `8` hard) blocks the view, but the destination tile is visible
/// even if it is itself a wall (so you see the walls bounding the lit area, not
/// what lies beyond). This is the fog-of-war: only currently-visible cells draw.
pub fn line_of_sight(map: &GameMap, px: i32, py: i32, cx: i32, cy: i32) -> bool {
    if (cx - px).abs() > SIGHT_RADIUS || (cy - py).abs() > SIGHT_RADIUS {
        return false;
    }
    // Bresenham from the viewer toward the cell; block on an intermediate wall.
    let (mut x, mut y) = (px, py);
    let dx = (cx - px).abs();
    let dy = -(cy - py).abs();
    let sx = if px < cx { 1 } else { -1 };
    let sy = if py < cy { 1 } else { -1 };
    let mut err = dx + dy;
    loop {
        if x == cx && y == cy {
            return true; // reached the cell — visible (even if it is a wall, and
                         // trivially for the viewer's own tile: start == dest)
        }
        // The viewer's own tile never blocks; intermediate walls do.
        if !(x == px && y == py) {
            let w6 = word6_at(map, x as i16, y as i16);
            if w6 == WALL || w6 == HARD_WALL {
                return false;
            }
        }
        let e2 = 2 * err;
        if e2 >= dy {
            err += dy;
            x += sx;
        }
        if e2 <= dx {
            err += dx;
            y += sy;
        }
    }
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
/// A mid-generation populate request (`0d01:000d`/`172c` call sites): the
/// original spawns objects inline at these tiles; the runtime materializes
/// them after generation via its spawn tables.
#[derive(Debug, Clone, Copy)]
pub struct PopulateEvent {
    pub x: i16,
    pub y: i16,
    /// 0 = tile populate (`0d01:000d`); 1 = star center (`0d01:172c`).
    pub kind: u8,
}

pub fn region_walk(
    map: &mut GameMap,
    word0_table: &[Option<usize>],
    rng: &mut Rng,
    style: u16,
    count_param: u16,
    map_size_param: u16,
    populate: &mut Vec<PopulateEvent>,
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
                // The landing does NOT carve; with count_param == 0 the
                // original spawns an object at the landing (`0d01:000d`,
                // whose internal draws are the object subsystem's — modeled
                // separately). The walk itself consumes nothing more here:
                // control returns to the loop tail without a direction
                // re-roll (`0x9275 -> 0x938E`).
            }
        } else {
            // Clear: advance and carve floor.
            x += KEYPAD_DX[(dir as usize) & 0xf];
            y += KEYPAD_DY[(dir as usize) & 0xf];
            if let (Ok(ux), Ok(uy)) = (u16::try_from(x), u16::try_from(y)) {
                map.set_tile_word6(Position { x: ux, y: uy }, FLOOR);
            }
            #[cfg(test)]
            if let Ok(path) = std::env::var("QMAJIK_SEEDLOG") {
                use std::io::Write;
                let mut f = std::fs::OpenOptions::new()
                    .create(true)
                    .append(true)
                    .open(path)
                    .unwrap();
                writeln!(f, "{},{},{}", x, y, rng.state()).unwrap();
            }
            // The per-step FEATURE roll (`0x92B9`): `one_to(band)` where the
            // band is 100 below depth 10, 200 below 20, else 6000; a 1 spawns
            // an object at the carved tile (`0d01:000d`). The roll consumes
            // the stream EVERY step (this was the timeline divergence).
            let band = if map_size_param < 10 {
                100
            } else if map_size_param < 0x14 {
                200
            } else {
                6000
            };
            if rng.one_to(band) < 2 {
                // The feature hit spawns an object at the carved tile
                // (`0x92EE` -> `0d01:000d`, skipped for room-6 tiles).
                populate.push(PopulateEvent { x, y, kind: 0 });
            }
            // The TURN roll (`0x9329`): `rand % 10 <= 2` (30%) re-rolls the
            // direction; otherwise the walk continues straight.
            if rng.next_raw() % 10 <= 2 {
                dir = roll_walk_direction(style, rng);
            }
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

// -------------------------------------------------------------------------
// The macro-grid feature layer (`09e77` §`0x9ef1..0xa659`) — what makes levels
// rich: 11..30 rooms/disks/wedges/blobs/tunnels placed over a 5×8 macro grid,
// then a connector pass that carries corridors between them. All "floor" material
// is laid as code 6 (→ 2 at the end); hard cores/pillars as code 8 (→ 3).
// -------------------------------------------------------------------------

/// In-bounds predicate `0x74e:0x2374` (flat `0x9854`): returns true iff
/// `1 <= x <= 98 && 1 <= y <= 48` (the playable rectangle, inside the border).
fn in_bounds(x: i32, y: i32) -> bool {
    x >= PLAYABLE_X_MIN as i32
        && x <= PLAYABLE_X_MAX as i32
        && y >= PLAYABLE_Y_MIN as i32
        && y <= PLAYABLE_Y_MAX as i32
}

fn word6_of(map: &GameMap, x: i32, y: i32) -> u16 {
    word6_at(map, x as i16, y as i16)
}

/// `0af5:0a63`: lay floor material — leave existing floor `2`, else write `6`.
/// Returns `true` if the tile was already floor `2` (a corridor was overlapped).
fn set_floor_material(map: &mut GameMap, x: i32, y: i32) -> bool {
    if !in_bounds(x, y) {
        return false;
    }
    let pos = Position {
        x: x as u16,
        y: y as u16,
    };
    // The cell setter (`0af5:0a63`, tail `0xBA1D`): a floor-2 tile SKIPS
    // the 6-write (`jz 0xba47`) — corridor floors are preserved; the
    // rasterizer's own ==2 check sets the touches-corridor flag.
    if word6_of(map, x, y) == FLOOR {
        return true;
    }
    map.set_tile_word6(pos, FLOOR_MATERIAL);
    false
}

/// Write a hard core/pillar (`word6 = 8`) at a playable tile.
fn set_hard_core(map: &mut GameMap, x: i32, y: i32) {
    if in_bounds(x, y) {
        map.set_tile_word6(
            Position {
                x: x as u16,
                y: y as u16,
            },
            HARD_WALL,
        );
    }
}

/// Whether `(x, y)` is a wall pinch (`0x74e:0x94e`): squeezed between two walls
/// (`word6` 3 or 8) either horizontally or vertically. Where the carver drops doors.
fn is_pinch(map: &GameMap, x: i32, y: i32) -> bool {
    let wall = |x: i32, y: i32| matches!(word6_of(map, x, y), WALL | HARD_WALL);
    (wall(x + 1, y) && wall(x - 1, y)) || (wall(x, y + 1) && wall(x, y - 1))
}

/// `0x7b44`: carve a corridor / connector from `(x1,y1)` to `(x2,y2)`. It walks the
/// line with a custom truncating-division DDA (advance X when `|2·dxr| >= |dyr|`,
/// Y when `|2·dyr| >= |dxr|`; both can fire → diagonal). Carving begins once the
/// walk first meets a soft wall `3`, then it writes the spine as floor `2`; ~1/20
/// of calls also "widen" by carving two random in-bounds neighbours as room
/// material `6`; it stops early when it reaches a tile whose `word6 == sentinel`.
/// Object/door drops (`0d01:0d`) are the object subsystem — a boundary — but their
/// RNG rolls (the `one_to(door_limit)` pinch check) are replayed to keep the stream
/// in sync. `level` (the dungeon depth) only scales that door probability.
fn corridor_carve(
    map: &mut GameMap,
    rng: &mut Rng,
    x1: i32,
    y1: i32,
    x2: i32,
    y2: i32,
    sentinel: u16,
    level: u16,
) {
    if !in_bounds(x1, y1) || !in_bounds(x2, y2) {
        return;
    }
    let widen_enabled = rng.one_to(20) == 1;
    let door_limit = if level < 10 {
        200
    } else if level < 20 {
        400
    } else {
        2000
    };
    let (mut sx, mut sy) = (x1, y1);
    let mut carving = false;
    let mut dxr = x2 - sx;
    let mut dyr = y2 - sy;
    while dxr != 0 || dyr != 0 {
        // Begin carving on the first soft wall met.
        if !carving && word6_of(map, sx, sy) == WALL {
            carving = true;
        }
        // Stop when reaching a tile equal to the sentinel (once carving).
        if carving && sentinel != 0 && word6_of(map, sx, sy) == sentinel {
            return;
        }
        // Door at a wall pinch (boundary — the RNG roll is replayed for sync).
        if carving
            && rng.one_to(door_limit) == 1
            && word6_of(map, sx, sy) == WALL
            && is_pinch(map, sx, sy)
        {
            // 0d01:0d door drop — object subsystem boundary.
        }
        // Carve the spine as floor.
        if carving {
            map.set_tile_word6(
                Position {
                    x: sx as u16,
                    y: sy as u16,
                },
                FLOOR,
            );
        }
        // Widen: two random in-bounds neighbours become room material 6.
        if widen_enabled && carving {
            for _ in 0..2 {
                loop {
                    let d = rng.one_to(9) as usize;
                    if d == 5 {
                        continue;
                    }
                    let (nx, ny) = (sx + KEYPAD_DX[d] as i32, sy + KEYPAD_DY[d] as i32);
                    if in_bounds(nx, ny) {
                        set_floor_material(map, nx, ny);
                        break;
                    }
                }
            }
        }
        // Custom trunc-division DDA step.
        if dyr == 0 || (2 * dxr) / dyr != 0 {
            sx += dxr.signum();
        }
        if dxr == 0 || (2 * dyr) / dxr != 0 {
            sy += dyr.signum();
        }
        dxr = x2 - sx;
        dyr = y2 - sy;
    }
}

/// Shared Euclidean disk fill (`si*si + di*di <= r*r`, four symmetric quadrants,
/// each in-bounds-gated) — the body of both disk features. Material code 6.
fn disk_fill(map: &mut GameMap, ax: i32, ay: i32, radius: i32) -> bool {
    let mut overlapped = false;
    let r2 = radius * radius;
    for si in 0..=radius {
        for di in 0..=radius {
            if si * si + di * di <= r2 {
                // `set_floor_material` is itself in-bounds-gated and returns the
                // was-already-floor flag, matching `0x74e:0x2374` + `word6==2`.
                // Quadrant order per the si=0 timeline runs: (+x,+y),
                // (-x,+y), (+x,-y), (-x,-y).
                overlapped |= set_floor_material(map, ax + si, ay + di);
                overlapped |= set_floor_material(map, ax - si, ay + di);
                overlapped |= set_floor_material(map, ax + si, ay - di);
                overlapped |= set_floor_material(map, ax - si, ay - di);
            }
        }
    }
    overlapped
}

/// Feature 2 (`0x8063`): a large filled disk. Radius `raw%6+4` (19/20) or
/// `raw%10+10` (1/20). The `raw%30` depth roll only gates unreachable dead code in
/// the original — replayed here purely to keep the RNG stream in sync.
fn feature_disk1(map: &mut GameMap, rng: &mut Rng, ax: i32, ay: i32, depth: u16) -> bool {
    let radius = if rng.next_raw() % 20 < 19 {
        (rng.next_raw() % 6) as i32 + 4
    } else {
        (rng.next_raw() % 10) as i32 + 10
    };
    let _ = rng.next_raw() % 30 < depth; // dead-code gate; RNG parity only
    disk_fill(map, ax, ay, radius)
}

/// Feature 7 (`0x87e9`): a small filled disk, radius `raw%4+3`. The `raw%30` gate
/// and `one_to(3)+2` bound only feed dead code; replayed for RNG parity.
fn feature_disk2(map: &mut GameMap, rng: &mut Rng, ax: i32, ay: i32, depth: u16) -> bool {
    let radius = (rng.next_raw() % 4) as i32 + 3;
    let _ = rng.next_raw() % 30 < depth; // dead-code gate; RNG parity only
    let _ = rng.one_to(3) + 2; // loose inner bound (never changes output); parity
    disk_fill(map, ax, ay, radius)
}

/// Feature 1 (`0x7f04`): a rectangular room — each side `min/max`-clamped to
/// `anchor ± (2 + raw%7)`. If `raw%30 < depth`, interior tiles get a 1/10 hard-wall
/// pillar. Iterated x-outer / y-inner, matching the original's RNG order.
fn feature_rect(map: &mut GameMap, rng: &mut Rng, ax: i32, ay: i32, depth: u16) -> bool {
    let pillars = rng.next_raw() % 30 < depth;
    let x_max = (ax + 2 + (rng.next_raw() % 7) as i32).min(98);
    let x_min = (ax - 2 - (rng.next_raw() % 7) as i32).max(1);
    let y_max = (ay + 2 + (rng.next_raw() % 7) as i32).min(48);
    let y_min = (ay - 2 - (rng.next_raw() % 7) as i32).max(1);
    let mut overlapped = false;
    for x in x_min..=x_max {
        for y in y_min..=y_max {
            overlapped |= set_floor_material(map, x, y);
            if pillars && x > x_min && x < x_max && y > y_min && y < y_max {
                if rng.next_raw() % 10 == 0 {
                    set_hard_core(map, x, y);
                }
            }
        }
    }
    overlapped
}

/// Feature 3 (`0x83a2`): a disk of floor (radius `raw%5+4`) with a concentric inner
/// hard-wall disk (radius `raw%(outer-3)+1`, or 1).
fn feature_disk_with_core(map: &mut GameMap, rng: &mut Rng, ax: i32, ay: i32) -> bool {
    let outer = (rng.next_raw() % 5) as i32 + 4;
    let overlapped = disk_fill(map, ax, ay, outer);
    let inner = if outer - 3 > 0 {
        (rng.next_raw() % (outer - 3) as u16) as i32 + 1
    } else {
        1
    };
    let inner2 = inner * inner;
    for si in 0..=inner {
        for di in 0..=inner {
            // STRICT: the original's core writes only the center at
            // inner=1 (timeline: (52,18) x4, no diamond) — `<`, not `<=`.
            if si * si + di * di < inner2 {
                set_hard_core(map, ax + si, ay + di);
                set_hard_core(map, ax + si, ay - di);
                set_hard_core(map, ax - si, ay + di);
                set_hard_core(map, ax - si, ay - di);
            }
        }
    }
    overlapped
}

/// Feature 5 (`0x869b`): a rectangle of floor (each side `2 + raw%6`, rolled in the
/// order right/left/y+/y−) with an inner rectangle of hard wall, each edge pulled
/// in by `one_to(side_extent)`.
fn feature_rect_with_core(map: &mut GameMap, rng: &mut Rng, ax: i32, ay: i32) -> bool {
    let mut x_hi = ax + (rng.next_raw() % 6) as i32 + 2;
    let mut x_lo = ax - 2 - (rng.next_raw() % 6) as i32;
    let mut y_hi = ay + (rng.next_raw() % 6) as i32 + 2;
    let mut y_lo = ay - 2 - (rng.next_raw() % 6) as i32;
    let mut overlapped = false;
    for x in x_lo..=x_hi {
        for y in y_lo..=y_hi {
            overlapped |= set_floor_material(map, x, y);
        }
    }
    x_hi -= rng.one_to((x_hi - ax) as u16) as i32 + 1;
    x_lo = ax - rng.one_to((ax - x_lo) as u16) as i32 + 1;
    y_hi = ay + rng.one_to((y_hi - ay) as u16) as i32 - 1;
    y_lo = ay - rng.one_to((ay - y_lo) as u16) as i32 + 1;
    for x in x_lo..=x_hi {
        for y in y_lo..=y_hi {
            set_hard_core(map, x, y);
        }
    }
    overlapped
}

/// Feature 6 (`0x8de5`): a star/blob — a 3×3 hub, then arms (diagonal `|si|==|di|`
/// OR axial `si==0||di==0`, chosen 50/50 by `one_to(20)>=11`) over box `-R..R-1`
/// (`R = one_to(5)+4`), plus optional per-cell fuzzy spurs (`one_to(20)>=11`): for
/// every in-bounds box cell, two random adjacent (`one_to(9)`, reroll on 5/OOB)
/// neighbours. All material code 6.
fn feature_blob(map: &mut GameMap, rng: &mut Rng, ax: i32, ay: i32) -> bool {
    let axial_arms = rng.one_to(20) >= 11;
    let spurs = rng.one_to(20) >= 11;
    let radius = rng.one_to(5) as i32 + 4;
    let mut overlapped = false;
    for si in -radius..radius {
        for di in -radius..radius {
            if (-1..=1).contains(&si) && (-1..=1).contains(&di) {
                overlapped |= set_floor_material(map, ax + si, ay + di);
            }
            if !in_bounds(ax + si, ay + di) {
                continue;
            }
            let on_arm = if !axial_arms {
                si.abs() == di.abs()
            } else {
                si == 0 || di == 0
            };
            if on_arm {
                overlapped |= set_floor_material(map, ax + si, ay + di);
            }
            if spurs {
                for _ in 0..2 {
                    loop {
                        let d = rng.one_to(9) as usize;
                        if d == 5 {
                            continue;
                        }
                        let (tx, ty) =
                            (ax + si + KEYPAD_DX[d] as i32, ay + di + KEYPAD_DY[d] as i32);
                        if in_bounds(tx, ty) {
                            set_floor_material(map, tx, ty);
                            break;
                        }
                    }
                }
            }
        }
    }
    overlapped
}

/// Feature 4 (`0x8bca`): a tapering triangular wedge of floor material `6`. In
/// random mode (`dir==0`) it rolls `dir = one_to(18)/2` and two independent
/// `one_to(10)+10` (11..20) rolls for the base width and step count; the row width
/// shrinks 2 per step (one cell), laid perpendicular (`RING[dir]`) to the spine,
/// which advances by `KEYPAD_D[dir]`. Also called with explicit `dir`/`length` by
/// the tunnel.
fn wedge(map: &mut GameMap, rng: &mut Rng, x: i32, y: i32, mut dir: i32, length: i32) -> bool {
    let mut overlapped = false;
    if dir == 0 {
        dir = rng.one_to(18) as i32 / 2; // 0..9, truncating
    }
    let (width_base, num_steps) = if length != 0 {
        (length * 2, length)
    } else {
        (rng.one_to(10) as i32 + 10, rng.one_to(10) as i32 + 10)
    };
    let dir = (dir as usize) & 0xf;
    let perp = RING[dir.min(9)] as usize;
    // origin spine tile
    overlapped |= set_floor_material(map, x, y);
    let (mut cx, mut cy) = (x, y);
    let mut i = 0;
    while i < num_steps {
        let mut w = width_base - i * 2;
        let (mut sx, mut sy) = (cx + KEYPAD_DX[perp] as i32, cy + KEYPAD_DY[perp] as i32);
        loop {
            w -= 2;
            if w <= 0 {
                break;
            }
            overlapped |= set_floor_material(map, sx, sy);
            sx += KEYPAD_DX[perp] as i32;
            sy += KEYPAD_DY[perp] as i32;
        }
        cx += KEYPAD_DX[dir.min(9)] as i32;
        cy += KEYPAD_DY[dir.min(9)] as i32;
        if !in_bounds(cx, cy) {
            break;
        }
        i += 1;
    }
    overlapped
}

/// Feature 8 (`0x8b1e`): a 4-armed star of thick wedges. One shared `length`
/// (`one_to(5)+5`), a start `dir` (`one_to(9)`, reroll on 5); all four wedges
/// radiate from the SAME origin, the heading rotated a fixed 90° (`RING[RING[dir]]`)
/// per arm. (The `0d01:172c` object drop at the origin is an object-subsystem
/// boundary.)
fn thick_tunnel(
    map: &mut GameMap,
    rng: &mut Rng,
    ax: i32,
    ay: i32,
    populate: &mut Vec<PopulateEvent>,
) -> bool {
    let mut overlapped = false;
    let length = rng.one_to(5) as i32 + 5;
    let mut dir = loop {
        let d = rng.one_to(9);
        if d != 5 {
            break d as usize;
        }
    };
    for _ in 0..4 {
        overlapped |= wedge(map, rng, ax, ay, dir as i32, length);
        dir = RING[RING[dir] as usize] as usize; // 90° CW
    }
    // The star's center placement (`0x8B95`: `0d01:172c(cx, cy,
    // depth/0x14+1, depth)`).
    populate.push(PopulateEvent {
        x: ax as i16,
        y: ay as i16,
        kind: 1,
    });
    overlapped
}

/// The keypad-neighbour 45°-CW ring rotation (`PERP`/`[4057:0x38]`): `RING[dir]` is
/// `dir` turned one ring step clockwise (`1→2→3→6→9→8→7→4→1`, `5→5`).
const RING: [u16; 10] = [0, 2, 3, 6, 1, 5, 9, 4, 7, 8];

/// The macro-grid feature layer: seed 11..30 of the 5×8 macro cells, place a
/// rolled feature at each, then connect any placed-but-isolated cells with
/// corridors. Faithful to `09e77`'s `0x9ef1..0xa659`.
fn place_macro_grid_features(
    map: &mut GameMap,
    rng: &mut Rng,
    depth: u16,
    populate: &mut Vec<PopulateEvent>,
) {
    #[cfg(test)]
    if std::env::var("QMAJIK_SEEDLOG").is_ok() {
        eprintln!("RUST picker-entry seed: {}", rng.state());
    }
    let mut alive = [[false; 8]; 5];
    let mut placed = [[false; 8]; 5];
    let mut anchor = [[(0i32, 0i32); 8]; 5];

    // Seed: n = 20 + one_to(20) - 10  ∈ 11..30 alive macro-cells.
    let n = 20 + rng.one_to(20) as i32 - 10;
    for _ in 0..n {
        let r1 = (rng.next_raw() % 5) as usize;
        let r2 = (rng.next_raw() % 8) as usize;
        alive[r1][r2] = true;
    }

    // Dispatch a feature at each alive cell.
    for si in 0..5usize {
        for di in 0..8usize {
            if !alive[si][di] {
                continue;
            }
            let ax = (di as i32 * 13).clamp(6, 94);
            let ay = (si as i32 * 9).clamp(6, 44);
            anchor[si][di] = (ax, ay);
            #[cfg(test)]
            if std::env::var("QMAJIK_SEEDLOG").is_ok() {
                eprintln!("RUST feature entry seed {}", rng.state());
            }
            let overlapped = match rng.one_to(9) {
                1 => feature_rect(map, rng, ax, ay, depth),
                2 => feature_disk1(map, rng, ax, ay, depth),
                3 => feature_disk_with_core(map, rng, ax, ay),
                4 => wedge(map, rng, ax, ay, 0, 0), // random mode
                5 => feature_rect_with_core(map, rng, ax, ay),
                6 => feature_blob(map, rng, ax, ay),
                // The original's kind jump table ([cs:0x2c38], verified from
                // the binary): kind 7 -> 0x8b1e (4-armed star) and kind 8 ->
                // 0x87e9 (small disk) — the previous arms were swapped.
                7 => thick_tunnel(map, rng, ax, ay, populate),
                8 => feature_disk2(map, rng, ax, ay, depth),
                _ => {
                    // roll 9: `0x987f` monster lair (writes NO terrain — the
                    // creature subsystem, a boundary) above depth 7, else `0x8063`.
                    if depth > 7 {
                        false
                    } else {
                        feature_disk1(map, rng, ax, ay, depth)
                    }
                }
            };
            placed[si][di] = overlapped;
        }
    }

    // Fallback: if no feature reported overlapping a corridor, connect each alive
    // cell to a random existing-floor tile.
    let any_placed = (0..5).any(|si| (0..8).any(|di| alive[si][di] && placed[si][di]));
    if !any_placed {
        for si in 0..5usize {
            for di in 0..8usize {
                if !alive[si][di] {
                    continue;
                }
                let (ax, ay) = anchor[si][di];
                for _ in 0..256 {
                    let sx = (rng.next_raw() % 0x60) as i32 + 2;
                    let sy = (rng.next_raw() % 0x2e) as i32 + 2;
                    if word6_of(map, sx, sy) == FLOOR {
                        corridor_carve(map, rng, ax, ay, sx, sy, FLOOR, depth);
                        break;
                    }
                }
                placed[si][di] = true;
            }
        }
    }

    // NOTE: the original (`0xA343`) runs its connector fallback ONLY when
    // no cell has both flags (nothing touched the corridor) — there is no
    // unconditional per-isolated-cell connector pass (the previous pass
    // here was unfaithful and is removed; timeline-verified).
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
) -> Vec<PopulateEvent> {
    let mut populate = Vec::new();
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
        region_walk(map, &snapshot, rng, style, 0, map_size_param, &mut populate);
    }
    // The macro-grid feature layer (rooms/disks/wedges/blobs/tunnels + connectors)
    // — the level richness. `map_size_param` stands in for the dungeon depth.
    place_macro_grid_features(map, rng, map_size_param, &mut populate);
    // Normalize: room material 6 → floor 2 (whole grid), then interior hard cores
    // 8 → soft wall 3 (border 8 preserved).
    reset_terrain_code_6_to_2(map);
    reset_playable_terrain_code_8_to_3(map);
    populate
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
        region_walk(
            &mut map,
            &word0_table,
            &mut rng,
            3,
            600,
            0x14,
            &mut Vec::new(),
        );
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

#[cfg(test)]
mod histogram_probe {
    use super::*;
    use crate::game::rng::Rng;

    #[test]
    fn mapgen_histogram_probe() {
        let mut map = crate::game::map::GameMap::new();
        let mut rng = Rng::new(0x1234);
        let mut word0_table = vec![None; 5000];
        let _populate = generate_map(&mut map, &mut word0_table, &mut rng, 75);
        // (floor-write order instrumentation lives in set_tile paths when
        //  QMAJIK_FLOORLOG is set — see map.rs)
        let mut counts = std::collections::BTreeMap::new();
        for x in 0..100u16 {
            for y in 0..50u16 {
                let w = map
                    .tile_cell(crate::game::map::Position::new(x, y))
                    .map(|c| c.word6)
                    .unwrap_or(0xffff);
                *counts.entry(w).or_insert(0usize) += 1;
            }
        }
        eprintln!("RUST MAP HISTOGRAM seed 0x1234 depth 75: {counts:?}");
        if let Ok(path) = std::env::var("RUST_MAPOUT") {
            use std::io::Write;
            let mut f = std::fs::File::create(path).unwrap();
            for x in 0..100u16 {
                let row: Vec<String> = (0..50u16)
                    .map(|y| {
                        map.tile_cell(crate::game::map::Position::new(x, y))
                            .map(|c| c.word6.to_string())
                            .unwrap_or_default()
                    })
                    .collect();
                writeln!(f, "{}", row.join(",")).unwrap();
            }
        }
        // The FULL histogram of the byte-identical grid (zero differences
        // vs the original executing under the oracle, seed 0x1234 depth 75;
        // void-0 ≡ wall-3 encoding normalized).
        assert_eq!(counts.get(&2), Some(&1981));
        assert_eq!(counts.get(&3), Some(&2723));
        assert_eq!(counts.get(&8), Some(&296));
    }
}
