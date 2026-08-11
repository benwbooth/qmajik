//! Direct translation of `recomp/source/gameinit.c`.
//!
//! This is the recovered program entry translation unit. It owns startup,
//! phase turns, perception, player input, deferred events, and the small list
//! helpers historically linked beside them. Native Rust keeps the original
//! ordering and decisions while replacing segmented pointers with typed arena
//! identities and presenting semantic drawing operations to the host.

use std::cell::RefCell;
use std::rc::Rc;

use crate::campaign::{
    depth_contains_sapphire, hero_regeneration_threshold, STARTING_DUNGEON_LEVEL,
};
use crate::catalog_symbols::{EffectKindId, EffectTagId};
use crate::cellrm::{cell_accepts_object, cell_transmits_sight};
use crate::display::DosColour;
use crate::mapall::{
    clear_terrain_grid as clear_native_terrain_grid, mark_terrain_grid as mark_native_terrain_grid,
    position_in_bounds, MapState,
};
use crate::model::{
    ActionDefinitionFlags, Actor, ActorAttribute, ActorModes, ActorStateFlags, ActorTemperament,
    Calendar, CampaignStatus, Direction, DungeonLevelState, EffectFlags, EffectKind, EffectRecord,
    EffectTag, EventCallback, EventRecord, GameClock, GameInt, GameState, GameWord, Id, Item,
    ItemDescriptorFlags, ItemFlags, MapGrid, Position, TerrainFixtureKind, TerrainKind, Viewport,
};
use crate::platform::{GameKey, KeyCode, KeyInput, MessageSink, RandomSource};
use crate::poolmem::{allocate_pool_record, free_record_chain, PoolState};
use crate::runtime::dispatch::DefinitionHandler;
use crate::statall::noticing_roll;

/// Complete dungeon-map extent along the axis drawn horizontally.
pub const MAP_ROWS: usize = 100;
/// Complete dungeon-map extent along the axis drawn vertically.
pub const MAP_COLUMNS: usize = 50;
const LAST_MAP_ROW: GameInt = 99;
const LAST_MAP_COLUMN: GameInt = 49;
/// View rows.
pub const VIEW_ROWS: GameInt = 24;
/// View columns.
pub const VIEW_COLUMNS: GameInt = 16;
const MAXIMUM_VIEW_TOP: GameInt = 76;
const MAXIMUM_VIEW_LEFT: GameInt = 34;
const INITIAL_SCROLL_MARGIN: GameInt = 4;
const INITIAL_WORLD_EVENT_DELAY: GameInt = 5_000;
const STARTUP_DELAY_MILLISECONDS: u32 = 1;

const REGENERATION_ROLL_FACES: GameInt = 10;
const REGENERATION_ROLL_UNDER: GameInt = 2;
const REGENERATION_STAT_DIVISOR: GameInt = 6;

const DIRECTION_RETRY_LIMIT: usize = 16;
const DIRECTION_ROLL_FACES: GameInt = 9;
const CENTER_DIRECTION: GameInt = 5;

const SIGHT_RADIUS: GameInt = 12;
const PERCENT_SCALE: GameInt = 100;

const AWARENESS_LEVEL_DIVISOR: GameInt = 2;
const AWARENESS_HEARING_BASE: GameInt = 10;
const WAKE_ROLL_FACES: GameInt = 40;
const WAKE_ROLL_UNDER: GameInt = 2;
const FOOTSTEP_RANGE_SQUARED: GameInt = 100;
const CLOSE_RANGE_SQUARED: GameInt = 9;
const RECONSIDER_ROLL_FACES: GameInt = 20;
const RECONSIDER_ROLL_UNDER: GameInt = 5;
const TIMID_HERO_LIMIT: u8 = 5;
const WARY_HERO_MINIMUM: u8 = 3;

const VIEW_CENTER_DIVISOR: GameInt = 2;
const SCROLL_STEP: GameInt = 3;

const EVENT_HAS_FIRST_ARGUMENT: GameWord = 1;
const EVENT_HAS_SECOND_ARGUMENT: GameWord = 16;
const EVENT_HAS_THIRD_ARGUMENT: GameWord = 256;
const EVENT_HAS_INTEGER_ARGUMENT: GameWord = 512;

const OVERSPEED_WARNING_ROLL: GameInt = 20;
const OVERSPEED_WARNING_LIMIT: GameInt = 8;
const OVERSPEED_PACE: GameWord = 27;
const VIEW_ROW_PAN: GameInt = 10;
const VIEW_COLUMN_PAN: GameInt = 5;
const HELP_LINES: [&str; 38] = [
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
    "(v)save game",
    "(L)oad game",
];

/// Internal command result used to restart scheduling after replacing the
/// complete world from disk. Ordinary recovered commands still return zero.
const PLAYER_LOADED_GAME: GameInt = 1;

#[derive(Clone, Debug, Default, serde::Deserialize, serde::Serialize)]
/// Persistent state for game init operations.
pub struct GameInitState {
    /// Nested state rooted at map generation and shared by gameplay services.
    pub map: MapState,
    free_events: Rc<RefCell<Vec<Id<EventRecord>>>>,
}

impl GameInitState {
    /// Release event count.
    pub fn free_event_count(&self) -> usize {
        self.free_events.borrow().len()
    }
}

