//! Direct translation of `recomp/source/menuall.c`.
//!
//! This unit owns the shared keyed menus, inventory/equipment chains, item
//! commands, and one-cell movement. The native representation uses typed
//! menu targets and arena identities instead of the recovered global union
//! buffer and pointer casts.

use crate::campaign::fastener_capacity;
use crate::catalog_symbols::{ActionId, EffectKindId, EffectTagId};
use crate::cellrm::{
    add_actor_to_cell, add_object_chain_to_cell, cell_accepts_object, cell_transmits_sight,
    detach_actor_from_cell, place_on_map,
};
use crate::itemcmd::{pick_map_target, place_current_linked_target, ItemCommandGameServices};
use crate::model::{
    action_definition_from_record_kind, Actor, ActorAttribute, ActorModes, ActorStateFlags,
    Direction, EffectRecord, EquipmentSlot, GameInt, GameState, GameWord, Id, Item,
    ItemCategoryFlags, ItemDescriptorFlags, ItemFlags, ItemKindCapabilities, Position, TerrainKind,
    WearCategory,
};
use crate::navall::direction_from_roll;
use crate::platform::{GameKey, SoundEffect};
use crate::poolmem::{
    allocate_item_record, allocate_pool_record, free_record_chain, release_item_chain, PoolState,
};
use crate::worldsys::{attach_item_effect, format_item_display_name};

const MENU_BUFFER_CAPACITY: usize = 52;
const MENU_PAGE_ENTRIES: usize = 14;
const MENU_PAGING_THRESHOLD: usize = 15;
const MENU_MAXIMUM_TEXT_WIDTH: usize = 56;
#[derive(Clone, Copy, Debug, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Typed object selected by one recovered text-menu row.
pub enum MenuTarget {
    /// Inventory, equipment, or floor item.
    Item(Id<Item>),
    /// Effect record, such as a spell bound into a page.
    Effect(Id<EffectRecord>),
    /// Creature selected by a social or targeting menu.
    Actor(Id<Actor>),
}

#[derive(Clone, Debug, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Logical menu row before pagination and screen formatting.
pub struct MenuEntry {
    /// Keyboard label assigned to this row.
    pub key: u8,
    /// Player-visible row text.
    pub caption: String,
    /// Typed gameplay record returned if the key is selected.
    pub target: MenuTarget,
}

#[derive(Clone, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Persistent state for menu operations.
pub struct MenuState {
    /// Rows accumulated for the next menu interaction.
    pub entries: Vec<MenuEntry>,
    /// Index into the recovered sequence of selectable key labels.
    pub next_label: usize,
    /// Character cells covered by the menu, retained for exact restoration.
    pub saved_screen_cells: Vec<Vec<u8>>,
}

#[derive(Clone, Debug, Eq, PartialEq)]
/// Presentation-ready row passed across the host rendering boundary.
pub struct RenderedMenuEntry {
    /// Selection key displayed at the left of the row.
    pub key: u8,
    /// Primary item, actor, or action description.
    pub caption: String,
    /// Optional quantity, price, status, or other right-hand annotation.
    pub detail: String,
}

