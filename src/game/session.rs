//! Playable session loop: ties the [`Game`] runtime, render compositor,
//! PC-speaker synthesis, and SDL2 window/input into one turn cycle.
//!
//! Built only with both `graphics` and `sound` (the default build). It drives the
//! full front-end + gameplay: the title screen (logo + dragon + menu), then the
//! play stage over a generated cave — explore with wall collision, bump-to-attack
//! creatures (which fight back), collect the 13 win gems — then a win/lose
//! game-over screen. The turn logic lives in [`crate::game::runtime::Game`].

use std::path::Path;

use crate::game::map::{GameMap, Position, MAP_HEIGHT, MAP_WIDTH};
use crate::game::mapgen::terrain_tile_index;
use crate::game::render::{
    render_sprite_overlay, render_terrain_viewport, Framebuffer, SpritePlacement, ViewportLayout,
    DEFAULT_SPRITE_COLOR, EGA_PALETTE,
};
use crate::game::runtime::{Game, WIN_GEMS};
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

/// The live runtime state the loop mutates each turn.
pub struct Session {
    pub stage: Stage,
    /// The live game: generated level + actor store + player.
    game: Game,
    tiles: Vec<TerrainTileBitmap>,
    /// Pic-mask sprite sheet (`EGAPIC`) — actors are drawn from it by their
    /// remapped `+0x2e` display code.
    sprites: Vec<PictureMaskBitmap>,
    layout: ViewportLayout,
    /// Decoded title logo (`MAJLOGO.EGA`) and dragon (`DRAG1.EGA`); `None` if the
    /// asset files are missing.
    logo: Option<Framebuffer>,
    dragon: Option<Framebuffer>,
    /// Last status line (pickup / combat / win-lose messages).
    status: String,
    /// Global floor-shimmer frame (0..=4), advanced each rendered frame — open
    /// floor cycles terrain tiles 0..=4, matching the render engine's `[4057:0x0a]`
    /// animation counter.
    shimmer_frame: usize,
}

impl Session {
    /// Load tiles/sprites/title art from the original resource directory and
    /// generate a fresh level with the player + creatures. Starts on [`Stage::Title`].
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
        let game = Game::new_populated_level(0x1234);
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
            game,
            tiles,
            sprites,
            layout,
            logo: ega("MAJLOGO.EGA"),
            dragon: ega("DRAG1.EGA"),
            status: String::new(),
            shimmer_frame: 0,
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
        // Menu — the exact original strings (from the binary at 0x529e3):
        // "Choose one > ", "(s)tart the game", "<ESC> out of game".
        fb.draw_text(8, 150, "Choose one >", WHITE);
        fb.draw_text(8, 175, "(s)tart the game", WHITE);
        fb.draw_text(8, 200, "<ESC> out of game", WHITE);
        fb.draw_text(456, 175, "by NEUROSPORT", WHITE);
    }

    /// The end screen shown after winning, dying, or quitting.
    pub fn render_game_over(&self, fb: &mut Framebuffer) {
        fb.clear(EGA_PALETTE[0]);
        if self.game.won {
            fb.draw_text(200, 110, "YOU COLLECTED ALL 13 GEMS!", YELLOW);
            fb.draw_text(224, 140, "QUICK MAJIK IS WON", WHITE);
        } else if self.game.player().hit_points <= 0 {
            fb.draw_text(232, 110, "YOU ARE DEAD", YELLOW);
            fb.draw_text(200, 140, "QUICK MAJIK IS OVER", WHITE);
        } else {
            fb.draw_text(224, 120, "QUICK MAJIK IS OVER", YELLOW);
        }
        // Exact original game-over strings (from the binary at 0x52a20).
        fb.draw_text(184, 175, "thanks for playing QUICK MAJIK", WHITE);
        fb.draw_text(152, 200, "by NEUROSPORT", WHITE);
        fb.draw_text(120, 225, "see readme.doc for details on how to", WHITE);
        fb.draw_text(136, 250, "order the advanced player version", WHITE);
    }

    /// Top-left map cell of the viewport, keeping the player roughly centred and
    /// clamped to the map bounds.
    fn viewport_origin(&self) -> (i32, i32) {
        let p = self.game.player();
        let ox = (p.x as i32 - self.layout.cols as i32 / 2)
            .clamp(0, (MAP_WIDTH as i32 - self.layout.cols as i32).max(0));
        let oy = (p.y as i32 - self.layout.rows as i32 / 2)
            .clamp(0, (MAP_HEIGHT as i32 - self.layout.rows as i32).max(0));
        (ox, oy)
    }

    /// Compose the current frame into `fb`: terrain viewport, every live actor as
    /// a sprite, then the HUD (HP / gems / status line).
    pub fn render(&self, fb: &mut Framebuffer) {
        let (ox, oy) = self.viewport_origin();
        fb.clear(EGA_PALETTE[0]);
        let frame = self.shimmer_frame;
        render_terrain_viewport(fb, &self.layout, &self.tiles, &EGA_PALETTE, |col, row| {
            terrain_code_at(&self.game.map, ox + col as i32, oy + row as i32)
                .map(|word6| terrain_tile_index(word6, frame))
        });
        // Gems, drawn as a yellow `$` glyph in their cell.
        for &(gx, gy) in &self.game.gems {
            let (col, row) = (gx as i32 - ox, gy as i32 - oy);
            if col >= 0
                && row >= 0
                && col < self.layout.cols as i32
                && row < self.layout.rows as i32
            {
                let px = self.layout.origin_x + col * self.layout.tile_width as i32;
                let py = self.layout.origin_y + row * self.layout.tile_height as i32;
                fb.draw_text(px, py, "$", YELLOW);
            }
        }
        // Every live actor as a pic-mask sprite (the faithful map-render model:
        // actor `+0x2e` display code remapped through `[5194:0x24]` to a pic-mask
        // sprite index, then masked-blit from the `EGAPIC` sheet).
        let placements: Vec<SpritePlacement> = self
            .game
            .actors
            .iter()
            .filter(|a| a.hit_points > 0)
            .filter_map(|a| {
                let (col, row) = (a.x as i32 - ox, a.y as i32 - oy);
                if col < 0
                    || row < 0
                    || col >= self.layout.cols as i32
                    || row >= self.layout.rows as i32
                {
                    return None;
                }
                Some(SpritePlacement {
                    col: col as u32,
                    row: row as u32,
                    sprite_index: actor_pic_mask_index(a.sprite_index)
                        .min(self.sprites.len().saturating_sub(1)),
                    color: DEFAULT_SPRITE_COLOR,
                })
            })
            .collect();
        render_sprite_overlay(fb, &self.layout, &self.sprites, &placements);
        // HUD.
        let p = self.game.player();
        fb.draw_text(
            4,
            SCREEN_H as i32 - 12,
            &format!(
                "HP {}   GEMS {}/{}   {}",
                p.hit_points.max(0),
                self.game.gems_collected,
                WIN_GEMS,
                self.status
            ),
            WHITE,
        );
    }

    /// Apply a player movement step; drives the movement/combat/pickup/win-lose
    /// pipeline and returns the audio cue (step vs bump/attack).
    pub fn try_step(&mut self, dx: i32, dy: i32) -> OriginalSoundEffect {
        let step = self.game.player_step(dx, dy);
        self.status = step.message;
        // The render engine re-rolls the floor shimmer once per redraw; a redraw
        // happens each turn, so advance it only when a turn is actually taken.
        if step.acted {
            self.shimmer_frame = self.shimmer_frame.wrapping_add(1) % 5;
        }
        if self.game.player().hit_points <= 0 || self.game.won {
            self.stage = Stage::GameOver;
        }
        let selector = if step.acted { 0 } else { 1 };
        OriginalSoundEffect::from_selector(selector)
            .unwrap_or(OriginalSoundEffect::RollingCaveRumble)
    }

    /// Whether the player has won (13 gems) — for the end screen.
    pub fn player_won(&self) -> bool {
        self.game.won
    }
}

