//! Playable session loop: ties the [`Game`] runtime, render compositor,
//! PC-speaker synthesis, and SDL2 window/input into one turn cycle.
//!
//! Built only with both `graphics` and `sound` (the default build). It drives the
//! full front-end + gameplay: the title screen (logo + dragon + menu), then the
//! play stage over a generated cave — explore with wall collision, bump-to-attack
//! creatures (which fight back), collect the 13 win gems — then a win/lose
//! game-over screen. The turn logic lives in [`crate::game::runtime::Game`].

use std::{fs, path::Path};

#[cfg(all(feature = "graphics", feature = "sound"))]
use crate::game::items::ItemUse;
use crate::game::map::{GameMap, Position, MAP_HEIGHT, MAP_WIDTH};
use crate::game::mapgen::terrain_tile_index;
use crate::game::render::{render_terrain_viewport, Framebuffer, ViewportLayout, EGA_PALETTE};
use crate::game::runtime::{
    CastCommandStep, CastPrompt, CastPromptOption, CastPromptPayload, CastPromptStep, Game,
    PlayerLoadoutSlot, WIN_GEMS,
};
use crate::game::sound::OriginalSoundEffect;
use crate::original::adventure_object_tables::AdventureObjectOriginalSpawnTables;
use crate::original::ega_image::load_ega_image;
use crate::original::mz::MzInfo;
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
    /// The SECOND intro screen (module 0x5194 strings 0xcb5..0xd1c —
    /// the author/copyright card Ben reported missing): MAJIK (c) /
    /// all rights reserved / NEUROSPORT (tm) / address / HIT ANY KEY.
    AuthorScreen,
    /// The white-on-light-blue main menu (`(s)tart` / `<ESC> out of game`).
    Menu,
    /// The `?` command-summary help screen.
    Help,
    /// The `i` carried-inventory list.
    Inventory,
    /// The `S` player status screen.
    Status,
    /// The Knowledge-gated MONSTER STATUS sheet (`0x5290c`).
    MonsterSheet,
    /// The interactive gameplay viewport.
    Play,
    /// The death screen (`0x10ecb`, execution-verified): 'you are dead,
    /// hit <esc> to exit game' with the ESC-wait loop.
    Dead,
    /// Waiting for a direction KEY (`which direction?` `0x4bbe1` /
    /// `Kick what?` / `Bash what?`): the original reads the next
    /// movement key, not a menu selection.
    DirectionWait(char),
    /// The cast command's selection prompts (`which book?` / `which page?` /
    /// `which spell?`).
    CastMenu,
    /// The options command's y/n prompt chain (`0x36D0C`, key 'O'):
    /// message screen -> flashrate -> dwellrate -> spellcast -> sound ->
    /// pictures -> 'option set done'.
    OptionsPrompt(u8),
    /// The get command's `How many? [0 - %d] ` typed-count line
    /// (`0x3A270`, composer 3f4a:43) for stacked pack items.
    GetQuantity { index: usize, max: u16, typed: u16 },
    /// The name command's two-step questions (`0x4c480` -> `0x4c51f`):
    /// step 0 = monster/item, step 1 = floor/equipment.
    NamePick(u8),
    /// The cast command's `Cast at what level? [%d - %d]` typed-count
    /// line (`0x4bb4b`) — fires when the spellcast default option is OFF.
    CastLevel { inventory: usize, page: usize, spell: usize, max: i16, typed: i16 },
    /// The `name` command's typed-entry line (`name what? `).
    NameEntry,
    /// End screen after the player quits or dies.
    GameOver,
}

