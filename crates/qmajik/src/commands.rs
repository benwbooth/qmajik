//! Direct translation of `recomp/source/commands.c`.
//!
//! This unit owns the player-facing verbs that combine menu selection with
//! actors, items, effects, and map cells.  The native representation keeps
//! those relationships as typed arena identifiers; table-address tests from
//! the recovered C are expressed as [`ItemKindCapabilities`] values.

use crate::actorsys::destroy_actor;
use crate::catalog_symbols::{ActionId, EffectKindId, EffectTagId};
use crate::cellrm::{detach_object_chain, place_on_map, CellGameServices};
use crate::itemall::detach_item_effect_run;
use crate::menuall::{
    add_text_list_entry, clear_screen_entries, clone_object_record, draw_actor_inventory,
    insert_inventory_chain, notify_matching_items, select_ability_from_menu,
    select_menu_list_record, unlink_actor_node, MenuGameServices, MenuState, MenuTarget,
};
use crate::model::{
    action_definition_from_record_kind, ActionDefinitionId, Actor, ActorAttribute, ActorModes,
    ActorStateFlags, Direction, EffectFlags, EffectRecord, EventCallback, EventRecord, GameInt,
    GameState, GameWord, HumanVariant, Id, Item, ItemCategoryFlags, ItemDescriptorFlags, ItemFlags,
    ItemKindCapabilities, Position, TerrainGlyph, TerrainKind,
};
use crate::navall::{direction_from_delta, direction_from_roll};
use crate::platform::{GameKey, KeyCode, SoundEffect};
use crate::poolmem::{allocate_pool_record, free_record_chain, release_item_chain, PoolState};
use crate::runtime::dispatch::DefinitionHandler;
use crate::worldsys::{attach_generation_record, format_item_display_name, WorldGameServices};

const MAP_LAST_ROW: i16 = 99;
const MAP_LAST_COLUMN: i16 = 49;
const PERCENT_ROLL_FACES: GameInt = 100;

const SPELL_LEVEL_INPUT_BYTES: usize = 16;
const CLOSED_DOOR_GUARD_MAGNITUDE: GameInt = 206;
const PHYSICAL_MISHAP_ROLL_FACES: GameInt = 20;
const BASH_ACTOR_RECOIL_LIMIT: GameInt = 3;
const BASH_OBJECT_RECOIL_LIMIT: GameInt = 2;
const BASH_SELF_DAMAGE_LIMIT: GameInt = 4;
const LOCK_BREAK_LIMIT: GameInt = 5;
const KICK_MONSTER_BALANCE_LIMIT: GameInt = 2;
const KICK_MOVEMENT_BALANCE_LIMIT: GameInt = 3;
const KICK_SELF_DAMAGE_LIMIT: GameInt = 4;
const EXAMINE_CONFUSION_DELAY_ROLL: GameInt = 15;
const HUNGER_THRESHOLD: GameInt = 100;
const JUMP_SOUND_LIMIT: GameInt = 11;
const JUMP_TIRING_LIMIT: GameInt = 3;
const JUMP_MINOR_FUMBLE_LIMIT: GameInt = 51;
const JUMP_DISPLACEMENT_SCALE: GameInt = 20;
const JUMP_LIGHT_BURDEN_LIMIT: GameInt = 20;
const JUMP_MEDIUM_BURDEN_LIMIT: GameInt = 50;
const JUMP_HEAVY_BURDEN_LIMIT: GameInt = 100;
const JUMP_VERY_HEAVY_BURDEN_LIMIT: GameInt = 175;
const JUMP_MAXIMUM_BURDEN: GameInt = 250;
const JUMP_MAP_DISTANCE_DIVISOR: GameInt = 40;
const PICKUP_HIDDEN_SEARCH_FAILURE_LIMIT: GameInt = 16;
const THROW_MAXIMUM_AXIS_DISTANCE: u16 = 10;
const IMPACT_SIZE_DIVISOR: GameInt = 7;
const IMPACT_SHATTER_LIMIT: GameInt = 11;
const IMPACT_WEAR_ROLL_FACES: GameInt = 10;
const IMPACT_WEAR_LIMIT: GameInt = 3;
const IMPACT_FRAGILE_SIZE_LIMIT: u8 = 20;
const SHIELD_BLOCK_SKILL_MULTIPLIER: GameInt = 2;
const SHIELD_DURABILITY_DIVISOR: GameInt = 4;

#[derive(Clone, Debug, Default, serde::Deserialize, serde::Serialize)]
/// Persistent state for command operations.
pub struct CommandState {
    /// Reusable selection-menu state shared by player commands.
    pub menu: MenuState,
    /// Allocator/free-list state for effects created by commands.
    pub pool: PoolState,
    /// Set by object-selection flows that explicitly request the pack rather
    /// than an available hand.
    pub force_pack_selection: bool,
}

/// Operations supplied by other recovered units or the final host
/// composition. Each method performs real gameplay work; none is a no-op
/// compatibility shim.
pub trait CommandGameServices: MenuGameServices {
    /// Read a hero action direction from the native keyboard or map pointer.
    fn read_player_direction(&mut self, game: &GameState, actor: Id<Actor>) -> Option<Direction>;
    /// Detach a scheduled event and return its record to the pool.
    fn recycle_event(&mut self, game: &mut GameState, event: Id<EventRecord>);
    /// Abort after detecting an impossible command-state invariant.
    fn report_command_invariant(&mut self, code: &str) -> !;
    /// Create actor attachment.
    fn create_actor_attachment(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        master_variant: GameWord,
    );
    /// Dispatch pending effect.
    fn dispatch_pending_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    );
    /// Apply definition effect.
    fn apply_definition_effect(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    );
    /// Remove item record.
    fn remove_item_record(&mut self, game: &mut GameState, item: Id<Item>, announce: bool);
    /// Move an actor stepwise toward a target until blocked or complete.
    fn move_actor_along_line(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        movement: Id<EffectRecord>,
    );
    /// Blink a visible actor glyph to mark a command target.
    fn blink_visible_actor(&mut self, game: &GameState, actor: Id<Actor>);
    /// Report whether the selected adapter uses the CGA colour policy.
    fn is_cga_colour(&self) -> bool;
    /// Clear message area.
    fn clear_message_area(&mut self);
    /// Echo a command key in the main command input field.
    fn echo_command_key(&mut self, key: u8);
}

fn item_has_capability(game: &GameState, item: Id<Item>, capability: ItemKindCapabilities) -> bool {
    let item = game.items.get(item);
    game.item_catalog
        .kind(item.item_class, item.kind)
        .capabilities
        .contains(capability)
}

fn action_id(effect: &EffectRecord) -> Option<ActionDefinitionId> {
    action_definition_from_record_kind(effect.kind)
}

fn stepped_position(position: Position, direction: Direction) -> Option<Position> {
    let row = i16::from(position.row) + direction.row_step();
    let column = i16::from(position.column) + direction.column_step();
    if !(0..=MAP_LAST_ROW).contains(&row) || !(0..=MAP_LAST_COLUMN).contains(&column) {
        return None;
    }
    Some(Position::new(row as u8, column as u8))
}

fn prepend_item_effect(
    state: &mut CommandState,
    game: &mut GameState,
    item: Id<Item>,
    record: EffectRecord,
) -> Id<EffectRecord> {
    let id = allocate_pool_record(&mut state.pool, game);
    let mut record = record;
    let old_head = game.items.get(item).effects;
    record.next = old_head;
    record.previous = None;
    *game.effects.get_mut(id) = record;
    if let Some(old_head) = old_head {
        game.effects.get_mut(old_head).previous = Some(id);
    }
    game.items.get_mut(item).effects = Some(id);
    id
}

fn prepend_actor_effect(
    state: &mut CommandState,
    game: &mut GameState,
    actor: Id<Actor>,
    record: EffectRecord,
) -> Id<EffectRecord> {
    let id = allocate_pool_record(&mut state.pool, game);
    let mut record = record;
    let old_head = game.actors.get(actor).effects;
    record.next = old_head;
    record.previous = None;
    *game.effects.get_mut(id) = record;
    if let Some(old_head) = old_head {
        game.effects.get_mut(old_head).previous = Some(id);
    }
    game.actors.get_mut(actor).effects = Some(id);
    id
}

fn detach_item_effect(
    state: &mut CommandState,
    game: &mut GameState,
    item: Id<Item>,
    effect: Id<EffectRecord>,
) {
    let mut head = game.items.get(item).effects;
    game.effects.detach(&mut head, effect);
    game.items.get_mut(item).effects = head;
    free_record_chain(&mut state.pool, &mut game.effects, Some(effect));
}

/// Remove every effect of one semantic kind from an item. This also repairs
/// saves written by early native builds that left door collision records
/// outside the closed-door chained run.
fn detach_all_item_effects_of_kind(
    state: &mut CommandState,
    game: &mut GameState,
    item: Id<Item>,
    kind: EffectKindId,
) {
    while let Some(effect) = game
        .effects
        .find_by_kind(game.items.get(item).effects, kind.id())
    {
        detach_item_effect(state, game, item, effect);
    }
}

fn append_effect_after(
    state: &mut CommandState,
    game: &mut GameState,
    after: Id<EffectRecord>,
    mut record: EffectRecord,
) -> Id<EffectRecord> {
    let next = game.effects.get(after).next;
    let id = allocate_pool_record(&mut state.pool, game);
    record.previous = Some(after);
    record.next = next;
    *game.effects.get_mut(id) = record;
    game.effects.get_mut(after).next = Some(id);
    if let Some(next) = next {
        game.effects.get_mut(next).previous = Some(id);
    }
    id
}

/// Complete a door's closed-state effect run after its leading container
/// marker. The first two records chain into the blocker; the separate guard
/// supplies the visible closed-door glyph through its field-upkeep tag.
fn append_closed_door_effects(
    state: &mut CommandState,
    game: &mut GameState,
    closed: Id<EffectRecord>,
) {
    game.effects
        .get_mut(closed)
        .flags
        .insert(EffectFlags::CHAINED);
    let operate = append_effect_after(
        state,
        game,
        closed,
        EffectRecord {
            kind: EffectKindId::ClosedDoorCollision.id(),
            magnitude: 1,
            tag: EffectTagId::OnOperate.id(),
            handler: DefinitionHandler::ShowClosedDoorMessage.id(),
            flags: EffectFlags(EffectFlags::CHAINED),
            ..EffectRecord::default()
        },
    );
    let blocker = append_effect_after(
        state,
        game,
        operate,
        EffectRecord {
            kind: EffectKindId::BlocksCell.id(),
            magnitude: 1,
            ..EffectRecord::default()
        },
    );
    append_effect_after(
        state,
        game,
        blocker,
        EffectRecord {
            kind: EffectKindId::DoorGuard.id(),
            magnitude: CLOSED_DOOR_GUARD_MAGNITUDE,
            tag: EffectTagId::FieldUpkeep.id(),
            ..EffectRecord::default()
        },
    );
}

fn visible_logical_items(game: &GameState, mut cursor: Option<Id<Item>>) -> Vec<Id<Item>> {
    let mut items = Vec::new();
    while let Some(item) = cursor {
        if game
            .effects
            .find_by_kind(
                game.items.get(item).effects,
                EffectKindId::ConcealedItem.id(),
            )
            .is_none()
            && !game.items.get(item).flags.contains(ItemFlags::IN_PILE)
        {
            items.push(item);
        }
        let mut tail = item;
        while game.items.get(tail).flags.contains(ItemFlags::CHAINED) {
            let Some(next) = game.items.get(tail).next else {
                break;
            };
            tail = next;
        }
        cursor = game.items.get(tail).next;
    }
    items
}

fn select_item_candidates(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    candidates: &[Id<Item>],
    prompt: &str,
) -> Option<Id<Item>> {
    clear_screen_entries(&mut state.menu);
    for item in candidates {
        add_text_list_entry(&mut state.menu, game, MenuTarget::Item(*item), None);
    }
    if candidates.len() == 1 {
        return candidates.first().copied();
    }
    select_menu_list_record(&mut state.menu, game, services, prompt, false).and_then(|target| {
        if let MenuTarget::Item(item) = target {
            Some(item)
        } else {
            None
        }
    })
}

