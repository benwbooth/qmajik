//! Composition of the translated game units with the native SDL backend.
//!
//! Gameplay remains in the file-for-file modules beside this one. This type
//! owns the former translation-unit globals and routes every recovered
//! cross-unit call to its semantic Rust implementation.

pub(crate) mod dispatch;

use std::path::PathBuf;
use std::time::{SystemTime, UNIX_EPOCH};

use crate::actorsys::{self, ActorGameServices};
use crate::cellrm::{ActorDisplayStyle, CellGameServices, RenderedGlyph};
use crate::commands::{CommandGameServices, CommandState};
use crate::deitysys::{DeityGameServices, DeityState};
use crate::display::{self, DisplayBackend, DisplayState, PixelPoint};
use crate::effacts::{EffectActionGameServices, EffectActionState};
use crate::fightall::FightGameServices;
use crate::gameinit::{
    self, EffectContext, GameInitServices, GameInitState, PlayerCommand, ViewportCell,
};
use crate::itemall::ItemGameServices;
use crate::itemcmd::{self, ItemCommandGameServices, ItemCommandState, ObjectMenuPageEntry};
use crate::mapall::{MapGameServices, MapState};
use crate::menuall::{self, MenuGameServices, MenuTarget, RenderedMenuEntry};
use crate::model::{
    Actor, Direction, EffectRecord, EffectTag, EventCallback, EventRecord, GameInt, GameState,
    GameWord, Id, Item, Position,
};
use crate::navall::{NavigationEffectTarget, NavigationGameServices};
use crate::parley::ParleyGameServices;
use crate::platform::{KeyCode, KeyInput, MessageSink, RandomSource, SoundEffect, SoundSink};
use crate::poolmem::{allocate_pool_record, free_record_chain, PoolGameServices, PoolState};
use crate::statall::{self, StatGameServices, StatState};
use crate::statview::{MonsterStatusScreen, StatViewGameServices};
use crate::typeall::ActionTarget;
use crate::worldsys::{self, WorldGameServices};

use crate::backend::NativeBackend;
use dispatch::DefinitionHandler;

/// The one native process state. The allocator handles embedded in the
/// translated unit states are linked to the same canonical allocator before
/// gameplay starts, mirroring the DOS executable's single set of pool globals.
pub struct NativeRuntime {
    /// Native framebuffer, input queue, files, timing, and sound backend.
    pub backend: NativeBackend,
    /// Persistent state formerly owned by the display translation unit.
    pub display: DisplayState,
    /// Persistent state formerly owned by the effect-action translation unit.
    pub effects: EffectActionState,
    /// Persistent top-level command state.
    pub command: CommandState,
    /// Persistent item-selection and targeting state.
    pub item_command: ItemCommandState,
    /// Deity favour and calendar-system state.
    pub deities: DeityState,
    /// Persistent condition/effect-maintenance state.
    pub stat: StatState,
    game_init: GameInitState,
}

impl NativeRuntime {
    /// Construct the runtime with an optional external resource override.
    ///
    /// With no override, all read-only game data comes from bytes embedded in
    /// the executable. The override exists for resource-format development.
    pub fn new(resource_override: Option<PathBuf>) -> Result<Self, String> {
        Ok(Self {
            backend: NativeBackend::new(resource_override)?,
            display: DisplayState::default(),
            effects: EffectActionState::default(),
            command: CommandState::default(),
            item_command: ItemCommandState::default(),
            deities: DeityState::default(),
            stat: StatState::default(),
            game_init: GameInitState::default(),
        })
    }

    /// Point every translated unit state at the canonical recovered record
    /// allocator after a game-state replacement.
    pub fn link_allocator(&mut self, state: &GameInitState) {
        self.game_init = state.clone();
        let allocator = state.map.stat.fight.item.command.pool.clone();
        self.effects.pool = allocator.clone();
        self.command.pool = allocator.clone();
        self.stat.fight.item.command.pool = allocator;
    }

    /// Seed gameplay randomness from `QMAJIK_RANDOM_SEED` or the low 16 bits
    /// of Unix time, matching Turbo C's `unsigned short` `srand` boundary.
    pub fn seed_random_from_system_clock(&mut self) {
        let seed = std::env::var("QMAJIK_RANDOM_SEED")
            .ok()
            .and_then(|value| value.parse::<u16>().ok())
            .unwrap_or_else(|| {
                SystemTime::now()
                    .duration_since(UNIX_EPOCH)
                    .unwrap_or_default()
                    .as_secs() as u16
            });
        // Turbo C declares `srand` with an unsigned-short seed.  Keep that
        // truncation even though the native LCG itself uses a 32-bit state.
        self.backend.seed_random(u32::from(seed));
    }

    fn trace_runtime_marker(marker: &str) {
        if std::env::var_os("QMAJIK_RUNTIME_TRACE").is_some() {
            eprintln!("QMAJIK_RUNTIME {marker}");
        }
    }

    fn allocator(&self) -> PoolState {
        self.command.pool.clone()
    }

    // A translated routine commonly needs both its former translation-unit
    // globals and `&mut NativeRuntime` as the implementation of its service
    // traits. Rust cannot lend a field and its owner mutably at the same time,
    // so these helpers move the unit state out temporarily, invoke the
    // routine, and restore it afterward. Replacement states retain a clone of
    // the canonical pool handle: even a nested cross-unit call must continue
    // allocating from the DOS program's one shared record pool.
    fn with_command_state<T>(
        &mut self,
        action: impl FnOnce(&mut CommandState, &mut Self) -> T,
    ) -> T {
        let allocator = self.command.pool.clone();
        let mut state = std::mem::replace(
            &mut self.command,
            CommandState {
                pool: allocator,
                ..CommandState::default()
            },
        );
        let result = action(&mut state, self);
        self.command = state;
        result
    }

    fn with_effect_state<T>(
        &mut self,
        action: impl FnOnce(&mut EffectActionState, &mut Self) -> T,
    ) -> T {
        let allocator = self.effects.pool.clone();
        let mut state = std::mem::replace(
            &mut self.effects,
            EffectActionState {
                pool: allocator,
                ..EffectActionState::default()
            },
        );
        let result = action(&mut state, self);
        self.effects = state;
        result
    }

    fn with_stat_state<T>(&mut self, action: impl FnOnce(&mut StatState, &mut Self) -> T) -> T {
        let mut replacement = StatState::default();
        replacement.fight.item.command.pool = self.allocator();
        let mut state = std::mem::replace(&mut self.stat, replacement);
        let result = action(&mut state, self);
        self.stat = state;
        result
    }

    fn with_fight_state<T>(
        &mut self,
        action: impl FnOnce(&mut crate::fightall::FightState, &mut Self) -> T,
    ) -> T {
        self.with_stat_state(|state, services| action(&mut state.fight, services))
    }

    fn with_item_state<T>(
        &mut self,
        action: impl FnOnce(&mut crate::itemall::ItemState, &mut Self) -> T,
    ) -> T {
        self.with_stat_state(|state, services| action(&mut state.fight.item, services))
    }

    fn with_game_init_state<T>(
        &mut self,
        action: impl FnOnce(&mut GameInitState, &mut Self) -> T,
    ) -> T {
        // GameInitState embeds snapshots of several subordinate unit states.
        // Clone it here rather than leaving partially default temporary state;
        // nested services may consult those snapshots while `action` runs.
        let mut state = self.game_init.clone();
        let result = action(&mut state, self);
        self.game_init = state;
        result
    }

    fn with_deity_state<T>(&mut self, action: impl FnOnce(&mut DeityState, &mut Self) -> T) -> T {
        let mut state = std::mem::take(&mut self.deities);
        let result = action(&mut state, self);
        self.deities = state;
        result
    }

    fn map_pixel(&self, game: &GameState, position: Position) -> PixelPoint {
        let across = i16::from(position.row) - i16::from(game.viewport.top) + 1;
        let down = i16::from(position.column) - i16::from(game.viewport.left) + 1;
        PixelPoint::new(
            across * self.display.step_across,
            down * self.display.step_down,
        )
    }

    fn draw_text_page(&mut self, prompt: &str, entries: impl IntoIterator<Item = String>) {
        self.backend.clear_screen();
        display::draw_layered_viewport_border(&self.display, &mut self.backend);
        let x = self.display.step_across;
        let mut y = self.display.step_down;
        display::draw_game_text_at(
            &self.display,
            &GameState::default(),
            &mut self.backend,
            self.display.text_colour,
            PixelPoint::new(x, y),
            prompt,
        );
        y += self.display.step_down;
        for entry in entries {
            display::draw_game_text_at(
                &self.display,
                &GameState::default(),
                &mut self.backend,
                self.display.text_colour,
                PixelPoint::new(x, y),
                &entry,
            );
            y += self.display.step_down;
        }
        self.backend.present();
    }

