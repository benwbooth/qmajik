//! Direct translation of `recomp/source/itemcmd.c`.
//!
//! The recovered unit owns object selection, the map target cursor, food and
//! hunger effects, a small byte arena, appraisal, wandering/chase movement,
//! quaffing, and invocation. Native Rust retains those nineteen entry points
//! without C menu globals, segmented pointers, or byte-offset data access.

use crate::actorsys::{destroy_actor, ActorGameServices};
use crate::catalog_symbols::{EffectKindId, EffectTagId};
use crate::cellrm::add_object_chain_to_cell;
use crate::model::{
    action_definition_from_record_kind, Actor, ActorAttribute, ActorModes, ActorStateFlags,
    Direction, EffectFlags, EffectRecord, GameInt, GameState, GameWord, Id, Item,
    ItemCategoryFlags, ItemDescriptorFlags, ItemFlags, ItemKindCapabilities, Position, TerrainKind,
};
use crate::navall::{direction_from_delta, direction_from_roll, left_turn, right_turn};
use crate::platform::{GameKey, SoundEffect};
use crate::poolmem::{allocate_pool_record, free_record_chain, release_item_chain, PoolState};
use crate::runtime::dispatch::DefinitionHandler;
use crate::worldsys::format_item_display_name;

const OBJECT_MENU_PAGE_ENTRIES: usize = 14;

const MAP_LAST_ROW: i16 = 99;
const MAP_LAST_COLUMN: i16 = 49;
const VIEW_LAST_TOP: i16 = 76;
const VIEW_LAST_LEFT: i16 = 34;

const POOL_BLOCK_BYTES: usize = 4_096;

#[derive(Clone, Debug, Eq, PartialEq)]
/// One typed choice in an inventory/effect selection page.
pub struct ObjectMenuEntry<T> {
    /// Keyboard label assigned by the menu builder.
    pub key: u8,
    /// Item or effect identity returned when this row is chosen.
    pub target: T,
    /// Fully formatted label shown to the player.
    pub text: String,
}

