pub const VIEWPORT_TOP_MAX: i16 = 0x22;
pub const VIEWPORT_LEFT_MAX: i16 = 0x4c;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ViewportWindow {
    pub left_x: i16,
    pub top_y: i16,
    pub width_tiles: i16,
    pub height_tiles: i16,
}

impl ViewportWindow {
    pub const fn new(left_x: i16, top_y: i16, width_tiles: i16, height_tiles: i16) -> Self {
        Self {
            left_x,
            top_y,
            width_tiles,
            height_tiles,
        }
    }
}

pub fn clamp_viewport_top(value: i16) -> i16 {
    value.clamp(0, VIEWPORT_TOP_MAX)
}

pub fn clamp_viewport_left(value: i16) -> i16 {
    value.clamp(0, VIEWPORT_LEFT_MAX)
}

pub const fn viewport_contains_map_tile(viewport: ViewportWindow, map_x: i16, map_y: i16) -> bool {
    map_x >= viewport.left_x
        && map_x < viewport.left_x + viewport.width_tiles
        && map_y >= viewport.top_y
        && map_y < viewport.top_y + viewport.height_tiles
}

pub const fn viewport_contains_adventure_object(
    viewport: ViewportWindow,
    object_map_x_byte_2b: u8,
    object_map_y_byte_2c: u8,
) -> bool {
    viewport_contains_map_tile(
        viewport,
        object_map_x_byte_2b as i16,
        object_map_y_byte_2c as i16,
    )
}

/// Inclusive screen-grid maxima used by the viewport→map extent helper `059e6`:
/// x end capped at `0x63`, y end at `0x31`.
pub const VIEWPORT_MAP_EXTENT_X_MAX: i16 = 0x63;
pub const VIEWPORT_MAP_EXTENT_Y_MAX: i16 = 0x31;

/// Translation of the pure extent math at the start of `059e6`: given a map
/// origin `(map_x, map_y)` and the viewport size globals (`4057:0x0e` width,
/// `4057:0x0c` height), compute the inclusive map rectangle
/// `[map_x, end_x] × [map_y, end_y]` where
/// `end_x = min(map_x + width, 0x63)` and `end_y = min(map_y + height, 0x31)`.
pub fn viewport_map_extent(
    map_x: i16,
    map_y: i16,
    viewport_width: i16,
    viewport_height: i16,
) -> (i16, i16, i16, i16) {
    let mut end_y = map_y.wrapping_add(viewport_height);
    if end_y > VIEWPORT_MAP_EXTENT_Y_MAX {
        end_y = VIEWPORT_MAP_EXTENT_Y_MAX;
    }
    let mut end_x = map_x.wrapping_add(viewport_width);
    if end_x > VIEWPORT_MAP_EXTENT_X_MAX {
        end_x = VIEWPORT_MAP_EXTENT_X_MAX;
    }
    (map_x, map_y, end_x, end_y)
}

/// Graphics row counter value that triggers the vertical scroll bump in `0774e`.
pub const VERTICAL_SCROLL_ROW_TRIGGER: i16 = 0x35;
/// Replacement row limit written when the scroll bump fires (`0774e`).
pub const VERTICAL_SCROLL_ROW_BUMPED: i16 = 0x3e;

/// Translation of the vertical scroll-limit prologue of `0774e`: when the map
/// row width global `4057:0x0e` is `<= arg` and the graphics row counter
/// `5194:0x9ab` equals `0x35`, bump the row limit to `0x3e`; otherwise keep the
/// counter value. The subsequent tile-draw loop is a render boundary.
pub fn resolve_vertical_scroll_row_limit(
    map_row_width: i16,
    arg_row: i16,
    graphics_row_counter: i16,
) -> i16 {
    if map_row_width <= arg_row && graphics_row_counter == VERTICAL_SCROLL_ROW_TRIGGER {
        VERTICAL_SCROLL_ROW_BUMPED
    } else {
        graphics_row_counter
    }
}

/// Actor→viewport origin offsets used when `0570a` recenters on an invisible
/// tile's adventure object: left = object.x − 12, top = object.y − 8, then
/// clamped with [`clamp_viewport_left`] / [`clamp_viewport_top`].
pub const VIEWPORT_FOLLOW_ORIGIN_X_BIAS: i16 = 12;
pub const VIEWPORT_FOLLOW_ORIGIN_Y_BIAS: i16 = 8;

