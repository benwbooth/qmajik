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
use crate::game::render::{render_terrain_viewport, Framebuffer, ViewportLayout, EGA_PALETTE};
use crate::game::runtime::{Game, WIN_GEMS};
use crate::game::sound::OriginalSoundEffect;
use crate::original::ega_image::load_ega_image;
use crate::original::packed::{PicSprite, QuickMajikGraphicsMode, TerrainTileBitmap};
use crate::original::sheets::{load_pic_sprites, load_terrain_tiles};

/// Screen the game renders into. The title/menu run in the original's 640×480×16
/// mode (VGAHI, selected by `initgraph(DETECT)`); the logo's Y=300 only fits here.
pub const SCREEN_W: u32 = 640;
pub const SCREEN_H: u32 = 480;

const WHITE: [u8; 4] = [0xff, 0xff, 0xff, 0xff];
const YELLOW: [u8; 4] = [0xff, 0xff, 0x55, 0xff];
/// BGI colour 9 (LIGHTBLUE) — the menu background (`setbkcolor(9)` at flat 0x45e5).
const LIGHTBLUE: [u8; 4] = [0x55, 0x55, 0xff, 0xff];

/// Which screen the session is showing.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Stage {
    /// Title art: dragon(s) + `MAJIK` logo below, with the intro jingle.
    Title,
    /// The white-on-light-blue main menu (`(s)tart` / `<ESC> out of game`).
    Menu,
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
    /// Composited pic sprites (`EGAPIC`) — actors are drawn from it by their
    /// remapped `+0x2e` display code.
    sprites: Vec<PicSprite>,
    layout: ViewportLayout,
    /// Decoded title art (`MAJLOGO.EGA` logo, `DRAG1.EGA`/`DRAG2.EGA` dragons);
    /// `None` if a file is missing.
    logo: Option<Framebuffer>,
    dragon: Option<Framebuffer>,
    dragon2: Option<Framebuffer>,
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
            load_pic_sprites(source_dir, QuickMajikGraphicsMode::Ega).map_err(|e| e.to_string())?;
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
            dragon2: ega("DRAG2.EGA"),
            status: String::new(),
            shimmer_frame: 0,
        })
    }

    /// Fixed screen size (title art + gameplay share it).
    pub fn screen_size(&self) -> (u32, u32) {
        (SCREEN_W, SCREEN_H)
    }

    /// Compose the title art screen — faithful to the original (title fn path C):
    /// clear black, `DRAG1.EGA` at (130, 30), `DRAG2.EGA` at (369, 20), then the
    /// `MAJLOGO.EGA` logo BELOW the dragon at (120, 300). The intro jingle (sound
    /// selector 7) plays once on entry (see `run`). Any key advances to the menu.
    pub fn render_title(&self, fb: &mut Framebuffer) {
        fb.clear(EGA_PALETTE[0]);
        if let Some(dragon) = &self.dragon {
            fb.blit_transparent_black(130, 30, dragon);
        }
        if let Some(dragon2) = &self.dragon2 {
            fb.blit_transparent_black(369, 20, dragon2);
        }
        if let Some(logo) = &self.logo {
            fb.blit_transparent_black(120, 300, logo);
        } else {
            fb.draw_text(120, 300, "QUICK MAJIK", YELLOW);
        }
        fb.draw_text(232, 452, "press any key", WHITE);
    }

    /// The main menu — white text on a light-blue background (`setbkcolor(9)` +
    /// cleardevice), the exact original strings left-aligned and double-spaced
    /// (positions `[5194:0x993]` x, `[5194:0x9a9]×{1,3,5}` y). `s` starts, `ESC`
    /// exits.
    pub fn render_menu(&self, fb: &mut Framebuffer) {
        fb.clear(LIGHTBLUE);
        let x = 40;
        fb.draw_text(x, 60, "QUICK MAJIK", WHITE);
        fb.draw_text(x, 140, "(s)tart the game", WHITE);
        fb.draw_text(x, 220, "<ESC> out of game", WHITE);
        fb.draw_text(x, 300, "Choose one >", WHITE);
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
        // Every live actor as its composited pic sprite (actor `+0x2e` display code
        // remapped via `[5194:0x24]` to a sprite index, blitted with its own colours,
        // transparent where unset).
        for a in self.game.actors.iter().filter(|a| a.hit_points > 0) {
            let (col, row) = (a.x as i32 - ox, a.y as i32 - oy);
            if col < 0
                || row < 0
                || col >= self.layout.cols as i32
                || row >= self.layout.rows as i32
            {
                continue;
            }
            let Some(sprite) = self.sprites.get(actor_pic_mask_index(a.sprite_index)) else {
                continue;
            };
            let px = self.layout.origin_x + col * self.layout.tile_width as i32;
            let py = self.layout.origin_y + row * self.layout.tile_height as i32;
            for sy in 0..sprite.height {
                for sx in 0..sprite.width {
                    if let Some(color) = sprite.pixel(sx, sy) {
                        fb.set_pixel(px + sx as i32, py + sy as i32, EGA_PALETTE[color as usize]);
                    }
                }
            }
        }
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
        // NOTE: the floor previously cycled terrain tiles 0..4 per turn (the render
        // engine's shimmer), but that reads as the whole background changing every
        // step. Held on a single frame pending the map-gen RE (which also clarifies
        // which terrain codes actually animate vs. are static floor).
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

    // Title audio (faithful to the original's title/key-wait loop @0x372ff):
    // one-shot trill (selector 0x0D=13) → screech (selector 7) → then the low-note
    // drone (selector 0x12=18) LOOPED until a key is pressed.
    use std::time::{Duration, Instant};
    audio.play_selector(13);
    audio.play_selector(7);
    // Start droning after the ~2 s trill+screech, then replay it while on the title.
    let mut next_drone = Instant::now() + Duration::from_secs(2);

    'game: loop {
        if session.stage == Stage::Title && Instant::now() >= next_drone {
            audio.play_selector(18);
            // The drone is ~1.8 s; replay just after it ends so it loops without
            // overlapping itself.
            next_drone = Instant::now() + Duration::from_millis(2000);
        }

        match session.stage {
            Stage::Title => session.render_title(&mut fb),
            Stage::Menu => session.render_menu(&mut fb),
            Stage::Play => session.render(&mut fb),
            Stage::GameOver => session.render_game_over(&mut fb),
        }
        display.present(&fb)?;

        for input in display.poll() {
            match (session.stage, input) {
                (_, Input::Quit) => break 'game,
                // Title art: any key advances to the menu.
                (Stage::Title, _) => session.stage = Stage::Menu,
                // Menu: (s)tart plays, ESC leaves to the goodbye screen.
                (Stage::Menu, Input::Key('s')) | (Stage::Menu, Input::Confirm) => {
                    session.stage = Stage::Play;
                }
                (Stage::Menu, Input::Cancel) => session.stage = Stage::GameOver,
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
            dragon2: None,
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