/// List every plain (variant 0) spellbook in the holder's pack: an item
/// qualifies when its 11-byte kind entry carries the spellbook variant
/// table. Grouped followers (flags bit 0) are skipped past. Returns the
/// last spellbook listed, or null when the pack holds none.
/// C: `commands.c::list_pack_spellbooks`.
// @c-function list_pack_spellbooks
pub fn list_pack_spellbooks(
    state: &mut CommandState,
    game: &GameState,
    holder: Id<Actor>,
) -> Option<Id<Item>> {
    let mut cursor = game.actors.get(holder).inventory;
    let mut last = None;
    while let Some(item) = cursor {
        if item_has_capability(game, item, ItemKindCapabilities::SPELLBOOK)
            && game.items.get(item).variant == 0
        {
            add_text_list_entry(&mut state.menu, game, MenuTarget::Item(item), None);
            last = Some(item);
            let mut tail = item;
            while game.items.get(tail).flags.contains(ItemFlags::CHAINED) {
                let Some(next) = game.items.get(tail).next else {
                    break;
                };
                tail = next;
            }
            cursor = game.items.get(tail).next;
        } else {
            cursor = game.items.get(item).next;
        }
    }
    last
}

/// List the pages bound behind a spellbook: walk the items grouped after
/// it (flags bit 0 continues the group) and list each whose effect chain
/// answers to key 0x464. Returns the last page listed, or null.
/// C: `commands.c::list_spellbook_pages`.
// @c-function list_spellbook_pages
pub fn list_spellbook_pages(
    state: &mut CommandState,
    game: &GameState,
    book: Id<Item>,
) -> Option<Id<Item>> {
    let mut cursor = game.items.get(book).next;
    let mut last = None;
    while let Some(page) = cursor {
        if game
            .effects
            .find_by_tag(game.items.get(page).effects, EffectTagId::SpellLibrary.id())
            .is_some()
        {
            add_text_list_entry(&mut state.menu, game, MenuTarget::Item(page), None);
            last = Some(page);
        }
        if !game.items.get(page).flags.contains(ItemFlags::CHAINED) {
            break;
        }
        cursor = game.items.get(page).next;
    }
    last
}

/// The 'c' command: cast from a spellbook. The class template's traits
/// word must allow casting; light, sight, calm (no kind-0x89 confusion)
/// and freedom from mode bits 4/0x10/0x80 are all required. The caster
/// picks a book from the pack (its flags 0x40/0x80 must suit the class
/// tradition), then a page, then a spell record (kind 0x8000|n indexes
/// the 33-byte spell table). A page above the caster's spell level (one
/// per three hero levels) only causes a headache (master-variant 0x73).
/// Casting pays the spell's move and mana costs -- a kind-0x98 muffling
/// field on the square silences it -- and queues a kind-0x85 completion
/// event holding the spell and the chosen level.
/// C: `commands.c::cast_spell`.
// @c-function cast_spell
pub fn cast_spell(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    const LIGHT_ROLL_FACES: GameInt = 100;
    const LEVELS_PER_SPELL_LEVEL: u8 = 3;
    const MAXIMUM_CAST_LEVEL: GameInt = 30;

    let actor_snapshot = game.actors.get(actor).clone();
    let Some(class_definition) = game
        .bestiary
        .species
        .get(usize::from(actor_snapshot.kind_index))
        .and_then(|species| species.variants.get(usize::from(actor_snapshot.variant.0)))
    else {
        return false;
    };
    let can_cast_divine = class_definition.generation.divine_library;
    let can_cast_arcane = class_definition.generation.arcane_library;
    if !can_cast_divine && !can_cast_arcane {
        services.write_message_line("can't cast spells!");
        return false;
    }
    if services.noticing_roll(game, actor_snapshot.position)
        < LIGHT_ROLL_FACES - services.effective_seeing(game, actor)
    {
        services.write_message_line("too dark to read the spellbook!");
        return false;
    }
    if actor_snapshot
        .state_flags
        .contains(ActorStateFlags::CONFUSED)
    {
        services.write_message_line("the words swim around on the page");
        return false;
    }
    if game.hero == Some(actor) && actor_snapshot.modes.contains(ActorModes::ACTION_BLOCKED) {
        let message = services.action_blocked_message().to_owned();
        services.write_message_line(&message);
        return false;
    }
    if actor_snapshot.modes.contains(ActorModes::CANNOT_SEE) {
        services.write_message_line("can't cast a spell while blind!");
        return false;
    }
    if actor_snapshot.modes.contains(ActorModes::FLYING) {
        services.write_message_line("can't cast a spell while flying");
        return false;
    }
    if game
        .effects
        .find_by_kind(actor_snapshot.effects, EffectKindId::Confusion.id())
        .is_some()
    {
        services.write_message_line("too confused to cast!");
        return false;
    }

    clear_screen_entries(&mut state.menu);
    let mut selected = list_pack_spellbooks(state, game, actor);
    if state.menu.entries.is_empty() {
        services.write_message_line("no spellbook in pack");
        return false;
    }
    if state.menu.entries.len() > 1 {
        selected = select_menu_list_record(&mut state.menu, game, services, "which book", false)
            .and_then(|target| match target {
                MenuTarget::Item(item) => Some(item),
                _ => None,
            });
    }
    let Some(book) = selected else {
        services.write_message_line("none");
        return false;
    };
    let book_flags = game.items.get(book).flags;
    if !(can_cast_divine && can_cast_arcane)
        && ((can_cast_divine && !book_flags.contains(ItemFlags::FIRST_SPELL_TRADITION))
            || (can_cast_arcane && !book_flags.contains(ItemFlags::SECOND_SPELL_TRADITION)))
    {
        services.write_message_line("can't read this spellbook!");
        return false;
    }

    clear_screen_entries(&mut state.menu);
    selected = list_spellbook_pages(state, game, book);
    if state.menu.entries.is_empty() {
        services.write_message_line("no pages in spellbook!");
        return false;
    }
    if state.menu.entries.len() > 1 {
        selected = select_menu_list_record(&mut state.menu, game, services, "which page?", false)
            .and_then(|target| match target {
                MenuTarget::Item(item) => Some(item),
                _ => None,
            });
    }
    let Some(page) = selected else {
        services.write_message_line("none");
        return false;
    };

    let mut scan = game.items.get(page).effects;
    while let Some(effect) = scan {
        let record = game.effects.get(effect);
        if let Some(id) = action_id(record) {
            if game.type_catalog.required_action(id).spell_level
                > actor_snapshot.level / LEVELS_PER_SPELL_LEVEL + 1
            {
                services.write_message_line("the effort causes a headache");
                services.create_actor_attachment(game, actor, ActionId::Stupidity.record_kind());
                game.actors.get_mut(actor).stored_moves =
                    game.actors.get(actor).stored_moves.wrapping_add(u16::from(
                        game.type_catalog
                            .required_action(ActionId::Stupidity.id())
                            .action_cost,
                    ));
                return true;
            }
            break;
        }
        scan = record.next;
    }

    clear_screen_entries(&mut state.menu);
    scan = game.items.get(page).effects;
    while let Some(effect) = scan {
        let record = game.effects.get(effect).clone();
        if action_id(&record).is_some() {
            add_text_list_entry(&mut state.menu, game, MenuTarget::Effect(effect), None);
        }
        let mut tail = effect;
        while game.effects.get(tail).flags.contains(EffectFlags::CHAINED) {
            let Some(next) = game.effects.get(tail).next else {
                break;
            };
            tail = next;
        }
        scan = game.effects.get(tail).next;
    }
    let Some(spell) =
        select_ability_from_menu(&mut state.menu, game, services, "which spell?", true)
    else {
        services.write_message_line("none");
        return false;
    };
    let Some(id) = action_id(game.effects.get(spell)) else {
        return false;
    };
    let action = game.type_catalog.required_action(id).clone();
    let cast_level = if !game.prompt_for_spell_level {
        GameInt::from(actor_snapshot.level)
    } else {
        let minimum = (GameInt::from(action.spell_level) - 1) * 3 + 1;
        services.write_message_line(&format!(
            "Cast at what level? [{minimum} - {}]",
            actor_snapshot.level
        ));
        let text = services.read_text_input(SPELL_LEVEL_INPUT_BYTES);
        let value = if text.is_empty() {
            GameInt::from(actor_snapshot.level)
        } else {
            text.parse::<GameInt>().unwrap_or(0)
        };
        if !(1..=MAXIMUM_CAST_LEVEL).contains(&value) {
            services.write_message_line(if value > MAXIMUM_CAST_LEVEL {
                "level must be 30 or less"
            } else {
                "aborted"
            });
            return false;
        }
        value
    };

    game.actors.get_mut(actor).stored_moves = game
        .actors
        .get(actor)
        .stored_moves
        .wrapping_add(u16::from(action.action_cost));
    if game.actors.get(actor).stats.mana < action.mana_cost {
        services.write_message_line("not enough mana!");
        return true;
    }
    game.actors.get_mut(actor).stats.mana -= action.mana_cost;
    if game
        .effects
        .find_by_kind(
            game.map.cell(actor_snapshot.position).effects,
            EffectKindId::SilencingField.id(),
        )
        .is_some()
    {
        services.write_message_line("no spell can be cast in the profound silence!");
        return true;
    }

    game.actors
        .get_mut(actor)
        .state_flags
        .set_exclusive_mode(ActorStateFlags::CASTING);
    services.write_message_line(&format!("begin casting{}", action.name));
    services.play_sound_effect(SoundEffect::RisingComplex);
    let pending = game.event_records.insert(EventRecord {
        due_tick: game.actors.get(actor).stored_moves as GameInt,
        callback: EventCallback::SpellCompletion,
        held_effect: Some(spell),
        integer_argument: cast_level,
        ..EventRecord::default()
    });
    if let Some(old) = game.actors.get(actor).pending_action {
        services.recycle_event(game, old);
    }
    game.actors.get_mut(actor).pending_action = Some(pending);
    true
}

/// Run a creature's queued command: announce the subject's variant name,
/// swap the command's magnitude into the subject, call the subject's
/// handler, restore the magnitude, and -- unless the creature is gone --
/// advance its banked credit, set it hunting, and recycle the command.
/// C: `commands.c::apply_entity_pending_command`.
// @c-function apply_entity_pending_command
pub fn apply_entity_pending_command(
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    entity: Id<Actor>,
) -> bool {
    let command = game
        .actors
        .get(entity)
        .pending_action
        .unwrap_or_else(|| services.report_command_invariant("cII1"));
    let subject = game
        .event_records
        .get(command)
        .held_effect
        .unwrap_or_else(|| services.report_command_invariant("cII2"));
    let saved_magnitude = game.effects.get(subject).magnitude;
    if game.effects.get(subject).handler != 0 {
        if let Some(hero) = game.hero {
            services.refresh_actor_view_edges(game, hero);
        }
        services.play_sound_effect(SoundEffect::SweepDouble);
        if let Some(id) = action_id(game.effects.get(subject)) {
            services.write_message_line(game.type_catalog.required_action(id).name);
        }
        game.effects.get_mut(subject).magnitude = game.event_records.get(command).integer_argument;
        services.dispatch_pending_effect(game, entity, subject);
        game.effects.get_mut(subject).magnitude = saved_magnitude;
    }
    if !game
        .actors
        .get(entity)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        if let Some(hero) = game.hero {
            services.refresh_creature_panel(game, hero);
        }
        game.actors.get_mut(entity).stored_moves =
            game.actors.get(entity).stored_moves.wrapping_add(1);
        game.actors
            .get_mut(entity)
            .state_flags
            .set_exclusive_mode(ActorStateFlags::HUNTING);
        game.actors.get_mut(entity).pending_action = None;
        services.recycle_event(game, command);
    }
    true
}