/// Translation of the recenter-on-actor origin math in `0570a` (visibility
/// callee returned 0): write `4057:0x114`/`0x116` from object map bytes
/// `+0x2b`/`+0x2c` minus the biases above, then clamp. Returns `(left, top)`.
pub fn viewport_origin_from_actor(object_map_x: u8, object_map_y: u8) -> (i16, i16) {
    let left =
        clamp_viewport_left((object_map_x as i16).wrapping_sub(VIEWPORT_FOLLOW_ORIGIN_X_BIAS));
    let top = clamp_viewport_top((object_map_y as i16).wrapping_sub(VIEWPORT_FOLLOW_ORIGIN_Y_BIAS));
    (left, top)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn clamp_viewport_top_matches_original() {
        assert_eq!(clamp_viewport_top(-1), 0);
        assert_eq!(clamp_viewport_top(0), 0);
        assert_eq!(clamp_viewport_top(17), 17);
        assert_eq!(clamp_viewport_top(0x22), 0x22);
        assert_eq!(clamp_viewport_top(0x23), 0x22);
    }

    #[test]
    fn clamp_viewport_left_matches_original() {
        assert_eq!(clamp_viewport_left(-1), 0);
        assert_eq!(clamp_viewport_left(0), 0);
        assert_eq!(clamp_viewport_left(38), 38);
        assert_eq!(clamp_viewport_left(0x4c), 0x4c);
        assert_eq!(clamp_viewport_left(0x4d), 0x4c);
    }

    #[test]
    fn viewport_contains_map_tile_matches_original_edges() {
        let viewport = ViewportWindow::new(10, 20, 24, 16);

        assert!(viewport_contains_map_tile(viewport, 10, 20));
        assert!(viewport_contains_map_tile(viewport, 33, 35));

        assert!(!viewport_contains_map_tile(viewport, 9, 20));
        assert!(!viewport_contains_map_tile(viewport, 34, 20));
        assert!(!viewport_contains_map_tile(viewport, 10, 19));
        assert!(!viewport_contains_map_tile(viewport, 10, 36));
    }

    #[test]
    fn viewport_contains_adventure_object_matches_original_object_position_bytes() {
        let viewport = ViewportWindow::new(10, 20, 24, 16);

        assert!(viewport_contains_adventure_object(viewport, 10, 20));
        assert!(viewport_contains_adventure_object(viewport, 33, 35));

        assert!(!viewport_contains_adventure_object(viewport, 9, 20));
        assert!(!viewport_contains_adventure_object(viewport, 34, 20));
        assert!(!viewport_contains_adventure_object(viewport, 10, 19));
        assert!(!viewport_contains_adventure_object(viewport, 10, 36));
    }

    #[test]
    fn viewport_map_extent_caps_at_grid_maxima() {
        assert_eq!(viewport_map_extent(50, 20, 24, 16), (50, 20, 74, 36));
        assert_eq!(viewport_map_extent(80, 40, 40, 20), (80, 40, 0x63, 0x31));
        assert_eq!(viewport_map_extent(10, 5, 8, 4), (10, 5, 18, 9));
    }

    #[test]
    fn resolve_vertical_scroll_row_limit_bumps_at_trigger() {
        assert_eq!(resolve_vertical_scroll_row_limit(10, 10, 0x35), 0x3e);
        assert_eq!(resolve_vertical_scroll_row_limit(10, 9, 0x35), 0x35);
        assert_eq!(resolve_vertical_scroll_row_limit(10, 10, 0x34), 0x34);
        assert_eq!(resolve_vertical_scroll_row_limit(11, 10, 0x35), 0x35);
    }

    #[test]
    fn viewport_origin_from_actor_applies_bias_and_clamps() {
        assert_eq!(viewport_origin_from_actor(20, 16), (8, 8));
        assert_eq!(viewport_origin_from_actor(5, 3), (0, 0));
        assert_eq!(viewport_origin_from_actor(0x50, 0x30), (0x44, 0x22));
    }
}
