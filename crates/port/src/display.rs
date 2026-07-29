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

/// The colours the driver will accept.
pub const LAST_COLOUR: u16 = 15;

/// What a requested colour resolves to.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum ColourChoice {
    /// Outside the range the driver accepts. Nothing is changed at all -- not
    /// the recorded colour, not the palette entry, and the driver is not told.
    OutOfRange,
    /// Colour nought resolves to nought without consulting the palette, so a
    /// palette that maps nought elsewhere is ignored for that one colour.
    Black,
    /// Everything else is looked up in the palette by its own number.
    FromPalette(u16),
}

/// Resolve a requested colour.
pub fn choose_colour(requested: u16) -> ColourChoice {
    match requested {
        _ if requested > LAST_COLOUR => ColourChoice::OutOfRange,
        0 => ColourChoice::Black,
        n => ColourChoice::FromPalette(n),
    }
}

#[cfg(test)]
mod colour_tests {
    use super::*;

    #[test]
    fn black_skips_the_palette_and_out_of_range_changes_nothing() {
        assert_eq!(choose_colour(0), ColourChoice::Black);
        assert_eq!(choose_colour(1), ColourChoice::FromPalette(1));
        assert_eq!(choose_colour(15), ColourChoice::FromPalette(15));
        assert_eq!(choose_colour(16), ColourChoice::OutOfRange);
        // Unsigned, so a large value is out of range rather than negative.
        assert_eq!(choose_colour(0xFFFF), ColourChoice::OutOfRange);
    }
}

/// The highest line style the driver accepts.
pub const LAST_STYLE: u16 = 11;

/// Whether a line style is one the driver will take.
///
/// Compared unsigned, so a value that looks negative is far too large rather
/// than below the range -- there is no "less than nought" to reject here.
pub fn style_is_valid(requested: u16) -> bool {
    requested <= LAST_STYLE
}

#[cfg(test)]
mod style_tests {
    use super::*;

    #[test]
    fn the_range_is_unsigned() {
        assert!(style_is_valid(0));
        assert!(style_is_valid(11));
        assert!(!style_is_valid(12));
        assert!(!style_is_valid(0xFFFF));
    }
}

/// The highest fill pattern and the highest variant within one.
pub const LAST_FILL: u16 = 4;
pub const LAST_FILL_VARIANT: u16 = 3;

/// Whether a fill and its variant are both ones the driver will take.
///
/// Both unsigned, and the two limits differ -- five patterns and four variants
/// -- so a value valid as one is not necessarily valid as the other.
pub fn fill_is_valid(fill: u16, variant: u16) -> bool {
    fill <= LAST_FILL && variant <= LAST_FILL_VARIANT
}

#[cfg(test)]
mod fill_tests {
    use super::*;

    #[test]
    fn the_two_limits_are_not_the_same() {
        assert!(fill_is_valid(4, 3));
        assert!(!fill_is_valid(5, 3));
        assert!(!fill_is_valid(4, 4));
        // Four is a valid fill and an invalid variant.
        assert!(fill_is_valid(4, 0));
        assert!(!fill_is_valid(0, 4));
    }
}

/// Whether a rectangle fits inside the driver's limits.
///
/// The four arguments are two horizontal coordinates and then two vertical
/// ones, not two corners: the original tests the first pair against one limit
/// and the second pair against the other. Reading them as points would compare
/// a vertical coordinate against a horizontal bound.
///
/// Compared unsigned and only against the upper bound -- there is no lower one,
/// so a coordinate that would be negative is simply enormous and refused.
pub fn rectangle_within(
    left: u16,
    right: u16,
    top: u16,
    bottom: u16,
    widest: u16,
    tallest: u16,
) -> bool {
    left <= widest && right <= widest && top <= tallest && bottom <= tallest
}

#[cfg(test)]
mod rectangle_tests {
    use super::*;

    #[test]
    fn both_of_each_pair_are_tested_against_their_own_limit() {
        assert!(rectangle_within(0, 639, 0, 479, 639, 479));
        assert!(!rectangle_within(0, 640, 0, 479, 639, 479));
        assert!(!rectangle_within(0, 639, 0, 480, 639, 479));
        // A vertical coordinate against the horizontal bound would pass here.
        assert!(!rectangle_within(0, 639, 0, 600, 639, 479));
    }
}