/// Cross-unit and host operations used by `menuall.c`.
pub trait MenuGameServices: ItemCommandGameServices {
    /// Native pointer frontends can request the visible list immediately so
    /// every choice has a mouse hit box; recovered keyboard-only frontends
    /// retain the compact `?` prompt first.
    fn prefer_visible_menu_page(&self) -> bool {
        false
    }
    /// Clear menu rows.
    fn clear_menu_rows(&mut self, rows: usize);
    /// Render menu page.
    fn render_menu_page(&mut self, prompt: &str, entries: &[RenderedMenuEntry]);
    /// Restore the text rows covered by a temporary selection menu.
    fn restore_menu_rows(&mut self, game: &GameState, rows: usize, saved_cells: &[Vec<u8>]);
    /// Echo a command key in the menu input field.
    fn echo_menu_key(&mut self, key: u8);
    /// Resolve actor attack.
    fn resolve_actor_attack(
        &mut self,
        game: &mut GameState,
        attacker: Id<Actor>,
        defender: Id<Actor>,
    ) -> bool;
    /// Apply final melee damage after attack and defence resolution.
    fn melee_apply_hit_damage(
        &mut self,
        game: &mut GameState,
        attacker: Id<Actor>,
        defender: Id<Actor>,
    );
    /// Convert an actor's effective speed into a melee timing tier.
    fn attack_speed_tier(&mut self, game: &GameState, actor: Id<Actor>) -> GameWord;
    /// Let actor AI inspect and react to objects in its current cell.
    fn scan_actor_cell_objects(&mut self, game: &mut GameState, actor: Id<Actor>) -> bool;
    /// Apply terrain and fixture effects after entering a new cell.
    fn trigger_cell_transition(&mut self, game: &mut GameState, position: Position);
    /// Show wall collision message.
    fn show_wall_collision_message(&mut self, game: &GameState, actor: Id<Actor>);
    /// Describe the terrain, objects, and actors in the player's cell.
    fn inspect_current_cell(&mut self, game: &mut GameState, item: Id<Item>);
    /// Launch an item projectile along the selected direction.
    fn start_item_flight(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        item: Id<Item>,
        target: Position,
    );
    /// Refresh actor view edges.
    fn refresh_actor_view_edges(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Resolve whether an unaware actor notices a potential target.
    fn noticing_roll(&mut self, game: &GameState, position: Position) -> GameInt;
    /// Compute effective sight range after darkness and actor modifiers.
    fn effective_seeing(&mut self, game: &GameState, actor: Id<Actor>) -> GameInt;
    /// Read text input.
    fn read_text_input(&mut self, maximum_bytes: usize) -> String;
    /// Visit an item's effect chain while permitting handlers to detach nodes.
    fn walk_mutating_item_effects(&mut self, game: &mut GameState, item: Id<Item>, tag: GameWord);
    /// Check gem win condition.
    fn check_gem_win_condition(&mut self, game: &mut GameState, actor: Id<Actor>, item: Id<Item>);
    /// Show cursed item message.
    fn show_cursed_item_message(&mut self);
    /// Apply item effect to actor.
    fn apply_item_effect_to_actor(
        &mut self,
        game: &mut GameState,
        source: MenuTarget,
        actor: Id<Actor>,
    );
    /// Apply mode four action.
    fn apply_mode_four_action(&mut self, game: &mut GameState, source: MenuTarget, item: Id<Item>);
}

fn label_key(game: &GameState, index: usize) -> u8 {
    game.menu_catalog
        .label_templates
        .get(index)
        .and_then(|label| label.bytes().next())
        .unwrap_or(b'a'.wrapping_add(index as u8))
}

fn target_detail(
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    target: MenuTarget,
    show_details: bool,
) -> String {
    match target {
        MenuTarget::Item(item) => format_item_display_name(game, services, item),
        MenuTarget::Effect(effect) => {
            let record = game.effects.get(effect);
            if let Some(action_id) = action_definition_from_record_kind(record.kind) {
                let action = game.type_catalog.required_action(action_id);
                if show_details {
                    format!("{} ({})", action.name, action.mana_cost)
                } else {
                    action.name.to_owned()
                }
            } else {
                String::new()
            }
        }
        MenuTarget::Actor(actor) => game.actors.get(actor).name.clone(),
    }
}

/// Empty the menu-slot table: blank each filled entry's text, drop its
/// record, and reset both counters (the next-label counter at menu_display_data+3778
/// and the filled-slot count at +3780).
/// C: `menuall.c::clear_screen_entries`.
// @c-function clear_screen_entries
pub fn clear_screen_entries(state: &mut MenuState) {
    state.entries.clear();
    state.next_label = 0;
}

/// Append one menu entry: take the next label template, add a colon, the
/// optional suffix (a slot caption) and another colon, and remember the
/// record the entry stands for. Entries past slot 51 are dropped.
/// C: `menuall.c::add_text_list_entry`.
// @c-function add_text_list_entry
pub fn add_text_list_entry(
    state: &mut MenuState,
    game: &GameState,
    target: MenuTarget,
    suffix: Option<&str>,
) {
    if state.entries.len() >= MENU_BUFFER_CAPACITY {
        return;
    }
    let key = label_key(game, state.next_label);
    state.next_label += 1;
    let caption = suffix
        .map(|suffix| format!("{}:{suffix}:", char::from(key)))
        .unwrap_or_else(|| format!("{}:", char::from(key)));
    state.entries.push(MenuEntry {
        key,
        caption,
        target,
    });
}

/// Blank the screen rows a menu page will use: video class 2 resets the
/// mode and redraws the border; otherwise the wipe image blanks each of
/// the 24 cells across every requested row.
/// C: `menuall.c::clear_screen_rows`.
// @c-function clear_screen_rows
pub fn clear_screen_rows(services: &mut impl MenuGameServices, rows: usize) {
    services.clear_menu_rows(rows);
}

/// Copy the glyphs a menu page will cover into the save buffer at
/// menu_display_data+3782, one word a square, for redraw_screen_rows to restore.
/// Map rows run across the screen, so the inner loop walks the 24 view
/// rows and `width` counts the covered view columns; squares past the
/// map's edge save as blanks. Video class 2 rebuilds its view instead
/// and skips the copy.
/// C: `menuall.c::copy_visible_terrain`.
// @c-function copy_visible_terrain
pub fn copy_visible_terrain(state: &mut MenuState, game: &GameState, width: usize) {
    state.saved_screen_cells = vec![vec![b' '; width]; 24];
    for screen_row in 0..24usize {
        for screen_column in 0..width {
            let row = usize::from(game.viewport.top) + screen_row;
            let column = usize::from(game.viewport.left) + screen_column;
            if row <= 99 && column <= 49 {
                state.saved_screen_cells[screen_row][screen_column] = game
                    .map
                    .cell(Position::new(row as u8, column as u8))
                    .screen
                    .glyph;
            }
        }
    }
}

/// Restore the map squares a menu page covered. Video class 2 rebuilds
/// the whole view instead (handing refresh_creature_panel the hero pointer
/// packed as a long); otherwise each saved cell -- glyph in the low
/// byte, colour in the high -- is wiped and redrawn from the copy that
/// viewport.c parked at menu_display_data+3782. Map rows run across the screen, so
/// the outer loop steps screen rows and the inner one the 24 columns.
/// C: `menuall.c::redraw_screen_rows`.
// @c-function redraw_screen_rows
pub fn redraw_screen_rows(
    state: &MenuState,
    game: &GameState,
    services: &mut impl MenuGameServices,
    rows: usize,
) {
    services.restore_menu_rows(game, rows, &state.saved_screen_cells);
}

/// Show the "[a - x]" prompt for the current menu list and read the pick.
/// '?' opens the full page view (fourteen entries a page, SPACE and '-'
/// turn pages, entries clipped to fifty-six characters); the key echoes
/// through the one-character buffer at DGROUP+0x60. Answers the record
/// whose entry key matches, or null.
/// C: `menuall.c::select_menu_list_record`.
// @c-function select_menu_list_record
pub fn select_menu_list_record(
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    prompt: &str,
    open_full_page_immediately: bool,
) -> Option<MenuTarget> {
    if state.entries.is_empty() {
        return None;
    }
    let mut full_page_opened = false;
    let mut key = if open_full_page_immediately || services.prefer_visible_menu_page() {
        GameKey::QuestionMark.code()
    } else {
        services.write_message_line(&format!(
            "{prompt} [{} - {} ? esc] ",
            char::from(state.entries[0].key),
            char::from(state.entries[state.entries.len() - 1].key)
        ));
        let key = services.read_key_code();
        if key <= u16::from(u8::MAX) {
            MenuGameServices::echo_menu_key(services, key as u8);
        }
        key
    };
    let mut first = 0usize;
    let mut last = state.entries.len().saturating_sub(1).min(MENU_PAGE_ENTRIES);
    let page_rows = if state.entries.len() > MENU_PAGING_THRESHOLD {
        16
    } else {
        state.entries.len() + 1
    };
    copy_visible_terrain(state, game, page_rows);
    while key == GameKey::QuestionMark.code() {
        clear_screen_rows(services, page_rows);
        full_page_opened = true;
        let mut rendered = Vec::new();
        for entry in &state.entries[first..=last] {
            let detail = target_detail(game, services, entry.target, false);
            let allowed = MENU_MAXIMUM_TEXT_WIDTH.saturating_sub(entry.caption.len());
            rendered.push(RenderedMenuEntry {
                key: entry.key,
                caption: entry.caption.clone(),
                detail: detail.chars().take(allowed).collect(),
            });
        }
        let mut page_prompt = format!(
            "{prompt}[{} - {}",
            char::from(state.entries[first].key),
            char::from(state.entries[last].key)
        );
        if state.entries.len() > MENU_PAGING_THRESHOLD {
            page_prompt.push_str(", <SPACE> next pg, - prev pg,");
        }
        page_prompt.push_str(" <ESC>]");
        services.render_menu_page(&page_prompt, &rendered);
        key = services.read_key_code();
        if key <= u16::from(u8::MAX) {
            MenuGameServices::echo_menu_key(services, key as u8);
        }
        if key == GameKey::Escape.code() {
            break;
        }
        if key == GameKey::Space.code() && state.entries.len() > MENU_PAGING_THRESHOLD {
            if last + MENU_PAGE_ENTRIES < state.entries.len() {
                last += MENU_PAGE_ENTRIES;
                first += MENU_PAGE_ENTRIES;
            } else {
                last = state.entries.len() - 1;
                first = last - MENU_PAGE_ENTRIES;
            }
            key = GameKey::QuestionMark.code();
        } else if key == GameKey::Minus.code() && state.entries.len() > MENU_PAGING_THRESHOLD {
            if first >= MENU_PAGE_ENTRIES {
                first -= MENU_PAGE_ENTRIES;
                last -= MENU_PAGE_ENTRIES;
            } else {
                first = 0;
                last = MENU_PAGE_ENTRIES;
            }
            key = GameKey::QuestionMark.code();
        }
    }
    let selected = state
        .entries
        .iter()
        .find(|entry| u16::from(entry.key) == key)
        .map(|entry| entry.target);
    if full_page_opened {
        redraw_screen_rows(state, game, services, page_rows);
    }
    selected
}

/// Show the "[a - x ? esc]" prompt for the current selection list and
/// read the pick; '?' draws the full page. Entries whose record kind has
/// the top bit set also print the master-variant name, with its detail
/// number when show_details asks ("%s (%d)"). Answers the picked entry's
/// record, or null.
/// C: `menuall.c::select_ability_from_menu`.
// @c-function select_ability_from_menu
pub fn select_ability_from_menu(
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    prompt: &str,
    show_details: bool,
) -> Option<Id<EffectRecord>> {
    if state.entries.is_empty() {
        return None;
    }
    services.write_message_line(&format!(
        "{prompt}[{} - {} ? <ESC>]",
        char::from(state.entries[0].key),
        char::from(state.entries[state.entries.len() - 1].key)
    ));
    let mut key = if services.prefer_visible_menu_page() {
        GameKey::QuestionMark.code()
    } else {
        services.read_key_code()
    };
    let page_rows = if state.entries.len() > 15 {
        16
    } else {
        state.entries.len() + 1
    };
    let mut displayed = false;
    while key == GameKey::QuestionMark.code() {
        copy_visible_terrain(state, game, page_rows);
        clear_screen_rows(services, page_rows);
        displayed = true;
        let rendered = state
            .entries
            .clone()
            .into_iter()
            .map(|entry| RenderedMenuEntry {
                key: entry.key,
                caption: entry.caption,
                detail: target_detail(game, services, entry.target, show_details),
            })
            .collect::<Vec<_>>();
        services.render_menu_page(prompt, &rendered);
        key = services.read_key_code();
    }
    let selected = state
        .entries
        .iter()
        .find(|entry| u16::from(entry.key) == key)
        .and_then(|entry| match entry.target {
            MenuTarget::Effect(effect) => Some(effect),
            _ => None,
        });
    if displayed {
        redraw_screen_rows(state, game, services, page_rows);
    }
    selected
}

fn item_effect(game: &GameState, item: Id<Item>, kind: GameWord) -> Option<Id<EffectRecord>> {
    game.effects
        .find_by_kind(game.items.get(item).effects, kind)
}

fn item_descriptor(game: &GameState, item: Id<Item>) -> &crate::model::ItemVariant {
    let record = game.items.get(item);
    &game
        .item_catalog
        .kind(record.item_class, record.kind)
        .variants[usize::from(record.variant)]
}

fn detach_item_effect(
    pool: &mut PoolState,
    game: &mut GameState,
    item: Id<Item>,
    effect: Id<EffectRecord>,
) {
    let mut head = game.items.get(item).effects;
    game.effects.detach(&mut head, effect);
    game.items.get_mut(item).effects = head;
    free_record_chain(pool, &mut game.effects, Some(effect));
}

/// Unlink a record from its list, recycle everything hanging beneath it,
/// then release the record itself to the pool.
/// C: `menuall.c::unlink_and_recycle_record`.
// @c-function unlink_and_recycle_record
pub fn unlink_and_recycle_record(pool: &mut PoolState, game: &mut GameState, record: Id<Item>) {
    let previous = game.items.get(record).previous;
    let next = game.items.get(record).next;
    if let Some(previous) = previous {
        game.items.get_mut(previous).next = next;
    }
    if let Some(next) = next {
        game.items.get_mut(next).previous = previous;
    }
    release_item_chain(pool, game, Some(record));
}

/// Unlink a record from the doubly linked list whose head sits at
/// DGROUP+0x13f, moving the head down when the record was first.
/// C: `menuall.c::unlink_headed_node`.
// @c-function unlink_headed_node
pub fn unlink_headed_node(game: &mut GameState, actor: Id<Actor>) {
    let previous = game.actors.get(actor).previous;
    let next = game.actors.get(actor).next;
    if let Some(previous) = previous {
        game.actors.get_mut(previous).next = next;
    }
    if game.creature_head == Some(actor) {
        game.creature_head = next;
    }
    if let Some(next) = next {
        game.actors.get_mut(next).previous = previous;
    }
    game.actors.get_mut(actor).previous = None;
    game.actors.get_mut(actor).next = None;
}

/// Unlink an item together with its whole fastened run (the flag-0x1
/// chain) from the list it sits in; the run itself stays connected.
/// C: `menuall.c::unlink_fastened_item_run`.
// @c-function unlink_fastened_item_run
pub fn unlink_fastened_item_run(game: &mut GameState, first_item: Id<Item>) {
    let mut last_item = first_item;
    while game.items.get(last_item).flags.contains(ItemFlags::CHAINED) {
        let Some(next) = game.items.get(last_item).next else {
            break;
        };
        last_item = next;
    }
    let previous = game.items.get(first_item).previous;
    let next = game.items.get(last_item).next;
    if let Some(previous) = previous {
        game.items.get_mut(previous).next = next;
    }
    if let Some(next) = next {
        game.items.get_mut(next).previous = previous;
    }
    game.items.get_mut(first_item).previous = None;
    game.items.get_mut(last_item).next = None;
}

/// Unlink a record from its doubly linked list and clear both links.
/// C: `menuall.c::unlink_node`.
// @c-function unlink_node
pub fn unlink_node(game: &mut GameState, record: MenuTarget) {
    match record {
        MenuTarget::Item(item) => {
            let previous = game.items.get(item).previous;
            let next = game.items.get(item).next;
            if let Some(previous) = previous {
                game.items.get_mut(previous).next = next;
            }
            if let Some(next) = next {
                game.items.get_mut(next).previous = previous;
            }
            game.items.get_mut(item).previous = None;
            game.items.get_mut(item).next = None;
        }
        MenuTarget::Effect(effect) => {
            let previous = game.effects.get(effect).previous;
            let next = game.effects.get(effect).next;
            if let Some(previous) = previous {
                game.effects.get_mut(previous).next = next;
            }
            if let Some(next) = next {
                game.effects.get_mut(next).previous = previous;
            }
            game.effects.get_mut(effect).previous = None;
            game.effects.get_mut(effect).next = None;
        }
        MenuTarget::Actor(actor) => unlink_headed_node(game, actor),
    }
}

/// Unlink an item (and the pile chained under it) from a creature's
/// pack: stamp each lifted record with the creature's square, run the
/// item's kind-0x3f0 chained action, and follow the pile by the low
/// chain bit -- or by the 0x10 in-pile bit when the item's descriptor
/// sets flag 0x8000.
/// C: `menuall.c::unlink_actor_node`.
// @c-function unlink_actor_node
pub fn unlink_actor_node(
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    owner: Id<Actor>,
    node: Id<Item>,
) -> bool {
    let mut cursor = game.actors.get(owner).inventory;
    while cursor.is_some() && cursor != Some(node) {
        cursor = game.items.get(cursor.unwrap()).next;
    }
    if cursor != Some(node) {
        return true;
    }
    let position = game.actors.get(owner).position;
    game.items.get_mut(node).row = position.row;
    game.items.get_mut(node).column = position.column;
    let _ = services.run_item_tag_until_handled(game, node, EffectTagId::EntityArrival.id());
    let descriptor_stops = item_descriptor(game, node)
        .flags
        .contains(ItemDescriptorFlags::ANCHORS_PILE_OR_STOPS_EFFECTS);
    let mut last = node;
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
    let previous = game.items.get(node).previous;
    let next = game.items.get(last).next;
    if game.actors.get(owner).inventory == Some(node) {
        game.actors.get_mut(owner).inventory = next;
    }
    if let Some(previous) = previous {
        game.items.get_mut(previous).next = next;
    }
    if let Some(next) = next {
        game.items.get_mut(next).previous = previous;
    }
    game.items.get_mut(last).next = None;
    game.items.get_mut(node).previous = None;
    false
}

/// Decide whether two items may NOT stack: 1 when they differ, 0 when
/// they match. They must agree on appearance, class, variant, flag word,
/// and kind, and every effect of the first (kind-10 quantities aside)
/// must find a same-kind effect on the second agreeing in handler,
/// flags, tag, and strength -- an enchantment (kind 4) must match its
/// magnitude too. invadd.c calls this through inventory_items_match.
/// C: `menuall.c::items_do_not_stack`.
// @c-function items_do_not_stack
pub fn items_do_not_stack(game: &GameState, candidate: Id<Item>, existing: Id<Item>) -> bool {
    let candidate_item = game.items.get(candidate);
    let existing_item = game.items.get(existing);
    if candidate_item.appearance != existing_item.appearance
        || candidate_item.item_class != existing_item.item_class
        || candidate_item.variant != existing_item.variant
        || candidate_item.flags != existing_item.flags
        || candidate_item.kind != existing_item.kind
    {
        return true;
    }
    let mut effect = candidate_item.effects;
    while let Some(current) = effect {
        let candidate_effect = game.effects.get(current);
        if candidate_effect.kind != EffectKindId::Quantity.id() {
            let Some(matching) = game
                .effects
                .find_by_kind(existing_item.effects, candidate_effect.kind)
            else {
                return true;
            };
            let matching = game.effects.get(matching);
            if candidate_effect.handler != matching.handler
                || candidate_effect.flags != matching.flags
                || candidate_effect.tag != matching.tag
                || candidate_effect.strength != matching.strength
                || (candidate_effect.kind == EffectKindId::Enchantment.id()
                    && candidate_effect.magnitude != matching.magnitude)
            {
                return true;
            }
        }
        effect = candidate_effect.next;
    }
    false
}

/// Deep-copy an item and its effect chain while leaving ownership links detached.
/// C: `menuall.c::clone_object_record`.
// @c-function clone_object_record
pub fn clone_object_record(
    pool: &mut PoolState,
    game: &mut GameState,
    source: Id<Item>,
) -> Id<Item> {
    let mut copy_record = game.items.get(source).clone();
    copy_record.next = None;
    copy_record.previous = None;
    copy_record.effects = None;
    let copy = allocate_item_record(pool, game);
    *game.items.get_mut(copy) = copy_record;
    let mut source_detail = game.items.get(source).effects;
    while let Some(detail) = source_detail {
        let snapshot = game.effects.get(detail).clone();
        source_detail = snapshot.next;
        let copy_detail = allocate_pool_record(pool, game);
        *game.effects.get_mut(copy_detail) = EffectRecord {
            next: game.items.get(copy).effects,
            previous: None,
            ..snapshot
        };
        if let Some(old_head) = game.items.get(copy).effects {
            game.effects.get_mut(old_head).previous = Some(copy_detail);
        }
        game.items.get_mut(copy).effects = Some(copy_detail);
    }
    copy
}

/// Sum the carried weight of every logical inventory group owned by an actor.
/// C: `menuall.c::actor_weight`.
// @c-function actor_weight
pub fn actor_weight(
    game: &GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
) -> GameInt {
    let mut total = services.total_actor_effect(game, actor, EffectTagId::TouchSecondary.id(), 0);
    if let Some(equipment) = game.actors.get(actor).equipment.as_ref() {
        for (index, mut item) in equipment.items.into_iter().enumerate() {
            while let Some(current) = item {
                if index == crate::model::EquipmentSlot::LeftHand.index()
                    && equipment.right_hand() == Some(current)
                {
                    break;
                }
                if index == crate::model::EquipmentSlot::ShieldArm.index()
                    && equipment.left_hand() == Some(current)
                {
                    break;
                }
                let mut value = GameInt::from(game.items.get(current).grade);
                if let Some(quantity) = item_effect(game, current, EffectKindId::Quantity.id()) {
                    value *= game.effects.get(quantity).magnitude;
                }
                total += value;
                item = game.items.get(current).next;
            }
        }
    }
    let mut item = game.actors.get(actor).inventory;
    while let Some(current) = item {
        let mut value = GameInt::from(game.items.get(current).grade);
        if let Some(quantity) = item_effect(game, current, EffectKindId::Quantity.id()) {
            value *= game.effects.get(quantity).magnitude;
        }
        total += value;
        item = game.items.get(current).next;
    }
    total
}

/// Deliver a record's effect at the square its magnitude word names:
/// a creature standing there takes the impact; failing that, whatever
/// lies on the floor list gets the mode-four action.
/// C: `menuall.c::apply_record_at_encoded_position`.
// @c-function apply_record_at_encoded_position
pub fn apply_record_at_encoded_position(
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    record: MenuTarget,
    target_effect: Id<EffectRecord>,
) {
    let encoded = game.effects.get(target_effect).magnitude as u16;
    let position = Position::new((encoded & 255) as u8, (encoded >> 8) as u8);
    if let Some(actor) = game.map.cell(position).actor {
        services.apply_item_effect_to_actor(game, record, actor);
    } else if let Some(item) = game.map.cell(position).floor_items {
        services.apply_mode_four_action(game, record, item);
    }
}

/// Choose the square a record's action aims at: the hero -- or a steered
/// creature in state 0x4 -- picks interactively; a creature with a quarry
/// aims at the quarry's square; anything else aims at its own. Answers
/// what pick_map_target answers, 1 for a quarry, 0 for the fallback.
/// C: `menuall.c::resolve_record_position`.
// @c-function resolve_record_position
pub fn resolve_record_position(
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
) -> (bool, Position) {
    let record = game.actors.get(actor).clone();
    if game.hero == Some(actor)
        || (record.leader.is_some() && record.state_flags.contains(ActorStateFlags::CASTING))
    {
        return pick_map_target(game, services, actor)
            .map(|position| (true, position))
            .unwrap_or((false, record.position));
    }
    if let Some(quarry) = record.quarry {
        return (true, game.actors.get(quarry).position);
    }
    (false, record.position)
}

fn item_matches_filters(
    game: &GameState,
    item: Id<Item>,
    category_mask: GameWord,
    flag_mask: GameWord,
) -> (bool, bool) {
    let descriptor = item_descriptor(game, item);
    let category_match = category_mask == 0 || descriptor.categories & category_mask != 0;
    let flag_match = flag_mask != 0 && descriptor.flags & flag_mask != 0;
    (category_match, flag_match)
}

/// Run a tag on every carried item whose class and kind match the source.
/// C: `menuall.c::notify_matching_items`.
// @c-function notify_matching_items
pub fn notify_matching_items(
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    owner: Id<Actor>,
    category_mask: GameWord,
    flag_mask: GameWord,
) -> Option<Id<Item>> {
    clear_screen_entries(state);
    if let Some(equipment) = game.actors.get(owner).equipment.clone() {
        if let Some(right) = equipment.right_hand() {
            let (category_match, flag_match) =
                item_matches_filters(game, right, category_mask, flag_mask);
            if category_match {
                add_text_list_entry(state, game, MenuTarget::Item(right), Some("right hand"));
            }
            if flag_match {
                add_text_list_entry(state, game, MenuTarget::Item(right), Some("right hand"));
            }
        }
        if let Some(left) = equipment.left_hand() {
            let eligible_hand = Some(left)
                != equipment.items[crate::model::EquipmentSlot::ShieldArm.index()]
                && Some(left) != equipment.right_hand();
            let (category_match, flag_match) =
                item_matches_filters(game, left, category_mask, flag_mask);
            if eligible_hand && category_match {
                add_text_list_entry(state, game, MenuTarget::Item(left), Some("left hand"));
            }
            if eligible_hand && flag_match {
                add_text_list_entry(state, game, MenuTarget::Item(left), Some("left hand"));
            }
        }
    }
    let mut current = game.actors.get(owner).inventory;
    while let Some(item) = current {
        let (category_match, flag_match) =
            item_matches_filters(game, item, category_mask, flag_mask);
        if !game.items.get(item).flags.contains(ItemFlags::IN_PILE) {
            if category_match {
                add_text_list_entry(state, game, MenuTarget::Item(item), None);
            }
            if flag_match {
                add_text_list_entry(state, game, MenuTarget::Item(item), None);
            }
        }
        let mut end = item;
        while game.items.get(end).flags.contains(ItemFlags::CHAINED) {
            let Some(next) = game.items.get(end).next else {
                break;
            };
            end = next;
        }
        current = game.items.get(end).next;
    }
    if state.entries.is_empty() {
        services.write_message_line("No applicable objects");
        return None;
    }
    select_menu_list_record(state, game, services, "Which one: ", false).and_then(|target| {
        if let MenuTarget::Item(item) = target {
            Some(item)
        } else {
            None
        }
    })
}

/// Choose a distinct held item whose catalog capabilities match a category.
/// C: `menuall.c::select_held_item_by_category`.
// @c-function select_held_item_by_category
pub fn select_held_item_by_category(
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
    category_mask: GameWord,
) -> Option<Id<Item>> {
    clear_screen_entries(state);
    let equipment = game.actors.get(actor).equipment.clone()?;
    if let Some(right) = equipment.right_hand() {
        let matches =
            category_mask == 0 || item_descriptor(game, right).categories & category_mask != 0;
        if matches {
            if equipment.left_hand().is_none() || equipment.left_hand() == Some(right) {
                return Some(right);
            }
            add_text_list_entry(state, game, MenuTarget::Item(right), None);
        }
    }
    if let Some(left) = equipment.left_hand() {
        let matches =
            category_mask == 0 || item_descriptor(game, left).categories & category_mask != 0;
        if matches {
            if equipment.right_hand().is_none() || equipment.right_hand() == Some(left) {
                return Some(left);
            }
            add_text_list_entry(state, game, MenuTarget::Item(left), None);
        }
    }
    select_menu_list_record(state, game, services, "In hand: ", true).and_then(|target| {
        if let MenuTarget::Item(item) = target {
            Some(item)
        } else {
            None
        }
    })
}

/// List the pack under an "In pack" prompt and let the player pick one.
/// With a non-zero filter only items whose descriptor categories overlap
/// it are shown; buried items (flag 0x10) stay hidden and each fastened
/// run (flag 0x1 chains) counts as one entry.
/// C: `menuall.c::select_filtered_pack_item`.
// @c-function select_filtered_pack_item
pub fn select_filtered_pack_item(
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    owner: Id<Actor>,
    category_filter: GameWord,
) -> Option<Id<Item>> {
    clear_screen_entries(state);
    let mut current = game.actors.get(owner).inventory;
    while let Some(item) = current {
        if (category_filter == 0 || item_descriptor(game, item).categories & category_filter != 0)
            && !game.items.get(item).flags.contains(ItemFlags::IN_PILE)
        {
            add_text_list_entry(state, game, MenuTarget::Item(item), None);
        }
        let mut end = item;
        while game.items.get(end).flags.contains(ItemFlags::CHAINED) {
            let Some(next) = game.items.get(end).next else {
                break;
            };
            end = next;
        }
        current = game.items.get(end).next;
    }
    select_menu_list_record(state, game, services, "In pack: ", true).and_then(|target| {
        if let MenuTarget::Item(item) = target {
            Some(item)
        } else {
            None
        }
    })
}

/// i command: list the pack -- items buried in a pile (flag 0x10) are left
/// out and each fastened run (flag 0x1 chains) counts as one entry -- then
/// offer the pick menu.
/// C: `menuall.c::list_pack`.
// @c-function list_pack
pub fn list_pack(
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
) {
    if game.actors.get(actor).inventory.is_none() {
        services.write_message_line("nothing in your pack");
        return;
    }
    clear_screen_entries(state);
    let mut current = game.actors.get(actor).inventory;
    while let Some(item) = current {
        if !game.items.get(item).flags.contains(ItemFlags::IN_PILE) {
            add_text_list_entry(state, game, MenuTarget::Item(item), None);
        }
        let mut end = item;
        while game.items.get(end).flags.contains(ItemFlags::CHAINED) {
            let Some(next) = game.items.get(end).next else {
                break;
            };
            end = next;
        }
        current = game.items.get(end).next;
    }
    if state.entries.is_empty() {
        services.write_message_line("nothing in your pack");
    } else {
        let _ = select_menu_list_record(state, game, services, "Pack: ", true);
    }
}

/// List the sixteen equipment slots, each entry suffixed with its slot
/// caption (right hand ... cloak, at menu_display_data+114); a non-zero mask keeps
/// only items whose descriptor categories overlap it. Items fastened
/// onto a slot's item follow with a " pin" suffix when their descriptor
/// carries flag 0x4000.
/// C: `menuall.c::draw_actor_inventory`.
// @c-function draw_actor_inventory
pub fn draw_actor_inventory(
    state: &mut MenuState,
    game: &GameState,
    actor: Id<Actor>,
    display_mask: GameWord,
) {
    let Some(equipment) = game.actors.get(actor).equipment.as_ref() else {
        return;
    };
    for (index, item) in equipment.items.into_iter().enumerate() {
        let Some(item) = item else {
            continue;
        };
        if display_mask == 0 || item_descriptor(game, item).categories & display_mask != 0 {
            let caption = game
                .menu_catalog
                .equipment_slot_at(index)
                .map(|definition| definition.caption);
            add_text_list_entry(state, game, MenuTarget::Item(item), caption);
        }
        let mut nested = game.items.get(item).next;
        while let Some(item) = nested {
            if item_descriptor(game, item)
                .flags
                .contains(ItemDescriptorFlags::FASTENS_OR_LISTS_WHEN_CONTAINED)
            {
                add_text_list_entry(state, game, MenuTarget::Item(item), Some(" pin"));
            }
            nested = game.items.get(item).next;
        }
    }
}

/// E command: list everything the actor has equipped (mask 0 passes every
/// slot) and offer the selection menu; without a slot array there are no
/// limbs to wear anything on.
/// C: `menuall.c::list_equipment`.
// @c-function list_equipment
pub fn list_equipment(
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
) {
    if game.actors.get(actor).equipment.is_none() {
        services.write_message_line("You have no limbs!");
        return;
    }
    clear_screen_entries(state);
    draw_actor_inventory(state, game, actor, 0);
    if state.entries.is_empty() {
        services.write_message_line("not wearing anything");
    } else {
        let _ = select_menu_list_record(state, game, services, "Equipment:", true);
    }
}

/// List the worn items in the enabled slots (the table at menu_display_data+26 marks
/// belt, head, armor, and cloak -- the places a pin fastens to), each
/// suffixed with its slot caption, and answer the picked slot's index,
/// or -1 when nothing is chosen.
/// C: `menuall.c::select_pin_anchor_slot`.
// @c-function select_pin_anchor_slot
pub fn select_pin_anchor_slot(
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
) -> Option<usize> {
    let equipment = game.actors.get(actor).equipment.clone()?;
    clear_screen_entries(state);
    for (index, item) in equipment.items.into_iter().enumerate() {
        if let Some(item) = item {
            let is_touchstone_slot = index == EquipmentSlot::ShieldArm.index()
                && game.items.get(item).quest_role == crate::model::QuestItemRole::Touchstone;
            if is_touchstone_slot
                || game
                    .menu_catalog
                    .equipment_slot_at(index)
                    .is_some_and(|definition| definition.accepts_fasteners)
            {
                let caption = game
                    .menu_catalog
                    .equipment_slot_at(index)
                    .map(|definition| definition.caption);
                add_text_list_entry(state, game, MenuTarget::Item(item), caption);
            }
        }
    }
    let target = select_menu_list_record(state, game, services, "Fasten it to what? ", true)?;
    let MenuTarget::Item(selected) = target else {
        return None;
    };
    equipment
        .items
        .into_iter()
        .position(|item| item == Some(selected))
}

/// Find a free slot for the item: each of the low ten category bits of
/// its descriptor names a wear location, and the route table walks from
/// that location's first slot through its fallbacks. Answers the free
/// slot, -1 when every candidate is taken, 0 when no bit matched.
/// C: `menuall.c::find_free_equipment_slot`.
// @c-function find_free_equipment_slot
pub fn find_free_equipment_slot(
    game: &GameState,
    actor: Id<Actor>,
    item: Id<Item>,
) -> Option<usize> {
    let locations = item_descriptor(game, item).categories.bits()
        & ItemCategoryFlags::EQUIPMENT_LOCATIONS.bits();
    let equipment = game.actors.get(actor).equipment.as_ref()?;
    for category in WearCategory::ALL {
        if locations & category.mask() == 0 {
            continue;
        }
        let route = game
            .menu_catalog
            .equipment_route(category)
            .expect("every wearable category has an equipment route");
        return route
            .slots
            .iter()
            .find(|slot| equipment.items[slot.index()].is_none())
            .map(|slot| slot.index());
    }
    Some(0)
}

fn item_chain_tail(game: &GameState, first: Id<Item>) -> Id<Item> {
    let mut tail = first;
    while let Some(next) = game.items.get(tail).next {
        tail = next;
    }
    tail
}

fn stepped_position(position: Position, direction: Direction) -> Option<Position> {
    let row = i16::from(position.row) + direction.row_step();
    let column = i16::from(position.column) + direction.column_step();
    if !(0..=99).contains(&row) || !(0..=49).contains(&column) {
        return None;
    }
    Some(Position::new(row as u8, column as u8))
}

/// Prepend an item group to an actor's inventory, stacking when compatible.
/// C: `menuall.c::insert_inventory_chain`.
// @c-function insert_inventory_chain
pub fn insert_inventory_chain(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
    item: Id<Item>,
) -> bool {
    let position = game.actors.get(actor).position;
    game.items.get_mut(item).row = position.row;
    game.items.get_mut(item).column = position.column;
    let tail = item_chain_tail(game, item);
    if item_descriptor(game, item)
        .flags
        .contains(ItemDescriptorFlags::STACKABLE)
    {
        let mut scan = game.actors.get(actor).inventory;
        while let Some(existing) = scan {
            if items_do_not_stack(game, item, existing) {
                let mut end = existing;
                while game.items.get(end).flags.contains(ItemFlags::CHAINED) {
                    let Some(next) = game.items.get(end).next else {
                        break;
                    };
                    end = next;
                }
                scan = game.items.get(end).next;
                continue;
            }
            let existing_quantity = item_effect(game, existing, EffectKindId::Quantity.id());
            let source_quantity = item_effect(game, item, EffectKindId::Quantity.id());
            if let Some(existing_quantity) = existing_quantity {
                game.effects.get_mut(existing_quantity).magnitude += source_quantity
                    .map(|quantity| game.effects.get(quantity).magnitude)
                    .unwrap_or(1);
            } else {
                let quantity = source_quantity
                    .map(|quantity| game.effects.get(quantity).magnitude + 1)
                    .unwrap_or(2);
                let _ = attach_item_effect(
                    game,
                    existing,
                    EffectKindId::Quantity.id(),
                    0,
                    quantity,
                    0,
                    0,
                );
            }
            release_item_chain(pool, game, Some(item));
            return false;
        }
    }

    let mut count = 0usize;
    let mut scan = game.actors.get(actor).inventory;
    while let Some(current) = scan {
        if count > 49 {
            services.write_message_line("your pack is full, it falls to the ground");
            let _ = services.run_item_tag_until_handled(game, item, EffectTagId::Departure.id());
            add_object_chain_to_cell(game, services, position, Some(item));
            return true;
        }
        let mut end = current;
        while game.items.get(end).flags.contains(ItemFlags::CHAINED)
            || game.items.get(end).flags.contains(ItemFlags::IN_PILE)
        {
            let Some(next) = game.items.get(end).next else {
                break;
            };
            end = next;
        }
        count += 1;
        scan = game.items.get(end).next;
    }

    let old_head = game.actors.get(actor).inventory;
    if let Some(old_head) = old_head {
        game.items.get_mut(old_head).previous = Some(tail);
        game.items.get_mut(tail).next = Some(old_head);
    }
    let _ = services.run_item_tag_until_handled(game, item, EffectTagId::Departure.id());
    game.actors.get_mut(actor).inventory = Some(item);
    game.items.get_mut(item).row = 0;
    game.items.get_mut(item).column = 0;
    while let Some(effect) = item_effect(game, item, ActionId::LightThisLoc.record_kind())
        .or_else(|| item_effect(game, item, ActionId::DarkenThisLoc.record_kind()))
    {
        detach_item_effect(pool, game, item, effect);
    }
    false
}

/// P command: move an item held in a hand into the pack. A strapped item
/// filling the left-hand and shield-arm slots must be taken off instead;
/// QMAJIK_TAG_FASTENED_ITEM lets its chain veto leaving the hand.
/// C: `menuall.c::stow_held_item`.
// @c-function stow_held_item
pub fn stow_held_item(
    pool: &mut PoolState,
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.actors.get(actor).equipment.is_none() {
        services.write_message_line("having no hands, you can't put items in a pack!");
        return false;
    }
    let Some(selected) = select_held_item_by_category(state, game, services, actor, 0) else {
        services.write_message_line("Nothing chosen.");
        return false;
    };
    let (right, left, shield) = {
        let equipment = game.actors.get(actor).equipment.as_ref().unwrap();
        (
            equipment.right_hand(),
            equipment.left_hand(),
            equipment.items[crate::model::EquipmentSlot::ShieldArm.index()],
        )
    };
    if left == Some(selected) && shield == Some(selected) {
        let name = format_item_display_name(game, services, selected);
        services.write_message_line(&format!("You must take off the{name} first"));
        return false;
    }
    if right == Some(selected) {
        if services.run_item_tag_until_handled(game, selected, EffectTagId::FastenedItem.id()) {
            return true;
        }
        let _ = insert_inventory_chain(pool, game, services, actor, selected);
        let equipment = game.actors.get_mut(actor).equipment.as_mut().unwrap();
        equipment.set_right_hand(None);
        if equipment.left_hand() == Some(selected) {
            equipment.set_left_hand(None);
        }
    }
    if left == Some(selected) && right != Some(selected) {
        if services.run_item_tag_until_handled(game, selected, EffectTagId::FastenedItem.id()) {
            return true;
        }
        let _ = insert_inventory_chain(pool, game, services, actor, selected);
        game.actors
            .get_mut(actor)
            .equipment
            .as_mut()
            .unwrap()
            .set_left_hand(None);
    }
    let name = format_item_display_name(game, services, selected);
    services.write_message_line(&format!("the{name} goes in the pack."));
    services.play_sound_effect(SoundEffect::BurstDescending);
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves += pace;
    true
}

/// The z command selects a held wand, rejects confused or shop-restricted
/// actors, consumes one charge, and runs the wand's zap-action chain.
/// C: `menuall.c::zap_held_wand`.
// @c-function zap_held_wand
pub fn zap_held_wand(
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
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
        services.write_message_line("too confused to zap!");
        return false;
    }
    if game.actors.get(actor).equipment.is_none() {
        services.write_message_line("You have no hands!");
        return false;
    }
    let Some(wand) =
        select_held_item_by_category(state, game, services, actor, ItemCategoryFlags::WAND.bits())
    else {
        services.write_message_line("Nothing chosen.");
        return false;
    };
    let Some(charges) = item_effect(game, wand, EffectKindId::ItemCharges.id()) else {
        services.write_message_line("No charges on this puppy!");
        return false;
    };
    if game.effects.get(charges).magnitude == 0 {
        services.write_message_line("Zero charges left!");
        let pace = services.pace_after_effects(game, actor) / 2 + 1;
        game.actors.get_mut(actor).stored_moves += pace;
    } else {
        let _ = services.run_item_tag_until_handled(game, wand, EffectTagId::BeforePickUp.id());
        game.effects.get_mut(charges).magnitude -= 1;
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves += pace;
    }
    true
}

