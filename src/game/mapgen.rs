//! Faithful translations of the level-generation routines (`09e77` master and
//! its helpers), plus the renderer-side terrain-code bridges the reimplemented
//! renderer needs. Generation is translated function-for-function from the
//! disassembly, exactly like the rest of the port — NOT reconstructed.

use crate::game::map::{
    clear_map_tile_object_chain, map_tile_object_chain_head, reset_playable_terrain_code_8_to_3,
    reset_terrain_code_6_to_2, tile_has_aligned_terrain_3_or_8_pair, GameMap, Position,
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

/// Line-of-sight trace `052f8` — is cell `(cx, cy)` visible from `(px, py)`?
/// Uses the DOS map-path walker (`trace::line_of_sight_map_path`) with per-axis
/// radius `0x0c`. Intermediate soft/hard walls (`word6` 3/8) block; the
/// destination remains visible even when it is itself a wall. Marker-chain
/// blocks (`0x045c`) are applied by the runtime wrapper that has floor items.
pub fn line_of_sight(map: &GameMap, px: i32, py: i32, cx: i32, cy: i32) -> bool {
    line_of_sight_with_extra_block(map, px, py, cx, cy, |_| false)
}

/// Like [`line_of_sight`], but `extra_blocks(tile)` can reject intermediate
/// tiles (e.g. floor-item marker `0x045c` chains from `0x0cc06`).
pub fn line_of_sight_with_extra_block<F>(
    map: &GameMap,
    px: i32,
    py: i32,
    cx: i32,
    cy: i32,
    mut extra_blocks: F,
) -> bool
where
    F: FnMut((i16, i16)) -> bool,
{
    if (cx - px).abs() > SIGHT_RADIUS || (cy - py).abs() > SIGHT_RADIUS {
        return false;
    }
    if px == cx && py == cy {
        return true;
    }
    let start = crate::game::trace::TracePoint::new(px as i16, py as i16);
    let target = crate::game::trace::TracePoint::new(cx as i16, cy as i16);
    let path = crate::game::trace::line_of_sight_map_path(start, target);
    for tile in &path.points {
        if tile.x == target.x && tile.y == target.y {
            return true;
        }
        let w6 = word6_at(map, tile.x, tile.y);
        if w6 == WALL || w6 == HARD_WALL {
            return false;
        }
        if extra_blocks((tile.x, tile.y)) {
            return false;
        }
    }
    true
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
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PopulateEvent {
    pub x: i16,
    pub y: i16,
    /// 0 = tile populate (`0d01:000d`); 1 = star center (`0d01:172c`);
    /// 2 = room treasure (`09c9f` type `0x25`);
    /// 5 = floor scatter (`09b0d`).
    pub kind: u8,
}

/// Populate kind for the room-treasure placer `09c9f` (object type `0x25`).
pub const POPULATE_ROOM_TREASURE: u8 = 2;
/// Populate kind for famine-path edge object `0x29` (`0xa939` / `0xaad5`).
pub const POPULATE_FAMINE_EDGE_29: u8 = 3;
/// Populate kind for famine-path fallback object `0x27` (`0xa939` / `0xa79d`).
pub const POPULATE_FAMINE_FALLBACK_27: u8 = 4;
/// Populate kind for post-normalize floor scatter `09b0d` (object chain attach).
pub const POPULATE_FLOOR_SCATTER: u8 = 5;
/// Populate kind for monster-lair spawn `0987f` (creature create + place).
pub const POPULATE_MONSTER_LAIR: u8 = 6;

thread_local! {
    /// Shop-stock sink (task #8): place_monster_lair (the SHOP STOCKER,
    /// 0x987f) records each stocked pick + shelf cell and the keeper
    /// anchor here; generate_level drains it into LevelGenOutcome.
    static SHOP_STOCK: std::cell::RefCell<Vec<(i16, i16, SpawnPick, Vec<GrantedItemChild>)>> =
        const { std::cell::RefCell::new(Vec::new()) };
    /// pack_fill drops (hoards/gear/star centers): the picks land STACKED
    /// at one cell — the coin/arrow 'bunch of N' stacks.
    pub(crate) static PACK_DROPS: std::cell::RefCell<Vec<(i16, i16, SpawnPick, Vec<GrantedItemChild>)>> =
        const { std::cell::RefCell::new(Vec::new()) };
    static SHOP_KEEPERS: std::cell::RefCell<Vec<(i16, i16, i16)>> =
        const { std::cell::RefCell::new(Vec::new()) };
}

/// Outcome of the level-generation orchestrator `0ade3`.
#[derive(Debug, Clone)]
pub struct LevelGenOutcome {
    pub branch: crate::game::movement::MapgenBranch,
    pub populate: Vec<PopulateEvent>,
    /// Paint code stamped on the famine path (`0xfa` → `4057:000a`).
    pub famine_paint_code: Option<u8>,
    /// Shop wares: (shelf_x, shelf_y, the spawner pick, its grants).
    pub shop_stock: Vec<(i16, i16, SpawnPick, Vec<GrantedItemChild>)>,
    /// Shopkeeper spawns: (x, y, level) — townsfolk 0x11.
    pub shop_keepers: Vec<(i16, i16, i16)>,
}

/// INLINE tile populator `0d01:000d` (`0xd01d`) — decoded 2026-07-10 from the
/// asm and adjudicated against the real-init grid: the original calls this
/// MID-GENERATION at every populate site, so its terrain write and RNG draws
/// interleave with the carve. Deferring them (the old PopulateEvent-then-roll-
/// in-new_level scheme) drifted the stream: 1582/5000 cells diverged.
///
/// The tree (asm `0xd01d..0xd1bd`):
///   - bounds `09854` fail or `word6 == 8` → return, no draws
///   - `word6 == 3` → write material `6` (`0xd0a9`), NO draw
///   - `depth > 0x28`: `one_to(0x14) < 0x10` → return (75% exit at depth 75)
///   - a group-9/record-4 creature already on the tile chain → return, no draw
///   - `depth < 6`: second `one_to(0x14)` picks the `17b6(9,4,..,0)` vs
///     `..,2)` variant; `depth >= 6` calls `17b6(9,4,-1,depth,-1,-1)` — at the
///     shipped depth 75 that is the deterministic lantern-overflow copy
///     (no draws), placed at the given coords (`0af5:1e4d` given-position
///     path, no draws).
/// Events pushed here are PRE-GATED: new_level materializes them without
/// rolling again.
fn populate_tile(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    populate: &mut Vec<PopulateEvent>,
    x: i16,
    y: i16,
    depth: u16,
) {
    #[cfg(debug_assertions)]
    if std::env::var("QMAJIK_PTDEBUG").is_ok() {
        eprintln!("PT {x} {y} {depth} {:#010x}", rng.state());
    }
    if !in_bounds(x as i32, y as i32) {
        return;
    }
    let w6 = word6_at(map, x, y);
    if w6 == HARD_WALL {
        return;
    }
    if w6 == WALL {
        map.set_tile_word6(
            Position {
                x: x as u16,
                y: y as u16,
            },
            FLOOR_MATERIAL,
        );
    }
    if depth > 0x28 && rng.one_to(0x14) < 0x10 {
        return;
    }
    // Creature 9/4 already on the tile: only earlier populate spawns put one
    // there mid-generation — a prior pre-gated kind-0 event at this tile.
    if populate.iter().any(|e| e.kind == 0 && e.x == x && e.y == y) {
        return;
    }
    if depth < 6 {
        // `0xd130`: variant roll (unreached at the shipped depth 75, kept
        // faithful for other depths). Both variants spawn.
        let _variant_roll = rng.one_to(0x14);
    }
    let (placed_ok, pick, grants) = spawn_17b6_pick(rng, 9, 4, -1, depth as i16);
    if placed_ok {
        // `0xd1a5..0xd1b5`: a nonzero record is PLACED on the tile through
        // the object attach (`0af5:1e4d`) — the cell's word0 slot goes live
        // and the walk's teleport rejection (`0x9212..0x922c`) sees it.
        // Group-9 record 4 = the DOOR row (variants paneled/grated/solid
        // core/swinging + the kind-4 material child) — the names fixture
        // shows the real records; the old lantern-overflow reading of this
        // spawn was wrong.
        mark_generation_object(map, word0_table, x, y);
        populate.push(PopulateEvent { x, y, kind: 0 });
        if let Some(pick) = pick {
            PACK_DROPS.with(|d| d.borrow_mut().push((x, y, pick, grants)));
        }
    }
}

/// Generation-time object presence: allocate a word0 slot for a populate
/// drop so the in-stream rejections see the tile as occupied. The marker
/// value `usize::MAX` is cleared when the runtime materializes the events.
pub const GENERATION_OBJECT_MARKER: usize = usize::MAX;

/// `0d01:172c` (flat `0xE73C`) — the PACK FILLER at star centers and famine
/// boxes: `count` (>8 -> 1) records; per record the GROUP is `one_to(8)-1`
/// rerolled until <= 4 or == 7 (`0xe759..0xe76e`), the CATEGORY is
/// `one_to(sub_0e2ab(group))-1` (`0xe770..0xe77d`), then the `0x17b6`
/// spawner at `level`; a null record RETRIES the slot (`0xe7a0` dec di);
/// each success places the record on the tile (`0xaf5:1e4d` — word0 live).
#[allow(clippy::too_many_arguments)]
pub(crate) fn pack_fill_draws(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    level: i16,
    count: i16,
    x: i16,
    y: i16,
    populate: &mut Vec<PopulateEvent>,
    kind: u8,
) {
    let count = if count > 8 { 1 } else { count };
    let mem = descriptor_mem();
    let mut spawned = 0i16;
    let mut guard = 0;
    while spawned < count && guard < 256 {
        guard += 1;
        let group = loop {
            let g = rng.one_to(8) as i16 - 1;
            if g <= 4 || g == 7 {
                break g;
            }
        };
        let cats = crate::game::parity::sub_0e2ab(mem, group as u16);
        let cat = (rng.one_to(cats.max(0) as u16) - 1) as i16;
        let (placed_ok, pick, grants) =
            spawn_17b6_pick(rng, group as u16, cat, -1, level);
        if placed_ok {
            mark_generation_object(map, word0_table, x, y);
            populate.push(PopulateEvent { x, y, kind });
            if let Some(pick) = pick {
                PACK_DROPS.with(|d| d.borrow_mut().push((x, y, pick, grants)));
            }
            spawned += 1;
        }
    }
}

fn mark_generation_object(map: &mut GameMap, word0_table: &mut [Option<usize>], x: i16, y: i16) {
    let position = Position {
        x: x as u16,
        y: y as u16,
    };
    if map
        .tile_cell(position)
        .map(|c| c.word0 != 0)
        .unwrap_or(true)
    {
        return;
    }
    if let Some(free) = (1..word0_table.len()).find(|&i| word0_table[i].is_none()) {
        word0_table[free] = Some(GENERATION_OBJECT_MARKER);
        map.set_tile_word0(position, free as u16);
    }
}

/// Generation-time record DESTRUCTION: when a carve/normalize clears a
/// cell's object chain (`0xb9b3` / `0af5:0afe`), every record attached
/// there SO FAR dies with it — purge the pending drop sink at the cell.
/// Records attached after the clear (later sink entries) survive; this
/// keeps the sink time-faithful to the original's in-stream attach order.
pub(crate) fn purge_pending_drops_at(x: u16, y: u16) {
    PACK_DROPS.with(|d| {
        d.borrow_mut()
            .retain(|(dx, dy, _, _)| *dx != x as i16 || *dy != y as i16)
    });
}

/// The runtime-built descriptor tables `[40ae:group*4 + 0x4187]` (and every
/// row's `+5` variant table), captured ONCE from the booted original
/// (`emu_boot --dump-tables`) — they do not exist in the static load image.
/// Loaded into a parity `Mem` at their original flat addresses so the
/// ALREADY-VERIFIED table readers (`sub_0e22d`, `sub_0e259`, …) drive every
/// table-derived roll limit.
pub(crate) fn descriptor_mem() -> &'static crate::game::parity::Mem {
    use std::sync::OnceLock;
    static MEM: OnceLock<crate::game::parity::Mem> = OnceLock::new();
    MEM.get_or_init(|| {
        let mut mem = crate::game::parity::Mem::new();
        let blob = include_bytes!("../../analysis/oracle/descriptor_tables.bin");
        let mut at = 0usize;
        while at + 8 <= blob.len() {
            let flat = u32::from_le_bytes(blob[at..at + 4].try_into().unwrap()) as usize;
            let len = u32::from_le_bytes(blob[at + 4..at + 8].try_into().unwrap()) as usize;
            at += 8;
            for (i, &b) in blob[at..at + len].iter().enumerate() {
                mem.w8(flat + i, b);
            }
            at += len;
        }
        mem
    })
}

/// RNG-draw model of the object/creature allocator `0d01:17b6` (flat
/// `0xe7c6`), translated from the asm (see task notes; control flow decoded
/// 2026-07-10). Consumes exactly the draws the original consumes so the
/// mapgen stream stays aligned; record materialization stays in `new_level`
/// (at the shipped depth the group-9/record-4 result is the deterministic
/// lantern-overflow copy).
pub fn spawn_17b6_draws(rng: &mut Rng, group: u16, record: i16, level: i16) -> bool {
    spawn_17b6_draws_with_variant(rng, group, record, -1, level)
}

/// The `0x17b6` spawner WITH the granted card children materialized
/// (the cursed-items fix): identical draws to
/// [`spawn_17b6_draws_with_variant`], but the card-group pick's result
/// feeds [`card_grant_children`] with the builder's DI = the CLAMPED
/// LEVEL (`mov di,[bp+0xc]` at `0xe7d4`, clamped 1..=0x1e at
/// `0xe7d7..0xe7f1`) instead of being discarded.
pub fn spawn_17b6_with_grants(
    rng: &mut Rng,
    group: u16,
    record: i16,
    variant_arg: i16,
    level: i16,
) -> (bool, Vec<GrantedItemChild>) {
    let mut grants = Vec::new();
    let placed = spawn_17b6_body(
        rng,
        group,
        record,
        variant_arg,
        level,
        Some(&mut grants),
        None,
    );
    (placed, grants)
}

/// The `0x17b6` spawner with an EXPLICIT variant arg (`[bp+0xa]`): the
/// gameplay cards pass concrete variants (cb21: group 9 / category 2 /
/// variant 0 / level 1) — no variant roll on that path.
pub fn spawn_17b6_draws_with_variant(
    rng: &mut Rng,
    group: u16,
    record: i16,
    variant_arg: i16,
    level: i16,
) -> bool {
    spawn_17b6_body(rng, group, record, variant_arg, level, None, None)
}

/// The spawner's PICKED OUTCOME (task #8): `spawn_17b6_draws` consumes
/// the rolls byte-exactly but used to RETURN BOOL, discarding the picked
/// record/variant/properties - live materialization then re-spawned
/// independently (census: orig 134 calls at levels {20,24-29,42-49,75,77}
/// vs port 44 at {20,22}). Materializers consume this instead.
#[derive(Debug, Default, Clone, PartialEq)]
pub struct SpawnPick {
    pub group: u16,
    pub record: i16,
    pub variant: usize,
    /// The 0x21-stride variant row (flat address in descriptor memory).
    pub vrow: usize,
    /// `0xe9de`: the +0xa stat roll one_to(clamped_level).
    pub stat_roll: u16,
    /// `0xe955`: the flags-0x200 dice roll_sum (base + count d(sides)).
    pub dice_sum: i32,
    /// `0xea60`: the charge roll_sum (flags&0xff draws of d4).
    pub charges: Option<i32>,
    /// `0xea3d`: `add [item+0xa], al` — the +0x15 chain dice sum's LOW
    /// BYTE adds to the item condition byte.
    pub chain_sum: Option<i32>,
    /// `0xea4f..0xea5a`: the kind-4 MATERIAL child attach
    /// `0xe18a(item, 4, 0, row2[+0], 0, 0)` — mag is the word at the
    /// chain row2 base (`40ae:(entry<<4)+0xa`).
    pub material: Option<u16>,
    /// `0xeac1`: kind-0x9b enchant magnitude (one_to(level/4)).
    pub enchant_9b: Option<i16>,
    /// `0xeb2c`: kind-0x99 magnitude ((one_to(3) + level/3) * 2).
    pub enchant_99: Option<i16>,
    /// kind-0x9a magnitude (one_to(level/3)).
    pub enchant_9a: Option<i16>,
    pub clamped_level: i16,
}

/// [`spawn_17b6_draws`] returning the full pick + grants.
pub fn spawn_17b6_pick(
    rng: &mut Rng,
    group: u16,
    record: i16,
    variant_arg: i16,
    level: i16,
) -> (bool, Option<SpawnPick>, Vec<GrantedItemChild>) {
    let mut grants = Vec::new();
    let mut pick = SpawnPick::default();
    let placed = spawn_17b6_body(
        rng,
        group,
        record,
        variant_arg,
        level,
        Some(&mut grants),
        Some(&mut pick),
    );
    (placed, placed.then_some(pick), grants)
}

fn spawn_17b6_body(
    rng: &mut Rng,
    group: u16,
    record: i16,
    variant_arg: i16,
    level: i16,
    mut grants: Option<&mut Vec<GrantedItemChild>>,
    mut pick: Option<&mut SpawnPick>,
) -> bool {
    use crate::game::parity::{sub_0e22d, sub_0e259};
    #[cfg(debug_assertions)]
    if std::env::var("QMAJIK_SPAWNLOG").is_ok() {
        eprintln!("SPAWN {group} {record} {level}");
    }
    #[cfg(debug_assertions)]
    let log_fields = std::env::var("QMAJIK_SPAWNFIELDS").is_ok();
    let mem = descriptor_mem();
    let clamped_level = level.clamp(1, 0x1e) as u16;
    // record == -1 draws the category via one_to(sub_0e2ab(group))
    // (`0xe804..0xe81a`); explicit records (populate's 4) skip the roll.
    let record = if record < 0 {
        let cats = crate::game::parity::sub_0e2ab(mem, group);
        (rng.one_to(cats.max(0) as u16) - 1) as i16
    } else {
        record
    };
    let table = mem.r_far(0x40AE0 + 0x4187 + usize::from(group) * 4);
    let row = table + (record as usize) * 0xB;
    let sub = mem.r_far(row + 5);
    let max = mem.r16(row + 9) as i16;
    // variant = one_to(sub_0e22d(sub, level, max)) - 1  (arg3 == -1 path)
    let variant = if variant_arg < 0 {
        let eligible = sub_0e22d(mem, sub, clamped_level as i16, max);
        if eligible < 1 {
            return false;
        }
        (rng.one_to(eligible as u16) - 1) as usize
    } else {
        variant_arg as usize
    };
    // ONE record per call (`0xe876`: vrow = sub + variant*0x21 set once;
    // the 0xed32 loop test exits after the grant tail zeroes it).
    let vrow = sub + variant * 0x21;
    if let Some(pk) = pick.as_mut() {
        pk.group = group;
        pk.record = record;
        pk.variant = variant;
        pk.vrow = vrow;
        pk.clamped_level = clamped_level as i16;
    }
    let flags_1f = mem.r16(vrow + 0x1F);
    #[cfg(debug_assertions)]
    if log_fields {
        eprintln!(
            "FIELDS g{group} r{record} v{variant} flags1f={flags_1f:#x} c4={} c6={} c8={}",
            mem.r16(vrow + 0x4),
            mem.r16(vrow + 0x6),
            mem.r16(vrow + 0x8)
        );
    }
    if flags_1f & 0x200 != 0 {
        // roll_sum over the row's spec (`0xe955` push order +6, +4, +8 ->
        // roll(base=vrow[+8], count=vrow[+4], sides=vrow[+6]));
        // `one_to(0)` draws nothing (`0x7a63`).
        let count = mem.r16(vrow + 0x4);
        let sides = mem.r16(vrow + 0x6);
        let base = mem.r16(vrow + 0x8) as i32;
        let mut sum = base;
        if sides != 0 {
            for _ in 0..count.min(64) {
                sum += rng.one_to(sides) as i32;
            }
        }
        if let Some(pk) = pick.as_mut() {
            pk.dice_sum = sum;
        }
    }
    // arg5 rewrite (`0xe98a..0xe9b2`, callers pass -1): si2 =
    // sub_0e259(vrow); nonzero -> arg5 = (one_to(si2) - 1) * 2, else 0.
    let count2 = sub_0e259(mem, vrow);
    let arg5 = if count2 != 0 {
        ((rng.one_to(count2 as u16) - 1) * 2) as usize
    } else {
        0
    };
    // stat +0xa (`0xe9de`): one_to(rec[+0x8]) — the record's +0x8 is the
    // CLAMPED LEVEL (`0xe912` mov [rec+0x8],di).
    let stat_roll = rng.one_to(clamped_level);
    if let Some(pk) = pick.as_mut() {
        pk.stat_roll = stat_roll;
    }
    // +0x15 chain grant (`0xe9f2`): bx = chain + arg5*2 (`0xea09` reads
    // [bp+0xe] then shl — arg5 is already doubled, so the byte offset is
    // arg5*2); entry = [bx]; row2 = 40ae:(entry<<4)+0xa;
    // roll(base=row2[+0xc], count=row2[+0x8], sides=row2[+0xa]).
    let chain = mem.r_far(vrow + 0x15);
    if chain != 0 {
        let entry = mem.r16(chain + arg5 * 2) as usize;
        let row2 = 0x40AE0 + ((entry << 4) & 0xFFFF) + 0xA;
        let n = mem.r16(row2 + 0x8);
        let sides = mem.r16(row2 + 0xA);
        let mut sum = mem.r16(row2 + 0xC) as i32;
        if sides != 0 {
            for _ in 0..n.min(64) {
                sum += rng.one_to(sides) as i32;
            }
        }
        if let Some(pk) = pick.as_mut() {
            pk.chain_sum = Some(sum);
            pk.material = Some(mem.r16(row2));
        }
    }
    if flags_1f & 0x800 != 0 {
        // `0xea60..0xea9b`: the charge roll_sum(0, flags&0xff, 4) feeding
        // the kind-0xa attach — count draws of one_to(4).
        #[cfg(debug_assertions)]
        if std::env::var("QMAJIK_CHARGELOG").is_ok() {
            eprintln!("CHARGE g{group} r{record} flags={flags_1f:#x} n={}", flags_1f & 0xFF);
        }
        let n = flags_1f & 0xFF;
        let mut charges = 0i32;
        for _ in 0..n.min(64) {
            charges += rng.one_to(4) as i32;
        }
        if let Some(pk) = pick.as_mut() {
            pk.charges = Some(charges);
        }
    }
    // `0xeab2`: groups 4..6 jump to the loop exit (`0xed28`) — no ability
    // grants, no card pick.
    if (4..=6).contains(&group) {
        return true;
    }
    let level_i = clamped_level as i16;
    if flags_1f & 0x200 != 0 {
        // `0xeac1..0xeb29`: gate one_to(0x14) < 0xe -> the kind-0x9b grant
        // (magnitude roll one_to(level/4) ONLY at level >= 3), then the
        // one_to(0x14) < 0xb early END of the whole builder.
        if rng.one_to(0x14) < 0xE {
            if level_i >= 3 {
                let mag = rng.one_to((level_i / 4).max(1) as u16) as i16;
                if let Some(pk) = pick.as_mut() {
                    pk.enchant_9b = Some(mag);
                }
            }
            if rng.one_to(0x14) < 0xB {
                return true;
            }
        }
    }
    let flags_1d = mem.r16(vrow + 0x1D);
    if flags_1d & 0x400 != 0 {
        // `0xeb2c..0xebd7`: gate one_to(0x14) < 0xe -> kind-0x99 grant
        // (one_to(3) + level/3, doubled — one draw, level >= 3 only),
        // kind-0x9a grant (one_to(level/3), level >= 3 only), then the
        // one_to(0x14) < 0xb early END.
        if rng.one_to(0x14) < 0xE {
            if level_i >= 3 {
                let mag = (rng.one_to(3) as i16 + level_i / 3) * 2;
                if let Some(pk) = pick.as_mut() {
                    pk.enchant_99 = Some(mag);
                }
            }
            if level_i >= 3 {
                let mag = rng.one_to((level_i / 3).max(1) as u16) as i16;
                if let Some(pk) = pick.as_mut() {
                    pk.enchant_9a = Some(mag);
                }
            }
            if rng.one_to(0x14) < 0xB {
                return true;
            }
        }
    }
    // `0xebda` (arg6 always -1 at this gate — live-traced): the castable
    // CARD-GROUP pick. si = eligible level-gated groups in the +0x19 chain
    // (`0xe2e3`); zero -> end; else one_to(si) picks the group (`0xebfd`);
    // the grant loop itself (`0xec11..0xed0d`) is draw-free.
    let groups = card_groups_eligible(mem, vrow, level_i);
    if groups != 0 {
        let pick = rng.one_to(groups as u16);
        if let Some(sink) = grants.as_mut() {
            // DI at the grant loop = the clamped level (`0xe7d4`+clamps).
            sink.extend(card_grant_children(
                mem,
                vrow,
                (pick - 1) as usize,
                clamped_level as i16,
            ));
        }
    }
    true
}

/// `0xe2e3` — count the level-eligible card GROUPS in the variant row's
/// +0x19 chain: word entries in 0-separated groups; each group's FIRST
/// entry indexes a 10-byte row at `40ae:0x676` whose word +0x6 is the
/// level requirement; the walk stops at the first group over the level.
fn card_groups_eligible(mem: &crate::game::parity::Mem, vrow: usize, level: i16) -> usize {
    let chain = mem.r_far(vrow + 0x19);
    if chain == 0 || mem.r16(chain) == 0 {
        return 0;
    }
    let mut ptr = chain;
    let mut count = 0usize;
    while mem.r16(ptr) != 0 {
        let entry = mem.r16(ptr) as usize;
        let row3 = 0x40AE0 + 0x676 + entry * 0xA;
        if mem.r16(row3 + 0x6) as i16 > level {
            break;
        }
        count += 1;
        while mem.r16(ptr) != 0 {
            ptr += 2;
        }
        ptr += 2;
    }
    count
}

/// The monster FORM counter (`0xfad1`): a variant row (family table at
/// `45d5:0x3144 + kind*12` -> variants base, stride 0x32) may carry a
/// FORM sub-table (far ptr at row+4): 5-byte form rows whose byte +4 is
/// a LEVEL GATE; the count walks word entries until 0 or the first gate
/// exceeding the level. The populator rolls one_to(count) before the
/// scaled power for form-carrying variants.
pub(crate) fn monster_form_count(kind: usize, variant: usize, level: i16) -> usize {
    let mem = descriptor_mem();
    let fam = 0x45D50 + 0x3144 + kind * 12;
    let variants = mem.r_far(fam);
    if variants == 0 {
        return 0;
    }
    let row = variants + variant * 0x32;
    let forms = mem.r_far(row + 4);
    if forms == 0 {
        return 0;
    }
    let mut count = 0usize;
    let mut ptr = forms;
    for _ in 0..64 {
        let entry = mem.r16(ptr) as usize;
        if entry == 0 {
            break;
        }
        let gate = mem.r8(0x45D50 + entry * 5 + 4) as i16;
        if gate > level {
            break;
        }
        count += 1;
        ptr += 2;
    }
    count
}

/// A child record granted to a spawned item by the card-grant loop
/// (`0xec11..0xed0d`) — the field mapping is the creator `0x21c29`'s
/// verbatim arg order: row w2 → callback, w4 → code, magnitude rolled
/// (row w0 bit15) or fixed w6, param from the card descriptor
/// (`4ca5[card*0x21 + 0xb]`) only for rolled-magnitude cards.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct GrantedItemChild {
    pub kind: u16,
    pub callback: u16,
    pub code: u16,
    pub param: u16,
    pub magnitude: i16,
}

