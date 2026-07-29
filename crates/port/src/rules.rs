//! The game's own rules.

use crate::machine::{signed, Machine, Reg};

/// Where the thing being measured hangs off its holder, and the two numbers
/// that describe it.
const HOLDER_MEASURED: u32 = 0x14;
const MEASURED_MAXIMUM: u32 = 0xE;
const MEASURED_CURRENT: u32 = 0x10;
/// How many bands the range is cut into.
const BANDS: i16 = 5;
use crate::turbo_c::draw_random;

/// Original: MAJIK+0x07A53 (0F5E:0573), entered by far call, called from 127
/// sites -- more than anything else in the binary.
///
/// Roll a die with the given number of faces, numbered from one.
///
/// Two details matter more than the arithmetic. A roll of zero faces answers
/// one *without drawing*, so a caller that asks for an impossible die does not
/// disturb the sequence every other roll depends on. And the original widens
/// both the draw and the face count to 32 bits before taking the remainder,
/// which is why it reaches for the long-remainder helper rather than the
/// hardware divide -- the widening is signed, so a negative face count gives a
/// negative remainder and a roll at or below zero.
pub fn roll_die(draw: i16, faces: i16) -> i16 {
    if faces == 0 {
        return 1;
    }
    (i32::from(draw) % i32::from(faces)) as i16 + 1
}

/// Original: MAJIK+0x05923 (0C2D:1753), entered by far call, 139 times from 12
/// sites.
///
/// Roll a pool of dice and add a base: the game's whole notion of a random
/// quantity, written the way a rulebook writes one.
///
/// A die of no faces returns the base *without rolling at all* -- not even
/// once, and without disturbing the generator. That is a stronger statement
/// than [`roll_die`]'s own guard, which still answers one per roll: here the
/// loop is skipped entirely, so a pool of five no-faced dice adds nothing
/// rather than five.
///
/// A count of zero or less also rolls nothing, because the count is signed and
/// tested before the first roll.
pub fn roll_dice_pool_abi(m: &mut dyn Machine) {
    let base = signed(m.arg16(0));
    let count = signed(m.arg16(1));
    let faces = signed(m.arg16(2));

    if faces == 0 {
        m.set_reg(Reg::Ax, base as u16);
        return;
    }

    let mut total = base;
    for _ in 0..count.max(0) {
        let (_, drawn) = draw_random(m);
        total = total.wrapping_add(roll_die(signed(drawn), faces));
    }
    m.set_reg(Reg::Ax, total as u16);
}

pub fn roll_die_abi(m: &mut dyn Machine) {
    let faces = signed(m.arg16(0));
    if faces == 0 {
        // Deliberately before the draw: the original returns here without
        // touching the generator.
        m.set_reg(Reg::Ax, 1);
        return;
    }
    let (_, drawn) = draw_random(m);
    m.set_reg(Reg::Ax, roll_die(signed(drawn), faces) as u16);
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_roll_is_one_based_and_never_exceeds_its_faces() {
        for draw in [0, 1, 2, 32_766, 32_767] {
            let roll = roll_die(draw, 6);
            assert!((1..=6).contains(&roll), "draw {draw} gave {roll}");
        }
    }

    #[test]
    fn zero_faces_answers_one() {
        assert_eq!(roll_die(12_345, 0), 1);
    }

    #[test]
    fn a_single_face_always_answers_one() {
        assert_eq!(roll_die(31_337, 1), 1);
    }
}

/// The largest value each clamp allows through.
///
/// Four of these exist, differing only in the ceiling, and each is written out
/// in full in the original. Two stop one below a round number -- ninety-nine
/// and forty-nine -- so neither can reach the total it is a fraction of. The
/// other two stop at particular sizes rather than near round ones.
const LARGEST_PERCENTAGE: i16 = 99;
const LARGEST_LEVEL_STEP: i16 = 49;
const LARGEST_SMALL_INDEX: i16 = 0x22;
const LARGEST_WIDE_INDEX: i16 = 0x4C;

/// The shared body: nought at the bottom, the given ceiling at the top.
///
/// The comparisons are signed, so a negative becomes nought rather than a very
/// large positive -- which is the only thing that makes these clamps and not
/// masks.
fn clamp_to(m: &mut dyn Machine, ceiling: i16) {
    let clamped = signed(m.arg16(0)).clamp(0, ceiling);
    m.set_reg(Reg::Ax, clamped as u16);
}

/// Original: MAJIK+0x20B97 (25F8:2D17), entered by far call, 4 times from 3
/// sites.
///
/// Clamp a value into nought to ninety-nine.
///
/// The upper bound is ninety-nine rather than a hundred, so nothing that goes
/// through here can ever reach certainty -- whatever it measures always leaves
/// at least one chance in a hundred the other way.
pub fn clamp_percentage(value: i16) -> i16 {
    value.clamp(0, LARGEST_PERCENTAGE)
}