/// R command: read a scroll (items passing the readable category mask). Blocked
/// near the shopkeeper, when blind, in the dark, without hands, or while
/// flying. A single scroll leaves play; a stack just loses one.
/// C: `menuall.c::read_scroll`.
// @c-function read_scroll
pub fn read_scroll(
    pool: &mut PoolState,
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
) -> bool {
    let modes = game.actors.get(actor).modes;
    if modes.contains(ActorModes::SHOP_RESTRICTED) {
        let message = services.action_blocked_message().to_owned();
        services.write_message_line(&message);
        return false;
    }
    if modes.contains(ActorModes::CANNOT_SEE) {
        services.write_message_line("You are blind!");
        return false;
    }
    let position = game.actors.get(actor).position;
    if services.noticing_roll(game, position) < 100 - services.effective_seeing(game, actor) {
        services.write_message_line("too dark to read scrolls!");
        return false;
    }
    if game.actors.get(actor).equipment.is_none() {
        services.write_message_line("You have no hands!");
        return false;
    }
    if modes.contains(ActorModes::FLYING) {
        services.write_message_line("cannot read while flying!");
        return false;
    }
    let selected = notify_matching_items(
        state,
        game,
        services,
        actor,
        ItemCategoryFlags::READABLE.bits(),
        0,
    );
    if state.entries.is_empty() {
        return false;
    }
    let Some(item) = selected else {
        services.write_message_line("Nothing read");
        return false;
    };
    let name = format_item_display_name(game, services, item);
    services.write_message_line(&format!("You read the{name}"));
    let quantity = item_effect(game, item, EffectKindId::Quantity.id());
    let final_scroll = quantity.is_none_or(|effect| game.effects.get(effect).magnitude == 1);
    if final_scroll {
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
            if services.random_below(100) > dexterity * 7 {
                services.write_message_line("your hands twitch");
                let _ = place_current_linked_target(game, services, actor);
            }
            let _ = unlink_actor_node(game, services, actor, item);
        }
        let equipment = game.actors.get_mut(actor).equipment.as_mut().unwrap();
        if equipment.right_hand() == Some(item) {
            equipment.set_right_hand(None);
        }
        if equipment.left_hand() == Some(item) {
            equipment.set_left_hand(None);
        }
        let _ = services.run_item_tag_until_handled(game, item, EffectTagId::OnRead.id());
        release_item_chain(pool, game, Some(item));
    } else {
        game.effects.get_mut(quantity.unwrap()).magnitude -= 1;
        game.items.get_mut(item).row = position.row;
        game.items.get_mut(item).column = position.column;
        let _ = services.run_item_tag_until_handled(game, item, EffectTagId::OnRead.id());
    }
    services.write_message_line("it disintegrates after being read!");
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves += pace;
    true
}