#[derive(Clone, Debug, Eq, PartialEq)]
/// Host-facing key and text for a rendered object-menu row.
pub struct ObjectMenuPageEntry {
    /// Selection key displayed beside the row.
    pub key: u8,
    /// Row contents after item naming and detail formatting.
    pub text: String,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Native pointer input understood by the otherwise recovered map picker.
pub enum MapTargetPointerAction {
    /// Move the targeting cursor to the cell under the pointer.
    Hover(Position),
    /// Accept the cell under a primary click.
    Select(Position),
    /// Cancel targeting with the secondary button.
    Cancel,
}

/// Calls made by `itemcmd.c` whose implementations belong to display,
/// effects, movement, and type-system translation units.
pub trait ItemCommandGameServices: ActorGameServices {
    /// Render object menu page.
    fn render_object_menu_page(&mut self, prompt: &str, entries: &[ObjectMenuPageEntry]);
    /// Select item from menu.
    fn select_item_from_menu(
        &mut self,
        game: &mut GameState,
        prompt: &str,
        choices: &[Id<Item>],
        open_full_page_immediately: bool,
    ) -> Option<Id<Item>>;
    /// Select effect from menu.
    fn select_effect_from_menu(
        &mut self,
        game: &mut GameState,
        prompt: &str,
        choices: &[Id<EffectRecord>],
        show_details: bool,
    ) -> Option<Id<EffectRecord>>;
    /// Echo a command key in the item-selection menu.
    fn echo_menu_key(&mut self, key: u8);
    /// Report whether a targeting key is waiting without blocking.
    fn target_key_ready(&mut self) -> bool;
    /// Start a map-targeting interaction and reset native hover edge state.
    fn begin_map_target_pointer(&mut self, _game: &GameState) {}
    /// Return a changed hover cell or button action. Keyboard-only frontends
    /// inherit a no-op implementation.
    fn poll_map_target_pointer(&mut self, _game: &GameState) -> Option<MapTargetPointerAction> {
        None
    }
    /// Finish map targeting and remove any native transient overlay.
    fn end_map_target_pointer(&mut self, _game: &GameState) {}
    /// Flash the targeting cursor at its current map coordinate.
    fn flash_target_cursor(&mut self, game: &GameState, position: Position);
    /// Redraw every cell in the visible map viewport.
    fn redraw_map_viewport(&mut self, game: &mut GameState);
    /// Run item tag until handled.
    fn run_item_tag_until_handled(
        &mut self,
        game: &mut GameState,
        item: Id<Item>,
        tag: GameWord,
    ) -> bool;
    /// Blink a cursor or highlight at a visible map coordinate.
    fn blink_map_position(&mut self, game: &GameState, glyph: u8, position: Position);
    /// Remove the effect that binds an actor in place.
    fn release_bound_actor(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        record: Id<EffectRecord>,
    );
    /// Compute the total carried and equipped weight for an actor.
    fn actor_weight(&mut self, game: &GameState, actor: Id<Actor>) -> GameInt;
    /// Sum matching active and equipment effects on an actor.
    fn total_actor_effect(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        effect_or_tag: GameWord,
        base: GameInt,
    ) -> GameInt;
    /// Resolve one actor step, including blockers, combat, and cell effects.
    fn object_attempt_step(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Direction,
    ) -> bool;
    /// Dispatch invoke handler.
    fn dispatch_invoke_handler(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        effect: Id<EffectRecord>,
    );
    /// Explain why the selected item action cannot currently proceed.
    fn action_blocked_message(&self) -> &str;
}

fn menu_key(game: &GameState, index: usize) -> u8 {
    game.menu_catalog
        .label_templates
        .get(index)
        .and_then(|label| label.bytes().next())
        .unwrap_or(b'a'.wrapping_add(index as u8))
}

fn item_menu_entry(
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    index: usize,
    item: Id<Item>,
    caption: Option<&str>,
) -> ObjectMenuEntry<Id<Item>> {
    let mut text = String::new();
    if let Some(caption) = caption {
        text.push_str(caption);
        text.push(' ');
    }
    text.push_str(&format_item_display_name(game, services, item));
    ObjectMenuEntry {
        key: menu_key(game, index),
        target: item,
        text,
    }
}

/// List what the actor could apply -- the wielded items first, then
/// every pack item not buried in a pile -- and put the choice to the
/// menu ("Which one: "). A single candidate is returned without asking;
/// none at all reports "no applicable objects". The kind argument is
/// never read.
/// C: `itemcmd.c::select_applicable_object`.
// @c-function select_applicable_object
pub fn select_applicable_object(
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    actor: Id<Actor>,
    _selection_kind: GameInt,
) -> Option<Id<Item>> {
    let mut candidates = Vec::new();
    let mut recovered_single_choice = None;
    if let Some(equipment) = game.actors.get(actor).equipment.clone() {
        if let Some(item) = equipment.right_hand() {
            candidates.push(item_menu_entry(
                game,
                services,
                candidates.len(),
                item,
                Some("right hand"),
            ));
            recovered_single_choice = Some(item);
        }
        if let Some(item) = equipment.left_hand() {
            if Some(item) != equipment.items[crate::model::EquipmentSlot::ShieldArm.index()]
                && Some(item) != equipment.right_hand()
            {
                candidates.push(item_menu_entry(
                    game,
                    services,
                    candidates.len(),
                    item,
                    Some("left hand"),
                ));
                recovered_single_choice = Some(item);
            }
        }
    }

    let mut cursor = game.actors.get(actor).inventory;
    while let Some(item) = cursor {
        let snapshot = game.items.get(item).clone();
        if !snapshot.flags.contains(ItemFlags::IN_PILE) {
            candidates.push(item_menu_entry(
                game,
                services,
                candidates.len(),
                item,
                None,
            ));
        }
        // The recovered one-entry fast path retains the last visited pack
        // pointer, including a buried member. Keep that oddity intentionally.
        recovered_single_choice = Some(item);
        let mut end = item;
        while game.items.get(end).flags.contains(ItemFlags::CHAINED) {
            let Some(next) = game.items.get(end).next else {
                break;
            };
            end = next;
            recovered_single_choice = Some(end);
        }
        cursor = game.items.get(end).next;
    }

    match candidates.len() {
        0 => {
            services.write_message_line("no applicable objects");
            None
        }
        1 => recovered_single_choice,
        _ => pick_menu_object(services, "Which one: ", &candidates),
    }
}

/// Draw the collected menu entries a page at a time (entries first
/// through last, paged by fourteen with SPACE and '-'), prompt with the
/// page's first and last selection letters, and return the record whose
/// letter was pressed -- null when none matches or ESC backed out.
/// C: `itemcmd.c::pick_menu_object`.
// @c-function pick_menu_object
pub fn pick_menu_object<T: Copy>(
    services: &mut impl ItemCommandGameServices,
    prompt: &str,
    entries: &[ObjectMenuEntry<T>],
) -> Option<T> {
    if entries.is_empty() {
        return None;
    }
    let mut first = 0usize;
    let mut last = if entries.len() > OBJECT_MENU_PAGE_ENTRIES {
        OBJECT_MENU_PAGE_ENTRIES
    } else {
        entries.len() - 1
    };
    let key = loop {
        let page = entries[first..=last]
            .iter()
            .map(|entry| ObjectMenuPageEntry {
                key: entry.key,
                text: entry.text.clone(),
            })
            .collect::<Vec<_>>();
        let mut rendered_prompt = format!(
            "{prompt} [{} - {}",
            char::from(entries[first].key),
            char::from(entries[last].key)
        );
        if entries.len() > OBJECT_MENU_PAGE_ENTRIES {
            rendered_prompt.push_str(", <SPACE> next page, - previous page,");
        }
        rendered_prompt.push_str(" <ESC> ] ");
        services.render_object_menu_page(&rendered_prompt, &page);
        let key = services.read_key_code();
        if key <= u16::from(u8::MAX) {
            services.echo_menu_key(key as u8);
        }
        if key == GameKey::Escape.code() {
            return None;
        }
        if key == GameKey::Space.code() && entries.len() > OBJECT_MENU_PAGE_ENTRIES {
            if last + OBJECT_MENU_PAGE_ENTRIES < entries.len() {
                last += OBJECT_MENU_PAGE_ENTRIES;
                first += OBJECT_MENU_PAGE_ENTRIES;
            } else {
                last = entries.len() - 1;
                first = last - OBJECT_MENU_PAGE_ENTRIES;
            }
        } else if key == GameKey::Minus.code() && entries.len() > OBJECT_MENU_PAGE_ENTRIES {
            if first >= OBJECT_MENU_PAGE_ENTRIES {
                first -= OBJECT_MENU_PAGE_ENTRIES;
                last -= OBJECT_MENU_PAGE_ENTRIES;
            } else {
                first = 0;
                last = OBJECT_MENU_PAGE_ENTRIES;
            }
        } else {
            break key;
        }
    };
    entries
        .iter()
        .find(|entry| u16::from(entry.key) == key)
        .map(|entry| entry.target)
}

fn move_cursor_axis(
    coordinate: &mut i16,
    view_origin: &mut i16,
    view_span: i16,
    delta: i16,
    coordinate_maximum: i16,
    origin_maximum: i16,
) {
    let old = *coordinate;
    *coordinate = (*coordinate + delta).clamp(0, coordinate_maximum);
    if delta < 0 && old <= *view_origin {
        *view_origin = (*view_origin - 1).clamp(0, origin_maximum);
    } else if delta > 0 && old >= *view_origin + view_span - 1 {
        *view_origin = (*view_origin + 1).clamp(0, origin_maximum);
    }
}

/// Flash a '+' cursor over the map and let the player steer it with the
/// arrow and diagonal keys, scrolling the view when the cursor pushes
/// its corner; the picked square comes back through the row/column out
/// parameters. Enter, '.', or Del accepts (returns 1); ESC puts the
/// cursor back on the creature's own square and refuses (returns 0).
/// The map's row axis runs along the pixel step across, its column axis
/// along the step down.
/// C: `itemcmd.c::pick_map_target`.
// @c-function pick_map_target
pub fn pick_map_target(
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    actor: Id<Actor>,
) -> Option<Position> {
    let origin = game.actors.get(actor).position;
    let mut row = i16::from(origin.row);
    let mut column = i16::from(origin.column);
    services.write_message_line(
        "arrows/mouse to pick; Enter/left click selects; esc/right click cancels",
    );
    services.begin_map_target_pointer(game);
    let selected = loop {
        if let Some(action) = services.poll_map_target_pointer(game) {
            match action {
                MapTargetPointerAction::Hover(position) => {
                    row = i16::from(position.row);
                    column = i16::from(position.column);
                }
                MapTargetPointerAction::Select(position) => break Some(position),
                MapTargetPointerAction::Cancel => break None,
            }
        }
        let position = Position::new(row as u8, column as u8);
        let viewport = game.viewport;
        if row >= i16::from(viewport.top)
            && row < i16::from(viewport.top) + i16::from(viewport.rows)
            && column >= i16::from(viewport.left)
            && column < i16::from(viewport.left) + i16::from(viewport.columns)
        {
            services.flash_target_cursor(game, position);
        }
        if !services.target_key_ready() {
            continue;
        }
        let key = services.read_key_code();
        if matches!(
            GameKey::from_code(key),
            Some(GameKey::Enter | GameKey::Period | GameKey::Delete)
        ) {
            break Some(position);
        }
        if key == GameKey::Escape.code() {
            break None;
        }
        let saved = game.viewport;
        let mut view_top = i16::from(game.viewport.top);
        let mut view_left = i16::from(game.viewport.left);
        let rows = i16::from(game.viewport.rows);
        let columns = i16::from(game.viewport.columns);
        let (row_delta, column_delta) = match GameKey::from_code(key) {
            Some(GameKey::Home) => (-1, -1),
            Some(GameKey::Up) => (0, -1),
            Some(GameKey::PageUp) => (1, -1),
            Some(GameKey::Left) => (-1, 0),
            Some(GameKey::Right) => (1, 0),
            Some(GameKey::End) => (-1, 1),
            Some(GameKey::Down) => (0, 1),
            Some(GameKey::PageDown) => (1, 1),
            _ => (0, 0),
        };
        if row_delta != 0 {
            move_cursor_axis(
                &mut row,
                &mut view_top,
                rows,
                row_delta,
                MAP_LAST_ROW,
                VIEW_LAST_TOP,
            );
        }
        if column_delta != 0 {
            move_cursor_axis(
                &mut column,
                &mut view_left,
                columns,
                column_delta,
                MAP_LAST_COLUMN,
                VIEW_LAST_LEFT,
            );
        }
        game.viewport.top = view_top as u8;
        game.viewport.left = view_left as u8;
        if game.viewport != saved {
            services.redraw_map_viewport(game);
        }
    };
    services.end_map_target_pointer(game);
    selected
}

/// When the actor is the hero, pick the first (else second/third)
/// equipment-slot item whose fastened-item check comes back clear,
/// empty the slot, stamp the item with the hero's square, run its
/// departure action, and drop it onto the square's floor
/// chain.
/// C: `itemcmd.c::place_current_linked_target`.
// @c-function place_current_linked_target
pub fn place_current_linked_target(
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.hero != Some(actor) {
        return false;
    }
    let Some(equipment) = game.actors.get(actor).equipment.clone() else {
        return false;
    };
    let mut target = equipment.right_hand();
    if let Some(right) = target {
        if !services.run_item_tag_until_handled(game, right, EffectTagId::FastenedItem.id()) {
            let equipment = game.actors.get_mut(actor).equipment.as_mut().unwrap();
            equipment.set_right_hand(None);
            if equipment.left_hand() == Some(right) {
                equipment.set_left_hand(None);
            }
        } else {
            target = None;
        }
    }
    if target.is_none() {
        let Some(left) = game
            .actors
            .get(actor)
            .equipment
            .as_ref()
            .and_then(crate::model::EquipmentSlots::left_hand)
        else {
            return false;
        };
        if services.run_item_tag_until_handled(game, left, EffectTagId::FastenedItem.id()) {
            return false;
        }
        let is_shield = game.actors.get(actor).equipment.as_ref().unwrap().items
            [crate::model::EquipmentSlot::ShieldArm.index()]
            == Some(left);
        if is_shield {
            if services.run_item_tag_until_handled(game, left, EffectTagId::OnTakeOff.id()) {
                return false;
            }
            game.actors.get_mut(actor).equipment.as_mut().unwrap().items
                [crate::model::EquipmentSlot::ShieldArm.index()] = None;
        }
        game.actors
            .get_mut(actor)
            .equipment
            .as_mut()
            .unwrap()
            .set_left_hand(None);
        target = Some(left);
    }
    if let Some(target) = target {
        let position = game.actors.get(actor).position;
        game.items.get_mut(target).row = position.row;
        game.items.get_mut(target).column = position.column;
        let _ = services.run_item_tag_until_handled(game, target, EffectTagId::Departure.id());
        add_object_chain_to_cell(game, services, position, Some(target));
    }
    false
}

fn prepend_actor_effect(
    pool: &mut PoolState,
    game: &mut GameState,
    actor: Id<Actor>,
    record: EffectRecord,
) -> Id<EffectRecord> {
    let id = allocate_pool_record(pool, game);
    *game.effects.get_mut(id) = record;
    let mut head = game.actors.get(actor).effects;
    game.effects.get_mut(id).next = head;
    if let Some(head) = head {
        game.effects.get_mut(head).previous = Some(id);
    }
    head = Some(id);
    game.actors.get_mut(actor).effects = head;
    id
}

fn detach_actor_effect(
    pool: &mut PoolState,
    game: &mut GameState,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) {
    let mut head = game.actors.get(actor).effects;
    game.effects.detach(&mut head, effect);
    game.actors.get_mut(actor).effects = head;
    free_record_chain(pool, &mut game.effects, Some(effect));
}

/// Handler: digest a bite. The food descriptor's nutrition raises the
/// fullness of the eater's hunger record. Past 600 the eater
/// chokes -- fatal on four rolls in ten (returning 1), coughed up
/// otherwise; past 500 it is bloated, gaining the bloated marker
/// if absent and a magnitude-1 pace effect; past 400 it is merely
/// stuffed.
/// C: `itemcmd.c::feed_actor`.
// @c-function feed_actor
pub fn feed_actor(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    item: Id<Item>,
) -> bool {
    let item_snapshot = game.items.get(item).clone();
    let actor = game
        .map
        .cell(item_snapshot.position())
        .actor
        .expect("food consumption requires an actor on the item's square");
    let hunger = game
        .effects
        .find_by_kind(
            game.actors.get(actor).effects,
            EffectKindId::FollowerDuration.id(),
        )
        .expect("food consumption requires the hunger effect");
    let nutrition = game
        .item_catalog
        .kind(item_snapshot.item_class, item_snapshot.kind)
        .variants[usize::from(item_snapshot.variant)]
    .primary_dice
    .count;
    game.effects.get_mut(hunger).magnitude += nutrition;
    let is_hero = game.hero == Some(actor);
    services.write_message_line(if is_hero {
        "you are less hungry"
    } else {
        "it is less hungry"
    });
    let fullness = game.effects.get(hunger).magnitude;
    if fullness > 600 {
        services.play_sound_effect(SoundEffect::PulsesThree);
        services.write_message_line(if is_hero {
            "you choke over your food"
        } else {
            "it chokes over its food"
        });
        if services.random_below(10) < 4 {
            services.write_message_line("Who's Heimlich...?");
            let _ = destroy_actor(pool, game, services, actor);
            return true;
        }
        services.write_message_line(if is_hero {
            "you cough up the food"
        } else {
            "it coughs up the food"
        });
    } else if fullness > 500 {
        services.write_message_line(if is_hero {
            "you are bloated from self-indulgence"
        } else {
            "it is bloated"
        });
        if game
            .effects
            .find_by_kind(
                game.actors.get(actor).effects,
                EffectKindId::FollowerBond.id(),
            )
            .is_none()
        {
            prepend_actor_effect(
                pool,
                game,
                actor,
                EffectRecord {
                    kind: EffectKindId::FollowerBond.id(),
                    magnitude: 1,
                    tag: EffectTagId::PreActionPhase.id(),
                    handler: DefinitionHandler::ClearFoodAbuse.id(),
                    ..EffectRecord::default()
                },
            );
        }
        prepend_actor_effect(
            pool,
            game,
            actor,
            EffectRecord {
                kind: EffectKindId::FollowerBond.id(),
                magnitude: 1,
                tag: EffectTagId::Pace.id(),
                ..EffectRecord::default()
            },
        );
    } else if fullness > 400 {
        services.write_message_line(if is_hero {
            "you are stuffed"
        } else {
            "it is stuffed"
        });
    }
    false
}

/// Handler: once the hunger record's fullness is back inside the normal range,
/// strip every food-abuse effect, telling the hero
/// when he is the owner (the original tests the hero twice).
/// C: `itemcmd.c::clear_food_abuse`.
// @c-function clear_food_abuse
pub fn clear_food_abuse(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    owner: Id<Actor>,
) -> bool {
    let hunger = game
        .effects
        .find_by_kind(
            game.actors.get(owner).effects,
            EffectKindId::FollowerDuration.id(),
        )
        .expect("food-abuse cleanup requires the hunger effect");
    let fullness = game.effects.get(hunger).magnitude;
    if (40..=450).contains(&fullness) {
        let first = game.effects.find_by_kind(
            game.actors.get(owner).effects,
            EffectKindId::FollowerBond.id(),
        );
        if game.hero == Some(owner) && first.is_some() {
            services.write_message_line("the effects of food abuse wear off");
        }
        while let Some(effect) = game.effects.find_by_kind(
            game.actors.get(owner).effects,
            EffectKindId::FollowerBond.id(),
        ) {
            detach_actor_effect(pool, game, owner, effect);
        }
    }
    false
}

fn hero_or_tame(game: &GameState, actor: Id<Actor>) -> (bool, bool) {
    let hero = game.hero == Some(actor);
    let tame = game.hero.is_some() && game.actors.get(actor).leader == game.hero;
    (hero, tame)
}

/// Handler: hunger progression for one creature turn (the public keeps
/// its historical yellow-fungus name; every path is about starvation).
/// Positive fullness ticks down on nine rolls in twenty, else nothing
/// happens. Under 10 the creature starves: hit points drain, and death
/// destroys it (returning 1); a starving tame monster may also shed its
/// kind-0x58 bond (one roll in ten). Under 40 it is famished, then weak
/// -- gaining the kind-0x81 abuse marker if absent and a magnitude -1
/// tag-0x406 strength effect; under 60 very hungry; under 100 merely
/// hungry. A suffering tame monster's square blinks its glyph ('+' when
/// starving).
/// C: `itemcmd.c::hunger_progression_turn`.
// @c-function hunger_progression_turn
pub fn hunger_progression_turn(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    actor: Id<Actor>,
    hunger: Id<EffectRecord>,
) -> bool {
    if game.effects.get(hunger).magnitude > 0 {
        if services.random_below(20) >= 9 {
            return false;
        }
        game.effects.get_mut(hunger).magnitude -= 1;
    }
    let fullness = game.effects.get(hunger).magnitude;
    let (hero, tame) = hero_or_tame(game, actor);
    if fullness < 10 {
        game.actors.get_mut(actor).stats.hit_points -= 1;
        if game.actors.get(actor).stats.hit_points < 0 {
            if hero {
                services.write_message_line("you starve to death");
            } else if tame {
                services.write_message_line("your tame monster starves to death");
            }
            let _ = destroy_actor(pool, game, services, actor);
            return true;
        }
        if hero {
            services.write_message_line("you are starving to death");
            return false;
        }
        if !tame {
            return false;
        }
        services.write_message_line("your tame monster is starving to death");
        services.blink_map_position(game, b'+', game.actors.get(actor).position);
        if services.random_below(20) >= 2 {
            return false;
        }
        if let Some(record) = game.effects.find_by_kind(
            game.actors.get(actor).effects,
            EffectKindId::FollowerPosition.id(),
        ) {
            services.release_bound_actor(game, actor, record);
        }
    } else if fullness < 40 {
        if services.random_below(20) < 11 {
            return false;
        }
        if hero {
            services.write_message_line("you are famished");
        } else if tame {
            services.write_message_line("your tame monster is famished");
            services.blink_map_position(
                game,
                game.actors.get(actor).glyph,
                game.actors.get(actor).position,
            );
        }
        if services.random_below(20) < 16 {
            return false;
        }
        if hero {
            services.write_message_line("you are weak from hunger");
        }
        if tame {
            services.write_message_line("your tame monster is weak from hunger");
            services.blink_map_position(
                game,
                game.actors.get(actor).glyph,
                game.actors.get(actor).position,
            );
        }
        if game
            .effects
            .find_by_kind(
                game.actors.get(actor).effects,
                EffectKindId::FollowerBond.id(),
            )
            .is_none()
        {
            prepend_actor_effect(
                pool,
                game,
                actor,
                EffectRecord {
                    kind: EffectKindId::FollowerBond.id(),
                    magnitude: 1,
                    tag: EffectTagId::PreActionPhase.id(),
                    handler: DefinitionHandler::ClearFoodAbuse.id(),
                    ..EffectRecord::default()
                },
            );
        }
        prepend_actor_effect(
            pool,
            game,
            actor,
            EffectRecord {
                kind: EffectKindId::FollowerBond.id(),
                magnitude: -1,
                tag: EffectTagId::Strength.id(),
                ..EffectRecord::default()
            },
        );
    } else if fullness < 60 {
        if services.random_below(20) >= 17 {
            if hero {
                services.write_message_line("you are very hungry");
            } else if tame {
                services.write_message_line("your tame monster is very hungry");
                services.blink_map_position(
                    game,
                    game.actors.get(actor).glyph,
                    game.actors.get(actor).position,
                );
            }
        }
    } else if fullness < 100 && services.random_below(20) >= 17 {
        if hero {
            services.write_message_line("you are hungry");
        } else if tame {
            services.write_message_line("your tame monster is hungry");
            services.blink_map_position(
                game,
                game.actors.get(actor).glyph,
                game.actors.get(actor).position,
            );
        }
    }
    false
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Slice allocated from the grow-only menu text block pool.
pub struct ByteAllocation {
    /// Index of the backing allocation block.
    pub block: usize,
    /// First owned byte within the block.
    pub start: usize,
    /// Number of bytes reserved for the caller.
    pub length: usize,
}

#[derive(Clone, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Persistent state for item command operations.
pub struct ItemCommandState {
    blocks: Vec<Vec<u8>>,
    next: usize,
    remaining: usize,
}

impl ItemCommandState {
    /// Expose the packed menu page as mutable bytes for recovered text edits.
    pub fn bytes_mut(&mut self, allocation: ByteAllocation) -> &mut [u8] {
        let end = allocation.start + allocation.length;
        &mut self.blocks[allocation.block][allocation.start..end]
    }
}

/// Hand out the bytes (rounded up to even) from the current block,
/// fetching a fresh 4 KiB block from farmalloc when the remainder runs
/// short; a failed fetch reports "out of memory" as fatal text.
/// C: `itemcmd.c::allocate_from_pool`.
// @c-function allocate_from_pool
pub fn allocate_from_pool(
    state: &mut ItemCommandState,
    bytes: usize,
) -> Result<ByteAllocation, &'static str> {
    let size = bytes.checked_add(bytes & 1).ok_or("out of memory")?;
    if size > POOL_BLOCK_BYTES {
        return Err("out of memory");
    }
    if state.blocks.is_empty() || size > state.remaining {
        let mut block = Vec::new();
        block
            .try_reserve_exact(POOL_BLOCK_BYTES)
            .map_err(|_| "out of memory")?;
        block.resize(POOL_BLOCK_BYTES, 0);
        state.blocks.push(block);
        state.next = 0;
        state.remaining = POOL_BLOCK_BYTES;
    }
    let allocation = ByteAllocation {
        block: state.blocks.len() - 1,
        start: state.next,
        length: size,
    };
    state.next += size;
    state.remaining -= size;
    Ok(allocation)
}

/// Replace a native string with the complete recovered far-string source.
/// C: `itemcmd.c::strcpy` (`qmajik_far_strcpy` in the symbol map).
// @c-function qmajik_far_strcpy
pub fn qmajik_far_strcpy(destination: &mut String, source: &str) {
    destination.clear();
    destination.push_str(source);
}

/// Append a recovered far-string source to a native string.
/// C: `itemcmd.c::strcat` (`qmajik_far_strcat` in the symbol map).
// @c-function qmajik_far_strcat
pub fn qmajik_far_strcat(destination: &mut String, source: &str) {
    destination.push_str(source);
}

/// Return the byte length used by the original single-byte text routines.
/// C: `itemcmd.c::strlen` (`qmajik_far_strlen` in the symbol map).
// @c-function qmajik_far_strlen
pub fn qmajik_far_strlen(text: &str) -> usize {
    text.len()
}

/// Far string comparison: zero when equal, one otherwise.
/// C: `itemcmd.c::text_different`.
// @c-function text_different
pub fn text_different(left: &str, right: &str) -> bool {
    left != right
}

/// The W command: pick a square with the map cursor and appraise the
/// creature standing there. Nothing there, or no line of sight from the
/// shared_game_state.hero, complains; otherwise its weight is reported, then a carrying
/// capacity of ten pounds per point of strength (tag-0x406 effects over
/// the first base stat) plus fifty. Never costs a turn.
/// C: `itemcmd.c::appraise_actor`.
// @c-function appraise_actor
pub fn appraise_actor(
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    actor: Id<Actor>,
) -> bool {
    let Some(position) = pick_map_target(game, services, actor) else {
        return false;
    };
    let target = game.map.cell(position).actor;
    let visible = target.is_some_and(|target| {
        let hero = game.hero.expect("appraisal requires the hero");
        services.actor_is_visible_from(game, game.actors.get(hero).position, target)
    });
    if !visible {
        services.write_message_line("can't see a monster there!");
        return false;
    }
    let target = target.unwrap();
    let weight = services.actor_weight(game, target);
    services.write_message_line(&format!("he weighs {weight} lbs"));
    let capacity = services.total_actor_effect(
        game,
        target,
        EffectTagId::Strength.id(),
        GameInt::from(game.actors.get(target).stats.base_stats[ActorAttribute::Strength.index()]),
    ) * 10
        + 50;
    services.write_message_line(&format!("he can carry {capacity} lbs"));
    false
}

fn direction_position(position: Position, direction: Direction) -> Option<Position> {
    let row = i16::from(position.row) + direction.row_step();
    let column = i16::from(position.column) + direction.column_step();
    (0..=MAP_LAST_ROW)
        .contains(&row)
        .then_some(())
        .and_then(|()| (0..=MAP_LAST_COLUMN).contains(&column).then_some(()))
        .map(|()| Position::new(row as u8, column as u8))
}

/// Wander tick: an asleep/banked creature with no leader rolls its
/// awareness and drops the wander effect once it notices something.
/// Otherwise it keeps walking the direction stored in the effect's
/// magnitude word, re-rolling a non-5 direction when the stored one is
/// out of range, banking a move on a blocked step, and -- one time in
/// five after a successful step -- looking for an open-floor (kind 2)
/// neighbour to turn toward, or dropping the effect when it has a
/// leader or has noticed something.
/// C: `itemcmd.c::update_actor_wandering`.
// @c-function update_actor_wandering
pub fn update_actor_wandering(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    actor: Id<Actor>,
    action: Id<EffectRecord>,
) -> bool {
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::ASLEEP)
    {
        if game.actors.get(actor).leader.is_none() && services.update_actor_awareness(game, actor) {
            detach_actor_effect(pool, game, actor, action);
        }
        services.update_actor_rest(game, actor);
        return true;
    }