    fn flash_map_glyph(&mut self, game: &GameState, position: Position, glyph: u8, _colour: u8) {
        let pixel = self.map_pixel(game, position);
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        display::draw_game_glyph_at(&self.display, game, &mut self.backend, pixel, glyph);
        self.backend.present();
        self.backend.spin_delay(self.display.flash_rate);
        let restored = game.map.cell(position).screen.glyph;
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        if restored != b' ' {
            display::draw_game_glyph_at(&self.display, game, &mut self.backend, pixel, restored);
        }
        self.backend.present();
    }
}

impl RandomSource for NativeRuntime {
    fn random_below(&mut self, upper: i16) -> i16 {
        assert!(upper > 0, "random upper bound must be positive");
        i16::try_from(u32::from(self.backend.random_u16()) % upper as u32 + 1)
            .expect("a positive i16 random bound produces an i16 result")
    }
}

impl MessageSink for NativeRuntime {
    fn write_message_line(&mut self, text: &str) {
        let line_limit = usize::from(self.display.message_line_limit);
        let scroll_early = self.display.scroll_early;
        self.with_game_init_state(|state, services| {
            crate::mapall::write_message_line(
                &mut state.map,
                services,
                text,
                line_limit,
                scroll_early,
            );
        });
    }
}

impl KeyInput for NativeRuntime {
    fn read_key_code(&mut self) -> KeyCode {
        self.backend.read_key_code()
    }
}

impl SoundSink for NativeRuntime {
    fn play_sound_effect(&mut self, effect: SoundEffect) {
        display::play_sound_effect(&self.display, &mut self.backend, effect);
    }
}

impl crate::display::OptionsBackend for NativeRuntime {
    fn clear_options_message_area(&mut self) {
        self.backend.clear_message_area();
        self.backend.present();
        self.with_game_init_state(|state, _services| {
            state.map.message_line = 0;
            state.map.last_message_length = 0;
        });
    }

    fn echo_options_key(&mut self, key: u8) {
        self.backend.echo_key(key);
        self.backend.present();
    }
}

impl PoolGameServices for NativeRuntime {
    fn gather_square_records(
        &mut self,
        game: &mut GameState,
        collected: &mut Vec<Id<EventRecord>>,
        source: Id<Actor>,
    ) {
        crate::parley::gather_square_records(game, collected, Some(source));
    }

    fn recycle_event(&mut self, game: &mut GameState, event: Id<EventRecord>) {
        gameinit::recycle_event(&mut self.game_init, game, event);
    }

    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: GameWord,
        base: GameInt,
    ) -> GameInt {
        crate::fightall::total_actor_effect(game, self, actor, effect_or_tag, base)
    }

    fn roll_dice_total(&mut self, base: GameInt, count: GameInt, faces: GameInt) -> GameInt {
        gameinit::roll_dice_total(self, base, count, faces)
    }

    fn run_item_impact_effects(
        &mut self,
        game: &mut GameState,
        effects: Option<Id<EffectRecord>>,
        tag: GameWord,
        defender: Id<Actor>,
    ) {
        let _ =
            gameinit::any_effect_handles(game, self, effects, tag, EffectContext::Actor(defender));
    }

    fn apply_material_reaction(
        &mut self,
        game: &mut GameState,
        defender: Id<Actor>,
        item: Id<Item>,
        damage: GameInt,
    ) -> GameInt {
        worldsys::apply_material_reaction(game, self, defender, item, damage)
    }

    fn remove_actor_item(&mut self, game: &mut GameState, item: Id<Item>, announce: bool) {
        self.with_fight_state(|state, services| {
            crate::fightall::remove_actor_record(state, game, services, item, announce);
        });
    }

    fn resolve_actor_attack(
        &mut self,
        game: &mut GameState,
        attacker: Id<Actor>,
        defender: Id<Actor>,
    ) -> bool {
        crate::parley::resolve_actor_attack(game, self, attacker, defender)
    }

    fn dispatch_damage_handler(
        &mut self,
        game: &mut GameState,
        defender: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        let handler = game.effects.get(effect).handler;
        let _ = crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Actor(defender),
            effect,
        );
    }

    fn intercept_damage_with_shield(
        &mut self,
        game: &mut GameState,
        defender: Id<Actor>,
        damage: GameInt,
    ) -> GameInt {
        let allocator = self.command.pool.clone();
        let mut command = std::mem::replace(
            &mut self.command,
            CommandState {
                pool: allocator,
                ..CommandState::default()
            },
        );
        let result = crate::commands::intercept_damage_with_shield(
            &mut command,
            game,
            self,
            defender,
            damage,
        );
        self.command = command;
        result
    }

    fn actor_is_visible_from(
        &mut self,
        game: &GameState,
        viewer_position: Position,
        actor: Id<Actor>,
    ) -> bool {
        CellGameServices::actor_is_visible_from(self, game, viewer_position, actor)
    }

    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
        WorldGameServices::describe_actor(self, game, actor)
    }

    fn visible_actor_reaction(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        crate::typeall::visible_actor_reaction(&mut allocator, game, self, actor);
    }

    fn create_actor_position_record(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        crate::typeall::create_actor_position_record(&mut allocator, game, self, actor);
    }

    fn destroy_actor(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        let _ = actorsys::destroy_actor(&mut allocator, game, self, actor);
    }

    fn detach_and_free_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        let mut state = self.game_init.clone();
        let _ = gameinit::detach_and_free_effect(&mut state, game, self, actor, Some(effect));
        self.game_init = state;
    }

    fn set_actor_state(&mut self, game: &mut GameState, actor: Id<Actor>, state: u8) {
        game.actors
            .get_mut(actor)
            .state_flags
            .set_exclusive_mode(state);
    }
}

impl MapGameServices for NativeRuntime {
    fn clear_message_panel(&mut self) {
        self.backend.clear_message_area();
        self.backend.present();
    }

    fn scroll_message_panel(&mut self, previous_line_width: usize) {
        self.backend.scroll_message_panel(previous_line_width);
    }

    fn clear_message_run(&mut self, column: GameInt, row: GameInt, expanded: bool) {
        let run_limit = if expanded {
            usize::from(self.display.run_limit.max(62))
        } else {
            usize::from(self.display.run_limit)
        };
        let start = usize::try_from(column.max(0)).unwrap_or_default();
        let line = usize::try_from(row.max(0)).unwrap_or_default();
        self.backend
            .clear_message_cells(start, line, run_limit.saturating_sub(start));
    }

    fn render_message_line(&mut self, line: usize, text: &str) {
        self.backend.render_message_line(line, text);
    }

    fn report_map_generation_failure(&mut self, marker: &str) -> ! {
        panic!("map generation invariant failed: {marker}")
    }
}

impl StatViewGameServices for NativeRuntime {
    fn render_status_panel_line(&mut self, game: &GameState, line: u8, text: &str) {
        const STANDARD_RUN_LIMIT: usize = 53;
        const EXPANDED_RUN_LIMIT: usize = 62;
        const RUN_COLUMN_SCALE: usize = 2;
        let panel_column = usize::from(game.viewport.rows) + usize::from(self.display.panel_gap);
        let x = panel_column as i16 * self.display.step_across;
        let line_height = self.display.character_height / 2 + 5;
        let y = i16::from(line) * line_height;
        let mut run_limit = usize::from(self.display.run_limit);
        if usize::from(game.viewport.rows) <= panel_column && run_limit == STANDARD_RUN_LIMIT {
            run_limit = EXPANDED_RUN_LIMIT;
        }
        let clear_left = usize::try_from(x + self.display.message_x).unwrap_or(0);
        let clear_width = run_limit.saturating_sub(panel_column * RUN_COLUMN_SCALE)
            * usize::try_from(self.display.message_x).unwrap_or(0);
        self.backend.clear_pixel_region(
            usize::try_from(y).unwrap_or(0),
            usize::try_from(y + line_height).unwrap_or(0),
            clear_left,
            clear_left + clear_width,
        );
        display::draw_game_text_at(
            &self.display,
            &GameState::default(),
            &mut self.backend,
            self.display.text_colour,
            PixelPoint::new(x, y),
            text,
        );
        self.backend.present();
    }

    fn echo_input_glyph(&mut self, glyph: u8) {
        self.backend.echo_key(glyph);
        self.backend.present();
    }