/// Walk an actor up to four steps in a direction: stop early beside its
/// quarry (55% roll), give up at sight-blocking squares unless a
/// kind-0x87 effect lets it pass a doorway (terrain 3), play sound 10
/// when the moving actor is visible from the hero's square, and charge
/// the move to the actor's banked turn credit.  When the hero moves,
/// inspect the floor chain of the landing square.
/// C: `menuall.c::move_actor_direction`.
// @c-function move_actor_direction
pub fn move_actor_direction(
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
    direction: Direction,
) -> bool {
    let mut position = game.actors.get(actor).position;
    let mut last_accepted = position;
    for step in 0..4 {
        if cell_accepts_object(
            game,
            GameInt::from(position.row),
            GameInt::from(position.column),
        ) {
            last_accepted = position;
            if game.hero != Some(actor) {
                if let Some(quarry) = game.actors.get(actor).quarry {
                    let quarry_position = game.actors.get(quarry).position;
                    if (i16::from(quarry_position.row) - i16::from(position.row)).abs() <= 1
                        && (i16::from(quarry_position.column) - i16::from(position.column)).abs()
                            <= 1
                        && services.random_below(20) < 11
                    {
                        break;
                    }
                }
            }
        }
        let Some(next) = stepped_position(position, direction) else {
            break;
        };
        position = next;
        if cell_transmits_sight(
            game,
            GameInt::from(position.row),
            GameInt::from(position.column),
        ) {
            continue;
        }
        let can_pass_wall = game.map.cell(position).terrain == TerrainKind::WALLED
            && game
                .effects
                .find_by_kind(
                    game.actors.get(actor).effects,
                    EffectKindId::WallPassage.id(),
                )
                .is_some();
        if !can_pass_wall {
            if step == 0 && game.hero != Some(actor) {
                return false;
            }
            if services.random_below(20) < 11 {
                let hero = game.hero.expect("movement visibility requires the hero");
                if services.actor_is_visible_from(game, game.actors.get(hero).position, actor) {
                    services.play_sound_effect(SoundEffect::NoiseLong);
                }
            }
            detach_actor_from_cell(game, services, actor);
            add_actor_to_cell(game, services, last_accepted, actor);
            let pace = services.pace_after_effects(game, actor);
            game.actors.get_mut(actor).stored_moves += pace;
            if game.hero == Some(actor) {
                if let Some(item) = game.map.cell(position).floor_items {
                    services.inspect_current_cell(game, item);
                }
            }
            return true;
        }
    }
    if !cell_accepts_object(
        game,
        GameInt::from(position.row),
        GameInt::from(position.column),
    ) {
        position = last_accepted;
    }
    detach_actor_from_cell(game, services, actor);
    add_actor_to_cell(game, services, position, actor);
    if services.random_below(20) < 11 {
        let hero = game.hero.expect("movement visibility requires the hero");
        if services.actor_is_visible_from(game, game.actors.get(hero).position, actor) {
            services.play_sound_effect(SoundEffect::NoiseLong);
        }
    }
    if game.hero == Some(actor) {
        if let Some(item) = game.map.cell(position).floor_items {
            services.inspect_current_cell(game, item);
        }
    }
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves += pace;
    true
}

