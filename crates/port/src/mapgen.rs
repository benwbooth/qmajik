//! Carving the dungeon.

use crate::machine::{signed, Machine, Reg};
use crate::map::position_in_bounds;
use crate::records::{kind_of_position, reset_position, set_position_kind};
use crate::rules::roll_die;
use crate::turbo_c::draw_random;

/// How far a room may reach beyond its centre before shrinking, and the fixed
/// margin added to it. The original spells both as bare numbers.
const REACH: i16 = 6;
const MARGIN: i16 = 2;

/// The kind a carved room is filled with, and the kind that marks a position as
/// already spoken for.
const KIND_CARVED: u16 = 8;
const KIND_OCCUPIED: u16 = 2;

/// Original: MAJIK+0x0869B (0F5E:11BB), entered by far call, 3 times.
///
/// Carve a room around a point, and report whether anything was already there.
///
/// It happens in three passes and the order matters, because each pass draws
/// from the generator and the sequence is what makes a seed reproduce a dungeon.
///
/// The first pass takes the widest extent the room could have -- four separate
/// draws, one per edge -- and resets every position inside it, noting whether
/// any was occupied. The second shrinks each edge back by its own roll. The
/// third fills what is left.
///
/// So the area *cleared* is always at least as large as the area *carved*: a
/// position can be emptied by this and then left outside the finished room.
pub fn carve_room_abi(m: &mut dyn Machine) {
    let (row, column) = (signed(m.arg16(0)), signed(m.arg16(1)));

    // Four draws, in the original's order: bottom, top, right, left.
    let mut bottom = spread(m).wrapping_add(row).wrapping_add(MARGIN);
    let mut top = row.wrapping_sub(MARGIN).wrapping_sub(spread(m));
    let mut right = spread(m).wrapping_add(column).wrapping_add(MARGIN);
    let mut left = column.wrapping_sub(MARGIN).wrapping_sub(spread(m));

    let mut found_occupied = false;
    for r in top..=bottom {
        for c in left..=right {
            if !position_in_bounds(r, c) {
                continue;
            }
            // Every in-bounds position is reset. The kind decides only whether
            // the caller is told something was there -- reading the original as
            // "reset the occupied ones" leaves the rest of the widest extent
            // untouched, which is not what it does.
            if kind_of_position(m, r as u16, c as u16) == KIND_OCCUPIED {
                found_occupied = true;
            }
            reset_position(m, r as u16, c as u16);
        }
    }

    // Shrink each edge by its own roll, again in the original's order. Each
    // roll is over the distance from the centre, so a wider edge shrinks by
    // more on average than a narrow one.
    bottom = bottom
        .wrapping_sub(roll(m, bottom.wrapping_sub(row)))
        .wrapping_sub(1);
    top = row
        .wrapping_sub(roll(m, row.wrapping_sub(top)))
        .wrapping_add(1);
    right = roll(m, right.wrapping_sub(column))
        .wrapping_add(column)
        .wrapping_sub(1);
    left = column
        .wrapping_sub(roll(m, column.wrapping_sub(left)))
        .wrapping_add(1);

    for r in top..=bottom {
        for c in left..=right {
            if position_in_bounds(r, c) {
                set_position_kind(m, r as u16, c as u16, KIND_CARVED);
            }
        }
    }

    m.set_reg(Reg::Ax, u16::from(found_occupied));
}

/// How far one edge reaches past the margin: a draw reduced to nought to five.
fn spread(m: &mut dyn Machine) -> i16 {
    let (_, drawn) = draw_random(m);
    signed(drawn) % REACH
}

/// One shrink roll.
fn roll(m: &mut dyn Machine, faces: i16) -> i16 {
    if faces == 0 {
        return 1;
    }
    let (_, drawn) = draw_random(m);
    roll_die(signed(drawn), faces)
}