    let mut direction = direction_from_roll(game.effects.get(action).magnitude);
    while direction.is_none() {
        let roll = services.random_below(9);
        if roll != 5 {
            direction = direction_from_roll(roll);
        }
    }
    let direction = direction.unwrap();
    game.effects.get_mut(action).magnitude = direction as GameInt;
    let step_succeeded = services.object_attempt_step(game, actor, direction);
    if !step_succeeded {
        game.actors.get_mut(actor).stored_moves += 1;
    } else if services.random_below(100) >= 21 {
        return true;
    }

    if game.actors.get(actor).leader.is_some() {
        detach_actor_effect(pool, game, actor, action);
        return true;
    }
    if game.actors.get(actor).quarry.is_none() {
        if services.update_actor_awareness(game, actor) {
            detach_actor_effect(pool, game, actor, action);
            return true;
        }
    } else {
        detach_actor_effect(pool, game, actor, action);
        return true;
    }

    for _ in 1..10 {
        let mut roll = services.random_below(9);
        if roll == 5 {
            roll += 1;
        }
        let candidate = direction_from_roll(roll).unwrap();
        if let Some(position) = direction_position(game.actors.get(actor).position, candidate) {
            if game.map.cell(position).terrain == TerrainKind::OCCUPIED {
                game.effects.get_mut(action).magnitude = candidate as GameInt;
                return true;
            }
        }
    }
    true
}