fn actor_has_adjacent_wall(game: &GameState, actor: Id<Actor>) -> bool {
    for roll in 1..=9 {
        if roll == 5 {
            continue;
        }
        let direction = direction_from_roll(roll).unwrap();
        if let Some(position) = stepped_position(game.actors.get(actor).position, direction) {
            if matches!(
                game.map.cell(position).terrain,
                TerrainKind::WALLED | TerrainKind::WALL
            ) {
                return true;
            }
        }
    }
    false
}

/// Attempt one actor step, resolving doors, blockers, attacks, and arrival tags.
/// C: `menuall.c::object_attempt_step`.
// @c-function object_attempt_step
pub fn object_attempt_step(
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
    direction: Direction,
) -> bool {
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        return move_actor_direction(game, services, actor, direction);
    }
    if (game.hero == Some(actor) || game.actors.get(actor).leader.is_some())
        && actor_weight(game, services, actor)
            > services.total_actor_effect(
                game,
                actor,
                EffectTagId::Strength.id(),
                GameInt::from(
                    game.actors.get(actor).stats.base_stats[ActorAttribute::Strength.index()],
                ),
            ) * 10
                + 50
    {
        if game.hero == Some(actor) {
            services.write_message_line("you collapse under the load!");
        } else {
            let hero = game.hero.expect("overload visibility requires the hero");
            if services.actor_is_visible_from(game, game.actors.get(hero).position, actor) {
                services.write_message_line("it collapses under the load!");
            }
        }
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves += pace;
        return true;
    }

    let destination = stepped_position(game.actors.get(actor).position, direction)
        .expect("map border prevents stepping outside the map");
    if game
        .actors
        .get(actor)
        .modes
        .contains(ActorModes::WALL_CLINGING)
    {
        if let Some(occupant) = game.map.cell(destination).actor {
            if game.hero == Some(actor) {
                return attack_occupant(game, services, actor, occupant);
            }
        }
        if actor_has_adjacent_wall(game, actor) {
            if game.hero == Some(actor) {
                services.write_message_line("you push yourself off the wall");
            } else {
                let hero = game
                    .hero
                    .expect("wall movement visibility requires the hero");
                if services.actor_is_visible_from(game, game.actors.get(hero).position, actor) {
                    services.write_message_line("it pushes itself off the wall");
                }
            }
        } else if game.hero == Some(actor) {
            services.write_message_line("you can't walk with your feet dangling in the air");
            let pace = services.pace_after_effects(game, actor);
            game.actors.get_mut(actor).stored_moves += pace;
            return false;
        } else {
            return false;
        }
    }
    if game
        .actors
        .get(actor)
        .modes
        .contains(ActorModes::SCANS_FLOOR)
        && !services.scan_actor_cell_objects(game, actor)
    {
        return true;
    }
    if let Some(occupant) = game.map.cell(destination).actor {
        let collision = game.hero == Some(actor)
            || game.hero == Some(occupant)
            || (game.actors.get(actor).leader.is_some()
                && game.actors.get(occupant).leader.is_some());
        if collision {
            if game.hero != Some(actor) {
                return false;
            }
            return attack_occupant(game, services, actor, occupant);
        }
        if services.random_below(10) >= 7 {
            return false;
        }
        let old_state = game.actors.get(occupant).state_flags;
        game.actors
            .get_mut(occupant)
            .state_flags
            .set_exclusive_mode(ActorStateFlags::HUNTING);
        if game.actors.get(occupant).leader.is_some()
            && old_state.contains(ActorStateFlags::CASTING)
        {
            let hero = game
                .hero
                .expect("spell interruption visibility requires the hero");
            if services.actor_is_visible_from(game, game.actors.get(hero).position, occupant) {
                services.write_message_line("the spellcast was interrupted");
            }
        }
        return false;
    }

    let open = cell_accepts_object(
        game,
        GameInt::from(destination.row),
        GameInt::from(destination.column),
    );
    let passes_wall = game.map.cell(destination).terrain == TerrainKind::WALLED
        && game
            .effects
            .find_by_kind(
                game.actors.get(actor).effects,
                EffectKindId::WallPassage.id(),
            )
            .is_some();
    if open || passes_wall {
        detach_actor_from_cell(game, services, actor);
        add_actor_to_cell(game, services, destination, actor);
        if game.hero == Some(actor) {
            services.play_sound_effect(SoundEffect::BurstDescending);
            if let Some(item) = game.map.cell(destination).floor_items {
                services.inspect_current_cell(game, item);
            }
        }
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves += pace;
        return true;
    }
    if game.hero != Some(actor) {
        return false;
    }
    let terrain = game.map.cell(destination).terrain;
    if !matches!(terrain, TerrainKind::WALLED | TerrainKind::WALL) {
        if let Some(feature) = game.map.cell(destination).floor_items {
            let _ =
                services.run_item_tag_until_handled(game, feature, EffectTagId::ItemOperate.id());
        }
    } else {
        let equipment = game.actors.get(actor).equipment.clone().unwrap_or_default();
        let tool = [equipment.left_hand(), equipment.right_hand()]
            .into_iter()
            .flatten()
            .find(|item| {
                game.item_catalog
                    .kind(game.items.get(*item).item_class, game.items.get(*item).kind)
                    .capabilities
                    .contains(ItemKindCapabilities::DIGGING_TOOL)
                    && game.items.get(*item).variant == 3
            });
        if tool.is_some() {
            services.play_sound_effect(SoundEffect::HissHighRandom);
            services.write_message_line("you start digging through the wall");
            let strength = services.total_actor_effect(
                game,
                actor,
                EffectTagId::Strength.id(),
                GameInt::from(
                    game.actors.get(actor).stats.base_stats[ActorAttribute::Strength.index()],
                ),
            );
            if services.random_below(100) <= strength {
                services.write_message_line("you dig through the wall");
                services.trigger_cell_transition(game, destination);
            } else {
                services.write_message_line("digging is a tiring task, don't you think?");
            }
        } else {
            services.show_wall_collision_message(game, actor);
        }
    }
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves += pace;
    false
}

