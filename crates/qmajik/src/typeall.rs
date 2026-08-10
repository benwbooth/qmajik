//! Direct translation of `recomp/source/typeall.c`.
//!
//! This unit owns direction/path classification and definition-driven action
//! expansion. Master-definition handler numbers stay typed selectors: the
//! final game composition dispatches them without rebuilding C function
//! pointer tables or indexing serialized bytes.

use crate::catalog_symbols::{ActionId, EffectKindId, EffectTagId};
use crate::cellrm::{
    add_node_chain_to_cell, cell_transmits_sight, remove_cell_link, CellGameServices, RenderedGlyph,
};
use crate::commands::CommandGameServices;
use crate::model::{
    action_definition_from_record_kind, ActionDefinitionFlags, Actor, ActorAttribute, ActorModes,
    ActorStateFlags, Direction, EffectFlags, EffectRecord, GameInt, GameState, GameWord, Id, Item,
    ItemFlags, Position, TerrainGlyph, TerrainKind,
};
use crate::navall::{left_turn, right_turn};
use crate::platform::{GameKey, SoundEffect};
use crate::poolmem::{allocate_pool_record, free_record_chain, PoolState};

const FIRST_INTERIOR_COORDINATE: GameInt = 1;
const LAST_INTERIOR_ROW: GameInt = 98;
const LAST_INTERIOR_COLUMN: GameInt = 48;
const LAST_MAP_ROW: GameInt = 99;
const LAST_MAP_COLUMN: GameInt = 49;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Entity category supplied to a definition handler.
///
/// The DOS dispatcher accepted an untyped pointer. Keeping the three legal
/// target shapes explicit prevents actor, item, and map coordinates from being
/// accidentally interchanged by native callers.
pub enum ActionTarget {
    /// Apply the definition to an actor record.
    Actor(Id<Actor>),
    /// Apply the definition to an item record.
    Item(Id<Item>),
    /// Apply the definition to a dungeon-map coordinate.
    Position(Position),
}

/// Cross-unit and host behavior called by the recovered type/action system.
/// Definition handler numbers remain data and are dispatched explicitly by
/// the final composition instead of being cast to native function pointers.
pub trait TypeGameServices: CommandGameServices {
    /// Dispatch definition handler.
    fn dispatch_definition_handler(
        &mut self,
        game: &mut GameState,
        handler: GameInt,
        target: ActionTarget,
        source: Id<EffectRecord>,
    ) -> GameInt;
    /// Draw effect glyph.
    fn draw_effect_glyph(&mut self, game: &GameState, position: Position, glyph: u8);
    /// Resolve record position.
    fn resolve_record_position(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
    ) -> Option<Position>;
    /// Report whether a key is waiting without blocking the scheduler.
    fn keyboard_key_ready(&mut self) -> bool;
    /// Recenter or scroll the map viewport after movement in `direction`.
    fn adjust_scrolling_view(
        &mut self,
        game: &mut GameState,
        actor: Id<Actor>,
        direction: Option<Direction>,
        mode: GameInt,
    ) -> bool;
}

fn stepped(position: Position, direction: Direction) -> Option<Position> {
    let row = GameInt::from(position.row) + direction.row_step();
    let column = GameInt::from(position.column) + direction.column_step();
    (0..=LAST_MAP_ROW)
        .contains(&row)
        .then_some(())
        .and_then(|()| (0..=LAST_MAP_COLUMN).contains(&column).then_some(()))
        .map(|()| Position::new(row as u8, column as u8))
}

fn opposite(direction: Direction) -> Direction {
    match direction {
        Direction::SouthWest => Direction::NorthEast,
        Direction::South => Direction::North,
        Direction::SouthEast => Direction::NorthWest,
        Direction::West => Direction::East,
        Direction::East => Direction::West,
        Direction::NorthWest => Direction::SouthEast,
        Direction::North => Direction::South,
        Direction::NorthEast => Direction::SouthWest,
    }
}

/// Count the piles on an item chain: records whose flag word has the
/// low bit set belong to the pile started by the record before them.
/// C: `typeall.c::count_link_groups`.
// @c-function count_link_groups
pub fn count_link_groups(game: &GameState, mut item: Option<Id<Item>>) -> usize {
    let mut groups = 0;
    while let Some(current) = item {
        groups += 1;
        item = Some(current);
        while let Some(chained) = item {
            if !game.items.get(chained).flags.contains(ItemFlags::CHAINED) {
                break;
            }
            item = game.items.get(chained).next;
        }
        if let Some(unchained) = item {
            item = game.items.get(unchained).next;
        }
    }
    groups
}

/// Count the neighbours of a kind-2 square whose own kind word is 2,
/// walking the eight directions in ring order.
/// C: `typeall.c::count_adjacent_kind_two`.
// @c-function count_adjacent_kind_two
pub fn count_adjacent_kind_two(game: &GameState, position: Position) -> usize {
    if game.map.cell(position).terrain != TerrainKind::OCCUPIED {
        return 0;
    }
    let mut direction = Direction::SouthWest;
    let mut count = 0;
    for _ in 0..8 {
        if stepped(position, direction)
            .is_some_and(|neighbor| game.map.cell(neighbor).terrain == TerrainKind::OCCUPIED)
        {
            count += 1;
        }
        direction = left_turn(direction);
    }
    count
}

/// Test the four recovered kind transitions that qualify an action pair.
/// C: `typeall.c::has_four_kind_transitions`.
// @c-function has_four_kind_transitions
pub fn has_four_kind_transitions(game: &GameState, position: Position) -> bool {
    const REQUIRED_TRANSITIONS: usize = 4;
    if game.map.cell(position).terrain != TerrainKind::OCCUPIED {
        return false;
    }
    let mut direction = Direction::SouthWest;
    let mut transitions = 0;
    for _ in 0..8 {
        let next_direction = left_turn(direction);
        let first = stepped(position, direction)
            .map(|neighbor| game.map.cell(neighbor).terrain)
            .unwrap_or_default();
        let second = stepped(position, next_direction)
            .map(|neighbor| game.map.cell(neighbor).terrain)
            .unwrap_or_default();
        let first_wall = matches!(first, TerrainKind::WALLED | TerrainKind::WALL);
        let second_wall = matches!(second, TerrainKind::WALLED | TerrainKind::WALL);
        if (first == TerrainKind::OCCUPIED && second_wall)
            || (second == TerrainKind::OCCUPIED && first_wall)
        {
            transitions += 1;
        }
        direction = next_direction;
    }
    transitions == REQUIRED_TRANSITIONS
}

/// Test whether either of the two candidate directions is open.
/// C: `typeall.c::has_two_open_directions`.
// @c-function has_two_open_directions
pub fn has_two_open_directions(game: &GameState, position: Position, direction: Direction) -> bool {
    let tests = [
        Some(position),
        stepped(position, direction),
        stepped(position, opposite(direction)),
    ];
    tests
        .into_iter()
        .flatten()
        .filter(|position| has_four_kind_transitions(game, *position))
        .count()
        >= 2
}

/// Clamp a map row to the 0..99 grid.
/// C: `typeall.c::clamp_map_row`.
// @c-function clamp_map_row
pub fn clamp_map_row(row: GameInt) -> u8 {
    row.clamp(0, LAST_MAP_ROW) as u8
}