    fn erase_input_glyph(&mut self) {
        let mut pen = self.backend.pen_position();
        pen.x -= self.backend.text_size(" ").0;
        self.backend.move_pen(pen);
        self.backend.draw_text(self.display.text_colour, " ");
        self.backend.move_pen(pen);
        self.backend.present();
    }

    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: GameWord,
        base: GameInt,
    ) -> GameInt {
        crate::fightall::total_actor_effect(game, self, actor, effect_or_tag, base)
    }

    fn choose_related_record(&mut self, game: &GameState, actor: Id<Actor>) -> String {
        actorsys::choose_related_record(game, self, actor)
    }

    fn render_monster_status_screen(&mut self, screen: &MonsterStatusScreen) {
        let mut lines =
            Vec::with_capacity(screen.stat_rows.len() + screen.condition_lines.len() + 6);
        for row in &screen.stat_rows {
            lines.push(format!(
                "{}: CUR/MAX {}/{}",
                row.name, row.current, row.maximum
            ));
        }
        lines.push(format!("SPECIE:    {}", screen.species));
        lines.push(format!("TYPE:      {}", screen.creature_type));
        lines.push(format!("LEVEL:     {}", screen.level));
        lines.push(format!("ALIGNMENT: {}", screen.alignment));
        lines.extend(screen.condition_lines.iter().cloned());
        lines.push(screen.continue_prompt.to_owned());
        self.draw_text_page(screen.title, lines);
    }

    fn restore_alternate_text_border(&mut self) {
        display::draw_layered_viewport_border(&self.display, &mut self.backend);
        self.backend.present();
    }

    fn enter_alternate_text_layout(&mut self) {
        display::initialize_alternate_text_layout(&mut self.display, &mut self.backend);
        self.backend.present();
    }

    fn initialize_graphics_text_layout(&mut self) {
        display::initialize_graphics_text_layout(&mut self.display, &mut self.backend);
        self.backend.present();
    }

    fn redraw_map_viewport(&mut self, game: &mut GameState) {
        gameinit::redraw_map_viewport(game, self, game.viewport.top, game.viewport.left, true);
    }

    fn render_new_game_menu(&mut self, lines: &[&str; 3]) {
        self.draw_text_page(lines[0], lines[1..].iter().map(|line| (*line).to_owned()));
    }

    fn render_farewell_panel(&mut self, lines: &[&str; 6]) {
        self.draw_text_page(lines[0], lines[1..].iter().map(|line| (*line).to_owned()));
    }

    fn shutdown_and_exit(&mut self, status: i32) -> ! {
        self.backend.present();
        std::process::exit(status)
    }

    fn insert_inventory_chain(
        &mut self,
        pool: &mut PoolState,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> bool {
        menuall::insert_inventory_chain(pool, game, self, actor, item)
    }

    fn choose_pack_item(
        &mut self,
        game: &mut GameState,
        _actor: Id<Actor>,
        choices: &[Id<Item>],
    ) -> Option<Id<Item>> {
        ItemCommandGameServices::select_item_from_menu(
            self,
            game,
            "Get what from pack?",
            choices,
            true,
        )
    }

    fn clone_item_record(
        &mut self,
        pool: &mut PoolState,
        game: &mut GameState,
        source: Id<Item>,
    ) -> Id<Item> {
        menuall::clone_object_record(pool, game, source)
    }

    fn unlink_inventory_chain(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> bool {
        menuall::unlink_actor_node(game, self, actor, item)
    }

    fn run_item_tag_until_handled(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
    ) -> bool {
        gameinit::run_tag_items(game, self, Some(item), tag)
    }

    fn walk_mutating_item_effects(&mut self, game: &mut GameState, item: Id<Item>, tag: GameWord) {
        let _ = crate::itemall::walk_mutating_effects(game, self, Some(item), tag);
    }

    fn select_held_item(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Id<Item>> {
        let allocator = self.command.pool.clone();
        let mut command = std::mem::replace(
            &mut self.command,
            CommandState {
                pool: allocator,
                ..CommandState::default()
            },
        );
        let selected =
            menuall::select_held_item_by_category(&mut command.menu, game, self, actor, 0);
        self.command = command;
        selected
    }

    fn report_cell_group_failure(&mut self, code: &str) -> ! {
        panic!("cell group invariant failed: {code}")
    }
}

impl ParleyGameServices for NativeRuntime {
    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: GameWord,
        base: GameInt,
    ) -> GameInt {
        crate::fightall::total_actor_effect(game, self, actor, effect_or_tag, base)
    }

    fn dispatch_to_hit_handler(
        &mut self,
        game: &mut GameState,
        target: Id<Actor>,
        effect: Id<EffectRecord>,
        running_to_hit: GameInt,
    ) -> GameInt {
        crate::fightall::FightGameServices::dispatch_total_effect_handler(
            self,
            game,
            target,
            effect,
            running_to_hit,
        )
    }

    fn pace_after_effects(&mut self, game: &GameState, actor: Id<Actor>) -> u16 {
        crate::fightall::pace_after_effects(game, self, actor)
    }

    fn describe_related_owner(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
        let mut allocator = self.allocator();
        actorsys::describe_related_owner(&mut allocator, game, self, actor)
    }

    fn select_applicable_object(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
    ) -> Option<Id<Item>> {
        itemcmd::select_applicable_object(game, self, actor, 0)
    }

    fn item_effects_handle(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
        target: Id<Actor>,
    ) -> bool {
        gameinit::any_effect_handles(
            game,
            self,
            game.items.get(item).effects,
            tag,
            EffectContext::Actor(target),
        )
    }

    fn insert_inventory_chain(
        &mut self,
        pool: &mut PoolState,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> bool {
        menuall::insert_inventory_chain(pool, game, self, actor, item)
    }

    fn unlink_inventory_chain(&mut self, game: &mut GameState, actor: Id<Actor>, item: Id<Item>) {
        if menuall::unlink_actor_node(game, self, actor, item) {
            panic!("inventory chain does not contain item {}", item.index());
        }
    }

    fn read_text_input(&mut self) -> String {
        crate::statview::read_text_input(self)
    }

    fn try_allocate_shared_buffer(&mut self, size: usize) -> Option<Vec<u8>> {
        let mut buffer = Vec::new();
        buffer.try_reserve_exact(size).ok()?;
        buffer.resize(size, 0);
        Some(buffer)
    }

    fn report_cell_group_failure(&mut self, code: &str) -> ! {
        panic!("cell group invariant failed: {code}")
    }
}

impl CommandGameServices for NativeRuntime {
    fn recycle_event(&mut self, game: &mut GameState, event: Id<EventRecord>) {
        gameinit::recycle_event(&mut self.game_init, game, event);
    }

    fn report_command_invariant(&mut self, code: &str) -> ! {
        panic!("command invariant failed: {code}")
    }

    fn create_actor_attachment(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        master_variant: GameWord,
    ) {
        self.with_item_state(|state, services| {
            let _ = crate::itemall::create_actor_attachment(
                state,
                game,
                services,
                actor,
                master_variant,
            );
        });
    }

    fn dispatch_pending_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        let handler = game.effects.get(effect).handler;
        let _ = crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Actor(actor),
            effect,
        );
    }

    fn apply_definition_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        self.with_item_state(|state, services| {
            let _ = crate::itemall::apply_definition_effect(state, game, services, actor, effect);
        });
    }

    fn remove_item_record(&mut self, game: &mut GameState, item: Id<Item>, announce: bool) {
        self.with_fight_state(|state, services| {
            crate::fightall::remove_actor_record(state, game, services, item, announce);
        });
    }

    fn move_actor_along_line(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        movement: Id<EffectRecord>,
    ) {
        self.with_item_state(|state, services| {
            let _ = crate::itemall::move_actor_along_line(state, game, services, actor, movement);
        });
    }

    fn blink_visible_actor(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::navall::blink_visible_target(game, self, actor);
    }

    fn is_cga_colour(&self) -> bool {
        self.display.video_class == crate::display::VideoClass::CgaColour
    }

    fn clear_message_area(&mut self) {
        self.backend.clear_message_area();
        self.backend.present();
    }

    fn echo_command_key(&mut self, key: u8) {
        self.backend.echo_key(key);
        self.backend.present();
    }
}

impl EffectActionGameServices for NativeRuntime {
    fn create_effect_event(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
        delay: GameInt,
        callback: GameInt,
    ) {
        self.with_game_init_state(|state, _services| {
            gameinit::create_event_record(
                state,
                game,
                0,
                Some(actor),
                None,
                Some(effect),
                delay,
                crate::model::EventCallback::EffectHandler(callback),
                0,
            );
        });
    }

    fn dispatch_item_action(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        action: Id<EffectRecord>,
    ) {
        let _ = crate::typeall::dispatch_item_action(game, self, Some(actor), action);
    }

    fn choose_random_action(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) -> bool {
        let mut allocator = self.allocator();
        crate::navall::choose_random_action(&mut allocator, game, self, actor, Some(effect))
    }

    fn run_actor_ai_turn(&mut self, game: &mut GameState, actor: Id<Actor>) {
        actorsys::object_ai_turn(game, self, actor);
    }

