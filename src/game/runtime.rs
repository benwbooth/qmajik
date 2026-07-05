//! The live game runtime — the `Game` struct that owns the generated map and the
//! actor-record store, and calls the ported `plan_*`/`resolve_*` decision
//! functions together against real state.
//!
//! The decompiled gameplay lives as pure functions (movement, combat, items);
//! this is where they are orchestrated. [`ActorRecord`] mirrors the game's actor
//! struct field map (documented in `movement::actor_offsets`) as idiomatic fields
//! rather than a raw byte blob — the player and every creature is one record.

use crate::game::map::{GameMap, Position, MAP_HEIGHT, MAP_WIDTH};
use crate::game::mapgen::{generate_map, passable};
use crate::game::rng::Rng;

/// One actor (player or creature). Fields mirror the DOS actor record
/// (`movement::actor_offsets`): type/variant, the rolled save/potency attributes,
/// map position, flag bytes, sprite index, and the list heads for effects,
/// carried inventory, and equipped loadout (indices into their record pools, or
/// `None` for an empty list).
#[derive(Debug, Clone)]
pub struct ActorRecord {
    /// Actor type / species id (`+0x26`).
    pub actor_type: u8,
    /// Type sub-variant (`+0x27`).
    pub actor_variant: u8,
    /// Rolled save/resistance attribute (`+0x28`).
    pub save_stat: u8,
    /// Rolled potency attribute (`+0x2a`).
    pub potency_stat: u8,
    /// Map position (`+0x2b` / `+0x2c`).
    pub x: u8,
    pub y: u8,
    /// State flag byte (`+0x2d`, the `ACTOR_FLAG_*` bits).
    pub state_flags: u8,
    /// Sprite/glyph index for map rendering (`+0x2e`).
    pub sprite_index: u8,
    /// Status flag byte (`+0x30`).
    pub status_flags: u8,
    /// Hit points; the actor dies when this goes below zero.
    pub hit_points: i16,
    /// List heads (`+0x08` effects, `+0x18` inventory, `+0x1c` loadout).
    pub effect_head: Option<usize>,
    pub inventory_head: Option<usize>,
    pub loadout_head: Option<usize>,
}

impl ActorRecord {
    /// A bare actor at `(x, y)` of the given type — used to seed the player and
    /// creatures before their type-specific attributes are rolled.
    pub fn at(x: u8, y: u8, actor_type: u8) -> Self {
        Self {
            actor_type,
            actor_variant: 0,
            save_stat: 0,
            potency_stat: 0,
            x,
            y,
            state_flags: 0,
            sprite_index: 0x46,
            status_flags: 0,
            hit_points: 1,
            effect_head: None,
            inventory_head: None,
            loadout_head: None,
        }
    }

    pub fn position(&self) -> Position {
        Position {
            x: self.x as u16,
            y: self.y as u16,
        }
    }
}

/// The player actor type id.
pub const PLAYER_ACTOR_TYPE: u8 = 0x01;
/// Player sprite index (the `else` branch of the type→sprite map).
pub const PLAYER_SPRITE_INDEX: u8 = 0x46;

/// The whole live game state for one level.
pub struct Game {
    /// The generated level.
    pub map: GameMap,
    /// Per-tile object-chain head table (the `40ac:0x0a` slots).
    pub word0_table: Vec<Option<usize>>,
    /// All actors; `actors[player]` is the player.
    pub actors: Vec<ActorRecord>,
    /// Index of the player actor in [`Self::actors`].
    pub player: usize,
    /// The runtime RNG feeding the ported `plan_*` functions.
    pub rng: Rng,
}

impl Game {
    /// Generate a fresh level and place the player on an open floor cell.
    pub fn new_level(seed: u32) -> Self {
        let mut rng = Rng::new(seed);
        let mut map = GameMap::new();
        let mut word0_table = vec![None; 0x12c];
        generate_map(&mut map, &mut word0_table, &mut rng, 0x14);
        let (px, py) = open_floor_start(&map);
        let mut player = ActorRecord::at(px, py, PLAYER_ACTOR_TYPE);
        player.sprite_index = PLAYER_SPRITE_INDEX;
        player.hit_points = 20;
        Game {
            map,
            word0_table,
            actors: vec![player],
            player: 0,
            rng,
        }
    }

    /// The player actor.
    pub fn player(&self) -> &ActorRecord {
        &self.actors[self.player]
    }

    /// Whether an actor may enter tile `(x, y)`: on-map, passable terrain, and not
    /// occupied by another actor.
    pub fn tile_enterable(&self, x: i32, y: i32) -> bool {
        if x < 0 || y < 0 || x >= MAP_WIDTH as i32 || y >= MAP_HEIGHT as i32 {
            return false;
        }
        let terrain_ok = self
            .map
            .tile_cell(Position {
                x: x as u16,
                y: y as u16,
            })
            .map(|c| passable(c.word6))
            .unwrap_or(false);
        terrain_ok && self.actor_at(x, y).is_none()
    }

    /// Index of an actor standing on `(x, y)`, if any.
    pub fn actor_at(&self, x: i32, y: i32) -> Option<usize> {
        self.actors
            .iter()
            .position(|a| a.x as i32 == x && a.y as i32 == y)
    }
}

/// Pick an open floor cell — scans outward from the walk's carve origin `(50, 25)`.
pub fn open_floor_start(map: &GameMap) -> (u8, u8) {
    for r in 0..64i32 {
        for dy in -r..=r {
            for dx in -r..=r {
                let (x, y) = (50 + dx, 25 + dy);
                if x >= 0
                    && y >= 0
                    && map
                        .tile_cell(Position {
                            x: x as u16,
                            y: y as u16,
                        })
                        .map(|c| passable(c.word6))
                        .unwrap_or(false)
                {
                    return (x as u8, y as u8);
                }
            }
        }
    }
    (1, 1)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn new_level_places_player_on_floor() {
        let game = Game::new_level(0x1234);
        let p = game.player();
        assert!(game
            .map
            .tile_cell(p.position())
            .map(|c| passable(c.word6))
            .unwrap_or(false));
        assert_eq!(p.actor_type, PLAYER_ACTOR_TYPE);
        assert!(p.hit_points > 0);
    }

    #[test]
    fn tile_enterable_respects_walls_and_occupancy() {
        let mut game = Game::new_level(0x1234);
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        // The border is a hard wall — never enterable.
        assert!(!game.tile_enterable(0, 25));
        // Drop a second actor on the player's tile; it is now occupied.
        game.actors.push(ActorRecord::at(px as u8, py as u8, 7));
        assert!(!game.tile_enterable(px, py));
    }
}