fn attack_occupant(
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    attacker: Id<Actor>,
    occupant: Id<Actor>,
) -> bool {
    if services.resolve_actor_attack(game, attacker, occupant) {
        services.play_sound_effect(SoundEffect::CrashLayered);
        services.melee_apply_hit_damage(game, attacker, occupant);
    }
    let speed = services.attack_speed_tier(game, attacker).max(1);
    let pace = services.pace_after_effects(game, attacker) / speed + 1;
    game.actors.get_mut(attacker).stored_moves += pace;
    true
}

fn item_is_held(game: &GameState, actor: Id<Actor>, item: Id<Item>) -> bool {
    game.actors
        .get(actor)
        .equipment
        .as_ref()
        .is_some_and(|equipment| {
            equipment.right_hand() == Some(item) || equipment.left_hand() == Some(item)
        })
}

fn actor_fumbles_pack_item(
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
) {
    let dexterity = services.total_actor_effect(
        game,
        actor,
        EffectTagId::Dexterity.id(),
        GameInt::from(game.actors.get(actor).stats.base_stats[ActorAttribute::Dexterity.index()]),
    );
    if services.random_below(100) > dexterity * 6 {
        services.write_message_line("your hands twitch");
        let _ = place_current_linked_target(game, services, actor);
    }
}

/// Remove an item selected for wearing from either the pack or the hands.
/// `true` means a fastened-item handler vetoed removing it from a hand.
fn detach_wear_selection(
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
    selected: Id<Item>,
) -> bool {
    let (right, left) = game
        .actors
        .get(actor)
        .equipment
        .as_ref()
        .map(|equipment| (equipment.right_hand(), equipment.left_hand()))
        .unwrap_or((None, None));
    if right != Some(selected) && left != Some(selected) {
        actor_fumbles_pack_item(game, services, actor);
        let _ = unlink_actor_node(game, services, actor, selected);
        return false;
    }
    if right == Some(selected) {
        if services.run_item_tag_until_handled(game, selected, EffectTagId::FastenedItem.id()) {
            return true;
        }
        game.actors
            .get_mut(actor)
            .equipment
            .as_mut()
            .expect("held item requires equipment slots")
            .set_right_hand(None);
    }
    if left == Some(selected) {
        if services.run_item_tag_until_handled(game, selected, EffectTagId::FastenedItem.id()) {
            return true;
        }
        game.actors
            .get_mut(actor)
            .equipment
            .as_mut()
            .expect("held item requires equipment slots")
            .set_left_hand(None);
    }
    false
}

/// t command: pick an item and a target square, split one off a stack
/// when needed, then hand the flight to start_item_flight. Tag 0x3eb lets
/// a held item refuse to leave the hand; 0x3ee runs its departure.
/// C: `menuall.c::throw_item`.
// @c-function throw_item
pub fn throw_item(
    pool: &mut PoolState,
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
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
    if game.actors.get(actor).equipment.is_none() {
        services.write_message_line("You have no hands!");
        return false;
    }
    let Some(item) = notify_matching_items(state, game, services, actor, 0, 0) else {
        services.write_message_line("Nothing thrown.");
        return false;
    };
    let (position_selected, target) = resolve_record_position(game, services, actor);
    if !position_selected {
        services.write_message_line("throw aborted");
        return false;
    }

    let (right, left) = {
        let equipment = game.actors.get(actor).equipment.as_ref().unwrap();
        (equipment.right_hand(), equipment.left_hand())
    };
    if (right == Some(item)
        && services.run_item_tag_until_handled(game, item, EffectTagId::FastenedItem.id()))
        || (left == Some(item)
            && right != Some(item)
            && services.run_item_tag_until_handled(game, item, EffectTagId::FastenedItem.id()))
    {
        let pace = services.pace_after_effects(game, actor);
        game.actors.get_mut(actor).stored_moves += pace;
        return true;
    }

    let quantity = item_effect(game, item, EffectKindId::Quantity.id());
    let actor_position = game.actors.get(actor).position;
    let thrown = if quantity.is_none_or(|quantity| game.effects.get(quantity).magnitude == 1) {
        if right != Some(item) && left != Some(item) {
            actor_fumbles_pack_item(game, services, actor);
            let _ = unlink_actor_node(game, services, actor, item);
        }
        let equipment = game.actors.get_mut(actor).equipment.as_mut().unwrap();
        if right == Some(item) {
            equipment.set_right_hand(None);
            if left == Some(item) {
                equipment.set_left_hand(None);
            }
        }
        if left == Some(item) {
            equipment.set_left_hand(None);
        }
        let record = game.items.get_mut(item);
        record.row = actor_position.row;
        record.column = actor_position.column;
        item
    } else {
        game.effects.get_mut(quantity.unwrap()).magnitude -= 1;
        let copy = clone_object_record(pool, game, item);
        let record = game.items.get_mut(copy);
        record.row = actor_position.row;
        record.column = actor_position.column;
        if let Some(copy_quantity) = item_effect(game, copy, EffectKindId::Quantity.id()) {
            detach_item_effect(pool, game, copy, copy_quantity);
        }
        copy
    };

    services.write_message_line("nice toss");
    let _ = services.run_item_tag_until_handled(game, item, EffectTagId::Departure.id());
    services.start_item_flight(game, actor, thrown, target);
    services.refresh_actor_view_edges(game, actor);
    let pace = services.pace_after_effects(game, actor) / 2 + 1;
    game.actors.get_mut(actor).stored_moves += pace;
    true
}