/// Pick a numpad-style direction (1..9, 5 excluded) for an action: a
/// monster aims at its quarry (the original passes the row delta for
/// both arguments, so the column delta never weighs in) or wanders at
/// random; the hero is prompted and answers with an arrow/corner key.
/// Returns 0 when the hero presses escape.
/// C: `commands.c::choose_actor_direction`.
// @c-function choose_actor_direction
pub fn choose_actor_direction(
    game: &GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> Option<Direction> {
    let actor_record = game.actors.get(actor);
    if game.hero == Some(actor) {
        return services.read_player_direction(game, actor);
    }
    if let Some(quarry) = actor_record.quarry {
        let delta =
            i16::from(game.actors.get(quarry).position.row) - i16::from(actor_record.position.row);
        // Preserve the recovered command-system bug: it supplies the row
        // delta for both axes.
        return direction_from_delta(delta, delta);
    }
    loop {
        if let Some(direction) = direction_from_roll(services.random_below(9)) {
            return Some(direction);
        }
    }
}

/// Translate one keyboard direction without consuming any input. The native
/// runtime shares this mapping when a direction prompt accepts either arrows
/// or a map click.
pub(crate) fn direction_from_input_key(key: KeyCode) -> Option<Direction> {
    match GameKey::from_code(key) {
        Some(GameKey::End) => Some(Direction::SouthWest),
        Some(GameKey::Down) => Some(Direction::South),
        Some(GameKey::PageDown) => Some(Direction::SouthEast),
        Some(GameKey::Left) => Some(Direction::West),
        Some(GameKey::Right) => Some(Direction::East),
        Some(GameKey::Home) => Some(Direction::NorthWest),
        Some(GameKey::Up) => Some(Direction::North),
        Some(GameKey::PageUp) => Some(Direction::NorthEast),
        _ => None,
    }
}

/// The 'o' command: pick a direction, then walk the items on the chosen
/// square offering to close whatever stands open (kind 0x53) or open
/// whatever stands closed (kind 0x54); hidden items (kind 0x55) are
/// passed over. With a single candidate no confirmation is asked.
/// C: `commands.c::operate_adjacent_object`.
// @c-function operate_adjacent_object
pub fn operate_adjacent_object(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        services.write_message_line("can't operate things while flying!");
        return false;
    }
    let Some(direction) = choose_actor_direction(game, services, actor) else {
        return false;
    };
    let Some(target) = stepped_position(game.actors.get(actor).position, direction) else {
        services.write_message_line("out of bounds");
        return false;
    };
    if game.map.cell(target).actor.is_some() {
        services.write_message_line("the monster is in the way!");
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(pace);
        return true;
    }
    let Some(mut item) = game.map.cell(target).floor_items else {
        services.write_message_line("nothing chosen");
        return false;
    };
    let single_item = game.items.get(item).next.is_none();
    loop {
        let effects = game.items.get(item).effects;
        if game
            .effects
            .find_by_kind(effects, EffectKindId::ConcealedItem.id())
            .is_none()
        {
            let (verb, is_open) = if game
                .effects
                .find_by_kind(effects, EffectKindId::Container.id())
                .is_some()
            {
                ("close ", true)
            } else if game
                .effects
                .find_by_kind(effects, EffectKindId::ClosedContainer.id())
                .is_some()
            {
                ("open the", false)
            } else {
                ("", false)
            };
            if !verb.is_empty() {
                let accepted = if single_item {
                    true
                } else {
                    let name = format_item_display_name(game, services, item);
                    services.write_message_line(&format!("{verb}{name}?"));
                    loop {
                        match services.read_key_code() {
                            key if key == u16::from(b'y') => break true,
                            key if key == u16::from(b'n') => break false,
                            _ => services.write_message_line("please enter y or n"),
                        }
                    }
                };
                if accepted {
                    if is_open {
                        let _ = close_special_object(state, game, services, actor, item);
                    } else {
                        let _ = open_locked_object(state, game, services, actor, item);
                    }
                    return true;
                }
            }
        }
        let Some(next) = game.items.get(item).next else {
            break;
        };
        item = next;
    }
    services.write_message_line("nothing to operate");
    false
}

/// Roll agility plus intelligence, including their effect totals, against
/// a percentage roll for each adjacent square. Success clears every
/// concealed-item marker there and requests a redraw. Always costs a turn.
/// C: `commands.c::search_surroundings`.
// @c-function search_surroundings
pub fn search_surroundings(
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    let actor_record = game.actors.get(actor).clone();
    for direction in [
        Direction::SouthWest,
        Direction::South,
        Direction::SouthEast,
        Direction::West,
        Direction::East,
        Direction::NorthWest,
        Direction::North,
        Direction::NorthEast,
    ] {
        let Some(position) = stepped_position(actor_record.position, direction) else {
            continue;
        };
        let Some(mut item) = game.map.cell(position).floor_items else {
            continue;
        };
        let dexterity = services.total_actor_effect(
            game,
            actor,
            EffectTagId::Dexterity.id(),
            GameInt::from(actor_record.stats.base_stats[ActorAttribute::Dexterity.index()]),
        );
        let intelligence = services.total_actor_effect(
            game,
            actor,
            EffectTagId::Intelligence.id(),
            GameInt::from(actor_record.stats.base_stats[ActorAttribute::Intelligence.index()]),
        );
        if services.random_below(PERCENT_ROLL_FACES) < dexterity + intelligence {
            loop {
                if let Some(hidden) = game.effects.find_by_kind(
                    game.items.get(item).effects,
                    EffectKindId::ConcealedItem.id(),
                ) {
                    game.effects.get_mut(hidden).kind = 0;
                    game.effects.get_mut(hidden).tag = 0;
                    services.write_message_line("you discover something hidden");
                    game.map.cell_mut(position).screen.display_dirty = true;
                }
                let Some(next) = game.items.get(item).next else {
                    break;
                };
                item = next;
            }
        }
    }
    services.update_actor_rest(game, actor);
    true
}

fn held_tool(game: &GameState, actor: Id<Actor>, variant: u8) -> Option<Id<Item>> {
    let equipment = game.actors.get(actor).equipment.as_ref()?;
    [equipment.left_hand(), equipment.right_hand()]
        .into_iter()
        .flatten()
        .find(|tool| {
            item_has_capability(game, *tool, ItemKindCapabilities::LOCK_TOOL)
                && game.items.get(*tool).variant == variant
        })
}

/// Open an adjacent closed object. A concealed object only earns
/// "operate what?". A lock wants the tool kind in either hand: variant
/// zero is the key and variant four the picklock. Picklocks are restricted
/// to the four thief-line actor variants. Agility plus tool level must beat
/// a percentage roll. Success removes the lock and changes the closed
/// marker to an open-container marker.
/// C: `commands.c::open_locked_object`.
// @c-function open_locked_object
pub fn open_locked_object(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
    object: Id<Item>,
) -> bool {
    services.play_sound_effect(SoundEffect::BurstDescending);
    let is_door = item_has_capability(game, object, ItemKindCapabilities::DOOR);
    let Some(closed) = game.effects.find_by_kind(
        game.items.get(object).effects,
        EffectKindId::ClosedContainer.id(),
    ) else {
        services.write_message_line("od1");
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(pace);
        return true;
    };
    if game
        .effects
        .find_by_kind(
            game.items.get(object).effects,
            EffectKindId::ConcealedItem.id(),
        )
        .is_some()
    {
        services.write_message_line("operate what?");
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(pace);
        return true;
    }
    services.run_effect_tag(
        game,
        game.items.get(object).effects,
        EffectTagId::PostTrigger.id(),
        actor,
    );
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return true;
    }

    if let Some(lock) = game
        .effects
        .find_by_kind(game.items.get(object).effects, EffectKindId::Lock.id())
    {
        services.write_message_line("it is locked");
        let tool = if let Some(key) = held_tool(game, actor, 0) {
            services.write_message_line("you use the key in your hand");
            Some((key, true))
        } else if let Some(pick) = held_tool(game, actor, 4) {
            services.write_message_line("you use the picklock in your hand");
            Some((pick, false))
        } else {
            None
        };
        let Some((tool, is_key)) = tool else {
            let pace = services.pace_after_effects(game, actor);
            game.actors.get_mut(actor).stored_moves =
                game.actors.get(actor).stored_moves.wrapping_add(pace);
            return true;
        };
        let is_lock_picker = matches!(
            HumanVariant::from_index(game.actors.get(actor).variant.0),
            Some(
                HumanVariant::Assassin
                    | HumanVariant::Thief
                    | HumanVariant::Ninja
                    | HumanVariant::MasterThief
            )
        );
        if !is_key && !is_lock_picker {
            services.write_message_line("not being a Thief, you have no luck");
            let pace = services.pace_after_effects(game, actor);
            game.actors.get_mut(actor).stored_moves =
                game.actors.get(actor).stored_moves.wrapping_add(pace);
            return true;
        }
        let dexterity = services.total_actor_effect(
            game,
            actor,
            EffectTagId::Dexterity.id(),
            GameInt::from(
                game.actors.get(actor).stats.base_stats[ActorAttribute::Dexterity.index()],
            ),
        );
        if dexterity + game.items.get(tool).level > services.random_below(PERCENT_ROLL_FACES) {
            services.play_sound_effect(SoundEffect::PulsesRandom);
            services.write_message_line("you unlock it!");
            detach_item_effect(state, game, object, lock);
        } else {
            services.play_sound_effect(SoundEffect::CrashLayered);
            services.write_message_line("it will not unlock!");
            let pace = services.pace_after_effects(game, actor);
            game.actors.get_mut(actor).stored_moves =
                game.actors.get(actor).stored_moves.wrapping_add(pace);
            return true;
        }
    }

    if game.hero == Some(actor) {
        let name = format_item_display_name(game, services, object);
        services.write_message_line(&format!("you open the{name}"));
    }
    // Closed doors own a chained marker/operate-handler/blocker run. Removing
    // just the head leaves the square impassable and makes the open door still
    // answer "door is closed" on its next operate command.
    detach_item_effect_run(&mut state.pool, game, object, closed);
    if is_door {
        detach_all_item_effects_of_kind(state, game, object, EffectKindId::ClosedDoorCollision);
        detach_all_item_effects_of_kind(state, game, object, EffectKindId::BlocksCell);
        detach_all_item_effects_of_kind(state, game, object, EffectKindId::DoorGuard);
    }
    prepend_item_effect(
        state,
        game,
        object,
        EffectRecord {
            kind: EffectKindId::Container.id(),
            magnitude: 1,
            ..EffectRecord::default()
        },
    );
    let position = game.items.get(object).position();
    if game.map.contains(position) {
        let cell = game.map.cell_mut(position);
        if is_door && matches!(cell.terrain, TerrainKind::WALLED | TerrainKind::WALL) {
            cell.terrain = TerrainKind::OCCUPIED;
        }
        cell.screen.display_dirty = true;
    }
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(pace);
    true
}

/// Replace an open-container marker with a closed marker. Door items also
/// receive an operate handler, a cell blocker, and a concealment guard;
/// their screen cell is then marked for redraw. The hero gets a message,
/// and every attempt consumes the actor's normal pace cost.
/// C: `commands.c::close_special_object`.
// @c-function close_special_object
pub fn close_special_object(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
    object: Id<Item>,
) -> bool {
    services.play_sound_effect(SoundEffect::BurstDescending);
    let Some(open) = game
        .effects
        .find_by_kind(game.items.get(object).effects, EffectKindId::Container.id())
    else {
        services.write_message_line("cd1");
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(pace);
        return false;
    };
    let is_door = item_has_capability(game, object, ItemKindCapabilities::DOOR);
    detach_item_effect(state, game, object, open);
    if is_door {
        detach_all_item_effects_of_kind(state, game, object, EffectKindId::ClosedDoorCollision);
        detach_all_item_effects_of_kind(state, game, object, EffectKindId::BlocksCell);
        detach_all_item_effects_of_kind(state, game, object, EffectKindId::DoorGuard);
    }
    let closed = prepend_item_effect(
        state,
        game,
        object,
        EffectRecord {
            kind: EffectKindId::ClosedContainer.id(),
            magnitude: 1,
            ..EffectRecord::default()
        },
    );
    if is_door {
        append_closed_door_effects(state, game, closed);
        let position = game.items.get(object).position();
        if game.map.contains(position) {
            game.map.cell_mut(position).screen.display_dirty = true;
        }
    }
    if game.hero == Some(actor) {
        let name = format_item_display_name(game, services, object);
        services.write_message_line(&format!("you close the{name}"));
    }
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(pace);
    false
}

/// The 'E' command: eat something edible (descriptor-category mask
/// 0x4000) from the hands or pack. A stack decrements its quantity
/// record (kind 10); a single item leaves the hand or pack and its
/// whole chain is released. Either way the item's QMAJIK_TAG_ITEM_USE and 0x41c
/// handlers run and one move is charged.
/// C: `commands.c::eat_item`.
// @c-function eat_item
pub fn eat_item(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.hero == Some(actor)
        && game
            .actors
            .get(actor)
            .modes
            .contains(ActorModes::ACTION_BLOCKED)
    {
        let message = services.action_blocked_message().to_owned();
        services.write_message_line(&message);
        return false;
    }
    if game.actors.get(actor).equipment.is_none() {
        // The original command emits the line twice.
        services.write_message_line("you have no hands!");
        services.write_message_line("you have no hands!");
        return false;
    }
    let Some(item) = notify_matching_items(
        &mut state.menu,
        game,
        services,
        actor,
        ItemCategoryFlags::WEARABLE_OR_EDIBLE.bits(),
        0,
    ) else {
        return false;
    };
    let quantity = game
        .effects
        .find_by_kind(game.items.get(item).effects, EffectKindId::Quantity.id());
    let consume_record = quantity.is_none_or(|record| game.effects.get(record).magnitude == 1);
    if consume_record {
        let (right, left) = game
            .actors
            .get(actor)
            .equipment
            .as_ref()
            .map(|slots| (slots.right_hand(), slots.left_hand()))
            .unwrap_or_default();
        if right != Some(item) && left != Some(item) {
            let _ = unlink_actor_node(game, services, actor, item);
            let position = game.actors.get(actor).position;
            game.items.get_mut(item).row = position.row;
            game.items.get_mut(item).column = position.column;
        }
        if let Some(slots) = game.actors.get_mut(actor).equipment.as_mut() {
            if slots.right_hand() == Some(item) {
                slots.set_right_hand(None);
            }
            if slots.left_hand() == Some(item) {
                slots.set_left_hand(None);
            }
        }
    } else if let Some(quantity) = quantity {
        game.effects.get_mut(quantity).magnitude -= 1;
    }
    let _ = services.run_item_tag_until_handled(game, item, EffectTagId::ItemUse.id());
    let _ = services.run_item_tag_until_handled(game, item, EffectTagId::ItemShatter.id());
    let name = format_item_display_name(game, services, item);
    services.write_message_line(&format!("you eat the{name}"));
    if consume_record {
        release_item_chain(&mut state.pool, game, Some(item));
    }
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(pace);
    true
}

