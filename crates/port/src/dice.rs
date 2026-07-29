//! Rolling, and the rules about how the game turns randomness into numbers.

/// Roll a die with the given number of faces, numbered from one.
///
/// `draw` is a number from the generator; keeping it an argument rather than
/// drawing inside means the sequence stays the caller's business, which is what
/// makes this testable against known values.
///
/// A die of no faces answers one. The widening to 32 bits before the remainder
/// is signed, so a negative face count gives a roll at or below zero rather
/// than a huge one.
pub fn roll_die(draw: i16, faces: i16) -> i16 {
    if faces == 0 {
        return 1;
    }
    (i32::from(draw) % i32::from(faces)) as i16 + 1
}

/// A roll centred on a value: the base, plus a roll of the spread, less half
/// the spread.
///
/// The halving truncates and the roll is one-based, so the result leans upward
/// of the base by half a point on an even spread -- a spread of four gives base
/// minus one to base plus two, not a symmetric range.
pub fn centred_roll(base: i16, spread: i16, drawn: i16) -> i16 {
    base.wrapping_add(roll_die(drawn, spread))
        .wrapping_sub(spread / 2)
}

/// Clamp a value into nought and a ceiling.
///
/// Both ceilings the game uses stop one below a round number -- ninety-nine and
/// forty-nine -- so nothing measured through them can reach the total it is a
/// fraction of.
pub fn clamp_to(value: i16, ceiling: i16) -> i16 {
    value.clamp(0, ceiling)
}

/// Which fifth of its maximum a value sits in, counted from the top.
///
/// The band width is the maximum divided by five and truncated, so the bands do
/// not quite cover the range: with a maximum of twelve the width is two and the
/// bands reach only down to two, leaving anything below in no band at all. That
/// answers nought -- the same as the topmost band -- so a full value and a
/// nearly empty one are reported alike.
pub fn band_of_five(maximum: i16, current: i16) -> u16 {
    const BANDS: i16 = 5;
    let step = maximum / BANDS;
    for band in 0..BANDS {
        let upper = maximum.wrapping_sub(step.wrapping_mul(band));
        let lower = maximum.wrapping_sub(step.wrapping_mul(band + 1));
        if upper >= current && lower <= current {
            return band as u16;
        }
    }
    0
}

/// The base difficulty for a level, which falls as the level rises.
///
/// The bands are inclusive at the top: a level of exactly seven is worth
/// seventy-five and not a hundred.
pub fn base_difficulty(level: i16) -> u16 {
    match level {
        ..=6 => 100,
        7..=11 => 75,
        12..=16 => 50,
        _ => 25,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_roll_is_one_based_and_never_exceeds_its_faces() {
        for draw in [0, 1, 2, 32_766, 32_767] {
            assert!((1..=6).contains(&roll_die(draw, 6)));
        }
        assert_eq!(roll_die(12_345, 0), 1);
        assert_eq!(roll_die(31_337, 1), 1);
    }

    #[test]
    fn an_even_spread_leans_above_the_base() {
        assert_eq!(centred_roll(10, 4, 0), 9);
        assert_eq!(centred_roll(10, 4, 3), 12);
    }

    #[test]
    fn the_ceiling_is_one_below_the_round_number() {
        assert_eq!(clamp_to(100, 99), 99);
        assert_eq!(clamp_to(-1, 99), 0);
        assert_eq!(clamp_to(i16::MIN, 49), 0);
    }

    #[test]
    fn boundaries_belong_to_the_higher_band() {
        assert_eq!(band_of_five(100, 100), 0);
        assert_eq!(band_of_five(100, 80), 0);
        assert_eq!(band_of_five(100, 79), 1);
        // Truncation leaves the bottom uncovered, and it reads as the top.
        assert_eq!(band_of_five(12, 0), 0);
    }

    #[test]
    fn the_difficulty_bands_are_inclusive_at_the_top() {
        assert_eq!(base_difficulty(6), 100);
        assert_eq!(base_difficulty(7), 75);
        assert_eq!(base_difficulty(17), 25);
        assert_eq!(base_difficulty(-1), 100);
    }
}
