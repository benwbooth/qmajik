//! Playable session loop: ties the render compositor, PC-speaker synthesis, and
//! SDL2 window/input into one turn cycle.
//!
//! Built only with both `graphics` and `sound` (the default build). This is the
//! integration scaffold for the game — the decompiled gameplay lives as pure
//! `plan_*`/`resolve_*` functions, and this loop is where they get orchestrated
//! against real input, tiles, and audio. It starts minimal (walk a decoded-tile
//! map, walls block, step/bump feedback) so the whole pipeline runs end to end;
//! richer gameplay is wired in here incrementally.

use std::path::Path;

use crate::game::render::{
    render_sprite_overlay, render_terrain_viewport, Framebuffer, SpritePlacement, ViewportLayout,
    DEFAULT_SPRITE_COLOR, EGA_PALETTE,
};
use crate::game::sound::OriginalSoundEffect;
use crate::original::ega_image::load_ega_image;
use crate::original::packed::{PictureMaskBitmap, QuickMajikGraphicsMode, TerrainTileBitmap};
use crate::original::sheets::{load_pic_masks, load_terrain_tiles};

/// Fixed EGA-hi-res screen the game renders into (title art + gameplay viewport).
pub const SCREEN_W: u32 = 640;
pub const SCREEN_H: u32 = 350;

const WHITE: [u8; 4] = [0xff, 0xff, 0xff, 0xff];
const YELLOW: [u8; 4] = [0xff, 0xff, 0x55, 0xff];

/// Which screen the session is showing.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Stage {
    /// Title logo + dragon + `(s)tart / (e)xit` menu.
    Title,
    /// The interactive gameplay viewport.
    Play,
    /// End screen after the player quits or dies.
    GameOver,
}

/// A minimal walkable map: each cell is `Some(terrain_tile_index)`, and `walkable`
/// says whether the player may enter it. Replaced by the real `GameMap` once the
/// map-gen plan functions are wired in.
pub struct DemoMap {
    pub width: u32,
    pub height: u32,
    /// Terrain tile index per cell (row-major).
    pub terrain: Vec<usize>,
    /// Passability per cell.
    pub walkable: Vec<bool>,
}

impl DemoMap {
    /// A bordered room: walls (tile 0) around the edge, floor (tile 1) inside.
    pub fn room(width: u32, height: u32, wall_tile: usize, floor_tile: usize) -> Self {
        let mut terrain = vec![floor_tile; (width * height) as usize];
        let mut walkable = vec![true; (width * height) as usize];
        for y in 0..height {
            for x in 0..width {
                let edge = x == 0 || y == 0 || x == width - 1 || y == height - 1;
                if edge {
                    let i = (y * width + x) as usize;
                    terrain[i] = wall_tile;
                    walkable[i] = false;
                }
            }
        }
        Self {
            width,
            height,
            terrain,
            walkable,
        }
    }

    fn cell(&self, x: i32, y: i32) -> Option<usize> {
        if x < 0 || y < 0 || x as u32 >= self.width || y as u32 >= self.height {
            return None;
        }
        Some((y as u32 * self.width + x as u32) as usize)
    }

    fn is_walkable(&self, x: i32, y: i32) -> bool {
        self.cell(x, y).map(|i| self.walkable[i]).unwrap_or(false)
    }

    fn terrain_index(&self, x: i32, y: i32) -> Option<usize> {
        self.cell(x, y).map(|i| self.terrain[i])
    }
}

/// The live runtime state the loop mutates each turn.
pub struct Session {
    pub stage: Stage,
    map: DemoMap,
    player_x: i32,
    player_y: i32,
    tiles: Vec<TerrainTileBitmap>,
    sprites: Vec<PictureMaskBitmap>,
    layout: ViewportLayout,
    /// Sprite index used for the player pawn.
    player_sprite: usize,
    /// Decoded title logo (`MAJLOGO.EGA`) and dragon (`DRAG1.EGA`); `None` if the
    /// asset files are missing.
    logo: Option<Framebuffer>,
    dragon: Option<Framebuffer>,
}

