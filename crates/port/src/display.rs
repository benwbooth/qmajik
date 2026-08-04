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
/// mixture is not an accident to be tidied away. The unsigned checks run
/// first, so with ordinary positive screen bounds a coordinate of -1 is seen
/// as 65535 and rejected at the right or bottom edge. The signed lower checks
/// remain observable when a caller supplies high-bit upper bounds.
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

/// One endpoint in the graphics driver's line clipper.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct ClipPoint {
    pub x: u16,
    pub y: u16,
}

/// Scratch state the original clipper leaves in its private data segment.
///
/// `endpoints` is absent only on the two fast paths, where clipping is
/// disabled or both endpoints are already visible. The delta words are
/// written later still: a signed subtraction overflow can leave neither or
/// only the horizontal one behind.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct ClipWorkspace {
    pub state: u8,
    pub endpoints: Option<[ClipPoint; 2]>,
    pub delta_x: Option<u16>,
    pub delta_y: Option<u16>,
}

/// Everything observable about one call to the graphics driver's line
/// clipper, including its path-dependent instruction count.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct ClipLineResult {
    pub accepted: bool,
    pub endpoints: [ClipPoint; 2],
    pub workspace: ClipWorkspace,
    pub instructions: u64,
}

fn point_visible_with_cost(
    point: ClipPoint,
    clip: ClipRectangle,
    clipping_off: bool,
) -> (bool, u64) {
    if clipping_off {
        return (true, 4);
    }
    if point.x > clip.right {
        return (false, 6);
    }
    if point.y > clip.bottom {
        return (false, 8);
    }
    if (point.x as i16) < clip.left as i16 {
        return (false, 10);
    }
    ((point.y as i16) >= clip.top as i16, 12)
}

fn line_outcode_with_cost(point: ClipPoint, clip: ClipRectangle) -> (u8, u64) {
    let mut code = 0;
    let mut instructions = 13;
    if (point.x as i16) < clip.left as i16 {
        code = 1;
        instructions += 1;
    }
    if (point.x as i16) > clip.right as i16 {
        code = 2;
        instructions += 1;
    }
    if (point.y as i16) < clip.top as i16 {
        code += 4;
        instructions += 1;
    }
    if (point.y as i16) > clip.bottom as i16 {
        code += 8;
        instructions += 1;
    }
    (code, instructions)
}

fn rejected(workspace: ClipWorkspace, instructions_before_outer_tail: u64) -> ClipLineResult {
    ClipLineResult {
        accepted: false,
        endpoints: [ClipPoint {
            x: 0xFFFF,
            y: 0xFFFF,
        }; 2],
        workspace: ClipWorkspace {
            state: 0,
            ..workspace
        },
        // The outer function tests the state and runs its seven-instruction
        // rejection tail.
        instructions: instructions_before_outer_tail + 9,
    }
}

fn accepted_after_loop(
    workspace: ClipWorkspace,
    instructions_before_outer_tail: u64,
) -> ClipLineResult {
    ClipLineResult {
        accepted: true,
        endpoints: workspace.endpoints.expect("clip loop has endpoint state"),
        workspace,
        // The outer function tests the state, reloads four registers, sets
        // carry and returns.
        instructions: instructions_before_outer_tail + 8,
    }
}