fn charge_fractional_move(
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
    divisor: GameWord,
) {
    let cost = services.pace_after_effects(game, actor) / divisor + 1;
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(cost);
}

fn apply_bash_recoil(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) {
    let effect = allocate_pool_record(&mut state.pool, game);
    *game.effects.get_mut(effect) = EffectRecord {
        kind: ActionId::Stun.record_kind(),
        magnitude: GameInt::from(game.actors.get(actor).level) / 3 + 1,
        ..EffectRecord::default()
    };
    services.apply_definition_effect(game, actor, effect);
    free_record_chain(&mut state.pool, &mut game.effects, Some(effect));
}

/// The 'B' command: bash the chosen direction. A creature there is
/// attacked (d8 with an unbroken shield, else d4, with a 3-in-20 chance
/// of a level-scaled recoil effect on either side). Otherwise a visible
/// marker), uncontained object is chosen and battered: its quality
/// drops by d8/d4, the basher may hurt himself, a lock may break, and a
/// wrecked object explodes off the map. On-operate handlers
/// run afterwards.
/// C: `commands.c::bash_direction`.
// @c-function bash_direction
pub fn bash_direction(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        services.write_message_line("can't bash while flying!");
        return false;
    }
    if game.actors.get(actor).modes.contains(ActorModes::LEVITATED) {
        services.write_message_line("can't bash while levitated!");
        return false;
    }
    let Some(direction) = choose_actor_direction(game, services, actor) else {
        return false;
    };
    let Some(target_position) = stepped_position(game.actors.get(actor).position, direction) else {
        services.write_message_line("nothing to bash");
        return false;
    };

    if let Some(target) = game.map.cell(target_position).actor {
        if MenuGameServices::resolve_actor_attack(services, game, actor, target) {
            services.play_sound_effect(SoundEffect::AlternatingNoise);
            let shield = game
                .actors
                .get(actor)
                .equipment
                .as_ref()
                .and_then(|slots| slots.items[crate::model::EquipmentSlot::ShieldArm.index()])
                .filter(|shield| {
                    game.effects
                        .find_by_kind(game.items.get(*shield).effects, EffectKindId::Broken.id())
                        .is_none()
                });
            if shield.is_some() {
                services.write_message_line("you bash it with your shield!");
                let shield_damage = services.random_below(8);
                let _ = intercept_damage_with_shield(state, game, services, actor, shield_damage);
                let damage = services.random_below(8);
                game.actors.get_mut(target).stats.hit_points -= damage;
            } else {
                services.write_message_line("you bash it!");
                let damage = services.random_below(4);
                game.actors.get_mut(target).stats.hit_points -= damage;
                if services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < BASH_ACTOR_RECOIL_LIMIT {
                    apply_bash_recoil(state, game, services, actor);
                }
            }
            if services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < BASH_ACTOR_RECOIL_LIMIT {
                apply_bash_recoil(state, game, services, target);
            }
            if game.actors.get(target).stats.hit_points < 0 {
                let _ = destroy_actor(&mut state.pool, game, services, target);
            }
        }
        charge_fractional_move(game, services, actor, 3);
        return true;
    }

    let candidates = visible_logical_items(game, game.map.cell(target_position).floor_items);
    let Some(selected) = select_item_candidates(state, game, services, &candidates, "Bash what?")
    else {
        services.write_message_line("nothing to bash");
        return false;
    };
    services.play_sound_effect(SoundEffect::AlternatingNoise);
    let shield = game
        .actors
        .get(actor)
        .equipment
        .as_ref()
        .and_then(|slots| slots.items[crate::model::EquipmentSlot::ShieldArm.index()])
        .filter(|shield| {
            game.effects
                .find_by_kind(game.items.get(*shield).effects, EffectKindId::Broken.id())
                .is_none()
        });
    if shield.is_some() {
        services.write_message_line("you bash with your shield!");
        let damage = services.random_below(8);
        let _ = intercept_damage_with_shield(state, game, services, actor, damage);
        if !game.items.get(selected).is_campaign_artifact() {
            game.items.get_mut(selected).quality =
                game.items.get(selected).quality.wrapping_sub(damage as u8);
        }
    } else {
        services.write_message_line("you bash it!");
        let damage = services.random_below(4);
        if !game.items.get(selected).is_campaign_artifact() {
            game.items.get_mut(selected).quality =
                game.items.get(selected).quality.wrapping_sub(damage as u8);
        }
        if services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < BASH_OBJECT_RECOIL_LIMIT {
            apply_bash_recoil(state, game, services, actor);
        }
        if services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < BASH_SELF_DAMAGE_LIMIT {
            services.write_message_line("owwwwwwwch!");
            let damage = services.random_below(3);
            game.actors.get_mut(actor).stats.hit_points -= damage;
            if game.actors.get(actor).stats.hit_points < 0 {
                services.write_message_line("you bashed yourself to death");
                let _ = destroy_actor(&mut state.pool, game, services, actor);
                return true;
            }
        }
    }
    // `quality` is the recovered unsigned byte. Turbo C wraps the
    // subtraction, so this source-level `< 0` test can never fire.
    if GameInt::from(game.items.get(selected).quality) < 0 {
        services.play_sound_effect(SoundEffect::CrackleDescending);
        services.write_message_line("it explodes in your face!");
        let position = game.items.get(selected).position();
        if game.map.contains(position) {
            game.map.cell_mut(position).screen.display_dirty = true;
        }
        services.remove_item_record(game, selected, true);
    }
    if let Some(lock) = game
        .effects
        .find_by_kind(game.items.get(selected).effects, EffectKindId::Lock.id())
    {
        if services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < LOCK_BREAK_LIMIT {
            services.play_sound_effect(SoundEffect::PulsesRandom);
            services.write_message_line("you break the lock!");
            detach_item_effect(state, game, selected, lock);
        }
    }
    services.run_item_tag_until_handled(game, selected, EffectTagId::OnOperate.id());
    charge_fractional_move(game, services, actor, 3);
    true
}

/// The 'K' command: kick the chosen direction. A creature there takes
/// d4 and may die; otherwise a visible, uncontained object is chosen,
/// detached from its square and sent sliding along the kick direction
/// (start_item_flight carries it toward the map edge). The kicker
/// may lose his balance or hurt himself, the object loses d4 quality
/// (gone when negative, with an explosion), a lock (kind 0x57) may
/// break, and tag 0x3ed handlers run afterwards.
/// C: `commands.c::kick_direction`.
// @c-function kick_direction
pub fn kick_direction(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.hero == Some(actor)
        && game
            .actors
            .get(actor)
            .modes
            .contains(ActorModes::ACTION_BLOCKED)
    {
        let message = services.action_blocked_message().to_owned();
        services.write_message_line(&message);
        return false;
    }
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        services.write_message_line("you are flying and can't kick");
        return false;
    }
    let Some(direction) = choose_actor_direction(game, services, actor) else {
        return false;
    };
    let Some(target_position) = stepped_position(game.actors.get(actor).position, direction) else {
        services.write_message_line("nothing to kick");
        return false;
    };
    if let Some(target) = game.map.cell(target_position).actor {
        if MenuGameServices::resolve_actor_attack(services, game, actor, target) {
            services.write_message_line("you kick the monster");
            services.play_sound_effect(SoundEffect::AlternatingNoise);
            let damage = services.random_below(4);
            game.actors.get_mut(target).stats.hit_points -= damage;
            if game.actors.get(target).stats.hit_points < 0 {
                let _ = destroy_actor(&mut state.pool, game, services, target);
            }
            if services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < KICK_MONSTER_BALANCE_LIMIT {
                services.write_message_line("you are off balance");
                let pace = services.pace_after_effects(game, actor);
                game.actors.get_mut(actor).stored_moves =
                    game.actors.get(actor).stored_moves.wrapping_add(pace);
            }
        }
        charge_fractional_move(game, services, actor, 3);
        return true;
    }

    let candidates = visible_logical_items(game, game.map.cell(target_position).floor_items);
    let Some(item) = select_item_candidates(state, game, services, &candidates, "Kick what?")
    else {
        services.write_message_line("nothing to kick");
        return false;
    };
    services.play_sound_effect(SoundEffect::AlternatingNoise);
    services.write_message_line("you kick it!");
    // This intentionally includes doors and other fixtures. The recovered C
    // detaches any visible, uncontained floor item and starts item flight;
    // opening a door is the separate Operate command.
    detach_object_chain(game, services, item);
    game.items.get_mut(item).row = target_position.row;
    game.items.get_mut(item).column = target_position.column;
    let mut outside_row = i16::from(target_position.row);
    let mut outside_column = i16::from(target_position.column);
    while (0..=MAP_LAST_ROW).contains(&outside_row)
        && (0..=MAP_LAST_COLUMN).contains(&outside_column)
    {
        outside_row += direction.row_step();
        outside_column += direction.column_step();
    }
    let edge_target = Position::new(
        outside_row.clamp(0, MAP_LAST_ROW) as u8,
        outside_column.clamp(0, MAP_LAST_COLUMN) as u8,
    );
    services.start_item_flight(game, actor, item, edge_target);
    if services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < KICK_MOVEMENT_BALANCE_LIMIT {
        services.write_message_line("you are off balance");
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(pace);
    }
    if services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < KICK_SELF_DAMAGE_LIMIT {
        services.write_message_line("Yoweeee!");
        let damage = services.random_below(3);
        game.actors.get_mut(actor).stats.hit_points -= damage;
        if game.actors.get(actor).stats.hit_points < 0 {
            services.write_message_line("you kicked yourself to death");
            let _ = destroy_actor(&mut state.pool, game, services, actor);
            return true;
        }
    }
    let damage = services.random_below(4);
    if !game.items.get(item).is_campaign_artifact() {
        game.items.get_mut(item).quality = game.items.get(item).quality.wrapping_sub(damage as u8);
    }
    // Preserve the same unsigned-byte comparison as the recovered C.
    if GameInt::from(game.items.get(item).quality) < 0 {
        services.play_sound_effect(SoundEffect::CrackleDescending);
        services.write_message_line("it explodes in your face!");
        let position = game.items.get(item).position();
        if game.map.contains(position) {
            game.map.cell_mut(position).screen.display_dirty = true;
        }
        services.remove_item_record(game, item, true);
    } else {
        if let Some(lock) = game
            .effects
            .find_by_kind(game.items.get(item).effects, EffectKindId::Lock.id())
        {
            if services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < LOCK_BREAK_LIMIT {
                services.play_sound_effect(SoundEffect::PulsesRandom);
                services.write_message_line("you break the lock!");
                detach_item_effect(state, game, item, lock);
            }
        }
        services.run_item_tag_until_handled(game, item, EffectTagId::OnOperate.id());
    }
    charge_fractional_move(game, services, actor, 3);
    true
}