/// Clamp a map column to the 0..49 grid.
/// C: `typeall.c::clamp_map_column`.
// @c-function clamp_map_column
pub fn clamp_map_column(column: GameInt) -> u8 {
    column.clamp(0, LAST_MAP_COLUMN) as u8
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Dominant axis used to rasterize an effect path through integer grid cells.
enum LineShape {
    /// Row and column advance together by one cell.
    Diagonal,
    /// Row is fixed and only the column changes.
    SingleRow,
    /// Column is fixed and only the row changes.
    SingleColumn,
    /// Columns advance one at a time while the line equation derives rows.
    ColumnMajor,
    /// Rows advance one at a time while the line equation derives columns.
    RowMajor,
}

#[derive(Clone, Copy, Debug)]
/// Integer line equation and cursor rules for marking an effect trajectory.
struct LineStepper {
    /// Destination row used by [`LineStepper::reached`].
    target_row: GameInt,
    /// Destination column used by [`LineStepper::reached`].
    target_column: GameInt,
    /// Signed row distance from the original start to target.
    original_row_delta: GameInt,
    /// Signed column distance from the original start to target.
    original_column_delta: GameInt,
    /// Unit row movement toward the target.
    row_step: GameInt,
    /// Unit column movement toward the target.
    column_step: GameInt,
    /// Constant term of the recovered integer line equation.
    line_constant: GameInt,
    /// Axis strategy that avoids division for straight and diagonal lines.
    shape: LineShape,
}

impl LineStepper {
    fn new(start: Position, target: Position) -> Self {
        let row_delta = GameInt::from(target.row) - GameInt::from(start.row);
        let column_delta = GameInt::from(target.column) - GameInt::from(start.column);
        let row_magnitude = row_delta.abs();
        let column_magnitude = column_delta.abs();
        let shape = if row_magnitude == 0 {
            LineShape::SingleRow
        } else if column_magnitude == 0 {
            LineShape::SingleColumn
        } else if row_magnitude == column_magnitude {
            LineShape::Diagonal
        } else if column_magnitude > row_magnitude {
            LineShape::ColumnMajor
        } else {
            LineShape::RowMajor
        };
        Self {
            target_row: GameInt::from(target.row),
            target_column: GameInt::from(target.column),
            original_row_delta: row_delta,
            original_column_delta: column_delta,
            row_step: if row_delta > 0 { 1 } else { -1 },
            column_step: if column_delta > 0 { 1 } else { -1 },
            line_constant: -(GameInt::from(start.row) * column_delta)
                + GameInt::from(start.column) * row_delta,
            shape,
        }
    }

    fn advance(self, position: Position) -> Position {
        let mut row = GameInt::from(position.row);
        let mut column = GameInt::from(position.column);
        match self.shape {
            LineShape::Diagonal => {
                row += self.row_step;
                column += self.column_step;
            }
            LineShape::SingleRow => column += self.column_step,
            LineShape::SingleColumn => row += self.row_step,
            LineShape::ColumnMajor => {
                column += self.column_step;
                row = (self.line_constant - column * self.original_row_delta)
                    / -self.original_column_delta;
            }
            LineShape::RowMajor => {
                row += self.row_step;
                column = (row * self.original_column_delta + self.line_constant)
                    / self.original_row_delta;
            }
        }
        Position::new(row as u8, column as u8)
    }

    fn reached(self, position: Position) -> bool {
        GameInt::from(position.row) == self.target_row
            && GameInt::from(position.column) == self.target_column
    }
}

/// Mark bit 2 of every screen-grid square along the line from the start
/// toward the target, stopping at blocking terrain: kinds 3 and 8, or
/// kind 8 only when pass_kind_three is set.  The area and spread passes
/// later process and clear the marked squares.
/// C: `typeall.c::mark_line_path`.
// @c-function mark_line_path
pub fn mark_line_path(
    game: &mut GameState,
    start: Position,
    target: Position,
    pass_walled_terrain: bool,
) {
    let stepper = LineStepper::new(start, target);
    let mut position = start;
    game.map.cell_mut(position).screen.effect_marked = true;
    while !stepper.reached(position) {
        position = stepper.advance(position);
        game.map.cell_mut(position).screen.effect_marked = true;
        let terrain = game.map.cell(position).terrain;
        if if pass_walled_terrain {
            terrain == TerrainKind::WALL
        } else {
            matches!(terrain, TerrainKind::WALLED | TerrainKind::WALL)
        } {
            break;
        }
    }
}

fn position_in_bounds(position: Position) -> bool {
    (FIRST_INTERIOR_COORDINATE..=LAST_INTERIOR_ROW).contains(&GameInt::from(position.row))
        && (FIRST_INTERIOR_COORDINATE..=LAST_INTERIOR_COLUMN)
            .contains(&GameInt::from(position.column))
}

/// Adjust the kind record hanging on a square's record list: find it
/// (creating and attaching a fresh one when missing), add amount times
/// polarity (plus or minus one, passed as unsigned int) to its magnitude,
/// detach it when the total reaches zero, and mark the square changed.
/// C: `typeall.c::update_cell_record_amount`.
// @c-function update_cell_record_amount
pub fn update_cell_record_amount(
    pool: &mut PoolState,
    game: &mut GameState,
    position: Position,
    kind: GameWord,
    amount: GameWord,
    polarity: GameWord,
) {
    if !position_in_bounds(position) {
        return;
    }
    let record = game
        .effects
        .find_by_kind(game.map.cell(position).effects, kind)
        .unwrap_or_else(|| {
            let record = allocate_pool_record(pool, game);
            *game.effects.get_mut(record) = EffectRecord {
                kind,
                ..EffectRecord::default()
            };
            add_node_chain_to_cell(game, position, record);
            record
        });
    let delta = amount.wrapping_mul(polarity) as GameInt;
    game.effects.get_mut(record).magnitude = game.effects.get(record).magnitude.wrapping_add(delta);
    if game.effects.get(record).magnitude == 0 {
        remove_cell_link(pool, game, position, Some(record));
    }
    game.map.cell_mut(position).screen.display_dirty = true;
}

fn definition_id(game: &GameState, source: Id<EffectRecord>) -> u16 {
    action_definition_from_record_kind(game.effects.get(source).kind)
        .expect("definition handlers receive an action identity")
}

fn draw_definition_glyph(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    position: Position,
    glyph: u8,
) {
    if glyph == 0 {
        return;
    }
    let visible = game.hero.is_some_and(|hero| {
        CellGameServices::position_is_in_view(services, game, position)
            && CellGameServices::can_see_coordinate(services, game, hero, position)
    });
    if visible {
        services.draw_effect_glyph(game, position, glyph);
        let screen = &mut game.map.cell_mut(position).screen;
        screen.glyph = glyph;
        screen.display_dirty = true;
    }
}

fn dispatch_at_position(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    position: Position,
    source: Id<EffectRecord>,
) -> GameInt {
    let definition = game
        .type_catalog
        .required_action(definition_id(game, source))
        .clone();
    let mut result = 0;
    if definition.on_creature_handler != 0 {
        if let Some(actor) = game.map.cell(position).actor {
            result = services.dispatch_definition_handler(
                game,
                definition.on_creature_handler,
                ActionTarget::Actor(actor),
                source,
            );
        }
    }
    if definition.on_lying_handler != 0 {
        if let Some(item) = game.map.cell(position).floor_items {
            result = services.dispatch_definition_handler(
                game,
                definition.on_lying_handler,
                ActionTarget::Item(item),
                source,
            );
        }
    }
    if definition.always_handler != 0 {
        result = services.dispatch_definition_handler(
            game,
            definition.always_handler,
            ActionTarget::Position(position),
            source,
        );
    }
    result
}

/// Run an action's handlers at a positioned record's own square: draw
/// the definition's glyph when the square is in the hero's view and
/// sight, then run the on-creature, on-lying, and always handlers.
/// A freed record (flags 0x80) is skipped.  The position parameter is
/// reused to hold the lying record, as in the original.
/// C: `typeall.c::execute_position_callbacks`.
// @c-function execute_position_callbacks
pub fn execute_position_callbacks(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    position_record: Id<Item>,
    action: Id<EffectRecord>,
) -> GameInt {
    if game.items.get(position_record).flags.0 == ItemFlags::FREED {
        return 0;
    }
    let position = game.items.get(position_record).position();
    let glyph = game
        .type_catalog
        .required_action(definition_id(game, action))
        .glyph;
    draw_definition_glyph(game, services, position, glyph);
    dispatch_at_position(game, services, position, action)
}

/// Run an action's handlers at one marked map square (bit 2 of the
/// screen-grid attribute): draw the definition's glyph when the square
/// is in the hero's view and sight, run the on-creature, on-lying, and
/// always handlers, then clear the mark.
/// C: `typeall.c::execute_cell_position_callbacks`.
// @c-function execute_cell_position_callbacks
pub fn execute_cell_position_callbacks(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    position: Position,
    action: Id<EffectRecord>,
) -> GameInt {
    if !game.map.cell(position).screen.effect_marked {
        return 0;
    }
    let glyph = game
        .type_catalog
        .required_action(definition_id(game, action))
        .glyph;
    draw_definition_glyph(game, services, position, glyph);
    let result = dispatch_at_position(game, services, position, action);
    game.map.cell_mut(position).screen.effect_marked = false;
    result
}

/// Run an item's handlers at the actor's own square: draw the
/// definition's glyph when the square is in the hero's view and sight,
/// then run the on-creature handler on the actor itself, the on-lying
/// handler on the square's floor chain, and the always handler.  An
/// actor no longer there (state bit 0x80) is skipped.
/// C: `typeall.c::execute_item_callbacks`.
// @c-function execute_item_callbacks
pub fn execute_item_callbacks(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
    item: Id<EffectRecord>,
) -> GameInt {
    if game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
    {
        return 0;
    }
    let position = game.actors.get(actor).position;
    let definition = game
        .type_catalog
        .required_action(definition_id(game, item))
        .clone();
    draw_definition_glyph(game, services, position, definition.glyph);
    let mut result = 0;
    if definition.on_creature_handler != 0 {
        result = services.dispatch_definition_handler(
            game,
            definition.on_creature_handler,
            ActionTarget::Actor(actor),
            item,
        );
    }
    if definition.on_lying_handler != 0 {
        if let Some(lying) = game.map.cell(position).floor_items {
            result = services.dispatch_definition_handler(
                game,
                definition.on_lying_handler,
                ActionTarget::Item(lying),
                item,
            );
        }
    }
    if definition.always_handler != 0 {
        result = services.dispatch_definition_handler(
            game,
            definition.always_handler,
            ActionTarget::Position(position),
            item,
        );
    }
    result
}

/// Apply an action over a square area around the centre: mark every
/// line from the centre to the clamped box edges (the marks stop at
/// blocking terrain), then visit the marked squares ring by ring from
/// the centre outward, running the action's cell callbacks and clearing
/// each mark.  The radius is capped at 5 for definitions past 5.
/// C: `typeall.c::apply_bounded_area`.
// @c-function apply_bounded_area
pub fn apply_bounded_area(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    action: Id<EffectRecord>,
    mut radius: GameInt,
    center: Position,
) {
    let minimum_row = clamp_map_row(GameInt::from(center.row) - radius);
    let maximum_row = clamp_map_row(GameInt::from(center.row) + radius);
    let minimum_column = clamp_map_column(GameInt::from(center.column) - radius);
    let maximum_column = clamp_map_column(GameInt::from(center.column) + radius);
    let definition_id = definition_id(game, action);
    if radius > 4 && definition_id > 5 {
        radius = 5;
    }
    let pass_walled = game
        .type_catalog
        .required_action(definition_id)
        .flags
        .contains(ActionDefinitionFlags::DRAWS_BOUNDARY);
    for row in minimum_row..=maximum_row {
        mark_line_path(
            game,
            center,
            Position::new(row, minimum_column),
            pass_walled,
        );
        mark_line_path(
            game,
            center,
            Position::new(row, maximum_column),
            pass_walled,
        );
    }
    for column in minimum_column..=maximum_column {
        mark_line_path(
            game,
            center,
            Position::new(minimum_row, column),
            pass_walled,
        );
        mark_line_path(
            game,
            center,
            Position::new(maximum_row, column),
            pass_walled,
        );
    }
    for distance in 0..=radius.max(0) as u8 {
        for row in center.row.saturating_sub(distance)..=center.row.saturating_add(distance) {
            if row < minimum_row || row > maximum_row {
                continue;
            }
            for column in [
                center.column.saturating_sub(distance),
                center.column.saturating_add(distance),
            ] {
                let position = Position::new(row, column);
                if column >= minimum_column
                    && column <= maximum_column
                    && game.map.cell(position).screen.effect_marked
                {
                    execute_cell_position_callbacks(game, services, position, action);
                }
            }
        }
        for column in
            center.column.saturating_sub(distance)..=center.column.saturating_add(distance)
        {
            if column < minimum_column || column > maximum_column {
                continue;
            }
            for row in [
                center.row.saturating_sub(distance),
                center.row.saturating_add(distance),
            ] {
                let position = Position::new(row, column);
                if row >= minimum_row
                    && row <= maximum_row
                    && game.map.cell(position).screen.effect_marked
                {
                    execute_cell_position_callbacks(game, services, position, action);
                }
            }
        }
    }
}

/// Spread a map effect around a square: the radius is the source amount
/// over the variant's divisor plus one (capped at 5 past definition 5),
/// the polarity comes from flag 0x80.  Every line from the centre to the
/// clamped box edges is marked (stopping at blocking terrain), then each
/// marked square's kind record is adjusted by the amount and the mark
/// cleared, ring by ring from the centre outward.
/// C: `typeall.c::spread_map_effect`.
// @c-function spread_map_effect
pub fn spread_map_effect(
    pool: &mut PoolState,
    game: &mut GameState,
    source: Id<EffectRecord>,
    center: Position,
) {
    let definition_id = definition_id(game, source);
    let definition = game.type_catalog.required_action(definition_id).clone();
    let source_record = game.effects.get(source).clone();
    let mut radius = source_record.magnitude / GameInt::from(definition.amount_divisor) + 1;
    if radius > 4 && definition_id > 5 {
        radius = 5;
    }
    let minimum_row = clamp_map_row(GameInt::from(center.row) - radius);
    let maximum_row = clamp_map_row(GameInt::from(center.row) + radius);
    let minimum_column = clamp_map_column(GameInt::from(center.column) - radius);
    let maximum_column = clamp_map_column(GameInt::from(center.column) + radius);
    let polarity = if definition
        .flags
        .contains(ActionDefinitionFlags::NEGATES_AMOUNT)
    {
        1
    } else {
        GameWord::MAX
    };
    let pass_walled = definition
        .flags
        .contains(ActionDefinitionFlags::DRAWS_BOUNDARY);
    for row in minimum_row..=maximum_row {
        mark_line_path(
            game,
            center,
            Position::new(row, minimum_column),
            pass_walled,
        );
        mark_line_path(
            game,
            center,
            Position::new(row, maximum_column),
            pass_walled,
        );
    }
    for column in minimum_column..=maximum_column {
        mark_line_path(
            game,
            center,
            Position::new(minimum_row, column),
            pass_walled,
        );
        mark_line_path(
            game,
            center,
            Position::new(maximum_row, column),
            pass_walled,
        );
    }
    for distance in 0..=radius.max(0) as u8 {
        for row in center.row.saturating_sub(distance)..=center.row.saturating_add(distance) {
            if row < minimum_row || row > maximum_row {
                continue;
            }
            for column in [
                center.column.saturating_sub(distance),
                center.column.saturating_add(distance),
            ] {
                let position = Position::new(row, column);
                if column >= minimum_column
                    && column <= maximum_column
                    && game.map.cell(position).screen.effect_marked
                {
                    update_cell_record_amount(
                        pool,
                        game,
                        position,
                        definition.effect_kind.record_kind(),
                        source_record.magnitude as GameWord,
                        polarity,
                    );
                    game.map.cell_mut(position).screen.effect_marked = false;
                }
            }
        }
        for column in
            center.column.saturating_sub(distance)..=center.column.saturating_add(distance)
        {
            if column < minimum_column || column > maximum_column {
                continue;
            }
            for row in [
                center.row.saturating_sub(distance),
                center.row.saturating_add(distance),
            ] {
                let position = Position::new(row, column);
                if row >= minimum_row
                    && row <= maximum_row
                    && game.map.cell(position).screen.effect_marked
                {
                    update_cell_record_amount(
                        pool,
                        game,
                        position,
                        definition.effect_kind.record_kind(),
                        source_record.magnitude as GameWord,
                        polarity,
                    );
                    game.map.cell_mut(position).screen.effect_marked = false;
                }
            }
        }
    }
}

/// Spread the effect around the item's square with radius amount over
/// the variant's divisor, plus one.
/// C: `typeall.c::apply_effect_at_compact_position`.
// @c-function apply_effect_at_compact_position
pub fn apply_effect_at_compact_position(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    position: Id<Item>,
    effect: Id<EffectRecord>,
) {
    let divisor = game
        .type_catalog
        .required_action(definition_id(game, effect))
        .amount_divisor;
    let radius = game.effects.get(effect).magnitude / GameInt::from(divisor) + 1;
    apply_bounded_area(
        game,
        services,
        effect,
        radius,
        game.items.get(position).position(),
    );
}

/// Spread a map effect at the creature's square.
/// C: `typeall.c::apply_pair_at_actor_position`.
// @c-function apply_pair_at_actor_position
pub fn apply_pair_at_actor_position(
    pool: &mut PoolState,
    game: &mut GameState,
    actor: Id<Actor>,
    source: Id<EffectRecord>,
) -> bool {
    spread_map_effect(pool, game, source, game.actors.get(actor).position);
    true
}

/// Spread the effect around the creature's square with radius amount
/// over the variant's divisor, plus one.
/// C: `typeall.c::apply_effect_at_actor_position`.
// @c-function apply_effect_at_actor_position
pub fn apply_effect_at_actor_position(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
    effect: Id<EffectRecord>,
) -> bool {
    let divisor = game
        .type_catalog
        .required_action(definition_id(game, effect))
        .amount_divisor;
    let radius = game.effects.get(effect).magnitude / GameInt::from(divisor) + 1;
    apply_bounded_area(
        game,
        services,
        effect,
        radius,
        game.actors.get(actor).position,
    );
    true
}

/// Spread a map effect at the item's square.
/// C: `typeall.c::apply_pair_at_compact_position`.
// @c-function apply_pair_at_compact_position
pub fn apply_pair_at_compact_position(
    pool: &mut PoolState,
    game: &mut GameState,
    position: Id<Item>,
    source: Id<EffectRecord>,
) {
    spread_map_effect(pool, game, source, game.items.get(position).position());
}

/// Apply every record of a chain at the position's square: each is
/// spread over a radius of its amount divided by its variant's divisor;
/// the run continues while flag bit 1 chains records together.  The
/// square is parked in the shared positioned row/column words first.
/// C: `typeall.c::apply_positioned_chain`.
// @c-function apply_positioned_chain
pub fn apply_positioned_chain(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    position: Id<Item>,
    mut record: Option<Id<EffectRecord>>,
) {
    let origin = game.items.get(position).position();
    game.type_catalog.positioned_effect_origin = origin;
    while let Some(effect) = record {
        let divisor = game
            .type_catalog
            .required_action(definition_id(game, effect))
            .amount_divisor;
        let radius = game.effects.get(effect).magnitude / GameInt::from(divisor);
        apply_bounded_area(game, services, effect, radius, origin);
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
}

/// Apply every record of a chain at the actor's own square: each is
/// spread over a radius of its amount divided by its variant's divisor;
/// the run continues while flag bit 1 chains records together.  The
/// square is parked in the shared positioned row/column words, and a
/// non-hero actor banks the action's cost.
/// C: `typeall.c::apply_actor_effect_chain`.
// @c-function apply_actor_effect_chain
pub fn apply_actor_effect_chain(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
    mut record: Option<Id<EffectRecord>>,
) -> bool {
    let origin = game.actors.get(actor).position;
    game.type_catalog.positioned_effect_origin = origin;
    while let Some(effect) = record {
        let divisor = game
            .type_catalog
            .required_action(definition_id(game, effect))
            .amount_divisor;
        let radius = game.effects.get(effect).magnitude / GameInt::from(divisor);
        apply_bounded_area(game, services, effect, radius, origin);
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
    if game.hero != Some(actor) {
        let cost = crate::actorsys::ActorGameServices::pace_after_effects(services, game, actor);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(cost);
    }
    true
}

/// Report a random reaction of a creature the hero's sight path reaches
/// (never the hero itself).  The subject reads "The Human" when the
/// creature carries a kind-0x43d effect and the hero has no kind-0x39
/// effect, "It" when no unblocked line of sight exists, otherwise
/// `"The <kind name>"`. One of thirteen reaction lines is appended; the
/// scream / spin / growl / moan reactions (indexes 0, 2, 5, 11) also
/// broadcast a position record around the creature.
/// C: `typeall.c::visible_actor_reaction`.
// @c-function visible_actor_reaction
pub fn visible_actor_reaction(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
) {
    #[derive(Clone, Copy)]
    enum Reaction {
        Scream,
        Twitch,
        Spin,
        Jump,
        Hiss,
        Growl,
        ConsiderFleeing,
        Sway,
        Aggressive,
        Flinch,
        Tantrum,
        Moan,
        Charge,
    }

    impl Reaction {
        const ALL: [Self; 13] = [
            Self::Scream,
            Self::Twitch,
            Self::Spin,
            Self::Jump,
            Self::Hiss,
            Self::Growl,
            Self::ConsiderFleeing,
            Self::Sway,
            Self::Aggressive,
            Self::Flinch,
            Self::Tantrum,
            Self::Moan,
            Self::Charge,
        ];

        const fn message(self) -> &'static str {
            match self {
                Self::Scream => " screams in pain",
                Self::Twitch => " jerks and twitches",
                Self::Spin => " spins and shrieks",
                Self::Jump => " jumps in anger",
                Self::Hiss => " hisses",
                Self::Growl => " growls",
                Self::ConsiderFleeing => " considers running away",
                Self::Sway => " sways back and forth",
                Self::Aggressive => " looks aggressive",
                Self::Flinch => " flinches",
                Self::Tantrum => " throws a tantrum",
                Self::Moan => " moans in agony",
                Self::Charge => " charges",
            }
        }

        const fn broadcasts_position(self) -> bool {
            matches!(self, Self::Scream | Self::Spin | Self::Growl | Self::Moan)
        }
    }
    let Some(hero) = game.hero else {
        return;
    };
    if hero == actor
        || !CellGameServices::can_see_coordinate(
            services,
            game,
            hero,
            game.actors.get(actor).position,
        )
    {
        return;
    }
    let disguised = game
        .effects
        .find_by_kind(
            game.actors.get(actor).effects,
            EffectKindId::CreatureDisguise.id(),
        )
        .is_some()
        && game
            .effects
            .find_by_kind(game.actors.get(hero).effects, EffectKindId::TrueSight.id())
            .is_none();
    let subject = if disguised {
        "The Human".to_owned()
    } else if !CellGameServices::actor_is_visible_from(
        services,
        game,
        game.actors.get(hero).position,
        actor,
    ) {
        "It".to_owned()
    } else {
        let kind = game.actors.get(actor).kind_index;
        format!("The {}", game.bestiary.required_species(kind).name)
    };
    let choice =
        Reaction::ALL[(services.random_below(Reaction::ALL.len() as GameInt) - 1) as usize];
    if choice.broadcasts_position() {
        create_actor_position_record(pool, game, services, actor);
    }
    services.write_message_line(&format!("{subject}{}", choice.message()));
}

/// Broadcast a short-lived kind-0x8092 record (top bit set: the low bits
/// index the master variant table) over a radius-12 area around the
/// actor's square, then free it again; plays sound-effect mode 0x10
/// first.  Called for the noisy visible-actor reactions.
/// C: `typeall.c::create_actor_position_record`.
// @c-function create_actor_position_record
pub fn create_actor_position_record(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
) {
    const NOISE_EFFECT_MAGNITUDE: GameInt = 15;
    const NOISE_EFFECT_RADIUS: GameInt = 12;
    services.play_sound_effect(SoundEffect::SweepsThree);
    let effect = allocate_pool_record(pool, game);
    *game.effects.get_mut(effect) = EffectRecord {
        kind: ActionId::WakeupArea.record_kind(),
        magnitude: NOISE_EFFECT_MAGNITUDE,
        ..EffectRecord::default()
    };
    apply_bounded_area(
        game,
        services,
        effect,
        NOISE_EFFECT_RADIUS,
        game.actors.get(actor).position,
    );
    free_record_chain(pool, &mut game.effects, Some(effect));
}

/// Steer a directed walk standing at the actor's square and heading in
/// `direction`.  Returns -1 to stop the walk: something lies on the
/// current square whose chain has no concealed-item marker, a creature holds
/// the square ahead, or the corridor/terrain rules refuse the move.
/// Returns a positive direction to continue in — possibly a turn found
/// by chaining through the turn-direction nodes when a wall or doorway
/// (walled or wall terrain) is ahead.  The middle classify call on the square
/// behind is made and its result discarded, as in the original.
/// C: `typeall.c::select_terrain_direction`.
// @c-function select_terrain_direction
pub fn select_terrain_direction(
    game: &GameState,
    actor: Id<Actor>,
    direction: Direction,
) -> Option<Direction> {
    const TWO_OPEN_DIRECTIONS: usize = 2;
    const THREE_OPEN_DIRECTIONS: usize = 3;
    let position = game.actors.get(actor).position;
    if let Some(item) = game.map.cell(position).floor_items {
        game.effects.find_by_kind(
            game.items.get(item).effects,
            EffectKindId::ConcealedItem.id(),
        )?;
    }
    let forward = stepped(position, direction)?;
    if game.map.cell(forward).actor.is_some() {
        return None;
    }
    let terrain = game.map.cell(forward).terrain;
    let path_is_open = has_two_open_directions(game, position, direction);
    if matches!(terrain, TerrainKind::WALLED | TerrainKind::WALL) {
        if !path_is_open {
            return None;
        }
        let reverse = opposite(direction);
        let first_two = left_turn(left_turn(reverse));
        let first_three = left_turn(first_two);
        let first = [first_two, first_three].into_iter().find(|candidate| {
            stepped(position, *candidate)
                .is_some_and(|square| game.map.cell(square).terrain == TerrainKind::OCCUPIED)
        });
        let second_two = right_turn(right_turn(reverse));
        let second_three = right_turn(second_two);
        let second = [second_two, second_three].into_iter().find(|candidate| {
            stepped(position, *candidate)
                .is_some_and(|square| game.map.cell(square).terrain == TerrainKind::OCCUPIED)
        });
        return match (first, second) {
            (Some(_), Some(_)) | (None, None) => None,
            (Some(turn), None) | (None, Some(turn)) => Some(turn),
        };
    }
    let current_class = count_adjacent_kind_two(game, position);
    let _discarded_behind_class =
        stepped(position, opposite(direction)).map(|behind| count_adjacent_kind_two(game, behind));
    let forward_class = count_adjacent_kind_two(game, forward);
    if path_is_open {
        if current_class == TWO_OPEN_DIRECTIONS
            || (current_class == THREE_OPEN_DIRECTIONS && forward_class == TWO_OPEN_DIRECTIONS)
        {
            return Some(direction);
        }
        if !has_four_kind_transitions(game, forward) || current_class < forward_class {
            return None;
        }
        return Some(direction);
    }
    // The recovered K&R caller omitted the final argument. In typed Rust the
    // current heading is the only context-correct direction for that test.
    if has_two_open_directions(game, forward, direction) {
        return None;
    }
    Some(direction)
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

/// Advance a directed walk (the running command) by one step.  Escape
/// aborts it (removing the walk record and banking one move); confusion
/// effect on the walker randomises the heading.  After a successful step
/// the hero's view edges are refreshed and the view scrolled; the corridor
/// logic in select_terrain_direction then stops the walk or turns it.
/// Returns 0 only when the step itself failed.
/// C: `typeall.c::update_actor_directed_walk`.
// @c-function update_actor_directed_walk
pub fn update_actor_directed_walk(
    pool: &mut PoolState,
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
    action: Id<EffectRecord>,
) -> bool {
    const DIRECTION_ROLL: GameInt = 9;
    const CENTER_DIRECTION: GameInt = 5;
    const SCROLL_MARGIN: GameInt = 4;
    if services.keyboard_key_ready() && services.read_key_code() == GameKey::Escape.code() {
        detach_actor_effect(pool, game, actor, action);
        game.actors.get_mut(actor).stored_moves =
            game.actors.get(actor).stored_moves.wrapping_add(1);
        return true;
    }
    let confused = game
        .effects
        .find_by_kind(game.actors.get(actor).effects, 137)
        .is_some();
    let direction = if confused {
        loop {
            let roll = services.random_below(DIRECTION_ROLL);
            if roll != CENTER_DIRECTION {
                break crate::navall::direction_from_roll(roll)
                    .expect("non-centre direction roll is a numpad direction");
            }
        }
    } else {
        crate::navall::direction_from_roll(game.effects.get(action).magnitude)
            .expect("directed-walk action stores a numpad direction")
    };
    let moved = crate::itemcmd::ItemCommandGameServices::object_attempt_step(
        services, game, actor, direction,
    );
    if moved {
        if game.hero == Some(actor) {
            refresh_actor_view_edges(game, services, actor);
        }
        if services.adjust_scrolling_view(game, actor, Some(direction), SCROLL_MARGIN) {
            detach_actor_effect(pool, game, actor, action);
            return true;
        }
    }
    if !moved {
        detach_actor_effect(pool, game, actor, action);
        services.adjust_scrolling_view(game, actor, Some(direction), SCROLL_MARGIN);
        return false;
    }
    match select_terrain_direction(game, actor, direction) {
        None => detach_actor_effect(pool, game, actor, action),
        Some(adjustment) if adjustment != direction => {
            game.effects.get_mut(action).magnitude = adjustment as GameInt;
        }
        Some(_) => {}
    }
    true
}

fn update_sight_square(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    position: Position,
    noticed: bool,
) {
    const BLANK: u8 = b' ';
    let known = game.map.cell(position).screen.glyph;
    if noticed && known == BLANK {
        game.map.cell_mut(position).screen.display_dirty = true;
    }
    if game.map.cell(position).screen.display_dirty {
        if noticed {
            let glyph = CellGameServices::map_cell_glyph(services, game, position);
            if CellGameServices::position_is_in_view(services, game, position) {
                if glyph.character != BLANK {
                    if known != glyph.character {
                        CellGameServices::draw_map_cell(services, game, position, glyph);
                        game.map.cell_mut(position).screen.glyph = glyph.character;
                    }
                    game.map.cell_mut(position).screen.display_dirty = false;
                } else {
                    CellGameServices::draw_map_cell(services, game, position, glyph);
                }
            } else {
                game.map.cell_mut(position).screen.glyph = glyph.character;
                game.map.cell_mut(position).screen.display_dirty = false;
            }
        } else {
            if known != TerrainGlyph::Wall.code() {
                game.map.cell_mut(position).screen.glyph = BLANK;
            }
            if CellGameServices::position_is_in_view(services, game, position) {
                CellGameServices::draw_map_cell(
                    services,
                    game,
                    position,
                    RenderedGlyph {
                        character: game.map.cell(position).screen.glyph,
                        colour: 0,
                    },
                );
            }
            game.map.cell_mut(position).screen.display_dirty = false;
        }
    } else if !noticed
        && known != BLANK
        && known != TerrainGlyph::Wall.code()
        && CellGameServices::position_is_in_view(services, game, position)
    {
        game.map.cell_mut(position).screen.glyph = BLANK;
        CellGameServices::draw_map_cell(
            services,
            game,
            position,
            RenderedGlyph {
                character: BLANK,
                colour: 0,
            },
        );
    }
}

/// Keep the screen grid current along one sight ray from the given
/// square out to the ring square: each square is redrawn, wiped, or
/// remembered as its visibility changes (noticed squares show their map
/// glyph; squares back in the open are blanked).  A square is noticed
/// when its noticing roll beats 100 minus the shared_game_state.hero's stealth score; a
/// blind shared_game_state.hero (flag 0x80) notices nothing.  The ray stops at a square
/// that blocks sight unless the shared_game_state.hero sees through walls.
/// C: `typeall.c::keep_sight_line_current`.
// @c-function keep_sight_line_current
pub fn keep_sight_line_current(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    start: Position,
    target: Position,
) {
    const PERCENT_ROLL: GameInt = 100;
    let hero = game.hero.expect("sight refresh requires the hero");
    let through_walls = game
        .actors
        .get(hero)
        .state_flags
        .contains(ActorStateFlags::SEES_THROUGH_WALLS);
    let blind = game
        .actors
        .get(hero)
        .modes
        .contains(crate::model::ActorModes::CANNOT_SEE);
    let seeing = crate::menuall::MenuGameServices::effective_seeing(services, game, hero);
    let notice_threshold = PERCENT_ROLL - seeing;
    let stepper = LineStepper::new(start, target);
    let mut position = start;
    loop {
        let noticed = crate::menuall::MenuGameServices::noticing_roll(services, game, position)
            > notice_threshold
            && !blind;
        update_sight_square(game, services, position, noticed);
        if stepper.reached(position) {
            break;
        }
        position = stepper.advance(position);
        if !through_walls
            && !cell_transmits_sight(
                game,
                GameInt::from(position.row),
                GameInt::from(position.column),
            )
        {
            let noticed = crate::menuall::MenuGameServices::noticing_roll(services, game, position)
                > notice_threshold
                && !blind;
            update_sight_square(game, services, position, noticed);
            break;
        }
    }
}

/// Refresh the actor's sight ring: run one sight ray from the actor to
/// every edge square of the clamped 25-by-25 box around it (12 is the
/// sight limit), keeping the screen grid current along each ray.
/// C: `typeall.c::refresh_actor_view_edges`.
// @c-function refresh_actor_view_edges
pub fn refresh_actor_view_edges(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
) {
    const SIGHT_RADIUS: GameInt = 12;
    let origin = game.actors.get(actor).position;
    let top = clamp_map_row(GameInt::from(origin.row) - SIGHT_RADIUS);
    let bottom = clamp_map_row(GameInt::from(origin.row) + SIGHT_RADIUS);
    let left = clamp_map_column(GameInt::from(origin.column) - SIGHT_RADIUS);
    let right = clamp_map_column(GameInt::from(origin.column) + SIGHT_RADIUS);
    for row in top..=bottom {
        keep_sight_line_current(game, services, origin, Position::new(row, left));
        keep_sight_line_current(game, services, origin, Position::new(row, right));
    }
    for column in left..=right {
        keep_sight_line_current(game, services, origin, Position::new(top, column));
        keep_sight_line_current(game, services, origin, Position::new(bottom, column));
    }
}

/// column_pointer along the line toward the target
/// square, drawing the glyph on squares in the hero's view and sight;
/// each square costs 10 of the budget.  Returns 0 when blocking terrain
/// (kind 3 or 8) ends the walk, 1 otherwise; refreshes the hero's view
/// edges when the hero is the acting creature.
/// C: `typeall.c::walk_visible_coordinate_line`.
// @c-function walk_visible_coordinate_line
pub fn walk_visible_coordinate_line(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    start: Position,
    target: Position,
    mut budget: GameInt,
    glyph: u8,
    ignore_blocking_terrain: bool,
) -> (bool, Position) {
    const STEP_COST: GameInt = 10;
    let stepper = LineStepper::new(start, target);
    let mut position = start;
    while !stepper.reached(position) {
        position = stepper.advance(position);
        draw_definition_glyph(game, services, position, glyph);
        if !ignore_blocking_terrain
            && matches!(
                game.map.cell(position).terrain,
                TerrainKind::WALLED | TerrainKind::WALL
            )
        {
            return (false, position);
        }
        budget -= STEP_COST;
        if budget <= 0 {
            break;
        }
    }
    if game.focus_actor == game.hero {
        if let Some(hero) = game.hero {
            refresh_actor_view_edges(game, services, hero);
        }
    }
    (true, position)
}

/// Parameters for propagating one spell/effect glyph across a grid line.
/// C: `typeall.c::trace_grid_effect`.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct GridEffectTrace {
    /// Effect definition whose range, handler, and glyph drive the trace.
    pub source: Id<EffectRecord>,
    /// First cell of the line, normally the caster or impact origin.
    pub start: Position,
    /// Requested endpoint before terrain and range truncate the line.
    pub target: Position,
    /// Range budget consumed one cell at a time by the trace.
    pub remaining_range: GameInt,
    /// Transient glyph flashed on each visible affected cell.
    pub glyph: u8,
    /// Whether the effect crosses cells that normally stop line propagation.
    pub ignore_terrain: bool,
}

// @c-function trace_grid_effect
/// Walk an effect toward its target until range, terrain, or a handler stops it.
pub fn trace_grid_effect(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    trace: GridEffectTrace,
) -> (GameInt, Position) {
    const RANGE_COST_PER_SQUARE: GameInt = 10;
    let stepper = LineStepper::new(trace.start, trace.target);
    let mut position = trace.start;
    let mut remaining_range = trace.remaining_range;
    let mut handler_result = 0;
    while !stepper.reached(position) {
        position = stepper.advance(position);
        draw_definition_glyph(game, services, position, trace.glyph);
        handler_result = dispatch_at_position(game, services, position, trace.source);
        if !trace.ignore_terrain
            && matches!(
                game.map.cell(position).terrain,
                TerrainKind::WALLED | TerrainKind::WALL
            )
        {
            break;
        }
        remaining_range -= RANGE_COST_PER_SQUARE;
        if remaining_range <= 0 {
            break;
        }
    }
    (handler_result, position)
}

fn action_strength(
    game: &GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
) -> GameInt {
    const STAT_MULTIPLIER: GameInt = 10;
    const LEVEL_MULTIPLIER: GameInt = 5;
    const MINIMUM_STRENGTH: GameInt = 10;
    let base = GameInt::from(
        game.actors.get(actor).stats.base_stats[ActorAttribute::Intelligence.index()],
    );
    let adjusted = crate::itemcmd::ItemCommandGameServices::total_actor_effect(
        services,
        game,
        actor,
        EffectTagId::Intelligence.id(),
        base,
    );
    (adjusted * STAT_MULTIPLIER + GameInt::from(game.actors.get(actor).level) * LEVEL_MULTIPLIER)
        .max(MINIMUM_STRENGTH)
}

fn charge_nonhero_action(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
) {
    let cost = crate::actorsys::ActorGameServices::pace_after_effects(services, game, actor);
    game.actors.get_mut(actor).stored_moves =
        game.actors.get(actor).stored_moves.wrapping_add(cost);
}

/// Apply a definition-dispatched action: resolve the target square, walk
/// the visible line toward it with strength 10 * effect-adjusted stat
/// + 5 * level (at least 10), then run the definition's on-creature,
///   on-lying, and always handlers at the square reached. A non-hero
///   actor that is still there banks the action's cost and reports 1.
///   C: `typeall.c::apply_actor_action`.
// @c-function apply_actor_action
pub fn apply_actor_action(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
    action: Id<EffectRecord>,
) -> GameInt {
    let Some(target) = services.resolve_record_position(game, actor) else {
        if game.hero == Some(actor) {
            services.write_message_line("aborted");
        }
        return 0;
    };
    let strength = action_strength(game, services, actor);
    let glyph = game
        .type_catalog
        .required_action(definition_id(game, action))
        .glyph;
    let start = game.actors.get(actor).position;
    let (reached, position) =
        walk_visible_coordinate_line(game, services, start, target, strength, glyph, false);
    if game.hero != Some(actor) && !reached {
        return 0;
    }
    let handler_result = dispatch_at_position(game, services, position, action);
    if !game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
        && game.hero != Some(actor)
    {
        charge_nonhero_action(game, services, actor);
        return 1;
    }
    handler_result
}

/// Begin a touch action: resolve the target square, then trace the grid
/// effect from the actor's square toward it with strength 10 * effect-
/// adjusted stat + 5 * level (at least 10), drawing the variant's glyph
/// and ignoring blocking terrain.  A non-hero actor that is still there
/// banks the action's cost and reports 1.
/// C: `typeall.c::begin_actor_touch`.
// @c-function begin_actor_touch
pub fn begin_actor_touch(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
    target_effect: Id<EffectRecord>,
) -> GameInt {
    let Some(target) = services.resolve_record_position(game, actor) else {
        if game.hero == Some(actor) {
            services.write_message_line("aborted");
        }
        return 0;
    };
    let strength = action_strength(game, services, actor);
    let glyph = game
        .type_catalog
        .required_action(definition_id(game, target_effect))
        .glyph;
    let start = game.actors.get(actor).position;
    let (result, _) = trace_grid_effect(
        game,
        services,
        GridEffectTrace {
            source: target_effect,
            start,
            target,
            remaining_range: strength,
            glyph,
            ignore_terrain: true,
        },
    );
    if !game
        .actors
        .get(actor)
        .state_flags
        .contains(ActorStateFlags::GONE)
        && game.hero != Some(actor)
    {
        charge_nonhero_action(game, services, actor);
        return 1;
    }
    result
}

/// Execute a selected action: resolve the target square, walk the
/// visible line toward it with strength 10 * effect-adjusted stat
/// + 5 * level (at least 10), park the reached square in the shared
///   destination words, then apply each record of the action chain there
///   (amount over its variant's divisor) while flag bit 1 chains the run
///   on. A non-hero actor banks the action's cost.
///   C: `typeall.c::execute_selected_action`.
// @c-function execute_selected_action
pub fn execute_selected_action(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Id<Actor>,
    mut item: Option<Id<EffectRecord>>,
) -> bool {
    let Some(first) = item else {
        return false;
    };
    let Some(target) = services.resolve_record_position(game, actor) else {
        if game.hero == Some(actor) {
            services.write_message_line("aborted");
        }
        return false;
    };
    let strength = action_strength(game, services, actor);
    let glyph = game
        .type_catalog
        .required_action(definition_id(game, first))
        .glyph;
    let start = game.actors.get(actor).position;
    let (reached, origin) =
        walk_visible_coordinate_line(game, services, start, target, strength, glyph, false);
    if game.hero != Some(actor) && !reached {
        return false;
    }
    game.type_catalog.positioned_effect_origin = origin;
    while let Some(effect) = item {
        let divisor = game
            .type_catalog
            .required_action(definition_id(game, effect))
            .amount_divisor;
        let radius = game.effects.get(effect).magnitude / GameInt::from(divisor);
        apply_bounded_area(game, services, effect, radius, origin);
        if !game
            .effects
            .get(effect)
            .flags
            .contains(EffectFlags::CHAINED)
        {
            break;
        }
        item = game.effects.get(effect).next;
    }
    if game.hero != Some(actor) {
        charge_nonhero_action(game, services, actor);
    }
    true
}

/// Dispatch a record to its variant's handler (+0x0d of the 33-byte
/// entry its kind selects), passing the acting creature in place of the
/// caller's first argument.
/// C: `typeall.c::dispatch_kind_descriptor`.
// @c-function dispatch_kind_descriptor
pub fn dispatch_kind_descriptor(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    node: Id<EffectRecord>,
) -> bool {
    let handler = game
        .type_catalog
        .required_action(definition_id(game, node))
        .handler;
    if let Some(actor) = game.focus_actor {
        services.dispatch_definition_handler(game, handler, ActionTarget::Actor(actor), node);
    }
    true
}

fn floor_group_heads(game: &GameState, mut item: Option<Id<Item>>) -> Vec<Id<Item>> {
    let mut groups = Vec::new();
    while let Some(head) = item {
        if !game.items.get(head).flags.contains(ItemFlags::IN_PILE)
            && game
                .effects
                .find_by_kind(
                    game.items.get(head).effects,
                    EffectKindId::ConcealedItem.id(),
                )
                .is_none()
        {
            groups.push(head);
        }
        item = game.items.get(head).next;
        while let Some(chained) = item {
            if !game.items.get(chained).flags.contains(ItemFlags::CHAINED) {
                break;
            }
            item = game.items.get(chained).next;
        }
        if let Some(unchained) = item {
            item = game.items.get(unchained).next;
        }
    }
    groups
}

fn equipped_items(game: &GameState, actor: Id<Actor>) -> Vec<Id<Item>> {
    let mut items = Vec::new();
    if let Some(equipment) = &game.actors.get(actor).equipment {
        for item in equipment.items.into_iter().flatten() {
            if !items.contains(&item) {
                items.push(item);
            }
        }
    }
    items
}

/// Aim an item at an adjacent square and run its master-variant handlers
/// (entry words +0x11 on the creature there, +0x0f on what lies there,
/// +0x13 for the square itself); the hero gets a floor-or-equipment
/// prompt ('f'/'e', escape cancels) and pile/inventory selection menus.
/// Non-hero actors are charged a move's banked credit on success.
/// C: `typeall.c::dispatch_item_action`.
// @c-function dispatch_item_action
pub fn dispatch_item_action(
    game: &mut GameState,
    services: &mut impl TypeGameServices,
    actor: Option<Id<Actor>>,
    item: Id<EffectRecord>,
) -> GameInt {
    const ADJACENT_DISTANCE: GameInt = 1;
    const TARGETING_SCROLL_MARGIN: GameInt = 4;
    let Some(actor) = actor else {
        services.write_message_line("taoe1");
        return 0;
    };
    let target = loop {
        if game.hero == Some(actor) {
            services.write_message_line("touch what?");
            services.adjust_scrolling_view(game, actor, None, TARGETING_SCROLL_MARGIN);
        }
        let Some(position) = services.resolve_record_position(game, actor) else {
            if game.hero == Some(actor) {
                services.write_message_line("aborted");
            }
            return 0;
        };
        let origin = game.actors.get(actor).position;
        let row_distance = (GameInt::from(position.row) - GameInt::from(origin.row)).abs();
        let column_distance = (GameInt::from(position.column) - GameInt::from(origin.column)).abs();
        if game.hero != Some(actor)
            && (row_distance > ADJACENT_DISTANCE || column_distance > ADJACENT_DISTANCE)
        {
            services.write_message_line("target is too far away!");
            return 0;
        }
        if row_distance <= ADJACENT_DISTANCE && column_distance <= ADJACENT_DISTANCE {
            break position;
        }
    };
    let definition = game
        .type_catalog
        .required_action(definition_id(game, item))
        .clone();
    if definition.on_creature_handler != 0 {
        if let Some(target_actor) = game.map.cell(target).actor {
            let result = services.dispatch_definition_handler(
                game,
                definition.on_creature_handler,
                ActionTarget::Actor(target_actor),
                item,
            );
            if game.hero == Some(actor) {
                return 1;
            }
            if result != 0 {
                charge_nonhero_action(game, services, actor);
            }
            return result;
        }
    }
    if definition.on_lying_handler != 0 {
        if game.hero != Some(actor) {
            let result = if let Some(floor_item) = game.map.cell(target).floor_items {
                services.dispatch_definition_handler(
                    game,
                    definition.on_lying_handler,
                    ActionTarget::Item(floor_item),
                    item,
                )
            } else if definition.always_handler != 0 {
                services.dispatch_definition_handler(
                    game,
                    definition.always_handler,
                    ActionTarget::Position(target),
                    item,
                )
            } else {
                0
            };
            if result == 0 {
                return 0;
            }
            charge_nonhero_action(game, services, actor);
            return 1;
        }

        let mut location = if game.map.cell(target).actor != game.hero {
            b'f'
        } else {
            0
        };
        while !matches!(location, b'f' | b'e') {
            services.write_message_line("touch item on (f)loor or in your (e)quipment? <esc>");
            let key = services.read_key_code();
            if key == GameKey::Escape.code() {
                return 0;
            }
            location = key as u8;
        }
        if location == b'f' {
            if game.actors.get(actor).modes.contains(ActorModes::LEVITATED) {
                services.write_message_line("you are levitated and cannot touch the ground");
                return 0;
            }
            let floor_head = game.map.cell(target).floor_items;
            let choices = floor_group_heads(game, floor_head);
            let selected = if count_link_groups(game, floor_head) == 1 {
                floor_head
            } else if choices.is_empty() {
                None
            } else {
                crate::itemcmd::ItemCommandGameServices::select_item_from_menu(
                    services,
                    game,
                    "touch what?",
                    &choices,
                    false,
                )
            };
            let Some(selected) = selected else {
                if definition.always_handler != 0 && choices.is_empty() {
                    let result = services.dispatch_definition_handler(
                        game,
                        definition.always_handler,
                        ActionTarget::Position(target),
                        item,
                    );
                    if result != 0 {
                        return 0;
                    }
                    services.write_message_line("nothing to touch here!");
                } else {
                    services.write_message_line(if choices.is_empty() {
                        "nothing to touch here!"
                    } else {
                        "none"
                    });
                }
                return 0;
            };
            return services.dispatch_definition_handler(
                game,
                definition.on_lying_handler,
                ActionTarget::Item(selected),
                item,
            );
        }
        let hero = game.hero.expect("equipment touch requires the hero");
        let choices = equipped_items(game, hero);
        let selected = crate::itemcmd::ItemCommandGameServices::select_item_from_menu(
            services,
            game,
            "touch what?",
            &choices,
            false,
        );
        if choices.is_empty() {
            services.write_message_line("not wearing anything");
            return 0;
        }
        let Some(selected) = selected else {
            if definition.always_handler != 0 {
                let result = services.dispatch_definition_handler(
                    game,
                    definition.always_handler,
                    ActionTarget::Position(target),
                    item,
                );
                if result != 0 {
                    return 0;
                }
            }
            services.write_message_line("aborted");
            return 0;
        };
        game.items.get_mut(selected).row = target.row;
        game.items.get_mut(selected).column = target.column;
        services.dispatch_definition_handler(
            game,
            definition.on_lying_handler,
            ActionTarget::Item(selected),
            item,
        );
        return 1;
    }
    if game.actors.get(actor).modes.contains(ActorModes::LEVITATED) && game.hero == Some(actor) {
        services.write_message_line("you are levitated and cannot touch the ground");
        return 0;
    }
    if definition.always_handler != 0 {
        services.dispatch_definition_handler(
            game,
            definition.always_handler,
            ActionTarget::Position(target),
            item,
        );
    }
    if game.hero == Some(actor) {
        return 1;
    }
    charge_nonhero_action(game, services, actor);
    1
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{Item, MapGrid};

    #[test]
    fn pile_count_uses_the_leading_item_chain_flag() {
        let mut game = GameState::default();
        let first = game.items.insert(Item {
            flags: ItemFlags(ItemFlags::CHAINED),
            ..Item::default()
        });
        let second = game.items.insert(Item::default());
        let third = game.items.insert(Item::default());
        game.items.get_mut(first).next = Some(second);
        game.items.get_mut(second).next = Some(third);
        assert_eq!(count_link_groups(&game, Some(first)), 2);
    }

    #[test]
    fn line_marking_stops_at_the_first_blocking_square() {
        let mut game = GameState {
            map: MapGrid::new(100, 50),
            ..GameState::default()
        };
        game.map.cell_mut(Position::new(4, 2)).terrain = TerrainKind::WALLED;
        mark_line_path(&mut game, Position::new(2, 2), Position::new(8, 2), false);
        assert!(game.map.cell(Position::new(2, 2)).screen.effect_marked);
        assert!(game.map.cell(Position::new(4, 2)).screen.effect_marked);
        assert!(!game.map.cell(Position::new(5, 2)).screen.effect_marked);
    }
}
