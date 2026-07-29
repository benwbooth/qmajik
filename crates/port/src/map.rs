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