impl Session {
    /// Load tiles/sprites/title art from the original resource directory and build
    /// a demo room to walk around. Starts on the [`Stage::Title`] screen.
    pub fn load(source_dir: impl AsRef<Path>) -> Result<Self, String> {
        let source_dir = source_dir.as_ref();
        let tiles = load_terrain_tiles(source_dir, QuickMajikGraphicsMode::Ega)
            .map_err(|e| e.to_string())?;
        let sprites =
            load_pic_masks(source_dir, QuickMajikGraphicsMode::Ega).map_err(|e| e.to_string())?;
        let (tw, th) = tiles
            .first()
            .map(|t| (t.width as u32, t.height as u32))
            .unwrap_or((16, 16));
        // Walls = tile 0, floor = tile 1 (falls back to 0 if only one tile).
        let floor = if tiles.len() > 1 { 1 } else { 0 };
        let map = DemoMap::room(48, 32, 0, floor);
        // Viewport fills the screen in whole tiles.
        let layout = ViewportLayout {
            origin_x: 0,
            origin_y: 0,
            cols: SCREEN_W / tw,
            rows: SCREEN_H / th,
            tile_width: tw,
            tile_height: th,
        };
        let ega = |name: &str| {
            load_ega_image(source_dir.join(name))
                .ok()
                .map(|img| Framebuffer::from_rgba(img.width, img.height, img.rgba))
        };
        Ok(Self {
            stage: Stage::Title,
            map,
            player_x: 2,
            player_y: 2,
            tiles,
            sprites,
            layout,
            player_sprite: 0,
            logo: ega("MAJLOGO.EGA"),
            dragon: ega("DRAG1.EGA"),
        })
    }

    /// Fixed screen size (title art + gameplay share it).
    pub fn screen_size(&self) -> (u32, u32) {
        (SCREEN_W, SCREEN_H)
    }

    /// Compose the title screen: logo top-centre, dragon centred, menu on the
    /// right, credits on the left — reproducing the original's front page.
    pub fn render_title(&self, fb: &mut Framebuffer) {
        fb.clear(EGA_PALETTE[0]);
        if let Some(logo) = &self.logo {
            let x = (SCREEN_W as i32 - logo.width as i32) / 2;
            fb.blit_transparent_black(x, 6, logo);
        } else {
            fb.draw_text(260, 20, "QUICK MAJIK", YELLOW);
        }
        if let Some(dragon) = &self.dragon {
            let x = (SCREEN_W as i32 - dragon.width as i32) / 2;
            fb.blit_transparent_black(x, 78, dragon);
        }
        // Menu (right margin) and credits (left margin), clear of the dragon.
        fb.draw_text(456, 150, "(S)tart the game", WHITE);
        fb.draw_text(456, 175, "(E)xit", WHITE);
        fb.draw_text(8, 150, "by NEUROSPORT", WHITE);
        fb.draw_text(8, 175, "(c) 1990/1991", WHITE);
    }

    /// The end screen shown after quitting or dying.
    pub fn render_game_over(&self, fb: &mut Framebuffer) {
        fb.clear(EGA_PALETTE[0]);
        fb.draw_text(224, 120, "QUICK MAJIK IS OVER", YELLOW);
        fb.draw_text(184, 150, "thanks for playing QUICK MAJIK", WHITE);
        fb.draw_text(160, 180, "order the advanced player version", WHITE);
        fb.draw_text(272, 220, "any key to exit", WHITE);
    }

    /// Top-left map cell of the viewport, keeping the player roughly centred and
    /// clamped to the map bounds.
    fn viewport_origin(&self) -> (i32, i32) {
        let ox = (self.player_x - self.layout.cols as i32 / 2)
            .clamp(0, (self.map.width as i32 - self.layout.cols as i32).max(0));
        let oy = (self.player_y - self.layout.rows as i32 / 2)
            .clamp(0, (self.map.height as i32 - self.layout.rows as i32).max(0));
        (ox, oy)
    }