/// Return the floor objects that ordinary examination is allowed to reveal.
/// Native hover inspection shares this traversal so it cannot expose a
/// concealed object or the hidden contents of a closed container.
pub(crate) fn examine_visible_items(
    game: &GameState,
    mut cursor: Option<Id<Item>>,
) -> Vec<Id<Item>> {
    let mut visible = Vec::new();
    // A damaged save or a malformed container chain must not trap hover (or
    // the ordinary examine command) in a cycle. Arena slots are stable, so a
    // compact visited table also rejects dangling indexes before dereference.
    let mut visited = vec![false; game.items.len()];
    'items: while let Some(item) = cursor {
        let Some(seen) = visited.get_mut(item.index()) else {
            break;
        };
        if std::mem::replace(seen, true) {
            break;
        }
        let record = game.items.get(item);
        let hidden = game
            .effects
            .find_by_kind(record.effects, EffectKindId::ConcealedItem.id())
            .is_some();
        if !hidden {
            visible.push(item);
        }
        let descriptor = &game
            .item_catalog
            .kind(record.item_class, record.kind)
            .variants[usize::from(record.variant)];
        let hides_contents = descriptor
            .flags
            .contains(ItemDescriptorFlags::ANCHORS_PILE_OR_STOPS_EFFECTS)
            && (hidden
                || game
                    .effects
                    .find_by_kind(record.effects, EffectKindId::ClosedContainer.id())
                    .is_some());
        let mut tail = item;
        if hides_contents {
            while let Some(next) = game.items.get(tail).next {
                let Some(seen) = visited.get_mut(next.index()) else {
                    break 'items;
                };
                if *seen {
                    break 'items;
                }
                if !game.items.get(next).flags.contains(ItemFlags::IN_PILE) {
                    break;
                }
                *seen = true;
                tail = next;
                while game.items.get(tail).flags.contains(ItemFlags::CHAINED) {
                    let Some(next) = game.items.get(tail).next else {
                        break;
                    };
                    let Some(seen) = visited.get_mut(next.index()) else {
                        break 'items;
                    };
                    if std::mem::replace(seen, true) {
                        break 'items;
                    }
                    tail = next;
                }
            }
        }
        while game.items.get(tail).flags.contains(ItemFlags::CHAINED) {
            let Some(next) = game.items.get(tail).next else {
                break;
            };
            let Some(seen) = visited.get_mut(next.index()) else {
                break 'items;
            };
            if std::mem::replace(seen, true) {
                break 'items;
            }
            tail = next;
        }
        cursor = game.items.get(tail).next;
    }
    visible
}

/// The 'x' command: examine a picked square. Needs light, a clear line
/// of sight and eyesight; a confused examiner just gazes at the pretty
/// colors. A creature there (if not hidden, or the examiner sees the
/// hidden) is described: tameness, conditions (stunned, paralyzed,
/// confused, blind, levitated, or flying), what it hunts, what its hands
/// hold, and whether its satiation has fallen below the hunger threshold.
/// The square's visible items are then listed (a closed container's
/// contents stay unlisted), and failing all else a cloud, pool,
/// rubble-floor glyph, or wall glyph is reported.
/// C: `commands.c::examine_map_cell`.
// @c-function examine_map_cell
pub fn examine_map_cell(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    let Some(position) = services.pick_map_target(game, actor) else {
        return false;
    };
    if services.noticing_roll(game, position)
        <= PERCENT_ROLL_FACES - services.effective_seeing(game, actor)
    {
        services.write_message_line("you peer into the darkness, to no avail!");
        return false;
    }
    if !CellGameServices::can_see_coordinate(services, game, actor, position) {
        services.write_message_line("you can't see that spot very well");
        return false;
    }
    if game
        .actors
        .get(actor)
        .modes
        .contains(ActorModes::CANNOT_SEE)
    {
        services.write_message_line("you are blind!");
        return false;
    }
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::CONFUSED)
    {
        services.write_message_line("you gaze at the pretty colors for a while!");
        let delay = services.random_below(EXAMINE_CONFUSION_DELAY_ROLL) as u16;
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(delay);
        return true;
    }
    game.actors.get_mut(actor).stored_moves = game.actors.get(actor).stored_moves.wrapping_add(1);

    let target = game.map.cell(position).actor.filter(|target| {
        !game
            .actors
            .get(*target)
            .state_flags
            .contains(ActorStateFlags::HIDDEN)
            || game
                .actors
                .get(actor)
                .state_flags
                .contains(ActorStateFlags::SEES_HIDDEN)
    });
    if let Some(target) = target {
        let target_snapshot = game.actors.get(target).clone();
        let mut description = String::from("you see a ");
        if target_snapshot.leader.is_some() {
            description.push_str("tame ");
        }
        description.push_str(&WorldGameServices::describe_actor(services, game, target));
        services.write_message_line(&description);
        if target_snapshot
            .state_flags
            .contains(ActorStateFlags::HUNTING)
        {
            let mut conditions = Vec::new();
            if game
                .effects
                .find_by_kind(target_snapshot.effects, EffectKindId::Stunned.id())
                .is_some()
            {
                conditions.push("stunned!");
            }
            if target_snapshot.modes.contains(ActorModes::CANNOT_SEE) {
                conditions.push("blinded!");
            }
            if game
                .effects
                .find_by_kind(target_snapshot.effects, EffectKindId::Paralyzed.id())
                .is_some()
            {
                conditions.push("paralyzed!");
            }
            if game
                .effects
                .find_by_kind(target_snapshot.effects, EffectKindId::Confusion.id())
                .is_some()
            {
                conditions.push("confused!");
            }
            if target_snapshot.modes.contains(ActorModes::LEVITATED) {
                conditions.push("levitated!");
            }
            let mut looks = if conditions.is_empty() {
                "it looks alert!".to_owned()
            } else {
                format!("it looks {} ", conditions.join(" "))
            };
            if target_snapshot.modes.contains(ActorModes::FLYING) {
                looks.push_str(" it is flying!");
            }
            services.write_message_line(&looks);
            if target_snapshot.quarry == game.hero {
                services.write_message_line("it is after you!");
            } else if let Some(quarry) = target_snapshot.quarry {
                let quarry_name = WorldGameServices::describe_actor(services, game, quarry);
                services.write_message_line(&format!("it is attacking a {quarry_name}"));
                services.blink_visible_actor(game, target);
            } else if game.hero != Some(target) {
                services.write_message_line("it is wandering");
            }
            if let Some(quarry) = target_snapshot.quarry {
                let visible = CellGameServices::actor_is_visible_from(
                    services,
                    game,
                    target_snapshot.position,
                    quarry,
                );
                services.write_message_line(if visible {
                    "it can see its target!"
                } else {
                    "it can't see its target!"
                });
            }
        } else if target_snapshot
            .state_flags
            .contains(ActorStateFlags::CASTING)
        {
            services.write_message_line("it is casting");
        } else {
            services.write_message_line("it is sleepy");
        }
        if let Some(equipment) = target_snapshot.equipment {
            if let Some(right) = equipment.right_hand() {
                let name = format_item_display_name(game, services, right);
                services.write_message_line(&format!("it has a{name} in its right hand"));
            }
            if let Some(left) = equipment
                .left_hand()
                .filter(|left| Some(*left) != equipment.right_hand())
            {
                let name = format_item_display_name(game, services, left);
                services.write_message_line(&format!("it has a{name} in its left hand"));
            }
        }
        if game
            .effects
            .find_by_kind(target_snapshot.effects, EffectKindId::FollowerDuration.id())
            .is_some_and(|hunger| game.effects.get(hunger).magnitude < HUNGER_THRESHOLD)
        {
            services.write_message_line("it is hungry");
        }
    }

    let visible_items = examine_visible_items(game, game.map.cell(position).floor_items);
    clear_screen_entries(&mut state.menu);
    for item in &visible_items {
        add_text_list_entry(&mut state.menu, game, MenuTarget::Item(*item), None);
    }
    if target.is_some() && !visible_items.is_empty() && services.is_cga_colour() {
        services.write_message_line("hit any key to see the items");
        let key = services.read_key_code();
        if key <= u16::from(u8::MAX) {
            services.echo_command_key(key as u8);
        }
    }
    if visible_items.len() > 1 {
        let _ = select_menu_list_record(
            &mut state.menu,
            game,
            services,
            "you see the following:",
            true,
        );
        return true;
    }
    if let Some(item) = visible_items.first().copied() {
        let name = format_item_display_name(game, services, item);
        services.write_message_line(&format!("you see a{name}"));
        return true;
    }
    let cell_effects = game.map.cell(position).effects;
    if game
        .effects
        .find_by_kind(cell_effects, EffectKindId::GeneratedFieldUpkeep.id())
        .is_some()
    {
        services.write_message_line("you see a cloud");
        return true;
    }
    if game
        .effects
        .find_by_kind(cell_effects, EffectKindId::MapField.id())
        .is_some()
    {
        services.write_message_line("you see a pool");
        return true;
    }
    let glyph = CellGameServices::map_cell_glyph(services, game, position).character;
    if TerrainGlyph::is_rubble_code(glyph) {
        services.write_message_line("you see the floor");
    } else if glyph == TerrainGlyph::Wall.code() {
        services.write_message_line("you see a forbidding stone wall");
    }
    true
}

/// The 'D' command: disarm a visible trap on an adjacent square (an
/// item carrying a kind-0x56 record and no hidden 0x55 marker). Twice
/// the dexterity total (tag 0x41e) must beat d100: success removes the
/// trap's grouped records; failure springs its 0x45e handlers, then its
/// 0x45f handlers if the actor still stands. Costs a double move unless
/// the trap killed the actor.
/// C: `commands.c::disarm_trap`.
// @c-function disarm_trap
pub fn disarm_trap(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.hero == Some(actor)
        && game
            .actors
            .get(actor)
            .modes
            .contains(ActorModes::ACTION_BLOCKED)
    {
        let message = services.action_blocked_message().to_owned();
        services.write_message_line(&message);
        return false;
    }
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        services.write_message_line("can't disarm traps while flying!");
        return false;
    }
    if game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::Confusion.id())
        .is_some()
    {
        services.write_message_line("too confused to disarm!");
        return false;
    }
    let Some(direction) = choose_actor_direction(game, services, actor) else {
        return false;
    };
    let Some(position) = stepped_position(game.actors.get(actor).position, direction) else {
        services.write_message_line("nothing to disarm");
        return false;
    };
    let mut candidates = Vec::new();
    let mut cursor = game.map.cell(position).floor_items;
    while let Some(item) = cursor {
        let effects = game.items.get(item).effects;
        if game
            .effects
            .find_by_kind(effects, EffectKindId::Hazard.id())
            .is_some()
            && game
                .effects
                .find_by_kind(effects, EffectKindId::ConcealedItem.id())
                .is_none()
        {
            candidates.push(item);
        }
        cursor = game.items.get(item).next;
    }
    if candidates.is_empty() {
        services.write_message_line("nothing to disarm");
        return false;
    }
    clear_screen_entries(&mut state.menu);
    for item in &candidates {
        add_text_list_entry(&mut state.menu, game, MenuTarget::Item(*item), None);
    }
    let Some(selected) =
        select_menu_list_record(&mut state.menu, game, services, "disarm what trap?", false)
            .and_then(|target| match target {
                MenuTarget::Item(item) => Some(item),
                _ => None,
            })
    else {
        services.write_message_line("disarm nothing");
        return false;
    };
    services.play_sound_effect(SoundEffect::BurstDescending);
    services.write_message_line("you attempt to disarm it!");
    let dexterity = services.total_actor_effect(
        game,
        actor,
        EffectTagId::Dexterity.id(),
        GameInt::from(game.actors.get(actor).stats.base_stats[ActorAttribute::Dexterity.index()]),
    );
    if services.random_below(PERCENT_ROLL_FACES) < dexterity * 2 {
        services.play_sound_effect(SoundEffect::PulsesRandom);
        services.write_message_line("you disarm it!");
        if let Some(hazard) = game
            .effects
            .find_by_kind(game.items.get(selected).effects, EffectKindId::Hazard.id())
        {
            let mut first = hazard;
            while let Some(previous) = game.effects.get(first).previous {
                if !game
                    .effects
                    .get(previous)
                    .flags
                    .contains(EffectFlags::CHAINED)
                {
                    break;
                }
                first = previous;
            }
            let mut run = Vec::new();
            let mut record = Some(first);
            while let Some(effect) = record {
                run.push(effect);
                if !game
                    .effects
                    .get(effect)
                    .flags
                    .contains(EffectFlags::CHAINED)
                {
                    break;
                }
                record = game.effects.get(effect).next;
            }
            for effect in run {
                detach_item_effect(state, game, selected, effect);
            }
        }
    } else {
        services.run_effect_tag(
            game,
            game.items.get(selected).effects,
            EffectTagId::MapField.id(),
            actor,
        );
        if !game
            .actors
            .get(actor)
            .state_flags
            .contains(ActorStateFlags::GONE)
        {
            services.run_effect_tag(
                game,
                game.items.get(selected).effects,
                EffectTagId::PostTrigger.id(),
                actor,
            );
        }
    }
    if !game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        let cost = services.pace_after_effects(game, actor).wrapping_mul(2);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(cost);
    }
    true
}

