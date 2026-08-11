//! Direct translation of `recomp/source/cellrm.c`.
//!
//! The DOS representation stores per-square list-table indexes. The native
//! model stores the typed list heads on each [`MapCell`](crate::model::MapCell)
//! instead, so all access here is semantic and independent of pointer width.

use crate::catalog_symbols::{EffectKindId, EffectTagId};
use crate::model::{
    Actor, ActorModes, ActorStateFlags, Direction, EffectFlags, EffectRecord, EffectTag, GameInt,
    GameState, Id, Item, ItemClass, ItemDescriptorFlags, ItemFlags, ItemKindCapabilities, Position,
    TerrainKind,
};
use crate::platform::RandomSource;
use crate::poolmem::{free_record_chain, release_creature_record, release_item_chain, PoolState};

const FIRST_INTERIOR_COORDINATE: GameInt = 1;
const LAST_INTERIOR_ROW: GameInt = 98;
const LAST_INTERIOR_COLUMN: GameInt = 48;
const LAST_MAP_ROW: GameInt = 99;
const LAST_MAP_COLUMN: GameInt = 49;
const INTERIOR_ROW_CHOICES: GameInt = 99;
const INTERIOR_COLUMN_CHOICES: GameInt = 49;
const CONFUSION_GLYPH_COUNT: GameInt = 58;
const CONFUSION_GLYPH_BASE: u8 = b'@';

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Colour policy used when an actor occupies a rendered map cell.
pub enum ActorDisplayStyle {
    /// Friendly or player-controlled actor palette.
    Allied,
    /// Hostile actor palette.
    Hostile,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Final DOS character code and palette index selected for one map cell.
pub struct RenderedGlyph {
    /// Character or packed-picture selector used by the display layer.
    pub character: u8,
    /// EGA/VGA palette index, limited by the active adapter.
    pub colour: u8,
}

/// Behavior called by `cellrm.c` but owned by effect, visibility, and display
/// translation units. The completed game wires these calls to those modules.
pub trait CellGameServices: RandomSource {
    /// Run item tag.
    fn run_item_tag(&mut self, game: &mut GameState, first_item: Id<Item>, tag: EffectTag);
    /// Run actor tag.
    fn run_actor_tag(&mut self, game: &mut GameState, actor: Id<Actor>, tag: EffectTag);
    /// Run effect tag.
    fn run_effect_tag(
        &mut self,
        game: &mut GameState,
        effects: Option<Id<EffectRecord>>,
        tag: EffectTag,
        actor: Id<Actor>,
    );
    /// Test whether an observer can currently perceive an actor.
    fn actor_is_visible_from(
        &mut self,
        game: &GameState,
        viewer_position: Position,
        actor: Id<Actor>,
    ) -> bool;
    /// Test line of sight from an actor to a map coordinate.
    fn can_see_coordinate(
        &mut self,
        game: &GameState,
        viewer: Id<Actor>,
        position: Position,
    ) -> bool;
    /// Test whether a map coordinate lies in the current viewport.
    fn position_is_in_view(&mut self, game: &GameState, position: Position) -> bool;
    /// Resolve the final glyph and colour for one visible map cell.
    fn map_cell_glyph(&mut self, game: &GameState, position: Position) -> RenderedGlyph;
    /// Draw actor.
    fn draw_actor(
        &mut self,
        game: &GameState,
        position: Position,
        glyph: u8,
        style: ActorDisplayStyle,
    );
    /// Draw map cell.
    fn draw_map_cell(&mut self, game: &GameState, position: Position, glyph: RenderedGlyph);
}

fn mark_display_dirty(game: &mut GameState, position: Position) {
    game.map.cell_mut(position).screen.display_dirty = true;
}

fn effect_span_tail(game: &GameState, first: Id<EffectRecord>) -> Id<EffectRecord> {
    let mut cursor = first;
    loop {
        let record = game.effects.get(cursor);
        if record.flags.contains(EffectFlags::CHAINED) {
            if let Some(next) = record.next {
                cursor = next;
                continue;
            }
        }
        return cursor;
    }
}

fn item_chain_tail(game: &GameState, first: Id<Item>) -> Id<Item> {
    let mut cursor = first;
    while let Some(next) = game.items.get(cursor).next {
        cursor = next;
    }
    cursor
}

fn stamp_item_chain(game: &mut GameState, mut cursor: Option<Id<Item>>, position: Position) {
    while let Some(item) = cursor {
        cursor = game.items.get(item).next;
        let record = game.items.get_mut(item);
        record.row = position.row;
        record.column = position.column;
    }
}

fn item_has_capability(game: &GameState, item: Id<Item>, capability: ItemKindCapabilities) -> bool {
    let item = game.items.get(item);
    let Some(class) = ItemClass::from_index(item.item_class) else {
        return false;
    };
    game.item_catalog
        .classes
        .iter()
        .find(|definition| definition.class == class)
        .and_then(|definition| definition.kinds.get(usize::from(item.kind)))
        .is_some_and(|kind| kind.capabilities.contains(capability))
}

/// An open door is identified by both its catalog role and live container
/// marker. The second test matters for legacy saves: older native builds could
/// leave a stale `BlocksCell` record behind after opening the door.
fn item_is_open_door(game: &GameState, item: Id<Item>) -> bool {
    let effects = game.items.get(item).effects;
    game.effects
        .find_by_kind(effects, EffectKindId::Container.id())
        .is_some()
        && game
            .effects
            .find_by_kind(effects, EffectKindId::ClosedContainer.id())
            .is_none()
        && item_has_capability(game, item, ItemKindCapabilities::DOOR)
}

fn item_chain_has_open_door(game: &GameState, mut cursor: Option<Id<Item>>) -> bool {
    while let Some(item) = cursor {
        if item_is_open_door(game, item) {
            return true;
        }
        cursor = game.items.get(item).next;
    }
    false
}

fn item_chain_has_blocker(game: &GameState, mut cursor: Option<Id<Item>>) -> bool {
    while let Some(item) = cursor {
        let record = game.items.get(item);
        if game
            .effects
            .find_by_kind(record.effects, EffectKindId::BlocksCell.id())
            .is_some()
            && !item_is_open_door(game, item)
        {
            return true;
        }
        cursor = record.next;
    }
    false
}

fn unlink_actor_from_world(game: &mut GameState, actor: Id<Actor>) {
    let previous = game.actors.get(actor).previous;
    let next = game.actors.get(actor).next;
    if let Some(previous) = previous {
        game.actors.get_mut(previous).next = next;
    } else if game.creature_head == Some(actor) {
        game.creature_head = next;
    }
    if let Some(next) = next {
        game.actors.get_mut(next).previous = previous;
    }
    let detached = game.actors.get_mut(actor);
    detached.next = None;
    detached.previous = None;
}

/// Unlink a record (and the bit-1-grouped records after it) from its
/// square's record list, fix the list-table slot — freeing the slot
/// when the list empties — release the span to the record pool, and
/// mark the screen cell changed.  Already-freed records (flags word
/// 0x80) are left alone.
/// C: `cellrm.c::remove_cell_link`.
// @c-function remove_cell_link
pub fn remove_cell_link(
    pool: &mut PoolState,
    game: &mut GameState,
    position: Position,
    record: Option<Id<EffectRecord>>,
) -> bool {
    let Some(record) = record else {
        return true;
    };
    if game.effects.get(record).flags.0 == EffectFlags::FREED {
        return true;
    }

    unlink_cell_link(game, record, position);
    free_record_chain(pool, &mut game.effects, Some(record));
    mark_display_dirty(game, position);
    true
}

/// Attach a record chain to a square's record list: reuse the square's
/// slot when it has one, prepending the chain, else probe the table
/// for a free slot (1..997 — the last two are unreachable by design),
/// and mark the screen cell changed.
/// C: `cellrm.c::add_node_chain_to_cell`.
// @c-function add_node_chain_to_cell
pub fn add_node_chain_to_cell(game: &mut GameState, position: Position, chain: Id<EffectRecord>) {
    let old_head = game.map.cell(position).effects;
    game.map.cell_mut(position).effects = Some(chain);
    if let Some(old_head) = old_head {
        let tail = {
            let mut cursor = chain;
            while let Some(next) = game.effects.get(cursor).next {
                cursor = next;
            }
            cursor
        };
        game.effects.get_mut(tail).next = Some(old_head);
        game.effects.get_mut(old_head).previous = Some(tail);
    }
    mark_display_dirty(game, position);
}

/// Attach an item chain to a square's floor list: mark the screen cell
/// changed, stamp every item's row/column, prepend to the square's
/// slot or probe the floor table for a free one (1..298), then run the
/// chain's arrival actions (tag 0x3f0).
/// C: `cellrm.c::add_object_chain_to_cell`.
// @c-function add_object_chain_to_cell
pub fn add_object_chain_to_cell(
    game: &mut GameState,
    services: &mut impl CellGameServices,
    position: Position,
    chain: Option<Id<Item>>,
) {
    let Some(chain) = chain else {
        return;
    };
    mark_display_dirty(game, position);
    stamp_item_chain(game, Some(chain), position);
    let old_head = game.map.cell(position).floor_items;
    game.map.cell_mut(position).floor_items = Some(chain);
    if let Some(old_head) = old_head {
        let tail = item_chain_tail(game, chain);
        game.items.get_mut(tail).next = Some(old_head);
        game.items.get_mut(old_head).previous = Some(tail);
    }
    services.run_item_tag(game, chain, EffectTagId::EntityArrival.id());
}

fn stamp_equipped_item(
    game: &mut GameState,
    services: &mut impl CellGameServices,
    item: Id<Item>,
    position: Position,
    tag: EffectTag,
) {
    let record = game.items.get_mut(item);
    record.row = position.row;
    record.column = position.column;
    services.run_item_tag(game, item, tag);
}

/// Stand a creature onto a square: take a free creature-table slot
/// (1..64; "pm1" if the square already holds one), stamp the creature
/// and its wielded items with the square and run their entity-arrival
/// actions.  With the map up and the square visible, draw it — a confused
/// hero shows a random printable glyph.  Unless the creature flies or
/// levitates, the square's floor items and field records then run their
/// arrival actions (and their map-field actions for the hero).
/// C: `cellrm.c::add_actor_to_cell`.
// @c-function add_actor_to_cell
pub fn add_actor_to_cell(
    game: &mut GameState,
    services: &mut impl CellGameServices,
    position: Position,
    actor: Id<Actor>,
) {
    mark_display_dirty(game, position);
    assert!(
        game.map.cell(position).actor.is_none(),
        "cannot place an actor on an occupied square"
    );
    game.map.cell_mut(position).actor = Some(actor);
    game.actors.get_mut(actor).position = position;
    services.run_actor_tag(game, actor, EffectTagId::EntityArrival.id());

    let (right_hand, left_hand) = game
        .actors
        .get(actor)
        .equipment
        .as_ref()
        .map(|slots| (slots.right_hand(), slots.left_hand()))
        .unwrap_or((None, None));
    if let Some(item) = right_hand {
        stamp_equipped_item(
            game,
            services,
            item,
            position,
            EffectTagId::EntityArrival.id(),
        );
    }
    if let Some(item) = left_hand.filter(|item| Some(*item) != right_hand) {
        stamp_equipped_item(
            game,
            services,
            item,
            position,
            EffectTagId::EntityArrival.id(),
        );
    }

    if !game.map_showing {
        return;
    }
    let hero = game
        .hero
        .expect("displayed cell placement requires the hero");
    let hero_position = game.actors.get(hero).position;
    if services.actor_is_visible_from(game, hero_position, actor)
        && services.position_is_in_view(game, position)
    {
        let style = if game.actors.get(actor).leader.is_some() || hero == actor {
            ActorDisplayStyle::Allied
        } else {
            ActorDisplayStyle::Hostile
        };
        let glyph = if game
            .actors
            .get(hero)
            .state_flags
            .contains(ActorStateFlags::CONFUSED)
        {
            CONFUSION_GLYPH_BASE.wrapping_add(
                u8::try_from(services.random_below(CONFUSION_GLYPH_COUNT))
                    .expect("confusion glyph roll fits in one byte"),
            )
        } else {
            game.actors.get(actor).glyph
        };
        services.draw_actor(game, position, glyph, style);
        let screen = &mut game.map.cell_mut(position).screen;
        screen.display_dirty = false;
        screen.glyph = game.actors.get(actor).glyph;
    }

    if game
        .actors
        .get(actor)
        .modes
        .contains(ActorModes::FLYING | ActorModes::LEVITATED)
    {
        return;
    }

    let mut floor_item = game.map.cell(position).floor_items;
    while let Some(item) = floor_item {
        let record = game.items.get(item);
        let effects = record.effects;
        floor_item = record.next;
        if hero == actor {
            services.run_effect_tag(game, effects, EffectTagId::MapField.id(), actor);
        }
        services.run_effect_tag(game, effects, EffectTagId::Arrival.id(), actor);
    }
    let field_effects = game.map.cell(position).effects;
    if field_effects.is_some() {
        if hero == actor {
            services.run_effect_tag(game, field_effects, EffectTagId::MapField.id(), actor);
        }
        services.run_effect_tag(game, field_effects, EffectTagId::Arrival.id(), actor);
    }
}

/// Set a square's kind word to 2 (image 0xB980; catalog MARK_SQUARE).  Every
/// recovered caller also supplies a level/context word, which this operation
/// does not need.
/// C: `cellrm.c::mark_square`.
// @c-function mark_square
pub fn mark_square(game: &mut GameState, position: Position) {
    game.map.cell_mut(position).terrain = TerrainKind::OCCUPIED;
}

/// Clear a square back to plain terrain (6), releasing any floor chain
/// first; solid squares (2) keep their terrain word.
/// C: `cellrm.c::reset_square`.
// @c-function reset_square
pub fn reset_square(pool: &mut PoolState, game: &mut GameState, position: Position) {
    if game.map.cell(position).floor_items.is_some() {
        remove_cell_object(pool, game, position);
    }
    if game.map.cell(position).terrain != TerrainKind::OCCUPIED {
        game.map.cell_mut(position).terrain = TerrainKind::PLAIN;
    }
}

/// Set a square's terrain word, releasing any floor chain first.
/// C: `cellrm.c::set_square_kind`.
// @c-function set_square_kind
pub fn set_square_kind(
    pool: &mut PoolState,
    game: &mut GameState,
    position: Position,
    terrain: TerrainKind,
) {
    if game.map.cell(position).floor_items.is_some() {
        remove_cell_object(pool, game, position);
    }
    game.map.cell_mut(position).terrain = terrain;
}

/// Release a square's floor chain back to the item/owner pool and free
/// its floor-table slot.
/// C: `cellrm.c::remove_cell_object`.
// @c-function remove_cell_object
pub fn remove_cell_object(pool: &mut PoolState, game: &mut GameState, position: Position) {
    let objects = game.map.cell_mut(position).floor_items.take();
    release_item_chain(pool, game, objects);
}

/// Recycle a square's record chain back to the pool and free its
/// record-table slot.
/// C: `cellrm.c::remove_map_cell_link`.
// @c-function remove_map_cell_link
pub fn remove_map_cell_link(pool: &mut PoolState, game: &mut GameState, position: Position) {
    let effects = game.map.cell_mut(position).effects.take();
    free_record_chain(pool, &mut game.effects, effects);
}

/// Unlink a record (and the bit-1-grouped records after it) from its
/// square's record list, fixing the list-table slot and freeing it
/// when the list empties; the same walk as remove_cell_link without
/// the pool release or the screen mark.
/// C: `cellrm.c::unlink_cell_link`.
// @c-function unlink_cell_link
pub fn unlink_cell_link(game: &mut GameState, record: Id<EffectRecord>, position: Position) {
    let tail = effect_span_tail(game, record);
    let previous = game.effects.get(record).previous;
    let after = game.effects.get(tail).next;
    if let Some(previous) = previous {
        game.effects.get_mut(previous).next = after;
    }
    if let Some(after) = after {
        game.effects.get_mut(after).previous = previous;
    }
    if game.map.cell(position).effects == Some(record) {
        game.map.cell_mut(position).effects = after;
    }
    game.effects.get_mut(tail).next = None;
    game.effects.get_mut(record).previous = None;
}

/// Detach an item chain from its square's floor list: mark the screen
/// cell changed, run the leaving actions (tag 0x3ee), then unlink the
/// item's span — bit-1-grouped records travel together, and when the
/// variant's descriptor flag 0x8000 is set the trailing in-pile items
/// (flag 0x10) go with it — fixing the floor-table slot and clearing
/// the detached records' squares.  "lmi1"/"lmi2" report a floor list
/// that is empty or does not contain the item.
/// C: `cellrm.c::detach_object_chain`.
// @c-function detach_object_chain
pub fn detach_object_chain(
    game: &mut GameState,
    services: &mut impl CellGameServices,
    record: Id<Item>,
) {
    let position = Position::new(game.items.get(record).row, game.items.get(record).column);
    mark_display_dirty(game, position);
    services.run_item_tag(game, record, EffectTagId::Departure.id());
    let head = game
        .map
        .cell(position)
        .floor_items
        .expect("cannot detach an item from an empty floor list");

    if head == record && game.items.get(record).next.is_none() {
        game.map.cell_mut(position).floor_items = None;
        let item = game.items.get_mut(record);
        item.row = 0;
        item.column = 0;
        return;
    }

    let mut tail = head;
    while tail != record {
        tail = game
            .items
            .get(tail)
            .next
            .expect("floor list does not contain the detached item");
    }
    let item = game.items.get(record);
    let descriptor =
        &game.item_catalog.kind(item.item_class, item.kind).variants[usize::from(item.variant)];
    if descriptor
        .flags
        .contains(ItemDescriptorFlags::ANCHORS_PILE_OR_STOPS_EFFECTS)
    {
        while let Some(next) = game.items.get(tail).next {
            if !game.items.get(next).flags.contains(ItemFlags::IN_PILE) {
                break;
            }
            tail = next;
            while game.items.get(tail).flags.contains(ItemFlags::CHAINED) {
                tail = game
                    .items
                    .get(tail)
                    .next
                    .expect("a chained pile item must have a follower");
            }
        }
    } else {
        while game.items.get(tail).flags.contains(ItemFlags::CHAINED) {
            tail = game
                .items
                .get(tail)
                .next
                .expect("a chained item must have a follower");
        }
    }

    let previous = game.items.get(record).previous;
    let after = game.items.get(tail).next;
    if let Some(after) = after {
        game.items.get_mut(after).previous = previous;
    }
    if head == record {
        game.map.cell_mut(position).floor_items = after;
    }
    if let Some(previous) = previous {
        game.items.get_mut(previous).next = after;
    }
    game.items.get_mut(tail).next = None;
    game.items.get_mut(record).previous = None;
    stamp_item_chain(game, Some(record), Position::default());
}

/// Take a creature down from its square: mark the screen cell changed,
/// run the leaving actions (tag 0x3ee) for it and its wielded items,
/// free the square's creature-table slot ("lmmx" when the slot does
/// not hold it) and zero the creature's square.  With the map up, a
/// seen in-view square is redrawn with what lies beneath — the shared_game_state.hero's
/// own coordinates are put back for the path test, then cleared
/// again.
/// C: `cellrm.c::detach_actor_from_cell`.
// @c-function detach_actor_from_cell
pub fn detach_actor_from_cell(
    game: &mut GameState,
    services: &mut impl CellGameServices,
    actor: Id<Actor>,
) {
    let position = game.actors.get(actor).position;
    mark_display_dirty(game, position);
    services.run_actor_tag(game, actor, EffectTagId::Departure.id());
    let (right_hand, left_hand) = game
        .actors
        .get(actor)
        .equipment
        .as_ref()
        .map(|slots| (slots.right_hand(), slots.left_hand()))
        .unwrap_or((None, None));
    if let Some(item) = right_hand {
        stamp_equipped_item(game, services, item, position, EffectTagId::Departure.id());
    }
    if let Some(item) = left_hand.filter(|item| Some(*item) != right_hand) {
        stamp_equipped_item(game, services, item, position, EffectTagId::Departure.id());
    }

    assert_eq!(
        game.map.cell(position).actor,
        Some(actor),
        "the square does not contain the detached actor"
    );
    game.map.cell_mut(position).actor = None;
    game.actors.get_mut(actor).position = Position::default();

    if !game.map_showing {
        return;
    }
    let hero = game
        .hero
        .expect("displayed cell detachment requires the hero");
    if hero == actor {
        game.actors.get_mut(actor).position = position;
    }
    if services.can_see_coordinate(game, hero, position)
        && services.position_is_in_view(game, position)
    {
        let glyph = services.map_cell_glyph(game, position);
        game.map.cell_mut(position).screen.glyph = glyph.character;
        services.draw_map_cell(game, position, glyph);
        game.map.cell_mut(position).screen.display_dirty = false;
    }
    if hero == actor {
        game.actors.get_mut(actor).position = Position::default();
    }
}

/// Remove and free the creature standing on a square: detach it from
/// the square, unlink it from the creature list, and release its
/// record back to the creature pool.
/// C: `cellrm.c::remove_creature_at`.
// @c-function remove_creature_at
pub fn remove_creature_at(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl CellGameServices,
    position: Position,
) {
    let Some(actor) = game.map.cell(position).actor else {
        return;
    };
    detach_actor_from_cell(game, services, actor);
    unlink_actor_from_world(game, actor);
    release_creature_record(pool, game, Some(actor));
}

fn terrain_matches(game: &GameState, row: i16, column: i16, kind: TerrainKind) -> bool {
    let position = Position::new(
        u8::try_from(row).expect("adjacent row remains on the map"),
        u8::try_from(column).expect("adjacent column remains on the map"),
    );
    let terrain = game.map.cell(position).terrain;
    terrain == kind || terrain == TerrainKind::WALL
}

/// Answer whether any square of the three-wide band two steps toward
/// `direction` has terrain equal to `kind` or to 8 (wall/carved).
/// Diagonal directions (1/3/7/9) test both the column band and the
/// row band; 2/8 test only the column band, 4/6 only the row band.
/// C: `cellrm.c::matching_cell_near_step`.
// @c-function matching_cell_near_step
pub fn matching_cell_near_step(
    game: &GameState,
    position: Position,
    direction: Direction,
    kind: TerrainKind,
) -> bool {
    let row = i16::from(position.row);
    let column = i16::from(position.column);
    let row_offset = direction.row_step() * 2;
    let column_offset = direction.column_step() * 2;
    let column_band =
        || (-1..=1).any(|delta| terrain_matches(game, row + delta, column + column_offset, kind));
    let row_band =
        || (-1..=1).any(|delta| terrain_matches(game, row + row_offset, column + delta, kind));
    if direction.is_diagonal() {
        column_band() || row_band()
    } else if direction.is_vertical() {
        column_band()
    } else {
        row_band()
    }
}

/// Null every slot of the record-, floor- and creature-list tables.
/// C: `cellrm.c::clear_square_list_tables`.
// @c-function clear_square_list_tables
pub fn clear_square_list_tables(game: &mut GameState) {
    game.map.clear_list_heads();
}

fn coordinate_is_in_map_range(row: GameInt, column: GameInt) -> bool {
    (FIRST_INTERIOR_COORDINATE..=LAST_MAP_ROW).contains(&row)
        && (FIRST_INTERIOR_COORDINATE..=LAST_MAP_COLUMN).contains(&column)
}

fn position_in_bounds(row: GameInt, column: GameInt) -> bool {
    (FIRST_INTERIOR_COORDINATE..=LAST_INTERIOR_ROW).contains(&row)
        && (FIRST_INTERIOR_COORDINATE..=LAST_INTERIOR_COLUMN).contains(&column)
}

fn checked_position(game: &GameState, row: GameInt, column: GameInt) -> Option<Position> {
    let position = Position::new(u8::try_from(row).ok()?, u8::try_from(column).ok()?);
    game.map.contains(position).then_some(position)
}

/// Answer whether a square can take a placed thing: rows 1..99 and
/// columns 1..49 only; terrain 3 and 8 block unless an open door occupies the
/// square, an occupying creature blocks, and so does any non-open-door floor
/// item bearing a blocks-placement effect.
/// C: `cellrm.c::cell_accepts_object`.
// @c-function cell_accepts_object
pub fn cell_accepts_object(game: &GameState, row: GameInt, column: GameInt) -> bool {
    if !coordinate_is_in_map_range(row, column) {
        return false;
    }
    let Some(position) = checked_position(game, row, column) else {
        return false;
    };
    let cell = game.map.cell(position);
    (!matches!(cell.terrain, TerrainKind::WALLED | TerrainKind::WALL)
        || item_chain_has_open_door(game, cell.floor_items))
        && cell.actor.is_none()
        && !item_chain_has_blocker(game, cell.floor_items)
}

/// Answer whether sight passes a square: bounds and terrain as above, with an
/// open door overriding the wall tile beneath it; blocking floor items and
/// cell effects stop the ray.
/// C: `cellrm.c::cell_transmits_sight`.
// @c-function cell_transmits_sight
pub fn cell_transmits_sight(game: &GameState, row: GameInt, column: GameInt) -> bool {
    if !coordinate_is_in_map_range(row, column) {
        return false;
    }
    let Some(position) = checked_position(game, row, column) else {
        return false;
    };
    let cell = game.map.cell(position);
    (!matches!(cell.terrain, TerrainKind::WALLED | TerrainKind::WALL)
        || item_chain_has_open_door(game, cell.floor_items))
        && !item_chain_has_blocker(game, cell.floor_items)
        && game
            .effects
            .find_by_kind(cell.effects, EffectKindId::BlocksCell.id())
            .is_none()
}

fn random_open_position(
    game: &GameState,
    services: &mut impl CellGameServices,
    require_no_actor: bool,
) -> Position {
    loop {
        let row = services.random_below(INTERIOR_ROW_CHOICES);
        let column = services.random_below(INTERIOR_COLUMN_CHOICES);
        if !position_in_bounds(row, column) {
            continue;
        }
        let position = checked_position(game, row, column)
            .expect("the game map contains every recovered interior coordinate");
        let cell = game.map.cell(position);
        if cell.terrain != TerrainKind::OCCUPIED {
            continue;
        }
        if require_no_actor && cell.actor.is_some() {
            continue;
        }
        if item_chain_has_blocker(game, cell.floor_items) {
            continue;
        }
        return position;
    }
}

/// Stand a creature on the given square when it names one and no
/// creature holds it; otherwise roll random in-bounds squares until
/// one is open floor (terrain 2), free of creatures, and free of
/// kind-0x45c floor items, and stand it there.
/// C: `cellrm.c::place_cell_payload`.
// @c-function place_cell_payload
pub fn place_cell_payload(
    game: &mut GameState,
    services: &mut impl CellGameServices,
    requested: Option<Position>,
    actor: Id<Actor>,
) -> Position {
    let selected = requested
        .filter(|position| position.row != 0 && position.column != 0)
        .filter(|position| game.map.cell(*position).actor.is_none())
        .unwrap_or_else(|| random_open_position(game, services, true));
    add_actor_to_cell(game, services, selected, actor);
    selected
}

/// Put an item down at the given square, or — when none is named —
/// at a random in-bounds open-floor square (terrain 2) free of
/// kind-0x45c (blocks-placement) floor items; stamps the item's
/// square and attaches it to the floor list, which runs its arrival
/// actions.
/// C: `cellrm.c::place_on_map`.
// @c-function place_on_map
pub fn place_on_map(
    game: &mut GameState,
    services: &mut impl CellGameServices,
    requested: Option<Position>,
    object: Option<Id<Item>>,
) -> Option<Position> {
    place_on_map_with_actor_policy(game, services, requested, object, false)
}

/// Put an item on an actor-free square. Campaign fixtures use this stricter
/// placement so a staircase remains a valid arrival point instead of being
/// hidden underneath a generated monster.
pub fn place_on_unoccupied_map(
    game: &mut GameState,
    services: &mut impl CellGameServices,
    requested: Option<Position>,
    object: Option<Id<Item>>,
) -> Option<Position> {
    place_on_map_with_actor_policy(game, services, requested, object, true)
}

fn place_on_map_with_actor_policy(
    game: &mut GameState,
    services: &mut impl CellGameServices,
    requested: Option<Position>,
    object: Option<Id<Item>>,
    require_no_actor: bool,
) -> Option<Position> {
    let object = object?;
    let selected = requested
        .filter(|position| position.row != 0 && position.column != 0)
        .filter(|position| !require_no_actor || game.map.cell(*position).actor.is_none())
        .unwrap_or_else(|| random_open_position(game, services, require_no_actor));
    let item = game.items.get_mut(object);
    item.row = selected.row;
    item.column = selected.column;
    add_object_chain_to_cell(game, services, selected, Some(object));
    Some(selected)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{
        test_catalog_slice, test_item_classes, ItemCatalog, ItemKind, ItemVariant, MapGrid,
    };
    use std::collections::VecDeque;

    #[derive(Default)]
    struct TestServices {
        random: VecDeque<GameInt>,
        item_tags: Vec<(Id<Item>, EffectTag)>,
        actor_tags: Vec<(Id<Actor>, EffectTag)>,
        effect_tags: Vec<(Option<Id<EffectRecord>>, EffectTag, Id<Actor>)>,
        actor_draws: Vec<(Position, u8, ActorDisplayStyle)>,
        cell_draws: Vec<(Position, RenderedGlyph)>,
        actor_visible: bool,
        coordinate_visible: bool,
        in_view: bool,
        map_glyph: RenderedGlyph,
    }

    impl RandomSource for TestServices {
        fn random_below(&mut self, upper: GameInt) -> GameInt {
            let value = self.random.pop_front().expect("test random result");
            assert!((1..=upper).contains(&value));
            value
        }
    }

    impl CellGameServices for TestServices {
        fn run_item_tag(&mut self, _game: &mut GameState, first_item: Id<Item>, tag: EffectTag) {
            self.item_tags.push((first_item, tag));
        }

        fn run_actor_tag(&mut self, _game: &mut GameState, actor: Id<Actor>, tag: EffectTag) {
            self.actor_tags.push((actor, tag));
        }

        fn run_effect_tag(
            &mut self,
            _game: &mut GameState,
            effects: Option<Id<EffectRecord>>,
            tag: EffectTag,
            actor: Id<Actor>,
        ) {
            self.effect_tags.push((effects, tag, actor));
        }

        fn actor_is_visible_from(
            &mut self,
            _game: &GameState,
            _viewer_position: Position,
            _actor: Id<Actor>,
        ) -> bool {
            self.actor_visible
        }

        fn can_see_coordinate(
            &mut self,
            _game: &GameState,
            _viewer: Id<Actor>,
            _position: Position,
        ) -> bool {
            self.coordinate_visible
        }

        fn position_is_in_view(&mut self, _game: &GameState, _position: Position) -> bool {
            self.in_view
        }

        fn map_cell_glyph(&mut self, _game: &GameState, _position: Position) -> RenderedGlyph {
            self.map_glyph
        }

        fn draw_actor(
            &mut self,
            _game: &GameState,
            position: Position,
            glyph: u8,
            style: ActorDisplayStyle,
        ) {
            self.actor_draws.push((position, glyph, style));
        }

        fn draw_map_cell(&mut self, _game: &GameState, position: Position, glyph: RenderedGlyph) {
            self.cell_draws.push((position, glyph));
        }
    }

    fn game_with_map(rows: usize, columns: usize) -> GameState {
        GameState {
            map: MapGrid::new(rows, columns),
            ..GameState::default()
        }
    }

    fn link_effects(game: &mut GameState, records: &[(Id<EffectRecord>, u16)]) {
        for (index, (record, flags)) in records.iter().copied().enumerate() {
            let previous = index.checked_sub(1).map(|index| records[index].0);
            let next = records.get(index + 1).map(|entry| entry.0);
            let value = game.effects.get_mut(record);
            value.previous = previous;
            value.next = next;
            value.flags.0 = flags;
        }
    }

    fn link_items(game: &mut GameState, records: &[Id<Item>]) {
        for (index, record) in records.iter().copied().enumerate() {
            let previous = index.checked_sub(1).map(|index| records[index]);
            let next = records.get(index + 1).copied();
            let value = game.items.get_mut(record);
            value.previous = previous;
            value.next = next;
        }
    }

    #[test]
    fn cell_effect_spans_unlink_and_recycle_as_one_group() {
        let mut game = game_with_map(4, 4);
        let mut pool = PoolState::default();
        let first = game.effects.insert(EffectRecord::default());
        let follower = game.effects.insert(EffectRecord::default());
        let after = game.effects.insert(EffectRecord::default());
        link_effects(
            &mut game,
            &[(first, EffectFlags::CHAINED), (follower, 0), (after, 0)],
        );
        let position = Position::new(1, 1);
        game.map.cell_mut(position).effects = Some(first);

        assert!(remove_cell_link(
            &mut pool,
            &mut game,
            position,
            Some(first)
        ));

        assert_eq!(game.map.cell(position).effects, Some(after));
        assert_eq!(game.effects.get(after).previous, None);
        assert_eq!(pool.freed_record_count(), 2);
        assert!(game.map.cell(position).screen.display_dirty);
    }

    #[test]
    fn effect_and_item_attachment_prepends_complete_chains() {
        let mut game = game_with_map(4, 4);
        let mut services = TestServices::default();
        let position = Position::new(2, 2);
        let old_effect = game.effects.insert(EffectRecord::default());
        let first_effect = game.effects.insert(EffectRecord::default());
        let last_effect = game.effects.insert(EffectRecord::default());
        link_effects(
            &mut game,
            &[(first_effect, EffectFlags::CHAINED), (last_effect, 0)],
        );
        game.map.cell_mut(position).effects = Some(old_effect);
        add_node_chain_to_cell(&mut game, position, first_effect);
        assert_eq!(game.effects.get(last_effect).next, Some(old_effect));
        assert_eq!(game.effects.get(old_effect).previous, Some(last_effect));

        let old_item = game.items.insert(Item::default());
        let first_item = game.items.insert(Item::default());
        let last_item = game.items.insert(Item::default());
        link_items(&mut game, &[first_item, last_item]);
        game.map.cell_mut(position).floor_items = Some(old_item);
        add_object_chain_to_cell(&mut game, &mut services, position, Some(first_item));
        assert_eq!(game.items.get(last_item).next, Some(old_item));
        assert_eq!(game.items.get(old_item).previous, Some(last_item));
        assert_eq!(game.items.get(first_item).row, position.row);
        assert_eq!(game.items.get(last_item).column, position.column);
        assert_eq!(
            services.item_tags,
            [(first_item, EffectTagId::EntityArrival.id())]
        );
    }

    #[test]
    fn actor_attachment_runs_equipment_and_ground_arrival_behavior() {
        let mut game = game_with_map(4, 4);
        game.map_showing = true;
        let floor_effect = game.effects.insert(EffectRecord::default());
        let floor_item = game.items.insert(Item {
            effects: Some(floor_effect),
            ..Item::default()
        });
        let field_effect = game.effects.insert(EffectRecord::default());
        let weapon = game.items.insert(Item::default());
        let mut equipment = crate::model::EquipmentSlots::default();
        equipment.set_right_hand(Some(weapon));
        equipment.set_left_hand(Some(weapon));
        let actor = game.actors.insert(Actor {
            equipment: Some(equipment),
            glyph: b'@',
            ..Actor::default()
        });
        game.hero = Some(actor);
        game.actors
            .get_mut(actor)
            .state_flags
            .insert(ActorStateFlags::CONFUSED);
        let position = Position::new(1, 1);
        game.map.cell_mut(position).floor_items = Some(floor_item);
        game.map.cell_mut(position).effects = Some(field_effect);
        let mut services = TestServices {
            random: VecDeque::from([3]),
            actor_visible: true,
            in_view: true,
            ..TestServices::default()
        };

        add_actor_to_cell(&mut game, &mut services, position, actor);

        assert_eq!(game.map.cell(position).actor, Some(actor));
        assert_eq!(game.actors.get(actor).position, position);
        assert_eq!(
            services.actor_tags,
            [(actor, EffectTagId::EntityArrival.id())]
        );
        assert_eq!(
            services.item_tags,
            [(weapon, EffectTagId::EntityArrival.id())]
        );
        assert_eq!(
            services.actor_draws,
            [(
                position,
                CONFUSION_GLYPH_BASE + 3,
                ActorDisplayStyle::Allied
            )]
        );
        assert_eq!(game.map.cell(position).screen.glyph, b'@');
        assert!(!game.map.cell(position).screen.display_dirty);
        assert_eq!(
            services.effect_tags,
            [
                (Some(floor_effect), EffectTagId::MapField.id(), actor),
                (Some(floor_effect), EffectTagId::Arrival.id(), actor),
                (Some(field_effect), EffectTagId::MapField.id(), actor),
                (Some(field_effect), EffectTagId::Arrival.id(), actor),
            ]
        );
    }

    #[test]
    fn detached_item_group_preserves_surrounding_floor_links() {
        let mut game = game_with_map(4, 4);
        game.item_catalog = ItemCatalog {
            classes: test_item_classes(vec![vec![ItemKind {
                variants: test_catalog_slice(vec![ItemVariant::default()]),
                ..ItemKind::default()
            }]]),
            ..ItemCatalog::default()
        };
        let before = game.items.insert(Item::default());
        let first = game.items.insert(Item {
            flags: ItemFlags(ItemFlags::CHAINED),
            ..Item::default()
        });
        let follower = game.items.insert(Item::default());
        let after = game.items.insert(Item::default());
        link_items(&mut game, &[before, first, follower, after]);
        let position = Position::new(2, 1);
        stamp_item_chain(&mut game, Some(before), position);
        game.map.cell_mut(position).floor_items = Some(before);
        let mut services = TestServices::default();

        detach_object_chain(&mut game, &mut services, first);

        assert_eq!(game.map.cell(position).floor_items, Some(before));
        assert_eq!(game.items.get(before).next, Some(after));
        assert_eq!(game.items.get(after).previous, Some(before));
        assert_eq!(game.items.get(first).next, Some(follower));
        assert_eq!(game.items.get(follower).next, None);
        assert_eq!(game.items.get(first).position(), Position::default());
        assert_eq!(game.items.get(follower).position(), Position::default());
        assert_eq!(services.item_tags, [(first, EffectTagId::Departure.id())]);
    }

    #[test]
    fn actor_detachment_redraws_the_revealed_square() {
        let mut game = game_with_map(4, 4);
        game.map_showing = true;
        let actor = game.actors.insert(Actor {
            position: Position::new(1, 2),
            glyph: b'g',
            ..Actor::default()
        });
        game.hero = Some(actor);
        game.map.cell_mut(Position::new(1, 2)).actor = Some(actor);
        let expected = RenderedGlyph {
            character: b'.',
            colour: 7,
        };
        let mut services = TestServices {
            coordinate_visible: true,
            in_view: true,
            map_glyph: expected,
            ..TestServices::default()
        };

        detach_actor_from_cell(&mut game, &mut services, actor);

        let position = Position::new(1, 2);
        assert_eq!(game.map.cell(position).actor, None);
        assert_eq!(game.actors.get(actor).position, Position::default());
        assert_eq!(services.actor_tags, [(actor, EffectTagId::Departure.id())]);
        assert_eq!(services.cell_draws, [(position, expected)]);
        assert_eq!(game.map.cell(position).screen.glyph, b'.');
        assert!(!game.map.cell(position).screen.display_dirty);
    }

    #[test]
    fn square_teardown_releases_each_semantic_record_family() {
        let mut game = game_with_map(4, 4);
        let mut pool = PoolState::default();
        let position = Position::new(1, 1);
        let item = game.items.insert(Item::default());
        let effect = game.effects.insert(EffectRecord::default());
        game.map.cell_mut(position).floor_items = Some(item);
        game.map.cell_mut(position).effects = Some(effect);
        game.map.cell_mut(position).terrain = TerrainKind::WALLED;

        set_square_kind(&mut pool, &mut game, position, TerrainKind::WALL);
        remove_map_cell_link(&mut pool, &mut game, position);

        assert_eq!(game.map.cell(position).floor_items, None);
        assert_eq!(game.map.cell(position).effects, None);
        assert_eq!(game.map.cell(position).terrain, TerrainKind::WALL);
        assert_eq!(pool.released_item_count(), 1);
        assert_eq!(pool.freed_record_count(), 1);
        mark_square(&mut game, position);
        reset_square(&mut pool, &mut game, position);
        assert_eq!(game.map.cell(position).terrain, TerrainKind::OCCUPIED);
    }

    #[test]
    fn occupancy_and_sight_apply_the_recovered_distinct_rules() {
        let mut game = game_with_map(100, 50);
        let position = Position::new(10, 10);
        game.map.cell_mut(position).terrain = TerrainKind::PLAIN;
        assert!(cell_accepts_object(&game, 10, 10));
        assert!(cell_transmits_sight(&game, 10, 10));

        let actor = game.actors.insert(Actor::default());
        game.map.cell_mut(position).actor = Some(actor);
        assert!(!cell_accepts_object(&game, 10, 10));
        assert!(cell_transmits_sight(&game, 10, 10));
        game.map.cell_mut(position).actor = None;

        let blocker = game.effects.insert(EffectRecord {
            kind: EffectKindId::BlocksCell.id(),
            ..EffectRecord::default()
        });
        let item = game.items.insert(Item {
            effects: Some(blocker),
            ..Item::default()
        });
        game.map.cell_mut(position).floor_items = Some(item);
        assert!(!cell_accepts_object(&game, 10, 10));
        assert!(!cell_transmits_sight(&game, 10, 10));
        game.map.cell_mut(position).floor_items = None;
        game.map.cell_mut(position).effects = Some(blocker);
        assert!(cell_accepts_object(&game, 10, 10));
        assert!(!cell_transmits_sight(&game, 10, 10));
        assert!(!cell_transmits_sight(&game, 0, 10));
    }

    #[test]
    fn an_open_door_overrides_its_wall_tile_and_stale_blocker() {
        let mut classes = vec![Vec::new(); 10];
        classes[ItemClass::TerrainAndFixtures as usize] = vec![ItemKind {
            variants: test_catalog_slice(vec![ItemVariant::default()]),
            capabilities: ItemKindCapabilities::DOOR,
            ..ItemKind::default()
        }];
        let mut game = game_with_map(100, 50);
        game.item_catalog = ItemCatalog {
            classes: test_item_classes(classes),
            ..ItemCatalog::default()
        };
        let open = game.effects.insert(EffectRecord {
            kind: EffectKindId::Container.id(),
            ..EffectRecord::default()
        });
        let stale_blocker = game.effects.insert(EffectRecord {
            kind: EffectKindId::BlocksCell.id(),
            previous: Some(open),
            ..EffectRecord::default()
        });
        game.effects.get_mut(open).next = Some(stale_blocker);
        let position = Position::new(10, 10);
        let door = game.items.insert(Item {
            item_class: ItemClass::TerrainAndFixtures as u8,
            kind: 0,
            effects: Some(open),
            row: position.row,
            column: position.column,
            ..Item::default()
        });
        let cell = game.map.cell_mut(position);
        cell.terrain = TerrainKind::WALL;
        cell.floor_items = Some(door);

        assert!(cell_accepts_object(&game, 10, 10));
        assert!(cell_transmits_sight(&game, 10, 10));

        game.effects.get_mut(open).kind = EffectKindId::ClosedContainer.id();
        assert!(!cell_accepts_object(&game, 10, 10));
        assert!(!cell_transmits_sight(&game, 10, 10));
    }

    #[test]
    fn adjacent_band_test_uses_the_recovered_numpad_step_tables() {
        let mut game = game_with_map(20, 20);
        let origin = Position::new(10, 10);
        game.map.cell_mut(Position::new(12, 9)).terrain = TerrainKind(17);
        assert!(matching_cell_near_step(
            &game,
            origin,
            Direction::East,
            TerrainKind(17)
        ));
        assert!(!matching_cell_near_step(
            &game,
            origin,
            Direction::West,
            TerrainKind(17)
        ));
        game.map.cell_mut(Position::new(9, 8)).terrain = TerrainKind::WALL;
        assert!(matching_cell_near_step(
            &game,
            origin,
            Direction::NorthWest,
            TerrainKind(23)
        ));
    }

    #[test]
    fn random_placement_retries_boundary_terrain_actor_and_blockers() {
        let mut game = game_with_map(100, 50);
        let actor = game.actors.insert(Actor::default());
        let item = game.items.insert(Item::default());
        let actor_position = Position::new(3, 4);
        let item_position = Position::new(5, 6);
        game.map.cell_mut(actor_position).terrain = TerrainKind::OCCUPIED;
        game.map.cell_mut(item_position).terrain = TerrainKind::OCCUPIED;
        let occupied_actor = game.actors.insert(Actor::default());
        game.map.cell_mut(Position::new(2, 2)).terrain = TerrainKind::OCCUPIED;
        game.map.cell_mut(Position::new(2, 2)).actor = Some(occupied_actor);
        let mut actor_services = TestServices {
            random: VecDeque::from([99, 49, 2, 2, 3, 4]),
            ..TestServices::default()
        };
        assert_eq!(
            place_cell_payload(&mut game, &mut actor_services, None, actor),
            actor_position
        );

        let mut item_services = TestServices {
            random: VecDeque::from([5, 6]),
            ..TestServices::default()
        };
        assert_eq!(
            place_on_map(&mut game, &mut item_services, None, Some(item)),
            Some(item_position)
        );
        assert_eq!(game.map.cell(item_position).floor_items, Some(item));
    }

    #[test]
    fn unoccupied_placement_never_hides_a_stair_under_an_actor() {
        let mut game = game_with_map(100, 50);
        let occupied_position = Position::new(2, 2);
        let free_position = Position::new(3, 4);
        let actor = game.actors.insert(Actor {
            position: occupied_position,
            ..Actor::default()
        });
        let occupied_cell = game.map.cell_mut(occupied_position);
        occupied_cell.terrain = TerrainKind::OCCUPIED;
        occupied_cell.actor = Some(actor);
        game.map.cell_mut(free_position).terrain = TerrainKind::OCCUPIED;
        let stair = game.items.insert(Item::default());
        let mut services = TestServices {
            random: VecDeque::from([2, 2, 3, 4]),
            ..TestServices::default()
        };

        assert_eq!(
            place_on_unoccupied_map(&mut game, &mut services, None, Some(stair)),
            Some(free_position)
        );
        assert_eq!(game.map.cell(occupied_position).actor, Some(actor));
        assert_eq!(game.map.cell(occupied_position).floor_items, None);
        assert_eq!(game.map.cell(free_position).floor_items, Some(stair));
    }

    #[test]
    fn list_table_clear_and_creature_removal_clear_live_map_ownership() {
        let mut game = game_with_map(4, 4);
        let mut pool = PoolState::default();
        let mut services = TestServices::default();
        let position = Position::new(1, 1);
        let actor = game.actors.insert(Actor {
            position,
            ..Actor::default()
        });
        game.creature_head = Some(actor);
        game.map.cell_mut(position).actor = Some(actor);

        remove_creature_at(&mut pool, &mut game, &mut services, position);
        assert_eq!(game.creature_head, None);
        assert_eq!(pool.released_creature_count(), 1);

        let item = game.items.insert(Item::default());
        let effect = game.effects.insert(EffectRecord::default());
        game.map.cell_mut(position).floor_items = Some(item);
        game.map.cell_mut(position).effects = Some(effect);
        clear_square_list_tables(&mut game);
        assert_eq!(game.map.cell(position).floor_items, None);
        assert_eq!(game.map.cell(position).effects, None);
        assert_eq!(game.map.cell(position).actor, None);
    }
}