/// Clip a line exactly as the linked BGIOVR module does.
///
/// This is Cohen-Sutherland in broad outline, but the observable details are
/// the 8086 implementation's: visibility and outcodes do not use the same
/// signedness, endpoint deltas reject on signed-word overflow, intersections
/// use a signed 32-bit product followed by signed division, and all endpoint
/// additions wrap to sixteen bits.
pub fn clip_line(
    first: ClipPoint,
    second: ClipPoint,
    clip: ClipRectangle,
    clipping_off: bool,
) -> ClipLineResult {
    const LINE_INTACT: u8 = 1;
    const LINE_CLIPPED: u8 = 2;

    let mut instructions = 3;
    let mut workspace = ClipWorkspace {
        state: LINE_INTACT,
        endpoints: None,
        delta_x: None,
        delta_y: None,
    };

    if clipping_off {
        return ClipLineResult {
            accepted: true,
            endpoints: [first, second],
            workspace,
            instructions: instructions + 2,
        };
    }

    let (first_visible, first_visible_cost) = point_visible_with_cost(first, clip, clipping_off);
    instructions += 1 + first_visible_cost + 1;
    if first_visible {
        // Exchange both endpoint register pairs, test the second, then put
        // them back before acting on the answer.
        instructions += 2;
        let (second_visible, second_visible_cost) =
            point_visible_with_cost(second, clip, clipping_off);
        instructions += 1 + second_visible_cost + 2 + 1;
        if second_visible {
            return ClipLineResult {
                accepted: true,
                endpoints: [first, second],
                workspace,
                instructions: instructions + 1,
            };
        }
    }

    let mut current = first;
    let mut other = second;
    workspace.endpoints = Some([current, other]);
    // Four stores and the call into the cutting loop.
    instructions += 5;

    // The cutting loop checks once before calculating the deltas. This is
    // redundant for ordinary rectangles after the fast visibility tests, but
    // is observable for deliberately malformed bounds.
    let (initial_current_code, initial_current_cost) = line_outcode_with_cost(current, clip);
    let (initial_other_code, initial_other_cost) = line_outcode_with_cost(other, clip);
    instructions += 7 + initial_current_cost + initial_other_cost;
    if initial_current_code | initial_other_code == 0 {
        // The cutting loop's return, followed by the outer accept tail.
        return accepted_after_loop(workspace, instructions + 1);
    }

    instructions += 3;
    let (delta_x, overflow_x) = (other.x as i16).overflowing_sub(current.x as i16);
    if overflow_x {
        // Signed overflow jumps through the inner copy of the seven
        // instruction rejection tail before returning to the outer one.
        return rejected(workspace, instructions + 7);
    }
    workspace.delta_x = Some(delta_x as u16);
    instructions += 1;

    instructions += 3;
    let (delta_y, overflow_y) = (other.y as i16).overflowing_sub(current.y as i16);
    if overflow_y {
        return rejected(workspace, instructions + 7);
    }
    workspace.delta_y = Some(delta_y as u16);
    instructions += 1;

    loop {
        let (current_code, current_cost) = line_outcode_with_cost(current, clip);
        let (other_code, other_cost) = line_outcode_with_cost(other, clip);
        instructions += 8 + current_cost + other_cost;
        if current_code | other_code == 0 {
            workspace.endpoints = Some([current, other]);
            return accepted_after_loop(workspace, instructions + 1);
        }

        instructions += 2;
        if current_code & other_code != 0 {
            workspace.endpoints = Some([current, other]);
            // Store state zero and return from the cutting loop.
            return rejected(workspace, instructions + 2);
        }

        instructions += 2;
        let swapped = current_code == 0;
        if swapped {
            std::mem::swap(&mut current, &mut other);
            // The call and the seven instructions in the swap helper.
            instructions += 8;
        }
        workspace.state = LINE_CLIPPED;
        instructions += 1;

        instructions += 2;
        if delta_x == 0 {
            instructions += 3;
            if (current.y as i16) < clip.top as i16 {
                current.y = clip.top;
                instructions += 2;
            }
            instructions += 3;
            if (current.y as i16) > clip.bottom as i16 {
                current.y = clip.bottom;
                instructions += 1;
            }
            instructions += 1;
        } else if delta_y == 0 {
            // The horizontal-delta branch fell through to the second
            // compare and branch.
            instructions += 2;
            instructions += 3;
            if (current.x as i16) < clip.left as i16 {
                current.x = clip.left;
                instructions += 2;
            }
            instructions += 3;
            if (current.x as i16) > clip.right as i16 {
                current.x = clip.right;
                instructions += 1;
            }
            instructions += 1;
        } else {
            // Both delta tests and their branches execute on the general
            // intersection path.
            instructions += 2;
            instructions += 3;
            if (current.x as i16) < clip.left as i16 {
                let distance = clip.left.wrapping_sub(current.x) as i16;
                let intersection = i32::from(distance) * i32::from(delta_y) / i32::from(delta_x);
                current.y = current.y.wrapping_add(intersection as u16);
                current.x = clip.left;
                // Load, push, call, helper body, pop and jump.
                instructions += 10;
            } else {
                instructions += 3;
                if (current.x as i16) > clip.right as i16 {
                    let distance = clip.right.wrapping_sub(current.x) as i16;
                    let intersection =
                        i32::from(distance) * i32::from(delta_y) / i32::from(delta_x);
                    current.y = current.y.wrapping_add(intersection as u16);
                    current.x = clip.right;
                    // Push, call, helper body, pop and jump.
                    instructions += 9;
                } else {
                    instructions += 3;
                    if (current.y as i16) < clip.top as i16 {
                        let distance = clip.top.wrapping_sub(current.y) as i16;
                        let intersection =
                            i32::from(distance) * i32::from(delta_x) / i32::from(delta_y);
                        current.x = current.x.wrapping_add(intersection as u16);
                        current.y = clip.top;
                        instructions += 10;
                    } else {
                        instructions += 3;
                        if (current.y as i16) > clip.bottom as i16 {
                            let distance = clip.bottom.wrapping_sub(current.y) as i16;
                            let intersection =
                                i32::from(distance) * i32::from(delta_x) / i32::from(delta_y);
                            current.x = current.x.wrapping_add(intersection as u16);
                            current.y = clip.bottom;
                            instructions += 8;
                        }
                    }
                }
            }
        }

        instructions += 2;
        if swapped {
            std::mem::swap(&mut current, &mut other);
            instructions += 8;
        }
        // Jump back to the second pair of outcode checks.
        instructions += 1;
        workspace.endpoints = Some([current, other]);
    }
}