/// The 'j' command: jump. A confused actor jumps in a random noncentral
/// direction. Power is a third of the strength total, docked one or two
/// when a doubled dexterity check fails;
/// carried weight then bands the distance (power*20 plus 20 down to
/// minus 60, in fifths of a square) and may ground the jump entirely.
/// A 3-in-20 roll first strains the jumper with a one-point strength
/// drain. The flight itself is a movement record grouped with a packed
/// row-and-column destination record, walked by move_actor_along_line.
/// C: `commands.c::jump_actor`.
// @c-function jump_actor
pub fn jump_actor(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        services.write_message_line("you are flying and can't jump");
        return false;
    }
    if game.actors.get(actor).modes.contains(ActorModes::LEVITATED) {
        services.write_message_line("can't jump while levitated!");
        return false;
    }
    let direction = if game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::Confusion.id())
        .is_some()
    {
        loop {
            if let Some(direction) = direction_from_roll(services.random_below(9)) {
                break Some(direction);
            }
        }
    } else {
        choose_actor_direction(game, services, actor)
    };
    let Some(direction) = direction else {
        return false;
    };
    services.play_sound_effect(SoundEffect::AlternatingRise);
    if services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < JUMP_SOUND_LIMIT {
        services.write_message_line("Whoosh!!!");
    }
    if services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < JUMP_TIRING_LIMIT {
        prepend_actor_effect(
            state,
            game,
            actor,
            EffectRecord {
                kind: EffectKindId::Tired.id(),
                magnitude: -1,
                tag: EffectTagId::Strength.id(),
                ..EffectRecord::default()
            },
        );
        services.write_message_line("you are tired, better wait");
    }
    let actor_snapshot = game.actors.get(actor).clone();
    let mut power = services.total_actor_effect(
        game,
        actor,
        EffectTagId::Strength.id(),
        GameInt::from(actor_snapshot.stats.base_stats[ActorAttribute::Strength.index()]),
    ) / 3;
    let dexterity = services.total_actor_effect(
        game,
        actor,
        EffectTagId::Dexterity.id(),
        GameInt::from(actor_snapshot.stats.base_stats[ActorAttribute::Dexterity.index()]),
    );
    if services.random_below(PERCENT_ROLL_FACES) > dexterity * 2 {
        if services.random_below(PERCENT_ROLL_FACES) < JUMP_MINOR_FUMBLE_LIMIT {
            power -= 1;
        } else {
            power -= 2;
        }
    }
    let burden = services.actor_weight(game, actor);
    let displacement = if burden < JUMP_LIGHT_BURDEN_LIMIT {
        power * JUMP_DISPLACEMENT_SCALE + JUMP_DISPLACEMENT_SCALE
    } else if burden < JUMP_MEDIUM_BURDEN_LIMIT {
        power * JUMP_DISPLACEMENT_SCALE
    } else if burden < JUMP_HEAVY_BURDEN_LIMIT {
        power * JUMP_DISPLACEMENT_SCALE - JUMP_DISPLACEMENT_SCALE
    } else if burden < JUMP_VERY_HEAVY_BURDEN_LIMIT {
        power * JUMP_DISPLACEMENT_SCALE - JUMP_DISPLACEMENT_SCALE * 2
    } else if burden < JUMP_MAXIMUM_BURDEN {
        power * JUMP_DISPLACEMENT_SCALE - JUMP_DISPLACEMENT_SCALE * 3
    } else {
        0
    };
    if displacement <= 0 {
        services.write_message_line("too heavy to jump!");
        return false;
    }
    let movement = prepend_actor_effect(
        state,
        game,
        actor,
        EffectRecord {
            kind: EffectKindId::ItemFlight.id(),
            magnitude: displacement,
            flags: EffectFlags(EffectFlags::CHAINED),
            ..EffectRecord::default()
        },
    );
    let distance = displacement / JUMP_MAP_DISTANCE_DIVISOR;
    let destination_row = (i16::from(actor_snapshot.position.row)
        + direction.row_step() * distance)
        .clamp(0, MAP_LAST_ROW);
    let destination_column = (i16::from(actor_snapshot.position.column)
        + direction.column_step() * distance)
        .clamp(0, MAP_LAST_COLUMN);
    append_effect_after(
        state,
        game,
        movement,
        EffectRecord {
            kind: EffectKindId::FlightTarget.id(),
            magnitude: (destination_row << 8) | destination_column,
            ..EffectRecord::default()
        },
    );
    services.move_actor_along_line(game, actor, movement);
    services.refresh_actor_view_edges(game, actor);
    if game.actors.get(actor).position == actor_snapshot.position {
        services.write_message_line("you don't jump very far");
    } else {
        services.write_message_line("you leap some distance!");
    }
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(pace);
    true
}

/// The 'p' command: pick something up off the actor's own square.
/// Wants hands, ground contact, and a 4-in-20 fumble roll when the
/// square cannot be seen. Hidden items (kind 0x55) and the contents of
/// closed containers stay unlisted; bulk 50 or more will not lift. The
/// item's 0x3fd handlers run, it leaves its square, and it lands in a
/// free hand (a both-hands item -- category 0x800 -- wants both free)
/// or otherwise in the pack. Arrival runs the 0x3f0 handlers, plus
/// 0x3ec when it settled in a hand. Costs one move.
/// C: `commands.c::pick_up_item`.
// @c-function pick_up_item
pub fn pick_up_item(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    const MAXIMUM_PORTABLE_BULK: u8 = 50;
    if game.actors.get(actor).equipment.is_none() {
        services.write_message_line("can't pick up without hands!");
        return false;
    }
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        services.write_message_line("can't touch the ground while flying!");
        return false;
    }
    if game.actors.get(actor).modes.contains(ActorModes::LEVITATED) {
        services.write_message_line("can't touch the ground while levitated");
        return false;
    }
    let position = game.actors.get(actor).position;
    if !CellGameServices::can_see_coordinate(services, game, actor, position)
        && services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < PICKUP_HIDDEN_SEARCH_FAILURE_LIMIT
    {
        services.write_message_line("you grope around on the floor");
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(pace);
        return true;
    }
    let Some(first) = game.map.cell(position).floor_items else {
        services.write_message_line("nothing to pick up here!");
        return false;
    };
    let candidates = examine_visible_items(game, Some(first));
    let selected = if game.items.get(first).next.is_none()
        && game
            .effects
            .find_by_kind(
                game.items.get(first).effects,
                EffectKindId::ConcealedItem.id(),
            )
            .is_none()
    {
        Some(first)
    } else {
        select_item_candidates(state, game, services, &candidates, "Pick up what?")
    };
    let Some(selected) = selected else {
        services.write_message_line("nothing picked");
        return false;
    };
    if game.items.get(selected).appearance >= MAXIMUM_PORTABLE_BULK {
        services.write_message_line("It's too big!");
        return false;
    }
    let _ = services.run_item_tag_until_handled(game, selected, EffectTagId::BeforePickUp.id());
    services.play_sound_effect(SoundEffect::BurstDescending);
    detach_object_chain(game, services, selected);
    if game.items.get(selected).flags.contains(ItemFlags::IN_PILE) {
        services.write_message_line("taking item out of container");
        game.items
            .get_mut(selected)
            .flags
            .remove(ItemFlags::IN_PILE);
    }
    let item_snapshot = game.items.get(selected).clone();
    let two_handed = game
        .item_catalog
        .kind(item_snapshot.item_class, item_snapshot.kind)
        .variants[usize::from(item_snapshot.variant)]
    .categories
    .contains(ItemCategoryFlags::TWO_HANDED);
    let (right, left) = game
        .actors
        .get(actor)
        .equipment
        .as_ref()
        .map(|slots| (slots.right_hand(), slots.left_hand()))
        .unwrap_or_default();
    let mut put_in_pack = state.force_pack_selection;
    if !put_in_pack {
        if two_handed {
            if right.is_none() && left.is_none() {
                let slots = game.actors.get_mut(actor).equipment.as_mut().unwrap();
                slots.set_left_hand(Some(selected));
                slots.set_right_hand(Some(selected));
            } else {
                put_in_pack = true;
                let name = format_item_display_name(game, services, selected);
                services.write_message_line(&format!("the{name} requires two hands"));
            }
        } else if right.is_none() {
            game.actors
                .get_mut(actor)
                .equipment
                .as_mut()
                .unwrap()
                .set_right_hand(Some(selected));
        } else if left.is_none() {
            game.actors
                .get_mut(actor)
                .equipment
                .as_mut()
                .unwrap()
                .set_left_hand(Some(selected));
        } else {
            put_in_pack = true;
        }
    }
    game.items.get_mut(selected).row = position.row;
    game.items.get_mut(selected).column = position.column;
    if put_in_pack {
        CellGameServices::run_item_tag(services, game, selected, EffectTagId::EntityArrival.id());
        if !insert_inventory_chain(&mut state.pool, game, services, actor, selected) {
            let name = format_item_display_name(game, services, selected);
            services.write_message_line(&format!("you put the{name} in your pack"));
        }
    } else {
        let name = format_item_display_name(game, services, selected);
        services.write_message_line(&format!("you pick up a{name}"));
        CellGameServices::run_item_tag(services, game, selected, EffectTagId::EntityArrival.id());
        services.walk_mutating_item_effects(game, selected, EffectTagId::OnPickUp.id());
    }
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(pace);
    true
}

/// A monster's throw at its quarry, taken when the quarry is within
/// ten rows and columns. The first throwable item (its kind entry
/// carries the throwable variants pointer) is taken from the right
/// hand, the left hand, then the pack; a held item's tag-0x3eb
/// handlers may refuse to let go, wasting the turn. A stack clones one
/// off and decrements its quantity record (kind 10). The throw is
/// announced when the hero can see the thrower, and start_item_flight
/// sends the item at the quarry's square. Costs half a move plus one.
/// C: `commands.c::throw_actor_item`.
// @c-function throw_actor_item
pub fn throw_actor_item(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    let Some(quarry) = game.actors.get(actor).quarry else {
        return false;
    };
    let actor_position = game.actors.get(actor).position;
    let quarry_position = game.actors.get(quarry).position;
    if i16::from(actor_position.row).abs_diff(i16::from(quarry_position.row))
        > THROW_MAXIMUM_AXIS_DISTANCE
        || i16::from(actor_position.column).abs_diff(i16::from(quarry_position.column))
            > THROW_MAXIMUM_AXIS_DISTANCE
    {
        return false;
    }
    let Some(equipment) = game.actors.get(actor).equipment.clone() else {
        services.write_message_line("mt1");
        let name = WorldGameServices::describe_actor(services, game, actor);
        services.write_message_line(&name);
        return false;
    };
    let Some(right_hand) = equipment.right_hand() else {
        return false;
    };
    let mut item = item_has_capability(game, right_hand, ItemKindCapabilities::THROWABLE)
        .then_some(right_hand);
    if item.is_none() {
        let Some(left_hand) = equipment.left_hand() else {
            return false;
        };
        if item_has_capability(game, left_hand, ItemKindCapabilities::THROWABLE) {
            item = Some(left_hand);
        } else {
            let mut cursor = game.actors.get(actor).inventory;
            while let Some(candidate) = cursor {
                if item_has_capability(game, candidate, ItemKindCapabilities::THROWABLE) {
                    item = Some(candidate);
                    break;
                }
                cursor = game.items.get(candidate).next;
            }
        }
    }
    let Some(item) = item else {
        return false;
    };
    let fastened_hand = (equipment.right_hand() == Some(item))
        || (equipment.left_hand() == Some(item) && equipment.right_hand() != Some(item));
    if fastened_hand
        && services.run_item_tag_until_handled(game, item, EffectTagId::FastenedItem.id())
    {
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(pace);
        return true;
    }
    let quantity = game
        .effects
        .find_by_kind(game.items.get(item).effects, EffectKindId::Quantity.id());
    let projectile = if quantity.is_none_or(|quantity| game.effects.get(quantity).magnitude == 1) {
        if equipment.right_hand() != Some(item) && equipment.left_hand() != Some(item) {
            let _ = unlink_actor_node(game, services, actor, item);
        }
        if let Some(slots) = game.actors.get_mut(actor).equipment.as_mut() {
            if slots.right_hand() == Some(item) {
                slots.set_right_hand(None);
                if slots.left_hand() == Some(item) {
                    slots.set_left_hand(None);
                }
            } else if slots.left_hand() == Some(item) {
                slots.set_left_hand(None);
            }
        }
        item
    } else {
        let quantity = quantity.unwrap();
        game.effects.get_mut(quantity).magnitude -= 1;
        let projectile = clone_object_record(&mut state.pool, game, item);
        if let Some(copy_quantity) = game.effects.find_by_kind(
            game.items.get(projectile).effects,
            EffectKindId::Quantity.id(),
        ) {
            detach_item_effect(state, game, projectile, copy_quantity);
        }
        projectile
    };
    game.items.get_mut(projectile).row = actor_position.row;
    game.items.get_mut(projectile).column = actor_position.column;
    if let Some(hero) = game.hero {
        if CellGameServices::can_see_coordinate(services, game, hero, actor_position) {
            let thrower = WorldGameServices::describe_actor(services, game, actor);
            let projectile_name = format_item_display_name(game, services, projectile);
            services.write_message_line(&format!("the {thrower} throws a{projectile_name}"));
        }
    }
    services.start_item_flight(game, actor, projectile, quarry_position);
    charge_fractional_move(game, services, actor, 2);
    true
}