/// A rectangle as the driver wants it: a corner and a size.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct Extent {
    pub left: u16,
    pub top: u16,
    pub width: u16,
    pub height: u16,
}

/// Turn two corners into a corner and a size, whichever way round they came.
///
/// The size is a difference and not a count, so a rectangle from ten to ten is
/// nought wide rather than one wide -- the far edge is not included.
pub fn normalise_rectangle(x1: u16, y1: u16, x2: u16, y2: u16) -> Extent {
    let (left, right) = if x1 >= x2 { (x2, x1) } else { (x1, x2) };
    let (top, bottom) = if y1 >= y2 { (y2, y1) } else { (y1, y2) };
    Extent {
        left,
        top,
        width: right.wrapping_sub(left),
        height: bottom.wrapping_sub(top),
    }
}

#[cfg(test)]
mod extent_tests {
    use super::*;

    #[test]
    fn corners_may_arrive_either_way_round() {
        let a = normalise_rectangle(10, 20, 30, 40);
        let b = normalise_rectangle(30, 40, 10, 20);
        assert_eq!(a, b);
        assert_eq!(
            a,
            Extent {
                left: 10,
                top: 20,
                width: 20,
                height: 20
            }
        );
    }

    #[test]
    fn the_size_is_a_difference_not_a_count() {
        let a = normalise_rectangle(10, 10, 10, 10);
        assert_eq!(a.width, 0);
        assert_eq!(a.height, 0);
    }
}

/// The highest text setting, on a range that is checked *signed*.
pub const LAST_TEXT_SETTING: i16 = 2;

/// Whether a pair of text settings are both in range.
///
/// Checked signed, unlike the style and fill ranges, so this one has a lower
/// bound that can actually be crossed: a negative setting is rejected for being
/// negative rather than for being enormous. The three range checks in this
/// program are not the same check with different numbers.
pub fn text_settings_are_valid(first: i16, second: i16) -> bool {
    (0..=LAST_TEXT_SETTING).contains(&first) && (0..=LAST_TEXT_SETTING).contains(&second)
}

#[cfg(test)]
mod text_setting_tests {
    use super::*;

    #[test]
    fn this_range_is_signed_where_the_others_are_not() {
        assert!(text_settings_are_valid(0, 2));
        assert!(!text_settings_are_valid(3, 0));
        // A negative is rejected as negative. The unsigned checks would see
        // this as far too large -- same answer, different reason, and the
        // difference shows on any value that is negative but small.
        assert!(!text_settings_are_valid(-1, 0));
        assert!(!text_settings_are_valid(0, -1));
    }
}

/// Whether a drawing window is one the driver will accept.
///
/// Six checks with three different comparisons, and the mixture is the point.
/// The near corner must not be negative -- signed, so it has a real lower
/// bound. The far corner must fit the display -- unsigned, so a negative one is
/// enormous and refused for that instead. And the far corner must not be before
/// the near one -- signed again, which is what stops a window being inside out.
pub fn window_is_valid(
    left: i16,
    top: i16,
    right: u16,
    bottom: u16,
    widest: u16,
    tallest: u16,
) -> bool {
    left >= 0
        && top >= 0
        && right <= widest
        && bottom <= tallest
        && right as i16 >= left
        && bottom as i16 >= top
}

#[cfg(test)]
mod window_tests {
    use super::*;

    #[test]
    fn a_window_may_not_be_inside_out() {
        assert!(window_is_valid(0, 0, 100, 100, 639, 479));
        assert!(!window_is_valid(100, 0, 50, 100, 639, 479));
        assert!(!window_is_valid(0, 100, 100, 50, 639, 479));
    }

    #[test]
    fn the_near_corner_has_a_lower_bound_and_the_far_one_does_not() {
        assert!(!window_is_valid(-1, 0, 100, 100, 639, 479));
        assert!(!window_is_valid(0, -1, 100, 100, 639, 479));
        // The far corner is compared unsigned against the display, so a
        // negative there is refused for being huge rather than for being below
        // nought -- and then never reaches the inside-out test.
        assert!(!window_is_valid(0, 0, 0xFFFF, 100, 639, 479));
    }

    #[test]
    fn a_window_may_be_a_single_point() {
        assert!(window_is_valid(10, 10, 10, 10, 639, 479));
    }
}