/// W command: wear an item from the pack or a hand. A pin (descriptor
/// flag 0x4000) is appended to the fastened chain of a worn item picked
/// through select_pin_anchor_slot (at most eight links); anything else
/// goes to the free slot its category bits name, and a shield-arm item
/// (category bit 0x100) also displaces the left hand's load into the
/// pack. Tag 0x3eb lets a held item refuse to leave the hand; 0x3ee runs
/// its departure and kind 0x3e9 its on-wear effects.
/// C: `menuall.c::wear_item`.
// @c-function wear_item
pub fn wear_item(
    pool: &mut PoolState,
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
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
    if game.actors.get(actor).inventory.is_none() {
        services.write_message_line("nothing in your pack!");
        return false;
    }
    if game.actors.get(actor).modes.contains(ActorModes::FLYING) {
        services.write_message_line("cannot wear things while flying!");
        return false;
    }
    if game.actors.get(actor).equipment.is_none() {
        return false;
    }

    let Some(selected) = notify_matching_items(
        state,
        game,
        services,
        actor,
        ItemCategoryFlags::EQUIPMENT_LOCATIONS.bits(),
        ItemCategoryFlags::WEARABLE_OR_EDIBLE.bits(),
    ) else {
        if !state.entries.is_empty() {
            services.write_message_line("Nothing chosen.");
        }
        return false;
    };
    let descriptor = item_descriptor(game, selected).clone();
    if descriptor
        .flags
        .contains(ItemDescriptorFlags::FASTENS_OR_LISTS_WHEN_CONTAINED)
    {
        let Some(slot) = select_pin_anchor_slot(state, game, services, actor) else {
            services.write_message_line("nothing to fasten it to!");
            return false;
        };
        let Some(anchor) = game
            .actors
            .get(actor)
            .equipment
            .as_ref()
            .and_then(|equipment| equipment.items[slot])
        else {
            services.write_message_line("nothing to fasten it to!");
            return false;
        };
        let mut chain_length = 0usize;
        let mut tail = anchor;
        loop {
            chain_length += 1;
            let Some(next) = game.items.get(tail).next else {
                break;
            };
            tail = next;
        }
        let capacity = fastener_capacity(game.items.get(anchor).quest_role);
        if chain_length > capacity {
            services.write_message_line("no room for more pins!");
            return false;
        }
        if detach_wear_selection(game, services, actor, selected) {
            let pace = services.pace_after_effects(game, actor);
            game.actors.get_mut(actor).stored_moves += pace;
            return true;
        }
        let _ = services.run_item_tag_until_handled(game, selected, EffectTagId::Departure.id());
        game.items.get_mut(tail).next = Some(selected);
        game.items.get_mut(tail).flags.insert(ItemFlags::CHAINED);
        game.items.get_mut(selected).previous = Some(tail);
    } else {
        let Some(slot) = find_free_equipment_slot(game, actor, selected) else {
            services.write_message_line("remove the one you are wearing first!");
            return false;
        };
        if detach_wear_selection(game, services, actor, selected) {
            let pace = services.pace_after_effects(game, actor);
            game.actors.get_mut(actor).stored_moves += pace;
            return true;
        }
        let _ = services.run_item_tag_until_handled(game, selected, EffectTagId::Departure.id());

        if descriptor.categories.contains(ItemCategoryFlags::SHIELD) {
            let left = game
                .actors
                .get(actor)
                .equipment
                .as_ref()
                .unwrap()
                .left_hand();
            if let Some(left) = left {
                if services.run_item_tag_until_handled(game, left, EffectTagId::FastenedItem.id()) {
                    let pace = services.pace_after_effects(game, actor);
                    game.actors.get_mut(actor).stored_moves += pace;
                    return true;
                }
                let left_name = format_item_display_name(game, services, left);
                if !insert_inventory_chain(pool, game, services, actor, left) {
                    services.write_message_line(&format!("the{left_name} goes in the pack."));
                }
                let equipment = game.actors.get_mut(actor).equipment.as_mut().unwrap();
                if equipment.right_hand() == Some(left) {
                    equipment.set_right_hand(None);
                }
            }
            game.actors
                .get_mut(actor)
                .equipment
                .as_mut()
                .unwrap()
                .set_left_hand(Some(selected));
        }
        game.actors.get_mut(actor).equipment.as_mut().unwrap().items[slot] = Some(selected);
    }

    services.play_sound_effect(SoundEffect::BurstDescending);
    let name = format_item_display_name(game, services, selected);
    services.write_message_line(&format!("You put on the{name}"));
    services.walk_mutating_item_effects(game, selected, EffectTagId::OnWear.id());
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves += pace;
    // A newly fastened sapphire is the tail; the victory predicate begins at
    // its Touchstone anchor. Ordinary worn items remain their own candidate.
    let victory_candidate = if descriptor
        .flags
        .contains(ItemDescriptorFlags::FASTENS_OR_LISTS_WHEN_CONTAINED)
    {
        let mut anchor = selected;
        while let Some(previous) = game.items.get(anchor).previous {
            anchor = previous;
        }
        anchor
    } else {
        selected
    };
    services.check_gem_win_condition(game, actor, victory_candidate);
    true
}

/// T command: take a worn item off and put it in the pack. Items merely
/// held in a hand are refused (P handles those); a kind-0x80 effect on the
/// run is a welded curse; fastened items (descriptor flag 0x4000) unlink
/// from their host chain, others clear every slot they fill. Tag 0x3ea
/// asks permission, 0x3f0 runs the arrival back in the pack.
/// C: `menuall.c::take_off_item`.
// @c-function take_off_item
pub fn take_off_item(
    pool: &mut PoolState,
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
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
    clear_screen_entries(state);
    draw_actor_inventory(
        state,
        game,
        actor,
        ItemCategoryFlags::EQUIPMENT_LOCATIONS.bits(),
    );
    let selected = select_menu_list_record(state, game, services, "Take off what?", true);
    if state.entries.is_empty() {
        return false;
    }
    let Some(MenuTarget::Item(selected)) = selected else {
        services.write_message_line("Nothing chosen.");
        return false;
    };
    let equipment = game.actors.get(actor).equipment.as_ref().unwrap();
    if equipment.right_hand() == Some(selected)
        || (equipment.left_hand() == Some(selected)
            && equipment.items[crate::model::EquipmentSlot::ShieldArm.index()] != Some(selected))
    {
        services.write_message_line("(P)ut things in your hand in the pack");
        return false;
    }

    let position = game.actors.get(actor).position;
    game.items.get_mut(selected).row = position.row;
    game.items.get_mut(selected).column = position.column;
    let fastened = item_descriptor(game, selected)
        .flags
        .contains(ItemDescriptorFlags::FASTENS_OR_LISTS_WHEN_CONTAINED);
    if !fastened {
        let mut cursor = Some(selected);
        while let Some(item) = cursor {
            let record = game.items.get_mut(item);
            record.row = position.row;
            record.column = position.column;
            if item_effect(game, item, EffectKindId::ActorCurse.id()).is_some() {
                services.show_cursed_item_message();
                let pace = services.pace_after_effects(game, actor);
                game.actors.get_mut(actor).stored_moves += pace;
                return true;
            }
            cursor = if game.items.get(item).flags.contains(ItemFlags::CHAINED) {
                game.items.get(item).next
            } else {
                None
            };
        }
        if services.run_item_tag_until_handled(game, selected, EffectTagId::OnTakeOff.id()) {
            let pace = services.pace_after_effects(game, actor);
            game.actors.get_mut(actor).stored_moves += pace;
            return true;
        }
    }

    if fastened {
        if services.run_item_tag_until_handled(game, selected, EffectTagId::OnTakeOff.id()) {
            let pace = services.pace_after_effects(game, actor);
            game.actors.get_mut(actor).stored_moves += pace;
            return true;
        }
        let previous = game
            .items
            .get(selected)
            .previous
            .expect("a fastened item must have an anchor");
        let next = game.items.get(selected).next;
        if !game.items.get(selected).flags.contains(ItemFlags::CHAINED) {
            game.items
                .get_mut(previous)
                .flags
                .remove(ItemFlags::CHAINED);
        }
        game.items
            .get_mut(selected)
            .flags
            .remove(ItemFlags::CHAINED);
        game.items.get_mut(previous).next = next;
        if let Some(next) = next {
            game.items.get_mut(next).previous = Some(previous);
        }
        game.items.get_mut(selected).next = None;
        game.items.get_mut(selected).previous = None;
    } else {
        let equipment = game.actors.get_mut(actor).equipment.as_mut().unwrap();
        for slot in EquipmentSlot::ALL {
            let index = slot.index();
            if equipment.items[index] == Some(selected) {
                equipment.items[index] = None;
            }
        }
    }

    game.items.get_mut(selected).row = position.row;
    game.items.get_mut(selected).column = position.column;
    let _ = services.run_item_tag_until_handled(game, selected, EffectTagId::EntityArrival.id());
    let _ = insert_inventory_chain(pool, game, services, actor, selected);
    services.play_sound_effect(SoundEffect::BurstDescending);
    let name = format_item_display_name(game, services, selected);
    services.write_message_line(&format!("You take off the{name}"));
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves += pace;
    true
}

fn split_item_quantity(
    pool: &mut PoolState,
    game: &mut GameState,
    source: Id<Item>,
    amount: GameInt,
    position: Position,
) -> Id<Item> {
    let source_quantity = item_effect(game, source, EffectKindId::Quantity.id())
        .expect("a split stack must have a quantity effect");
    let copy = clone_object_record(pool, game, source);
    game.effects.get_mut(source_quantity).magnitude -= amount;
    let record = game.items.get_mut(copy);
    record.row = position.row;
    record.column = position.column;
    if let Some(copy_quantity) = item_effect(game, copy, EffectKindId::Quantity.id()) {
        if amount > 1 {
            game.effects.get_mut(copy_quantity).magnitude = amount;
        } else {
            detach_item_effect(pool, game, copy, copy_quantity);
        }
    }
    copy
}