fn detach_actor_effect_record(
    state: &mut CommandState,
    game: &mut GameState,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) {
    let mut head = game.actors.get(actor).effects;
    game.effects.detach(&mut head, effect);
    game.actors.get_mut(actor).effects = head;
    free_record_chain(&mut state.pool, &mut game.effects, Some(effect));
}

/// Land a flying item on the actor's square. The victim rounds on the
/// thrower (and stops never-noticing); a visible hit is announced. The
/// item settles on the map and, unless flag-word 0x80 protects it, may
/// shatter (11-in-20 with a 0x41c handler present) instead of hurting.
/// Damage is the descriptor's dice under flag 0x100, else size/7+1,
/// then runs the shield, the 0x40a armour percentage and the material
/// reaction before landing on hit points. A hit interrupts the hero's
/// casting, wakes a sleeper, can kill, and a small (size under 20)
/// item breaks 3-in-10.
/// C: `commands.c::resolve_item_impact`.
// @c-function resolve_item_impact
pub fn resolve_item_impact(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
    item: Id<Item>,
) -> bool {
    if let Some(focus) = game.focus_actor {
        let focus_has_leader = game.actors.get(focus).leader.is_some();
        if (game.hero != Some(actor) && (game.hero == Some(focus) || focus_has_leader))
            || (focus_has_leader && game.actors.get(actor).leader.is_none())
        {
            game.actors.get_mut(actor).quarry = Some(focus);
            game.actors
                .get_mut(actor)
                .modes
                .remove(ActorModes::NEVER_NOTICES);
        }
    }
    services.play_sound_effect(SoundEffect::CrashRepeated);
    if let Some(hero) = game.hero {
        if CellGameServices::actor_is_visible_from(
            services,
            game,
            game.actors.get(hero).position,
            actor,
        ) {
            let item_name = format_item_display_name(game, services, item);
            if hero == actor {
                services.write_message_line(&format!("the{item_name} hits you"));
            } else {
                let actor_name = WorldGameServices::describe_actor(services, game, actor);
                services.write_message_line(&format!("the{item_name} hits the {actor_name}"));
            }
        }
    }
    let impact_position = game.actors.get(actor).position;
    let _ = place_on_map(game, services, Some(impact_position), Some(item));
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return true;
    }
    if let Some(effect) = game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::Wandering.id())
    {
        detach_actor_effect_record(state, game, actor, effect);
    }
    let item_snapshot = game.items.get(item).clone();
    let descriptor = game
        .item_catalog
        .kind(item_snapshot.item_class, item_snapshot.kind)
        .variants[usize::from(item_snapshot.variant)]
    .clone();
    let mut damage = if descriptor
        .flags
        .contains(ItemDescriptorFlags::HAS_DAMAGE_DICE)
    {
        WorldGameServices::roll_dice_total(
            services,
            descriptor.secondary_dice.base,
            descriptor.secondary_dice.count,
            descriptor.secondary_dice.faces,
        )
    } else {
        GameInt::from(item_snapshot.appearance) / IMPACT_SIZE_DIVISOR + 1
    };
    services.run_effect_tag(
        game,
        item_snapshot.effects,
        EffectTagId::ItemImpact.id(),
        actor,
    );
    let impact_protected = item_snapshot.flags.0 == ItemFlags::IMPACT_PROTECTED
        || item_snapshot.is_campaign_artifact();
    let shatters = !impact_protected
        && services.random_below(PHYSICAL_MISHAP_ROLL_FACES) < IMPACT_SHATTER_LIMIT
        && game
            .effects
            .find_by_tag(item_snapshot.effects, EffectTagId::ItemShatter.id())
            .is_some();
    if shatters {
        if let Some(hero) = game.hero {
            if CellGameServices::can_see_coordinate(services, game, hero, impact_position) {
                services.write_message_line("it shatters!!!");
            }
        }
        services.play_sound_effect(SoundEffect::HissHighRandom);
        let _ = services.run_item_tag_until_handled(game, item, EffectTagId::ItemShatter.id());
        services.remove_item_record(game, item, true);
        return true;
    }
    damage = intercept_damage_with_shield(state, game, services, actor, damage);
    let armour = services.total_actor_effect(
        game,
        actor,
        EffectTagId::ArmourOrPower.id(),
        GameInt::from(game.actors.get(actor).stats.armour_base),
    );
    damage -= damage * armour / PERCENT_ROLL_FACES;
    damage = crate::worldsys::apply_material_reaction(game, services, actor, item, damage);
    game.actors.get_mut(actor).stats.hit_points -= damage;
    let state_flags = game.actors.get(actor).state_flags;
    if !state_flags.contains(ActorStateFlags::GONE)
        && !state_flags.contains(ActorStateFlags::HUNTING)
    {
        if game.hero == Some(actor) && state_flags.contains(ActorStateFlags::CASTING) {
            services.write_message_line("the spell is interrupted");
            game.actors
                .get_mut(actor)
                .state_flags
                .set_exclusive_mode(ActorStateFlags::HUNTING);
        } else if game.hero != Some(actor) && state_flags.contains(ActorStateFlags::ASLEEP) {
            let name = WorldGameServices::describe_actor(services, game, actor);
            services.write_message_line(&format!("the {name} wakes up"));
            game.actors
                .get_mut(actor)
                .state_flags
                .set_exclusive_mode(ActorStateFlags::HUNTING);
        }
    }
    if !game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
        && game.actors.get(actor).stats.hit_points < 0
    {
        let _ = destroy_actor(&mut state.pool, game, services, actor);
    }
    if services.random_below(IMPACT_WEAR_ROLL_FACES) < IMPACT_WEAR_LIMIT
        && item_snapshot.appearance < IMPACT_FRAGILE_SIZE_LIMIT
        && !impact_protected
    {
        services.remove_item_record(game, item, true);
    }
    true
}

/// Play sound 4, place the object on the map at the position's square,
/// and run its kind-0x419 chained actions.
/// C: `commands.c::apply_mode_four_action`.
// @c-function apply_mode_four_action
pub fn apply_mode_four_action(
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    owner: Id<Item>,
    position: Id<Item>,
) -> bool {
    services.play_sound_effect(SoundEffect::HissHighRandom);
    let target = game.items.get(position).position();
    let _ = place_on_map(game, services, Some(target), Some(owner));
    let _ = services.run_item_tag_until_handled(game, owner, EffectTagId::ItemRelease.id());
    false
}

/// Give a readied, unbroken shield (slot 3; no kind-0x8e marker) a
/// chance to soften incoming damage: under twice the dexterity total
/// (tag 0x41e) it blocks (all but 1) or deflects (a random share),
/// wearing the shield's quality down by a quarter of what it stopped.
/// A worn-out shield gains the 0x8e broken marker, keeping its level
/// as the magnitude, and is left at quality 1. Returns the damage
/// that still lands.
/// C: `commands.c::intercept_damage_with_shield`.
// @c-function intercept_damage_with_shield
pub fn intercept_damage_with_shield(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
    mut amount: GameInt,
) -> GameInt {
    let shield = game
        .actors
        .get(actor)
        .equipment
        .as_ref()
        .and_then(|slots| slots.items[crate::model::EquipmentSlot::ShieldArm.index()]);
    let Some(shield) = shield else {
        return amount;
    };
    if game
        .effects
        .find_by_kind(game.items.get(shield).effects, EffectKindId::Broken.id())
        .is_some()
    {
        return amount;
    }
    let block_skill = services.total_actor_effect(
        game,
        actor,
        EffectTagId::Dexterity.id(),
        GameInt::from(game.actors.get(actor).stats.base_stats[ActorAttribute::Dexterity.index()]),
    );
    if services.random_below(PERCENT_ROLL_FACES) >= block_skill * SHIELD_BLOCK_SKILL_MULTIPLIER {
        return amount;
    }
    let prefix = if game.hero == Some(actor) {
        "your shield ".to_owned()
    } else {
        let owner = WorldGameServices::describe_actor(services, game, actor);
        format!("the {owner}'s shield ")
    };
    let campaign_artifact = game.items.get(shield).is_campaign_artifact();
    let action = if services.random_below(PERCENT_ROLL_FACES)
        < block_skill * SHIELD_BLOCK_SKILL_MULTIPLIER
    {
        let wear = amount / SHIELD_DURABILITY_DIVISOR;
        if !campaign_artifact {
            game.items.get_mut(shield).quality =
                game.items.get(shield).quality.wrapping_sub(wear as u8);
        }
        amount = 1;
        "blocks "
    } else {
        let absorbed = if amount > 0 {
            amount - services.random_below(amount)
        } else {
            0
        };
        if !campaign_artifact {
            game.items.get_mut(shield).quality = game
                .items
                .get(shield)
                .quality
                .wrapping_sub((absorbed / SHIELD_DURABILITY_DIVISOR) as u8);
        }
        amount -= absorbed;
        if amount <= 0 {
            amount = 1;
        }
        "deflects "
    };
    services.write_message_line(&format!("{prefix}{action}the blow!"));
    if !campaign_artifact && game.items.get(shield).quality == 0 {
        if game.hero == Some(actor) {
            services.write_message_line("your shield is broken!");
        }
        let level = game.items.get(shield).level;
        let broken = allocate_pool_record(&mut state.pool, game);
        *game.effects.get_mut(broken) = EffectRecord {
            kind: EffectKindId::Broken.id(),
            magnitude: level,
            ..EffectRecord::default()
        };
        let mut head = game.items.get(shield).effects;
        attach_generation_record(&mut game.effects, &mut head, broken, 0);
        game.items.get_mut(shield).effects = head;
        game.items.get_mut(shield).quality = 1;
    }
    amount
}

const NAMING_NAME_SLOT_COUNT: usize = 40;
const NAMING_NAME_MAXIMUM_BYTES: usize = 39;

fn ensure_name_slots(game: &mut GameState) {
    game.item_catalog
        .name_slots
        .resize(NAMING_NAME_SLOT_COUNT, String::new());
}

fn available_name_slot(game: &GameState) -> Option<usize> {
    game.item_catalog
        .name_slots
        .iter()
        .take(NAMING_NAME_SLOT_COUNT)
        .position(String::is_empty)
}

fn read_echoed_key(services: &mut impl CommandGameServices) -> KeyCode {
    let key = services.read_key_code();
    if key <= u16::from(u8::MAX) {
        services.echo_command_key(key as u8);
    }
    key
}

fn truncate_name(mut name: String) -> String {
    while name.len() > NAMING_NAME_MAXIMUM_BYTES {
        name.pop();
    }
    name
}

/// Name (or rename, or forget) the monster on a picked square. Names
/// live in forty 40-byte slots (item_definition_data+16944); a kind-0x95 record on
/// the monster carries its slot index. An already-named monster offers
/// (c)hange or (d)elete first.
/// C: `commands.c::action_n_name_monster`.
// @c-function action_n_name_monster
pub fn action_n_name_monster(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    ensure_name_slots(game);
    let Some(free_slot) = available_name_slot(game) else {
        services.write_message_line("you can't remember that many names");
        return false;
    };
    let Some(position) = services.pick_map_target(game, actor) else {
        services.write_message_line("aborted");
        return false;
    };
    let Some(target) = game.map.cell(position).actor else {
        services.write_message_line("no monster there!");
        return false;
    };
    let mut name_record = game
        .effects
        .find_by_kind(game.actors.get(target).effects, EffectKindId::NameSlot.id());
    if let Some(record) = name_record {
        let choice = loop {
            services.write_message_line("(c)hange name or (d)elete name, <esc> ");
            let key = read_echoed_key(services);
            if key == GameKey::Escape.code() || key == u16::from(b'c') || key == u16::from(b'd') {
                break key;
            }
        };
        if choice == GameKey::Escape.code() {
            return false;
        }
        if choice == u16::from(b'd') {
            let slot = game.effects.get(record).magnitude as usize;
            if let Some(name) = game.item_catalog.name_slots.get_mut(slot) {
                name.clear();
            }
            detach_actor_effect_record(state, game, target, record);
            return true;
        }
    }
    services.write_message_line("what name? ");
    let name = truncate_name(services.read_text_input(NAMING_NAME_SLOT_COUNT));
    if name.is_empty() {
        return false;
    }
    let slot = if let Some(record) = name_record {
        services.write_message_line("changing monster's name");
        game.effects.get(record).magnitude as usize
    } else {
        let record = allocate_pool_record(&mut state.pool, game);
        *game.effects.get_mut(record) = EffectRecord {
            kind: EffectKindId::NameSlot.id(),
            magnitude: free_slot as GameInt,
            ..EffectRecord::default()
        };
        let mut head = game.actors.get(target).effects;
        attach_generation_record(&mut game.effects, &mut head, record, 0);
        game.actors.get_mut(target).effects = head;
        name_record = Some(record);
        free_slot
    };
    let _ = name_record;
    game.item_catalog.name_slots[slot] = name;
    true
}