/// Handler: one chase step toward the quarry. Already adjacent: the
/// record is spent and a turn credit banked. Otherwise (the record is
/// dropped on 34 rolls in 100 so a chase can lapse) try the direct
/// direction, then the neighbour directions in a random order, then the
/// second-order neighbours the same way; if every step is refused,
/// attach a wandering action with a random direction and run it once.
/// Always reports a turn taken.
/// C: `itemcmd.c::move_toward_linked_actor`.
// @c-function move_toward_linked_actor
pub fn move_toward_linked_actor(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    actor: Id<Actor>,
    action: Id<EffectRecord>,
) -> bool {
    let quarry = game
        .actors
        .get(actor)
        .quarry
        .expect("linked movement requires a quarry");
    let delta_row = i16::from(game.actors.get(quarry).position.row)
        - i16::from(game.actors.get(actor).position.row);
    let delta_column = i16::from(game.actors.get(quarry).position.column)
        - i16::from(game.actors.get(actor).position.column);
    if delta_row.abs() <= 1 && delta_column.abs() <= 1 {
        detach_actor_effect(pool, game, actor, action);
        game.actors.get_mut(actor).stored_moves += 1;
        return true;
    }
    if services.random_below(100) < 34 {
        detach_actor_effect(pool, game, actor, action);
    }
    let direction =
        direction_from_delta(delta_row, delta_column).expect("non-adjacent quarry has a direction");
    if services.object_attempt_step(game, actor, direction) {
        return true;
    }
    let choose_right = services.random_below(100) < 51;
    let first = if choose_right {
        right_turn(direction)
    } else {
        left_turn(direction)
    };
    let second = if choose_right {
        left_turn(direction)
    } else {
        right_turn(direction)
    };
    for candidate in [
        first,
        second,
        if choose_right {
            right_turn(first)
        } else {
            left_turn(first)
        },
        if choose_right {
            left_turn(second)
        } else {
            right_turn(second)
        },
    ] {
        if services.object_attempt_step(game, actor, candidate) {
            return true;
        }
    }
    let wandering = prepend_actor_effect(
        pool,
        game,
        actor,
        EffectRecord {
            kind: EffectKindId::Wandering.id(),
            magnitude: services.random_below(9),
            tag: EffectTagId::ActionPhase.id(),
            handler: DefinitionHandler::UpdateActorWandering.id(),
            ..EffectRecord::default()
        },
    );
    update_actor_wandering(pool, game, services, actor, wandering)
}