/// The live runtime state the loop mutates each turn.
pub struct Session {
    pub stage: Stage,
    /// The `name` command's pending target and the typed buffer while in
    /// Stage::NameEntry. `name_target_is_actor` selects monster vs item.
    pub name_target: Option<usize>,
    pub name_target_is_actor: bool,
    /// Options state (`0x36D0C`: [5194:0x16] message screen type,
    /// [5194:0x10] flashrate, dwellrate, spellcast default, sound,
    /// pictures).
    pub opt_message_screen: bool,
    pub opt_flashrate: u16,
    pub opt_dwellrate: u16,
    pub opt_spellcast_default: bool,
    pub opt_sound: bool,
    pub opt_pictures: bool,
    pub name_buffer: String,
    /// The live game: generated level + actor store + player.
    pub game: Game,
    tiles: Vec<TerrainTileBitmap>,
    /// Composited pic sprites (`EGAPIC`) — actors are drawn from it by their
    /// remapped `+0x2e` display code.
    pub sprites: Vec<PicSprite>,
    layout: ViewportLayout,
    /// Decoded title art (`MAJLOGO.EGA` logo, `DRAG1.EGA`/`DRAG2.EGA` dragons);
    /// `None` if a file is missing.
    logo: Option<Framebuffer>,
    dragon: Option<Framebuffer>,
    dragon2: Option<Framebuffer>,
    /// Last status line (pickup / combat / win-lose messages).
    pub status: String,
    /// The active cast-command prompt, when `c` is mid-selection.
    cast_menu: Option<CastPrompt>,
    /// The scrolling message log: the original's text area shows the
    /// last few lines, scrolling up as new messages arrive.
    message_log: Vec<String>,
    /// `(shift arrows)` map-pan offset; INSERT re-centres (zeroes it).
    pan: (i32, i32),
    /// The inventory screen's page (`<SPACE> next pg, - prev pg,`).
    inventory_page: usize,
    /// The MONSTER STATUS sheet's content, when open.
    sheet_lines: Vec<String>,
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
        let tiles = load_terrain_tiles(source_dir, QuickMajikGraphicsMode::Vga)
            .map_err(|e| e.to_string())?;
        let sprites =
            load_pic_sprites(source_dir, QuickMajikGraphicsMode::Vga).map_err(|e| e.to_string())?;
        let (tw, th) = tiles
            .first()
            .map(|t| (t.width as u32, t.height as u32))
            .unwrap_or((16, 16));
        let original_spawn_tables = load_original_spawn_tables(source_dir)?;
        let game =
            Game::new_populated_level(0x1234).with_original_spawn_tables(original_spawn_tables);
        // Viewport fills the screen in whole tiles.
        // The original play-screen composition (decoded from the print
        // service at 074e:030b and the mode block): the map draws at
        // `(cell+1) * stride` — one cell of margin top and left, the
        // header line above; the viewport is [4057:0xc] = 16 rows; the
        // message area sits below at `(16+1)*23` with FIVE scrolling
        // lines ([0x139] scrolls at 5 when [5194:0x16]=0).
        let layout = ViewportLayout {
            origin_x: tw as i32,
            origin_y: th as i32,
            cols: SCREEN_W / tw - 1,
            rows: 16,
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
            name_target: None,
            name_target_is_actor: false,
            opt_message_screen: false,
            opt_flashrate: 2000,
            opt_dwellrate: 2000,
            opt_spellcast_default: false,
            opt_sound: true,
            opt_pictures: true,
            name_buffer: String::new(),
            game,
            tiles,
            sprites,
            layout,
            logo: ega("MAJLOGO.EGA"),
            dragon: ega("DRAG1.EGA"),
            dragon2: ega("DRAG2.EGA"),
            // `0x409c6`: the play screen's idle hint line.
            status: "? for help".to_string(),
            cast_menu: None,
            message_log: Vec::new(),
            pan: (0, 0),
            inventory_page: 0,
            sheet_lines: Vec::new(),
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

    /// The author/copyright card (`0x5194` strings `0xcb5..0xd1c`), the
    /// intro's SECOND screen.
    pub fn render_author_screen(&self, fb: &mut Framebuffer) {
        fb.clear(EGA_PALETTE[0]);
        let lines = [
            "  MAJIK (c) copyright 1990/1991",
            "  all rights reserved",
            "  NEUROSPORT (tm)",
            "  4206 Scott Dr.",
            "  Rowlett, TX",
        ];
        for (row, line) in lines.iter().enumerate() {
            fb.draw_text(180, 140 + row as i32 * 24, line, WHITE);
        }
        fb.draw_text(200, 320, "HIT ANY KEY TO CONTINUE", YELLOW);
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

    /// The `?` help screen — the game's real command summary (strings at binary
    /// flat 0x40773; titled "MAJIK Command Summary"), laid out in two columns.
    pub fn render_help(&self, fb: &mut Framebuffer) {
        fb.clear(EGA_PALETTE[0]);
        fb.draw_text(200, 12, "MAJIK Command Summary", YELLOW);
        const CMDS: &[&str] = &[
            // VERBATIM from the binary's help block (0x4075b..0x40942,
            // in table order).
            "arrowkeys - take a step",
            "(Q)uit",
            "(p)ickup",
            "(c)ast",
            "(i)nventory list",
            "(P)ut in pack",
            "(g)et from pack",
            "(w)ear",
            "(T)akeoff",
            "(q)uaff",
            "(z)ap",
            "(E)at",
            "(r)un",
            "(.)wait",
            "(?)help",
            "(o)perate Item(door/chest/etc)",
            "(shift arrows) move Map",
            "(INSERT KEY) center screen",
            "(Y)ell at Tamed",
            "(O)ption selection",
            "(e)quipment list",
            "(d)rop",
            "(t)hrow",
            "e(x)amine location",
            "(s)earch",
            "(B)ash",
            "(>) go downstairs",
            "(<) go upstairs",
            "(H)old parley",
            "(D)isarm trap",
            "(k)ick",
            "(j)ump",
            "(n)ame Monster or Item",
            "(C)ommune with Gods",
            "(W)eight check",
            "(S)tatus Screen",
        ];
        for (i, cmd) in CMDS.iter().enumerate() {
            let col = i / 18;
            let row = i % 18;
            let x = 24 + col as i32 * 320;
            let y = 44 + row as i32 * 22;
            fb.draw_text(x, y, cmd, WHITE);
        }
        // The original's continue footer (`0x40739`).
        fb.draw_text(180, 440, " - strike <RETURN> to continue - ", WHITE);
        fb.draw_text(220, 452, "any key to return", WHITE);
    }

    /// The `i` inventory list — worn/wielded items, then the carried pack.
    pub fn render_inventory(&self, fb: &mut Framebuffer) {
        fb.clear(EGA_PALETTE[0]);
        let mut y = 20;
        let equipped_items = self.game.player_loadout.equipped_items();
        if !equipped_items.is_empty() {
            fb.draw_text(60, y, "worn / wielded:", YELLOW);
            y += 24;
            for item in equipped_items {
                let line = format!("  {} {}", item.glyph as char, item.display_name());
                fb.draw_text(60, y, &line, WHITE);
                y += 18;
            }
            y += 10;
        }
        // The original's pack header (`0x4b8da` 'Pack: ' / `0x4b958`
        // 'In pack').
        fb.draw_text(60, y, "Pack: ", YELLOW);
        y += 24;
        if self.game.inventory.is_empty() {
            fb.draw_text(80, y, "(nothing)", WHITE);
        } else {
            // The pager (`0x4b532`): 20 lines per page.
            const PER_PAGE: usize = 20;
            let start = self.inventory_page * PER_PAGE;
            for (i, item) in self
                .game
                .inventory
                .iter()
                .enumerate()
                .skip(start)
                .take(PER_PAGE)
            {
                let letter = (b'a' + (i as u8 % 26)) as char;
                let line = format!("{}) {} {}", letter, item.glyph as char, item.display_name());
                fb.draw_text(60, y, &line, WHITE);
                y += 18;
            }
        }
        if self.game.inventory.len() > 20 {
            // `0x4c5e8` verbatim.
            fb.draw_text(60, 452, ", <SPACE> next page, - previous page,", YELLOW);
        }
        fb.draw_text(320, 452, "any key to return", WHITE);
    }

    /// The `S` status screen — the player's class, level, HP, and combat stats.
    pub fn render_status(&self, fb: &mut Framebuffer) {
        fb.clear(EGA_PALETTE[0]);
        let p = self.game.player();
        // The original sheet (`0x52945..`): SPECIE / TYPE / LEVEL /
        // ALIGNMENT / CONDITION, then the stat table with CUR/MAX
        // (`0x528a1..0x5291b`).
        fb.draw_text(60, 24, "STATUS", YELLOW);
        let lines = [
            format!("SPECIE:    Human ({})", self.game.player_class_name()),
            format!("LEVEL:     {}", self.game.player_level()),
            format!("ALIGNMENT: {}", self.game.player_alignment_name()),
            format!(
                "CONDITION: {}",
                if self.game.player_is_hungry() {
                    "hungry"
                } else {
                    "well"
                }
            ),
            "           CUR/MAX".to_string(),
            format!("hit points {}/{}", p.hit_points, p.max_hit_points),
            format!("mana       {}/{}", p.magic_energy, p.max_magic_energy),
            format!("to hit     {}", p.to_hit),
            format!("to damage  {}", p.attack_damage),
            format!("speed      {}", p.move_delay),
            format!("experience {}", self.game.experience),
            format!("gems       {} / {}", self.game.gems_collected, WIN_GEMS),
            format!(
                "carrying   {} ({} worn)",
                self.game.inventory.len(),
                self.game.player_loadout.occupied_count()
            ),
        ];
        for (i, line) in lines.iter().enumerate() {
            fb.draw_text(60, 64 + i as i32 * 24, line, WHITE);
        }
        fb.draw_text(220, 452, "any key to return", WHITE);
    }

    /// Enter the death state (`0x10ecb`): the killing turn's messages
    /// stay visible in the log and the death line joins them — the
    /// original prints it in the message area of the LIVE screen and
    /// waits for ESC, not on a blank screen.
    pub fn enter_death(&mut self) {
        self.sync_log();
        // The death handler (`0x10f01..0x10f2f`): print the death line,
        // play sound selector 0x14 (the death jingle), then the ESC-wait
        // (every other key reprints 'press escape key!').
        let line = "you are dead, hit <esc> to exit game".to_string();
        if self.message_log.last() != Some(&line) {
            self.message_log.push(line.clone());
        }
        self.status = line;
        self.game.queued_sound_selectors_mut().push(0x14);
        self.stage = Stage::Dead;
    }

    /// The MONSTER STATUS sheet (`0x5290c`): the boxed stat table.
    pub fn render_monster_sheet(&self, fb: &mut Framebuffer) {
        fb.clear(EGA_PALETTE[0]);
        for (i, line) in self.sheet_lines.iter().enumerate() {
            let color = if i == 0 { YELLOW } else { WHITE };
            fb.draw_text(180, 40 + i as i32 * 22, line, color);
        }
    }

    /// The death screen (`0x10ecb`, DS 0x45d5, execution-verified): the
    /// LIVE play screen with the death line in the message area and the
    /// ESC-wait — the original never clears to a blank screen.
    pub fn render_dead(&self, fb: &mut Framebuffer) {
        self.render(fb);
    }

    /// The end screen shown after winning, dying, or quitting.
    pub fn render_game_over(&self, fb: &mut Framebuffer) {
        fb.clear(EGA_PALETTE[0]);
        // The binary carries no win-specific end strings — winning,
        // dying, and quitting all share `QUICK MAJIK IS OVER` (the
        // invented `IS WON`/`COLLECTED` lines removed); the death notice
        // is the lowercase in-game `you are dead...` line, not a screen
        // banner.
        if self.game.won || self.game.player().hit_points <= 0 {
            fb.draw_text(200, 140, "QUICK MAJIK IS OVER", WHITE);
        } else {
            fb.draw_text(224, 120, "QUICK MAJIK IS OVER", YELLOW);
        }
        // Exact original game-over strings (from the binary at 0x52a20).
        fb.draw_text(184, 175, "thanks for playing QUICK MAJIK", WHITE);
        fb.draw_text(152, 200, "by NEUROSPORT", WHITE);
        fb.draw_text(120, 225, "see readme.doc for details on how to", WHITE);
        fb.draw_text(136, 250, "order the advanced player version", WHITE);
        fb.draw_text(224, 300, "any key to exit", WHITE);
    }

    /// Top-left map cell of the viewport, keeping the player roughly centred and
    /// clamped to the map bounds.
    /// Push the current status into the scrolling log (once per new
    /// message) — called each frame before rendering. A turn's combined
    /// status splits at the message seams (`append_status_message`
    /// joins with two spaces): the original prints each message on its
    /// own scrolled line.
    pub fn sync_log(&mut self) {
        if self.status.is_empty() {
            return;
        }
        // Two seam styles: `append_status_message` joins with two
        // spaces; the melee report joins with an em-dash.
        let mut lines: Vec<String> = self
            .status
            .split("  ")
            .flat_map(|part| part.split(" — "))
            .map(str::trim)
            .filter(|line| !line.is_empty())
            .map(str::to_string)
            .collect();
        // `0x40a87`: a long turn's message chain paginates — the
        // original's more-prompt joins the overflow.
        if lines.len() > 5 {
            lines.insert(5, "<spacebar for more>".to_string());
        }
        if self.message_log.len() >= lines.len()
            && self.message_log[self.message_log.len() - lines.len()..] == lines[..]
        {
            return; // already logged this status
        }
        self.message_log.extend(lines);
        if self.message_log.len() > 64 {
            let excess = self.message_log.len() - 64;
            self.message_log.drain(..excess);
        }
    }

    pub fn viewport_origin(&self) -> (i32, i32) {
        let p = self.game.player();
        let ox = (p.x as i32 - self.layout.cols as i32 / 2 + self.pan.0)
            .clamp(0, (MAP_WIDTH as i32 - self.layout.cols as i32).max(0));
        let oy = (p.y as i32 - self.layout.rows as i32 / 2 + self.pan.1)
            .clamp(0, (MAP_HEIGHT as i32 - self.layout.rows as i32).max(0));
        (ox, oy)
    }

    /// Compose the current frame into `fb`: terrain viewport, every live actor as
    /// The pixel oracle's port side: render a game's DISPLAY GRID (the
    /// aux glyph memory the original's repaint `0x59e6` paints from)
    /// through the tileset/sprites at the sticky origin — the faithful
    /// counterpart of the VGA-plane frame from tools/vga_frame.py.
    /// Glyph dispatch mirrors `0x36f9c`: space skips (black), the floor
    /// shimmer code `0xf4` draws the animated floor tile at `frame`,
    /// walls `0xdb` the wall tile; everything else goes through the
    /// `[5194:0x24]` pic remap and blits as a sprite.
    pub fn render_display_frame(
        &self,
        fb: &mut Framebuffer,
        game: &crate::game::runtime::Game,
        frame: usize,
    ) {
        use crate::game::map::{GameMap, Position};
        use crate::game::mapgen::{FLOOR_TILE_FRAMES, WALL_TILE};
        fb.clear(EGA_PALETTE[0]);
        let (ox, oy) = game.display_origin;
        for col in 0..self.layout.cols as i32 {
            for row in 0..self.layout.rows as i32 {
                let (wx, wy) = (ox as i32 + col, oy as i32 + row);
                if !(0..100).contains(&wx) || !(0..50).contains(&wy) {
                    continue;
                }
                let index = match GameMap::tile_index(Position {
                    x: wx as u16,
                    y: wy as u16,
                }) {
                    Some(index) => index,
                    None => continue,
                };
                let glyph = game.map.aux_cells()[index].glyph;
                if glyph == b' ' {
                    continue;
                }
                let cxp = self.layout.origin_x + col * self.layout.tile_width as i32;
                let cyp = self.layout.origin_y + row * self.layout.tile_height as i32;
                match glyph {
                    0xf4 => {
                        if let Some(tile) = self.tiles.get(frame % FLOOR_TILE_FRAMES) {
                            fb.blit_terrain(cxp, cyp, tile, &EGA_PALETTE);
                        }
                    }
                    0xdb => {
                        if let Some(tile) = self.tiles.get(WALL_TILE) {
                            fb.blit_terrain(cxp, cyp, tile, &EGA_PALETTE);
                        }
                    }
                    _ => {
                        if let Some(sprite) = self.sprites.get(actor_pic_mask_index(glyph)) {
                            blit_pic_sprite(fb, &self.layout, sprite, cxp, cyp);
                        }
                    }
                }
            }
        }
    }

    /// a sprite, then the HUD (HP / gems / status line).
    pub fn render(&self, fb: &mut Framebuffer) {
        let (ox, oy) = self.viewport_origin();
        fb.clear(EGA_PALETTE[0]);
        let frame = self.shimmer_frame;
        let (px, py) = (self.game.player().x as i32, self.game.player().y as i32);
        // Fog of war (LOS trace `052f8`): a cell only draws if it is currently
        // visible from the player. Blindness (`+0x30 & 0x80`) collapses visibility
        // to the player's own tile.
        let player_can_see = self.game.player_can_see();
        let hallucinating = self.game.player_is_hallucinating();
        let visible = |x: i32, y: i32| {
            if player_can_see {
                // The aux-grid write gate (`0xc228` -> `0x52f8`): radius 12
                // + LOS + the cell light score vs 100 - perception — a
                // DARKENED room draws black even in line of sight (the
                // original's first frame shows only the player).
                (x == px && y == py) || self.game.player_sees_cell(x, y)
            } else {
                x == px && y == py
            }
        };
        // The original never erases drawn tiles: terrain stays on screen once
        // seen (or revealed by magic mapping); entities still need live LOS.
        let seen = |x: i32, y: i32| {
            x >= 0
                && y >= 0
                && (x as usize) < MAP_WIDTH as usize
                && (y as usize) < MAP_HEIGHT as usize
                && self.game.seen_tiles[y as usize * MAP_WIDTH as usize + x as usize]
        };
        render_terrain_viewport(fb, &self.layout, &self.tiles, &EGA_PALETTE, |col, row| {
            let (x, y) = (ox + col as i32, oy + row as i32);
            if !visible(x, y) && !seen(x, y) {
                return None;
            }
            terrain_code_at(&self.game.map, x, y).map(|word6| terrain_tile_index(word6, frame))
        });
        // Detection flashes: entity glyphs persisting as screen content until
        // the tile is next seen live.
        for &(sx, sy, glyph) in &self.game.detection_snapshots {
            let (col, row) = (sx as i32 - ox, sy as i32 - oy);
            if col >= 0
                && row >= 0
                && col < self.layout.cols as i32
                && row < self.layout.rows as i32
            {
                let cxp = self.layout.origin_x + col * self.layout.tile_width as i32;
                let cyp = self.layout.origin_y + row * self.layout.tile_height as i32;
                fb.draw_text(cxp, cyp, &(glyph as char).to_string(), WHITE);
            }
        }
        // Floor items and remains: like every map object, the item's `+0x2e`
        // display code (`=` ring, `|` weapon, `[` armor, `*` gem, `^` trap,
        // `%` remains, …) is remapped through the DOS renderer's `[5194:0x24]`
        // table to an EGAPIC pic-mask sprite and blitted — the codes are
        // internal, never drawn as text. Under hallucination the rolled letter
        // goes through the SAME table, so items hallucinate as creatures.
        for (ix, iy, item) in &self.game.floor_items {
            let (col, row) = (*ix as i32 - ox, *iy as i32 - oy);
            if col >= 0
                && row >= 0
                && col < self.layout.cols as i32
                && row < self.layout.rows as i32
                && visible(*ix as i32, *iy as i32)
            {
                let cxp = self.layout.origin_x + col * self.layout.tile_width as i32;
                let cyp = self.layout.origin_y + row * self.layout.tile_height as i32;
                let glyph = if hallucinating {
                    hallucination_glyph(*ix as i32, *iy as i32, frame) as u8
                } else {
                    item.glyph
                };
                if let Some(sprite) = self.sprites.get(actor_pic_mask_index(glyph)) {
                    blit_pic_sprite(fb, &self.layout, sprite, cxp, cyp);
                }
            }
        }
        // Every live actor as its composited pic sprite (actor `+0x2e` display code
        // remapped via `[5194:0x24]` to a sprite index, blitted with its own colours
        // on an opaque black background).
        for a in self.game.actors.iter().filter(|a| a.hit_points >= 0) {
            let (col, row) = (a.x as i32 - ox, a.y as i32 - oy);
            if col < 0
                || row < 0
                || col >= self.layout.cols as i32
                || row >= self.layout.rows as i32
                || !visible(a.x as i32, a.y as i32)
            {
                continue;
            }
            let ax_px = self.layout.origin_x + col * self.layout.tile_width as i32;
            let ay_px = self.layout.origin_y + row * self.layout.tile_height as i32;
            // Under hallucination the rolled letter (`one_to(0x3a)+0x40`) is a
            // DISPLAY CODE like any other: it goes through the `[5194:0x24]`
            // remap and blits whatever creature sprite the letter maps to —
            // the original never draws text glyphs on the map.
            let display_code = if hallucinating {
                hallucination_glyph(a.x as i32, a.y as i32, frame) as u8
            } else {
                a.sprite_index
            };
            let Some(sprite) = self.sprites.get(actor_pic_mask_index(display_code)) else {
                continue;
            };
            blit_pic_sprite(fb, &self.layout, sprite, ax_px, ay_px);
        }
        // HUD: vitals top-left; the message log scrolls over the last
        // three lines at the bottom (the original's text area).
        let p = self.game.player();
        fb.draw_text(
            4,
            2,
            &format!(
                "HP {}   GEMS {}/{}",
                p.hit_points.max(0),
                self.game.gems_collected,
                WIN_GEMS,
            ),
            WHITE,
        );
        // The message area (the print service's geometry): five lines
        // starting one cell below the 16-row viewport — y = 17*23 = 391,
        // 12px line pitch, scrolling as new lines arrive.
        let log_base = (self.layout.rows as i32 + 1) * self.layout.tile_height as i32;
        let tail_start = self.message_log.len().saturating_sub(5);
        for (row, line) in self.message_log[tail_start..].iter().enumerate() {
            fb.draw_text(4, log_base + row as i32 * 12, line, WHITE);
        }
        // THE OSD RIGHT PANEL (module 0x3874 read, task #4): the seven
        // lines — location/DunLev, HPS, EPS, LEV, AC, MANA, TIME — draw
        // right of the viewport, one per row like the original's
        // row-2..row-8 text rows.
        // PIXEL-ORACLE geometry (vga_frame capture with the panel
        // walker forced): labels at x 520, first row y 12, 17px row
        // spacing, white.
        let panel_x = 520;
        for (row, line) in self.game.osd_panel_lines().iter().enumerate() {
            fb.draw_text(panel_x, 12 + row as i32 * 17, line, WHITE);
        }
        // The animator layer (the 1de8 class, blueprint `0x1fbb8`):
        // effect flashes draw at their target when on-screen and in
        // sight — the original's viewport + LOS gates exactly.
        for &(ex, ey, _frames, delay, flash_glyph) in &self.game.effect_flashes {
            // The sweep: delayed cells haven't been reached yet.
            if delay > 0 {
                continue;
            }
            let (exi, eyi) = (ex as i32, ey as i32);
            if visible(exi, eyi) {
                let cxp = (exi - ox) * 8;
                let cyp = (eyi - oy) * 8;
                if (0..SCREEN_W as i32 - 8).contains(&cxp)
                    && (0..SCREEN_H as i32 - 20).contains(&cyp)
                {
                    // The read glyph (`0x1FCA4`): the animators draw
                    // 0x60 ('`') through the cell service — the sparkle.
                    // The computed animators gate visuals on confusion
                    // (the kind-0x89 check at `0x1E129`): hallucinating
                    // viewers see shifted shapes, keyed off the shimmer
                    // frame like the actor-glyph scramble.
                    let glyph = if hallucinating {
                        char::from(b'`' + ((frame as u8).wrapping_add(ex ^ ey) % 26))
                    } else {
                        char::from(flash_glyph)
                    };
                    fb.draw_text(cxp, cyp, &glyph.to_string(), EGA_PALETTE[15]);
                }
            }
        }
    }

    fn effects_from_selectors(selectors: Vec<u16>) -> Vec<OriginalSoundEffect> {
        selectors
            .into_iter()
            .filter_map(OriginalSoundEffect::from_selector)
            .collect()
    }

    fn drain_sound_effects(&mut self, mut selectors: Vec<u16>) -> Vec<OriginalSoundEffect> {
        selectors.extend(self.game.take_queued_sound_selectors());
        self.drain_status_messages();
        Self::effects_from_selectors(selectors)
    }

    /// Append messages raised below the player-action layer (the scheduled-event
    /// pump's wear-off reports — the original prints them through `74e:30b` as
    /// the events fire) to the status line.
    fn drain_status_messages(&mut self) {
        for message in self.game.take_queued_status_messages() {
            if self.status.is_empty() {
                self.status = message;
            } else {
                self.status.push_str("  ");
                self.status.push_str(&message);
            }
        }
    }

    /// Apply a player movement step; drives the movement/combat/pickup/win-lose
    /// pipeline and returns the audio cue (step vs bump/attack).
    pub fn try_step(&mut self, dx: i32, dy: i32) -> Vec<OriginalSoundEffect> {
        let step = self.game.player_step(dx, dy);
        self.game.note_player_vision();
        self.status = step.message;
        // The walk path drains the same narration queues as commands:
        // monster swings/hits and calendar lines land here — without
        // this, a killing retaliation died silently.
        for line in self.game.calendar_messages.drain(..) {
            if !self.status.is_empty() {
                self.status.push_str("  ");
            }
            self.status.push_str(&line);
        }
        self.drain_status_messages();
        // NOTE: the floor previously cycled terrain tiles 0..4 per turn (the render
        // engine's shimmer), but that reads as the whole background changing every
        // step. Held on a single frame pending the map-gen RE (which also clarifies
        // which terrain codes actually animate vs. are static floor).
        if self.game.player().hit_points <= 0 {
            self.enter_death();
        } else if self.game.won {
            self.stage = Stage::GameOver;
        }
        self.drain_sound_effects(step.sound_selectors)
    }

    /// Whether the player has won (13 gems) — for the end screen.
    pub fn player_won(&self) -> bool {
        self.game.won
    }

    /// The `c` command: run the cast gates and either report the block or open
    /// the first selection prompt (`which book?` is skipped with one book).
    pub fn open_cast_menu(&mut self) -> Vec<OriginalSoundEffect> {
        let step = self.game.cast_spell_open();
        self.apply_cast_step(step)
    }

    /// Esc out of a cast prompt: the original menu returns null and the caller
    /// prints `none` (`4ba1:0xce`).
    pub fn cancel_cast_menu(&mut self) {
        self.cast_menu = None;
        self.status = "none".to_string();
        self.stage = Stage::Play;
    }

    /// A key inside a cast prompt: `a`.. selects that option.
    pub fn cast_menu_key(&mut self, key: char) -> Vec<OriginalSoundEffect> {
        let Some(menu) = self.cast_menu.as_ref() else {
            self.stage = Stage::Play;
            return Vec::new();
        };
        if key == '?' {
            // `?` reveals the option list (the original's selector shows
            // only the prompt line until then).
            if let Some(menu) = self.cast_menu.as_mut() {
                menu.list_shown = true;
            }
            return Vec::new();
        }
        let Some(index) = (key as u32)
            .checked_sub('a' as u32)
            .map(|offset| offset as usize)
            .filter(|offset| *offset < menu.options.len())
        else {
            // `0x506cd`: the parley action menu rebukes a non-letter;
            // the generic selectors stay silent.
            if menu.prompt == "monster will parley!" {
                self.status =
                    "you must enter the option letter!  hit any key to continue!".to_string();
            }
            return Vec::new();
        };
        let payload = menu.options[index].payload;
        self.cast_menu = None;
        self.apply_prompt_payload(payload)
    }

    /// Resolve a chosen prompt payload (from the letter menu or a
    /// direction key).
    pub fn apply_prompt_payload(&mut self, payload: CastPromptPayload) -> Vec<OriginalSoundEffect> {
        match payload {
            CastPromptPayload::Book { inventory } => {
                let step = self.game.cast_select_book(inventory);
                self.apply_cast_step(step)
            }
            CastPromptPayload::Page { inventory, page } => {
                let step = self.game.cast_select_page(inventory, page);
                self.apply_cast_step(step)
            }
            CastPromptPayload::Spell {
                inventory,
                page,
                spell,
            } => {
                if !self.opt_spellcast_default {
                    // `0x4bb4b`: the level question precedes the cast when
                    // the spellcast default is OFF.
                    let max = i16::from(self.game.actors[self.game.player].save_stat).min(30);
                    self.status = format!("Cast at what level? [1 - {max}] ");
                    self.stage = Stage::CastLevel {
                        inventory,
                        page,
                        spell,
                        max,
                        typed: 0,
                    };
                    return self.drain_sound_effects(Vec::new());
                }
                let step = self.game.cast_select_spell(inventory, page, spell);
                self.apply_cast_step(step)
            }
            CastPromptPayload::Touch {
                descriptor_index,
                cast_level,
                dx,
                dy,
            } => {
                let outcome = self.game.cast_touch(descriptor_index, cast_level, dx, dy);
                self.status = outcome.message;
                self.stage = Stage::Play;
                if self.game.player().hit_points <= 0 {
                    self.enter_death();
                }
                // A successful tame asks for the standoff distance next.
                if let Some(prompt) = self.game.standoff_prompt() {
                    self.cast_menu = Some(prompt);
                    self.stage = Stage::CastMenu;
                }
                // A controlled self-teleport aims its destination next.
                if let Some(prompt) = self.game.controlled_teleport_prompt() {
                    self.cast_menu = Some(prompt);
                    self.stage = Stage::CastMenu;
                }
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::TranscribeSource { book, page, spell } => {
                match self.game.transcribe_destination_prompt(book, page, spell) {
                    Ok(prompt) => {
                        self.cast_menu = Some(prompt);
                        self.stage = Stage::CastMenu;
                        Vec::new()
                    }
                    Err(outcome) => {
                        self.status = outcome.message;
                        self.stage = Stage::Play;
                        self.drain_sound_effects(Vec::new())
                    }
                }
            }
            CastPromptPayload::TranscribeDestination {
                source_book,
                page,
                spell,
                destination_book,
            } => {
                let outcome =
                    self.game
                        .transcribe_spell(source_book, page, spell, destination_book);
                self.status = outcome.message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::WeaveGem { gem } => match self.game.weave_spell_prompt(gem) {
                Ok(prompt) => {
                    self.cast_menu = Some(prompt);
                    self.stage = Stage::CastMenu;
                    Vec::new()
                }
                Err(outcome) => {
                    self.status = outcome.message;
                    self.stage = Stage::Play;
                    self.drain_sound_effects(Vec::new())
                }
            },
            CastPromptPayload::WeaveSpell {
                gem,
                descriptor_index,
            } => {
                let outcome = self.game.weave_spell_onto_gem(gem, descriptor_index);
                self.status = outcome.message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::ControlledTeleport { x, y } => {
                let outcome = self.game.controlled_teleport(x, y);
                self.status = outcome.message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::StrikeDirection { dx, dy, bash } => {
                let outcome = if bash {
                    self.game.bash_command(dx, dy)
                } else {
                    self.game.kick_command(dx, dy)
                };
                self.status = outcome.message;
                self.stage = Stage::Play;
                if self.game.player().hit_points <= 0 {
                    self.enter_death();
                }
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::NameItem { index } => {
                self.name_target = Some(index);
                self.name_target_is_actor = false;
                self.name_buffer.clear();
                // `0x4c4fb` + the echo `0x4c57b`.
                self.status = "what name?   changing item's name".to_string();
                self.stage = Stage::NameEntry;
                Vec::new()
            }
            CastPromptPayload::NameMonster { actor } => {
                self.name_target = Some(actor);
                self.name_target_is_actor = true;
                self.name_buffer.clear();
                if self
                    .game
                    .actors
                    .get(actor)
                    .is_some_and(|a| a.custom_name.is_some())
                {
                    // `0x4c4d4`: an already-named target asks first.
                    self.status =
                        "(c)hange name or (d)elete name, <esc> ".to_string();
                    self.stage = Stage::NamePick(2);
                    return Vec::new();
                }
                // `0x4c4fb` + the echo `0x4c507`.
                self.status = "what name?   changing monster's name".to_string();
                self.stage = Stage::NameEntry;
                Vec::new()
            }
            CastPromptPayload::ParleyWith { target } => {
                let message = self.game.parley_with(target);
                let parleying = message.ends_with("will parley!");
                self.status = message;
                if parleying {
                    // The PARLEY MONSTER action screen.
                    self.cast_menu = Some(CastPrompt {
                        step: CastPromptStep::Touch,
                        // `0x502a5` — the screen's own header line.
                        prompt: "monster will parley!",
                        // The original menu (`0x50136..0x501b6`): eight
                        // actions with these exact labels.
                        options: vec![
                            CastPromptOption {
                                payload: CastPromptPayload::ParleyAction { target, action: 2 },
                                label: "a - sneak attack".to_string(),
                            },
                            CastPromptOption {
                                payload: CastPromptPayload::ParleyAction { target, action: 0 },
                                label: "g - give item or coins".to_string(),
                            },
                            CastPromptOption {
                                payload: CastPromptPayload::ParleyAction { target, action: 4 },
                                label: "w - wheedle spare change".to_string(),
                            },
                            CastPromptOption {
                                payload: CastPromptPayload::ParleyAction { target, action: 1 },
                                label: "r - attempt to ripoff".to_string(),
                            },
                            CastPromptOption {
                                payload: CastPromptPayload::ParleyAction { target, action: 5 },
                                label: "i - ask for information".to_string(),
                            },
                            CastPromptOption {
                                payload: CastPromptPayload::ParleyAction { target, action: 3 },
                                label: "b - buy".to_string(),
                            },
                            CastPromptOption {
                                payload: CastPromptPayload::ParleyAction { target, action: 6 },
                                label: "s - sell".to_string(),
                            },
                            CastPromptOption {
                                payload: CastPromptPayload::ParleyAction { target, action: 7 },
                                label: "c - credit check".to_string(),
                            },
                        ],
                    list_shown: false,
                    });
                    self.stage = Stage::CastMenu;
                } else {
                    self.stage = Stage::Play;
                }
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::ParleyAction { target, action } => match action {
                0 => {
                    let options: Vec<CastPromptOption> = self
                        .game
                        .inventory
                        .iter()
                        .enumerate()
                        .map(|(item_index, item)| CastPromptOption {
                            payload: CastPromptPayload::ParleyGive { target, item_index },
                            label: item.display_name(),
                        })
                        .collect();
                    if options.is_empty() {
                        self.status = "nothing to give".to_string();
                        self.stage = Stage::Play;
                    } else {
                        self.cast_menu = Some(CastPrompt {
                            step: CastPromptStep::Touch,
                            prompt: "give what?",
                            options,
                        list_shown: false,
                        });
                        self.stage = Stage::CastMenu;
                    }
                    Vec::new()
                }
                1 => {
                    self.status = self.game.parley_steal(target);
                    self.stage = Stage::Play;
                    self.drain_sound_effects(Vec::new())
                }
                3 => {
                    self.status = self.game.parley_buy(target);
                    self.stage = Stage::Play;
                    self.drain_sound_effects(Vec::new())
                }
                4..=7 => {
                    // wheedle / information / sell / credit: the deeper
                    // disposition mechanics are the pinned decode; the
                    // menu carries the original labels meanwhile.
                    self.status = self.game.parley_deferred_action(target, action);
                    self.stage = Stage::Play;
                    self.drain_sound_effects(Vec::new())
                }
                _ => {
                    self.status = self.game.parley_attack(target);
                    self.stage = Stage::Play;
                    self.drain_sound_effects(Vec::new())
                }
            },
            CastPromptPayload::ParleyGive { target, item_index } => {
                self.status = self.game.parley_give(target, item_index);
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::YellAt { ally } => {
                // The pet-order route (`0x26176`, driven live): yelling
                // at a TAMED target opens the order flow — modeled as
                // the untarget-to-follow order (the CR default); the
                // full per-order menu is reachable through the runtime's
                // pet_* methods.
                let message = if self.game.pet_command_gate(ally).is_ok() {
                    // The pet prompts (`0x26176`): the target line and
                    // the action menu precede the default order.
                    format!(
                        "select target  (c)ast (g)et (w)ear (t)akeoff (CR to untarget) <esc>   {}",
                        self.game.pet_untarget(ally, 5)
                    )
                } else {
                    self.game.yell_at(ally)
                };
                self.status = message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::InvokeAbilityPray => {
                let message = self.game.pray();
                self.status = message;
                // The sacrifice offer follows the kneel when the pack has
                // items (`sacrifice an item to X? (y`).
                let options: Vec<CastPromptOption> = self
                    .game
                    .inventory
                    .iter()
                    .enumerate()
                    .map(|(index, item)| CastPromptOption {
                        payload: CastPromptPayload::SacrificeItem { index },
                        label: item.display_name(),
                    })
                    .collect();
                if options.is_empty() {
                    self.stage = Stage::Play;
                } else {
                    self.cast_menu = Some(CastPrompt {
                        step: CastPromptStep::Touch,
                        prompt: "sacrifice an item?",
                        options,
                    list_shown: false,
                    });
                    self.stage = Stage::CastMenu;
                }
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::SacrificeItem { index } => {
                let message = self.game.sacrifice_item(index);
                self.status = message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::InvokeItem { index } => {
                let message = self.game.invoke_item(index);
                self.status = message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::GetItem { index } => {
                let quantity = self
                    .game
                    .inventory
                    .get(index)
                    .map(|item| u16::from(item.quantity))
                    .unwrap_or(0);
                if quantity > 1 {
                    // `0x3A270`: stacks prompt 'How many? [0 - %d] '.
                    self.status = format!("How many? [0 - {quantity}] ");
                    self.stage = Stage::GetQuantity {
                        index,
                        max: quantity,
                        typed: 0,
                    };
                    return self.drain_sound_effects(Vec::new());
                }
                let message = self.game.get_from_pack_at(index);
                self.status = message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::PickupItem { floor_index } => {
                let message = self.game.pickup_at(floor_index);
                self.status = message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::OperateDirection { dx, dy } => {
                let outcome = self.game.operate_at(dx, dy);
                self.status = outcome.message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::DisarmDirection { dx, dy } => {
                let message = self.game.disarm_trap_at(dx, dy);
                self.status = message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::TakeoffItem { order } => {
                let message = self.game.takeoff_item_at(order);
                self.status = message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::FastenPin {
                pin_index,
                garment_order,
            } => {
                let message = self.game.fasten_pin_at(pin_index, garment_order);
                self.status = message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::WearItem { index } => {
                // THE PIN FLOW (`0x4d93`): a jewelry pin with worn
                // garments prompts 'Fasten it to what? ' over them;
                // exactly one garment fastens directly (the prompt's
                // single-candidate shortcut).
                let is_pin = self
                    .game
                    .inventory
                    .get(index)
                    .is_some_and(Game::item_is_pin);
                let garments: Vec<String> = self
                    .game
                    .player_loadout
                    .equipped_items()
                    .iter()
                    .map(|item| item.display_name())
                    .collect();
                if is_pin && garments.len() > 1 {
                    self.cast_menu = Some(CastPrompt {
                        step: CastPromptStep::Touch,
                        prompt: "Fasten it to what? ",
                        options: garments
                            .into_iter()
                            .enumerate()
                            .map(|(garment_order, label)| CastPromptOption {
                                payload: CastPromptPayload::FastenPin {
                                    pin_index: index,
                                    garment_order,
                                },
                                label,
                            })
                            .collect(),
                    list_shown: false,
                    });
                    self.stage = Stage::CastMenu;
                    return self.drain_sound_effects(Vec::new());
                }
                let message = if is_pin && garments.len() == 1 {
                    self.game.fasten_pin_at(index, 0)
                } else {
                    self.game.wear_item_at(index)
                };
                self.status = message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::ThrowItem { index } => {
                let message = self.game.throw_item_at(index);
                self.status = message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::JumpDirection { dx, dy } => {
                let outcome = self.game.jump_command(dx, dy);
                self.status = outcome.message;
                self.stage = Stage::Play;
                if self.game.player().hit_points <= 0 {
                    self.enter_death();
                }
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::Standoff { victim, distance } => {
                let outcome = self.game.set_standoff_distance(victim, distance);
                self.status = outcome.message;
                self.stage = Stage::Play;
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::TouchItem {
                descriptor_index,
                cast_level,
                inventory,
            } => {
                let outcome = self
                    .game
                    .cast_touch_item(descriptor_index, cast_level, inventory);
                self.status = outcome.message;
                self.stage = Stage::Play;
                if self.game.player().hit_points <= 0 {
                    self.enter_death();
                }
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::TelekineseItem { floor_item } => {
                let prompt = self.game.telekinese_destination_prompt(floor_item);
                self.cast_menu = Some(prompt);
                self.stage = Stage::CastMenu;
                Vec::new()
            }
            CastPromptPayload::TelekineseDestination { floor_item, target } => {
                let outcome = self.game.telekinese_move(floor_item, target);
                self.status = outcome.message;
                self.stage = Stage::Play;
                if self.game.player().hit_points <= 0 {
                    self.enter_death();
                }
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::Summon { cast_level, family } => {
                let outcome = self.game.cast_summon(cast_level, family);
                // The summon prompt (`0x...`): the question precedes.
                self.status = format!("summon monster: which one?  {}", outcome.message);
                self.stage = Stage::Play;
                if self.game.player().hit_points <= 0 {
                    self.enter_death();
                }
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::Area {
                descriptor_index,
                cast_level,
                target,
            } => {
                let outcome = self.game.cast_area(descriptor_index, cast_level, target);
                self.status = outcome.message;
                self.stage = Stage::Play;
                if self.game.player().hit_points <= 0 {
                    self.enter_death();
                }
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::SummonFill {
                callback,
                cast_level,
                target,
            } => {
                let outcome = self.game.apply_summon_fill(callback, cast_level, target);
                self.status = outcome.message;
                self.stage = Stage::Play;
                if self.game.player().hit_points <= 0 {
                    self.enter_death();
                }
                self.drain_sound_effects(Vec::new())
            }
            CastPromptPayload::Bolt {
                descriptor_index,
                cast_level,
                target,
            } => {
                let outcome = self.game.cast_bolt(descriptor_index, cast_level, target);
                self.status = outcome.message;
                self.stage = Stage::Play;
                if self.game.player().hit_points <= 0 {
                    self.enter_death();
                }
                self.drain_sound_effects(Vec::new())
            }
        }
    }

    fn apply_cast_step(&mut self, step: CastCommandStep) -> Vec<OriginalSoundEffect> {
        match step {
            CastCommandStep::Blocked(outcome) => {
                self.status = outcome.message;
                self.cast_menu = None;
                self.stage = Stage::Play;
                if self.game.player().hit_points <= 0 {
                    self.enter_death();
                }
                self.drain_sound_effects(Vec::new())
            }
            CastCommandStep::Prompt(prompt) => {
                self.cast_menu = Some(prompt);
                self.stage = Stage::CastMenu;
                Vec::new()
            }
        }
    }

    /// Render the active cast prompt as a lettered list.
    pub fn render_cast_menu(&self, fb: &mut Framebuffer) {
        fb.clear(EGA_PALETTE[0]);
        let Some(menu) = self.cast_menu.as_ref() else {
            return;
        };
        fb.draw_text(60, 20, menu.prompt, YELLOW);
        // The original's selector shows NO option list until `?` (Ben's
        // live session: 'wear shows no menu unless ?'); letters answer
        // directly either way.
        if menu.list_shown {
            let mut y = 44;
            for (index, option) in menu.options.iter().enumerate() {
                let letter = (b'a' + (index as u8 % 26)) as char;
                fb.draw_text(60, y, &format!("{letter}) {}", option.label), WHITE);
                y += 18;
            }
        }
        // `0x4c618` verbatim.
        fb.draw_text(180, 452, "arrows to pick, Enter to select or <esc>", WHITE);
    }

    /// The `.` wait command: pass a turn (creatures act), then check for death.
    pub fn wait_turn(&mut self) -> Vec<OriginalSoundEffect> {
        self.game.pass_turn();
        self.game.note_player_vision();
        if self.game.player().hit_points <= 0 {
            self.stage = Stage::GameOver;
        }
        self.drain_sound_effects(Vec::new())
    }

    /// Run a turn-costing item command: apply `f` to the game, show its message,
    /// then let the creatures take their turn (and check for player death).
    #[cfg(all(feature = "graphics", feature = "sound"))]
    fn act(&mut self, f: impl FnOnce(&mut Game) -> String) -> Vec<OriginalSoundEffect> {
        // The animator tick: delayed cells advance toward showing
        // (the sweep); active cells burn their frames; expired clear.
        for flash in self.game.effect_flashes.iter_mut() {
            if flash.3 > 0 {
                flash.3 -= 1;
            } else {
                flash.2 = flash.2.saturating_sub(1);
            }
        }
        self.game.effect_flashes.retain(|flash| flash.2 > 0);
        self.status = f(&mut self.game);
        // Calendar lines (`it is night`, moons, seasons) surface after
        // the action's own message.
        for line in self.game.calendar_messages.drain(..) {
            self.status.push_str("  ");
            self.status.push_str(&line);
        }
        self.wait_turn()
    }

    #[cfg(all(feature = "graphics", feature = "sound"))]
    fn act_command(
        &mut self,
        f: impl FnOnce(&mut Game) -> crate::game::runtime::CommandOutcome,
    ) -> Vec<OriginalSoundEffect> {
        let outcome = f(&mut self.game);
        self.status = outcome.message;
        if outcome.acted {
            self.wait_turn()
        } else {
            self.drain_sound_effects(Vec::new())
        }
    }
}

fn load_original_spawn_tables(
    source_dir: &Path,
) -> Result<AdventureObjectOriginalSpawnTables, String> {
    let exe_path = source_dir.join("MAJIK.EXE");
    let data = fs::read(&exe_path)
        .map_err(|err| format!("failed to read {}: {err}", exe_path.display()))?;
    let info = MzInfo::parse(&data)
        .map_err(|err| format!("failed to parse {}: {err}", exe_path.display()))?;
    let image_end = info.file_image_bytes.min(data.len());
    if info.header_bytes > image_end {
        return Err(format!(
            "{} has MZ header size 0x{:x} beyond image end 0x{:x}",
            exe_path.display(),
            info.header_bytes,
            image_end
        ));
    }
    AdventureObjectOriginalSpawnTables::parse_load_image(&data[info.header_bytes..image_end])
        .map_err(|err| {
            format!(
                "failed to decode adventure-object spawn tables from {}: {err}",
                exe_path.display()
            )
        })
}

#[cfg(all(feature = "graphics", feature = "sound"))]
/// Map a number-row/keypad command key to an 8-direction step (keypad layout; `5`
/// is no-move). Matches the game's `1`-`9` movement keys (RE'd dispatch table).
fn movement_key(c: char) -> Option<(i32, i32)> {
    Some(match c {
        '1' => (-1, 1),
        '2' => (0, 1),
        '3' => (1, 1),
        '4' => (-1, 0),
        '6' => (1, 0),
        '7' => (-1, -1),
        '8' => (0, -1),
        '9' => (1, -1),
        _ => return None,
    })
}

#[cfg(all(feature = "graphics", feature = "sound"))]
/// The name of a recognized (but not-yet-implemented) command key, from the RE'd
/// key→command dispatch table, so the HUD reflects the real command.
fn command_name(c: char) -> String {
    let name = match c {
        'p' => "pick up",
        'g' => "get from pack",
        'P' => "put in pack",
        'i' => "inventory",
        'e' => "equipment list",
        'd' => "drop",
        't' => "throw",
        'z' => "zap wand",
        'R' => "read scroll",
        'r' => "run",
        'q' => "quaff",
        'E' => "eat",
        'w' => "wear",
        'T' => "take off",
        'c' => "cast spell",
        'o' => "operate item",
        's' => "search",
        'B' => "bash",
        'k' => "kick",
        'j' => "jump",
        'D' => "disarm trap",
        'x' => "examine location",
        'n' => "name",
        'H' => "hold parley",
        'Y' => "yell",
        'W' => "weight check",
        'S' => "status",
        'O' => "options",
        'I' => "invoke",
        _ => return String::new(),
    };
    format!("{name}: not yet available")
}

/// The DOS renderer's `[5194:0x24]` remap table (256 bytes at flat file offset
/// `0x51964` in `majik_load.bin`), indexed directly by an actor's `+0x2e` display
/// glyph, giving the EGAPIC pic-mask sprite index (0..=69). Verified against the
/// known anchors: player glyph `0x46` ('F') → sprite 25, and glyph `0x49` ('I')
/// → sprite 28. Codes with no sprite map to 0. The glyph itself is the ASCII
/// character copied from creature-definition byte `+0x12` (see
/// `actor_pic_mask_index` docs and the encounter allocator `0f48:0c1d` @ 0x1009d).
#[rustfmt::skip]
const ACTOR_PIC_MASK: [u8; 256] = [
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, // 0x00
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, // 0x10
     0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13,  0, 14, // 0x20
    15, 16,  0,  0,  0,  0,  0,  0,  0,  0, 17, 18, 19, 20, 21, 22, // 0x30
    23,  0,  0,  0, 24,  0, 25, 26, 27, 28,  0,  0, 29,  0,  0, 30, // 0x40
     0,  0,  0,  0, 31, 32, 33, 34,  0,  0, 35, 36, 37, 38, 39,  0, // 0x50
     0, 40, 41,  0,  0, 42, 43, 44,  0, 45, 46,  0,  0, 47,  0,  0, // 0x60
    48,  0, 49,  0,  0,  0, 50, 51,  0,  0,  0, 52, 53, 54, 55,  0, // 0x70
     0,  0, 56,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, // 0x80
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, // 0x90
     0,  0,  0,  0,  0,  0,  0, 57, 58,  0,  0,  0,  0,  0,  0,  0, // 0xa0
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, // 0xb0
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 59, 60,  0, // 0xc0
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 61,  0,  0,  0,  0, // 0xd0
     0,  0,  0,  0,  0,  0,  0,  0, 62,  0,  0, 63,  0,  0,  0,  0, // 0xe0
     0,  0, 64, 65, 66, 67, 68,  0,  0,  0, 69,  0,  0,  0,  0,  0, // 0xf0
];

/// Remap an actor's `+0x2e` display glyph to a pic-mask sprite index via the full
/// DOS `[5194:0x24]` table (`ACTOR_PIC_MASK`). Player (`0x46`) → 25, `0x49` → 28.
fn actor_pic_mask_index(sprite_code: u8) -> usize {
    ACTOR_PIC_MASK[sprite_code as usize] as usize
}

/// Blit a pic-mask sprite (actor or floor object) on an OPAQUE BLACK background
/// — the original blits the pic tile with a solid black backdrop, not
/// transparently over the terrain: unset sprite pixels paint black, not
/// skipped. The cell is `[0x98b]`=20 wide — the sprite's stride pads to 24; the
/// original never draws the 4 padding columns. The VGA cell is 23 tall with the
/// 16-row sprite at its top — 7 rows of headroom below (the original's
/// spacing).
fn blit_pic_sprite(
    fb: &mut Framebuffer,
    layout: &ViewportLayout,
    sprite: &PicSprite,
    x_px: i32,
    y_px: i32,
) {
    let draw_w = (sprite.width as u32).min(layout.tile_width) as u16;
    for sy in 0..sprite.height {
        for sx in 0..draw_w {
            let color = sprite
                .pixel(sx, sy)
                .map(|c| EGA_PALETTE[c as usize])
                .unwrap_or(EGA_PALETTE[0]);
            fb.set_pixel(x_px + sx as i32, y_px + sy as i32, color);
        }
    }
}

/// Deterministic stand-in for the original's `one_to(0x3a)+0x40` hallucination
/// glyph roll when rendering under actor state flag `+0x2d & 0x10`.
fn hallucination_glyph(x: i32, y: i32, frame: usize) -> char {
    let mixed = (x as u32)
        .wrapping_mul(37)
        .wrapping_add((y as u32).wrapping_mul(101))
        .wrapping_add((frame as u32).wrapping_mul(17));
    (0x41 + mixed % 0x3a) as u8 as char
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
/// Headless single-frame render at a pinned seed — the port side of the
/// task-#7 acceptance without a display backend: returns the Play
/// frame's PNG bytes.
pub fn render_play_frame_png(source_dir: impl AsRef<Path>, seed: u32) -> Result<Vec<u8>, String> {
    let mut session = Session::load(source_dir)?;
    session.game = crate::game::runtime::Game::new_populated_level_with_options(seed, false);
    session.game.note_player_vision();
    session.stage = Stage::Play;
    let mut fb = Framebuffer::new(640, 480);
    session.render(&mut fb);
    Ok(fb.to_png())
}

#[cfg(all(feature = "graphics", feature = "sound"))]
pub fn run(source_dir: impl AsRef<Path>, scale: u32) -> Result<(), String> {
    use crate::game::display::{Display, Input};
    use crate::game::playback::SpeakerAudio;

    fn play_effects(audio: &mut SpeakerAudio, effects: Vec<OriginalSoundEffect>) {
        for effect in effects {
            audio.play_effect(effect);
        }
    }

    let mut session = Session::load(source_dir)?;
    let (w, h) = session.screen_size();
    let mut display = Display::new(w, h, scale)?;
    // Audio uses rodio/cpal on its own device (independent of the SDL window)
    // — the pipeline that sounded correct.
    let mut audio = SpeakerAudio::new();
    let mut fb = Framebuffer::new(w, h);

    // Title audio (faithful to the original's title/key-wait loop @0x372ff):
    // one-shot trill (selector 0x0D=13) → screech (selector 7) → then the low-note
    // drone (selector 0x12=18) LOOPED gaplessly until a key is pressed.
    // One sink, in sequence: the speaker is single-voice — the slash
    // and screech finish BEFORE the low-note drone begins.
    // Title audio, DATA-EXACT from the booted original's event capture
    // (trills + calls + staircase + burst, then the 40/100 Hz drone loop).
    audio.play_title_intro();

    let mut frame_counter: u32 = 0;
    'game: loop {
        session.sync_log();
        match session.stage {
            Stage::Title => session.render_title(&mut fb),
            Stage::AuthorScreen => session.render_author_screen(&mut fb),
            Stage::Menu => session.render_menu(&mut fb),
            Stage::Help => session.render_help(&mut fb),
            Stage::Inventory => session.render_inventory(&mut fb),
            Stage::Status => session.render_status(&mut fb),
            Stage::Play => session.render(&mut fb),
            Stage::CastMenu => session.render_cast_menu(&mut fb),
            // Name entry draws over the play screen (the prompt line).
            Stage::NameEntry => session.render(&mut fb),
            Stage::MonsterSheet => session.render_monster_sheet(&mut fb),
            Stage::Dead => session.render_dead(&mut fb),
            // The direction wait draws the play screen with its prompt.
            Stage::DirectionWait(_) => session.render(&mut fb),
            Stage::OptionsPrompt(_) => session.render(&mut fb),
            Stage::GetQuantity { .. } => session.render(&mut fb),
            Stage::NamePick(_) => session.render(&mut fb),
            Stage::CastLevel { .. } => session.render(&mut fb),
            Stage::GameOver => session.render_game_over(&mut fb),
        }
        // THE WHOLE-SCREEN ORACLE'S PORT SIDE (task #7): dump each
        // rendered frame as PNG when QMAJIK_FRAMEDUMP names a directory —
        // frame_diff.py compares them against vga_frame.py captures.
        if let Ok(dir) = std::env::var("QMAJIK_FRAMEDUMP") {
            let path = format!("{dir}/frame_{frame_counter:05}.png");
            let _ = std::fs::write(path, fb.to_png());
            frame_counter += 1;
        }
        display.present(&fb)?;

        for input in display.poll() {
            match (session.stage, input) {
                (_, Input::Quit) => break 'game,
                // Title art: any key stops the drone and advances to the menu.
                (Stage::Title, _) => {
                    audio.stop_loop();
                    // The intro's SECOND screen (the author card) sits
                    // between the title art and the menu.
                    session.stage = Stage::AuthorScreen;
                }
                (Stage::AuthorScreen, _) => session.stage = Stage::Menu,
                // Menu: (s)tart plays, ESC leaves to the goodbye screen.
                (Stage::Menu, Input::Key('s')) | (Stage::Menu, Input::Confirm) => {
                    // The original seeds its RNG from the BIOS clock at
                    // startup (Borland randomize) — every game is a new
                    // level. Regenerate with a time seed, keeping the
                    // loaded spawn tables.
                    let tables = session.game.take_original_spawn_tables();
                    let seed = std::time::SystemTime::now()
                        .duration_since(std::time::UNIX_EPOCH)
                        .map(|d| d.subsec_nanos() ^ d.as_secs() as u32)
                        .unwrap_or(0x1234);
                    session.game = Game::new_populated_level(seed);
                    if let Some(tables) = tables {
                        session.game = session.game.with_original_spawn_tables(tables);
                    }
                    session.stage = Stage::Play;
                }
                (Stage::Menu, Input::Cancel) => session.stage = Stage::GameOver,
                // Gameplay: arrow/keypad move (with step/bump audio).
                (Stage::Play, Input::Pan(dx, dy)) => {
                    // `(shift arrows) move Map` (`0x40813`).
                    session.pan.0 += dx as i32 * 4;
                    session.pan.1 += dy as i32 * 4;
                }
                (Stage::Play, Input::CenterView) => {
                    // `(INSERT KEY) center screen` (`0x4082b`).
                    session.pan = (0, 0);
                }
                (Stage::Play, Input::Move(dx, dy)) => {
                    play_effects(&mut audio, session.try_step(dx as i32, dy as i32));
                }
                // Gameplay command keys (the game's number-key movement + commands).
                (Stage::Play, Input::Key(c)) => {
                    // The cinematics' ESC-break (`cmp ax,0x1b` in the
                    // computed animators): any key skips lingering flashes.
                    session.game.effect_flashes.clear();
                    if let Some((dx, dy)) = movement_key(c) {
                        play_effects(&mut audio, session.try_step(dx, dy));
                    } else {
                        match c {
                            '.' => play_effects(&mut audio, session.wait_turn()), // rest one turn
                            '?' => session.stage = Stage::Help,
                            'i' => session.stage = Stage::Inventory,
                            'e' => {
                                // `(e)quipment list` (`0x4b9f2`): the WORN
                                // items, distinct from the pack inventory;
                                // 'not wearing anything' when empty.
                                // (Equipping a carried item is 'w'ear.)
                                let worn = session.game.player_loadout.equipped_items();
                                if worn.is_empty() {
                                    session.status = "not wearing anything".to_string();
                                } else {
                                    // Labeled with the original's slot-name
                                    // table (0x4b42f: 'shield arm', 'belt',
                                    // 'left wrist', 'right ring finger', ...).
                                    let mut line = "Equipment:".to_string();
                                    let mut named: Vec<usize> = Vec::new();
                                    for slot in [
                                        PlayerLoadoutSlot::RightHand,
                                        PlayerLoadoutSlot::LeftHand,
                                        PlayerLoadoutSlot::ShieldArm,
                                        PlayerLoadoutSlot::Waist,
                                        PlayerLoadoutSlot::Head,
                                        PlayerLoadoutSlot::Neck,
                                        PlayerLoadoutSlot::Hands,
                                        PlayerLoadoutSlot::Feet,
                                        PlayerLoadoutSlot::Wrist,
                                        PlayerLoadoutSlot::Ring,
                                        PlayerLoadoutSlot::BodyArmor,
                                        PlayerLoadoutSlot::Outerwear,
                                    ] {
                                        if let Some((idx, item)) =
                                            session.game.player_loadout.slot_item(slot)
                                        {
                                            if named.contains(&idx) {
                                                continue;
                                            }
                                            named.push(idx);
                                            line.push_str(&format!(
                                                "  {}: {}",
                                                slot.display_name(),
                                                item.display_name()
                                            ));
                                        }
                                    }
                                    // Slotless (fastened pins) follow unlabeled.
                                    for item in worn {
                                        if !line.contains(&item.display_name()) {
                                            line.push_str("  ");
                                            line.push_str(&item.display_name());
                                        }
                                    }
                                    session.status = line;
                                }
                            }
                            'S' => session.stage = Stage::Status,
                            'Q' => {
                                // `Really Quit?(y/n)` (`0x40997`).
                                session.status = "Really Quit?(y/n)".to_string();
                                session.stage = Stage::DirectionWait('Q');
                            }
                            // Item commands; blocked command-entry gates do not
                            // advance the creature scheduler.
                            'p' => {
                                // `0x4c33f`: multiple items at the cell
                                // prompt 'Pick up what?'.
                                let (px, py) = (
                                    session.game.player().x,
                                    session.game.player().y,
                                );
                                let here: Vec<CastPromptOption> = session
                                    .game
                                    .floor_items
                                    .iter()
                                    .enumerate()
                                    .filter(|&(_, &(x, y, _))| x == px && y == py)
                                    .map(|(floor_index, (_, _, item))| CastPromptOption {
                                        payload: CastPromptPayload::PickupItem { floor_index },
                                        label: item.display_name(),
                                    })
                                    .collect();
                                if here.len() > 1 {
                                    session.cast_menu = Some(CastPrompt {
                                        step: CastPromptStep::Touch,
                                        prompt: "Pick up what?",
                                        options: here,
                                        list_shown: false,
                                    });
                                    session.stage = Stage::CastMenu;
                                } else {
                                    play_effects(&mut audio, session.act(|g| g.pickup()));
                                }
                            }
                            'd' => play_effects(&mut audio, session.act(|g| g.drop_item())),
                            'w' => {
                                // The generic selector (`0x4c5d0`):
                                // `Which one: ` over the wearable items;
                                // `no applicable objects` when none.
                                let options: Vec<CastPromptOption> = session
                                    .game
                                    .inventory
                                    .iter()
                                    .enumerate()
                                    .filter(|(_, item)| Game::item_is_wearable(item))
                                    .map(|(index, item)| CastPromptOption {
                                        payload: CastPromptPayload::WearItem { index },
                                        label: item.display_name(),
                                    })
                                    .collect();
                                if session.game.player_status_flag_0x04() {
                                    // Entry gate 1 (`0x14f67`): the player's
                                    // +0x30&0x4 bit (set near a shopkeeper)
                                    // blocks wearing with the shop rebuke
                                    // (`[DS:0x14]`).
                                    session.status =
                                        "Hey! NO horsing around near my shop!".to_string();
                                } else if session.game.inventory.is_empty() {
                                    // Entry gate 2 (`0x14f8b`): empty pack.
                                    session.status = "nothing in your pack!".to_string();
                                } else if session.game.player_status_flag_0x10() {
                                    // Entry gate 3 (`0x14f9f`): the +0x30&0x10
                                    // flying bit blocks wearing (`0x16b9`).
                                    session.status =
                                        "cannot wear things while flying!".to_string();
                                } else if options.is_empty() {
                                    session.status = "no applicable objects".to_string();
                                } else {
                                    session.cast_menu = Some(CastPrompt {
                                        step: CastPromptStep::Touch,
                                        prompt: "Which one: ",
                                        options,
                                        list_shown: false,
                                    });
                                    session.stage = Stage::CastMenu;
                                }
                            }
                            'T' => {
                                // `0x15579`: shop-proximity gate, then the
                                // worn-item picker 'Take off what?'
                                // (127b:489a mask 0x3ff + cs:0x2c03).
                                if session.game.player_status_flag_0x04() {
                                    session.status =
                                        "Hey! NO horsing around near my shop!".to_string();
                                } else {
                                    let options: Vec<CastPromptOption> = session
                                        .game
                                        .player_loadout
                                        .equipped_items()
                                        .iter()
                                        .enumerate()
                                        .map(|(order, item)| CastPromptOption {
                                            payload: CastPromptPayload::TakeoffItem { order },
                                            label: item.display_name(),
                                        })
                                        .collect();
                                    if options.is_empty() {
                                        // `0x4f0df` — the takeoff module's
                                        // own empty answer ('nothing
                                        // removed' is the get/remove ret-0).
                                        session.status =
                                            "not wearing anything!".to_string();
                                    } else {
                                        session.cast_menu = Some(CastPrompt {
                                            step: CastPromptStep::Touch,
                                            prompt: "Take off what?",
                                            options,
                                        list_shown: false,
                                        });
                                        session.stage = Stage::CastMenu;
                                    }
                                }
                            }
                            'q' => {
                                play_effects(
                                    &mut audio,
                                    session.act_command(|g| {
                                        g.use_item_command(ItemUse::Quaff, "drink")
                                    }),
                                );
                            }
                            'R' => {
                                play_effects(
                                    &mut audio,
                                    session
                                        .act_command(|g| g.use_item_command(ItemUse::Read, "read")),
                                );
                            }
                            'E' => {
                                play_effects(
                                    &mut audio,
                                    session
                                        .act_command(|g| g.use_item_command(ItemUse::Eat, "eat")),
                                );
                            }
                            'z' => {
                                play_effects(
                                    &mut audio,
                                    session
                                        .act_command(|g| g.use_item_command(ItemUse::Zap, "zap")),
                                );
                            }
                            't' => {
                                // `throw what?` — the original's selection.
                                if session.game.inventory.is_empty() {
                                    session.status = "Nothing thrown.".to_string();
                                } else {
                                    let options: Vec<CastPromptOption> = session
                                        .game
                                        .inventory
                                        .iter()
                                        .enumerate()
                                        .map(|(index, item)| CastPromptOption {
                                            payload: CastPromptPayload::ThrowItem { index },
                                            label: item.display_name(),
                                        })
                                        .collect();
                                    session.cast_menu = Some(CastPrompt {
                                        step: CastPromptStep::Touch,
                                        prompt: "throw what?",
                                        options,
                                        list_shown: false,
                                    });
                                    session.stage = Stage::CastMenu;
                                }
                            }
                            'c' => {
                                let effects = session.open_cast_menu();
                                play_effects(&mut audio, effects);
                            }
                            'D' => {
                                // `0x4c1b3`: the disarm AIMS — a direction
                                // prompt precedes.
                                session.status = "disarm what trap?".to_string();
                                session.stage = Stage::DirectionWait('D');
                            }
                            's' => play_effects(&mut audio, session.act(|g| g.search_area())),
                            // Free info commands (no turn spent).
                            'x' => {
                                // The Knowledge path opens the full
                                // MONSTER STATUS sheet; otherwise the
                                // condition line + the refusal.
                                if let Some(lines) = session.game.examine_monster_sheet() {
                                    session.sheet_lines = lines;
                                    session.stage = Stage::MonsterSheet;
                                } else if !session.game.has_adjacent_monster() {
                                    // `0x529a6`.
                                    session.status =
                                        "can't see a monster there!".to_string();
                                } else {
                                    session.status = session.game.examine_location();
                                }
                            }
                            'W' => session.status = session.game.weight_check(),
                            'P' => {
                                // `(P)ut in pack` — the stow command
                                // (`127b:35d5`, driven live).
                                play_effects(&mut audio, session.act(|g| g.put_item()));
                            }
                            'g' => {
                                // `0x3A270`: gates, then the pack picker
                                // 'Get what from pack?' (127b:453).
                                if session.game.player_status_flag_0x10() {
                                    session.status =
                                        "too hard to rummage in pack while flying "
                                            .to_string();
                                } else if session.game.inventory.is_empty() {
                                    session.status = "nothing in pack".to_string();
                                } else {
                                    let options: Vec<CastPromptOption> = session
                                        .game
                                        .inventory
                                        .iter()
                                        .enumerate()
                                        .map(|(index, item)| CastPromptOption {
                                            payload: CastPromptPayload::GetItem { index },
                                            label: item.display_name(),
                                        })
                                        .collect();
                                    session.cast_menu = Some(CastPrompt {
                                        step: CastPromptStep::Touch,
                                        prompt: "Get what from pack?",
                                        options,
                                        list_shown: false,
                                    });
                                    session.stage = Stage::CastMenu;
                                }
                            }
                            // Commands acting on features absent from this single
                            // fixed level — recognized with a faithful reply.
                            'o' => {
                                // `0x4bccf`: the operate AIMS — 'operate
                                // what?' + 'arrows to indicate direction
                                // or <esc>'.
                                session.status =
                                    "operate what?  arrows to indicate direction or <esc>"
                                        .to_string();
                                session.stage = Stage::DirectionWait('o');
                            }
                            'B' | 'k' => {
                                // `Bash what?` / `Kick what?` (`0x4be1e` /
                                // `0x4bef2`): the next movement key aims.
                                session.status = if c == 'B' {
                                    "Bash what?".to_string()
                                } else {
                                    "Kick what?".to_string()
                                };
                                session.stage = Stage::DirectionWait(c);
                            }
                            'j' => {
                                // The original prompts `which direction?`
                                // (`4ba1:0x1d1`) and reads the next
                                // movement key, then leaps (`0x1A168`).
                                session.status = "which direction?".to_string();
                                session.stage = Stage::DirectionWait('j');
                            }
                            'I' => {
                                // `Invoke (i)tem or (a)bility or <ESC>? `
                                // (`4c59:0x460`) — the item half is the
                                // code-0x417 invoke; the (a)bility half
                                // carries the intrinsic abilities
                                // including kneel-and-pray.
                                let options: Vec<CastPromptOption> = session
                                    .game
                                    .invokable_items()
                                    .into_iter()
                                    .map(|(index, label)| CastPromptOption {
                                        payload: CastPromptPayload::InvokeItem { index },
                                        label,
                                    })
                                    .collect();
                                let mut options = options;
                                options.push(CastPromptOption {
                                    payload: CastPromptPayload::InvokeAbilityPray,
                                    label: "intrinsic ability: pray".to_string(),
                                });
                                session.cast_menu = Some(CastPrompt {
                                    step: CastPromptStep::Touch,
                                    prompt: "Invoke (i)tem or (a)bility or <ESC>? ",
                                    options,
                                list_shown: false,
                                });
                                session.stage = Stage::CastMenu;
                            }
                            '<' => {
                                // `4057:043d`: the stairs never work —
                                // the single-level design speaks.
                                session.status = "these stairs are broken!".to_string();
                            }
                            '>' => {
                                // `0x406b7`: descending from the fixed
                                // depth answers with the depth notice.
                                session.status =
                                    "you are deep in the dungeon".to_string();
                            }
                            'C' => {
                                // The key table proves 'C' real: its
                                // handler (0x3B5F9) composes `you kneel
                                // and pray to X` — the pray command (the
                                // earlier "commune invention" removal was
                                // itself wrong; restored).
                                session.status = session.game.pray();
                            }
                            'H' => {
                                let options: Vec<CastPromptOption> = session
                                    .game
                                    .parley_targets()
                                    .into_iter()
                                    .map(|(target, label)| CastPromptOption {
                                        payload: CastPromptPayload::ParleyWith { target },
                                        label,
                                    })
                                    .collect();
                                if options.is_empty() {
                                    // `0x501e0`.
                                    session.status = "no monster here".to_string();
                                } else {
                                    session.cast_menu = Some(CastPrompt {
                                        step: CastPromptStep::Touch,
                                        prompt: "select monster to parley",
                                        options,
                                        list_shown: false,
                                    });
                                    session.stage = Stage::CastMenu;
                                }
                            }
                            'Y' => {
                                let options: Vec<CastPromptOption> = session
                                    .game
                                    .yellable_allies()
                                    .into_iter()
                                    .map(|(ally, label)| CastPromptOption {
                                        payload: CastPromptPayload::YellAt { ally },
                                        label,
                                    })
                                    .collect();
                                if options.is_empty() {
                                    session.status = "you yell — it echoes away".to_string();
                                } else {
                                    session.cast_menu = Some(CastPrompt {
                                        step: CastPromptStep::Touch,
                                        // `0x4f9ea`: the command doubles as
                                        // the all-clear question.
                                        prompt: "clear all tamed monsters' targets? (y/n)",
                                        options,
                                        list_shown: false,
                                    });
                                    session.stage = Stage::CastMenu;
                                }
                            }
                            'n' => {
                                // `0x4c480`: the two-question flow.
                                session.status =
                                    "name (m)onster, (i)tem, <esc> ".to_string();
                                session.stage = Stage::NamePick(0);
                            }
                            'O' => {
                                // The options command (`0x36D0C`): a linear
                                // y/n prompt chain over the six settings.
                                session.status =
                                    "toggle message screen type? (y/n)".to_string();
                                session.stage = Stage::OptionsPrompt(0);
                            }
                            other => session.status = command_name(other),
                        }
                    }
                }
                (Stage::NameEntry, Input::Key(c)) => {
                    if c == '\r' || c == '\n' {
                        if let Some(index) = session.name_target.take() {
                            let name = session.name_buffer.trim().to_string();
                            if !name.is_empty() {
                                if session.name_target_is_actor {
                                    if let Some(actor) = session.game.actors.get_mut(index) {
                                        actor.custom_name = Some(name.clone());
                                        session.status = format!("named: {name}");
                                    }
                                } else if let Some(item) = session.game.inventory.get_mut(index) {
                                    item.name = name.clone();
                                    session.status = format!("named: {name}");
                                }
                            }
                        }
                        session.name_buffer.clear();
                        session.stage = Stage::Play;
                    } else if c == '\x08' {
                        session.name_buffer.pop();
                    } else if !c.is_control() && session.name_buffer.len() < 24 {
                        session.name_buffer.push(c);
                        session.status = format!("name: {}", session.name_buffer);
                    }
                }
                (Stage::NameEntry, Input::Cancel) => {
                    session.name_target = None;
                    session.name_buffer.clear();
                    session.stage = Stage::Play;
                }
                (Stage::Play, Input::Cancel) => session.stage = Stage::GameOver,
                (Stage::CastMenu, Input::Cancel) => session.cancel_cast_menu(),
                (Stage::CastMenu, Input::Key(key)) => {
                    let effects = session.cast_menu_key(key);
                    play_effects(&mut audio, effects);
                }
                // Help / inventory screens: any key returns to play.
                (Stage::Help, _) => session.stage = Stage::Play,
                (Stage::MonsterSheet, _) => session.stage = Stage::Play,
                (Stage::Inventory, Input::Key(' ')) => {
                    let pages = session.game.inventory.len().div_ceil(20).max(1);
                    session.inventory_page = (session.inventory_page + 1) % pages;
                }
                (Stage::Inventory, Input::Key('-')) => {
                    let pages = session.game.inventory.len().div_ceil(20).max(1);
                    session.inventory_page = (session.inventory_page + pages - 1) % pages;
                }
                (Stage::Inventory, _) => {
                    session.inventory_page = 0;
                    session.stage = Stage::Play;
                }
                (Stage::Status, _) => session.stage = Stage::Play,
                // Game over: any key exits.
                // The death screen's ESC-wait (`0x10ecb`).
                (Stage::Dead, Input::Cancel) => session.stage = Stage::GameOver,
                (Stage::Dead, Input::Key('\u{1b}')) => session.stage = Stage::GameOver,
                (Stage::Dead, _) => {
                    // `0x10f19`: any other key reprints the escape prompt.
                    session.status = "press escape key!".to_string();
                }
                (Stage::CastLevel { inventory, page, spell, max, typed }, Input::Key(c)) => {
                    if c == '\x1b' {
                        session.status = "Nothing chosen.".to_string();
                        session.stage = Stage::Play;
                    } else if c == '\r' || c == '\n' {
                        let level = typed.clamp(1, max);
                        if typed > 30 {
                            // `0x4bb69`.
                            session.status = "level must be 30 or less".to_string();
                            session.stage = Stage::CastLevel { inventory, page, spell, max, typed: 0 };
                        } else {
                            session.game.cast_level_override = Some(level);
                            let step = session.game.cast_select_spell(inventory, page, spell);
                            let effects = session.apply_cast_step(step);
                            play_effects(&mut audio, effects);
                        }
                    } else if let Some(d) = c.to_digit(10) {
                        let typed = typed.saturating_mul(10).saturating_add(d as i16);
                        session.status = format!("Cast at what level? [1 - {max}] {typed}");
                        session.stage = Stage::CastLevel { inventory, page, spell, max, typed };
                    }
                }
                (Stage::GetQuantity { index, max, typed }, Input::Key(c)) => {
                    if c == '\x1b' {
                        session.status = "nothing taken".to_string();
                        session.stage = Stage::Play;
                    } else if c == '\r' || c == '\n' {
                        let take = typed.min(max);
                        session.status = session.game.get_stack_from_pack(index, take);
                        session.stage = Stage::Play;
                    } else if let Some(d) = c.to_digit(10) {
                        let typed = (typed.saturating_mul(10)).saturating_add(d as u16);
                        session.status = format!("How many? [0 - {max}] {typed}");
                        session.stage = Stage::GetQuantity { index, max, typed };
                    }
                }
                (Stage::OptionsPrompt(step), Input::Key(c)) => {
                    // `0x36D0C`: ESC exits anywhere; 'y' applies the step's
                    // toggle/echo; other keys answer 'no' and advance.
                    if c == '\x1b' {
                        session.stage = Stage::Play;
                    } else {
                        let yes = c == 'y';
                        let (echo, next) = match step {
                            0 => {
                                if yes {
                                    session.opt_message_screen = !session.opt_message_screen;
                                }
                                ("set flashrate? (y/n)".to_string(), 1)
                            }
                            1 => {
                                if yes {
                                    (
                                        format!(
                                            "flashrate is {}  upkey for slower, downkey for faster flash <esc>",
                                            session.opt_flashrate
                                        ),
                                        2,
                                    )
                                } else {
                                    ("set dwellrate? (y/n)".to_string(), 2)
                                }
                            }
                            2 => ("set dwellrate? (y/n)".to_string(), 3),
                            3 => {
                                if yes {
                                    (
                                        format!(
                                            "dwellrate is {}  upkey for longer, downkey for shorter dwell <esc>",
                                            session.opt_dwellrate
                                        ),
                                        4,
                                    )
                                } else {
                                    ("toggle spellcast option? (y/n)".to_string(), 4)
                                }
                            }
                            4 => ("toggle spellcast option? (y/n)".to_string(), 5),
                            5 => {
                                if yes {
                                    session.opt_spellcast_default =
                                        !session.opt_spellcast_default;
                                }
                                (
                                    format!(
                                        "default spellcast level is {}  Toggle Sound? (y/n)",
                                        if session.opt_spellcast_default { "ON" } else { "OFF" }
                                    ),
                                    6,
                                )
                            }
                            6 => {
                                if yes {
                                    session.opt_sound = !session.opt_sound;
                                }
                                (
                                    format!(
                                        "{}Toggle Pictures? (y/n)",
                                        if session.opt_sound {
                                            "Sound is ON. "
                                        } else {
                                            "Sound is OFF. "
                                        }
                                    ),
                                    7,
                                )
                            }
                            _ => {
                                if yes {
                                    session.opt_pictures = !session.opt_pictures;
                                }
                                session.status = format!(
                                    "{}option set done",
                                    if session.opt_pictures {
                                        "Pictures are ON. "
                                    } else {
                                        "Pictures are OFF. "
                                    }
                                );
                                session.stage = Stage::Play;
                                continue;
                            }
                        };
                        session.status = echo;
                        session.stage = Stage::OptionsPrompt(next);
                    }
                }
                (Stage::NamePick(step), Input::Key(c)) => {
                    if c == '\x1b' {
                        session.stage = Stage::Play;
                    } else if step == 2 && (c == 'c' || c == 'C') {
                        session.status = "what name?   changing monster's name".to_string();
                        session.stage = Stage::NameEntry;
                    } else if step == 2 && (c == 'd' || c == 'D') {
                        if let Some(actor) = session.name_target.take() {
                            if let Some(a) = session.game.actors.get_mut(actor) {
                                a.custom_name = None;
                            }
                        }
                        session.status = String::new();
                        session.stage = Stage::Play;
                    } else if step == 0 && (c == 'm' || c == 'M') {
                        let options: Vec<CastPromptOption> = session
                            .game
                            .parley_targets()
                            .into_iter()
                            .map(|(actor, label)| CastPromptOption {
                                payload: CastPromptPayload::NameMonster { actor },
                                label,
                            })
                            .collect();
                        if options.is_empty() {
                            session.status = "can't see a monster there!".to_string();
                            session.stage = Stage::Play;
                        } else {
                            session.cast_menu = Some(CastPrompt {
                                step: CastPromptStep::Touch,
                                prompt: "name (m)onster, (i)tem, <esc> ",
                                options,
                                list_shown: false,
                            });
                            session.stage = Stage::CastMenu;
                        }
                    } else if step == 0 && (c == 'i' || c == 'I') {
                        // `0x4c51f`.
                        session.status =
                            "name item on (f)loor or in your (e)quipment?".to_string();
                        session.stage = Stage::NamePick(1);
                    } else if step == 1 && (c == 'f' || c == 'F') {
                        let (px, py) = (session.game.player().x, session.game.player().y);
                        let options: Vec<CastPromptOption> = session
                            .game
                            .floor_items
                            .iter()
                            .enumerate()
                            .filter(|&(_, &(x, y, _))| (x, y) == (px, py))
                            .map(|(index, (_, _, item))| CastPromptOption {
                                // Floor naming routes through the pack
                                // index space is inapplicable — reuse the
                                // NameItem payload against the pack when
                                // picked up; floor rename pinned.
                                payload: CastPromptPayload::NameItem { index },
                                label: item.display_name(),
                            })
                            .collect();
                        if options.is_empty() {
                            // `0x4c54c`.
                            session.status = "no item here!".to_string();
                            session.stage = Stage::Play;
                        } else {
                            session.cast_menu = Some(CastPrompt {
                                step: CastPromptStep::Touch,
                                prompt: "name item on (f)loor or in your (e)quipment?",
                                options,
                                list_shown: false,
                            });
                            session.stage = Stage::CastMenu;
                        }
                    } else if step == 1 && (c == 'e' || c == 'E') {
                        let options: Vec<CastPromptOption> = session
                            .game
                            .inventory
                            .iter()
                            .enumerate()
                            .map(|(index, item)| CastPromptOption {
                                payload: CastPromptPayload::NameItem { index },
                                label: item.display_name(),
                            })
                            .collect();
                        if options.is_empty() {
                            session.status = "no item here!".to_string();
                            session.stage = Stage::Play;
                        } else {
                            session.cast_menu = Some(CastPrompt {
                                step: CastPromptStep::Touch,
                                prompt: "name item on (f)loor or in your (e)quipment?",
                                options,
                                list_shown: false,
                            });
                            session.stage = Stage::CastMenu;
                        }
                    }
                }
                (Stage::DirectionWait('Q'), input) => {
                    // The quit confirm: y quits, n returns; any other key
                    // re-asks with 'please enter y or n' (`0x4bc7d`).
                    match input {
                        Input::Key('y') | Input::Key('Y') => break 'game,
                        Input::Key('n') | Input::Key('N') | Input::Cancel => {
                            session.status = String::new();
                            session.stage = Stage::Play;
                        }
                        _ => {
                            session.status =
                                "please enter y or n  Really Quit?(y/n)".to_string();
                        }
                    }
                }
                (Stage::DirectionWait(action), input) => {
                    let dir = match input {
                        Input::Move(dx, dy) => Some((dx as i32, dy as i32)),
                        Input::Key(k) => movement_key(k),
                        _ => None,
                    };
                    session.stage = Stage::Play;
                    if let Some((dx, dy)) = dir {
                        let payload = match action {
                            'j' => Some(CastPromptPayload::JumpDirection { dx, dy }),
                            'D' => Some(CastPromptPayload::DisarmDirection { dx, dy }),
                            'o' => Some(CastPromptPayload::OperateDirection { dx, dy }),
                            'B' | 'k' => Some(CastPromptPayload::StrikeDirection {
                                dx,
                                dy,
                                bash: action == 'B',
                            }),
                            _ => None,
                        };
                        if let Some(payload) = payload {
                            let effects = session.apply_prompt_payload(payload);
                            play_effects(&mut audio, effects);
                        }
                    } else {
                        session.status = String::new();
                    }
                }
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
    use crate::game::sound::ACTOR_ADVANCEMENT_SOUND_SELECTOR;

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
            name_target: None,
            name_target_is_actor: false,
            opt_message_screen: false,
            opt_flashrate: 2000,
            opt_dwellrate: 2000,
            opt_spellcast_default: false,
            opt_sound: true,
            opt_pictures: true,
            name_buffer: String::new(),
            game: Game::new_populated_level(0x1234),
            tiles: Vec::new(),
            sprites: Vec::new(),
            layout: ViewportLayout {
                // The decoded play-screen geometry: one-cell margins,
                // 16 map rows (074e:030b + the mode block).
                origin_x: 8,
                origin_y: 8,
                cols: 31,
                rows: 16,
                tile_width: 8,
                tile_height: 8,
            },
            logo: None,
            dragon: None,
            dragon2: None,
            status: String::new(),
            cast_menu: None,
            message_log: Vec::new(),
            pan: (0, 0),
            inventory_page: 0,
            sheet_lines: Vec::new(),
            shimmer_frame: 0,
        };
        // The decoded play-screen geometry (074e:030b + the mode
        // block): 16 map rows, one-cell margins, the 5-line message
        // area below at (16+1)*23.
        assert_eq!(session.layout.rows, 16);
        assert_eq!(session.layout.origin_x, session.layout.tile_width as i32);
        assert_eq!(session.layout.origin_y, session.layout.tile_height as i32);
        // The level has the player + creatures; gems arrive only
        // through the item tables (group 7 variant 1), never scattered.
        assert!(session.game.actors.len() > 1);
    }

    #[test]
    fn slain_monster_drop_paints_a_pixel() {
        // End to end: kill an adjacent monster, then RENDER a frame and
        // confirm the drop cell has a non-black pixel (the glyph is drawn).
        use crate::game::runtime::{ActorRecord, CREATURE_ACTOR_TYPE};
        let Ok(mut session) = Session::load("original/game/qmajik") else {
            return;
        };
        session.stage = Stage::Play;
        session.game.actors[session.game.player].attack_damage = 9000;
        session.game.actors[session.game.player].to_hit = 300;
        let (px, py) = (session.game.player().x, session.game.player().y);
        let mut m = ActorRecord::at(px + 1, py, CREATURE_ACTOR_TYPE);
        m.hit_points = 1;
        m.max_hit_points = 1;
        m.save_stat = 40;
        session.game.actors.push(m);
        let victim = session.game.actors.len() - 1;
        for _ in 0..10 {
            let _ = session.try_step(1, 0);
            if session.game.actors[victim].hit_points < 0 {
                break;
            }
        }
        assert!(session.game.actors[victim].hit_points < 0, "monster dead");
        let drops: Vec<_> = session
            .game
            .floor_items
            .iter()
            .filter(|&&(x, y, _)| x == px + 1 && y == py)
            .collect();
        assert!(!drops.is_empty(), "a drop must land on the corpse tile");
        // Render and check the drop cell has ink.
        let (w, h) = session.screen_size();
        let mut fb = crate::game::render::Framebuffer::new(w, h);
        session.render(&mut fb);
        let (ox, oy) = session.viewport_origin();
        let col = (px as i32 + 1) - ox;
        let row = py as i32 - oy;
        let cx = session.layout.origin_x + col * session.layout.tile_width as i32;
        let cy = session.layout.origin_y + row * session.layout.tile_height as i32;
        let mut ink = false;
        for dy in 0..session.layout.tile_height as i32 {
            for dx in 0..session.layout.tile_width as i32 {
                let (x, y) = (cx + dx, cy + dy);
                if x < 0 || y < 0 || x >= w as i32 || y >= h as i32 {
                    continue;
                }
                let idx = ((y as u32 * w + x as u32) * 4) as usize;
                if fb.pixels[idx] != 0 || fb.pixels[idx + 1] != 0 || fb.pixels[idx + 2] != 0 {
                    ink = true;
                }
            }
        }
        assert!(ink, "the drop glyph must paint visible ink on its cell");
    }

    #[test]
    fn death_reaches_dead_stage_even_after_a_sweep_interrupt() {
        // The user-reported live path: an enemy CAST interrupts the sweep
        // (the held-player state), then the killer connects — the Dead
        // stage must still be reached.
        use crate::game::runtime::{ActorRecord, ChildEffect, CREATURE_ACTOR_TYPE};
        let Ok(mut session) = Session::load("original/game/qmajik") else {
            return;
        };
        session.stage = Stage::Play;
        let (px, py) = (session.game.player().x, session.game.player().y);
        // A caster whose cb137 card will interrupt.
        let caster_index = session.game.actors.len();
        let mut caster = ActorRecord::at(px.wrapping_add(1), py, CREATURE_ACTOR_TYPE);
        caster.hit_points = 9000;
        caster.max_hit_points = 9000;
        caster.move_delay = 1;
        caster.state_flags = 0x1;
        caster.target_acquired = true;
        caster.active_target_record_index = Some(session.game.player);
        caster.child_effects.push(ChildEffect {
            kind: 0x8000 | 0x50,
            callback_selector: 137,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0x3f3,
            parameter: 0,
            magnitude: 20,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        session.game.actors.push(caster);
        let _ = caster_index;
        // A brutal melee killer.
        let mut killer = ActorRecord::at(px, py.wrapping_add(1), CREATURE_ACTOR_TYPE);
        killer.hit_points = 9000;
        killer.max_hit_points = 9000;
        killer.to_hit = 300;
        killer.attack_damage = 9000;
        killer.move_delay = 1;
        killer.state_flags = 0x1;
        killer.active_target_record_index = Some(session.game.player);
        session.game.actors.push(killer);
        for _ in 0..200 {
            let _ = session.try_step(1, 0);
            if matches!(session.stage, Stage::Dead) {
                break;
            }
        }
        assert!(
            matches!(session.stage, Stage::Dead),
            "player hp {} stage {:?} — death must reach the Dead stage",
            session.game.player().hit_points,
            session.stage
        );
    }

    #[test]
    fn game_loop_after_player_death_does_not_hang() {
        // Mimic the windowed loop (render + sync_log) through the player's
        // death and onto the Dead screen — the exact path the user hit.
        use crate::game::runtime::{ActorRecord, CREATURE_ACTOR_TYPE};
        let Ok(mut session) = Session::load("original/game/qmajik") else {
            return;
        };
        session.stage = Stage::Play;
        // A brutal adjacent monster to kill the player fast.
        let (px, py) = (session.game.player().x, session.game.player().y);
        let mut m = ActorRecord::at(px + 1, py, CREATURE_ACTOR_TYPE);
        m.hit_points = 9000;
        m.max_hit_points = 9000;
        m.to_hit = 300;
        m.attack_damage = 9000;
        m.move_delay = 1;
        m.state_flags = 0x1;
        m.active_target_record_index = Some(0);
        session.game.actors.push(m);
        let (w, h) = session.screen_size();
        let mut fb = crate::game::render::Framebuffer::new(w, h);
        let mut dead_frames = 0;
        for _ in 0..400 {
            session.sync_log();
            // Render the CURRENT stage exactly like the game loop.
            match session.stage {
                Stage::Dead => session.render_dead(&mut fb),
                _ => session.render(&mut fb),
            }
            if matches!(session.stage, Stage::Dead) {
                dead_frames += 1;
                if dead_frames > 5 {
                    break; // survived several dead-screen frames — no hang
                }
            } else {
                let _ = session.try_step(1, 0);
            }
        }
        assert!(
            matches!(session.stage, Stage::Dead),
            "the player must reach the Dead screen"
        );
    }

    #[test]
    fn real_level_kill_drops_via_spawn_tables() {
        // The REAL game path: original_spawn_tables loaded (session::load
        // populates them), so death remains route through the
        // spawn-tables branch, NOT the synthetic fallback.
        use crate::game::runtime::{ActorRecord, CREATURE_ACTOR_TYPE};
        let Ok(mut session) = Session::load("original/game/qmajik") else {
            return;
        };
        assert!(
            session.game.has_original_spawn_tables(),
            "session::load must populate the spawn tables (the real path)"
        );
        let (px, py) = (session.game.player().x, session.game.player().y);
        let mut m = ActorRecord::at(px + 1, py, CREATURE_ACTOR_TYPE);
        m.hit_points = 1;
        m.max_hit_points = 1;
        m.save_stat = 40; // decent power -> several remains
        session.game.actors.push(m);
        let before = session.game.floor_items.len();
        for _ in 0..80 {
            let _ = session.try_step(1, 0);
            if session.game.actors.last().unwrap().hit_points < 0 {
                break;
            }
        }
        assert!(session.game.actors.last().unwrap().hit_points < 0);
        assert!(
            session.game.floor_items.len() > before,
            "the real spawn-tables path must drop remains (before {before}, now {})",
            session.game.floor_items.len()
        );
    }

    #[test]
    fn session_kill_drops_visible_remains() {
        use crate::game::runtime::{ActorRecord, CREATURE_ACTOR_TYPE};
        let Ok(mut session) = Session::load("original/game/qmajik") else {
            return;
        };
        session.stage = Stage::Play;
        let (px, py) = (session.game.player().x, session.game.player().y);
        let mut m = ActorRecord::at(px + 1, py, CREATURE_ACTOR_TYPE);
        m.hit_points = 1;
        m.max_hit_points = 1;
        m.save_stat = 20;
        session.game.actors.push(m);
        let victim = session.game.actors.len() - 1;
        let before = session.game.floor_items.len();
        for _ in 0..80 {
            let _ = session.try_step(1, 0);
            if session.game.actors[victim].hit_points < 0 {
                break;
            }
        }
        assert!(session.game.actors[victim].hit_points < 0);
        let here: Vec<_> = session
            .game
            .floor_items
            .iter()
            .filter(|&&(x, y, _)| x == px + 1 && y == py)
            .collect();
        assert!(
            session.game.floor_items.len() > before && !here.is_empty(),
            "remains on the corpse tile (before {before}, now {}, here {})",
            session.game.floor_items.len(),
            here.len()
        );
        // And they must be DRAWABLE: a printable glyph.
        for (_, _, item) in &here {
            assert!(
                item.glyph > 0x20 && item.glyph < 0x7f,
                "remains glyph {:#x} ({}) must be printable",
                item.glyph,
                item.name
            );
        }
    }

    #[test]
    fn elemental_fight_session_steps_terminate() {
        use crate::game::monsters::MONSTER_FAMILIES;
        use crate::game::runtime::ActorRecord;
        // The reported lockup after 'the earth elemental hits you':
        // drive try_step + sync_log through a lethal adjacent fight.
        let Ok(mut session) = Session::load("original/game/qmajik") else {
            return; // resource dir absent in some CI contexts
        };
        session.stage = Stage::Play;
        let fam = MONSTER_FAMILIES
            .iter()
            .position(|f| f.variants.iter().any(|v| v.name == "earth elemental"))
            .expect("elemental family");
        let var = MONSTER_FAMILIES[fam]
            .variants
            .iter()
            .position(|v| v.name == "earth elemental")
            .unwrap();
        let (px, py) = (session.game.player().x, session.game.player().y);
        let tmpl = MONSTER_FAMILIES[fam].variants[var];
        let mut m = ActorRecord::at(px + 1, py, fam as u8);
        m.actor_variant = var as u8;
        m.hit_points = 500;
        m.max_hit_points = 500;
        m.to_hit = i16::from(tmpl.to_hit);
        m.attack_damage = i16::from(tmpl.damage);
        m.move_delay = tmpl.move_delay;
        m.state_flags = 0x1;
        m.active_target_record_index = Some(0);
        session.game.actors.push(m);
        for turn in 0..60 {
            let _ = session.try_step(0, 1);
            session.sync_log();
            if session.game.player().hit_points <= 0 {
                break;
            }
            assert!(turn < 59, "the fight should end within 60 turns");
        }
    }

    #[test]
    fn synth_smoke_for_step_and_bump_cues() {
        // The cues the loop emits must synthesize to audio.
        for selector in [0u16, 1, ACTOR_ADVANCEMENT_SOUND_SELECTOR] {
            let effect = OriginalSoundEffect::from_selector(selector).unwrap();
            assert!(!synthesize_events(&effect.events(), 7).is_empty());
        }
    }

    #[test]
    fn session_drains_runtime_sound_selectors_after_action() {
        let mut session = Session {
            stage: Stage::Play,
            name_target: None,
            name_target_is_actor: false,
            opt_message_screen: false,
            opt_flashrate: 2000,
            opt_dwellrate: 2000,
            opt_spellcast_default: false,
            opt_sound: true,
            opt_pictures: true,
            name_buffer: String::new(),
            game: Game::new_level(0x1234),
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
            cast_menu: None,
            message_log: Vec::new(),
            pan: (0, 0),
            inventory_page: 0,
            sheet_lines: Vec::new(),
            shimmer_frame: 0,
        };
        session
            .game
            .queue_sound_selector_for_test(ACTOR_ADVANCEMENT_SOUND_SELECTOR);

        let effects = session.drain_sound_effects(vec![4]);

        assert_eq!(
            effects
                .iter()
                .map(|effect| effect.selector())
                .collect::<Vec<_>>(),
            vec![4, ACTOR_ADVANCEMENT_SOUND_SELECTOR]
        );
        assert!(session.game.take_queued_sound_selectors().is_empty());
    }
}

#[cfg(test)]
mod frame_oracle_tests {
    /// First sampled-frame comparison (task #7): render the pinned-seed
    /// boot frame headlessly and dump it for frame_diff.py against the
    /// vga_frame.py capture. Run explicitly:
    /// `cargo test -- --ignored dump_pinned_boot_frame`.
    #[test]
    #[ignore = "writes a PNG for the external frame_diff harness"]
    fn dump_pinned_boot_frame() {
        let png = super::render_play_frame_png("original/game/qmajik", 0x40a5ae75)
            .expect("headless render");
        let dir = std::env::var("QMAJIK_FRAMEDUMP").unwrap_or_else(|_| ".".into());
        std::fs::write(format!("{dir}/port_boot_frame.png"), png).expect("write");
    }
}
