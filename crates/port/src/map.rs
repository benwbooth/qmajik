//! The map, and what may stand where on it.

/// Playable width and height, from the bounds the game enforces on movement.
///
/// Coordinates are one-based: zero is rejected rather than being the first
/// column. These are one smaller than the grid the array holds, which has a
/// border the player may not stand on.
pub const MAP_WIDTH: i16 = 98;
pub const MAP_HEIGHT: i16 = 48;

/// The grid as stored, border included.
pub const GRID_ROWS: u16 = 100;
pub const GRID_COLUMNS: u16 = 50;

/// Whether a coordinate lies on the playable map.
///
/// Compared signed, so a negative coordinate is below the minimum rather than a
/// large positive one -- which matters because callers do pass negatives when
/// stepping off an edge.
pub fn position_in_bounds(x: i16, y: i16) -> bool {
    (1..=MAP_WIDTH).contains(&x) && (1..=MAP_HEIGHT).contains(&y)
}

/// Where the view sits on the map and how large it is.
#[derive(Clone, Copy, Debug)]
pub struct ViewWindow {
    pub row: i16,
    pub column: i16,
    pub height: i16,
    pub width: i16,
}

/// Whether a position falls inside the part of the map on screen.
///
/// The far edge is exclusive: a position exactly on it belongs to the next
/// screenful.
pub fn within_view(row: i16, column: i16, view: ViewWindow) -> bool {
    (view.row..view.row.wrapping_add(view.height)).contains(&row)
        && (view.column..view.column.wrapping_add(view.width)).contains(&column)
}

#[cfg(test)]
mod tests {
    use super::*;

    const VIEW: ViewWindow = ViewWindow {
        row: 10,
        column: 20,
        height: 5,
        width: 8,
    };

    #[test]
    fn corners_are_inside_and_the_edges_beyond_are_not() {
        assert!(position_in_bounds(1, 1));
        assert!(position_in_bounds(98, 48));
        assert!(!position_in_bounds(0, 1));
        assert!(!position_in_bounds(99, 48));
    }

    #[test]
    fn negatives_are_outside_rather_than_wrapping() {
        assert!(!position_in_bounds(-1, 5));
        assert!(!position_in_bounds(5, -1));
    }

    #[test]
    fn the_far_edge_of_the_view_is_outside() {
        assert!(within_view(10, 20, VIEW));
        assert!(within_view(14, 27, VIEW));
        assert!(!within_view(15, 20, VIEW));
        assert!(!within_view(10, 28, VIEW));
        assert!(!within_view(-1, 20, VIEW));
    }
}

/// One position on the map.
///
/// The four numbers are what the original keeps for each: three indices naming
/// the lists of things standing there, and what the ground itself is. They are
/// separate lists rather than one because the game asks different questions of
/// each -- what is lying here, what is standing here, what happened here.
#[derive(Clone, Copy, PartialEq, Eq, Debug, Default)]
pub struct Cell {
    /// The list of objects lying on this position.
    pub objects: u16,
    /// The creature standing on it.
    pub creature: u16,
    /// The records attached to it.
    pub records: u16,
    /// What the ground is.
    pub kind: u16,
}

/// The map as the game holds it: every position, border included.
///
/// Marshalled in and out around a call rather than read through the machine, so
/// what operates on it is ordinary Rust over ordinary data.
#[derive(Clone, PartialEq, Eq, Debug)]
pub struct Grid {
    cells: Vec<Cell>,
}

impl Grid {
    pub fn new(cells: Vec<Cell>) -> Grid {
        Grid { cells }
    }

    pub fn at(&self, row: u16, column: u16) -> Cell {
        self.cells[usize::from(row) * usize::from(GRID_COLUMNS) + usize::from(column)]
    }

    pub fn set(&mut self, row: u16, column: u16, cell: Cell) {
        self.cells[usize::from(row) * usize::from(GRID_COLUMNS) + usize::from(column)] = cell;
    }

    pub fn cells(&self) -> &[Cell] {
        &self.cells
    }
}

/// The kinds the map is made of.
pub const KIND_MARKED: u16 = 2;
pub const KIND_DOORWAY: u16 = 3;
pub const KIND_PLAIN: u16 = 6;
pub const KIND_WALL: u16 = 8;

/// Change every position of one kind into another, over the given extent.
///
/// Only positions of exactly the old kind are touched, so a sweep changes what
/// is *left* rather than everything, and running one twice does nothing the
/// second time.
pub fn convert_kinds(
    grid: &mut Grid,
    rows: std::ops::Range<u16>,
    columns: std::ops::Range<u16>,
    from: u16,
    to: u16,
) {
    for row in rows {
        for column in columns.clone() {
            let mut cell = grid.at(row, column);
            if cell.kind == from {
                cell.kind = to;
                grid.set(row, column, cell);
            }
        }
    }
}

/// Mark every plain position, over the whole grid including its border.
pub fn mark_plain_positions(grid: &mut Grid) {
    convert_kinds(grid, 0..GRID_ROWS, 0..GRID_COLUMNS, KIND_PLAIN, KIND_MARKED);
}

/// Turn every wall into a doorway, but only inside the border.
///
/// The bounds exclude the first and last row and column because the border
/// walls are what keep the map closed; opening them would let everything out.
pub fn open_inner_walls(grid: &mut Grid) {
    convert_kinds(
        grid,
        1..GRID_ROWS - 1,
        1..GRID_COLUMNS - 1,
        KIND_WALL,
        KIND_DOORWAY,
    );
}

#[cfg(test)]
mod grid_tests {
    use super::*;

    fn grid_of(kind: u16) -> Grid {
        Grid::new(vec![
            Cell {
                kind,
                ..Cell::default()
            };
            usize::from(GRID_ROWS) * usize::from(GRID_COLUMNS)
        ])
    }

    #[test]
    fn a_sweep_changes_only_the_kind_it_seeks() {
        let mut grid = grid_of(KIND_WALL);
        mark_plain_positions(&mut grid);
        assert!(grid.cells().iter().all(|c| c.kind == KIND_WALL));
    }

    #[test]
    fn running_a_sweep_twice_does_nothing_the_second_time() {
        let mut grid = grid_of(KIND_PLAIN);
        mark_plain_positions(&mut grid);
        let once = grid.clone();
        mark_plain_positions(&mut grid);
        assert_eq!(grid, once);
    }

    #[test]
    fn the_border_walls_survive_being_opened() {
        let mut grid = grid_of(KIND_WALL);
        open_inner_walls(&mut grid);
        // The border is what keeps the map closed.
        assert_eq!(grid.at(0, 0).kind, KIND_WALL);
        assert_eq!(grid.at(GRID_ROWS - 1, GRID_COLUMNS - 1).kind, KIND_WALL);
        assert_eq!(grid.at(0, 25).kind, KIND_WALL);
        // Everything inside is opened.
        assert_eq!(grid.at(1, 1).kind, KIND_DOORWAY);
        assert_eq!(grid.at(50, 25).kind, KIND_DOORWAY);
    }
}