/// Return how many records hang on the chain. No caller survives in the
/// recovered source; the walk is kept because the original binary
/// carries it.
/// C: `itemcmd.c::count_record_chain`.
// @c-function count_record_chain
pub fn count_record_chain(game: &GameState, mut record: Option<Id<EffectRecord>>) -> usize {
    let mut count = 0;
    while let Some(current) = record {
        count += 1;
        record = game.effects.get(current).next;
    }
    count
}

fn descriptor_matches_category(game: &GameState, item: Id<Item>, category: GameWord) -> bool {
    let record = game.items.get(item);
    game.item_catalog
        .kind(record.item_class, record.kind)
        .variants[usize::from(record.variant)]
    .categories
        & category
        != 0
}

fn matching_actor_items(game: &GameState, actor: Id<Actor>, category: GameWord) -> Vec<Id<Item>> {
    let mut choices = Vec::new();
    if let Some(equipment) = game.actors.get(actor).equipment.as_ref() {
        if let Some(right) = equipment.right_hand() {
            if descriptor_matches_category(game, right, category) {
                choices.push(right);
            }
        }
        if let Some(left) = equipment.left_hand() {
            if Some(left) != equipment.items[crate::model::EquipmentSlot::ShieldArm.index()]
                && Some(left) != equipment.right_hand()
                && descriptor_matches_category(game, left, category)
            {
                choices.push(left);
            }
        }
    }
    let mut cursor = game.actors.get(actor).inventory;
    while let Some(item) = cursor {
        let snapshot = game.items.get(item);
        if !snapshot.flags.contains(ItemFlags::IN_PILE)
            && descriptor_matches_category(game, item, category)
        {
            choices.push(item);
        }
        let mut end = item;
        while game.items.get(end).flags.contains(ItemFlags::CHAINED) {
            let Some(next) = game.items.get(end).next else {
                break;
            };
            end = next;
        }
        cursor = game.items.get(end).next;
    }
    choices
}

