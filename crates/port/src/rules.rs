//! The game's own rules.

use crate::machine::{signed, Machine, Reg};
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

/// The largest value each clamp allows through. Both are one below a round
/// number, so neither can reach the total it is a fraction of.
const LARGEST_PERCENTAGE: i16 = 99;
const LARGEST_LEVEL_STEP: i16 = 49;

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
    let clamped = clamp_percentage(signed(m.arg16(0)));
    m.set_reg(Reg::Ax, clamped as u16);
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
    let clamped = signed(m.arg16(0)).clamp(0, LARGEST_LEVEL_STEP);
    m.set_reg(Reg::Ax, clamped as u16);
}