    fn try_actor_direction_fallbacks(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool {
        let mut allocator = self.allocator();
        crate::navall::try_actor_direction_fallbacks(&mut allocator, game, self, actor, direction)
    }

    fn create_actor_position_record(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        crate::typeall::create_actor_position_record(&mut allocator, game, self, actor);
    }

    fn exchange_object(
        &mut self,
        game: &mut GameState,
        source: Id<Actor>,
        destination: Id<Actor>,
    ) -> Option<Id<Item>> {
        let mut allocator = self.allocator();
        crate::parley::exchange_object(&mut allocator, game, self, source, destination)
    }

    fn cast_spell_for(&mut self, game: &mut GameState, actor: Id<Actor>) -> bool {
        self.with_command_state(|state, services| {
            crate::commands::cast_spell(state, game, services, actor)
        })
    }

    fn get_item_from_pack(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        let _ = crate::statview::get_item_from_pack(&mut allocator, game, self, actor);
    }

    fn wear_item_for(&mut self, game: &mut GameState, actor: Id<Actor>) {
        self.with_command_state(|state, services| {
            let mut allocator = state.pool.clone();
            let _ = menuall::wear_item(&mut allocator, &mut state.menu, game, services, actor);
        });
    }

    fn take_off_item_for(&mut self, game: &mut GameState, actor: Id<Actor>) {
        self.with_command_state(|state, services| {
            let mut allocator = state.pool.clone();
            let _ = menuall::take_off_item(&mut allocator, &mut state.menu, game, services, actor);
        });
    }

    fn draw_dungeon_level_heading(&mut self, game: &GameState) {
        crate::statview::draw_dungeon_level_heading(game, self);
    }

    fn redraw_map_viewport(&mut self, game: &mut GameState, force: bool) {
        gameinit::redraw_map_viewport(game, self, game.viewport.top, game.viewport.left, force);
    }

    fn adjust_scrolling_view(&mut self, game: &mut GameState, actor: Id<Actor>, mode: GameInt) {
        let position = game.actors.get(actor).position;
        let _ = gameinit::adjust_scrolling_view(game, self, position, 0, mode);
    }

    fn execute_cell_position_callbacks(
        &mut self,
        game: &mut GameState,
        position: Position,
        effect: Id<EffectRecord>,
    ) {
        let _ = crate::typeall::execute_cell_position_callbacks(game, self, position, effect);
    }

    fn cure_poison(&mut self, game: &mut GameState, actor: Id<Actor>, effect: Id<EffectRecord>) {
        self.with_stat_state(|state, services| {
            let _ = statall::cure_poison(state, game, services, actor, effect);
        });
    }
}

impl ItemGameServices for NativeRuntime {
    fn schedule_effect_event(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Option<Id<EffectRecord>>,
        delay: GameInt,
        callback: crate::model::EventCallback,
        argument: GameInt,
    ) {
        self.with_game_init_state(|state, _services| {
            gameinit::create_event_record(
                state,
                game,
                0,
                Some(actor),
                None,
                effect,
                delay,
                callback,
                argument,
            );
        });
    }

    fn mark_terrain_grid(&mut self, game: &mut GameState) {
        gameinit::mark_terrain_grid(game);
    }

    fn draw_hit_points(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_hit_points(game, self, actor);
    }

    fn dispatch_mutating_item_handler(
        &mut self,
        game: &mut GameState,
        handler: GameInt,
        owner: Id<Item>,
        effect: Id<EffectRecord>,
    ) -> GameInt {
        crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Item(owner),
            effect,
        )
    }

    fn run_item_effects_for_actor(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
        actor: Id<Actor>,
    ) -> bool {
        gameinit::any_effect_handles(
            game,
            self,
            game.items.get(item).effects,
            tag,
            EffectContext::Actor(actor),
        )
    }

    fn resolve_actor_collision(
        &mut self,
        game: &mut GameState,
        moving: Id<Actor>,
        occupant: Id<Actor>,
    ) {
        self.with_fight_state(|state, services| {
            let _ =
                crate::fightall::resolve_actor_collision(state, game, services, moving, occupant);
        });
    }

    fn apply_position_damage(&mut self, game: &mut GameState, actor: Id<Actor>, feature: Id<Item>) {
        self.with_fight_state(|state, services| {
            let _ = crate::fightall::apply_position_damage(state, game, services, actor, feature);
        });
    }

    fn animate_projectile_step(&mut self, game: &mut GameState, position: Position, glyph: u8) {
        self.flash_map_glyph(game, position, glyph, self.display.effect_glyph_colour);
    }

    fn record_is_in_view(&mut self, game: &GameState, actor: Id<Actor>) -> bool {
        gameinit::record_is_in_view(game, actor)
    }

    fn adjust_view_after_forced_move(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        margin: GameInt,
    ) {
        let position = game.actors.get(actor).position;
        let _ = gameinit::adjust_scrolling_view(game, self, position, 0, margin);
    }
}

impl FightGameServices for NativeRuntime {
    fn dispatch_total_effect_handler(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
        running_total: GameInt,
    ) -> GameInt {
        match game.effects.get(effect).handler {
            131 => statall::record_value_plus(game, effect, running_total),
            144 => statall::add_high_level_value(game, self, actor, effect, running_total),
            145 => statall::add_low_level_value(game, self, actor, effect, running_total),
            handler => panic!(
                "handler {handler} is not valid in the total-effect dispatcher for record {}",
                effect.index()
            ),
        }
    }

    fn place_current_linked_target(&mut self, game: &mut GameState, actor: Id<Actor>) {
        itemcmd::place_current_linked_target(game, self, actor);
    }

    fn flash_visible_impact(
        &mut self,
        game: &GameState,
        position: Position,
        true_glyph: RenderedGlyph,
        restored_character: u8,
    ) {
        let pixel = self.map_pixel(game, position);
        display::draw_game_glyph_at(
            &self.display,
            game,
            &mut self.backend,
            pixel,
            true_glyph.character,
        );
        self.backend.present();
        self.backend.spin_delay(self.display.flash_rate);
        display::draw_game_glyph_at(
            &self.display,
            game,
            &mut self.backend,
            pixel,
            restored_character,
        );
        self.backend.present();
    }

    fn blink_map_item(
        &mut self,
        game: &GameState,
        position: Position,
        glyph: u8,
        effect_coloured: bool,
    ) {
        let colour = if effect_coloured {
            self.display.effect_glyph_colour
        } else {
            0
        };
        self.flash_map_glyph(game, position, glyph, colour);
    }

    fn deep_border_colour(&self) -> u8 {
        self.display.deep_border_colour
    }
}

impl StatGameServices for NativeRuntime {
    fn apply_pool_immersion(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        source: Id<EffectRecord>,
    ) {
        let mut allocator = self.allocator();
        let _ = crate::navall::apply_pool_immersion(&mut allocator, game, self, actor, source);
    }

    fn run_leaving_handlers(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        effect: Id<EffectRecord>,
    ) {
        self.with_game_init_state(|state, services| {
            let _ = gameinit::run_leaving_handlers(state, game, services, item, Some(effect));
        });
    }
}

impl NavigationGameServices for NativeRuntime {
    fn draw_hit_points(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_hit_points(game, self, actor);
    }

    fn draw_mana(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_mana(game, self, actor);
    }

    fn refresh_actor_view_edges(&mut self, game: &mut GameState, actor: Id<Actor>) {
        crate::typeall::refresh_actor_view_edges(game, self, actor);
    }

    fn move_toward_linked_actor(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        movement: Id<EffectRecord>,
    ) {
        let mut allocator = self.allocator();
        let _ = itemcmd::move_toward_linked_actor(&mut allocator, game, self, actor, movement);
    }

    fn move_actor_along_line(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        movement: Id<EffectRecord>,
    ) {
        self.with_item_state(|state, services| {
            let _ = crate::itemall::move_actor_along_line(state, game, services, actor, movement);
        });
    }