fn unlink_inventory_chain(
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    actor: Id<Actor>,
    first: Id<Item>,
) {
    let position = game.actors.get(actor).position;
    let descriptor_stops = {
        let item = game.items.get(first);
        game.item_catalog.kind(item.item_class, item.kind).variants[usize::from(item.variant)]
            .flags
            .contains(ItemDescriptorFlags::ANCHORS_PILE_OR_STOPS_EFFECTS)
    };
    let mut last = first;
    game.items.get_mut(last).row = position.row;
    game.items.get_mut(last).column = position.column;
    let _ = services.run_item_tag_until_handled(game, first, EffectTagId::EntityArrival.id());
    if descriptor_stops {
        while let Some(next) = game.items.get(last).next {
            if !game.items.get(next).flags.contains(ItemFlags::IN_PILE) {
                break;
            }
            last = next;
            game.items.get_mut(last).row = position.row;
            game.items.get_mut(last).column = position.column;
            while game.items.get(last).flags.contains(ItemFlags::CHAINED) {
                let Some(next) = game.items.get(last).next else {
                    break;
                };
                last = next;
                game.items.get_mut(last).row = position.row;
                game.items.get_mut(last).column = position.column;
            }
        }
    } else {
        while game.items.get(last).flags.contains(ItemFlags::CHAINED) {
            let Some(next) = game.items.get(last).next else {
                break;
            };
            last = next;
            game.items.get_mut(last).row = position.row;
            game.items.get_mut(last).column = position.column;
        }
    }
    let previous = game.items.get(first).previous;
    let next = game.items.get(last).next;
    if game.actors.get(actor).inventory == Some(first) {
        game.actors.get_mut(actor).inventory = next;
    }
    if let Some(previous) = previous {
        game.items.get_mut(previous).next = next;
    }
    if let Some(next) = next {
        game.items.get_mut(next).previous = previous;
    }
    game.items.get_mut(last).next = None;
    game.items.get_mut(first).previous = None;
}

