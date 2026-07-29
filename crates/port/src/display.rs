//! Deciding what reaches the screen.

/// The clipping rectangle a point is tested against.
#[derive(Clone, Copy, Debug)]
pub struct ClipRectangle {
    pub left: u16,
    pub top: u16,
    pub right: u16,
    pub bottom: u16,
}

/// Whether a point is inside the clipping rectangle.
///
/// The two upper bounds are unsigned and the two lower bounds signed, and the
/// mixture is not an accident to be tidied away: a coordinate past the right
/// edge is rejected as a large unsigned number, while a negative one is
/// rejected as a small signed one. So a point at x = -1 is outside by the left
/// test rather than accidentally inside by the right.
pub fn clip_point_visible(x: u16, y: u16, clip: ClipRectangle, clipping_off: bool) -> bool {
    if clipping_off {
        return true;
    }
    if x > clip.right || y > clip.bottom {
        return false;
    }
    if (x as i16) < clip.left as i16 || (y as i16) < clip.top as i16 {
        return false;
    }
    true
}

/// Whether a video mode is one of the group the game treats differently.
///
/// The original inverts one comparison rather than spending an instruction on
/// its opposite, so reading the answer out means following the complement as
/// well as the compares. It comes to modes below two, and six to seven.
pub fn classify_video_mode(mode: u8) -> bool {
    mode < 2 || (6..8).contains(&mode)
}

#[cfg(test)]
mod tests {
    use super::*;

    const CLIP: ClipRectangle = ClipRectangle {
        left: 0,
        top: 0,
        right: 639,
        bottom: 479,
    };

    #[test]
    fn points_inside_the_rectangle_are_visible() {
        assert!(clip_point_visible(0, 0, CLIP, false));
        assert!(clip_point_visible(639, 479, CLIP, false));
        assert!(!clip_point_visible(640, 0, CLIP, false));
    }

    #[test]
    fn negative_coordinates_fail_the_signed_lower_bound() {
        // Getting this backwards would let points off the left edge draw at the
        // far right.
        assert!(!clip_point_visible(0xFFFF, 10, CLIP, false));
        assert!(clip_point_visible(0xFFFF, 0xFFFF, CLIP, true));
    }

    #[test]
    fn the_video_mode_group_is_two_ranges() {
        for mode in [0, 1, 6, 7] {
            assert!(classify_video_mode(mode));
        }
        for mode in [2, 5, 8, 19] {
            assert!(!classify_video_mode(mode));
        }
    }
}