/// The DRAW-FREE card-grant loop (`0xec11..0xed0d`): walk the picked
/// group's linked card rows at `40ae:0x676` and build the children the
/// original attaches to the item's `+0x14` chain — the port previously
/// consumed the pick draw and DISCARDED these (the cursed-items gap:
/// rows with callback 120/121/124/125 are the cursed-equipment removal
/// gates; 0x413 rows are display codes; 0x41c rows are spellbooks).
/// `group_index` is the zero-based eligible group picked by
/// `one_to(groups)`; `rolled_magnitude` is the builder's arg-5 roll.
pub fn card_grant_children(
    mem: &crate::game::parity::Mem,
    vrow: usize,
    group_index: usize,
    rolled_magnitude: i16,
) -> Vec<GrantedItemChild> {
    let chain = mem.r_far(vrow + 0x19);
    if chain == 0 {
        return Vec::new();
    }
    // Skip to the picked 0-separated group (the pick loop `0xebfd`
    // advances the same way card_groups_eligible walks).
    let mut ptr = chain;
    for _ in 0..group_index {
        while mem.r16(ptr) != 0 {
            ptr += 2;
        }
        ptr += 2;
    }
    let mut children = Vec::new();
    let mut entry = mem.r16(ptr) as usize;
    if entry == 0 {
        return children;
    }
    // The loop follows each row's +0x8 next index (a linked list).
    loop {
        let row = 0x40AE0 + 0x676 + entry * 0xA;
        let w0 = mem.r16(row);
        let card = (w0 & 0x7FFF) as usize;
        let rolled = w0 & 0x8000 != 0;
        let magnitude = if rolled {
            rolled_magnitude
        } else {
            mem.r16(row + 0x6) as i16
        };
        let param = if rolled {
            mem.r16(0x4CA50 + card * 0x21 + 0xB)
        } else {
            0
        };
        children.push(GrantedItemChild {
            kind: w0,
            callback: mem.r16(row + 0x2),
            code: mem.r16(row + 0x4),
            param,
            magnitude,
        });
        let next = mem.r16(row + 0x8) as usize;
        if next == 0 {
            break;
        }
        entry = next;
    }
    children
}