/// The q command: quaff. A shop-restricted hero is scolded; a
/// confused one cannot pour. A fountain on the
/// square offers a drink first ('y' runs the fountain's special
/// action). Otherwise the quaffable carried items (mask 0x2000) are
/// listed and the chosen potion's tag-0x41c records -- the drink's
/// effects -- are run. A potion drunk from the pack risks a fumble
/// (effect 0x41e over the second base stat, times six, against a d100:
/// a twitch drops what the hero holds) and is unlinked from the pack;
/// the record is freed when its kind-10 quantity runs out, else one
/// dose is decremented. Success costs a turn of action credit.
/// C: `itemcmd.c::quaff_item`.
// @c-function quaff_item
pub fn quaff_item(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.hero == Some(actor)
        && game
            .actors
            .get(actor)
            .modes
            .contains(ActorModes::SHOP_RESTRICTED)
    {
        let message = services.action_blocked_message().to_owned();
        services.write_message_line(&message);
        return false;
    }
    if game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::Confusion.id())
        .is_some()
    {
        services.write_message_line("too confused to quaff!");
        return false;
    }

    let position = game.actors.get(actor).position;
    let mut floor = game.map.cell(position).floor_items;
    while let Some(item) = floor {
        let snapshot = game.items.get(item);
        if game
            .item_catalog
            .kind(snapshot.item_class, snapshot.kind)
            .capabilities
            .contains(ItemKindCapabilities::FOUNTAIN)
        {
            services.write_message_line("drink from fountain? (y/n)");
            if services.read_key_code() == u16::from(b'y') {
                services.activate_special_object(game, actor);
                let pace = services.pace_after_effects(game, actor);
                game.actors.get_mut(actor).stored_moves += pace;
                return true;
            }
        }
        floor = snapshot.next;
    }

    if game.actors.get(actor).equipment.is_none() {
        services.write_message_line("You have no hands!");
        return false;
    }
    let choices = matching_actor_items(game, actor, ItemCategoryFlags::QUAFFABLE.bits());
    if choices.is_empty() {
        services.write_message_line("No applicable objects");
        return false;
    }
    let Some(item) = services.select_item_from_menu(game, "Which one: ", &choices, false) else {
        services.write_message_line("Nothing quaffed");
        return false;
    };
    let display_name = format_item_display_name(game, services, item);
    services.write_message_line(&format!("You drink the{display_name}"));
    let quantity = game
        .effects
        .find_by_kind(game.items.get(item).effects, EffectKindId::Quantity.id());
    game.items.get_mut(item).row = position.row;
    game.items.get_mut(item).column = position.column;
    let final_dose = quantity.is_none_or(|record| game.effects.get(record).magnitude == 1);
    if final_dose {
        let (right, left) = {
            let equipment = game.actors.get(actor).equipment.as_ref().unwrap();
            (equipment.right_hand(), equipment.left_hand())
        };
        if right != Some(item) && left != Some(item) {
            let dexterity = services.total_actor_effect(
                game,
                actor,
                EffectTagId::Dexterity.id(),
                GameInt::from(
                    game.actors.get(actor).stats.base_stats[ActorAttribute::Dexterity.index()],
                ),
            );
            if services.random_below(100) > dexterity * 6 {
                services.write_message_line("your hands twitch");
                let _ = place_current_linked_target(game, services, actor);
            }
            unlink_inventory_chain(game, services, actor, item);
        }
        let equipment = game.actors.get_mut(actor).equipment.as_mut().unwrap();
        if equipment.right_hand() == Some(item) {
            equipment.set_right_hand(None);
        }
        if equipment.left_hand() == Some(item) {
            equipment.set_left_hand(None);
        }
        let _ = services.run_item_tag_until_handled(game, item, EffectTagId::ItemShatter.id());
        release_item_chain(pool, game, Some(item));
    } else {
        game.effects.get_mut(quantity.unwrap()).magnitude -= 1;
        let _ = services.run_item_tag_until_handled(game, item, EffectTagId::ItemShatter.id());
    }
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves += pace;
    true
}

fn invoked_item_choices(game: &GameState, actor: Id<Actor>) -> Vec<Id<Item>> {
    let mut choices = Vec::new();
    let Some(equipment) = game.actors.get(actor).equipment.as_ref() else {
        return choices;
    };
    for mut item in equipment.items {
        while let Some(current) = item {
            if game
                .effects
                .find_by_tag(
                    game.items.get(current).effects,
                    EffectTagId::TaughtSpell.id(),
                )
                .is_some()
            {
                choices.push(current);
            }
            item = game.items.get(current).next;
        }
    }
    choices
}

/// Invoke a carried item. A watched hero is scolded (modes bit 0x4), a
/// confused one (kind-0x89 effect) refused. Every item in the sixteen
/// equipment slots carrying a tag-0x417 invocation effect is listed;
/// the chosen item's chain of them runs in order: each effect's kind
/// indexes the master variant table for the name announced and the mana
/// cost -- too little mana stops the chain, and the cost is deducted
/// after the handler runs (0 prints the inv1 diagnostic). A handler
/// that destroys the invoker (state flag 0x80) ends the turn at once.
/// Costs half the actor's minimum action value plus one.
/// C: `itemcmd.c::invoke_equipped_abilities`.
// @c-function invoke_equipped_abilities
pub fn invoke_equipped_abilities(
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.hero == Some(actor)
        && game
            .actors
            .get(actor)
            .modes
            .contains(ActorModes::SHOP_RESTRICTED)
    {
        let message = services.action_blocked_message().to_owned();
        services.write_message_line(&message);
        return false;
    }
    if game
        .effects
        .find_by_kind(game.actors.get(actor).effects, EffectKindId::Confusion.id())
        .is_some()
    {
        services.write_message_line("too confused to invoke!");
        return false;
    }
    if game.actors.get(actor).equipment.is_none() {
        return false;
    }
    let choices = invoked_item_choices(game, actor);
    if choices.is_empty() {
        services.write_message_line("nothing to invoke");
        return false;
    }
    let Some(item) = services.select_item_from_menu(game, "Invoke what? ", &choices, true) else {
        services.write_message_line("Nothing invoked");
        return false;
    };
    let mut effect = game
        .effects
        .find_by_tag(game.items.get(item).effects, EffectTagId::TaughtSpell.id());
    while let Some(current) = effect {
        let id = action_definition_from_record_kind(game.effects.get(current).kind)
            .expect("a taught-spell record stores an action definition");
        let action = game.type_catalog.required_action(id).clone();
        services.write_message_line(action.name);
        if game.actors.get(actor).stats.mana < action.mana_cost {
            services.write_message_line("not enuff mana!");
            break;
        }
        services.play_sound_effect(SoundEffect::SweepDouble);
        if game.effects.get(current).handler != 0 {
            services.dispatch_invoke_handler(game, actor, current);
        } else {
            services.write_message_line("inv1");
        }
        if game
            .actors
            .get(actor)
            .state_flags
            .contains(ActorStateFlags::GONE)
        {
            return true;
        }
        game.actors.get_mut(actor).stats.mana -= action.mana_cost;
        effect = game.effects.find_by_tag(
            game.effects.get(current).next,
            EffectTagId::TaughtSpell.id(),
        );
    }
    let pace = services.pace_after_effects(game, actor) / 2 + 1;
    game.actors.get_mut(actor).stored_moves += pace;
    true
}

