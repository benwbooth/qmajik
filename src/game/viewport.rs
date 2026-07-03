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

pub const fn viewport_contains_map_tile_05c03(
    viewport: ViewportWindow,
    map_x: i16,
    map_y: i16,
) -> bool {
    map_x >= viewport.left_x
        && map_x < viewport.left_x + viewport.width_tiles
        && map_y >= viewport.top_y
        && map_y < viewport.top_y + viewport.height_tiles
}

pub const fn viewport_contains_adventure_object_05bb1(
    viewport: ViewportWindow,
    object_map_x_byte_2b: u8,
    object_map_y_byte_2c: u8,
) -> bool {
    viewport_contains_map_tile_05c03(
        viewport,
        object_map_x_byte_2b as i16,
        object_map_y_byte_2c as i16,
    )
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn clamp_viewport_top_matches_function_056b0() {
        assert_eq!(clamp_viewport_top(-1), 0);
        assert_eq!(clamp_viewport_top(0), 0);
        assert_eq!(clamp_viewport_top(17), 17);
        assert_eq!(clamp_viewport_top(0x22), 0x22);
        assert_eq!(clamp_viewport_top(0x23), 0x22);
    }

    #[test]
    fn clamp_viewport_left_matches_function_056dd() {
        assert_eq!(clamp_viewport_left(-1), 0);
        assert_eq!(clamp_viewport_left(0), 0);
        assert_eq!(clamp_viewport_left(38), 38);
        assert_eq!(clamp_viewport_left(0x4c), 0x4c);
        assert_eq!(clamp_viewport_left(0x4d), 0x4c);
    }

    #[test]
    fn viewport_contains_map_tile_matches_function_05c03_edges() {
        let viewport = ViewportWindow::new(10, 20, 24, 16);

        assert!(viewport_contains_map_tile_05c03(viewport, 10, 20));
        assert!(viewport_contains_map_tile_05c03(viewport, 33, 35));

        assert!(!viewport_contains_map_tile_05c03(viewport, 9, 20));
        assert!(!viewport_contains_map_tile_05c03(viewport, 34, 20));
        assert!(!viewport_contains_map_tile_05c03(viewport, 10, 19));
        assert!(!viewport_contains_map_tile_05c03(viewport, 10, 36));
    }

    #[test]
    fn viewport_contains_adventure_object_matches_function_05bb1_bytes_2b_2c() {
        let viewport = ViewportWindow::new(10, 20, 24, 16);

        assert!(viewport_contains_adventure_object_05bb1(viewport, 10, 20));
        assert!(viewport_contains_adventure_object_05bb1(viewport, 33, 35));

        assert!(!viewport_contains_adventure_object_05bb1(viewport, 9, 20));
        assert!(!viewport_contains_adventure_object_05bb1(viewport, 34, 20));
        assert!(!viewport_contains_adventure_object_05bb1(viewport, 10, 19));
        assert!(!viewport_contains_adventure_object_05bb1(viewport, 10, 36));
    }
}