/// Card grants for a LIVE item at descriptor coordinates
/// (group/category/item — the 3-level lookup of the descriptor table):
/// counts the level-eligible card groups on the item's variant row,
/// rolls the original's `one_to(groups)` pick, and returns the granted
/// children (the builder tail `0xebda..0xed0d` with DI = clamped level).
pub fn item_card_grants(
    rng: &mut Rng,
    group: u8,
    category: usize,
    item_index: u8,
    level: i16,
) -> Vec<GrantedItemChild> {
    let mem = descriptor_mem();
    let table = mem.r_far(0x40AE0 + 0x4187 + usize::from(group) * 4);
    if table == 0 {
        return Vec::new();
    }
    let sub = mem.r_far(table + category * 0xB + 5);
    if sub == 0 {
        return Vec::new();
    }
    let vrow = sub + usize::from(item_index) * 0x21;
    let clamped = level.clamp(1, 0x1E);
    let groups = card_groups_eligible(mem, vrow, clamped);
    if groups == 0 {
        return Vec::new();
    }
    let pick = rng.one_to(groups as u16);
    card_grant_children(mem, vrow, (pick - 1) as usize, clamped)
}

pub fn region_walk(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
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
                // original calls the populator at the landing (`0x922e`:
                // cmp [bp+8],0 -> `0x9237` tile!=6 gate -> `0x926d`
                // 0d01:000d) — its draws are consumed HERE, mid-walk.
                // Control then returns to the loop tail without a
                // direction re-roll (`0x9275 -> 0x938e`).
                if count_param == 0 && word6_at(map, x, y) != FLOOR_MATERIAL {
                    #[cfg(debug_assertions)]
                    if std::env::var("QMAJIK_WALKDEBUG").is_ok() {
                        eprintln!("WALK landing {x} {y}");
                    }
                    populate_tile(map, word0_table, rng, populate, x, y, map_size_param);
                }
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
                // The feature hit calls the populator INLINE
                // (`0x92EE` -> `0d01:000d`).
                populate_tile(map, word0_table, rng, populate, x, y, map_size_param);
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

/// `0xb9b3` (`0af5:0a63`): clear any word0 object chain, then leave existing
/// floor `2` alone, else write material `6`. Returns `true` if the tile was
/// already floor `2` (a corridor was overlapped).
fn set_floor_material(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    x: i32,
    y: i32,
) -> bool {
    if !in_bounds(x, y) {
        return false;
    }
    let pos = Position {
        x: x as u16,
        y: y as u16,
    };
    // `0xb9b3`: clear word0 chain when the table head is non-null, then skip the
    // 6-write on floor-2 (`jz 0xba47`) so corridor floors are preserved.
    let was_floor = word6_of(map, x, y) == FLOOR;
    if let Some(index) = GameMap::tile_index(pos) {
        let tile = &mut map.tile_cells_mut()[index];
        if map_tile_object_chain_head(tile, word0_table).is_some() {
            let _ = clear_map_tile_object_chain(tile, word0_table);
            purge_pending_drops_at(pos.x, pos.y);
        }
    }
    if was_floor {
        return true;
    }
    map.set_tile_word6(pos, FLOOR_MATERIAL);
    false
}

/// `0xba4e` (`0af5:0afe`): clear any word0 object chain, then write hard core
/// / pillar (`word6 = 8`) at a playable tile.
fn set_hard_core(map: &mut GameMap, word0_table: &mut [Option<usize>], x: i32, y: i32) {
    if in_bounds(x, y) {
        let _ = map.set_tile_word6_after_cleanup(
            Position {
                x: x as u16,
                y: y as u16,
            },
            HARD_WALL,
            word0_table,
        );
    }
}

/// Whether `(x, y)` is a wall pinch (`0x74e:0x94e` / `07e2e`): squeezed between
/// two walls (`word6` 3 or 8) either horizontally or vertically. Where the
/// carver drops doors.
fn is_pinch(map: &GameMap, x: i32, y: i32) -> bool {
    if x < 0 || y < 0 {
        return false;
    }
    tile_has_aligned_terrain_3_or_8_pair(
        map,
        Position {
            x: x as u16,
            y: y as u16,
        },
    ) != 0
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
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    x1: i32,
    y1: i32,
    x2: i32,
    y2: i32,
    sentinel: u16,
    level: u16,
) -> Vec<PopulateEvent> {
    let mut populate = Vec::new();
    if !in_bounds(x1, y1) || !in_bounds(x2, y2) {
        return populate;
    }
    // Entry widen roll (`0x7b86`): one_to(0x14) < 2 enables per-step widening.
    let widen_enabled = rng.one_to(20) < 2;
    let door_limit = if level < 10 {
        200
    } else if level < 20 {
        400
    } else {
        2000
    };
    let (mut sx, mut sy) = (x1, y1);
    let mut carving = false;
    // The carve's ONE-SHOT populate anchor (`[bp-0x8/-0x6]`, init 0).
    let (mut px, mut py) = (0i32, 0i32);
    let mut dxr = x2 - sx;
    let mut dyr = y2 - sy;
    while dxr != 0 || dyr != 0 {
        // 1. Pinch populate (`0x7be3`): the FIRST pinch tile while carving
        //    runs the tile populator; its position is saved.
        if is_pinch(map, sx, sy) && carving && (px, py) == (0, 0) {
            populate_tile(
                map,
                word0_table,
                rng,
                &mut populate,
                sx as i16,
                sy as i16,
                level,
            );
            px = sx;
            py = sy;
        }
        // 2. Sentinel exit (`0x7c1c`): reaching the sentinel while carving
        //    re-populates the SAVED pinch position (a (0,0) anchor bounds-
        //    fails inside the populator: no draws) and ends the carve.
        #[cfg(test)]
        if std::env::var("QMAJIK_SEEDLOG").is_ok() {
            eprintln!(
                "RUST carve step ({sx},{sy}) w6={} carving={carving}",
                word6_of(map, sx, sy)
            );
        }
        if carving && sentinel != 0 && word6_of(map, sx, sy) == sentinel {
            populate_tile(
                map,
                word0_table,
                rng,
                &mut populate,
                px as i16,
                py as i16,
                level,
            );
            return populate;
        }
        // 3. Begin carving on the first soft wall met (`0x7c69`).
        if !carving && word6_of(map, sx, sy) == WALL {
            carving = true;
        }
        // 4. Door drop (`0x7c98`): per carving step, one_to(door_limit) < 2
        //    on a soft-wall pinch runs the populator at the tile.
        if carving && rng.one_to(door_limit) < 2 {
            if word6_of(map, sx, sy) == WALL && is_pinch(map, sx, sy) {
                populate_tile(
                    map,
                    word0_table,
                    rng,
                    &mut populate,
                    sx as i16,
                    sy as i16,
                    level,
                );
            }
        }
        // 5. Carve the spine as floor (`0xaf5:0a30`).
        if carving {
            map.set_tile_word6(
                Position {
                    x: sx as u16,
                    y: sy as u16,
                },
                FLOOR,
            );
        }
        // 6. Widen (`0x7d0a`): every carving step when enabled — two
        //    neighbours, direction rerolled on 5 AND out-of-bounds
        //    candidates (`0x7d37`), material-6 write.
        if widen_enabled && carving {
            for _ in 0..2 {
                loop {
                    let d = rng.one_to(9) as usize;
                    if d == 5 {
                        continue;
                    }
                    let (nx, ny) = (sx + KEYPAD_DX[d] as i32, sy + KEYPAD_DY[d] as i32);
                    if in_bounds(nx, ny) {
                        set_floor_material(map, word0_table, nx, ny);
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
    populate
}

/// Shared Euclidean disk fill (`si*si + di*di <= r*r`, four symmetric quadrants,
/// each in-bounds-gated) — the body of both disk features. Material code 6.
fn disk_fill(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    ax: i32,
    ay: i32,
    radius: i32,
) -> bool {
    let mut overlapped = false;
    let r2 = radius * radius;
    for si in 0..=radius {
        for di in 0..=radius {
            if si * si + di * di <= r2 {
                // `set_floor_material` is itself in-bounds-gated and returns the
                // was-already-floor flag, matching `0x74e:0x2374` + `word6==2`.
                // Quadrant order per the si=0 timeline runs: (+x,+y),
                // (-x,+y), (+x,-y), (-x,-y).
                overlapped |= set_floor_material(map, word0_table, ax + si, ay + di);
                overlapped |= set_floor_material(map, word0_table, ax - si, ay + di);
                overlapped |= set_floor_material(map, word0_table, ax + si, ay - di);
                overlapped |= set_floor_material(map, word0_table, ax - si, ay - di);
            }
        }
    }
    overlapped
}

/// Feature 2 (`0x8063`): a large filled disk. Radius `raw%6+4` (19/20) or
/// `raw%10+10` (1/20). The `raw%30` depth roll only gates unreachable dead code in
/// the original — replayed here purely to keep the RNG stream in sync.
fn feature_disk1(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    ax: i32,
    ay: i32,
    depth: u16,
) -> bool {
    let radius = if rng.next_raw() % 20 < 19 {
        (rng.next_raw() % 6) as i32 + 4
    } else {
        (rng.next_raw() % 10) as i32 + 10
    };
    let _ = rng.next_raw() % 30 < depth; // dead-code gate; RNG parity only
    disk_fill(map, word0_table, ax, ay, radius)
}

/// Feature 7 (`0x87e9`): a small filled disk, radius `raw%4+3`. The `raw%30` gate
/// and `one_to(3)+2` bound only feed dead code; replayed for RNG parity.
fn feature_disk2(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    ax: i32,
    ay: i32,
    depth: u16,
) -> bool {
    let radius = (rng.next_raw() % 4) as i32 + 3;
    let _ = rng.next_raw() % 30 < depth; // dead-code gate; RNG parity only
    let _ = rng.one_to(3) + 2; // loose inner bound (never changes output); parity
    disk_fill(map, word0_table, ax, ay, radius)
}

/// Feature 1 (`0x7f04`): a rectangular room — each side `min/max`-clamped to
/// `anchor ± (2 + raw%7)`. If `raw%30 < depth`, interior tiles get a 1/10 hard-wall
/// pillar. Iterated x-outer / y-inner, matching the original's RNG order.
fn feature_rect(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    ax: i32,
    ay: i32,
    depth: u16,
) -> bool {
    let pillars = rng.next_raw() % 30 < depth;
    let x_max = (ax + 2 + (rng.next_raw() % 7) as i32).min(98);
    let x_min = (ax - 2 - (rng.next_raw() % 7) as i32).max(1);
    let y_max = (ay + 2 + (rng.next_raw() % 7) as i32).min(48);
    let y_min = (ay - 2 - (rng.next_raw() % 7) as i32).max(1);
    let mut overlapped = false;
    for x in x_min..=x_max {
        for y in y_min..=y_max {
            overlapped |= set_floor_material(map, word0_table, x, y);
            if pillars && x > x_min && x < x_max && y > y_min && y < y_max {
                if rng.next_raw() % 10 == 0 {
                    set_hard_core(map, word0_table, x, y);
                }
            }
        }
    }
    overlapped
}

/// Feature 3 (`0x83a2`): a disk of floor (radius `raw%5+4`) with a concentric inner
/// hard-wall disk (radius `raw%(outer-3)+1`, or 1).
fn feature_disk_with_core(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    ax: i32,
    ay: i32,
) -> bool {
    let outer = (rng.next_raw() % 5) as i32 + 4;
    let overlapped = disk_fill(map, word0_table, ax, ay, outer);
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
                set_hard_core(map, word0_table, ax + si, ay + di);
                set_hard_core(map, word0_table, ax + si, ay - di);
                set_hard_core(map, word0_table, ax - si, ay + di);
                set_hard_core(map, word0_table, ax - si, ay - di);
            }
        }
    }
    overlapped
}

/// Feature 5 (`0x869b`): a rectangle of floor (each side `2 + raw%6`, rolled in the
/// order right/left/y+/y−) with an inner rectangle of hard wall, each edge pulled
/// in by `one_to(side_extent)`.
fn feature_rect_with_core(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    ax: i32,
    ay: i32,
) -> bool {
    let mut x_hi = ax + (rng.next_raw() % 6) as i32 + 2;
    let mut x_lo = ax - 2 - (rng.next_raw() % 6) as i32;
    let mut y_hi = ay + (rng.next_raw() % 6) as i32 + 2;
    let mut y_lo = ay - 2 - (rng.next_raw() % 6) as i32;
    let mut overlapped = false;
    for x in x_lo..=x_hi {
        for y in y_lo..=y_hi {
            overlapped |= set_floor_material(map, word0_table, x, y);
        }
    }
    x_hi -= rng.one_to((x_hi - ax) as u16) as i32 + 1;
    x_lo = ax - rng.one_to((ax - x_lo) as u16) as i32 + 1;
    y_hi = ay + rng.one_to((y_hi - ay) as u16) as i32 - 1;
    y_lo = ay - rng.one_to((ay - y_lo) as u16) as i32 + 1;
    for x in x_lo..=x_hi {
        for y in y_lo..=y_hi {
            set_hard_core(map, word0_table, x, y);
        }
    }
    overlapped
}

/// Feature 6 (`0x8de5`): a star/blob — a 3×3 hub, then arms (diagonal `|si|==|di|`
/// OR axial `si==0||di==0`, chosen 50/50 by `one_to(20)>=11`) over box `-R..R-1`
/// (`R = one_to(5)+4`), plus optional per-cell fuzzy spurs (`one_to(20)>=11`): for
/// every in-bounds box cell, two random adjacent (`one_to(9)`, reroll on 5/OOB)
/// neighbours. All material code 6.
fn feature_blob(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    ax: i32,
    ay: i32,
) -> bool {
    let axial_arms = rng.one_to(20) >= 11;
    let spurs = rng.one_to(20) >= 11;
    let radius = rng.one_to(5) as i32 + 4;
    let mut overlapped = false;
    for si in -radius..radius {
        for di in -radius..radius {
            if (-1..=1).contains(&si) && (-1..=1).contains(&di) {
                overlapped |= set_floor_material(map, word0_table, ax + si, ay + di);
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
                overlapped |= set_floor_material(map, word0_table, ax + si, ay + di);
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
                            set_floor_material(map, word0_table, tx, ty);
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
fn wedge(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    x: i32,
    y: i32,
    mut dir: i32,
    length: i32,
) -> bool {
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
    overlapped |= set_floor_material(map, word0_table, x, y);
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
            overlapped |= set_floor_material(map, word0_table, sx, sy);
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
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    ax: i32,
    ay: i32,
    depth: u16,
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
        overlapped |= wedge(map, word0_table, rng, ax, ay, dir as i32, length);
        dir = RING[RING[dir] as usize] as usize; // 90° CW
    }
    // The star's center placement (`0x8B95`): `0d01:172c(level=depth+2,
    // count=depth/0x14+1, cx, cy)` — the pack fill runs IN-STREAM.
    pack_fill_draws(
        map,
        word0_table,
        rng,
        depth as i16 + 2,
        depth as i16 / 0x14 + 1,
        ax as i16,
        ay as i16,
        populate,
        1,
    );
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
    word0_table: &mut [Option<usize>],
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
            let feature = rng.one_to(9);
            let overlapped = match feature {
                1 => feature_rect(map, word0_table, rng, ax, ay, depth),
                2 => feature_disk1(map, word0_table, rng, ax, ay, depth),
                3 => feature_disk_with_core(map, word0_table, rng, ax, ay),
                4 => wedge(map, word0_table, rng, ax, ay, 0, 0), // random mode
                5 => feature_rect_with_core(map, word0_table, rng, ax, ay),
                6 => feature_blob(map, word0_table, rng, ax, ay),
                // The original's kind jump table ([cs:0x2c38], verified from
                // the binary): kind 7 -> 0x8b1e (4-armed star) and kind 8 ->
                // 0x87e9 (small disk) — the previous arms were swapped.
                7 => thick_tunnel(map, word0_table, rng, ax, ay, depth, populate),
                8 => feature_disk2(map, word0_table, rng, ax, ay, depth),
                _ => {
                    // roll 9: `0x987f` monster lair (writes NO terrain — the
                    // creature subsystem attach is deferred via PopulateEvent)
                    // above depth 7, else `0x8063`.
                    if depth > 7 {
                        // `0x99db`: the lair returns 0 — never "placed".
                        place_monster_lair(
                            map,
                            word0_table,
                            rng,
                            ax as i16,
                            ay as i16,
                            depth,
                            populate,
                        )
                    } else {
                        feature_disk1(map, word0_table, rng, ax, ay, depth)
                    }
                }
            };
            placed[si][di] = overlapped;
            #[cfg(test)]
            if std::env::var("QMAJIK_SEEDLOG").is_ok() {
                eprintln!("RUST feature cell ({},{}) anchor ({ax},{ay}) roll={feature} overlapped={overlapped}", si, di);
            }
        }
    }

    #[cfg(test)]
    if let Ok(path) = std::env::var("QMAJIK_GRIDDUMP") {
        use std::io::Write;
        let mut f = std::fs::File::create(path).unwrap();
        for x in 0..100u16 {
            let row: Vec<String> = (0..50u16)
                .map(|y| word6_of(map, x as i32, y as i32).to_string())
                .collect();
            writeln!(f, "{}", row.join(",")).unwrap();
        }
    }
    // PASS A (`0xa34d`, gated on the `0xa2f1` scan finding NO alive&&placed
    // cell): connect the FIRST alive cell in scan order to a random
    // existing-floor tile (raw%0x60+2 / raw%0x2e+2 until word6 == 2), mark
    // it placed, and STOP (`0xa41c` exits the pass after one carve).
    let any_placed = (0..5).any(|si| (0..8).any(|di| alive[si][di] && placed[si][di]));
    if !any_placed {
        'pass_a: for si in 0..5usize {
            for di in 0..8usize {
                if !alive[si][di] {
                    continue;
                }
                let (ax, ay) = anchor[si][di];
                // A no-corridor map (style roll 1) has NO floor-2 here —
                // the unbounded original loop would spin; cap the search
                // (the original's no-walk-branch behavior is undecoded;
                // the cap only fires on pathological seeds — the needle
                // arbitrates).
                let mut tries = 0;
                loop {
                    tries += 1;
                    if tries > 0x4000 {
                        break;
                    }
                    let sx = (rng.next_raw() % 0x60) as i32 + 2;
                    let sy = (rng.next_raw() % 0x2e) as i32 + 2;
                    if word6_of(map, sx, sy) == FLOOR {
                        let ev =
                            corridor_carve(map, word0_table, rng, ax, ay, sx, sy, FLOOR, depth);
                        populate.extend(ev);
                        break;
                    }
                }
                placed[si][di] = true;
                break 'pass_a;
            }
        }
    }
    // PASS B (`0xa436`, UNCONDITIONAL): every alive && !placed (isolated)
    // cell carves from the NEAREST alive&&placed cell's anchor to its own
    // (Manhattan distance over the anchor arrays, `0xa4a4..0xa5b8`; ties
    // keep the earlier candidate; the isolated cell does NOT become
    // placed — later isolated cells never target it).
    for si in 0..5usize {
        for di in 0..8usize {
            if !alive[si][di] || placed[si][di] {
                continue;
            }
            let (cx, cy) = anchor[si][di];
            let mut best: Option<(i32, (i32, i32))> = None;
            for sj in 0..5usize {
                for dj in 0..8usize {
                    if !alive[sj][dj] || !placed[sj][dj] {
                        continue;
                    }
                    let (bx, by) = anchor[sj][dj];
                    let d = (bx - cx).abs() + (by - cy).abs();
                    if best.map(|(bd, _)| d < bd).unwrap_or(true) {
                        best = Some((d, (bx, by)));
                    }
                }
            }
            if let Some((_, (bx, by))) = best {
                #[cfg(test)]
                if std::env::var("QMAJIK_SEEDLOG").is_ok() {
                    eprintln!("RUST passB carve ({cx},{cy}) -> ({bx},{by})");
                }
                // `0xa5ea` push order: carve(ax[cur], ay[cur], ax[best],
                // ay[best], 2) — FROM the isolated cell TO the best.
                let ev = corridor_carve(map, word0_table, rng, cx, cy, bx, by, FLOOR, depth);
                populate.extend(ev);
            }
        }
    }
}

/// The style-roll-1 generator (`0x93b0`, jump-table entry `0x9eb4` —
/// REFUTED the old "roll 1 = no walk" reading): the RIVER TUNNELER.
/// Carves floor from the left edge (1, 25); total steps `depth*30 + 10`
/// (each segment turn also costs a step). Segments alternate between the
/// ESCAPE direction (starts 6 = east; a wall hit rotates it through the
/// successor ring `[409f:0x2e]` = [5,6,9,8,3,1,7,2,1,4] and aborts the
/// segment) and a RANDOM direction (`one_to(81) % 9`, 0 = stand still).
/// The first segment's direction is `(one_to(18) % 3) * 3` ∈ {0,3,6};
/// segment length is `one_to(20) % depth + 1`. Each carved step first
/// rolls the populate gate (`one_to(100/200/6000 by depth tier) < 2` on a
/// non-material-6 cell -> the inline `0xd01d` populator), then carves
/// floor(2) (`0xaf5:0a30`).
fn river_tunneler(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    depth: u16,
    populate: &mut Vec<PopulateEvent>,
) {
    const NEXT: [usize; 10] = [5, 6, 9, 8, 3, 1, 7, 2, 1, 4];
    let depth_i = depth.max(1) as i32;
    let total = depth_i * 0x1e + 0xa;
    let (mut x, mut y) = (1i32, 0x19i32);
    if y > 0 && y < 0x32 {
        map.set_tile_word6(
            Position {
                x: x as u16,
                y: y as u16,
            },
            FLOOR,
        );
    }
    let mut dir = ((rng.one_to(0x12) as i32 % 3) * 3) as usize;
    // `0x9427`: idiv depth, then `inc ax` — the QUOTIENT + 1 (at depth 75
    // every segment is a single step).
    let mut seg_len = rng.one_to(0x14) as i32 / depth_i + 1;
    let mut escape: usize = 6;
    let mut phase_take_escape = true;
    let mut steps = 0i32;
    while steps < total {
        let mut seg = 0i32;
        while seg < seg_len {
            let ny = y + KEYPAD_DY[dir] as i32;
            let nx = x + KEYPAD_DX[dir] as i32;
            if ny == 0 || ny == 0x31 || nx == 0 || nx == 0x63 {
                // Wall sentinel (`0x9472..0x9487`): rotate the escape
                // direction and abort the segment (no step charge here;
                // the segment-end turn charges one below).
                escape = NEXT[escape];
                break;
            }
            y = ny;
            x = nx;
            if y > 0 && y < 0x32 && x > 0 && x < 0x64 {
                let limit = if depth < 0xa {
                    100
                } else if depth < 0x14 {
                    200
                } else {
                    0x1770
                };
                if rng.one_to(limit) < 2 && word6_of(map, x, y) != FLOOR_MATERIAL {
                    populate_tile(map, word0_table, rng, populate, x as i16, y as i16, depth);
                }
                map.set_tile_word6(
                    Position {
                        x: x as u16,
                        y: y as u16,
                    },
                    FLOOR,
                );
            }
            steps += 1;
            seg += 1;
        }
        // Segment end (`0x9552..0x9594`): alternate escape/random.
        if phase_take_escape {
            phase_take_escape = false;
            dir = escape;
        } else {
            phase_take_escape = true;
            dir = (rng.one_to(0x51) as usize) % 9;
        }
        seg_len = rng.one_to(0x14) as i32 / depth_i + 1;
        steps += 1;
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
) -> Vec<PopulateEvent> {
    let mut populate = Vec::new();
    // The generation caller (0xae6a) fills the whole grid with wall (095ab)
    // before 09e77 carves through it; sequence it here for a self-contained cave.
    fill_grid_wall(map, word0_table);
    border_fill(map, word0_table);
    // one_to(4) -> jump table [cs:0x29cc] (raw words {0x29d4,0x29da,
    // 0x29e9,0x29f8} -> flat {0x9eb4,0x9eba,0x9ec9,0x9ed8}): roll 1 = the
    // RIVER TUNNELER `0x93b0` (the old "no walk" reading was refuted by
    // the 0x5678 seed), rolls 2/3/4 = walk styles 1/2/3.
    let style = match rng.one_to(4) {
        2 => 1,
        3 => 2,
        4 => 3,
        _ => 0,
    };
    #[cfg(debug_assertions)]
    if std::env::var("QMAJIK_WALKDEBUG").is_ok() {
        eprintln!("WALK dispatch style={style}");
    }
    if style != 0 {
        // The walk MUTATES the table: its populate drops attach objects
        // whose presence the later teleport rejections must see (refuted
        // the earlier no-mutation snapshot — the 60-raw fork at draw 251).
        region_walk(
            map,
            word0_table,
            rng,
            style,
            0,
            map_size_param,
            &mut populate,
        );
    } else {
        river_tunneler(map, word0_table, rng, map_size_param, &mut populate);
    }
    // The macro-grid feature layer (rooms/disks/wedges/blobs/tunnels + connectors)
    // — the level richness. `map_size_param` stands in for the dungeon depth.
    place_macro_grid_features(map, word0_table, rng, map_size_param, &mut populate);
    // `09e77` post-feature: when depth > 0x14, scatter type-`0x25` treasures on
    // room material (`word6 == 6`) via `09c9f` before the 6→2 normalize.
    if map_size_param > 0x14 {
        place_room_treasures(map, rng, map_size_param, &mut populate);
    }
    // Normalize: room material 6 → floor 2 (whole grid), then interior hard cores
    // 8 → soft wall 3 (border 8 preserved).
    reset_terrain_code_6_to_2(map);
    reset_playable_terrain_code_8_to_3(map);
    // `09e77` epilogue (`0xa675`): when depth > 0xa and `one_to(0x28) < 4`,
    // run floor-scatter placer `09b0d` (needs word6==2 after normalize).
    if map_size_param > 0xa && rng.one_to(0x28) < 4 {
        place_floor_scatter_objects(map, rng, map_size_param, &mut populate);
    }
    populate
}

/// Edge-wall write shared by famine box fillers `0xa939` / `0xaad5` / `0xa79d`:
/// set `word6 = 3` via [`GameMap::set_tile_word6_after_cleanup`], then with
/// `one_to(0x14) < 2` emit a populate event of `object_kind`.
fn famine_edge_arm(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    x: i16,
    y: i16,
    populate: &mut Vec<PopulateEvent>,
) -> bool {
    let _ = map.set_tile_word6_after_cleanup(
        Position {
            x: x as u16,
            y: y as u16,
        },
        WALL,
        word0_table,
    );
    if rng.one_to(0x14) < 2 {
        // `0d01:000d` INLINE with the literal `0x29` as its level/depth
        // argument (the disasm pushes 0x29, not an object kind — at level
        // 41 the populate tree's `> 0x28` gate rolls one_to(20) < 16 and
        // usually exits, occasionally spawning through 17b6(9,4,-1,41)).
        populate_tile(map, word0_table, rng, populate, x, y, 0x29);
        true
    } else {
        false
    }
}

/// Translation of the famine room-box filler `0xa939` (entry shares frame with
/// the documented `0xa940` body). Iterates `si = ax+1 .. ax+0x13`,
/// `di = ay+1 .. ay+9`. On the four edges (`si==ax+1`, `di==ay+1`,
/// `di==ay+9`, `si==ax+0x13`) writes wall `3` and may place object `0x29`.
/// If no edge object fired, places four fallback `0x27` objects at the
/// mid-edge anchors.
pub fn famine_room_box(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    ax: i16,
    ay: i16,
    populate: &mut Vec<PopulateEvent>,
) {
    // `0xa939`: column-major scan; EACH matching edge condition is its own
    // arm (wall write + one_to(20) roll + populate_tile on < 2) in code
    // order si==ax+1 / di==ay+1 / di==ay+9 / si==ax+0x13 — corners run TWO
    // arms (the 0x5678 grid-oracle trace: 9+19+19+9 = 56 edge rolls, not
    // the 52 of a deduped rectangle scan).
    let mut placed = false;
    let mut si = ax + 1;
    while si <= ax + 0x13 {
        let mut di = ay + 1;
        while di <= ay + 9 {
            for hit in [si == ax + 1, di == ay + 1, di == ay + 9, si == ax + 0x13] {
                if hit && famine_edge_arm(map, word0_table, rng, si, di, populate) {
                    placed = true;
                }
            }
            di += 1;
        }
        si += 1;
    }
    if !placed {
        // `0xaa68..0xaac9`: four populate_tile(x, y, 0x27) calls — the
        // literal 0x27 is the LEVEL argument (39: no >0x28 gate, spawns
        // through 17b6(9,4,-1,39)).
        for (x, y) in [
            (ax + 1, ay + 5),
            (ax + 0x13, ay + 5),
            (ax + 0xa, ay + 1),
            (ax + 0xa, ay + 9),
        ] {
            populate_tile(map, word0_table, rng, populate, x, y, 0x27);
        }
    }
}

/// Translation of the smaller famine box filler `0xaad5`: iterates
/// `si = ax+1 .. ax+5`, `di = ay+1 .. ay+5`. On the four edges writes wall `3`
/// and may place object `0x29`. If no edge object fired, places one fallback
/// `0x27` at `(ax+3, ay+5)`. The trailing `0xd01:172c` star spawn is deferred
/// as a populate boundary (kind 1) at `(ax+3, ay+3)`.
pub fn famine_small_box(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    ax: i16,
    ay: i16,
    depth: u16,
    populate: &mut Vec<PopulateEvent>,
) {
    // `0xaad5`: per-arm edges in code order si==ax+1 / di==ay+1 /
    // si==ax+5 / di==ay+5 (note the si-arm third, unlike the room box).
    let mut placed = false;
    let mut si = ax + 1;
    while si <= ax + 5 {
        let mut di = ay + 1;
        while di <= ay + 5 {
            for hit in [si == ax + 1, di == ay + 1, si == ax + 5, di == ay + 5] {
                if hit && famine_edge_arm(map, word0_table, rng, si, di, populate) {
                    placed = true;
                }
            }
            di += 1;
        }
        si += 1;
    }
    if !placed {
        // `0xac04..`: populate_tile(ax+3, ay+5, 0x27) inline.
        populate_tile(map, word0_table, rng, populate, ax + 3, ay + 5, 0x27);
    }
    // `0xac25..0xac47`: `0d01:172c(level=depth, count=depth/5+1, ax+3, ay+3)`.
    pack_fill_draws(
        map,
        word0_table,
        rng,
        depth as i16,
        depth as i16 / 5 + 1,
        ax + 3,
        ay + 3,
        populate,
        1,
    );
}

/// Translation of the alternate famine box `0xa79d`: iterates
/// `si = ax+1 .. ax+9`, `di = ay+1 .. ay+9` with edge object type `0x27`.
/// Fallback mid-edge cluster when no edge object fired.
pub fn famine_alt_box(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    ax: i16,
    ay: i16,
    populate: &mut Vec<PopulateEvent>,
) {
    // `0xa79d`: per-arm edges in code order si==ax+1 / di==ay+1 /
    // si==ax+9 / di==ay+9; each success is populate_tile(x, y, 0x27) —
    // the alt box passes LEVEL 0x27 on the edge arms too (0xa7e5 etc.).
    let mut placed = false;
    let mut si = ax + 1;
    while si <= ax + 9 {
        let mut di = ay + 1;
        while di <= ay + 9 {
            for hit in [si == ax + 1, di == ay + 1, si == ax + 9, di == ay + 9] {
                if hit {
                    let _ = map.set_tile_word6_after_cleanup(
                        Position {
                            x: si as u16,
                            y: di as u16,
                        },
                        WALL,
                        word0_table,
                    );
                    if rng.one_to(0x14) < 2 {
                        populate_tile(map, word0_table, rng, populate, si, di, 0x27);
                        placed = true;
                    }
                }
            }
            di += 1;
        }
        si += 1;
    }
    if !placed {
        for (x, y) in [
            (ax + 1, ay + 5),
            (ax + 9, ay + 5),
            (ax + 5, ay + 1),
            (ax + 5, ay + 9),
        ] {
            populate_tile(map, word0_table, rng, populate, x, y, 0x27);
        }
    }
}

/// Translation of the famine/region driver `0xac58`: border fill, then a
/// `di=0..3` × `si=0..8` macro grid. When `one_to(0xa) < 6` and `si <= 7`,
/// place a large room box at `(si*10+5, di*10+5)` and optionally two small
/// boxes; otherwise optionally an alt box and a small box. Ends with
/// [`reset_terrain_code_6_to_2`].
pub fn famine_region_driver(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    depth: u16,
    populate: &mut Vec<PopulateEvent>,
) {
    border_fill(map, word0_table);
    let mut di: i16 = 0;
    while di < 4 {
        let mut si: i16 = 0;
        while si < 9 {
            if rng.one_to(0xa) < 6 && si <= 7 {
                famine_room_box(map, word0_table, rng, si * 10 + 5, di * 10 + 5, populate);
                if rng.one_to(0x14) < 8 {
                    famine_small_box(
                        map,
                        word0_table,
                        rng,
                        si * 10 + 7,
                        di * 10 + 7,
                        depth,
                        populate,
                    );
                    if rng.one_to(0x14) < 0xd {
                        famine_small_box(
                            map,
                            word0_table,
                            rng,
                            (si + 1) * 10 + 7,
                            di * 10 + 7,
                            depth,
                            populate,
                        );
                    }
                }
                // `0xacf8`: the room branch increments si BEFORE the loop
                // tail's own increment — a 0x13-wide room box consumes TWO
                // macro-grid columns (the populate ledger: from box 2 on,
                // every original x sat exactly 10 right of the port's).
                si += 1;
            } else {
                if rng.one_to(0x14) < 0x10 {
                    famine_alt_box(map, word0_table, rng, si * 10 + 5, di * 10 + 5, populate);
                }
                if rng.one_to(0x14) < 8 {
                    famine_small_box(
                        map,
                        word0_table,
                        rng,
                        si * 10 + 7,
                        di * 10 + 7,
                        depth,
                        populate,
                    );
                }
            }
            si += 1;
        }
        di += 1;
    }
    reset_terrain_code_6_to_2(map);
}

/// Translation of the level-generation orchestrator `0ade3`.
///
/// - **Famine** (`one_to(0x14) < 3`): stamp paint `0xfa`, [`fill_grid_wall`],
///   [`fill_all_tiles_terrain_2`], then [`famine_region_driver`].
/// - **RegionSeeds** (else second roll `< 3`): [`fill_grid_wall`], seed via
///   [`plan_random_region_seeds`] + [`corridor_carve`] connectors, then
///   [`reset_terrain_code_6_to_2`].
/// - **LargeMapgen**: [`generate_map`] (already includes fill/border/features).
///
/// Post-branch spawn (`0xd01:13ae`) and fixed-feature (`0xa6d9`) calls remain
/// runtime boundaries.
pub fn generate_level(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    depth: u16,
) -> LevelGenOutcome {
    SHOP_STOCK.with(|st| st.borrow_mut().clear());
    SHOP_KEEPERS.with(|k| k.borrow_mut().clear());
    use crate::game::map::fill_all_tiles_terrain_2;
    use crate::game::movement::{plan_mapgen_branch, MapgenBranch};

    let roll_a = rng.one_to(0x14);
    let roll_b = if roll_a < 3 { 0 } else { rng.one_to(0x14) };
    let branch = plan_mapgen_branch(roll_a, roll_b);
    let mut populate = Vec::new();
    let mut famine_paint_code = None;

    match branch {
        MapgenBranch::Famine => {
            famine_paint_code = Some(0xfa);
            fill_grid_wall(map, word0_table);
            fill_all_tiles_terrain_2(map);
            famine_region_driver(map, word0_table, rng, depth, &mut populate);
        }
        MapgenBranch::RegionSeeds => {
            fill_grid_wall(map, word0_table);
            border_fill(map, word0_table);
            let region_count = depth.wrapping_add(crate::game::map::RANDOM_REGION_EXTRA_COUNT);
            let mut seeds = Vec::with_capacity(region_count as usize);
            for _ in 0..region_count {
                seeds.push(crate::game::map::RandomRegionSeed {
                    coord_a: rng.one_to(0x60).wrapping_add(1),
                    coord_b: rng.one_to(0x2e).wrapping_add(1),
                    coord_c: rng.one_to(0x60).wrapping_add(1),
                    coord_d: rng.one_to(0x2e).wrapping_add(1),
                });
            }
            for seed in seeds {
                corridor_carve(
                    map,
                    word0_table,
                    rng,
                    seed.coord_a as i32,
                    seed.coord_b as i32,
                    seed.coord_c as i32,
                    seed.coord_d as i32,
                    FLOOR,
                    depth,
                );
            }
            reset_terrain_code_6_to_2(map);
        }
        MapgenBranch::LargeMapgen => {
            populate = generate_map(map, word0_table, rng, depth);
        }
    }

    LevelGenOutcome {
        branch,
        populate,
        famine_paint_code,
        shop_stock: SHOP_STOCK.with(|st| st.borrow_mut().drain(..).collect()),
        shop_keepers: SHOP_KEEPERS.with(|k| k.borrow_mut().drain(..).collect()),
    }
}

/// Monster-lair spawn-type mapping from `0987f`'s `one_to(7)` roll.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MonsterLairSpawnSpec {
    /// Creature group / type word passed to `0d01:17b6`.
    pub group: u16,
    /// Creature subtype (`0xffff` = any / default).
    pub subtype: i16,
}

/// Map `one_to(7)` → `(group, subtype)` as in `0987f` (`0x98d7..0x991e`).
pub fn monster_lair_spawn_spec(roll: u16) -> MonsterLairSpawnSpec {
    match roll {
        1 => MonsterLairSpawnSpec {
            group: 6,
            subtype: -1,
        },
        2 => MonsterLairSpawnSpec {
            group: 5,
            subtype: -1,
        },
        3 => MonsterLairSpawnSpec {
            group: 1,
            subtype: -1,
        },
        4 | 5 => MonsterLairSpawnSpec {
            group: 1,
            subtype: 0xe,
        },
        6 => MonsterLairSpawnSpec {
            group: 1,
            subtype: 0,
        },
        _ => MonsterLairSpawnSpec {
            group: 1,
            subtype: 8,
        }, // roll 7 (and any out-of-range)
    }
}

/// Faithful translation of the monster-lair placer `0987f`.
///
/// Gates on playable bounds (`09854`); out-of-bounds still continues after
/// message `0xd4`. Rolls a spawn type via [`monster_lair_spawn_spec`], then
/// places up to 7 creatures at offsets
/// `anchor + (4 - one_to(8), 3 - one_to(6))` that pass `09854`, deferring
/// create/place (`0d01:17b6` / `0af5:1e4d`) as [`POPULATE_MONSTER_LAIR`].
/// Terrain is never written. Returns whether the anchor was playable.
pub fn place_monster_lair(
    map: &mut GameMap,
    word0_table: &mut [Option<usize>],
    rng: &mut Rng,
    ax: i16,
    ay: i16,
    depth: u16,
    populate: &mut Vec<PopulateEvent>,
) -> bool {
    let playable = crate::game::map::playable_position_gate(ax as u16, ay as u16);
    // Out-of-bounds emits message `0xd4` then continues (same as DOS).
    // `0x74e:0x2504` = `0x99e4`, the LAIR ROOM painter (draw-free; REFUTED
    // as a boundary — the 351-cell connector-entry diff): an 11x11
    // soft-wall(3) shell then a 9x9 material-6 room, each write gated on
    // `0x9854` bounds and skipping hard-wall(8) cells.
    for sx in (ax - 5)..=(ax + 5) {
        for sy in (ay - 5)..=(ay + 5) {
            if in_bounds(sx as i32, sy as i32) && word6_of(map, sx as i32, sy as i32) != HARD_WALL {
                map.set_tile_word6_after_cleanup(
                    Position {
                        x: sx as u16,
                        y: sy as u16,
                    },
                    WALL,
                    word0_table,
                );
            }
        }
    }
    for sx in (ax - 4)..=(ax + 4) {
        for sy in (ay - 4)..=(ay + 4) {
            if in_bounds(sx as i32, sy as i32) && word6_of(map, sx as i32, sy as i32) != HARD_WALL {
                set_floor_material(map, word0_table, sx as i32, sy as i32);
            }
        }
    }
    // The DEEP GUARD (`0xf48:2ccb` = `0x1214b` — REFUTED as a boundary):
    // the real `0x1009d` allocator at kind 0 / variant 0x11 / level
    // min(depth+10, 30); its internal draws (stream-derived, level-scaled):
    // hp roller (20, 8 + level/10, d8), the `0x10590` coin one_to(2), the
    // stat roller (4, 20 + level/3, d4). The guard record is placed as an
    // ACTOR at the anchor (`0xaf5:1f73`) and prepends the scheduler chain.
    let guard_level = if depth > 1 {
        ((depth as i16) + 10).min(0x1e)
    } else {
        10
    };
    for _ in 0..(8 + guard_level / 10).max(0) {
        let _ = rng.one_to(8);
    }
    let _ = rng.one_to(2);
    for _ in 0..(20 + guard_level / 3).max(0) {
        let _ = rng.one_to(4);
    }
    populate.push(PopulateEvent {
        x: ax,
        y: ay,
        kind: POPULATE_MONSTER_LAIR,
    });
    SHOP_KEEPERS.with(|k| k.borrow_mut().push((ax, ay, guard_level)));
    // The pack kind table (`0x98c9..0x991e`): one_to(7) -> (group, subtype).
    let roll = rng.one_to(7);
    let spec = monster_lair_spawn_spec(roll);
    // The pack loop (`0x9926..0x99d6`): SEVEN iterations regardless; each
    // runs the `0x17b6` spawner (draws in-stream; a null record skips the
    // position rolls), then rolls `anchor + (4 - one_to(8), 3 - one_to(6))`
    // re-rolled until `09854` passes, and places the record as a tile
    // OBJECT (`0xaf5:1e4d` — the word0 slot goes live).
    for _ in 0..7 {
        let (placed, pick, grants) =
            spawn_17b6_pick(rng, spec.group as u16, spec.subtype, -1, depth as i16);
        if !placed {
            continue;
        }
        let (x, y) = loop {
            let x = ax.wrapping_add(4 - rng.one_to(8) as i16);
            let y = ay.wrapping_add(3 - rng.one_to(6) as i16);
            if crate::game::map::playable_position_gate(x as u16, y as u16) {
                break (x, y);
            }
        };
        mark_generation_object(map, word0_table, x, y);
        populate.push(PopulateEvent {
            x,
            y,
            kind: POPULATE_MONSTER_LAIR,
        });
        if let Some(pick) = pick {
            SHOP_STOCK.with(|st| st.borrow_mut().push((x, y, pick, grants)));
        }
    }
    // `0x99db`: the lair ALWAYS returns 0 — it never reports a corridor
    // overlap (the placed flag stays clear; refuted the `playable` return).
    let _ = playable;
    false
}

/// Faithful translation of the post-normalize floor scatter `09b0d`.
///
/// Runs exactly `0x19` (25) successful placements. Each placement rolls
/// `one_to(0x62)+1` / `one_to(0x30)+1` until `word6 == 2`, then defers the
/// nested object alloc/link/attach (`21b3:00f9` / `21b3:01cb` / `0af5:019e`)
/// as [`PopulateEvent`] kind [`POPULATE_FLOOR_SCATTER`]. When `depth > 0x14`
/// and `one_to(0x14) < 0xa`, the original also calls `0xf48:2bbc` (feature
/// decorate boundary) — tracked as the same event for now.
pub fn place_floor_scatter_objects(
    map: &GameMap,
    rng: &mut Rng,
    depth: u16,
    populate: &mut Vec<PopulateEvent>,
) {
    let mut placed: i16 = 0;
    while placed < 0x19 {
        let (x, y) = loop {
            let x = rng.one_to(0x62) as i16 + 1;
            let y = rng.one_to(0x30) as i16 + 1;
            if word6_at(map, x, y) == FLOOR {
                break (x, y);
            }
        };
        // Object chain alloc (`0x45e`/`0x429`/`0x47`/`0x48`) + attach is the
        // object subsystem boundary — emit a populate event.
        populate.push(PopulateEvent {
            x,
            y,
            kind: POPULATE_FLOOR_SCATTER,
        });
        // Depth-gated decorate call `0xf48:2bbc` is a feature boundary; the
        // RNG consume must still happen so subsequent rolls stay aligned.
        if depth > 0x14 && rng.one_to(0x14) < 0xa {
            // decorate boundary — no typed side effect yet
        }
        placed += 1;
    }
}

/// Faithful translation of the room-treasure placer `09c9f` (object-subsystem
/// attach deferred to [`PopulateEvent`] kind [`POPULATE_ROOM_TREASURE`]).
///
/// Outer loop runs `depth/0x14 + 1` times. Each pass rolls a seed tile with
/// `one_to(0x60)+2` / `one_to(0x2e)+2` until `word6 == 6`, then places
/// `(depth/0x14 + 1) * 3` treasures at offsets
/// `seed + depth/0x14 + 1 - one_to(2*(depth/0x14+1))` that are playable and
/// still material `6`. Object alloc/attach (`21b3:00f9` / `0af5:019e`) and the
/// `+0x12` magnitude subtract (`(depth/0xa)*0x78`) are the object boundary.
pub fn place_room_treasures(
    map: &mut GameMap,
    rng: &mut Rng,
    depth: u16,
    populate: &mut Vec<PopulateEvent>,
) {
    let depth_div20 = (depth as i16) / 0x14;
    let outer_limit = depth_div20 + 1;
    let inner_limit = outer_limit * 3;
    let offset_span = (outer_limit as u16).wrapping_mul(2);

    let mut outer: i16 = 0;
    while outer < outer_limit {
        // Roll until a room-material seed tile is found.
        let (seed_x, seed_y) = loop {
            let x = rng.one_to(0x60) as i16 + 2;
            let y = rng.one_to(0x2e) as i16 + 2;
            if word6_at(map, x, y) == FLOOR_MATERIAL {
                break (x, y);
            }
        };

        let mut inner: i16 = 0;
        while inner < inner_limit {
            // Offset around the seed: `seed + depth/20 + 1 - one_to(2*(depth/20+1))`.
            let roll_x = rng.one_to(offset_span) as i16;
            let x = seed_x + depth_div20 + 1 - roll_x;
            let roll_y = rng.one_to(offset_span) as i16;
            let y = seed_y + depth_div20 + 1 - roll_y;

            if word6_at(map, x, y) != FLOOR_MATERIAL {
                continue;
            }
            if !in_bounds(x as i32, y as i32) {
                continue;
            }
            // The DARKENER (`0x9e18..0x9e2f`): find-or-attach the cell's
            // room kind-0x25 child (`041d:2648` / `21b3:f9x` / `0af5:019e`
            // — per-CELL room records) and subtract `(depth/10) * 0x78`
            // from its magnitude. The cell light score (`0x23760`) is this
            // value + the depth ambient.
            if let Some(index) = GameMap::tile_index(Position {
                x: x as u16,
                y: y as u16,
            }) {
                map.room_light[index] -= (depth as i16 / 10) * 0x78;
            }
            populate.push(PopulateEvent {
                x,
                y,
                kind: POPULATE_ROOM_TREASURE,
            });
            inner += 1;
        }
        outer += 1;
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
///
/// This is the typed body of directional neighbor probe `0xc5b3`.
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
    #[test]
    fn card_grant_children_decodes_the_cursed_item_row() {
        // Row 1 of the REAL table (tools/dump_card_grants.py): card 66,
        // callback 0x78 = cb120 (the cursed-equipment removal gate),
        // code 0x3ed, fixed magnitude 1, no next row.
        let mut mem = crate::game::parity::Mem::new();
        let row1 = 0x40AE0 + 0x676 + 10;
        for (off, w) in [(0usize, 66u16), (2, 0x78), (4, 0x3ed), (6, 1), (8, 0)] {
            mem.w8(row1 + off, (w & 0xff) as u8);
            mem.w8(row1 + off + 1, (w >> 8) as u8);
        }
        let chain = 0x60000;
        mem.w8(chain, 1); // entry -> row 1
        let vrow = 0x61000;
        // +0x19 far ptr -> chain (off, seg with seg*16+off = chain)
        mem.w8(vrow + 0x19, 0);
        mem.w8(vrow + 0x1a, 0);
        mem.w8(vrow + 0x1b, 0);
        mem.w8(vrow + 0x1c, 0x60);
        let children = card_grant_children(&mem, vrow, 0, 7);
        assert_eq!(
            children,
            vec![GrantedItemChild {
                kind: 66,
                callback: 0x78,
                code: 0x3ed,
                param: 0,
                magnitude: 1,
            }]
        );

        // A rolled-magnitude card (bit15): magnitude comes from the roll
        // and param from the card descriptor (+0xb) — write card 5's
        // descriptor default too.
        for (off, w) in [(0usize, 0x8005u16), (2, 0x6e), (4, 0x3e9), (6, 22), (8, 0)] {
            mem.w8(row1 + off, (w & 0xff) as u8);
            mem.w8(row1 + off + 1, (w >> 8) as u8);
        }
        let card5 = 0x4CA50 + 5 * 0x21 + 0xB;
        mem.w8(card5, 9);
        mem.w8(card5 + 1, 0);
        let children = card_grant_children(&mem, vrow, 0, 7);
        assert_eq!(
            children,
            vec![GrantedItemChild {
                kind: 0x8005,
                callback: 0x6e,
                code: 0x3e9,
                param: 9,
                magnitude: 7,
            }]
        );
    }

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
            &mut word0_table,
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
    fn set_floor_material_clears_word0_and_preserves_floor_two() {
        let mut map = GameMap::new();
        let mut word0_table = vec![None; 0x12c];
        let pos = Position { x: 10, y: 10 };
        map.set_tile_word6(pos, FLOOR);
        map.tile_cells_mut()[GameMap::tile_index(pos).unwrap()].word0 = 3;
        word0_table[3] = Some(99);
        assert!(set_floor_material(&mut map, &mut word0_table, 10, 10));
        assert_eq!(code_at(&map, 10, 10), FLOOR);
        assert_eq!(map.tile_cell(pos).unwrap().word0, 0);
        assert_eq!(word0_table[3], None);

        map.set_tile_word6(pos, WALL);
        map.tile_cells_mut()[GameMap::tile_index(pos).unwrap()].word0 = 4;
        word0_table[4] = Some(7);
        assert!(!set_floor_material(&mut map, &mut word0_table, 10, 10));
        assert_eq!(code_at(&map, 10, 10), FLOOR_MATERIAL);
        assert_eq!(map.tile_cell(pos).unwrap().word0, 0);
        assert_eq!(word0_table[4], None);

        set_hard_core(&mut map, &mut word0_table, 10, 10);
        assert_eq!(code_at(&map, 10, 10), HARD_WALL);
    }

    #[test]
    fn place_room_treasures_emits_events_on_material_six() {
        use crate::game::rng::Rng;
        let mut map = GameMap::new();
        // Plant a room-material patch so seed + offset rolls can land.
        for x in 20..40 {
            for y in 10..30 {
                map.set_tile_word6(Position { x, y }, FLOOR_MATERIAL);
            }
        }
        let mut rng = Rng::new(0x9c9f);
        let mut populate = Vec::new();
        let mut map = map;
        place_room_treasures(&mut map, &mut rng, 0x28, &mut populate);
        // depth 0x28 -> depth/20+1 = 3 outer, 9 inner each => 27 events.
        assert_eq!(populate.len(), 27);
        assert!(populate.iter().all(|e| e.kind == POPULATE_ROOM_TREASURE));
        assert!(populate.iter().all(|e| {
            code_at(&map, e.x as u16, e.y as u16) == FLOOR_MATERIAL
                && Position {
                    x: e.x as u16,
                    y: e.y as u16,
                }
                .is_playable()
        }));
    }

    #[test]
    fn place_floor_scatter_objects_emits_25_floor_events() {
        use crate::game::rng::Rng;
        let mut map = GameMap::new();
        for x in 1..0x63 {
            for y in 1..0x31 {
                map.set_tile_word6(Position { x, y }, FLOOR);
            }
        }
        let mut rng = Rng::new(0x9b0d);
        let mut populate = Vec::new();
        place_floor_scatter_objects(&map, &mut rng, 0x28, &mut populate);
        assert_eq!(populate.len(), 0x19);
        assert!(populate.iter().all(|e| e.kind == POPULATE_FLOOR_SCATTER));
        assert!(populate.iter().all(|e| {
            code_at(&map, e.x as u16, e.y as u16) == FLOOR
                && e.x >= 1
                && e.y >= 1
                && e.x <= 0x63
                && e.y <= 0x31
        }));
    }

    #[test]
    fn monster_lair_spawn_spec_matches_0987f_table() {
        assert_eq!(
            monster_lair_spawn_spec(1),
            MonsterLairSpawnSpec {
                group: 6,
                subtype: -1
            }
        );
        assert_eq!(
            monster_lair_spawn_spec(4),
            MonsterLairSpawnSpec {
                group: 1,
                subtype: 0xe
            }
        );
        assert_eq!(
            monster_lair_spawn_spec(7),
            MonsterLairSpawnSpec {
                group: 1,
                subtype: 8
            }
        );
    }

    #[test]
    fn place_monster_lair_emits_seven_events_near_anchor() {
        use crate::game::rng::Rng;
        let map = GameMap::new();
        let mut rng = Rng::new(0x987f);
        let mut populate = Vec::new();
        let mut map = map;
        let mut word0_table = vec![None; 0x12c];
        // `0x99db`: the lair always returns 0 (never reports overlap).
        assert!(!place_monster_lair(
            &mut map,
            &mut word0_table,
            &mut rng,
            40,
            20,
            0x14,
            &mut populate
        ));
        // The DEEP GUARD event at the anchor + up to 7 pack events (a null
        // spawner record skips a slot).
        assert!(!populate.is_empty() && populate.len() <= 8);
        assert!(populate.iter().all(|e| e.kind == POPULATE_MONSTER_LAIR));
        assert!(populate
            .iter()
            .all(|e| { (e.x - 40).abs() <= 4 && (e.y - 20).abs() <= 3 && e.x > 0 && e.y > 0 }));
    }

    #[test]
    fn generate_level_famine_branch_fills_floor() {
        use crate::game::movement::MapgenBranch;
        use crate::game::rng::Rng;
        // Force famine: craft an Rng whose first one_to(0x14) returns < 3.
        // Rng::new seed search — try a few seeds.
        for seed in 0..200u32 {
            let mut map = GameMap::new();
            let mut word0_table = vec![None; 0x12c];
            let mut rng = Rng::new(seed);
            let outcome = generate_level(&mut map, &mut word0_table, &mut rng, 0x14);
            if outcome.branch != MapgenBranch::Famine {
                continue;
            }
            assert_eq!(outcome.famine_paint_code, Some(0xfa));
            let floor = map.tile_cells().iter().filter(|c| c.word6 == FLOOR).count();
            assert!(
                floor > 100,
                "famine path should leave open floor, got {floor}"
            );
            return;
        }
        panic!("no famine branch in first 200 seeds");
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
        // RUST_MAPSEED overrides the seed (tools/lockstep_mapgen.py drives
        // this with the seed recorded at the ORIGINAL's 0x9e77 entry).
        let seed = std::env::var("RUST_MAPSEED")
            .ok()
            .and_then(|s| u32::from_str_radix(s.trim_start_matches("0x"), 16).ok())
            .unwrap_or(0x1234);
        let mut map = crate::game::map::GameMap::new();
        let mut rng = Rng::new(seed);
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
        eprintln!("RUST MAP HISTOGRAM seed {seed:#x} depth 75: {counts:?}");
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
        // PORT-PINNED regression tripwire — NOT oracle verification.
        //
        // Three-way discrepancy discovered 2026-07-10 (seed 0x1234, depth 75):
        //   - tools/oracle_mapgen_check.py (spawner/lair calls STUBBED):
        //     floor=1981 — the old golden here was anchored to this NEUTERED
        //     harness, i.e. to an artifact: the stubs suppress the spawners'
        //     internal RNG draws, which the real game consumes.
        //   - a full-fidelity oracle run (no game-logic stubs, synthetic env):
        //     floor=2346 — but the spawners ran against an uninitialized
        //     record allocator, so this environment is unproven too.
        //   - this port: floor=1763.
        // Real ground truth needs mapgen captured AFTER the original's own
        // init path runs (tools/lockstep_mapgen.py drives the boot harness) —
        // adjudicate there, then re-anchor these values to the true grid.
        // Regression pin of THIS PORT's stream (not ground truth): updated
        // 2026-07-11 after the spawn-shim decode fixes (hit-dice fields
        // count=vrow[+4]/sides=vrow[+6], the arg5 slot roll feeding the
        // +0x15 chain grant). True target = the lockstep grid
        // {2:1352, 3:3352, 8:296}; the differ is at 1535 diff cells
        // (from 1899), first stream fork at draw 63 (0xebfd, arg6<0 path).
        if seed == 0x1234 {
            assert_eq!(counts.get(&2), Some(&2346));
            assert_eq!(counts.get(&3), Some(&2358));
            assert_eq!(counts.get(&8), Some(&296));
        }
        // GROUND TRUTH: the real-init mapgen seed (menu seed 0x1234 boots
        // to mapgen-entry seed 0xd8644c03); tools/lockstep_mapgen.py
        // reports 0 differing cells against the booted original
        // (2026-07-11 — the lair room painter closed the last gap).
        if seed == 0xd864_4c03 {
            assert_eq!(counts.get(&2), Some(&1352));
            assert_eq!(counts.get(&3), Some(&3352));
            assert_eq!(counts.get(&8), Some(&296));
        }
        // LIGHT ORACLE: the computed per-cell score (room_light + depth-75
        // ambient 25) must match the sidecar's captured `score` rows (the
        // live 0x23760 outputs) — same seed, same darkener marks.
        if seed == 0xd864_4c03 {
            let sidecar = std::fs::read_to_string("analysis/oracle/lockstep_state_1234.txt")
                .expect("sidecar");
            let rows: Vec<Vec<i16>> = sidecar
                .lines()
                .filter_map(|l| l.strip_prefix("score "))
                .map(|l| l.split(',').map(|v| v.trim().parse().unwrap()).collect())
                .collect();
            assert_eq!(rows.len(), 100, "score rows");
            let mut bad = 0;
            for x in 0..100usize {
                for y in 0..50usize {
                    let index = x * 50 + y;
                    let computed = map.room_light[index] + 25;
                    if computed != rows[x][y] {
                        if bad < 6 {
                            eprintln!(
                                "light mismatch ({x},{y}): computed {computed} oracle {}",
                                rows[x][y]
                            );
                        }
                        bad += 1;
                    }
                }
            }
            assert_eq!(
                bad, 0,
                "{bad} light cells mismatch the captured 0x23760 scores"
            );
        }
    }
    #[test]
    fn famine_region_driver_matches_0ac58_grid_oracle() {
        use crate::game::map::fill_all_tiles_terrain_2;
        use crate::game::rng::Rng;
        // The in-state oracle (tools/scenario_directcall.py famine_driver):
        // in the booted original, fill_all_tiles_terrain_2 (0x096b7), pin
        // the RNG dword to 0x5678, run the famine driver 0x0ac58, dump the
        // whole word6 grid. The port must reproduce every cell.
        let oracle = include_str!("../../analysis/oracle/famine_driver_5678.csv");
        let mut map = GameMap::new();
        fill_all_tiles_terrain_2(&mut map);
        let mut word0_table = vec![None; 0x12c];
        let mut rng = Rng::new(0x5678);
        let mut populate = Vec::new();
        famine_region_driver(&mut map, &mut word0_table, &mut rng, 75, &mut populate);
        assert_eq!(
            rng.state(),
            0xeaafa9c2,
            "draw-count/structure mismatch vs the oracle run"
        );
        let mut bad = 0;
        for (x, line) in oracle.lines().enumerate() {
            for (y, v) in line.split(',').enumerate() {
                let want: u16 = v.parse().unwrap();
                let got = map
                    .tile_cell(Position {
                        x: x as u16,
                        y: y as u16,
                    })
                    .unwrap()
                    .word6;
                if got != want {
                    bad += 1;
                }
            }
        }
        assert_eq!(
            bad, 0,
            "famine grid diverges from the 0x0ac58 oracle in {bad} cells"
        );
    }
}