/// Result of the driver's rectangle gate at BGIOVR code offset `0x1310`.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct ClipRectangleResult {
    pub accepted: bool,
    pub endpoints: [ClipPoint; 2],
    pub workspace: Option<ClipWorkspace>,
    pub instructions: u64,
}

fn clamp_coordinate_with_cost(value: u16, lower: u16, upper: u16) -> (u16, u64) {
    if (value as i16) < lower as i16 {
        return (lower, 4);
    }
    if value > upper {
        return (upper, 6);
    }
    (value, 5)
}

fn merge_clip_workspaces(earlier: ClipWorkspace, later: ClipWorkspace) -> ClipWorkspace {
    ClipWorkspace {
        state: later.state,
        endpoints: later.endpoints.or(earlier.endpoints),
        delta_x: later.delta_x.or(earlier.delta_x),
        delta_y: later.delta_y.or(earlier.delta_y),
    }
}

/// Decide whether a rectangle reaches the clip area and clamp its corners.
///
/// The original tests the line between the two supplied corners. On failure
/// it retries after exchanging the two Y registers *without restoring the
/// endpoints that `clip_line` replaced with `0xFFFF`*. That makes the retry
/// look accidental, but it is preserved here because it changes the private
/// scratch state and can matter for unusual bounds. If either test succeeds,
/// the original corners—not the clipped trial endpoints—are clamped and
/// returned.
pub fn clip_rectangle(
    first: ClipPoint,
    second: ClipPoint,
    clip: ClipRectangle,
    clipping_off: bool,
) -> ClipRectangleResult {
    if clipping_off {
        return ClipRectangleResult {
            accepted: true,
            endpoints: [first, second],
            workspace: None,
            instructions: 4,
        };
    }

    // Clipping-switch test, four register pushes, call, and carry test.
    let first_trial = clip_line(first, second, clip, clipping_off);
    let mut instructions = 8 + first_trial.instructions;
    let (accepted, workspace) = if first_trial.accepted {
        // Four pops and the branch on the preserved carry.
        instructions += 5;
        (true, first_trial.workspace)
    } else {
        let mut alternate = first_trial.endpoints;
        let first_y = alternate[0].y;
        alternate[0].y = alternate[1].y;
        alternate[1].y = first_y;
        let second_trial = clip_line(alternate[0], alternate[1], clip, clipping_off);
        let combined_workspace =
            merge_clip_workspaces(first_trial.workspace, second_trial.workspace);
        // Y exchange, second call, four pops, and the carry test.
        instructions += 7 + second_trial.instructions;
        if !second_trial.accepted {
            return ClipRectangleResult {
                accepted: false,
                endpoints: [first, second],
                workspace: Some(combined_workspace),
                instructions: instructions + 1,
            };
        }
        (true, combined_workspace)
    };
    debug_assert!(accepted);

    let (first_x, first_x_cost) = clamp_coordinate_with_cost(first.x, clip.left, clip.right);
    let (second_x, second_x_cost) = clamp_coordinate_with_cost(second.x, clip.left, clip.right);
    let (first_y, first_y_cost) = clamp_coordinate_with_cost(first.y, clip.top, clip.bottom);
    let (second_y, second_y_cost) = clamp_coordinate_with_cost(second.y, clip.top, clip.bottom);
    // Four bound/register setup moves, four calls, six exchanges, STC and RET.
    instructions += 16 + first_x_cost + second_x_cost + first_y_cost + second_y_cost;

    ClipRectangleResult {
        accepted: true,
        endpoints: [
            ClipPoint {
                x: first_x,
                y: first_y,
            },
            ClipPoint {
                x: second_x,
                y: second_y,
            },
        ],
        workspace: Some(workspace),
        instructions,
    }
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
    fn negative_coordinates_fail_the_earlier_unsigned_upper_bound() {
        assert!(!clip_point_visible(0xFFFF, 10, CLIP, false));
        assert!(clip_point_visible(0xFFFF, 0xFFFF, CLIP, true));
    }

    #[test]
    fn line_clipping_preserves_fast_paths_and_cuts_crossing_lines() {
        let inside = clip_line(
            ClipPoint { x: 10, y: 20 },
            ClipPoint { x: 30, y: 40 },
            CLIP,
            false,
        );
        assert!(inside.accepted);
        assert_eq!(
            inside.endpoints,
            [ClipPoint { x: 10, y: 20 }, ClipPoint { x: 30, y: 40 }]
        );
        assert_eq!(inside.workspace.endpoints, None);

        let crossing = clip_line(
            ClipPoint { x: 0xFFF6, y: 200 },
            ClipPoint { x: 650, y: 200 },
            CLIP,
            false,
        );
        assert!(crossing.accepted);
        assert_eq!(
            crossing.endpoints,
            [ClipPoint { x: 0, y: 200 }, ClipPoint { x: 639, y: 200 }]
        );
        assert_eq!(crossing.workspace.state, 2);
    }

    #[test]
    fn line_clipping_rejects_shared_outcodes_and_signed_delta_overflow() {
        let above = clip_line(
            ClipPoint { x: 10, y: 0xFFF6 },
            ClipPoint { x: 30, y: 0xFFEC },
            CLIP,
            false,
        );
        assert!(!above.accepted);
        assert_eq!(
            above.endpoints,
            [ClipPoint {
                x: 0xFFFF,
                y: 0xFFFF
            }; 2]
        );

        let overflow = clip_line(
            ClipPoint { x: 0x8000, y: 10 },
            ClipPoint { x: 0x7FFF, y: 20 },
            CLIP,
            false,
        );
        assert!(!overflow.accepted);
        assert_eq!(overflow.workspace.delta_x, None);
    }

    #[test]
    fn rectangle_gate_clamps_intersecting_corners_and_preserves_rejected_ones() {
        let crossing = clip_rectangle(
            ClipPoint { x: 0xFFF6, y: 100 },
            ClipPoint { x: 650, y: 400 },
            CLIP,
            false,
        );
        assert!(crossing.accepted);
        assert_eq!(
            crossing.endpoints,
            [ClipPoint { x: 0, y: 100 }, ClipPoint { x: 639, y: 400 }]
        );

        let rejected = clip_rectangle(
            ClipPoint { x: 0xFFF6, y: 100 },
            ClipPoint { x: 0xFFEC, y: 400 },
            CLIP,
            false,
        );
        assert!(!rejected.accepted);
        assert_eq!(
            rejected.endpoints,
            [
                ClipPoint { x: 0xFFF6, y: 100 },
                ClipPoint { x: 0xFFEC, y: 400 }
            ]
        );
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

/// The highest fill pattern the BGI front end accepts.
pub const LAST_FILL_PATTERN: u16 = 11;

/// Whether a fill pattern is one the BGI front end will take.
///
/// Compared unsigned, so a value that looks negative is far too large rather
/// than below the range -- there is no "less than nought" to reject here.
pub fn fill_pattern_is_valid(requested: u16) -> bool {
    requested <= LAST_FILL_PATTERN
}

#[cfg(test)]
mod fill_pattern_tests {
    use super::*;

    #[test]
    fn the_range_is_unsigned() {
        assert!(fill_pattern_is_valid(0));
        assert!(fill_pattern_is_valid(11));
        assert!(!fill_pattern_is_valid(12));
        assert!(!fill_pattern_is_valid(0xFFFF));
    }
}

/// The highest line style and the highest supported thickness value.
pub const LAST_LINE_STYLE: u16 = 4;
pub const LAST_LINE_THICKNESS: u16 = 3;

/// Whether a line style and its thickness are both ones the BGI front end
/// will take.
///
/// Both unsigned, and the two limits differ -- five patterns and four variants
/// -- so a value valid as one is not necessarily valid as the other.
pub fn line_style_is_valid(style: u16, thickness: u16) -> bool {
    style <= LAST_LINE_STYLE && thickness <= LAST_LINE_THICKNESS
}

#[cfg(test)]
mod line_style_tests {
    use super::*;

    #[test]
    fn the_two_limits_are_not_the_same() {
        assert!(line_style_is_valid(4, 3));
        assert!(!line_style_is_valid(5, 3));
        assert!(!line_style_is_valid(4, 4));
        // Four is a valid style and an invalid thickness.
        assert!(line_style_is_valid(4, 0));
        assert!(!line_style_is_valid(0, 4));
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