    fn object_attempt_step(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool {
        menuall::object_attempt_step(game, self, actor, direction)
    }

    fn run_item_tag_until_handled(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: EffectTag,
    ) -> bool {
        gameinit::run_tag_items(game, self, Some(item), tag)
    }

    fn item_effects_handle(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: EffectTag,
        target: NavigationEffectTarget,
    ) -> bool {
        let context = match target {
            NavigationEffectTarget::Actor(actor) => EffectContext::Actor(actor),
            NavigationEffectTarget::Item(item) => EffectContext::Item(item),
        };
        gameinit::any_effect_handles(game, self, game.items.get(item).effects, tag, context)
    }

    fn walk_mutating_item_effects(&mut self, game: &mut GameState, item: Id<Item>, tag: EffectTag) {
        let _ = crate::itemall::walk_mutating_effects(game, self, Some(item), tag);
    }

    fn choose_inventory_item(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        wearable_only: bool,
    ) -> Option<Id<Item>> {
        self.with_command_state(|state, services| {
            menuall::select_filtered_pack_item(
                &mut state.menu,
                game,
                services,
                actor,
                if wearable_only {
                    crate::model::ItemCategoryFlags::WEARABLE_OR_EDIBLE.bits()
                } else {
                    0
                },
            )
        })
    }

    fn choose_worn_item(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Id<Item>> {
        self.with_command_state(|state, services| {
            menuall::select_held_item_by_category(&mut state.menu, game, services, actor, 0)
        })
    }

    fn choose_pin_anchor_slot(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<usize> {
        self.with_command_state(|state, services| {
            menuall::select_pin_anchor_slot(&mut state.menu, game, services, actor)
        })
    }

    fn find_free_equipment_slot(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        item: Id<Item>,
    ) -> Option<usize> {
        menuall::find_free_equipment_slot(game, actor, item)
    }

    fn blink_map_position(&mut self, game: &GameState, glyph: u8, position: Position) {
        self.flash_map_glyph(game, position, glyph, self.display.effect_glyph_colour);
    }

    fn enter_parley_screen(&mut self) {
        display::initialize_alternate_text_layout(&mut self.display, &mut self.backend);
        self.backend.clear_screen();
    }

    fn draw_parley_menu(&mut self, title: &str, actions: &[&str]) {
        self.draw_text_page(title, actions.iter().map(|action| (*action).to_owned()));
    }

    fn restore_game_screen(&mut self) {
        display::initialize_graphics_text_layout(&mut self.display, &mut self.backend);
        self.backend.present();
    }

    fn show_random_rumor(&mut self) -> &'static str {
        crate::statview::show_random_rumor(self)
    }

    fn give_parley_change(&mut self, game: &mut GameState, actor: Id<Actor>, amount: GameInt) {
        let mut allocator = self.allocator();
        crate::parley::give_parley_change(&mut allocator, game, self, actor, amount);
    }

    fn remove_item_record(
        &mut self,
        _pool: &mut PoolState,
        game: &mut GameState,
        item: Id<Item>,
        announce: bool,
    ) {
        self.with_fight_state(|state, services| {
            crate::fightall::remove_actor_record(state, game, services, item, announce);
        });
    }
}

impl DeityGameServices for NativeRuntime {
    fn refresh_creature_panel(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::refresh_creature_panel(game, self, actor);
    }

    fn execute_cell_effect(
        &mut self,
        game: &mut GameState,
        position: Position,
        effect: EffectRecord,
    ) {
        let mut allocator = self.allocator();
        let source = allocate_pool_record(&mut allocator, game);
        *game.effects.get_mut(source) = effect;
        let _ = crate::typeall::execute_cell_position_callbacks(game, self, position, source);
        free_record_chain(&mut allocator, &mut game.effects, Some(source));
    }

    fn drop_hoard(
        &mut self,
        game: &mut GameState,
        level: GameInt,
        count: GameInt,
        position: Position,
    ) {
        worldsys::drop_hoard(game, self, level, count, position);
    }

    fn resolve_strike_damage(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: EffectRecord,
    ) {
        let mut allocator = self.allocator();
        let source = allocate_pool_record(&mut allocator, game);
        *game.effects.get_mut(source) = effect;
        self.with_item_state(|state, services| {
            let _ = crate::itemall::resolve_strike_damage(state, game, services, actor, source);
        });
        free_record_chain(&mut allocator, &mut game.effects, Some(source));
    }

    fn create_creature(&mut self, game: &mut GameState, level: GameInt) -> Option<Id<Actor>> {
        let mut allocator = self.allocator();
        actorsys::create_creature(&mut allocator, game, self, None, None, None, level)
    }

    fn find_open_position(&mut self, game: &GameState, origin: Position) -> Position {
        actorsys::find_open_position(game, self, origin).unwrap_or(origin)
    }

    fn place_actor(&mut self, game: &mut GameState, actor: Id<Actor>, position: Position) {
        crate::cellrm::add_actor_to_cell(game, self, position, actor);
    }

    fn actor_is_visible(&mut self, game: &GameState, actor: Id<Actor>) -> bool {
        game.hero.is_some_and(|hero| {
            CellGameServices::actor_is_visible_from(
                self,
                game,
                game.actors.get(hero).position,
                actor,
            )
        })
    }

    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
        WorldGameServices::describe_actor(self, game, actor)
    }

    fn choose_sacrifice(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Id<Item>> {
        itemcmd::select_applicable_object(game, self, actor, 0)
    }

    fn unlink_actor_item(&mut self, game: &mut GameState, actor: Id<Actor>, item: Id<Item>) {
        if menuall::unlink_actor_node(game, self, actor, item) {
            panic!("sacrifice item {} was not in actor inventory", item.index());
        }
    }

    fn run_item_tag(&mut self, game: &mut GameState, item: Option<Id<Item>>, tag: GameWord) {
        let _ = gameinit::run_tag_items(game, self, item, tag);
    }

    fn place_item(&mut self, game: &mut GameState, item: Id<Item>, position: Position) {
        crate::cellrm::place_on_map(game, self, Some(position), Some(item));
    }

    fn remove_actor_record(&mut self, game: &mut GameState, item: Id<Item>, announce: bool) {
        self.with_fight_state(|state, services| {
            crate::fightall::remove_actor_record(state, game, services, item, announce);
        });
    }

    fn pace_after_effects(&mut self, game: &GameState, actor: Id<Actor>) -> u16 {
        crate::fightall::pace_after_effects(game, self, actor)
    }
}

impl CellGameServices for NativeRuntime {
    fn run_item_tag(&mut self, game: &mut GameState, first_item: Id<Item>, tag: EffectTag) {
        let _ = gameinit::run_tag_items(game, self, Some(first_item), tag);
    }

    fn run_actor_tag(&mut self, game: &mut GameState, actor: Id<Actor>, tag: EffectTag) {
        gameinit::run_tag_holder(game, self, actor, tag);
    }

    fn run_effect_tag(
        &mut self,
        game: &mut GameState,
        effects: Option<Id<EffectRecord>>,
        tag: EffectTag,
        actor: Id<Actor>,
    ) {
        let _ = gameinit::any_effect_handles(game, self, effects, tag, EffectContext::Actor(actor));
    }

    fn actor_is_visible_from(
        &mut self,
        game: &GameState,
        viewer_position: Position,
        actor: Id<Actor>,
    ) -> bool {
        gameinit::find_visible_actor(game, self, viewer_position, game.actors.get(actor).position)
            .is_some()
    }

    fn can_see_coordinate(
        &mut self,
        game: &GameState,
        viewer: Id<Actor>,
        position: Position,
    ) -> bool {
        gameinit::can_see_coordinate(game, self, viewer, position)
    }

    fn position_is_in_view(&mut self, game: &GameState, position: Position) -> bool {
        gameinit::position_is_in_view(game, position)
    }

    fn map_cell_glyph(&mut self, game: &GameState, position: Position) -> RenderedGlyph {
        RenderedGlyph {
            character: worldsys::map_cell_glyph(game, self, position) as u8,
            // Map symbols use the recovered packed-glyph/tile renderer.  The
            // text colour is its sentinel for ordinary ROM-font text.
            colour: 0,
        }
    }

    fn draw_actor(
        &mut self,
        game: &GameState,
        position: Position,
        glyph: u8,
        _style: ActorDisplayStyle,
    ) {
        let pixel = self.map_pixel(game, position);
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        display::draw_game_glyph_at(&self.display, game, &mut self.backend, pixel, glyph);
    }

    fn draw_map_cell(&mut self, game: &GameState, position: Position, glyph: RenderedGlyph) {
        let pixel = self.map_pixel(game, position);
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        if glyph.character != b' ' {
            display::draw_game_glyph_at(
                &self.display,
                game,
                &mut self.backend,
                pixel,
                glyph.character,
            );
        }
    }
}

impl WorldGameServices for NativeRuntime {
    fn position_in_bounds(&mut self, _game: &GameState, position: Position) -> bool {
        crate::mapall::position_in_bounds(
            GameInt::from(position.row),
            GameInt::from(position.column),
        )
    }

    fn place_item(&mut self, game: &mut GameState, item: Id<Item>, position: Option<Position>) {
        crate::cellrm::place_on_map(game, self, position, Some(item));
    }

    fn can_see_coordinate(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        position: Position,
    ) -> bool {
        gameinit::can_see_coordinate(game, self, actor, position)
    }

    fn activate_special_object(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let allocator = self.effects.pool.clone();
        let mut state = std::mem::replace(
            &mut self.effects,
            EffectActionState {
                pool: allocator,
                ..EffectActionState::default()
            },
        );
        let _ = crate::effacts::activate_special_object(&mut state, game, self, actor);
        self.effects = state;
    }

    fn format_corpse_name(
        &mut self,
        game: &GameState,
        _item: Id<Item>,
        effect: Id<EffectRecord>,
    ) -> String {
        actorsys::format_corpse_name(game, effect)
    }

    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
        let mut allocator = self.allocator();
        actorsys::describe_related_owner(&mut allocator, game, self, actor)
    }

    fn apply_poison(&mut self, game: &mut GameState, actor: Id<Actor>, effect: EffectRecord) {
        let mut allocator = self.allocator();
        let source = allocate_pool_record(&mut allocator, game);
        *game.effects.get_mut(source) = effect;
        self.with_stat_state(|state, services| {
            let _ = statall::apply_poison(state, game, services, actor, source);
        });
        free_record_chain(&mut allocator, &mut game.effects, Some(source));
    }

    fn roll_dice_total(&mut self, base: GameInt, count: GameInt, faces: GameInt) -> GameInt {
        gameinit::roll_dice_total(self, base, count, faces)
    }
}

impl ActorGameServices for NativeRuntime {
    fn draw_level(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_level(game, self, actor);
    }

    fn draw_experience(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_experience(game, self, actor);
    }

    fn refresh_creature_panel(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::refresh_creature_panel(game, self, actor);
    }