/// Name (or rename, or forget) an item chosen from the floor pile
/// underfoot or from the worn equipment; the same forty name slots
/// and kind-0x95 record scheme as monster naming.
/// C: `commands.c::action_n_name_item`.
// @c-function action_n_name_item
pub fn action_n_name_item(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    ensure_name_slots(game);
    let Some(free_slot) = available_name_slot(game) else {
        services.write_message_line("you can't remember that many names");
        return false;
    };
    let location = loop {
        services.write_message_line("name item on (f)loor or in your (e)quipment?");
        let key = services.read_key_code();
        if key == GameKey::Escape.code() || key == u16::from(b'e') || key == u16::from(b'f') {
            break key;
        }
    };
    if location == GameKey::Escape.code() {
        return false;
    }
    clear_screen_entries(&mut state.menu);
    if location == u16::from(b'f') {
        let position = game.actors.get(actor).position;
        let Some(mut cursor) = game.map.cell(position).floor_items else {
            services.write_message_line("no item here!");
            return false;
        };
        loop {
            add_text_list_entry(&mut state.menu, game, MenuTarget::Item(cursor), None);
            let mut tail = cursor;
            while game.items.get(tail).flags.contains(ItemFlags::CHAINED) {
                let Some(next) = game.items.get(tail).next else {
                    break;
                };
                tail = next;
            }
            let Some(next) = game.items.get(tail).next else {
                break;
            };
            cursor = next;
        }
    } else {
        draw_actor_inventory(&mut state.menu, game, actor, 0);
        if state.menu.entries.is_empty() {
            services.write_message_line("not wearing anything");
            return false;
        }
    }
    let Some(target_item) =
        select_menu_list_record(&mut state.menu, game, services, "name what? ", false).and_then(
            |target| match target {
                MenuTarget::Item(item) => Some(item),
                _ => None,
            },
        )
    else {
        if location == u16::from(b'f') {
            services.write_message_line("nothing chosen");
        }
        return false;
    };
    let name_record = game.effects.find_by_kind(
        game.items.get(target_item).effects,
        EffectKindId::NameSlot.id(),
    );
    if let Some(record) = name_record {
        let choice = loop {
            services.write_message_line("(c)hange name or (d)elete name, <esc> ");
            let key = read_echoed_key(services);
            if key == GameKey::Escape.code() || key == u16::from(b'c') || key == u16::from(b'd') {
                break key;
            }
        };
        if choice == GameKey::Escape.code() {
            return false;
        }
        if choice == u16::from(b'd') {
            let slot = game.effects.get(record).magnitude as usize;
            if let Some(name) = game.item_catalog.name_slots.get_mut(slot) {
                name.clear();
            }
            detach_item_effect(state, game, target_item, record);
            return true;
        }
    }
    services.write_message_line("what name? ");
    let name = truncate_name(services.read_text_input(NAMING_NAME_SLOT_COUNT));
    if name.is_empty() {
        return false;
    }
    let slot = if let Some(record) = name_record {
        services.write_message_line("changing item's name");
        game.effects.get(record).magnitude as usize
    } else {
        let record = allocate_pool_record(&mut state.pool, game);
        *game.effects.get_mut(record) = EffectRecord {
            kind: EffectKindId::NameSlot.id(),
            magnitude: free_slot as GameInt,
            ..EffectRecord::default()
        };
        let mut head = game.items.get(target_item).effects;
        attach_generation_record(&mut game.effects, &mut head, record, 0);
        game.items.get_mut(target_item).effects = head;
        free_slot
    };
    game.item_catalog.name_slots[slot] = name;
    true
}

/// The 'n' command: ask whether to name a (m)onster or an (i)tem, run
/// the chosen helper (nameacts.c), and charge one banked move when the
/// naming succeeded. Escape backs out for free.
/// C: `commands.c::name_target`.
// @c-function name_target
pub fn name_target(
    state: &mut CommandState,
    game: &mut GameState,
    services: &mut impl CommandGameServices,
    actor: Id<Actor>,
) -> bool {
    services.clear_message_area();
    let key = loop {
        services.write_message_line("name (m)onster, (i)tem, <esc> ");
        // Preserve the recovered double read: the first keystroke is echoed
        // and discarded, and the second chooses the target class.
        let _ = read_echoed_key(services);
        let key = read_echoed_key(services);
        if key == GameKey::Escape.code() || key == u16::from(b'i') || key == u16::from(b'm') {
            break key;
        }
    };
    if key == GameKey::Escape.code() {
        return false;
    }
    let named = if key == u16::from(b'm') {
        action_n_name_monster(state, game, services, actor)
    } else {
        action_n_name_item(state, game, services, actor)
    };
    if named {
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(1);
    }
    named
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{
        test_catalog_slice, test_item_classes, ItemCatalog, ItemKind, ItemVariant, MapGrid,
    };

    fn catalog_with_first_flags(first_flags: GameWord) -> ItemCatalog {
        ItemCatalog {
            classes: test_item_classes(vec![vec![
                ItemKind {
                    variants: test_catalog_slice(vec![ItemVariant {
                        flags: crate::model::ItemDescriptorFlags(first_flags),
                        ..ItemVariant::default()
                    }]),
                    capabilities: ItemKindCapabilities::SPELLBOOK,
                    ..ItemKind::default()
                },
                ItemKind {
                    variants: test_catalog_slice(vec![ItemVariant::default()]),
                    capabilities: ItemKindCapabilities::NONE,
                    ..ItemKind::default()
                },
            ]]),
            ..ItemCatalog::default()
        }
    }

    fn catalog() -> ItemCatalog {
        catalog_with_first_flags(0)
    }

    #[test]
    fn pack_spellbook_scan_skips_bound_followers_like_compiled_c() {
        let mut game = GameState {
            item_catalog: catalog(),
            map: MapGrid::new((MAP_LAST_ROW + 1) as usize, (MAP_LAST_COLUMN + 1) as usize),
            ..GameState::default()
        };
        let first = game.items.insert(Item {
            kind: 0,
            variant: 0,
            flags: ItemFlags(ItemFlags::CHAINED),
            ..Item::default()
        });
        let follower = game.items.insert(Item {
            kind: 1,
            previous: Some(first),
            ..Item::default()
        });
        let second = game.items.insert(Item {
            kind: 0,
            variant: 0,
            previous: Some(follower),
            ..Item::default()
        });
        game.items.get_mut(first).next = Some(follower);
        game.items.get_mut(follower).next = Some(second);
        let holder = game.actors.insert(Actor {
            inventory: Some(first),
            ..Actor::default()
        });
        let mut state = CommandState::default();
        assert_eq!(
            list_pack_spellbooks(&mut state, &game, holder),
            Some(second)
        );
        assert_eq!(
            state
                .menu
                .entries
                .iter()
                .map(|entry| entry.target)
                .collect::<Vec<_>>(),
            [MenuTarget::Item(first), MenuTarget::Item(second)]
        );
    }

    #[test]
    fn spellbook_page_scan_requires_library_tag_and_stops_with_group() {
        let mut game = GameState {
            item_catalog: catalog(),
            ..GameState::default()
        };
        let marker = game.effects.insert(EffectRecord {
            tag: EffectTagId::SpellLibrary.id(),
            ..EffectRecord::default()
        });
        let book = game.items.insert(Item {
            kind: 0,
            ..Item::default()
        });
        let page = game.items.insert(Item {
            kind: 1,
            flags: ItemFlags(ItemFlags::CHAINED),
            effects: Some(marker),
            previous: Some(book),
            ..Item::default()
        });
        let end = game.items.insert(Item {
            kind: 1,
            previous: Some(page),
            ..Item::default()
        });
        game.items.get_mut(book).next = Some(page);
        game.items.get_mut(page).next = Some(end);
        let mut state = CommandState::default();
        assert_eq!(list_spellbook_pages(&mut state, &game, book), Some(page));
        assert_eq!(state.menu.entries.len(), 1);
        assert_eq!(state.menu.entries[0].target, MenuTarget::Item(page));
    }

    #[test]
    fn closed_container_hides_piled_contents_from_examination() {
        let mut game = GameState {
            item_catalog: catalog_with_first_flags(32_768),
            ..GameState::default()
        };
        let closed = game.effects.insert(EffectRecord {
            kind: EffectKindId::ClosedContainer.id(),
            ..EffectRecord::default()
        });
        let container = game.items.insert(Item {
            kind: 0,
            effects: Some(closed),
            ..Item::default()
        });
        let contents = game.items.insert(Item {
            kind: 1,
            flags: ItemFlags(ItemFlags::IN_PILE),
            previous: Some(container),
            ..Item::default()
        });
        let outside = game.items.insert(Item {
            kind: 1,
            previous: Some(contents),
            ..Item::default()
        });
        game.items.get_mut(container).next = Some(contents);
        game.items.get_mut(contents).next = Some(outside);
        assert_eq!(
            examine_visible_items(&game, Some(container)),
            [container, outside]
        );
    }

    #[test]
    fn examination_stops_at_a_cyclic_item_chain() {
        const TEST_ITEM_KIND: u8 = 1;

        let mut game = GameState {
            item_catalog: catalog(),
            ..GameState::default()
        };
        let first = game.items.insert(Item {
            kind: TEST_ITEM_KIND,
            ..Item::default()
        });
        let second = game.items.insert(Item {
            kind: TEST_ITEM_KIND,
            previous: Some(first),
            next: Some(first),
            ..Item::default()
        });
        game.items.get_mut(first).next = Some(second);
        game.items.get_mut(first).previous = Some(second);

        assert_eq!(examine_visible_items(&game, Some(first)), [first, second]);
    }

    #[test]
    fn quality_subtraction_preserves_the_recovered_unsigned_wrap() {
        assert_eq!(1u8.wrapping_sub(4), 253);
    }

    #[test]
    fn naming_input_never_exceeds_the_original_39_data_bytes() {
        let name = truncate_name("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMN".to_owned());
        assert_eq!(name.len(), NAMING_NAME_MAXIMUM_BYTES);
        assert_eq!(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLM");
    }

    #[test]
    fn direction_input_keys_cover_cardinal_and_diagonal_arrows() {
        assert_eq!(
            direction_from_input_key(GameKey::Up.code()),
            Some(Direction::North)
        );
        assert_eq!(
            direction_from_input_key(GameKey::PageDown.code()),
            Some(Direction::SouthEast)
        );
        assert_eq!(direction_from_input_key(GameKey::Enter.code()), None);
    }

    #[test]
    fn closed_door_effect_run_has_collision_blocker_and_visible_guard() {
        let mut game = GameState::default();
        let item = game.items.insert(Item::default());
        let mut state = CommandState::default();
        let closed = prepend_item_effect(
            &mut state,
            &mut game,
            item,
            EffectRecord {
                kind: EffectKindId::ClosedContainer.id(),
                magnitude: 1,
                ..EffectRecord::default()
            },
        );

        append_closed_door_effects(&mut state, &mut game, closed);

        let collision = game.effects.get(closed).next.unwrap();
        let blocker = game.effects.get(collision).next.unwrap();
        let guard = game.effects.get(blocker).next.unwrap();
        assert!(game
            .effects
            .get(closed)
            .flags
            .contains(EffectFlags::CHAINED));
        assert_eq!(
            game.effects.get(collision).kind,
            EffectKindId::ClosedDoorCollision.id()
        );
        assert_eq!(game.effects.get(collision).tag, EffectTagId::OnOperate.id());
        assert_eq!(
            game.effects.get(collision).handler,
            DefinitionHandler::ShowClosedDoorMessage.id()
        );
        assert!(game
            .effects
            .get(collision)
            .flags
            .contains(EffectFlags::CHAINED));
        assert_eq!(
            game.effects.get(blocker).kind,
            EffectKindId::BlocksCell.id()
        );
        assert_eq!(game.effects.get(guard).kind, EffectKindId::DoorGuard.id());
        assert_eq!(game.effects.get(guard).tag, EffectTagId::FieldUpkeep.id());
        assert_eq!(
            game.effects.get(guard).magnitude,
            CLOSED_DOOR_GUARD_MAGNITUDE
        );
    }
}