fn pool(state: &mut GameInitState) -> &mut PoolState {
    &mut state.map.stat.fight.item.command.pool
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Owner category used when a scheduled effect is dispatched.
pub enum EffectContext {
    /// Effect is attached to an actor.
    Actor(Id<Actor>),
    /// Effect is attached to an item.
    Item(Id<Item>),
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Complete command vocabulary accepted by the main player turn loop.
///
/// Variants preserve the recovered command split while keeping keyboard
/// decoding out of the rule implementations.
pub enum PlayerCommand {
    /// Assign a name to the selected visible target.
    NameTarget,
    /// Pick an item up from the current cell.
    PickUp,
    /// Throw the held item at a chosen map target.
    Throw,
    /// Read a scroll from inventory.
    ReadScroll,
    /// Eat the selected carried item.
    Eat,
    /// Bash an adjacent obstacle or actor.
    Bash,
    /// Kick an adjacent door, object, or actor.
    Kick,
    /// Jump in a selected direction.
    Jump,
    /// Invoke an item's active power.
    Invoke,
    /// Equip or wear an inventory item.
    Wear,
    /// Estimate an item's monetary value.
    Appraise,
    /// Remove an equipped item.
    TakeOff,
    /// Yell, waking or attracting nearby actors.
    Yell,
    /// Zap a wand or similar directed item.
    Zap,
    /// Operate a door, fixture, or device.
    Operate,
    /// Drink a potion.
    Quaff,
    /// Display pack contents.
    ListPack,
    /// Move the currently held item into the pack.
    StowHeldItem,
    /// Cast a memorized spell.
    Cast,
    /// Pray to a deity or sacrifice an offered item.
    PrayOrSacrifice,
    /// Search nearby cells for concealed features.
    Search,
    /// Examine a visible actor, item, or map feature.
    Examine,
    /// Open the monster-status panel.
    MonsterStatus,
    /// Open the runtime options menu.
    Options,
    /// Retrieve an item from the pack into the hand.
    GetFromPack,
    /// Display equipped items.
    ListEquipment,
    /// Drop the held item into the current cell.
    Drop,
    /// Attempt to disarm a visible trap.
    Disarm,
    /// Enter conversation with a nearby actor.
    Parley,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Native pointer input translated into the same semantic actions as a player
/// turn. The DOS build has no dependency on this Rust-only service boundary.
pub enum PlayerPointerAction {
    /// Walk one step toward the active click-to-walk destination.
    Step(Direction),
    /// Dispatch a keyboard-equivalent command selected from the context menu.
    Key(KeyCode),
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// One cell prepared for viewport rendering.
pub struct ViewportCell {
    /// Zero-based column inside the currently visible viewport.
    pub across: u8,
    /// Zero-based row inside the currently visible viewport.
    pub down: u8,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Reason the native main loop stopped.
pub enum GameExit {
    /// SDL close event or another host-side quit request.
    HostRequested,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Direction and fixture identities involved in one dungeon-level transition.
enum StairTravel {
    /// Move toward the surface through an upstairs fixture.
    Up,
    /// Move deeper through a downstairs fixture.
    Down,
}

impl StairTravel {
    /// Fixture required beneath the hero before travel may begin.
    const fn departure_fixture(self) -> TerrainFixtureKind {
        match self {
            Self::Up => TerrainFixtureKind::Upstairs,
            Self::Down => TerrainFixtureKind::Downstairs,
        }
    }

    /// Opposite fixture beside which the party arrives on the new level.
    const fn arrival_fixture(self) -> TerrainFixtureKind {
        match self {
            Self::Up => TerrainFixtureKind::Downstairs,
            Self::Down => TerrainFixtureKind::Upstairs,
        }
    }
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// One staircase endpoint in a generated level. Pairing by row-major ordinal
/// keeps both recovered stair pairs reversible instead of routing every stair
/// through the first fixture of the opposite kind.
struct StairArrival {
    kind: TerrainFixtureKind,
    ordinal: usize,
}

/// Cross-unit calls and host presentation used by the recovered entry unit.
/// Integer handler selectors remain data; the final composition dispatches
/// them to the matching translated Rust function.
pub trait GameInitServices: RandomSource + MessageSink + KeyInput {
    /// Pump host events and report whether the main loop should continue.
    fn game_loop_should_continue(&mut self) -> bool;
    /// Initialize the framebuffer, fonts, palette, and embedded pictures.
    fn initialize_graphics_resources(&mut self);
    /// Clear screen.
    fn clear_screen(&mut self);
    /// Hold an intro frame for its recovered presentation interval.
    fn startup_delay(&mut self, milliseconds: u32);
    /// Seed gameplay randomness through the platform's clock policy.
    fn seed_random_from_clock(&mut self);
    /// Run modal wait.
    fn run_modal_wait(&mut self);
    /// Show title information.
    fn show_title_information(&mut self);
    /// Set background colour.
    fn set_background_colour(&mut self, colour: u8);
    /// Select a difficulty and either create a new quest or load one.
    ///
    /// Returns `true` when `state` and `game` already contain a complete
    /// loaded dungeon and level generation must be skipped.
    fn setup_new_game(&mut self, state: &mut GameInitState, game: &mut GameState) -> bool;
    /// Save the complete quest without spending the hero's turn.
    fn save_game(&mut self, _state: &GameInitState, _game: &GameState) -> bool {
        false
    }
    /// Replace the complete quest without spending or advancing a turn.
    fn load_game(&mut self, _state: &mut GameInitState, _game: &mut GameState) -> bool {
        false
    }
    /// Advance calendar clock.
    fn advance_calendar_clock(&mut self, game: &mut GameState);
    /// Draw dungeon level heading.
    fn draw_dungeon_level_heading(&mut self, game: &GameState);
    /// Refresh creature panel.
    fn refresh_creature_panel(&mut self, game: &GameState, actor: Id<Actor>);
    /// Generate terrain and populate records for the current dungeon level.
    fn generate_level_map(&mut self, state: &mut MapState, game: &mut GameState);
    /// Manufacture and place a missing staircase required for safe arrival.
    /// Normal generation supplies two of each kind; this repairs older saves
    /// or recovered generation paths that fail to retain one.
    fn create_level_fixture(
        &mut self,
        game: &mut GameState,
        kind: TerrainFixtureKind,
    ) -> Option<Position>;
    /// Detach the hero and companions before the old level is razed.
    fn prepare_party_for_level_transition(&mut self, game: &mut GameState, hero: Id<Actor>);
    /// Place the player and companions at a valid level-entry position.
    fn replant_party(&mut self, game: &mut GameState, offset: Position);
    /// Refresh actor view edges.
    fn refresh_actor_view_edges(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Draw hit points.
    fn draw_hit_points(&mut self, game: &GameState, actor: Id<Actor>);
    /// Draw mana.
    fn draw_mana(&mut self, game: &GameState, actor: Id<Actor>);
    /// Draw time.
    fn draw_time(&mut self, game: &GameState);
    /// Compute scheduler pace after active and equipment modifiers.
    fn pace_after_effects(&mut self, game: &mut GameState, actor: Id<Actor>) -> GameWord;
    /// Compute effective sight range after darkness and actor modifiers.
    fn effective_seeing(&mut self, game: &GameState, actor: Id<Actor>) -> GameInt;
    /// Produce the observer-facing name of an actor.
    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String;
    /// Execute one non-player actor's recovered decision and action cycle.
    fn object_ai_turn(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Dispatch phase effect.
    fn dispatch_phase_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    ) -> GameInt;
    /// Dispatch pending action.
    fn dispatch_pending_action(&mut self, game: &mut GameState, actor: Id<Actor>) -> GameInt;
    /// Dispatch event.
    fn dispatch_event(&mut self, game: &mut GameState, event: Id<EventRecord>) -> GameInt;
    /// Dispatch effect handler.
    fn dispatch_effect_handler(
        &mut self,
        game: &mut GameState,
        context: EffectContext,
        effect: Id<EffectRecord>,
    ) -> GameInt;
    /// Dispatch one decoded player command to its gameplay subsystem.
    fn execute_player_command(
        &mut self,
        state: &mut GameInitState,
        game: &mut GameState,
        actor: Id<Actor>,
        command: PlayerCommand,
    ) -> bool;
    /// Choose actor direction.
    fn choose_actor_direction(&mut self, game: &GameState, actor: Id<Actor>) -> Option<Direction>;
    /// Update actor directed walk.
    fn update_actor_directed_walk(
        &mut self,
        state: &mut GameInitState,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    );
    /// Resolve one actor step, including blockers, combat, and cell effects.
    fn object_attempt_step(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool;
    /// Update actor rest.
    fn update_actor_rest(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Report whether a key is waiting without blocking the scheduler.
    fn keyboard_key_ready(&mut self) -> bool;
    /// Update native hover/menu state and return a pointer-selected action.
    /// Non-pointer frontends inherit the no-op implementation.
    fn poll_player_pointer(
        &mut self,
        _game: &mut GameState,
        _actor: Id<Actor>,
    ) -> Option<PlayerPointerAction> {
        None
    }
    /// Report whether a modal pointer overlay currently owns the map. Cursor
    /// blinking pauses so it cannot paint through a context menu.
    fn player_pointer_ui_active(&self) -> bool {
        false
    }
    /// Stop an active pointer walk or close its menu when keyboard input wins.
    fn cancel_player_pointer_input(&mut self, _game: &GameState) {}
    /// Tell click-to-walk whether its most recent step succeeded. A blocker
    /// ends the walk instead of repeatedly spending turns against one cell.
    fn finish_player_pointer_step(&mut self, _moved: bool) {}
    /// Toggle the player glyph during an idle input wait.
    fn blink_player_cursor(&mut self, game: &GameState, actor: Id<Actor>);
    /// Submit all pending drawing for native presentation.
    fn present_completed_frame(&mut self);
    /// Clear message area.
    fn clear_message_area(&mut self, state: &mut MapState);
    /// Render viewport cell.
    fn render_viewport_cell(
        &mut self,
        game: &GameState,
        screen: ViewportCell,
        map_position: Option<Position>,
        glyph: Option<u8>,
    );
    /// Draw layered viewport border.
    fn draw_layered_viewport_border(&mut self);
    /// Render help screen.
    fn render_help_screen(&mut self, title: &str, entries: &[&str]);
    /// Render continue prompt.
    fn render_continue_prompt(&mut self, prompt: &str);
    /// Shut down cleanly after a normal game exit.
    fn terminate_game(&mut self, game: &GameState) -> !;
    /// Present the completed-campaign epilogue and shut down successfully.
    fn show_victory_ending(&mut self, game: &GameState) -> !;
    /// Report recovered pool exhaustion and terminate safely.
    fn out_of_memory(&mut self, message: &str) -> !;
    /// Abort after detecting an impossible scheduler/event invariant.
    fn report_event_failure(&mut self, code: &str) -> !;
}

fn initialized_game_state() -> GameState {
    let mut game = GameState {
        map: MapGrid::new(MAP_ROWS, MAP_COLUMNS),
        viewport: Viewport {
            rows: VIEW_ROWS as u8,
            columns: VIEW_COLUMNS as u8,
            ..Viewport::default()
        },
        dungeon_level: STARTING_DUNGEON_LEVEL,
        calendar: Calendar {
            ticks: 10,
            hour: 23,
            day: 14,
            month: 0,
            year: 1_000,
        },
        ..GameState::default()
    };
    // The DOS executable's typed definition objects are initialized by the C
    // runtime before `main`.  Native Rust constructs the same ordinary values
    // explicitly at the equivalent boundary.
    crate::catalogs::initialize_game_catalogs(&mut game);
    game
}

/// Program entry: allocates the grid, the terrain grid, the three list
/// tables, and the kind name slots; clears every pool counter and list
/// head; brings up graphics and the title; then builds level 75 and
/// spins the game loop -- events due this tick, the phase turns, the
/// calendar. The native full campaign begins at depth one; the DOS source and
/// its checksum-exact level-75 bootstrap remain unchanged.
/// C: `gameinit.c::main`.
// @c-function main
pub fn main(state: &mut GameInitState, services: &mut impl GameInitServices) -> GameExit {
    let mut game = initialized_game_state();
    services.startup_delay(STARTUP_DELAY_MILLISECONDS);
    services.initialize_graphics_resources();
    services.clear_screen();
    services.seed_random_from_clock();
    clear_terrain_grid(&mut game);
    services.run_modal_wait();
    services.show_title_information();
    services.set_background_colour(DosColour::BrightBlue as u8);
    let loaded_game = services.setup_new_game(state, &mut game);
    services.set_background_colour(0);
    if loaded_game {
        services.draw_dungeon_level_heading(&game);
        if let Some(hero) = game.hero {
            services.refresh_creature_panel(&game, game.focus_actor.unwrap_or(hero));
            let top = game.viewport.top;
            let left = game.viewport.left;
            redraw_map_viewport(&mut game, services, top, left, true);
            services.refresh_actor_view_edges(&mut game, hero);
            services.draw_time(&game);
        }
    } else {
        initialize_level(state, &mut game, services);
        create_event_record(
            state,
            &mut game,
            0,
            None,
            None,
            None,
            INITIAL_WORLD_EVENT_DELAY,
            EventCallback::EffectHandler(DefinitionHandler::DrawSixLinePanelFifthAlias.id()),
            0,
        );
    }
    game.map_showing = true;

    while services.game_loop_should_continue() {
        let clock = game.game_clock;
        dispatch_deferred_events(state, &mut game, services, clock);
        if run_phase_turns(state, &mut game, services, clock) {
            continue;
        }
        if game.campaign_status == CampaignStatus::Victorious {
            services.show_victory_ending(&game);
        }
        game.game_clock = game.game_clock.wrapping_add(1);
        services.advance_calendar_clock(&mut game);
    }
    GameExit::HostRequested
}

/// Tear down the old map, generate the current depth, and replant the party.
/// C: `gameinit.c::initialize_level`.
// @c-function initialize_level
pub fn initialize_level(
    state: &mut GameInitState,
    game: &mut GameState,
    services: &mut impl GameInitServices,
) {
    initialize_level_at_fixture(state, game, services, None);
}

/// Generate a level and, when travelling by stairs, land beside the matching
/// return staircase instead of at an unrelated random floor cell.
fn initialize_level_at_fixture(
    state: &mut GameInitState,
    game: &mut GameState,
    services: &mut impl GameInitServices,
    arrival: Option<StairArrival>,
) {
    services.clear_screen();
    services.draw_dungeon_level_heading(game);
    let hero = game.hero.expect("new-game setup creates the hero");
    services.refresh_creature_panel(game, hero);
    let saved_display_updates = game.map_showing;
    game.map_showing = false;
    let restored_level = restore_parked_dungeon_level(game);
    if restored_level {
        // Preserve remembered glyphs and exploration while forcing the newly
        // activated framebuffer surface to repaint every saved cell.
        mark_terrain_grid(game);
    } else {
        clear_level_events(state, game);
        clear_terrain_grid(game);
        services.generate_level_map(&mut state.map, game);
    }
    let required_fixture = arrival.or_else(|| {
        // On the first floor the upstairs fixture is the dungeon entrance,
        // not an ordinary return stair. Starting on that fixture makes the
        // boundary message truthful and gives the campaign one unambiguous
        // surface endpoint.
        (game.dungeon_level == STARTING_DUNGEON_LEVEL).then_some(StairArrival {
            kind: TerrainFixtureKind::Upstairs,
            ordinal: 0,
        })
    });
    let entry = required_fixture
        .and_then(|required| {
            find_fixture_position(game, required.kind, required.ordinal)
                .or_else(|| find_fixture_position(game, required.kind, 0))
                .or_else(|| services.create_level_fixture(game, required.kind))
        })
        .unwrap_or_default();
    services.replant_party(game, entry);
    if let Some(required) = required_fixture {
        let hero_position = game.actors.get(hero).position;
        assert!(
            find_fixture_position_at(game, hero_position, required.kind).is_some(),
            "the party must arrive on its return staircase"
        );
    }
    services.draw_dungeon_level_heading(game);
    if arrival.is_some() {
        services.write_message_line("you arrive on the return staircase");
    }
    if depth_contains_sapphire(game.dungeon_level) {
        services.write_message_line("a sapphire hums somewhere on this level");
    } else if game.dungeon_level == STARTING_DUNGEON_LEVEL {
        services.write_message_line("your quest begins at the dungeon entrance");
    } else {
        services.write_message_line("you enter another dungeon level");
    }

    game.viewport.top = clamp_view_top_for(
        game,
        GameInt::from(game.actors.get(hero).position.row)
            - GameInt::from(game.viewport.rows) / VIEW_CENTER_DIVISOR,
    ) as u8;
    game.viewport.left = clamp_view_left_for(
        game,
        GameInt::from(game.actors.get(hero).position.column)
            - GameInt::from(game.viewport.columns) / VIEW_CENTER_DIVISOR,
    ) as u8;
    redraw_map_viewport(game, services, game.viewport.top, game.viewport.left, true);
    if !restored_level {
        crate::deitysys::ensure_level_events(game);
    }
    services.refresh_actor_view_edges(game, hero);
    game.map_showing = saved_display_updates;
}

/// Park the active floor after the party has been detached for stair travel.
///
/// Arena records are deliberately retained instead of serialized and rebuilt:
/// their typed identities therefore remain valid across maps, saves, and an
/// arbitrary number of return trips. Only the roots that make one floor live
/// are exchanged when the player changes depth.
fn park_active_dungeon_level(game: &mut GameState) {
    let level = DungeonLevelState {
        map: std::mem::replace(&mut game.map, MapGrid::new(MAP_ROWS, MAP_COLUMNS)),
        creature_head: game.creature_head.take(),
        event_queue: std::mem::take(&mut game.event_queue),
        parked_at_clock: game.game_clock,
        chosen_rubble_glyph: game.chosen_rubble_glyph,
        floor_scatter_enabled: game.floor_scatter_enabled,
    };
    assert!(
        game.dungeon_levels
            .insert(game.dungeon_level, level)
            .is_none(),
        "the active dungeon floor must not also be parked"
    );
    game.floor_scatter_enabled = false;
}

/// Reactivate a previously visited floor and freeze its scheduler while away.
///
/// The global game clock continues with the travelling party. Adding the
/// elapsed modular clock distance to the parked actors and events preserves
/// every remaining delay without allowing monsters, fields, or level timers
/// to age while their floor is inactive.
fn restore_parked_dungeon_level(game: &mut GameState) -> bool {
    let Some(level) = game.dungeon_levels.remove(&game.dungeon_level) else {
        return false;
    };
    let elapsed = game.game_clock.wrapping_sub(level.parked_at_clock);
    game.map = level.map;
    game.creature_head = level.creature_head;
    game.event_queue = level.event_queue;
    game.chosen_rubble_glyph = level.chosen_rubble_glyph;
    game.floor_scatter_enabled = level.floor_scatter_enabled;

    for actor in game.creature_ids() {
        game.actors.get_mut(actor).stored_moves = game
            .actors
            .get(actor)
            .stored_moves
            .wrapping_add(elapsed as GameWord);
    }
    for event in game.event_queue.iter().copied() {
        game.event_records.get_mut(event).due_tick =
            game.event_records.get(event).due_tick.wrapping_add(elapsed);
    }
    true
}

/// Remove recurring callbacks whose delay is derived from dungeon depth.
///
/// Stair travel must replace these records before `ensure_level_events`
/// computes the destination level's schedule; otherwise the first floor's
/// period would silently survive for the entire campaign.
fn clear_level_events(state: &mut GameInitState, game: &mut GameState) {
    let level_events: Vec<_> = game
        .event_queue
        .iter()
        .copied()
        .filter(|event| {
            matches!(
                game.event_records.get(*event).callback,
                EventCallback::LevelPeriodic | EventCallback::LevelDeep
            )
        })
        .collect();
    for event in level_events {
        recycle_event(state, game, event);
    }
}

/// Locate one fixture of `kind` by row-major ordinal.
fn find_fixture_position(
    game: &GameState,
    kind: TerrainFixtureKind,
    wanted_ordinal: usize,
) -> Option<Position> {
    let mut ordinal = 0;
    for row in 0..MAP_ROWS as u8 {
        for column in 0..MAP_COLUMNS as u8 {
            let position = Position::new(row, column);
            let mut item = game.map.cell(position).floor_items;
            while let Some(item_id) = item {
                let record = game.items.get(item_id);
                if record.item_class == crate::model::ItemClass::TerrainAndFixtures as u8
                    && record.kind == kind as u8
                {
                    if ordinal == wanted_ordinal {
                        return Some(position);
                    }
                    ordinal += 1;
                }
                item = record.next;
            }
        }
    }
    None
}

/// Return the row-major ordinal of the fixture under one exact square.
fn fixture_ordinal_at(
    game: &GameState,
    position: Position,
    kind: TerrainFixtureKind,
) -> Option<usize> {
    (0..)
        .map_while(|ordinal| find_fixture_position(game, kind, ordinal))
        .position(|candidate| candidate == position)
}

/// Use the staircase beneath the hero and rebuild the adjacent dungeon level.
///
/// The party is collected and detached before map generation because the
/// recovered razing pass frees every actor still linked into the old map.
fn travel_by_stairs(
    state: &mut GameInitState,
    game: &mut GameState,
    services: &mut impl GameInitServices,
    hero: Id<Actor>,
    travel: StairTravel,
) -> bool {
    let position = game.actors.get(hero).position;
    if find_fixture_position_at(game, position, travel.departure_fixture()).is_none() {
        let direction = match travel {
            StairTravel::Up => "upstairs",
            StairTravel::Down => "downstairs",
        };
        services.write_message_line(&format!("there are no {direction} here"));
        return false;
    }
    if travel == StairTravel::Up && game.dungeon_level == STARTING_DUNGEON_LEVEL {
        services.write_message_line("the dungeon entrance is already above you");
        return false;
    }

    let departure_ordinal = fixture_ordinal_at(game, position, travel.departure_fixture())
        .expect("the validated departure staircase has a row-major ordinal");

    let pace = services.pace_after_effects(game, hero);
    game.actors.get_mut(hero).stored_moves = game.actors.get(hero).stored_moves.wrapping_add(pace);
    services.prepare_party_for_level_transition(game, hero);
    park_active_dungeon_level(game);
    match travel {
        StairTravel::Up => game.dungeon_level -= 1,
        StairTravel::Down => game.dungeon_level += 1,
    }
    initialize_level_at_fixture(
        state,
        game,
        services,
        Some(StairArrival {
            kind: travel.arrival_fixture(),
            ordinal: departure_ordinal,
        }),
    );
    true
}

/// Return the matching fixture under one exact map position.
fn find_fixture_position_at(
    game: &GameState,
    position: Position,
    kind: TerrainFixtureKind,
) -> Option<Id<Item>> {
    let mut item = game.map.cell(position).floor_items;
    while let Some(item_id) = item {
        let record = game.items.get(item_id);
        if record.item_class == crate::model::ItemClass::TerrainAndFixtures as u8
            && record.kind == kind as u8
        {
            return Some(item_id);
        }
        item = record.next;
    }
    None
}

/// The out-of-memory bailout (MAJIK+0x04716, catalog 17 OUT_OF_MEMORY):
/// shut the graphics driver down, print "no memory", and exit.
/// C: `gameinit.c::out_of_memory_exit`.
// @c-function out_of_memory_exit
pub fn out_of_memory_exit(services: &mut impl GameInitServices) -> ! {
    services.clear_screen();
    services.out_of_memory("no memory")
}

fn next_record_after_run(game: &GameState, first: Id<EffectRecord>) -> Option<Id<EffectRecord>> {
    let mut tail = first;
    while game.effects.get(tail).flags.contains(EffectFlags::CHAINED) {
        let Some(next) = game.effects.get(tail).next else {
            break;
        };
        tail = next;
    }
    game.effects.get(tail).next
}

/// The phase turn loop (MAJIK+0x4747): for every creature whose turn
/// clock equals the argument, rolls two d10s for hit-point and mana
/// regeneration (redrawing the panel when it is the hero's), runs its
/// tag-0x3fe and then tag-0x414 effects through the handler table, lets
/// it act -- the input pump for the hero, the creature turn otherwise,
/// or its pending action when state bit 4 is set -- and, if its clock
/// still has not moved, complains ("monclock not incd") and banks its
/// pace in. The walk restarts from the list head after every processed
/// creature, because processing can unlink records.
/// C: `gameinit.c::run_phase_turns`.
// @c-function run_phase_turns
pub fn run_phase_turns(
    state: &mut GameInitState,
    game: &mut GameState,
    services: &mut impl GameInitServices,
    clock: GameClock,
) -> bool {
    let mut actor = game.creature_head;
    while let Some(actor_id) = actor {
        if game.actors.get(actor_id).stored_moves != clock as GameWord {
            actor = game.actors.get(actor_id).next;
            continue;
        }

        let mut handler_result = 0;
        let mut player_result = 0;
        game.focus_actor = Some(actor_id);

        let regeneration_threshold = if game.hero == Some(actor_id) {
            hero_regeneration_threshold(game.difficulty)
        } else {
            REGENERATION_ROLL_UNDER
        };
        if services.random_below(REGENERATION_ROLL_FACES) < regeneration_threshold {
            let recovered = GameInt::from(
                game.actors.get(actor_id).stats.base_stats[ActorAttribute::Constitution.index()],
            ) / REGENERATION_STAT_DIVISOR
                + 1;
            let stats = &mut game.actors.get_mut(actor_id).stats;
            stats.hit_points = stats
                .hit_points
                .wrapping_add(recovered)
                .min(stats.maximum_hit_points);
            if game.hero == Some(actor_id) {
                services.draw_hit_points(game, actor_id);
            }
        }
        if services.random_below(REGENERATION_ROLL_FACES) < regeneration_threshold {
            let recovered = GameInt::from(
                game.actors.get(actor_id).stats.base_stats[ActorAttribute::Intelligence.index()],
            ) / REGENERATION_STAT_DIVISOR
                + 1;
            let stats = &mut game.actors.get_mut(actor_id).stats;
            stats.mana = GameInt::from(stats.mana)
                .wrapping_add(recovered)
                .min(GameInt::from(stats.maximum_mana)) as u8;
            if game.hero == Some(actor_id) {
                services.draw_mana(game, actor_id);
            }
        }

        let hero = game.hero.expect("phase turns require the hero");
        let shown_hero_hit_points = game.actors.get(hero).stats.hit_points;
        let mut record = game.effects.find_by_tag(
            game.actors.get(actor_id).effects,
            EffectTagId::PreActionPhase.id(),
        );
        while let Some(effect) = record {
            let after_run = next_record_after_run(game, effect);
            if game.effects.get(effect).handler != 0 {
                handler_result = services.dispatch_phase_effect(game, actor_id, effect);
                if handler_result != 0 {
                    break;
                }
            }
            if handler_result != 0 && game.effects.get(effect).flags.0 != EffectFlags::FREED {
                let _ = detach_and_free_effect(state, game, services, actor_id, Some(effect));
            }
            record = game
                .effects
                .find_by_tag(after_run, EffectTagId::PreActionPhase.id());
        }

        if handler_result == 0 {
            let mut action_record = game.effects.find_by_tag(
                game.actors.get(actor_id).effects,
                EffectTagId::ActionPhase.id(),
            );
            if action_record.is_none() {
                if game
                    .actors
                    .get(actor_id)
                    .state_flags
                    .contains(ActorStateFlags::CASTING)
                {
                    if game.actors.get(actor_id).pending_action.is_some() {
                        let _ = services.dispatch_pending_action(game, actor_id);
                    }
                } else if game.hero == Some(actor_id) {
                    player_result = player_input_loop(state, game, services, actor_id);
                    if player_result == PLAYER_LOADED_GAME {
                        return true;
                    }
                } else {
                    creature_turn(state, game, services, actor_id);
                }
            } else {
                if game
                    .actors
                    .get(actor_id)
                    .state_flags
                    .contains(ActorStateFlags::CASTING)
                    && game.actors.get(actor_id).pending_action.is_some()
                {
                    handler_result = services.dispatch_pending_action(game, actor_id);
                }
                while handler_result == 0 {
                    let Some(effect) = action_record else {
                        break;
                    };
                    let next = game.effects.get(effect).next;
                    if game.effects.get(effect).handler != 0 {
                        handler_result = services.dispatch_phase_effect(game, actor_id, effect);
                        if handler_result != 0 {
                            break;
                        }
                    }
                    action_record = game
                        .effects
                        .find_by_tag(next, EffectTagId::ActionPhase.id());
                }
            }

            let current_hit_points = game.actors.get(hero).stats.hit_points;
            if current_hit_points != shown_hero_hit_points {
                services.draw_hit_points(game, hero);
            }
        }

        if player_result == 0
            && !game
                .actors
                .get(actor_id)
                .state_flags
                .contains(ActorStateFlags::GONE)
            && game.actors.get(actor_id).stored_moves == clock as GameWord
        {
            services.write_message_line("monclock not incd");
            let pace = services.pace_after_effects(game, actor_id);
            game.actors.get_mut(actor_id).stored_moves =
                game.actors.get(actor_id).stored_moves.wrapping_add(pace);
        }
        actor = game.creature_head;
    }
    false
}

/// Returns the keypad-style direction (1..9, never 5) whose row and
/// column steps match the delta's signs, or 0 when none does. The scan
/// only ever accepts matching row and column indexes.
/// C: `gameinit.c::direction_from_delta`.
// @c-function direction_from_delta
pub fn direction_from_delta(row_delta: GameInt, column_delta: GameInt) -> Option<Direction> {
    let row_sign = row_delta.signum();
    let column_sign = column_delta.signum();
    Direction::ALL.into_iter().find(|direction| {
        direction.row_step() == row_sign && direction.column_step() == column_sign
    })
}

fn direction_step(direction: Option<Direction>) -> (GameInt, GameInt) {
    direction
        .map(|direction| (direction.row_step(), direction.column_step()))
        .unwrap_or((0, 0))
}

/// Picks the direction pointing from the target toward the actor (that
/// is, directly away from the target). While the square one step that
/// way refuses the record, rerolls up to sixteen times -- the reroll
/// spins until its odd d9-doubled draw lands on five, so every retry
/// yields direction 5. Answers the direction, or 0 after sixteen
/// failures.
/// C: `gameinit.c::choose_direction_away`.
// @c-function choose_direction_away
pub fn choose_direction_away(
    game: &GameState,
    services: &mut impl GameInitServices,
    actor: Id<Actor>,
    target: Id<Actor>,
) -> Option<Direction> {
    let actor_position = game.actors.get(actor).position;
    let target_position = game.actors.get(target).position;
    let mut direction = direction_from_delta(
        GameInt::from(actor_position.row) - GameInt::from(target_position.row),
        GameInt::from(actor_position.column) - GameInt::from(target_position.column),
    );
    let mut attempts = 0;
    loop {
        let (row_step, column_step) = direction_step(direction);
        let accepts = cell_accepts_object(
            game,
            GameInt::from(actor_position.row) + row_step,
            GameInt::from(actor_position.column) + column_step,
        );
        if accepts || attempts >= DIRECTION_RETRY_LIMIT {
            break;
        }

        // The recovered expression only exits its inner loop when the odd
        // transformed d9 result is five. Thus every retry chooses the centre
        // square, which remains occupied by the actor, before trying again.
        loop {
            let zero_based = services.random_below(DIRECTION_ROLL_FACES) - 1;
            if zero_based.wrapping_mul(2).wrapping_add(1) == CENTER_DIRECTION {
                direction = None;
                break;
            }
        }
        attempts += 1;
    }
    (attempts < DIRECTION_RETRY_LIMIT)
        .then_some(direction)
        .flatten()
}

fn cell_has_effect(game: &GameState, position: Position, kind: EffectKind) -> bool {
    game.effects
        .find_by_kind(game.map.cell(position).effects, kind)
        .is_some()
}

/// Does this creature notice the hero (MAJIK+0x4C8B)? The hero must be
/// inside the creature's hearing radius (level/2 + 10). A sleeping
/// creature can be woken by footsteps -- a 2-in-40 roll within ten
/// squares, or automatically within three -- unless a muffling record
/// (kind 0x98) lies on either square or the hero treads softly. An awake
/// one climbs the temperament ladder (7/8/4/5 always hunt; 0 timid hunts
/// only past hero rank 5; 6 wary only under hero rank 3; 2 and 5 give up
/// on a d20 under 5) and then fixes on the hero if it can see it,
/// printing `"the <name> sees you."` when the hero can see it back.
/// C: `gameinit.c::update_actor_awareness`.
// @c-function update_actor_awareness
pub fn update_actor_awareness(
    game: &mut GameState,
    services: &mut impl GameInitServices,
    actor: Id<Actor>,
) -> bool {
    if game
        .actors
        .get(actor)
        .modes
        .contains(ActorModes::NEVER_NOTICES)
    {
        return false;
    }
    let hero = game.hero.expect("awareness checks require the hero");
    let actor_position = game.actors.get(actor).position;
    let hero_position = game.actors.get(hero).position;
    let hearing_radius = GameInt::from(game.actors.get(actor).level) / AWARENESS_LEVEL_DIVISOR
        + AWARENESS_HEARING_BASE;
    let row_difference = GameInt::from(hero_position.row) - GameInt::from(actor_position.row);
    let column_difference =
        GameInt::from(hero_position.column) - GameInt::from(actor_position.column);
    let distance_squared = row_difference.wrapping_mul(row_difference)
        + column_difference.wrapping_mul(column_difference);
    if hearing_radius.wrapping_mul(hearing_radius) <= distance_squared {
        return false;
    }

    if services.random_below(WAKE_ROLL_FACES) < WAKE_ROLL_UNDER
        && distance_squared <= FOOTSTEP_RANGE_SQUARED
        && game
            .actors
            .get(actor)
            .state_flags
            .contains(ActorStateFlags::ASLEEP)
        && !cell_has_effect(game, hero_position, EffectKindId::SilencingField.id())
        && !game.actors.get(hero).modes.contains(ActorModes::FLYING)
    {
        game.actors
            .get_mut(actor)
            .state_flags
            .set_exclusive_mode(ActorStateFlags::HUNTING);
    }

    if game.actors.get(actor).quarry.is_some_and(|quarry| {
        !game
            .actors
            .get(quarry)
            .state_flags
            .contains(ActorStateFlags::GONE)
    }) {
        game.actors
            .get_mut(actor)
            .state_flags
            .set_exclusive_mode(ActorStateFlags::HUNTING);
    }

    if distance_squared <= CLOSE_RANGE_SQUARED
        && game
            .actors
            .get(actor)
            .state_flags
            .contains(ActorStateFlags::ASLEEP)
    {
        if cell_has_effect(game, hero_position, EffectKindId::SilencingField.id())
            || cell_has_effect(game, actor_position, EffectKindId::SilencingField.id())
        {
            if find_visible_actor(game, services, hero_position, actor_position).is_some() {
                services.write_message_line("it cannot hear your feet");
            }
            return false;
        }
        if find_visible_actor(game, services, actor_position, hero_position).is_some()
            && !game.actors.get(hero).modes.contains(ActorModes::FLYING)
        {
            services.write_message_line("your footsteps awoke the monster");
            game.actors
                .get_mut(actor)
                .state_flags
                .set_exclusive_mode(ActorStateFlags::HUNTING);
        }
    }

    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::ASLEEP)
    {
        return false;
    }

    let temperament = game.actors.get(actor).disposition.temperament();
    let temperament_kind = ActorTemperament::from_ordinal(temperament);
    let always_hunts = matches!(
        temperament_kind,
        Some(
            ActorTemperament::NeutralEvil
                | ActorTemperament::ChaoticEvil
                | ActorTemperament::TrueNeutral
                | ActorTemperament::ChaoticNeutral
        )
    );
    if !always_hunts {
        let lawful_good_rejects = temperament_kind != Some(ActorTemperament::LawfulGood)
            || game.actors.get(hero).disposition.temperament() <= TIMID_HERO_LIMIT;
        let lawful_evil_rejects = temperament_kind != Some(ActorTemperament::LawfulEvil)
            || game.actors.get(hero).disposition.temperament() >= WARY_HERO_MINIMUM;
        if lawful_good_rejects && lawful_evil_rejects {
            if matches!(
                temperament_kind,
                Some(ActorTemperament::ChaoticGood | ActorTemperament::ChaoticNeutral)
            ) {
                if services.random_below(RECONSIDER_ROLL_FACES) < RECONSIDER_ROLL_UNDER {
                    return false;
                }
            } else {
                return false;
            }
        }
    }

    if let Some(spotted_hero) = find_visible_actor(game, services, actor_position, hero_position) {
        game.actors.get_mut(actor).quarry = Some(spotted_hero);
        if find_visible_actor(game, services, hero_position, actor_position).is_some() {
            let description = services.describe_actor(game, actor);
            services.write_message_line(&format!("the {description} sees you."));
        }
        return true;
    }
    false
}

#[derive(Clone, Copy)]
/// Dominant axis used by the recovered line-of-sight rasterizer.
enum LineShape {
    /// Row and column advance together by one cell.
    Diagonal,
    /// Row is fixed and only the column changes.
    SingleRow,
    /// Column is fixed and only the row changes.
    SingleColumn,
    /// Columns advance one at a time while the equation derives rows.
    ColumnMajor,
    /// Rows advance one at a time while the equation derives columns.
    RowMajor,
}

fn line_shape(row_delta: GameInt, column_delta: GameInt) -> LineShape {
    let row_distance = row_delta.abs();
    let column_distance = column_delta.abs();
    let mut shape = if row_distance == column_distance {
        LineShape::Diagonal
    } else if column_distance > row_distance {
        LineShape::ColumnMajor
    } else {
        LineShape::RowMajor
    };
    if row_distance == 0 {
        shape = LineShape::SingleRow;
    }
    if column_distance == 0 {
        shape = LineShape::SingleColumn;
    }
    shape
}

#[derive(Clone, Copy)]
/// Integer line equation used to test every square between two actors.
struct LineEquation {
    /// Axis strategy selected from the original deltas.
    shape: LineShape,
    /// Unit row movement toward the target.
    row_step: GameInt,
    /// Unit column movement toward the target.
    column_step: GameInt,
    /// Signed row distance from observer to target.
    original_row_delta: GameInt,
    /// Signed column distance from observer to target.
    original_column_delta: GameInt,
    /// Constant term of the recovered two-dimensional line equation.
    line_constant: GameInt,
}

impl LineEquation {
    fn new(row: GameInt, column: GameInt, target: Position) -> Self {
        let original_row_delta = GameInt::from(target.row) - row;
        let original_column_delta = GameInt::from(target.column) - column;
        Self {
            shape: line_shape(original_row_delta, original_column_delta),
            row_step: if original_row_delta > 0 { 1 } else { -1 },
            column_step: if original_column_delta > 0 { 1 } else { -1 },
            original_row_delta,
            original_column_delta,
            line_constant: -original_column_delta * row + original_row_delta * column,
        }
    }

    fn advance(self, row: &mut GameInt, column: &mut GameInt) {
        match self.shape {
            LineShape::Diagonal => {
                *row += self.row_step;
                *column += self.column_step;
            }
            LineShape::SingleRow => *column += self.column_step,
            LineShape::SingleColumn => *row += self.row_step,
            LineShape::ColumnMajor => {
                *column += self.column_step;
                *row = (self.line_constant - self.original_row_delta * *column)
                    / -self.original_column_delta;
            }
            LineShape::RowMajor => {
                *row += self.row_step;
                *column = (self.original_column_delta * *row + self.line_constant)
                    / self.original_row_delta;
            }
        }
    }
}

/// Return the first actor on a cell that is not hidden from the observer.
/// C: `gameinit.c::find_visible_actor`.
// @c-function find_visible_actor
pub fn find_visible_actor(
    game: &GameState,
    services: &mut impl GameInitServices,
    start: Position,
    target: Position,
) -> Option<Id<Actor>> {
    let source_actor = game.map.cell(start).actor?;
    let mut row = GameInt::from(start.row);
    let mut column = GameInt::from(start.column);
    let target_row = GameInt::from(target.row);
    let target_column = GameInt::from(target.column);
    if (target_row - row).abs() > SIGHT_RADIUS
        || (target_column - column).abs() > SIGHT_RADIUS
        || game
            .actors
            .get(source_actor)
            .modes
            .contains(ActorModes::CANNOT_SEE)
    {
        return None;
    }
    let ignores_obstacles = game
        .actors
        .get(source_actor)
        .state_flags
        .contains(ActorStateFlags::SEES_THROUGH_WALLS);
    let threshold = PERCENT_SCALE - services.effective_seeing(game, source_actor);
    let line = LineEquation::new(row, column, target);
    let mut remaining_row = line.original_row_delta;
    let mut remaining_column = line.original_column_delta;
    while remaining_row != 0 || remaining_column != 0 {
        line.advance(&mut row, &mut column);
        if !game.map.contains(Position::new(row as u8, column as u8)) {
            return None;
        }
        if !ignores_obstacles
            && !cell_transmits_sight(game, row, column)
            && (row != target_row || column != target_column)
        {
            return None;
        }
        remaining_row = target_row - row;
        remaining_column = target_column - column;
    }
    let target_actor = game.map.cell(target).actor?;
    if noticing_roll(game, target) < threshold {
        return None;
    }
    if game
        .actors
        .get(target_actor)
        .state_flags
        .contains(ActorStateFlags::HIDDEN)
        && !game
            .actors
            .get(source_actor)
            .state_flags
            .contains(ActorStateFlags::SEES_HIDDEN)
    {
        return None;
    }
    Some(target_actor)
}

fn item_chain_blocks_sight(game: &GameState, mut item: Option<Id<Item>>) -> bool {
    while let Some(item_id) = item {
        let effects = game.items.get(item_id).effects;
        if game
            .effects
            .find_by_kind(effects, EffectKindId::BlocksCell.id())
            .is_some()
            && game
                .effects
                .find_by_kind(effects, EffectKindId::ConcealedItem.id())
                .is_none()
        {
            return true;
        }
        item = game.items.get(item_id).next;
    }
    false
}

/// Test line of sight from an actor to a map coordinate using the recovered
/// opaque-cell and visibility rules.
/// C: `gameinit.c::can_see_coordinate`.
// @c-function can_see_coordinate
pub fn can_see_coordinate(
    game: &GameState,
    services: &mut impl GameInitServices,
    actor: Id<Actor>,
    target: Position,
) -> bool {
    let origin = game.actors.get(actor).position;
    let mut row = GameInt::from(origin.row);
    let mut column = GameInt::from(origin.column);
    let target_row = GameInt::from(target.row);
    let target_column = GameInt::from(target.column);
    if !position_in_bounds(row, column)
        || (target_row - row).abs() > SIGHT_RADIUS
        || (target_column - column).abs() > SIGHT_RADIUS
        || game
            .actors
            .get(actor)
            .modes
            .contains(ActorModes::CANNOT_SEE)
    {
        return false;
    }
    let threshold = PERCENT_SCALE - services.effective_seeing(game, actor);
    if noticing_roll(game, target) < threshold {
        return false;
    }
    let ignores_obstacles = game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::SEES_THROUGH_WALLS);
    let line = LineEquation::new(row, column, target);
    let mut remaining_row = line.original_row_delta;
    let mut remaining_column = line.original_column_delta;
    while remaining_row != 0 || remaining_column != 0 {
        line.advance(&mut row, &mut column);
        if row < 0 || column < 0 {
            return false;
        }
        let position = Position::new(row as u8, column as u8);
        if !game.map.contains(position) {
            return false;
        }
        remaining_row = target_row - row;
        remaining_column = target_column - column;
        let cell = game.map.cell(position);
        let blocks = (!ignores_obstacles
            && (game
                .effects
                .find_by_kind(cell.effects, EffectKindId::BlocksCell.id())
                .is_some()
                || item_chain_blocks_sight(game, cell.floor_items)
                || cell.terrain == TerrainKind::WALLED))
            || cell.terrain == TerrainKind::WALL;
        if blocks {
            return remaining_row == 0 && remaining_column == 0;
        }
    }
    true
}

/// The creature turn (MAJIK+0x55F9): a banked (asleep) creature only
/// re-rolls its noticing check and banks its pace as turn credit;
/// anything else notices once while it still has no quarry, then takes
/// its AI turn.
/// C: `gameinit.c::creature_turn`.
// @c-function creature_turn
pub fn creature_turn(
    _state: &mut GameInitState,
    game: &mut GameState,
    services: &mut impl GameInitServices,
    actor: Id<Actor>,
) {
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::ASLEEP)
    {
        let _ = update_actor_awareness(game, services, actor);
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(pace);
        return;
    }
    if game.actors.get(actor).quarry.is_none() {
        let _ = update_actor_awareness(game, services, actor);
    }
    services.object_ai_turn(game, actor);
}

/// Blank every drawn cell and mark it changed, forcing a full redraw.
/// C: `gameinit.c::clear_terrain_grid`.
// @c-function clear_terrain_grid
pub fn clear_terrain_grid(game: &mut GameState) {
    clear_native_terrain_grid(game);
}

/// Mark every drawn cell changed without blanking it.
/// C: `gameinit.c::mark_terrain_grid`.
// @c-function mark_terrain_grid
pub fn mark_terrain_grid(game: &mut GameState) {
    mark_native_terrain_grid(game);
}

/// Historical C name: this clamps the viewport's left map coordinate.
/// C: `gameinit.c::clamp_panel_row`.
// @c-function clamp_panel_row
pub fn clamp_panel_row(panel_row: GameInt) -> GameInt {
    panel_row.clamp(0, MAXIMUM_VIEW_LEFT)
}

/// Historical C name: this clamps the viewport's top map coordinate.
/// C: `gameinit.c::clamp_panel_column`.
// @c-function clamp_panel_column
pub fn clamp_panel_column(panel_column: GameInt) -> GameInt {
    panel_column.clamp(0, MAXIMUM_VIEW_TOP)
}

/// Clamp a proposed viewport left edge to the map's horizontal limits.
pub fn clamp_view_left(view_left: GameInt) -> GameInt {
    clamp_panel_row(view_left)
}

/// Clamp a proposed viewport top edge to the map's vertical limits.
pub fn clamp_view_top(view_top: GameInt) -> GameInt {
    clamp_panel_column(view_top)
}

/// Clamp a native viewport left edge using its current dynamic height.
pub fn clamp_view_left_for(game: &GameState, view_left: GameInt) -> GameInt {
    let maximum = MAP_COLUMNS as GameInt - GameInt::from(game.viewport.columns);
    view_left.clamp(0, maximum.max(0))
}

/// Clamp a native viewport top edge using its current dynamic width.
pub fn clamp_view_top_for(game: &GameState, view_top: GameInt) -> GameInt {
    let maximum = MAP_ROWS as GameInt - GameInt::from(game.viewport.rows);
    view_top.clamp(0, maximum.max(0))
}

/// Roll `rolls` dice of `sides` faces onto a base (image 0x5923;
/// catalog ROLL_DICE_POOL); zero faces returns the base alone.
/// C: `gameinit.c::roll_dice_total`.
// @c-function roll_dice_total
pub fn roll_dice_total(
    services: &mut impl RandomSource,
    base: GameInt,
    rolls: GameInt,
    sides: GameInt,
) -> GameInt {
    if sides == 0 {
        return base;
    }
    let mut total = 0i16;
    for _ in 0..rolls.max(0) {
        total = total.wrapping_add(services.random_below(sides));
    }
    base.wrapping_add(total)
}

/// Build a nibble-spaced mask of which of the record's three pointers
/// and trailing word are set.
/// C: `gameinit.c::pointer_flag_mask`.
// @c-function pointer_flag_mask
pub fn pointer_flag_mask(record: &EventRecord) -> GameWord {
    let mut mask = 0;
    if record.held_actor.is_some() {
        mask |= EVENT_HAS_FIRST_ARGUMENT;
    }
    if record.held_item.is_some() {
        mask |= EVENT_HAS_SECOND_ARGUMENT;
    }
    if record.held_effect.is_some() {
        mask |= EVENT_HAS_THIRD_ARGUMENT;
    }
    if record.integer_argument != 0 {
        mask |= EVENT_HAS_INTEGER_ARGUMENT;
    }
    mask
}

fn key_scrolls_toward_far_column(key: KeyCode) -> bool {
    matches!(
        GameKey::from_code(key),
        Some(GameKey::Down | GameKey::End | GameKey::PageDown)
    )
}

fn key_scrolls_toward_near_column(key: KeyCode) -> bool {
    matches!(
        GameKey::from_code(key),
        Some(GameKey::Up | GameKey::Home | GameKey::PageUp)
    )
}

fn key_scrolls_toward_far_row(key: KeyCode) -> bool {
    matches!(
        GameKey::from_code(key),
        Some(GameKey::PageUp | GameKey::Right | GameKey::PageDown)
    )
}

fn key_scrolls_toward_near_row(key: KeyCode) -> bool {
    matches!(
        GameKey::from_code(key),
        Some(GameKey::Left | GameKey::Home | GameKey::End)
    )
}

/// MAJIK+0x570A: after the creature at (row, column) moves with the given
/// arrow-key code, scrolls the view when it stands within `margin`
/// squares of the edge it is moving toward, or recentres outright when
/// it left the view. Answers 1 when the view was redrawn. The style
/// argument is never read.
/// C: `gameinit.c::adjust_scrolling_view`.
// @c-function adjust_scrolling_view
pub fn adjust_scrolling_view(
    game: &mut GameState,
    services: &mut impl GameInitServices,
    position: Position,
    key: KeyCode,
    margin: GameInt,
) -> bool {
    let Some(focus_creature) = game.map.cell(position).actor else {
        return false;
    };
    if !record_is_in_view(game, focus_creature) {
        let focus = game.actors.get(focus_creature).position;
        game.viewport.top = clamp_view_top_for(
            game,
            GameInt::from(focus.row) - GameInt::from(game.viewport.rows) / VIEW_CENTER_DIVISOR,
        ) as u8;
        game.viewport.left = clamp_view_left_for(
            game,
            GameInt::from(focus.column)
                - GameInt::from(game.viewport.columns) / VIEW_CENTER_DIVISOR,
        ) as u8;
        redraw_map_viewport(game, services, game.viewport.top, game.viewport.left, false);
        return true;
    }

    let row = GameInt::from(position.row);
    let column = GameInt::from(position.column);
    let top = GameInt::from(game.viewport.top);
    let left = GameInt::from(game.viewport.left);
    let rows = GameInt::from(game.viewport.rows);
    let columns = GameInt::from(game.viewport.columns);
    let mut redraw = false;
    if column >= left + columns - margin && key_scrolls_toward_far_column(key) {
        let next = left + columns - margin * SCROLL_STEP;
        game.viewport.left = clamp_view_left_for(game, next) as u8;
        redraw = game.viewport.drawn_left != game.viewport.left;
    }
    if !redraw && column <= left + margin && key_scrolls_toward_near_column(key) {
        game.viewport.left = clamp_view_left_for(game, margin * SCROLL_STEP + left - columns) as u8;
        redraw = game.viewport.drawn_left != game.viewport.left;
    }
    if !redraw && row >= top + rows - margin && key_scrolls_toward_far_row(key) {
        let next = top + rows - margin * SCROLL_STEP;
        game.viewport.top = clamp_view_top_for(game, next) as u8;
        redraw = game.viewport.drawn_top != game.viewport.top;
    }
    if !redraw && row <= top + margin && key_scrolls_toward_near_row(key) {
        game.viewport.top = clamp_view_top_for(game, margin * SCROLL_STEP + top - rows) as u8;
        redraw = game.viewport.drawn_top != game.viewport.top;
    }
    if redraw {
        redraw_map_viewport(game, services, game.viewport.top, game.viewport.left, false);
    }
    redraw
}

/// Flushes stdin, prints the continue prompt at the top corner, and
/// blocks on getc for the RETURN; the key itself is discarded.
/// C: `gameinit.c::wait_for_continue_key`.
// @c-function wait_for_continue_key
pub fn wait_for_continue_key(services: &mut impl GameInitServices) {
    services.render_continue_prompt(" - strike <RETURN> to continue - ");
    let _ = read_key_code(services);
}

fn map_glyph(game: &GameState, row: GameInt, column: GameInt) -> Option<u8> {
    if !(0..=LAST_MAP_ROW).contains(&row) || !(0..=LAST_MAP_COLUMN).contains(&column) {
        return None;
    }
    Some(
        game.map
            .cell(Position::new(row as u8, column as u8))
            .screen
            .glyph,
    )
}

/// REDRAW_VIEW (MAJIK+0x59E6): draws the view whose top-left map square
/// is (source_row_start, source_column_start), erasing with the wipe
/// image and skipping squares whose glyph the last-drawn corner already
/// shows -- unless force_redraw insists. Map rows run across the screen,
/// columns down.
/// C: `gameinit.c::redraw_map_viewport`.
// @c-function redraw_map_viewport
pub fn redraw_map_viewport(
    game: &mut GameState,
    services: &mut impl GameInitServices,
    source_row_start: u8,
    source_column_start: u8,
    force_redraw: bool,
) {
    redraw_map_surface(
        game,
        services,
        source_row_start,
        source_column_start,
        game.viewport.rows,
        game.viewport.columns,
        force_redraw,
    );
}

/// Draw an explicitly sized cell surface from one dungeon origin.
///
/// The recovered DOS path uses [`redraw_map_viewport`], whose surface and
/// semantic viewport are the same size. The native compositor keeps a larger
/// overdraw surface behind the visible crop so a continuous zoom never has to
/// resize and repaint the framebuffer at every cell-count boundary.
pub(crate) fn redraw_map_surface(
    game: &mut GameState,
    services: &mut impl GameInitServices,
    source_row_start: u8,
    source_column_start: u8,
    rows: u8,
    columns: u8,
    force_redraw: bool,
) {
    for row_offset in 0..rows {
        for column_offset in 0..columns {
            let source_row = GameInt::from(source_row_start) + GameInt::from(row_offset);
            let source_column = GameInt::from(source_column_start) + GameInt::from(column_offset);
            let glyph = map_glyph(game, source_row, source_column);
            let old_glyph = map_glyph(
                game,
                GameInt::from(game.viewport.drawn_top) + GameInt::from(row_offset),
                GameInt::from(game.viewport.drawn_left) + GameInt::from(column_offset),
            );
            let changed = force_redraw || glyph.is_none() || glyph != old_glyph;
            if changed {
                let visible_glyph = glyph.filter(|character| *character != b' ');
                let map_position =
                    glyph.map(|_| Position::new(source_row as u8, source_column as u8));
                services.render_viewport_cell(
                    game,
                    ViewportCell {
                        across: row_offset,
                        down: column_offset,
                    },
                    map_position,
                    visible_glyph,
                );
            }
        }
    }
    game.viewport.drawn_top = source_row_start;
    game.viewport.drawn_left = source_column_start;
    if force_redraw {
        services.draw_layered_viewport_border();
    }
}

/// Test whether an actor's map position lies inside the current viewport.
/// C: `gameinit.c::record_is_in_view`.
// @c-function record_is_in_view
pub fn record_is_in_view(game: &GameState, actor: Id<Actor>) -> bool {
    position_is_in_view(game, game.actors.get(actor).position)
}

/// True when a square lies inside the shown view rectangle (image
/// 0x5C03; catalog SQUARE_WITHIN_VIEW).
/// C: `gameinit.c::position_is_in_view`.
// @c-function position_is_in_view
pub fn position_is_in_view(game: &GameState, position: Position) -> bool {
    let row = GameInt::from(position.row);
    let column = GameInt::from(position.column);
    row >= GameInt::from(game.viewport.top)
        && row < GameInt::from(game.viewport.top) + GameInt::from(game.viewport.rows)
        && column >= GameInt::from(game.viewport.left)
        && column < GameInt::from(game.viewport.left) + GameInt::from(game.viewport.columns)
}

/// Draws the two-column command summary over the play field, waits for a
/// key, then rebuilds the map view and the panel.
/// C: `gameinit.c::help_screen`.
// @c-function help_screen
pub fn help_screen(game: &mut GameState, services: &mut impl GameInitServices) {
    services.clear_screen();
    services.draw_layered_viewport_border();
    services.render_help_screen("MAJIK Command Summary", &HELP_LINES);
    let _ = read_key_code(services);
    services.clear_screen();
    services.draw_layered_viewport_border();
    redraw_map_viewport(game, services, game.viewport.top, game.viewport.left, true);
    let hero = game.hero.expect("help screen requires the hero");
    services.refresh_creature_panel(game, hero);
    services.draw_dungeon_level_heading(game);
}

fn direction_from_roll(roll: GameInt) -> Option<Direction> {
    match roll {
        1 => Some(Direction::SouthWest),
        2 => Some(Direction::South),
        3 => Some(Direction::SouthEast),
        4 => Some(Direction::West),
        6 => Some(Direction::East),
        7 => Some(Direction::NorthWest),
        8 => Some(Direction::North),
        9 => Some(Direction::NorthEast),
        _ => None,
    }
}

/// When the hero's movement is scrambled (inploop.c finds a kind-0x89
/// effect on its chain), a directed step becomes a step in a random
/// non-centre direction; answers 1 when it took over the step.
/// C: `gameinit.c::prepare_direction`.
// @c-function prepare_direction
pub fn prepare_direction(
    game: &mut GameState,
    services: &mut impl GameInitServices,
    actor: Id<Actor>,
    scrambled: bool,
) -> bool {
    if !scrambled {
        return false;
    }
    let direction = loop {
        let roll = services.random_below(DIRECTION_ROLL_FACES);
        if roll != CENTER_DIRECTION {
            break direction_from_roll(roll).expect("non-centre d9 result is a direction");
        }
    };
    let _ = services.object_attempt_step(game, actor, direction);
    true
}

fn movement_direction(key: KeyCode) -> Option<Direction> {
    match GameKey::from_code(key) {
        Some(GameKey::Home) => Some(Direction::NorthWest),
        Some(GameKey::End) => Some(Direction::SouthWest),
        Some(GameKey::PageUp) => Some(Direction::NorthEast),
        Some(GameKey::PageDown) => Some(Direction::SouthEast),
        Some(GameKey::Left) => Some(Direction::West),
        Some(GameKey::Right) => Some(Direction::East),
        Some(GameKey::Up) => Some(Direction::North),
        Some(GameKey::Down) => Some(Direction::South),
        _ => None,
    }
}

pub(crate) fn direction_key(direction: Direction) -> KeyCode {
    match direction {
        Direction::NorthWest => GameKey::Home.code(),
        Direction::North => GameKey::Up.code(),
        Direction::NorthEast => GameKey::PageUp.code(),
        Direction::West => GameKey::Left.code(),
        Direction::East => GameKey::Right.code(),
        Direction::SouthWest => GameKey::End.code(),
        Direction::South => GameKey::Down.code(),
        Direction::SouthEast => GameKey::PageDown.code(),
    }
}

fn player_command(key: KeyCode) -> Option<(PlayerCommand, bool)> {
    match key as u8 {
        b'n' => Some((PlayerCommand::NameTarget, false)),
        b'p' => Some((PlayerCommand::PickUp, true)),
        b't' => Some((PlayerCommand::Throw, true)),
        b'R' => Some((PlayerCommand::ReadScroll, true)),
        b'E' => Some((PlayerCommand::Eat, true)),
        b'B' => Some((PlayerCommand::Bash, true)),
        b'k' => Some((PlayerCommand::Kick, true)),
        b'j' => Some((PlayerCommand::Jump, true)),
        b'I' => Some((PlayerCommand::Invoke, true)),
        b'w' => Some((PlayerCommand::Wear, true)),
        b'W' => Some((PlayerCommand::Appraise, false)),
        b'T' => Some((PlayerCommand::TakeOff, true)),
        b'Y' => Some((PlayerCommand::Yell, false)),
        b'z' => Some((PlayerCommand::Zap, true)),
        b'o' => Some((PlayerCommand::Operate, true)),
        b'q' => Some((PlayerCommand::Quaff, true)),
        b'i' => Some((PlayerCommand::ListPack, false)),
        b'P' => Some((PlayerCommand::StowHeldItem, false)),
        b'c' => Some((PlayerCommand::Cast, true)),
        b'C' => Some((PlayerCommand::PrayOrSacrifice, true)),
        b's' => Some((PlayerCommand::Search, true)),
        b'x' => Some((PlayerCommand::Examine, false)),
        b'S' => Some((PlayerCommand::MonsterStatus, false)),
        b'O' => Some((PlayerCommand::Options, false)),
        b'g' => Some((PlayerCommand::GetFromPack, true)),
        b'e' => Some((PlayerCommand::ListEquipment, false)),
        b'd' => Some((PlayerCommand::Drop, true)),
        b'D' => Some((PlayerCommand::Disarm, true)),
        b'H' => Some((PlayerCommand::Parley, false)),
        _ => None,
    }
}

fn is_scroll_adjustment_key(key: KeyCode) -> bool {
    movement_direction(key).is_some()
        || matches!(
            GameKey::from_code(key),
            Some(GameKey::ControlT | GameKey::Period)
        )
}

fn pan_viewport(game: &mut GameState, key: KeyCode) -> bool {
    let top = GameInt::from(game.viewport.top);
    let left = GameInt::from(game.viewport.left);
    let (next_top, next_left) = match key as u8 {
        b'7' => (top - VIEW_ROW_PAN, left - VIEW_COLUMN_PAN),
        b'1' => (top - VIEW_ROW_PAN, left + VIEW_COLUMN_PAN),
        b'9' => (top + VIEW_ROW_PAN, left - VIEW_COLUMN_PAN),
        b'3' => (top + VIEW_ROW_PAN, left + VIEW_COLUMN_PAN),
        b'4' => (top - VIEW_ROW_PAN, left),
        b'6' => (top + VIEW_ROW_PAN, left),
        b'8' => (top, left - VIEW_COLUMN_PAN),
        b'2' => (top, left + VIEW_COLUMN_PAN),
        _ => return false,
    };
    game.viewport.top = clamp_view_top_for(game, next_top) as u8;
    game.viewport.left = clamp_view_left_for(game, next_left) as u8;
    true
}

/// The player's turn (MAJIK+0x5E06): warns and offers death past speed
/// 27, blinks the hero's cursor between keys, then dispatches one
/// command. Arrow keys step (keypad directions; scrambled to a random
/// step by a kind-0x89 effect on the hero's chain); digits pan the view;
/// Ins recentres on the hero; Del and '.' rest; 'r' starts a directed
/// run (a kind-0x1a, tag-0x414 effect). Loops until a command spends the
/// turn.
/// C: `gameinit.c::player_input_loop`.
// @c-function player_input_loop
pub fn player_input_loop(
    state: &mut GameInitState,
    game: &mut GameState,
    services: &mut impl GameInitServices,
    actor: Id<Actor>,
) -> GameInt {
    if services.random_below(OVERSPEED_WARNING_ROLL) < OVERSPEED_WARNING_LIMIT
        && services.pace_after_effects(game, actor) > OVERSPEED_PACE
    {
        loop {
            services.write_message_line("your speed is over 27!!");
            services.write_message_line("die or wait out infinity?...die? (y/n)");
            match read_key_code(services) as u8 {
                b'y' => services.terminate_game(game),
                b'n' => break,
                _ => {}
            }
        }
    }

    services.draw_time(game);
    let movement_scrambled = game
        .effects
        .find_by_kind(game.actors.get(actor).effects, 137)
        .is_some();
    if !record_is_in_view(game, actor) {
        let position = game.actors.get(actor).position;
        let _ = adjust_scrolling_view(game, services, position, 0, INITIAL_SCROLL_MARGIN);
    }
    services.refresh_actor_view_edges(game, actor);

    // Creature turns run between visits to this player-input routine. Their
    // drawing reaches the software framebuffer immediately, but the native
    // backend does not display it until a frame is presented. In particular,
    // the final creature turns after a click-to-walk route used to remain
    // invisible while this loop waited for input; pressing a movement key
    // then appeared to make every creature start moving. Present the completed
    // world state before polling either keyboard or pointer input. Backends
    // skip this call cheaply when nothing has changed.
    services.present_completed_frame();

    loop {
        let (key, pointer_step) = loop {
            // A real key cancels click-to-walk and dismisses a pointer menu,
            // so the player can always interrupt an A* route before another
            // turn is spent.
            if services.keyboard_key_ready() {
                services.cancel_player_pointer_input(game);
                break (read_key_code(services), false);
            }
            if let Some(action) = services.poll_player_pointer(game, actor) {
                break match action {
                    PlayerPointerAction::Step(direction) => (direction_key(direction), true),
                    PlayerPointerAction::Key(key) => (key, false),
                };
            }
            if record_is_in_view(game, actor) && !services.player_pointer_ui_active() {
                services.blink_player_cursor(game, actor);
            }
        };
        let mut turn_spent = false;
        let mut interacted = false;

        if key == b'Q' as KeyCode {
            services.clear_message_area(&mut state.map);
            loop {
                services.write_message_line("Really Quit?(y/n)");
                match read_key_code(services) as u8 {
                    b'y' => services.terminate_game(game),
                    b'n' => break,
                    _ => {}
                }
            }
        } else if key == b'v' as KeyCode {
            let _ = services.save_game(state, game);
        } else if key == b'L' as KeyCode {
            if services.load_game(state, game) {
                services.present_completed_frame();
                return PLAYER_LOADED_GAME;
            }
        } else if key == b'r' as KeyCode {
            services.write_message_line("run");
            if let Some(direction) = services.choose_actor_direction(game, actor) {
                let effect = prepend_effect_record(
                    state,
                    game,
                    actor,
                    EffectRecord {
                        kind: EffectKindId::Wandering.id(),
                        magnitude: direction as GameInt,
                        tag: EffectTagId::ActionPhase.id(),
                        handler: DefinitionHandler::UpdateActorDirectedWalk.id(),
                        ..EffectRecord::default()
                    },
                );
                services.update_actor_directed_walk(state, game, actor, effect);
                turn_spent = true;
            }
        } else if let Some(direction) = movement_direction(key) {
            let moved = if prepare_direction(game, services, actor, movement_scrambled) {
                // A scrambled step did spend the turn, but not necessarily in
                // the clicked direction, so continuing toward the old target
                // would be misleading.
                false
            } else {
                services.object_attempt_step(game, actor, direction)
            };
            if pointer_step {
                services.finish_player_pointer_step(moved);
            }
            turn_spent = true;
        } else if pan_viewport(game, key) {
            redraw_map_viewport(game, services, game.viewport.top, game.viewport.left, false);
        } else if matches!(
            GameKey::from_code(key),
            Some(GameKey::Delete | GameKey::Period)
        ) {
            services.update_actor_rest(game, actor);
            interacted = key == GameKey::Period.code();
            turn_spent = true;
        } else if key as u8 == b'<' {
            turn_spent = travel_by_stairs(state, game, services, actor, StairTravel::Up);
        } else if key as u8 == b'>' {
            turn_spent = travel_by_stairs(state, game, services, actor, StairTravel::Down);
        } else if key == GameKey::Insert.code() {
            let position = game.actors.get(actor).position;
            game.viewport.top = clamp_view_top_for(
                game,
                GameInt::from(position.row) - GameInt::from(game.viewport.rows) / 2,
            ) as u8;
            game.viewport.left = clamp_view_left_for(
                game,
                GameInt::from(position.column) - GameInt::from(game.viewport.columns) / 2,
            ) as u8;
            redraw_map_viewport(game, services, game.viewport.top, game.viewport.left, false);
        } else if key == b'?' as KeyCode {
            help_screen(game, services);
        } else if key != GameKey::Escape.code() {
            if let Some((command, command_interacted)) = player_command(key) {
                turn_spent = services.execute_player_command(state, game, actor, command);
                interacted = command_interacted;
            } else {
                services.write_message_line("? for help");
            }
        }

        if interacted {
            services.refresh_creature_panel(game, actor);
        }
        if is_scroll_adjustment_key(key) {
            let position = game.actors.get(actor).position;
            let _ = adjust_scrolling_view(game, services, position, key, INITIAL_SCROLL_MARGIN);
        }
        if turn_spent {
            services.present_completed_frame();
            return 0;
        }
    }
}

/// LINK_EFFECT (MAJIK+0x66F1): makes a record and prepends it to the
/// owner's effect chain at +0x08 (a creature's own effects).
/// C: `gameinit.c::prepend_effect_record`.
// @c-function prepend_effect_record
pub fn prepend_effect_record(
    state: &mut GameInitState,
    game: &mut GameState,
    owner: Id<Actor>,
    mut record: EffectRecord,
) -> Id<EffectRecord> {
    let id = allocate_pool_record(pool(state), game);
    let old_head = game.actors.get(owner).effects;
    record.previous = None;
    record.next = old_head;
    *game.effects.get_mut(id) = record;
    if let Some(old_head) = old_head {
        game.effects.get_mut(old_head).previous = Some(id);
    }
    game.actors.get_mut(owner).effects = Some(id);
    id
}

/// MAJIK+0x6767: the same, onto the owner's contents chain at +0x14.
/// C: `gameinit.c::prepend_contents_record`.
// @c-function prepend_contents_record
pub fn prepend_contents_record(
    state: &mut GameInitState,
    game: &mut GameState,
    owner: Id<Item>,
    mut record: EffectRecord,
) -> Id<EffectRecord> {
    let id = allocate_pool_record(pool(state), game);
    let old_head = game.items.get(owner).effects;
    record.previous = None;
    record.next = old_head;
    *game.effects.get_mut(id) = record;
    if let Some(old_head) = old_head {
        game.effects.get_mut(old_head).previous = Some(id);
    }
    game.items.get_mut(owner).effects = Some(id);
    id
}

/// Return the first record in the chain whose variant byte matches, or
/// null when the chain runs out. No caller survives in the recovered
/// source; the walk is kept because the original binary carries it.
/// C: `gameinit.c::find_item_by_variant`.
// @c-function find_item_by_variant
pub fn find_item_by_variant(
    game: &GameState,
    mut item: Option<Id<Item>>,
    variant: u8,
) -> Option<Id<Item>> {
    while let Some(item_id) = item {
        if game.items.get(item_id).variant == variant {
            return Some(item_id);
        }
        item = game.items.get(item_id).next;
    }
    None
}

/// Find the first effect-chain record with the requested kind.
/// C: `gameinit.c::find_record_by_kind`.
// @c-function find_record_by_kind
pub fn find_record_by_kind(
    game: &GameState,
    record: Option<Id<EffectRecord>>,
    kind: EffectKind,
) -> Option<Id<EffectRecord>> {
    game.effects.find_by_kind(record, kind)
}

/// Find the first effect-chain record with the requested secondary tag.
/// C: `gameinit.c::find_record_by_tag`.
// @c-function find_record_by_tag
pub fn find_record_by_tag(
    game: &GameState,
    record: Option<Id<EffectRecord>>,
    tag: EffectTag,
) -> Option<Id<EffectRecord>> {
    game.effects.find_by_tag(record, tag)
}

/// SCHEDULE_EVENT (MAJIK+0x68AE): builds an event due `delay` ticks from
/// now and prepends it to the queue. A non-zero repeat period makes it
/// recur; the callback number indexes the handler table at 0x4E121.
/// C: `gameinit.c::create_event_record`.
// @c-function create_event_record
#[allow(clippy::too_many_arguments)]
pub fn create_event_record(
    state: &mut GameInitState,
    game: &mut GameState,
    repeat_period: GameInt,
    held_actor: Option<Id<Actor>>,
    held_item: Option<Id<Item>>,
    held_effect: Option<Id<EffectRecord>>,
    delay: GameInt,
    callback: EventCallback,
    integer_argument: GameInt,
) -> Id<EventRecord> {
    let record = allocate_event_record(state, game);
    *game.event_records.get_mut(record) = EventRecord {
        due_tick: game.game_clock.wrapping_add(delay),
        repeat_period,
        callback,
        integer_argument,
        held_effect,
        held_item,
        held_actor,
    };
    enqueue_event(game, record);
    record
}

/// NEW_EVENT (MAJIK+0x6979): takes a record off the spare-event list, or
/// carves a fresh one from the pool, and clears every field.
/// C: `gameinit.c::allocate_event_record`.
// @c-function allocate_event_record
pub fn allocate_event_record(state: &mut GameInitState, game: &mut GameState) -> Id<EventRecord> {
    if let Some(event) = state.free_events.borrow_mut().pop() {
        *game.event_records.get_mut(event) = EventRecord::default();
        event
    } else {
        game.event_records.insert(EventRecord::default())
    }
}

/// ENQUEUE_EVENT (MAJIK+0x6923): prepends a record to the event queue.
/// C: `gameinit.c::enqueue_event`.
// @c-function enqueue_event
pub fn enqueue_event(game: &mut GameState, record: Id<EventRecord>) {
    if !game.event_queue.contains(&record) {
        game.event_queue.insert(0, record);
    }
}

/// The event pump's unlink (MAJIK+0x6A3C): detaches an event from the
/// queue and pushes it onto the spare-event list.
/// C: `gameinit.c::recycle_event`.
// @c-function recycle_event
pub fn recycle_event(state: &mut GameInitState, game: &mut GameState, record: Id<EventRecord>) {
    if let Some(index) = game.event_queue.iter().position(|event| *event == record) {
        game.event_queue.remove(index);
    }
    free_event(state, game, record);
}

/// MAJIK+0x6AE0: clears the three argument pointers and prepends the
/// record to the spare-event list, counting it.
/// C: `gameinit.c::free_event`.
// @c-function free_event
pub fn free_event(state: &mut GameInitState, game: &mut GameState, record: Id<EventRecord>) {
    *game.event_records.get_mut(record) = EventRecord::default();
    let mut free_events = state.free_events.borrow_mut();
    if !free_events.contains(&record) {
        free_events.push(record);
    }
}

fn detach_effect_run(
    state: &mut GameInitState,
    game: &mut GameState,
    mut owner_head: Option<Id<EffectRecord>>,
    run_head: Id<EffectRecord>,
) -> Option<Id<EffectRecord>> {
    let mut tail = run_head;
    while game.effects.get(tail).flags.contains(EffectFlags::CHAINED) {
        let Some(next) = game.effects.get(tail).next else {
            break;
        };
        tail = next;
    }
    let previous = game.effects.get(run_head).previous;
    let after = game.effects.get(tail).next;
    if let Some(previous) = previous {
        game.effects.get_mut(previous).next = after;
    } else if owner_head == Some(run_head) {
        owner_head = after;
    }
    if let Some(after) = after {
        game.effects.get_mut(after).previous = previous;
    }
    game.effects.get_mut(tail).next = None;
    game.effects.get_mut(run_head).previous = None;
    free_record_chain(pool(state), &mut game.effects, Some(run_head));
    owner_head
}

/// Remove a run of effect records linked by QMAJIK_RECORD_RUN_CONTINUES
/// from a creature's chain and recycles it. When the creature is the
/// hero and a record is a timed-hero marker, its master
/// variant entry says what expires: which state or mode bits to clear,
/// the "you are no longer as ..." text, whether every creature must be
/// redrawn and whether the whole view is rebuilt.
/// Answers 1 when the creature is gone or the chain is already freed.
/// C: `gameinit.c::detach_and_free_effect`.
// @c-function detach_and_free_effect
pub fn detach_and_free_effect(
    state: &mut GameInitState,
    game: &mut GameState,
    services: &mut impl GameInitServices,
    actor: Id<Actor>,
    node: Option<Id<EffectRecord>>,
) -> bool {
    let Some(run_head) = node else {
        return true;
    };
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
        || game.effects.get(run_head).flags.0 == EffectFlags::FREED
    {
        return true;
    }

    let mut current = Some(run_head);
    while let Some(effect) = current {
        let record = game.effects.get(effect).clone();
        if game.hero == Some(actor) && record.kind == EffectKindId::TimedHeroMarker.id() {
            let definition = game
                .type_catalog
                .required_action(record.magnitude as u16)
                .clone();
            let clear_mask = definition.applicability.clear_mask() as u8;
            if definition
                .flags
                .contains(ActionDefinitionFlags::MODIFIES_STATE)
            {
                game.actors.get_mut(actor).state_flags.remove(clear_mask);
            }
            if definition
                .flags
                .contains(ActionDefinitionFlags::MODIFIES_MODES)
            {
                game.actors.get_mut(actor).modes.remove(clear_mask);
            }
            if !definition.condition_text.is_empty() {
                services.write_message_line(&format!(
                    "you are no longer as {}",
                    definition.condition_text
                ));
                if definition
                    .flags
                    .contains(ActionDefinitionFlags::INVALIDATES_ACTORS)
                {
                    for actor_id in game.creature_ids() {
                        let position = game.actors.get(actor_id).position;
                        game.map.cell_mut(position).screen.display_dirty = true;
                    }
                }
                if definition
                    .flags
                    .contains(ActionDefinitionFlags::INVALIDATES_TERRAIN)
                {
                    mark_terrain_grid(game);
                }
            }
        }
        if !record.flags.contains(EffectFlags::CHAINED) {
            break;
        }
        current = record.next;
    }
    let head = detach_effect_run(state, game, game.actors.get(actor).effects, run_head);
    game.actors.get_mut(actor).effects = head;
    if game.hero == Some(actor) {
        services.refresh_creature_panel(game, actor);
    }
    false
}

/// Detach a low-bit-chained run of records from its owner's contents
/// list and free the run; freed owners and freed runs are left alone.
/// C: `gameinit.c::detach_and_free_object_run`.
// @c-function detach_and_free_object_run
pub fn detach_and_free_object_run(
    state: &mut GameInitState,
    game: &mut GameState,
    owner: Id<Item>,
    node: Option<Id<EffectRecord>>,
) -> bool {
    if game.items.get(owner).flags.0 == ItemFlags::FREED {
        return true;
    }
    let Some(run_head) = node else {
        return false;
    };
    if game.effects.get(run_head).flags.0 == EffectFlags::FREED {
        return true;
    }
    let head = detach_effect_run(state, game, game.items.get(owner).effects, run_head);
    game.items.get_mut(owner).effects = head;
    false
}

/// Runs the tag-0x3ee (leaving) handler of every record in a departing
/// chain -- the counterpart of the tag 0x3f0 an arrival runs -- then
/// detaches and frees the run. Returns 1 when the owner or the chain is
/// already freed, 0 otherwise.
/// C: `gameinit.c::run_leaving_handlers`.
// @c-function run_leaving_handlers
pub fn run_leaving_handlers(
    state: &mut GameInitState,
    game: &mut GameState,
    services: &mut impl GameInitServices,
    owner: Id<Item>,
    record: Option<Id<EffectRecord>>,
) -> bool {
    if game.items.get(owner).flags.0 == ItemFlags::FREED {
        return true;
    }
    let Some(chain_head) = record else {
        return false;
    };
    if game.effects.get(chain_head).flags.0 == EffectFlags::FREED {
        return true;
    }
    let mut current = Some(chain_head);
    while let Some(effect) = current {
        let node = game.effects.get(effect).clone();
        if node.tag == EffectTagId::Departure.id() {
            let _ = services.dispatch_effect_handler(game, EffectContext::Item(owner), effect);
        }
        if !node.flags.contains(EffectFlags::CHAINED) {
            break;
        }
        current = node.next;
    }
    let _ = detach_and_free_object_run(state, game, owner, Some(chain_head));
    false
}

fn callback_is_missing(callback: EventCallback) -> bool {
    callback == EventCallback::EffectHandler(0)
}

/// Runs every queued event whose due tick equals the clock argument
/// (MAJIK+0x706E). The named argument-presence bits pick which stored
/// arguments the callback
/// receives. A callback returning 0 with a non-zero repeat period is
/// rescheduled that many ticks out; anything else is unlinked and
/// recycled.
/// C: `gameinit.c::dispatch_deferred_events`.
// @c-function dispatch_deferred_events
pub fn dispatch_deferred_events(
    state: &mut GameInitState,
    game: &mut GameState,
    services: &mut impl GameInitServices,
    clock: GameClock,
) {
    let traversal = game.event_queue.clone();
    for event in traversal {
        if !game.event_queue.contains(&event) || game.event_records.get(event).due_tick != clock {
            continue;
        }
        if callback_is_missing(game.event_records.get(event).callback) {
            services.report_event_failure("pe1");
        }
        let dispatch_result = services.dispatch_event(game, event);
        let repeat_period = game.event_records.get(event).repeat_period;
        if dispatch_result == 0 && repeat_period != 0 {
            game.event_records.get_mut(event).due_tick = clock.wrapping_add(repeat_period);
        } else {
            recycle_event(state, game, event);
        }
    }
}

/// Blocks on bioskey(0) and answers the ASCII code, or the scan code
/// raised by the extended-key base for arrows and friends.
/// C: `gameinit.c::read_key_code`.
// @c-function read_key_code
pub fn read_key_code(services: &mut impl KeyInput) -> KeyCode {
    services.read_key_code()
}

/// ANY_EFFECT_HANDLES (MAJIK+0x7321): walks an effect chain and calls the
/// handler of every record carrying the wanted tag; a handler returning
/// non-zero stops the walk and answers 1. Records travel in runs (flag
/// bit 1 chains them); a run head marked 0x80 is skipped past.
/// C: `gameinit.c::any_effect_handles`.
// @c-function any_effect_handles
pub fn any_effect_handles(
    game: &mut GameState,
    services: &mut impl GameInitServices,
    mut node: Option<Id<EffectRecord>>,
    wanted_tag: EffectTag,
    context: EffectContext,
) -> bool {
    while let Some(effect) = node {
        let next = game.effects.get(effect).next;
        let mut after_run = next;
        while let Some(candidate) = after_run {
            if !game
                .effects
                .get(candidate)
                .flags
                .contains(EffectFlags::CHAINED)
            {
                break;
            }
            after_run = game.effects.get(candidate).next;
        }
        if let Some(last) = after_run {
            after_run = game.effects.get(last).next;
        }
        let record = game.effects.get(effect).clone();
        if record.tag == wanted_tag
            && record.handler != 0
            && services.dispatch_effect_handler(game, context, effect) != 0
        {
            return true;
        }
        node = if next.is_some_and(|next| game.effects.get(next).flags.0 != EffectFlags::FREED) {
            next
        } else {
            after_run
        };
    }
    false
}

/// RUN_TAG_ITEMS (MAJIK+0x73F3): runs the wanted tag over an item's effect
/// chain and over the items chained behind it (flag bit 1), until a freed
/// record or a descriptor whose 0x8000 flag says effects stop here.
/// C: `gameinit.c::run_tag_items`.
// @c-function run_tag_items
pub fn run_tag_items(
    game: &mut GameState,
    services: &mut impl GameInitServices,
    mut record: Option<Id<Item>>,
    wanted_tag: EffectTag,
) -> bool {
    let Some(first) = record else {
        return false;
    };
    let first_item = game.items.get(first);
    let stop = game
        .item_catalog
        .kind(first_item.item_class, first_item.kind)
        .variants[usize::from(first_item.variant)]
    .flags
    .contains(ItemDescriptorFlags::ANCHORS_PILE_OR_STOPS_EFFECTS);
    let mut tag_result = false;
    while let Some(item) = record {
        tag_result = any_effect_handles(
            game,
            services,
            game.items.get(item).effects,
            wanted_tag,
            EffectContext::Item(item),
        );
        let item_record = game.items.get(item).clone();
        if item_record.flags.0 == ItemFlags::FREED
            || stop
            || !item_record.flags.contains(ItemFlags::CHAINED)
        {
            break;
        }
        record = item_record.next;
    }
    tag_result
}

/// RUN_TAG_HOLDER (MAJIK+0x74BE): runs the wanted tag over a holder's own
/// effect chain; the tag_result is discarded.
/// C: `gameinit.c::run_tag_holder`.
// @c-function run_tag_holder
pub fn run_tag_holder(
    game: &mut GameState,
    services: &mut impl GameInitServices,
    owner: Id<Actor>,
    wanted_tag: EffectTag,
) {
    let _ = any_effect_handles(
        game,
        services,
        game.actors.get(owner).effects,
        wanted_tag,
        EffectContext::Actor(owner),
    );
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::collections::VecDeque;

    #[derive(Default)]
    struct Services {
        random: VecDeque<GameInt>,
        keys: VecDeque<KeyCode>,
        messages: Vec<String>,
        viewport_draws: Vec<(ViewportCell, Option<Position>, Option<u8>)>,
        event_result: GameInt,
        effect_result: GameInt,
        generated_fixtures: Vec<(TerrainFixtureKind, Position)>,
        replanted_at: Option<Position>,
        presented_frames: usize,
    }

    impl RandomSource for Services {
        fn random_below(&mut self, upper: GameInt) -> GameInt {
            self.random.pop_front().unwrap_or(upper)
        }
    }

    impl MessageSink for Services {
        fn write_message_line(&mut self, text: &str) {
            self.messages.push(text.to_owned());
        }
    }

    impl KeyInput for Services {
        fn read_key_code(&mut self) -> KeyCode {
            self.keys.pop_front().unwrap_or(GameKey::Escape.code())
        }
    }

    impl GameInitServices for Services {
        fn game_loop_should_continue(&mut self) -> bool {
            false
        }
        fn initialize_graphics_resources(&mut self) {}
        fn clear_screen(&mut self) {}
        fn startup_delay(&mut self, _milliseconds: u32) {}
        fn seed_random_from_clock(&mut self) {}
        fn run_modal_wait(&mut self) {}
        fn show_title_information(&mut self) {}
        fn set_background_colour(&mut self, _colour: u8) {}
        fn setup_new_game(&mut self, _state: &mut GameInitState, _game: &mut GameState) -> bool {
            false
        }
        fn advance_calendar_clock(&mut self, _game: &mut GameState) {}
        fn draw_dungeon_level_heading(&mut self, _game: &GameState) {}
        fn refresh_creature_panel(&mut self, _game: &GameState, _actor: Id<Actor>) {}
        fn generate_level_map(&mut self, _state: &mut MapState, game: &mut GameState) {
            for (kind, position) in self.generated_fixtures.iter().copied() {
                let fixture = game.items.insert(Item {
                    item_class: crate::model::ItemClass::TerrainAndFixtures as u8,
                    kind: kind as u8,
                    row: position.row,
                    column: position.column,
                    ..Item::default()
                });
                game.map.cell_mut(position).floor_items = Some(fixture);
            }
        }
        fn create_level_fixture(
            &mut self,
            game: &mut GameState,
            kind: TerrainFixtureKind,
        ) -> Option<Position> {
            let position = Position::new(3, 3);
            let old_head = game.map.cell(position).floor_items;
            let fixture = game.items.insert(Item {
                next: old_head,
                item_class: crate::model::ItemClass::TerrainAndFixtures as u8,
                kind: kind as u8,
                row: position.row,
                column: position.column,
                ..Item::default()
            });
            if let Some(old_head) = old_head {
                game.items.get_mut(old_head).previous = Some(fixture);
            }
            game.map.cell_mut(position).floor_items = Some(fixture);
            Some(position)
        }
        fn prepare_party_for_level_transition(&mut self, _game: &mut GameState, _hero: Id<Actor>) {}
        fn replant_party(&mut self, game: &mut GameState, offset: Position) {
            self.replanted_at = Some(offset);
            if let Some(hero) = game.hero {
                game.actors.get_mut(hero).position = offset;
            }
        }
        fn refresh_actor_view_edges(&mut self, _game: &mut GameState, _actor: Id<Actor>) {}
        fn draw_hit_points(&mut self, _game: &GameState, _actor: Id<Actor>) {}
        fn draw_mana(&mut self, _game: &GameState, _actor: Id<Actor>) {}
        fn draw_time(&mut self, _game: &GameState) {}
        fn pace_after_effects(&mut self, _game: &mut GameState, _actor: Id<Actor>) -> GameWord {
            1
        }
        fn effective_seeing(&mut self, _game: &GameState, _actor: Id<Actor>) -> GameInt {
            100
        }
        fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String {
            game.actors.get(actor).name.clone()
        }
        fn object_ai_turn(&mut self, _game: &mut GameState, _actor: Id<Actor>) {}
        fn dispatch_phase_effect(
            &mut self,
            _game: &mut GameState,
            _actor: Id<Actor>,
            _effect: Id<EffectRecord>,
        ) -> GameInt {
            self.effect_result
        }
        fn dispatch_pending_action(&mut self, _game: &mut GameState, _actor: Id<Actor>) -> GameInt {
            self.effect_result
        }
        fn dispatch_event(&mut self, _game: &mut GameState, _event: Id<EventRecord>) -> GameInt {
            self.event_result
        }
        fn dispatch_effect_handler(
            &mut self,
            _game: &mut GameState,
            _context: EffectContext,
            _effect: Id<EffectRecord>,
        ) -> GameInt {
            self.effect_result
        }
        fn execute_player_command(
            &mut self,
            _state: &mut GameInitState,
            _game: &mut GameState,
            _actor: Id<Actor>,
            _command: PlayerCommand,
        ) -> bool {
            true
        }
        fn choose_actor_direction(
            &mut self,
            _game: &GameState,
            _actor: Id<Actor>,
        ) -> Option<Direction> {
            Some(Direction::North)
        }
        fn update_actor_directed_walk(
            &mut self,
            _state: &mut GameInitState,
            _game: &mut GameState,
            _actor: Id<Actor>,
            _effect: Id<EffectRecord>,
        ) {
        }
        fn object_attempt_step(
            &mut self,
            _game: &mut GameState,
            _actor: Id<Actor>,
            _direction: Direction,
        ) -> bool {
            true
        }
        fn update_actor_rest(&mut self, _game: &mut GameState, _actor: Id<Actor>) {}
        fn keyboard_key_ready(&mut self) -> bool {
            true
        }
        fn blink_player_cursor(&mut self, _game: &GameState, _actor: Id<Actor>) {}
        fn present_completed_frame(&mut self) {
            self.presented_frames += 1;
        }
        fn clear_message_area(&mut self, _state: &mut MapState) {}
        fn render_viewport_cell(
            &mut self,
            _game: &GameState,
            screen: ViewportCell,
            map_position: Option<Position>,
            glyph: Option<u8>,
        ) {
            self.viewport_draws.push((screen, map_position, glyph));
        }
        fn draw_layered_viewport_border(&mut self) {}
        fn render_help_screen(&mut self, _title: &str, _entries: &[&str]) {}
        fn render_continue_prompt(&mut self, _prompt: &str) {}
        fn terminate_game(&mut self, _game: &GameState) -> ! {
            panic!("terminated")
        }
        fn show_victory_ending(&mut self, _game: &GameState) -> ! {
            panic!("victory")
        }
        fn out_of_memory(&mut self, message: &str) -> ! {
            panic!("{message}")
        }
        fn report_event_failure(&mut self, code: &str) -> ! {
            panic!("{code}")
        }
    }

    fn map_game() -> GameState {
        GameState {
            map: MapGrid::new(MAP_ROWS, MAP_COLUMNS),
            viewport: Viewport {
                rows: VIEW_ROWS as u8,
                columns: VIEW_COLUMNS as u8,
                ..Viewport::default()
            },
            ..GameState::default()
        }
    }

    #[test]
    fn native_campaign_starts_at_the_dungeon_entrance() {
        let mut game = initialized_game_state();
        game.map = MapGrid::new(MAP_ROWS, MAP_COLUMNS);
        let hero = game.actors.insert(Actor::default());
        game.hero = Some(hero);
        let entrance = Position::new(12, 7);
        let mut services = Services {
            generated_fixtures: vec![(TerrainFixtureKind::Upstairs, entrance)],
            ..Services::default()
        };
        let mut state = GameInitState::default();

        initialize_level(&mut state, &mut game, &mut services);

        assert_eq!(game.dungeon_level, STARTING_DUNGEON_LEVEL);
        assert_eq!(game.campaign_status, CampaignStatus::Exploring);
        assert_eq!(services.replanted_at, Some(entrance));
        assert_eq!(game.actors.get(hero).position, entrance);
        assert!(find_fixture_position_at(&game, entrance, TerrainFixtureKind::Upstairs).is_some());
        assert!(services
            .messages
            .iter()
            .any(|message| message == "your quest begins at the dungeon entrance"));
        assert!(!travel_by_stairs(
            &mut state,
            &mut game,
            &mut services,
            hero,
            StairTravel::Up,
        ));
        assert_eq!(
            services.messages.last().map(String::as_str),
            Some("the dungeon entrance is already above you")
        );
    }

    #[test]
    fn stair_lookup_uses_semantic_fixture_kind_and_exact_position() {
        let mut game = map_game();
        let stairs_position = Position::new(12, 7);
        let stairs = game.items.insert(Item {
            item_class: crate::model::ItemClass::TerrainAndFixtures as u8,
            kind: TerrainFixtureKind::Downstairs as u8,
            row: stairs_position.row,
            column: stairs_position.column,
            ..Item::default()
        });
        game.map.cell_mut(stairs_position).floor_items = Some(stairs);
        let second_position = Position::new(30, 19);
        let second_stairs = game.items.insert(Item {
            item_class: crate::model::ItemClass::TerrainAndFixtures as u8,
            kind: TerrainFixtureKind::Downstairs as u8,
            row: second_position.row,
            column: second_position.column,
            ..Item::default()
        });
        game.map.cell_mut(second_position).floor_items = Some(second_stairs);

        assert_eq!(
            find_fixture_position(&game, TerrainFixtureKind::Downstairs, 0),
            Some(stairs_position)
        );
        assert_eq!(
            fixture_ordinal_at(&game, stairs_position, TerrainFixtureKind::Downstairs),
            Some(0)
        );
        assert_eq!(
            find_fixture_position(&game, TerrainFixtureKind::Downstairs, 1),
            Some(second_position)
        );
        assert_eq!(
            fixture_ordinal_at(&game, second_position, TerrainFixtureKind::Downstairs),
            Some(1)
        );
        assert_eq!(
            find_fixture_position_at(&game, stairs_position, TerrainFixtureKind::Downstairs),
            Some(stairs)
        );
        assert_eq!(
            find_fixture_position_at(&game, stairs_position, TerrainFixtureKind::Upstairs),
            None
        );
    }

    #[test]
    fn downstairs_transition_advances_the_campaign_depth() {
        let mut state = GameInitState::default();
        let mut game = map_game();
        let stairs_position = Position::new(12, 7);
        let hero = game.actors.insert(Actor {
            position: stairs_position,
            ..Actor::default()
        });
        game.hero = Some(hero);
        game.focus_actor = Some(hero);
        game.dungeon_level = STARTING_DUNGEON_LEVEL;
        game.map.cell_mut(stairs_position).actor = Some(hero);
        let stairs = game.items.insert(Item {
            item_class: crate::model::ItemClass::TerrainAndFixtures as u8,
            kind: TerrainFixtureKind::Downstairs as u8,
            row: stairs_position.row,
            column: stairs_position.column,
            ..Item::default()
        });
        game.map.cell_mut(stairs_position).floor_items = Some(stairs);
        let mut services = Services::default();

        assert!(travel_by_stairs(
            &mut state,
            &mut game,
            &mut services,
            hero,
            StairTravel::Down,
        ));
        assert_eq!(game.dungeon_level, STARTING_DUNGEON_LEVEL + 1);
        assert_eq!(game.actors.get(hero).position, Position::new(3, 3));
        assert!(
            find_fixture_position_at(&game, Position::new(3, 3), TerrainFixtureKind::Upstairs,)
                .is_some()
        );
        assert_eq!(game.event_queue.len(), 1);
        assert_eq!(
            game.event_records.get(game.event_queue[0]).callback,
            EventCallback::LevelPeriodic
        );
        assert!(services
            .messages
            .iter()
            .any(|message| message.contains("sapphire hums")));
        assert!(services
            .messages
            .iter()
            .any(|message| message.contains("return staircase")));
    }

    #[test]
    fn each_stair_arrives_on_its_matching_return_stair() {
        let mut state = GameInitState::default();
        let mut game = map_game();
        let first_departure = Position::new(8, 5);
        let second_departure = Position::new(24, 17);
        let hero = game.actors.insert(Actor {
            position: second_departure,
            ..Actor::default()
        });
        game.hero = Some(hero);
        game.focus_actor = Some(hero);
        game.dungeon_level = STARTING_DUNGEON_LEVEL;
        game.map.cell_mut(second_departure).actor = Some(hero);
        for position in [first_departure, second_departure] {
            let stairs = game.items.insert(Item {
                item_class: crate::model::ItemClass::TerrainAndFixtures as u8,
                kind: TerrainFixtureKind::Downstairs as u8,
                row: position.row,
                column: position.column,
                ..Item::default()
            });
            game.map.cell_mut(position).floor_items = Some(stairs);
        }
        let first_return = Position::new(12, 9);
        let second_return = Position::new(36, 21);
        let mut services = Services {
            generated_fixtures: vec![
                (TerrainFixtureKind::Upstairs, first_return),
                (TerrainFixtureKind::Upstairs, second_return),
            ],
            ..Services::default()
        };

        assert!(travel_by_stairs(
            &mut state,
            &mut game,
            &mut services,
            hero,
            StairTravel::Down,
        ));
        assert_eq!(services.replanted_at, Some(second_return));
    }

    #[test]
    fn parked_floor_restores_exact_mutations_and_freezes_its_schedulers() {
        let mut game = map_game();
        game.dungeon_level = 1;
        game.game_clock = 100;
        game.chosen_rubble_glyph = b'%';
        game.floor_scatter_enabled = true;
        let changed_position = Position::new(14, 8);
        game.map.cell_mut(changed_position).terrain = TerrainKind::FLOOR;
        let monster = game.actors.insert(Actor {
            position: changed_position,
            stored_moves: 120,
            ..Actor::default()
        });
        game.creature_head = Some(monster);
        game.map.cell_mut(changed_position).actor = Some(monster);
        let event = game.event_records.insert(EventRecord {
            due_tick: 130,
            callback: EventCallback::LevelPeriodic,
            ..EventRecord::default()
        });
        game.event_queue.push(event);

        park_active_dungeon_level(&mut game);

        assert!(game.creature_head.is_none());
        assert!(game.event_queue.is_empty());
        assert!(game.map.cell(changed_position).actor.is_none());
        game.game_clock = 150;
        assert!(restore_parked_dungeon_level(&mut game));

        assert_eq!(game.map.cell(changed_position).terrain, TerrainKind::FLOOR);
        assert_eq!(game.map.cell(changed_position).actor, Some(monster));
        assert_eq!(game.creature_head, Some(monster));
        assert_eq!(game.event_queue, [event]);
        assert_eq!(game.actors.get(monster).stored_moves, 170);
        assert_eq!(game.event_records.get(event).due_tick, 180);
        assert_eq!(game.chosen_rubble_glyph, b'%');
        assert!(game.floor_scatter_enabled);
        assert!(!game.dungeon_levels.contains_key(&1));
    }

    #[test]
    fn deltas_map_to_semantic_directions() {
        assert_eq!(direction_from_delta(-8, 0), Some(Direction::West));
        assert_eq!(direction_from_delta(9, -2), Some(Direction::NorthEast));
        assert_eq!(direction_from_delta(0, 0), None);
    }

    #[test]
    fn player_turn_presents_creature_changes_before_reading_the_next_command() {
        let mut state = GameInitState::default();
        let mut game = map_game();
        let hero = game.actors.insert(Actor::default());
        game.hero = Some(hero);
        game.focus_actor = Some(hero);
        game.map.cell_mut(Position::default()).actor = Some(hero);
        let mut services = Services {
            keys: VecDeque::from([direction_key(Direction::East)]),
            ..Services::default()
        };

        assert_eq!(
            player_input_loop(&mut state, &mut game, &mut services, hero),
            0
        );

        // One presentation exposes creature turns already drawn before the
        // input wait; the second exposes the player's newly completed move.
        assert_eq!(services.presented_frames, 2);
    }

    #[test]
    fn event_pool_reuses_typed_records_and_preserves_head_order() {
        let mut state = GameInitState::default();
        let mut game = map_game();
        let first = create_event_record(
            &mut state,
            &mut game,
            0,
            None,
            None,
            None,
            4,
            EventCallback::EffectHandler(8),
            0,
        );
        let second = create_event_record(
            &mut state,
            &mut game,
            0,
            None,
            None,
            None,
            5,
            EventCallback::EffectHandler(9),
            0,
        );
        assert_eq!(game.event_queue, [second, first]);
        recycle_event(&mut state, &mut game, second);
        assert_eq!(state.free_event_count(), 1);
        assert_eq!(allocate_event_record(&mut state, &mut game), second);
    }

    #[test]
    fn pointer_mask_reports_semantic_event_arguments() {
        let mut game = map_game();
        let actor = game.actors.insert(Actor::default());
        let item = game.items.insert(Item::default());
        let effect = game.effects.insert(EffectRecord::default());
        let event = EventRecord {
            held_actor: Some(actor),
            held_item: Some(item),
            held_effect: Some(effect),
            integer_argument: 1,
            ..EventRecord::default()
        };
        assert_eq!(pointer_flag_mask(&event), 785);
    }

    #[test]
    fn line_of_sight_allows_the_blocking_target_but_not_beyond_it() {
        let mut game = map_game();
        game.dungeon_level = 1;
        let viewer = game.actors.insert(Actor {
            position: Position::new(10, 10),
            ..Actor::default()
        });
        game.map.cell_mut(Position::new(10, 10)).actor = Some(viewer);
        game.map.cell_mut(Position::new(12, 10)).terrain = TerrainKind::WALL;
        let mut services = Services::default();
        assert!(can_see_coordinate(
            &game,
            &mut services,
            viewer,
            Position::new(12, 10)
        ));
        assert!(!can_see_coordinate(
            &game,
            &mut services,
            viewer,
            Position::new(13, 10)
        ));
    }

    #[test]
    fn detach_effect_removes_only_the_selected_run() {
        let mut state = GameInitState::default();
        let mut game = map_game();
        let actor = game.actors.insert(Actor::default());
        let after = game.effects.insert(EffectRecord {
            kind: 3,
            ..EffectRecord::default()
        });
        let tail = game.effects.insert(EffectRecord {
            flags: EffectFlags(0),
            next: Some(after),
            ..EffectRecord::default()
        });
        let head = game.effects.insert(EffectRecord {
            flags: EffectFlags(EffectFlags::CHAINED),
            next: Some(tail),
            ..EffectRecord::default()
        });
        game.effects.get_mut(tail).previous = Some(head);
        game.effects.get_mut(after).previous = Some(tail);
        game.actors.get_mut(actor).effects = Some(head);
        let mut services = Services::default();
        assert!(!detach_and_free_effect(
            &mut state,
            &mut game,
            &mut services,
            actor,
            Some(head)
        ));
        assert_eq!(game.actors.get(actor).effects, Some(after));
        assert_eq!(game.effects.get(after).previous, None);
        assert_eq!(game.effects.get(head).flags.0, EffectFlags::FREED);
        assert_eq!(game.effects.get(tail).flags.0, EffectFlags::FREED);
        assert_eq!(game.effects.get(after).kind, 3);
    }

    #[test]
    fn repeating_event_is_rescheduled_and_one_shot_is_recycled() {
        let mut state = GameInitState::default();
        let mut game = map_game();
        let repeat = create_event_record(
            &mut state,
            &mut game,
            7,
            None,
            None,
            None,
            0,
            EventCallback::EffectHandler(1),
            0,
        );
        let one_shot = create_event_record(
            &mut state,
            &mut game,
            0,
            None,
            None,
            None,
            0,
            EventCallback::EffectHandler(2),
            0,
        );
        let mut services = Services::default();
        dispatch_deferred_events(&mut state, &mut game, &mut services, 0);
        assert_eq!(game.event_records.get(repeat).due_tick, 7);
        assert_eq!(game.event_queue, [repeat]);
        assert_eq!(state.free_event_count(), 1);
        assert_eq!(state.free_events.borrow()[0], one_shot);
    }
}