    /// Compose the current frame into `fb`.
    pub fn render(&self, fb: &mut Framebuffer) {
        let (ox, oy) = self.viewport_origin();
        fb.clear(EGA_PALETTE[0]);
        render_terrain_viewport(fb, &self.layout, &self.tiles, &EGA_PALETTE, |col, row| {
            self.map.terrain_index(ox + col as i32, oy + row as i32)
        });
        // Player pawn, drawn at its viewport-relative cell.
        let pcol = (self.player_x - ox) as u32;
        let prow = (self.player_y - oy) as u32;
        render_sprite_overlay(
            fb,
            &self.layout,
            &self.sprites,
            &[SpritePlacement {
                col: pcol,
                row: prow,
                sprite_index: self.player_sprite.min(self.sprites.len().saturating_sub(1)),
                color: DEFAULT_SPRITE_COLOR,
            }],
        );
    }

    /// Apply a movement step; returns the sound cue for the outcome (a successful
    /// step vs a blocked bump), matching the original's audio feedback.
    pub fn try_step(&mut self, dx: i32, dy: i32) -> OriginalSoundEffect {
        let (nx, ny) = (self.player_x + dx, self.player_y + dy);
        if self.map.is_walkable(nx, ny) {
            self.player_x = nx;
            self.player_y = ny;
            // Successful-step speaker selector 0.
            OriginalSoundEffect::from_selector(0).unwrap_or(OriginalSoundEffect::RollingCaveRumble)
        } else {
            // Blocked: the "hit" selector 1.
            OriginalSoundEffect::from_selector(1).unwrap_or(OriginalSoundEffect::LongRumbleRoll)
        }
    }
}

/// Run the interactive session: open a window, render, and step the player until
/// they quit. Scale enlarges the low-res EGA image. Requires the default
/// `graphics` + `sound` build (the live window/audio device).
#[cfg(all(feature = "graphics", feature = "sound"))]
pub fn run(source_dir: impl AsRef<Path>, scale: u32) -> Result<(), String> {
    use crate::game::display::{Display, Input};
    use crate::game::playback::SpeakerAudio;

    let mut session = Session::load(source_dir)?;
    let (w, h) = session.screen_size();
    let mut display = Display::new(w, h, scale)?;
    let mut audio = SpeakerAudio::new();
    let mut fb = Framebuffer::new(w, h);

    'game: loop {
        match session.stage {
            Stage::Title => session.render_title(&mut fb),
            Stage::Play => session.render(&mut fb),
            Stage::GameOver => session.render_game_over(&mut fb),
        }
        display.present(&fb)?;

        for input in display.poll() {
            match (session.stage, input) {
                (_, Input::Quit) => break 'game,
                // Title menu: (s)tart plays, (e)xit / Esc quits.
                (Stage::Title, Input::Key('s')) | (Stage::Title, Input::Confirm) => {
                    session.stage = Stage::Play;
                }
                (Stage::Title, Input::Key('e')) | (Stage::Title, Input::Cancel) => break 'game,
                // Gameplay: move (with step/bump audio); Esc ends the run.
                (Stage::Play, Input::Move(dx, dy)) => {
                    let cue = session.try_step(dx as i32, dy as i32);
                    audio.play_effect(cue);
                }
                (Stage::Play, Input::Cancel) => session.stage = Stage::GameOver,
                // Game over: any key exits.
                (Stage::GameOver, _) => break 'game,
                _ => {}
            }
        }

        // ~60 Hz cap without pulling in a timing crate.
        std::thread::sleep(std::time::Duration::from_millis(16));
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::game::audio::synthesize_events;

    #[test]
    fn demo_room_walls_block_and_floor_walks() {
        let map = DemoMap::room(5, 5, 0, 1);
        assert!(!map.is_walkable(0, 0)); // corner wall
        assert!(!map.is_walkable(2, 0)); // top wall
        assert!(map.is_walkable(2, 2)); // interior floor
        assert_eq!(map.terrain_index(0, 0), Some(0)); // wall tile
        assert_eq!(map.terrain_index(2, 2), Some(1)); // floor tile
    }

    #[test]
    fn synth_smoke_for_step_and_bump_cues() {
        // The cues the loop emits must synthesize to audio.
        for selector in [0u16, 1] {
            let effect = OriginalSoundEffect::from_selector(selector).unwrap();
            assert!(!synthesize_events(&effect.events(), 7).is_empty());
        }
    }
}