fn intrinsic_ability_choices(game: &GameState, actor: Id<Actor>) -> Vec<Id<EffectRecord>> {
    let mut choices = Vec::new();
    let mut ability = game.actors.get(actor).effects;
    while let Some(current) = ability {
        if action_definition_from_record_kind(game.effects.get(current).kind).is_some() {
            choices.push(current);
        }
        let mut end = current;
        while game.effects.get(end).flags.contains(EffectFlags::CHAINED) {
            let Some(next) = game.effects.get(end).next else {
                return choices;
            };
            end = next;
        }
        ability = game.effects.get(end).next;
    }
    choices
}

/// The I command: invoke an (i)tem or an intrinsic (a)bility. A watched
/// hero is scolded (modes bit 0x4); ESC backs out; 'i' defers to
/// invoke_equipped_abilities. 'a' lists the creature's own effect records
/// whose kind carries the master-variant bit (0x8000) and runs the
/// chosen ability's handler (0 prints the inv9 diagnostic). Costs half
/// the actor's minimum action value plus one.
/// C: `itemcmd.c::invoke_item_or_ability`.
// @c-function invoke_item_or_ability
pub fn invoke_item_or_ability(
    game: &mut GameState,
    services: &mut impl ItemCommandGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.hero == Some(actor)
        && game
            .actors
            .get(actor)
            .modes
            .contains(ActorModes::SHOP_RESTRICTED)
    {
        let message = services.action_blocked_message().to_owned();
        services.write_message_line(&message);
        return false;
    }
    let key = loop {
        services.write_message_line("Invoke (i)tem or (a)bility or <ESC>? ");
        let key = services.read_key_code();
        if key == GameKey::Escape.code() || matches!(key, 97 | 105) {
            break key;
        }
    };
    if key == GameKey::Escape.code() {
        return false;
    }
    if key == u16::from(b'i') {
        return invoke_equipped_abilities(game, services, actor);
    }

    let choices = intrinsic_ability_choices(game, actor);
    if choices.is_empty() {
        services.write_message_line("nothing to invoke!");
        return false;
    }
    let Some(ability) = services.select_effect_from_menu(game, "Invoke what? ", &choices, false)
    else {
        services.write_message_line("nothing invoked");
        return false;
    };
    services.play_sound_effect(SoundEffect::SweepDouble);
    if game.effects.get(ability).handler != 0 {
        services.dispatch_invoke_handler(game, actor, ability);
    } else {
        services.write_message_line("inv9");
    }
    let pace = services.pace_after_effects(game, actor) / 2 + 1;
    game.actors.get_mut(actor).stored_moves += pace;
    true
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn byte_pool_rounds_to_even_and_starts_a_new_block() {
        let mut state = ItemCommandState::default();
        let first = allocate_from_pool(&mut state, 3).unwrap();
        let second = allocate_from_pool(&mut state, POOL_BLOCK_BYTES - 4).unwrap();
        let third = allocate_from_pool(&mut state, 2).unwrap();
        assert_eq!(
            first,
            ByteAllocation {
                block: 0,
                start: 0,
                length: 4
            }
        );
        assert_eq!(second.block, 0);
        assert_eq!(
            third,
            ByteAllocation {
                block: 1,
                start: 0,
                length: 2
            }
        );
        state.bytes_mut(first).copy_from_slice(&[1, 2, 3, 0]);
        assert_eq!(state.bytes_mut(first), [1, 2, 3, 0]);
    }

    #[test]
    fn byte_pool_rejects_an_impossible_single_allocation() {
        let mut state = ItemCommandState::default();
        assert_eq!(
            allocate_from_pool(&mut state, POOL_BLOCK_BYTES + 1),
            Err("out of memory")
        );
    }

    #[test]
    fn far_string_leaf_functions_match_c_contracts() {
        let mut text = String::from("discarded");
        qmajik_far_strcpy(&mut text, "majik");
        qmajik_far_strcat(&mut text, " game");
        assert_eq!(text, "majik game");
        assert_eq!(qmajik_far_strlen(&text), 10);
        assert!(!text_different(&text, "majik game"));
        assert!(text_different(&text, "majik games"));
    }

    #[test]
    fn record_chain_count_follows_semantic_links() {
        let mut game = GameState::default();
        let third = game.effects.insert(EffectRecord::default());
        let second = game.effects.insert(EffectRecord {
            next: Some(third),
            ..EffectRecord::default()
        });
        let first = game.effects.insert(EffectRecord {
            next: Some(second),
            ..EffectRecord::default()
        });
        assert_eq!(count_record_chain(&game, None), 0);
        assert_eq!(count_record_chain(&game, Some(first)), 3);
    }

    #[test]
    fn target_axis_scrolls_only_at_the_view_edge() {
        let mut coordinate = 5;
        let mut origin = 2;
        move_cursor_axis(
            &mut coordinate,
            &mut origin,
            10,
            1,
            MAP_LAST_ROW,
            VIEW_LAST_TOP,
        );
        assert_eq!((coordinate, origin), (6, 2));
        coordinate = 11;
        move_cursor_axis(
            &mut coordinate,
            &mut origin,
            10,
            1,
            MAP_LAST_ROW,
            VIEW_LAST_TOP,
        );
        assert_eq!((coordinate, origin), (12, 3));
        coordinate = 0;
        origin = 0;
        move_cursor_axis(
            &mut coordinate,
            &mut origin,
            10,
            -1,
            MAP_LAST_ROW,
            VIEW_LAST_TOP,
        );
        assert_eq!((coordinate, origin), (0, 0));
    }
}