    fn draw_six_line_panel(&mut self, _game: &GameState) {
        crate::statview::draw_six_line_panel(self)
    }

    fn pace_after_effects(&mut self, game: &GameState, actor: Id<Actor>) -> GameWord {
        crate::fightall::pace_after_effects(game, self, actor)
    }

    fn update_actor_rest(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut allocator = self.allocator();
        let _ = crate::navall::update_actor_rest(&mut allocator, game, self, actor);
    }

    fn update_actor_awareness(&mut self, game: &mut GameState, actor: Id<Actor>) -> bool {
        gameinit::update_actor_awareness(game, self, actor)
    }

    fn run_ai_action(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        action: Id<EffectRecord>,
    ) -> bool {
        let handler = game.effects.get(action).handler;
        crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Actor(actor),
            action,
        ) != 0
    }

    fn pick_map_target(&mut self, game: &mut GameState, actor: Id<Actor>) -> Option<Position> {
        itemcmd::pick_map_target(game, self, actor)
    }
}

impl ItemCommandGameServices for NativeRuntime {
    fn render_object_menu_page(&mut self, prompt: &str, entries: &[ObjectMenuPageEntry]) {
        self.draw_text_page(
            prompt,
            entries
                .iter()
                .map(|entry| format!("{}: {}", char::from(entry.key), entry.text)),
        );
    }

    fn select_item_from_menu(
        &mut self,
        game: &mut GameState,
        prompt: &str,
        choices: &[Id<Item>],
        open_full_page_immediately: bool,
    ) -> Option<Id<Item>> {
        let allocator = self.command.pool.clone();
        let mut command = std::mem::replace(
            &mut self.command,
            CommandState {
                pool: allocator,
                ..CommandState::default()
            },
        );
        menuall::clear_screen_entries(&mut command.menu);
        for item in choices {
            menuall::add_text_list_entry(&mut command.menu, game, MenuTarget::Item(*item), None);
        }
        let selected = menuall::select_menu_list_record(
            &mut command.menu,
            game,
            self,
            prompt,
            open_full_page_immediately,
        );
        self.command = command;
        selected.map(|target| match target {
            MenuTarget::Item(item) => item,
            other => panic!("item menu returned incompatible target {other:?}"),
        })
    }

    fn select_effect_from_menu(
        &mut self,
        game: &mut GameState,
        prompt: &str,
        choices: &[Id<EffectRecord>],
        show_details: bool,
    ) -> Option<Id<EffectRecord>> {
        let allocator = self.command.pool.clone();
        let mut command = std::mem::replace(
            &mut self.command,
            CommandState {
                pool: allocator,
                ..CommandState::default()
            },
        );
        menuall::clear_screen_entries(&mut command.menu);
        for effect in choices {
            menuall::add_text_list_entry(
                &mut command.menu,
                game,
                MenuTarget::Effect(*effect),
                None,
            );
        }
        let selected =
            menuall::select_ability_from_menu(&mut command.menu, game, self, prompt, show_details);
        self.command = command;
        selected
    }

    fn echo_menu_key(&mut self, key: u8) {
        self.backend.echo_key(key);
    }

    fn target_key_ready(&mut self) -> bool {
        self.backend.key_ready()
    }

    fn flash_target_cursor(&mut self, game: &GameState, position: Position) {
        self.flash_map_glyph(game, position, b'+', 0);
        self.backend.spin_delay(self.display.dwell_rate);
    }

    fn redraw_map_viewport(&mut self, game: &mut GameState) {
        gameinit::redraw_map_viewport(game, self, game.viewport.top, game.viewport.left, true);
    }

    fn run_item_tag_until_handled(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
    ) -> bool {
        gameinit::run_tag_items(game, self, Some(item), tag)
    }

    fn blink_map_position(&mut self, game: &GameState, glyph: u8, position: Position) {
        self.flash_map_glyph(game, position, glyph, self.display.effect_glyph_colour);
    }

    fn release_bound_actor(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        record: Id<EffectRecord>,
    ) {
        let allocator = self.effects.pool.clone();
        let mut state = std::mem::replace(
            &mut self.effects,
            EffectActionState {
                pool: allocator,
                ..EffectActionState::default()
            },
        );
        let _ = crate::effacts::release_bound_actor(&mut state, game, self, actor, Some(record));
        self.effects = state;
    }

    fn actor_weight(&mut self, game: &GameState, actor: Id<Actor>) -> GameInt {
        menuall::actor_weight(game, self, actor)
    }

    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: GameWord,
        base: GameInt,
    ) -> GameInt {
        crate::fightall::total_actor_effect(game, self, actor, effect_or_tag, base)
    }

    fn object_attempt_step(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool {
        menuall::object_attempt_step(game, self, actor, direction)
    }

    fn dispatch_invoke_handler(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        let handler = game.effects.get(effect).handler;
        let _ = crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Actor(actor),
            effect,
        );
    }

    fn action_blocked_message(&self) -> &str {
        "Hey! NO horsing around near my shop!"
    }
}

impl MenuGameServices for NativeRuntime {
    fn clear_menu_rows(&mut self, rows: usize) {
        for row in 1..=rows {
            for column in 0..24 {
                self.backend.blit_bgi_image(
                    PixelPoint::new(
                        self.display.step_across * (column + 1),
                        self.display.step_down * row as i16,
                    ),
                    &self.display.view_wipe_image,
                );
            }
        }
        self.backend.present();
    }

    fn render_menu_page(&mut self, prompt: &str, entries: &[RenderedMenuEntry]) {
        let line_height = self.display.character_height / 2 + 5;
        for (index, entry) in entries.iter().enumerate() {
            display::draw_game_text_at(
                &self.display,
                &GameState::default(),
                &mut self.backend,
                self.display.text_colour,
                PixelPoint::new(
                    self.display.step_across,
                    self.display.step_down + line_height * (index as i16 + 1),
                ),
                &format!("{}{}", entry.caption, entry.detail),
            );
        }
        MessageSink::write_message_line(self, prompt);
        self.backend.present();
    }

    fn restore_menu_rows(&mut self, game: &GameState, rows: usize, saved_cells: &[Vec<u8>]) {
        for row in 0..rows {
            for column in 0..24 {
                let position = PixelPoint::new(
                    self.display.step_across * (column as i16 + 1),
                    self.display.step_down * (row as i16 + 1),
                );
                self.backend
                    .blit_bgi_image(position, &self.display.view_wipe_image);
                let glyph = saved_cells
                    .get(column)
                    .and_then(|cells| cells.get(row))
                    .copied()
                    .unwrap_or(b' ');
                if glyph != b' ' {
                    display::draw_game_glyph_at(
                        &self.display,
                        game,
                        &mut self.backend,
                        position,
                        glyph,
                    );
                }
            }
        }
        self.backend.present();
    }

    fn echo_menu_key(&mut self, key: u8) {
        self.backend.echo_key(key);
    }

    fn resolve_actor_attack(
        &mut self,
        game: &mut GameState,
        attacker: Id<Actor>,
        defender: Id<Actor>,
    ) -> bool {
        crate::parley::resolve_actor_attack(game, self, attacker, defender)
    }

    fn melee_apply_hit_damage(
        &mut self,
        game: &mut GameState,
        attacker: Id<Actor>,
        defender: Id<Actor>,
    ) {
        crate::poolmem::melee_apply_hit_damage(game, self, attacker, defender);
    }

    fn attack_speed_tier(&mut self, game: &GameState, actor: Id<Actor>) -> GameWord {
        crate::parley::attack_speed_tier(game, self, actor) as GameWord
    }

    fn scan_actor_cell_objects(&mut self, game: &mut GameState, actor: Id<Actor>) -> bool {
        crate::itemall::scan_actor_cell_objects(game, self, actor)
    }

    fn trigger_cell_transition(&mut self, game: &mut GameState, position: Position) {
        let _ = crate::itemall::trigger_cell_transition(game, self, position);
    }

    fn show_wall_collision_message(&mut self, _game: &GameState, _actor: Id<Actor>) {
        crate::mapall::show_wall_collision_message(self);
    }

    fn inspect_current_cell(&mut self, game: &mut GameState, item: Id<Item>) {
        worldsys::inspect_current_cell(game, self, Some(item));
    }

    fn start_item_flight(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
        target: Position,
    ) {
        self.with_fight_state(|state, services| {
            let _ = crate::fightall::start_item_flight(state, game, services, actor, item, target);
        });
    }

    fn refresh_actor_view_edges(&mut self, game: &mut GameState, actor: Id<Actor>) {
        crate::typeall::refresh_actor_view_edges(game, self, actor);
    }

    fn noticing_roll(&mut self, game: &GameState, position: Position) -> GameInt {
        statall::noticing_roll(game, position)
    }

    fn effective_seeing(&mut self, game: &GameState, actor: Id<Actor>) -> GameInt {
        crate::parley::effective_seeing(game, self, actor)
    }

    fn read_text_input(&mut self, maximum_bytes: usize) -> String {
        let mut text = crate::statview::read_text_input(self);
        text.truncate(maximum_bytes);
        text
    }