pub fn clamp_percentage_abi(m: &mut dyn Machine) {
    clamp_to(m, LARGEST_PERCENTAGE);
}

#[cfg(test)]
mod clamp_tests {
    use super::*;

    #[test]
    fn the_ceiling_is_ninety_nine_not_a_hundred() {
        assert_eq!(clamp_percentage(100), 99);
        assert_eq!(clamp_percentage(99), 99);
        assert_eq!(clamp_percentage(32_767), 99);
    }

    #[test]
    fn negatives_become_zero_rather_than_wrapping() {
        assert_eq!(clamp_percentage(-1), 0);
        assert_eq!(clamp_percentage(i16::MIN), 0);
        assert_eq!(clamp_percentage(0), 0);
    }
}

/// Original: MAJIK+0x20BC4 (25F8:2D44), entered by far call, 4 times from 5
/// sites.
///
/// The same clamp against a different ceiling, one below fifty.
pub fn clamp_to_fifty_abi(m: &mut dyn Machine) {
    clamp_to(m, LARGEST_LEVEL_STEP);
}

/// Original: MAJIK+0x056B0 (0C2D:14E0), entered by far call, from 4 sites.
pub fn clamp_small_index_abi(m: &mut dyn Machine) {
    clamp_to(m, LARGEST_SMALL_INDEX);
}

/// Original: MAJIK+0x056DD (0C2D:150D), entered by far call, from 3 sites.
pub fn clamp_wide_index_abi(m: &mut dyn Machine) {
    clamp_to(m, LARGEST_WIDE_INDEX);
}

/// Original: MAJIK+0x1170E (1758:228E), entered by far call, 4 times.
///
/// Which fifth of its maximum a value currently sits in, counted from the top.
///
/// The band width is the maximum divided by five and *truncated*, so the bands
/// do not quite cover the range: with a maximum of 12 the width is 2 and the
/// five bands reach only down to 2, leaving anything below that in no band at
/// all. The original answers nought for that, which is the same answer as the
/// topmost band -- so a full value and a nearly empty one are reported alike.
/// That is the original's behaviour and not a rounding choice to be improved.
///
/// Both comparisons are inclusive, so a value exactly on a boundary belongs to
/// the higher band.
pub fn band_of_five(maximum: i16, current: i16) -> u16 {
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

pub fn band_of_five_abi(m: &mut dyn Machine) {
    let holder = m.ref_arg(0);
    let measured = m.read_ref(m.bytes_of(holder) + HOLDER_MEASURED);
    let at = m.bytes_of(measured);
    let band = band_of_five(
        signed(m.read16(at + MEASURED_MAXIMUM)),
        signed(m.read16(at + MEASURED_CURRENT)),
    );
    m.set_reg(Reg::Ax, band);
}

#[cfg(test)]
mod band_tests {
    use super::*;

    #[test]
    fn a_full_value_is_the_top_band() {
        assert_eq!(band_of_five(100, 100), 0);
        assert_eq!(band_of_five(100, 81), 0);
    }

    #[test]
    fn boundaries_belong_to_the_higher_band() {
        assert_eq!(band_of_five(100, 80), 0);
        assert_eq!(band_of_five(100, 79), 1);
        assert_eq!(band_of_five(100, 60), 1);
    }

    #[test]
    fn what_the_truncated_width_leaves_uncovered_reads_as_the_top() {
        // Width 2, so the bands reach down to 2 and nothing below is in one.
        // The original answers nought there, which is also the top band.
        assert_eq!(band_of_five(12, 12), 0);
        assert_eq!(band_of_five(12, 1), 0);
        assert_eq!(band_of_five(12, 0), 0);
    }
}

/// Original: MAJIK+0x07A8D (0F5E:05AD), entered by far call.
///
/// A roll centred on a value: the base, plus a roll of the spread, less half
/// the spread.
///
/// The halving is truncating and the roll is one-based, so the result leans
/// *upward* of the base by half a point on an even spread -- a spread of four
/// gives base minus one to base plus two, not a symmetric range. Correcting
/// that would shift every value the game derives this way.
pub fn centred_roll(base: i16, spread: i16, drawn: i16) -> i16 {
    base.wrapping_add(roll_die(drawn, spread))
        .wrapping_sub(spread / 2)
}

pub fn centred_roll_abi(m: &mut dyn Machine) {
    let base = signed(m.arg16(0));
    let spread = signed(m.arg16(1));
    let drawn = if spread == 0 {
        0
    } else {
        let (_, value) = draw_random(m);
        signed(value)
    };
    m.set_reg(Reg::Ax, centred_roll(base, spread, drawn) as u16);
}

#[cfg(test)]
mod centred_tests {
    use super::*;

    #[test]
    fn an_even_spread_leans_above_the_base() {
        // Rolls one to four, less two: minus one to plus two.
        assert_eq!(centred_roll(10, 4, 0), 9);
        assert_eq!(centred_roll(10, 4, 3), 12);
    }
}