fn next_ground_item_after_run(game: &GameState, item: Id<Item>) -> Option<Id<Item>> {
    let descriptor_stops = item_descriptor(game, item)
        .flags
        .contains(ItemDescriptorFlags::ANCHORS_PILE_OR_STOPS_EFFECTS);
    let mut cursor = item;
    if descriptor_stops {
        while let Some(next) = game.items.get(cursor).next {
            if !game.items.get(next).flags.contains(ItemFlags::IN_PILE) {
                return Some(next);
            }
            cursor = next;
            while game.items.get(cursor).flags.contains(ItemFlags::CHAINED) {
                let next = game.items.get(cursor).next?;
                cursor = next;
            }
        }
        None
    } else {
        while game.items.get(cursor).flags.contains(ItemFlags::CHAINED) {
            let next = game.items.get(cursor).next?;
            cursor = next;
        }
        game.items.get(cursor).next
    }
}

/// d command: pick an item, ask how many when it is a stack, offer any
/// container on the square (an item whose descriptor carries flag 0x8000
/// and whose chain holds a container effect), then drop the item -- or the
/// split-off part of the stack -- into the container or onto the floor.
/// C: `menuall.c::drop_item`.
// @c-function drop_item
pub fn drop_item(
    pool: &mut PoolState,
    state: &mut MenuState,
    game: &mut GameState,
    services: &mut impl MenuGameServices,
    actor: Id<Actor>,
) -> bool {
    if game.actors.get(actor).equipment.is_none() {
        services.write_message_line("You cannot drop anything, having no hands!");
        return false;
    }
    let Some(mut selected) = notify_matching_items(state, game, services, actor, 0, 0) else {
        services.write_message_line("nothing dropped");
        return false;
    };
    let equipment = game.actors.get(actor).equipment.as_ref().unwrap();
    if equipment.left_hand() == Some(selected)
        && equipment.items[crate::model::EquipmentSlot::ShieldArm.index()] == Some(selected)
    {
        let name = format_item_display_name(game, services, selected);
        services.write_message_line(&format!("You must take off the{name} first"));
        return false;
    }

    let quantity = item_effect(game, selected, EffectKindId::Quantity.id());
    let mut amount: GameInt = 1;
    if quantity.is_some_and(|quantity| game.effects.get(quantity).magnitude > 1) {
        let name = format_item_display_name(game, services, selected);
        services.write_message_line(&name);
        let maximum = game.effects.get(quantity.unwrap()).magnitude;
        services.write_message_line(&format!("How many? [0 - {maximum}] "));
        amount = services.read_text_input(8).trim().parse().unwrap_or(0);
        if amount == 0 {
            services.write_message_line("nothing dropped");
            return false;
        }
    }

    let position = game.actors.get(actor).position;
    let mut container = None;
    let mut ground = game.map.cell(position).floor_items;
    while let Some(item) = ground {
        if item_descriptor(game, item)
            .flags
            .contains(ItemDescriptorFlags::ANCHORS_PILE_OR_STOPS_EFFECTS)
            && item_effect(game, item, EffectKindId::Container.id()).is_some()
        {
            let name = format_item_display_name(game, services, item);
            let prompt = format!("put it{name} (y/n/<ESC>)? ");
            let key = loop {
                services.write_message_line(&prompt);
                let key = services.read_key_code();
                if key == GameKey::Escape.code() || key == u16::from(b'n') || key == u16::from(b'y')
                {
                    break key;
                }
            };
            if key == GameKey::Escape.code() {
                services.write_message_line("nothing dropped");
                return false;
            }
            if key == b'y' as u16 {
                container = Some(item);
                break;
            }
        }
        ground = next_ground_item_after_run(game, item);
    }

    let held = item_is_held(game, actor, selected);
    if !held {
        actor_fumbles_pack_item(game, services, actor);
        if quantity.is_some_and(|quantity| game.effects.get(quantity).magnitude > amount) {
            selected = split_item_quantity(pool, game, selected, amount, position);
            let _ = services.run_item_tag_until_handled(
                game,
                selected,
                EffectTagId::EntityArrival.id(),
            );
        } else {
            let _ = unlink_actor_node(game, services, actor, selected);
            let _ =
                services.run_item_tag_until_handled(game, selected, EffectTagId::Departure.id());
        }
    } else {
        if services.run_item_tag_until_handled(game, selected, EffectTagId::FastenedItem.id()) {
            let pace = services.pace_after_effects(game, actor);
            game.actors.get_mut(actor).stored_moves += pace;
            return true;
        }
        if quantity.is_some_and(|quantity| game.effects.get(quantity).magnitude > amount) {
            selected = split_item_quantity(pool, game, selected, amount, position);
        } else {
            let equipment = game.actors.get_mut(actor).equipment.as_mut().unwrap();
            if equipment.right_hand() == Some(selected) {
                equipment.set_right_hand(None);
            }
            if equipment.left_hand() == Some(selected) {
                equipment.set_left_hand(None);
            }
        }
        let _ = services.run_item_tag_until_handled(game, selected, EffectTagId::Departure.id());
    }

    let message = if let Some(container) = container {
        let tail = item_chain_tail(game, selected);
        let after_container = game.items.get(container).next;
        game.items.get_mut(tail).next = after_container;
        game.items
            .get_mut(selected)
            .flags
            .insert(ItemFlags::IN_PILE);
        if let Some(after_container) = after_container {
            game.items.get_mut(after_container).previous = Some(selected);
        }
        game.items.get_mut(container).next = Some(selected);
        game.items.get_mut(selected).previous = Some(container);
        let item_name = format_item_display_name(game, services, selected);
        let container_name = format_item_display_name(game, services, container);
        format!("You put the{item_name} in the{container_name}")
    } else {
        let _ = place_on_map(game, services, Some(position), Some(selected));
        let name = format_item_display_name(game, services, selected);
        format!("you dropped{name}")
    };
    services.play_sound_effect(SoundEffect::BurstDescending);
    services.write_message_line(&message);
    let pace = services.pace_after_effects(game, actor);
    game.actors.get_mut(actor).stored_moves += pace;
    true
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::EffectFlags;

    fn append_effect(
        game: &mut GameState,
        head: &mut Option<Id<EffectRecord>>,
        record: EffectRecord,
    ) -> Id<EffectRecord> {
        let effect = game.effects.insert(record);
        match *head {
            None => *head = Some(effect),
            Some(first) => {
                let mut tail = first;
                while let Some(next) = game.effects.get(tail).next {
                    tail = next;
                }
                game.effects.get_mut(tail).next = Some(effect);
                game.effects.get_mut(effect).previous = Some(tail);
            }
        }
        effect
    }

    #[test]
    fn stack_comparison_ignores_quantity_but_checks_enchantment_magnitude() {
        let mut game = GameState::default();
        let candidate = game.items.insert(Item {
            appearance: 4,
            item_class: 2,
            variant: 3,
            kind: 7,
            flags: ItemFlags(ItemFlags::IDENTIFIED),
            ..Item::default()
        });
        let existing = game.items.insert(game.items.get(candidate).clone());

        let mut candidate_effects = None;
        append_effect(
            &mut game,
            &mut candidate_effects,
            EffectRecord {
                kind: EffectKindId::Quantity.id(),
                magnitude: 2,
                ..EffectRecord::default()
            },
        );
        append_effect(
            &mut game,
            &mut candidate_effects,
            EffectRecord {
                kind: EffectKindId::Enchantment.id(),
                handler: 11,
                flags: EffectFlags(3),
                tag: 1_234,
                strength: 5,
                magnitude: 9,
                ..EffectRecord::default()
            },
        );
        game.items.get_mut(candidate).effects = candidate_effects;

        let mut existing_effects = None;
        append_effect(
            &mut game,
            &mut existing_effects,
            EffectRecord {
                kind: EffectKindId::Quantity.id(),
                magnitude: 99,
                ..EffectRecord::default()
            },
        );
        let existing_enchantment = append_effect(
            &mut game,
            &mut existing_effects,
            EffectRecord {
                kind: EffectKindId::Enchantment.id(),
                handler: 11,
                flags: EffectFlags(3),
                tag: 1_234,
                strength: 5,
                magnitude: 9,
                ..EffectRecord::default()
            },
        );
        game.items.get_mut(existing).effects = existing_effects;

        assert!(!items_do_not_stack(&game, candidate, existing));
        game.effects.get_mut(existing_enchantment).magnitude = 10;
        assert!(items_do_not_stack(&game, candidate, existing));
    }

    #[test]
    fn cloning_reverses_effects_and_starts_with_detached_item_links() {
        let mut pool = PoolState::default();
        let mut game = GameState::default();
        let linked_neighbor = game.items.insert(Item::default());
        let source = game.items.insert(Item {
            next: Some(linked_neighbor),
            level: 12,
            grade: 6,
            ..Item::default()
        });
        let first = game.effects.insert(EffectRecord {
            kind: 21,
            ..EffectRecord::default()
        });
        let second = game.effects.insert(EffectRecord {
            previous: Some(first),
            kind: 22,
            ..EffectRecord::default()
        });
        game.effects.get_mut(first).next = Some(second);
        game.items.get_mut(source).effects = Some(first);

        let copy = clone_object_record(&mut pool, &mut game, source);
        assert_eq!(game.items.get(copy).next, None);
        assert_eq!(game.items.get(copy).previous, None);
        assert_eq!(game.items.get(copy).level, 12);
        assert_eq!(game.items.get(copy).grade, 6);
        let copy_first = game.items.get(copy).effects.unwrap();
        let copy_second = game.effects.get(copy_first).next.unwrap();
        assert_eq!(game.effects.get(copy_first).kind, 22);
        assert_eq!(game.effects.get(copy_second).kind, 21);
        assert_eq!(game.effects.get(copy_second).previous, Some(copy_first));
    }

    #[test]
    fn fastened_unlink_detaches_the_whole_run_from_its_neighbors() {
        let mut game = GameState::default();
        let before = game.items.insert(Item::default());
        let first = game.items.insert(Item {
            previous: Some(before),
            flags: ItemFlags(ItemFlags::CHAINED),
            ..Item::default()
        });
        let last = game.items.insert(Item {
            previous: Some(first),
            ..Item::default()
        });
        let after = game.items.insert(Item {
            previous: Some(last),
            ..Item::default()
        });
        game.items.get_mut(before).next = Some(first);
        game.items.get_mut(first).next = Some(last);
        game.items.get_mut(last).next = Some(after);

        unlink_fastened_item_run(&mut game, first);

        assert_eq!(game.items.get(before).next, Some(after));
        assert_eq!(game.items.get(after).previous, Some(before));
        assert_eq!(game.items.get(first).previous, None);
        assert_eq!(game.items.get(first).next, Some(last));
        assert_eq!(game.items.get(last).next, None);
    }
}