    fn walk_mutating_item_effects(&mut self, game: &mut GameState, item: Id<Item>, tag: GameWord) {
        let _ = crate::itemall::walk_mutating_effects(game, self, Some(item), tag);
    }

    fn check_gem_win_condition(&mut self, game: &mut GameState, _actor: Id<Actor>, item: Id<Item>) {
        let _ = worldsys::check_gem_win_condition(game, item, self);
    }

    fn show_cursed_item_message(&mut self) {
        let _ = crate::mapall::show_cursed_item_message(self);
    }

    fn apply_item_effect_to_actor(
        &mut self,
        game: &mut GameState,
        source: MenuTarget,
        _actor: Id<Actor>,
    ) {
        let item = match source {
            MenuTarget::Item(item) => item,
            other => panic!("actor-effect menu requires an item, received {other:?}"),
        };
        let Some(effect) = game.items.get(item).effects else {
            return;
        };
        self.with_item_state(|state, services| {
            let _ = crate::itemall::apply_actor_effect(state, game, services, item, effect);
        });
    }

    fn apply_mode_four_action(&mut self, game: &mut GameState, source: MenuTarget, item: Id<Item>) {
        let owner = match source {
            MenuTarget::Item(owner) => owner,
            other => panic!("mode-four action requires an item, received {other:?}"),
        };
        let _ = crate::commands::apply_mode_four_action(game, self, owner, item);
    }
}

impl GameInitServices for NativeRuntime {
    fn game_loop_should_continue(&mut self) -> bool {
        !self.backend.quit_requested()
    }

    fn initialize_graphics_resources(&mut self) {
        display::initialize_graphics_resources(&mut self.display, &mut self.backend)
            .unwrap_or_else(|error| panic!("cannot initialize native graphics resources: {error}"));
        let line_height = usize::try_from(self.display.character_height / 2 + 5).unwrap_or(1);
        let message_y = (crate::gameinit::VIEW_COLUMNS + 1) * self.display.step_down;
        self.backend.configure_message_layout(
            PixelPoint::new(self.display.message_x, message_y),
            line_height,
            usize::try_from(self.display.message_x).unwrap_or(1),
            usize::from(self.display.run_limit),
        );
    }

    fn clear_screen(&mut self) {
        self.backend.clear_screen();
    }

    fn startup_delay(&mut self, milliseconds: u32) {
        let milliseconds = u16::try_from(milliseconds)
            .expect("the recovered startup delay must fit the host timer");
        self.backend.delay_ms(milliseconds);
    }

    fn seed_random_from_clock(&mut self) {
        self.seed_random_from_system_clock();
    }

    fn run_modal_wait(&mut self) {
        display::run_modal_wait(&self.display, &mut self.backend);
    }

    fn show_title_information(&mut self) {
        display::show_title_information(&self.display, &GameState::default(), &mut self.backend);
    }

    fn set_background_colour(&mut self, colour: u8) {
        self.backend.set_background_colour(colour);
    }

    fn setup_new_game(&mut self, state: &mut GameInitState, game: &mut GameState) {
        self.link_allocator(state);
        let pool = &mut state.map.stat.fight.item.command.pool;
        self.with_effect_state(|effects, services| {
            crate::statview::setup_new_game(pool, game, &mut effects.parley, services);
        });
        // The new-game prompt is emitted through MessageSink while this
        // translated setup call owns `state`.  Carry its canonical message
        // cursor back into that same translation-unit state before the outer
        // game loop resumes.
        state.map.message_line = self.game_init.map.message_line;
        state.map.last_message_length = self.game_init.map.last_message_length;
        self.game_init = state.clone();
        Self::trace_runtime_marker("new-game-ready");
    }

    fn advance_calendar_clock(&mut self, game: &mut GameState) {
        crate::deitysys::advance_calendar_clock(game, self);
    }

    fn draw_dungeon_level_heading(&mut self, game: &GameState) {
        crate::statview::draw_dungeon_level_heading(game, self);
    }

    fn refresh_creature_panel(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::refresh_creature_panel(game, self, actor);
    }

    fn generate_level_map(&mut self, state: &mut MapState, game: &mut GameState) {
        crate::mapall::generate_level_map(state, game, self);
        Self::trace_runtime_marker("level-generated");
    }

    fn prepare_party_for_level_transition(&mut self, game: &mut GameState, hero: Id<Actor>) {
        self.with_effect_state(|effects, services| {
            crate::parley::collect_party(&mut effects.parley, game, hero);
            crate::parley::detach_party_for_transit(&mut effects.parley, game, services);
        });
    }

    fn replant_party(&mut self, game: &mut GameState, offset: Position) {
        self.with_effect_state(|effects, services| {
            crate::parley::replant_party(
                &mut effects.parley,
                game,
                services,
                GameInt::from(offset.row),
                GameInt::from(offset.column),
            );
        });
    }

    fn refresh_actor_view_edges(&mut self, game: &mut GameState, actor: Id<Actor>) {
        crate::typeall::refresh_actor_view_edges(game, self, actor);
    }

    fn draw_hit_points(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_hit_points(game, self, actor);
    }

    fn draw_mana(&mut self, game: &GameState, actor: Id<Actor>) {
        crate::statview::draw_mana(game, self, actor);
    }

    fn draw_time(&mut self, game: &GameState) {
        crate::statview::draw_time(game, self);
    }

    fn pace_after_effects(&mut self, game: &mut GameState, actor: Id<Actor>) -> GameWord {
        crate::fightall::pace_after_effects(game, self, actor)
    }