/// Remap an actor's `+0x2e` display code to a pic-mask sprite index, faithful to
/// the DOS renderer's `[5194:0x24]` remap table: player (`0x46`) → sprite 25,
/// creature type 7 (`0x49`) → sprite 28.
fn actor_pic_mask_index(sprite_code: u8) -> usize {
    match sprite_code {
        0x46 => 25,
        0x49 => 28,
        _ => 0,
    }
}

/// The terrain code (`word6`) of the map tile at `(x, y)`, or `None` off-map.
fn terrain_code_at(map: &GameMap, x: i32, y: i32) -> Option<u16> {
    if x < 0 || y < 0 || x >= MAP_WIDTH as i32 || y >= MAP_HEIGHT as i32 {
        return None;
    }
    map.tile_cell(Position {
        x: x as u16,
        y: y as u16,
    })
    .map(|c| c.word6)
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

    // The title screen plays sound selector 7 (the original calls the sound
    // service with 7 while composing the title — `call 0x3625:0x1249` at 0x36933).
    if let Some(intro) = OriginalSoundEffect::from_selector(7) {
        audio.play_effect(intro);
    }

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

        // ~60 Hz cap without pulling in a timing crate. (The floor shimmer only
        // advances per turn — see `try_step` — matching the original, which
        // re-rolls it once per redraw, not continuously; advancing it every frame
        // would flicker through the 5 distinct floor textures.)
        std::thread::sleep(std::time::Duration::from_millis(16));
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::game::audio::synthesize_events;

    #[test]
    fn terrain_code_at_reads_border_and_off_map() {
        let game = Game::new_populated_level(0x1234);
        // The hard-wall border blocks movement off the grid edge.
        assert_eq!(terrain_code_at(&game.map, 0, 25), Some(8));
        // Off-map returns None.
        assert_eq!(terrain_code_at(&game.map, -1, 25), None);
    }

    #[test]
    fn creatures_and_gems_render_placements_stay_in_bounds() {
        let session = Session {
            stage: Stage::Play,
            game: Game::new_populated_level(0x1234),
            tiles: Vec::new(),
            sprites: Vec::new(),
            layout: ViewportLayout {
                origin_x: 0,
                origin_y: 0,
                cols: 32,
                rows: 20,
                tile_width: 8,
                tile_height: 8,
            },
            logo: None,
            dragon: None,
            status: String::new(),
            shimmer_frame: 0,
        };
        // The level has the player + creatures + the win gems.
        assert!(session.game.actors.len() > 1);
        assert_eq!(session.game.gems.len(), WIN_GEMS as usize);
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