    fn effective_seeing(&mut self, game: &GameState, actor: Id<Actor>) -> GameInt {
        crate::parley::effective_seeing(game, self, actor)
    }

    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
        WorldGameServices::describe_actor(self, game, actor)
    }

    fn object_ai_turn(&mut self, game: &mut GameState, actor: Id<Actor>) {
        crate::actorsys::object_ai_turn(game, self, actor);
    }

    fn dispatch_phase_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) -> GameInt {
        let handler = game.effects.get(effect).handler;
        crate::typeall::TypeGameServices::dispatch_definition_handler(
            self,
            game,
            handler,
            ActionTarget::Actor(actor),
            effect,
        )
    }

    fn dispatch_pending_action(&mut self, game: &mut GameState, actor: Id<Actor>) -> GameInt {
        GameInt::from(crate::commands::apply_entity_pending_command(
            game, self, actor,
        ))
    }

    fn dispatch_event(&mut self, game: &mut GameState, event: Id<EventRecord>) -> GameInt {
        let record = game.event_records.get(event).clone();
        match record.callback {
            EventCallback::LevelPeriodic => {
                self.with_deity_state(|deities, services| {
                    crate::deitysys::deity_favor_tick(game, deities, services);
                });
                0
            }
            EventCallback::LevelDeep => GameInt::from(self.with_item_state(|state, services| {
                crate::itemall::spawn_random_single_record(state, game, services)
            })),
            EventCallback::SpellCompletion => {
                let actor = record
                    .held_actor
                    .expect("spell-completion event requires its casting actor");
                GameInt::from(crate::commands::apply_entity_pending_command(
                    game, self, actor,
                ))
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::ClearOtherFlags.id() =>
            {
                let actor = record
                    .held_actor
                    .expect("release-flags event requires an actor");
                GameInt::from(crate::itemall::clear_other_flags(
                    game,
                    actor,
                    record.integer_argument as u8,
                ))
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::DecayPositionRecord.id() =>
            {
                let effect = record
                    .held_effect
                    .expect("position-decay event requires an effect record");
                GameInt::from(self.with_fight_state(|state, services| {
                    crate::fightall::decay_position_record(state, game, services, effect)
                }))
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::UpdateDecayingRecord.id() =>
            {
                let effect = record
                    .held_effect
                    .expect("field-upkeep event requires an effect record");
                GameInt::from(self.with_fight_state(|state, services| {
                    crate::fightall::update_decaying_record(state, game, services, effect)
                }))
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::DeityFavorTick.id() =>
            {
                self.with_deity_state(|deities, services| {
                    crate::deitysys::deity_favor_tick(game, deities, services);
                });
                0
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::SpawnRandomSingleRecord.id() =>
            {
                GameInt::from(self.with_item_state(|state, services| {
                    crate::itemall::spawn_random_single_record(state, game, services)
                }))
            }
            EventCallback::EffectHandler(handler)
                if handler == DefinitionHandler::UpdateTimedEffect.id() =>
            {
                let actor = record
                    .held_actor
                    .expect("timed-effect event requires an actor");
                let effect = record
                    .held_effect
                    .expect("timed-effect event requires an effect record");
                GameInt::from(self.with_item_state(|state, services| {
                    crate::itemall::update_timed_effect(
                        state,
                        game,
                        services,
                        actor,
                        effect,
                        record.integer_argument,
                    )
                }))
            }
            EventCallback::EffectHandler(handler) => {
                let effect = record
                    .held_effect
                    .unwrap_or_else(|| panic!("event handler {handler} requires an effect record"));
                let target = match (record.held_actor, record.held_item) {
                    (Some(actor), None) => ActionTarget::Actor(actor),
                    (None, Some(item)) => ActionTarget::Item(item),
                    (Some(_), Some(_)) => {
                        panic!("event handler {handler} has two incompatible owners")
                    }
                    (None, None) => {
                        panic!("event handler {handler} requires a semantic owner")
                    }
                };
                crate::typeall::TypeGameServices::dispatch_definition_handler(
                    self, game, handler, target, effect,
                )
            }
        }
    }

    fn dispatch_effect_handler(
        &mut self,
        game: &mut GameState,
        context: EffectContext,
        effect: Id<EffectRecord>,
    ) -> GameInt {
        let handler = game.effects.get(effect).handler;
        let target = match context {
            EffectContext::Actor(actor) => ActionTarget::Actor(actor),
            EffectContext::Item(item) => ActionTarget::Item(item),
        };
        crate::typeall::TypeGameServices::dispatch_definition_handler(
            self, game, handler, target, effect,
        )
    }

    fn execute_player_command(
        &mut self,
        state: &mut GameInitState,
        game: &mut GameState,
        actor: Id<Actor>,
        command: PlayerCommand,
    ) -> bool {
        let command_state = &mut state.map.stat.fight.item.command;
        match command {
            PlayerCommand::NameTarget => {
                crate::commands::name_target(command_state, game, self, actor)
            }
            PlayerCommand::PickUp => {
                crate::commands::pick_up_item(command_state, game, self, actor)
            }
            PlayerCommand::Throw => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::throw_item(pool, menu, game, self, actor)
            }
            PlayerCommand::ReadScroll => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::read_scroll(pool, menu, game, self, actor)
            }
            PlayerCommand::Eat => crate::commands::eat_item(command_state, game, self, actor),
            PlayerCommand::Bash => {
                crate::commands::bash_direction(command_state, game, self, actor)
            }
            PlayerCommand::Kick => {
                crate::commands::kick_direction(command_state, game, self, actor)
            }
            PlayerCommand::Jump => crate::commands::jump_actor(command_state, game, self, actor),
            PlayerCommand::Invoke => crate::itemcmd::invoke_item_or_ability(game, self, actor),
            PlayerCommand::Wear => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::wear_item(pool, menu, game, self, actor)
            }
            PlayerCommand::Appraise => crate::itemcmd::appraise_actor(game, self, actor),
            PlayerCommand::TakeOff => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::take_off_item(pool, menu, game, self, actor)
            }
            PlayerCommand::Yell => self.with_effect_state(|effects, services| {
                let _ = effects;
                crate::effacts::yell_at_tamed_monster(game, services, actor)
            }),
            PlayerCommand::Zap => {
                crate::menuall::zap_held_wand(&mut command_state.menu, game, self, actor)
            }
            PlayerCommand::Operate => {
                crate::commands::operate_adjacent_object(command_state, game, self, actor)
            }
            PlayerCommand::Quaff => {
                crate::itemcmd::quaff_item(&mut command_state.pool, game, self, actor)
            }
            PlayerCommand::ListPack => {
                crate::menuall::list_pack(&mut command_state.menu, game, self, actor);
                false
            }
            PlayerCommand::StowHeldItem => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::stow_held_item(pool, menu, game, self, actor)
            }
            PlayerCommand::Cast => crate::commands::cast_spell(command_state, game, self, actor),
            PlayerCommand::PrayOrSacrifice => self.with_deity_state(|deities, services| {
                crate::deitysys::pray_or_sacrifice(game, deities, actor, services)
            }),
            PlayerCommand::Search => crate::commands::search_surroundings(game, self, actor),
            PlayerCommand::Examine => {
                crate::commands::examine_map_cell(command_state, game, self, actor)
            }
            PlayerCommand::MonsterStatus => {
                crate::statview::show_monster_status(&mut command_state.pool, game, self, actor);
                false
            }
            PlayerCommand::Options => {
                let mut display_state = self.display.clone();
                display::open_options_menu(&mut display_state, game, self);
                self.display = display_state;
                false
            }
            PlayerCommand::GetFromPack => {
                crate::statview::get_item_from_pack(&mut command_state.pool, game, self, actor)
            }
            PlayerCommand::ListEquipment => {
                crate::menuall::list_equipment(&mut command_state.menu, game, self, actor);
                false
            }
            PlayerCommand::Drop => {
                let (pool, menu) = (&mut command_state.pool, &mut command_state.menu);
                crate::menuall::drop_item(pool, menu, game, self, actor)
            }
            PlayerCommand::Disarm => crate::commands::disarm_trap(command_state, game, self, actor),
            PlayerCommand::Parley => {
                crate::navall::parley_with_monster(&mut command_state.pool, game, self, actor)
            }
        }
    }

    fn choose_actor_direction(&mut self, game: &GameState, actor: Id<Actor>) -> Option<Direction> {
        crate::commands::choose_actor_direction(game, self, actor)
    }

    fn update_actor_directed_walk(
        &mut self,
        state: &mut GameInitState,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) {
        let _ = crate::typeall::update_actor_directed_walk(
            &mut state.map.stat.fight.item.command.pool,
            game,
            self,
            actor,
            effect,
        );
    }

    fn object_attempt_step(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool {
        let moved = crate::menuall::object_attempt_step(game, self, actor, direction);
        Self::trace_runtime_marker("player-step-complete");
        moved
    }

    fn update_actor_rest(&mut self, game: &mut GameState, actor: Id<Actor>) {
        let mut pool = self.allocator();
        let _ = crate::navall::update_actor_rest(&mut pool, game, self, actor);
        Self::trace_runtime_marker("player-rest-complete");
    }

    fn keyboard_key_ready(&mut self) -> bool {
        self.backend.key_ready()
    }

    fn blink_player_cursor(&mut self, game: &GameState, actor: Id<Actor>) {
        let position = game.actors.get(actor).position;
        let pixel = self.map_pixel(game, position);
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        self.backend.present();
        self.backend.spin_delay(self.display.flash_rate);
        let glyph = game.map.cell(position).screen.glyph;
        if glyph != b' ' {
            display::draw_game_glyph_at(&self.display, game, &mut self.backend, pixel, glyph);
            self.backend.present();
        }
        self.backend.spin_delay(self.display.dwell_rate);
    }

    fn present_completed_frame(&mut self) {
        self.backend.present();
    }

    fn clear_message_area(&mut self, state: &mut MapState) {
        crate::mapall::clear_message_area(state, self);
    }

    fn render_viewport_cell(
        &mut self,
        game: &GameState,
        screen: ViewportCell,
        _map_position: Option<Position>,
        glyph: Option<u8>,
    ) {
        let pixel = PixelPoint::new(
            (i16::from(screen.across) + 1) * self.display.step_across,
            (i16::from(screen.down) + 1) * self.display.step_down,
        );
        self.backend
            .blit_bgi_image(pixel, &self.display.view_wipe_image);
        if let Some(glyph) = glyph {
            display::draw_game_glyph_at(&self.display, game, &mut self.backend, pixel, glyph);
        }
    }

    fn draw_layered_viewport_border(&mut self) {
        display::draw_layered_viewport_border(&self.display, &mut self.backend);
    }

    fn render_help_screen(&mut self, title: &str, entries: &[&str]) {
        display::initialize_alternate_text_layout(&mut self.display, &mut self.backend);
        let game = GameState::default();
        display::draw_game_text_at(
            &self.display,
            &game,
            &mut self.backend,
            self.display.text_colour,
            PixelPoint::new(self.display.message_x * 20, self.display.step_down),
            title,
        );
        for (row, pair) in entries.chunks(2).enumerate() {
            let y = self.display.character_height * row as i16
                + (self.display.character_height / 2 + 5) * 2;
            display::draw_game_text_at(
                &self.display,
                &game,
                &mut self.backend,
                self.display.text_colour,
                PixelPoint::new(self.display.message_x * 6, y),
                pair[0],
            );
            if let Some(right) = pair.get(1) {
                display::draw_game_text_at(
                    &self.display,
                    &game,
                    &mut self.backend,
                    self.display.text_colour,
                    PixelPoint::new(self.display.message_x * 32, y),
                    right,
                );
            }
        }
        self.backend.present();
    }

    fn render_continue_prompt(&mut self, prompt: &str) {
        self.backend.write_message_line(prompt);
    }

    fn terminate_game(&mut self, _game: &GameState) -> ! {
        Self::trace_runtime_marker("quit-confirmed");
        crate::statview::draw_six_line_panel(self)
    }

    fn show_victory_ending(&mut self, _game: &GameState) -> ! {
        Self::trace_runtime_marker("campaign-complete");
        crate::statview::draw_victory_panel(self)
    }

    fn out_of_memory(&mut self, message: &str) -> ! {
        panic!("native game ran out of memory: {message}")
    }

    fn report_event_failure(&mut self, code: &str) -> ! {
        panic!("deferred-event invariant failed: {code}")
    }
}
