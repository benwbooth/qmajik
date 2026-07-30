//! Carving the dungeon.

use crate::shims::machine::{signed, Machine, Reg};
use crate::shims::records::{kind_of_position, reset_position, set_position_kind};
use crate::shims::turbo_c::draw_random;

/// How far a room may reach beyond its centre before shrinking, and the fixed
/// margin added to it. The original spells both as bare numbers.
const REACH: i16 = 6;
const MARGIN: i16 = 2;

/// Where the sub-direction table lives, as a load-image offset: one word per
/// direction, naming the direction a corridor actually steps in.
const CORRIDOR_DIRECTIONS: u32 = 0x4_09F0;
/// The per-direction steps, shared with the neighbour checks.
const ROW_STEPS: u32 = 0x4_0594;
const COLUMN_STEPS: u32 = 0x4_0580;
/// The player's level, which every reset position is told.

/// A corridor with no direction picks one from a roll of eighteen halved, and
/// with no length rolls each of the two from ten and adds ten.
const DIRECTION_FACES: i16 = 0x12;
const LENGTH_FACES: i16 = 10;
const LENGTH_BASE: i16 = 10;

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
            if !port::map::position_in_bounds(r, c) {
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
            if port::map::position_in_bounds(r, c) {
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
    port::dice::roll_die(signed(drawn), faces)
}

/// Original: MAJIK+0x08BCA (0F5E:16EA), entered by far call, 11 times from 2
/// sites.
///
/// Dig a corridor, and report whether it met anything already there.
///
/// Direction and length are both optional. A direction of zero is rolled --
/// eighteen faces halved, so each of the nine comes up twice as often as a
/// single roll of nine would allow for the halving -- and the chosen direction
/// is written back into the caller's argument, so the caller learns which way
/// the corridor went. A length of zero rolls
/// *two* numbers, one for how far each segment reaches and one for how many
/// segments there are, so an unspecified corridor varies in both.
///
/// The corridor walks in two nested steps. Each segment steps in the direction
/// the sub-direction table gives, and the segment origins step in the direction
/// asked for -- so a corridor bends, and the two tables are what decide how.
///
/// Meeting an already-spoken-for position sets the answer and leaves that
/// position alone; everything else along the way is reset. So the report is
/// "this corridor touched something", not "this corridor failed".
pub fn dig_corridor_abi(m: &mut dyn Machine) {
    let mut row = signed(m.arg16(0));
    let mut column = signed(m.arg16(1));
    let mut direction = signed(m.arg16(2));
    let asked_length = signed(m.arg16(3));

    if direction == 0 {
        direction = roll(m, DIRECTION_FACES) / 2;
        // Written back into the caller's slot, not merely used here: the
        // caller is handed the direction that was chosen for it.
        m.write_arg16(2, direction as u16);
    }
    let (reach, segments) = if asked_length != 0 {
        (asked_length.wrapping_mul(2), asked_length)
    } else {
        (
            roll(m, LENGTH_FACES).wrapping_add(LENGTH_BASE),
            roll(m, LENGTH_FACES).wrapping_add(LENGTH_BASE),
        )
    };

    let inner = signed(m.read16(m.image(CORRIDOR_DIRECTIONS) + direction as u32 * 2));
    let mut met_something = clear_or_note(m, row, column);

    let mut segment: i16 = 0;
    loop {
        let mut remaining = reach.wrapping_sub(segment.wrapping_mul(2));
        let (mut r, mut c) = (
            step(m, ROW_STEPS, inner).wrapping_add(row),
            step(m, COLUMN_STEPS, inner).wrapping_add(column),
        );
        // The original jumps straight to the decrement, so the length is
        // tested before the first position is touched rather than after. A
        // segment with nothing left reaches nowhere at all.
        loop {
            remaining = remaining.wrapping_sub(2);
            if remaining <= 0 {
                break;
            }
            if clear_or_note(m, r, c) {
                met_something = true;
            }
            r = step(m, ROW_STEPS, inner).wrapping_add(r);
            c = step(m, COLUMN_STEPS, inner).wrapping_add(c);
        }

        row = step(m, ROW_STEPS, direction).wrapping_add(row);
        column = step(m, COLUMN_STEPS, direction).wrapping_add(column);
        if !port::map::position_in_bounds(row, column) {
            break;
        }
        segment += 1;
        if segment >= segments {
            break;
        }
    }

    m.set_reg(Reg::Ax, u16::from(met_something));
}

/// Reset a position unless it is already spoken for, answering whether it was.
///
/// An out-of-bounds position is neither: nothing is reset and nothing is
/// reported, which is how a corridor runs off the edge without consequence.
fn clear_or_note(m: &mut dyn Machine, row: i16, column: i16) -> bool {
    if !port::map::position_in_bounds(row, column) {
        return false;
    }
    if kind_of_position(m, row as u16, column as u16) == KIND_OCCUPIED {
        return true;
    }
    reset_position(m, row as u16, column as u16);
    false
}

/// One entry of a per-direction step table.
fn step(m: &dyn Machine, table: u32, direction: i16) -> i16 {
    signed(m.read16(m.image(table) + (direction as u16 as u32) * 2))
}

/// The blast: how far it reaches, and the terrain it cannot pass.
const BLAST_EXTRA: i16 = 4;
const BLAST_FACES: u16 = 5;
const COIN_FACES: u16 = 0x14;
const COIN_LANDS_HIGH: u16 = 0xB;
const CORE: i16 = 2;
const SOLID_TERRAIN: u16 = 2;
/// A spark goes one of the eight ways around; the ninth roll is the middle and
/// is thrown away.
const SPARK_FACES: u16 = 9;
const NO_DIRECTION: u16 = 5;
const SPARKS_PER_SQUARE: u16 = 2;
const SPARK_DOWN: u32 = 0x4_0594;
const SPARK_ACROSS: u32 = 0x4_0580;
/// The dungeon level, settled by the status panel formatting it as "DunLev %d"
/// -- two earlier readings each had it wrong from thinner evidence: a glyph
/// (it is handed straight to the square drawer in one caller) and a chance out
/// of thirty (a blast rolls against it, scattering more on deeper levels).
const DUNGEON_LEVEL: u32 = 0x4_0690;
const DRAW_SQUARE: u32 = 0x0_B9B3;
const ROLL: u32 = 0x0_7A53;
const ON_THE_MAP: u32 = 0x0_9854;
const GRID: u32 = 0x4_0678;
const TERRAIN: u32 = 6;

/// Original: MAJIK+0x08DE5 (0F5E:1905), entered by far call.
///
/// Blast the squares around a point, and say whether anything solid was hit.
///
/// The shape is rolled rather than fixed. The three by three core always goes;
/// beyond it one coin decides whether the blast runs out along the diagonals or
/// along the axes, so it is an X or a cross and never both. A second coin
/// decides whether each square also throws two sparks into neighbouring
/// squares, and a spark that would land off the map is rerolled rather than
/// dropped -- so the count is always two, however long that takes.
///
/// Solid ground is not drawn over, but it does set the answer: a caller learns
/// that the blast reached something without the square changing.
pub fn blast_around_abi(m: &mut dyn Machine) {
    let row = m.arg16(0) as i16;
    let column = m.arg16(1) as i16;

    let coin = |m: &mut dyn Machine| -> bool {
        let target = m.ref_at(m.image(ROLL));
        m.call_with(target, &[COIN_FACES]) >= COIN_LANDS_HIGH
    };
    let along_the_axes = coin(m);
    let throws_sparks = coin(m);
    let reach = {
        let target = m.ref_at(m.image(ROLL));
        m.call_with(target, &[BLAST_FACES]) as i16 + BLAST_EXTRA
    };

    let mut hit_something = false;
    for down in -reach..reach {
        for across in -reach..reach {
            // The core goes whatever the rolled shape is.
            if down.abs() < CORE && across.abs() < CORE {
                hit_something |= burn(m, row + down, column + across);
            }
            if call_at(
                m,
                ON_THE_MAP,
                &[(row + down) as u16, (column + across) as u16],
            ) == 0
            {
                continue;
            }
            // Past the core the shape decides: an X or a cross.
            let on_the_shape = if along_the_axes {
                down == 0 || across == 0
            } else {
                down.abs() == across.abs()
            };
            if on_the_shape {
                hit_something |= burn(m, row + down, column + across);
            }
            if !throws_sparks {
                continue;
            }
            for _ in 0..SPARKS_PER_SQUARE {
                loop {
                    let target = m.ref_at(m.image(ROLL));
                    let way = m.call_with(target, &[SPARK_FACES]);
                    if way == NO_DIRECTION {
                        continue;
                    }
                    let step = u32::from(way) * 2;
                    let to_row = row + down + m.read16(m.image(SPARK_DOWN) + step) as i16;
                    let to_column = column + across + m.read16(m.image(SPARK_ACROSS) + step) as i16;
                    if call_at(m, ON_THE_MAP, &[to_row as u16, to_column as u16]) == 0 {
                        continue;
                    }
                    draw_blasted(m, to_row, to_column);
                    break;
                }
            }
        }
    }
    m.set_reg(Reg::Ax, u16::from(hit_something));
}

/// Draw a square as blasted unless it is solid, and say whether it was.
fn burn(m: &mut dyn Machine, row: i16, column: i16) -> bool {
    let grid = m.read_ref(m.image(GRID));
    let offset = (row as u16)
        .wrapping_mul(0x190)
        .wrapping_add((column as u16).wrapping_mul(8));
    let cell = m.bytes_of(m.ref_plus(grid, offset));
    if m.read16(cell + TERRAIN) == SOLID_TERRAIN {
        return true;
    }
    draw_blasted(m, row, column);
    false
}

fn draw_blasted(m: &mut dyn Machine, row: i16, column: i16) {
    let level = m.read16(m.image(DUNGEON_LEVEL));
    call_at(m, DRAW_SQUARE, &[row as u16, column as u16, level]);
}

fn call_at(m: &mut dyn Machine, at: u32, arguments: &[u16]) -> u16 {
    let target = m.ref_at(m.image(at));
    m.call_with(target, arguments)
}

/// How far the flash reaches, and how much of that the effect behind it covers.
const FLASH_FACES: i16 = 5;
const FLASH_EXTRA: i16 = 4;
const INNER_INSET: i16 = 3;
/// The circular blast passes nothing where the star blast passes its density,
/// and the strength the effect behind it carries.
const FLASH_GLYPH: u16 = 0;
const EFFECT_STRENGTH: u16 = 8;
const NO_SOURCE: u16 = 0;
/// Applying the effect, and the generator the radii come from.
const APPLY_EFFECT: u32 = 0x0_BA4E;
const RANDOM: u32 = 0x3_F00E;

/// Original: MAJIK+0x083A2 (0F5E:0EC2), entered by far call.
///
/// Blast a circle around a point, and say whether anything solid was inside it.
///
/// Two passes over two radii. The first draws every square within the rolled
/// radius as flash, solid ground included -- unlike the star blast, this one
/// draws over stone and only notes that it was there. The second rolls a
/// smaller radius and applies the effect itself, so what is seen is always at
/// least as wide as what is felt, and usually wider.
///
/// Both passes walk one quadrant and mirror it into four, which is what keeps
/// the circle a circle: the same squared distance decides all four, so no
/// rounding can make one side a square wider than another. A radius of three or
/// less leaves nothing for the second pass to roll within, and it falls back to
/// one rather than dividing by zero.
///
/// The two passes do not agree on their bounds: the first includes its radius
/// and the second stops short of it. That is in the original and not a slip
/// here -- the comparison would not hold if it were smoothed over.
pub fn blast_circle_abi(m: &mut dyn Machine) {
    let row = m.arg16(0) as i16;
    let column = m.arg16(1) as i16;

    let mut reach = roll_within(m, FLASH_FACES) + FLASH_EXTRA;
    let mut hit_something = false;
    for down in 0..=reach {
        for across in 0..=reach {
            if down * down + across * across > reach * reach {
                continue;
            }
            for (r, c) in quadrants(row, column, down, across) {
                if call_at(m, ON_THE_MAP, &[r as u16, c as u16]) == 0 {
                    continue;
                }
                let grid = m.read_ref(m.image(GRID));
                let offset = (r as u16)
                    .wrapping_mul(0x190)
                    .wrapping_add((c as u16).wrapping_mul(8));
                let cell = m.bytes_of(m.ref_plus(grid, offset));
                if m.read16(cell + TERRAIN) == SOLID_TERRAIN {
                    hit_something = true;
                }
                call_at(m, DRAW_SQUARE, &[r as u16, c as u16, FLASH_GLYPH]);
            }
        }
    }

    reach = if reach - INNER_INSET > 0 {
        roll_within(m, reach - INNER_INSET) + 1
    } else {
        1
    };
    for down in 0..reach {
        for across in 0..reach {
            if down * down + across * across > reach * reach {
                continue;
            }
            for (r, c) in quadrants(row, column, down, across) {
                if call_at(m, ON_THE_MAP, &[r as u16, c as u16]) == 0 {
                    continue;
                }
                call_at(
                    m,
                    APPLY_EFFECT,
                    &[r as u16, c as u16, EFFECT_STRENGTH, NO_SOURCE],
                );
            }
        }
    }
    m.set_reg(Reg::Ax, u16::from(hit_something));
}

/// One offset mirrored into the four quarters, in the order the original takes
/// them -- which matters, because each one draws.
fn quadrants(row: i16, column: i16, down: i16, across: i16) -> [(i16, i16); 4] {
    [
        (row + down, column + across),
        (row - down, column + across),
        (row + down, column - across),
        (row - down, column - across),
    ]
}

/// A roll from the shared generator, folded into a range.
fn roll_within(m: &mut dyn Machine, faces: i16) -> i16 {
    let target = m.ref_at(m.image(RANDOM));
    let drawn = m.call_with(target, &[]) as i16;
    drawn % faces
}

/// A rare blast reaches much further: one roll in twenty widens it.
const RARE_FACES: i16 = 0x14;
const RARE_LANDS: i16 = 0x13;
const WIDE_FACES: i16 = 0xA;
const WIDE_LEAST: i16 = 0xA;
const USUAL_FACES: i16 = 6;
const USUAL_LEAST: i16 = 4;
/// The roll density is tested against.
const DENSITY_FACES: i16 = 0x1E;

/// Original: MAJIK+0x08063 (0F5E:0B83), entered by far call.
///
/// Blast a circle whose reach is usually four to nine squares, but one time in
/// twenty is ten to nineteen instead. Every square within it is drawn as
/// flash, and solid ground inside it sets the answer without stopping anything.
///
/// A second pass exists in the original and cannot run. It is guarded by
/// `si < reach`, and the loop above it only ends once `si` has passed `reach`,
/// so the test is false every time it is reached -- it would have scattered
/// extra effects around the blast at one square in ten. Its roll against the
/// blast density is still taken before the loops and still moves the shared
/// generator on, so the port takes it too and then ignores it, exactly as the
/// original does. Dropping the roll would leave every later roll in the game
/// one place out.
pub fn blast_wide_circle_abi(m: &mut dyn Machine) {
    let row = m.arg16(0) as i16;
    let column = m.arg16(1) as i16;

    let reach = if roll_within(m, RARE_FACES) >= RARE_LANDS {
        roll_within(m, WIDE_FACES) + WIDE_LEAST
    } else {
        roll_within(m, USUAL_FACES) + USUAL_LEAST
    };
    let mut hit_something = false;
    // Taken and thrown away: see above.
    let level = m.read16(m.image(DUNGEON_LEVEL)) as i16;
    let _would_scatter = roll_within(m, DENSITY_FACES) < level;

    for down in 0..=reach {
        for across in 0..=reach {
            if down * down + across * across > reach * reach {
                continue;
            }
            for (r, c) in quadrants(row, column, down, across) {
                if call_at(m, ON_THE_MAP, &[r as u16, c as u16]) == 0 {
                    continue;
                }
                let grid = m.read_ref(m.image(GRID));
                let offset = (r as u16)
                    .wrapping_mul(0x190)
                    .wrapping_add((c as u16).wrapping_mul(8));
                let cell = m.bytes_of(m.ref_plus(grid, offset));
                if m.read16(cell + TERRAIN) == SOLID_TERRAIN {
                    hit_something = true;
                }
                call_at(m, DRAW_SQUARE, &[r as u16, c as u16, FLASH_GLYPH]);
            }
        }
    }
    m.set_reg(Reg::Ax, u16::from(hit_something));
}

/// The close blast's reach, and the spread its dead second pass would have used.
const CLOSE_FACES: i16 = 4;
const CLOSE_LEAST: i16 = 3;
const SPREAD_FACES: u16 = 3;
const SPREAD_LEAST: u16 = 2;

/// Original: MAJIK+0x087E9 (0F5E:1309), entered by far call.
///
/// Blast a circle three to six squares across. Every square inside is drawn as
/// flash and solid ground within it sets the answer.
///
/// This carries the same unreachable second pass as [`blast_wide_circle_abi`],
/// guarded the same way and dead for the same reason, and it rolls one thing
/// more than that one does: a spread, which only the dead pass ever reads. Both
/// that roll and the density roll still move the shared generator on, so the
/// port takes both and uses neither.
///
/// Two functions carrying the same dead pass says it was written once and
/// copied, rather than being a slip in one place.
pub fn blast_close_circle_abi(m: &mut dyn Machine) {
    let row = m.arg16(0) as i16;
    let column = m.arg16(1) as i16;

    let reach = roll_within(m, CLOSE_FACES) + CLOSE_LEAST;
    let mut hit_something = false;
    let level = m.read16(m.image(DUNGEON_LEVEL)) as i16;
    let _would_scatter = roll_within(m, DENSITY_FACES) < level;
    let _spread = {
        let target = m.ref_at(m.image(ROLL));
        m.call_with(target, &[SPREAD_FACES]) + SPREAD_LEAST
    };

    for down in 0..=reach {
        for across in 0..=reach {
            if down * down + across * across > reach * reach {
                continue;
            }
            for (r, c) in quadrants(row, column, down, across) {
                if call_at(m, ON_THE_MAP, &[r as u16, c as u16]) == 0 {
                    continue;
                }
                let grid = m.read_ref(m.image(GRID));
                let offset = (r as u16)
                    .wrapping_mul(0x190)
                    .wrapping_add((c as u16).wrapping_mul(8));
                let cell = m.bytes_of(m.ref_plus(grid, offset));
                if m.read16(cell + TERRAIN) == SOLID_TERRAIN {
                    hit_something = true;
                }
                call_at(m, DRAW_SQUARE, &[r as u16, c as u16, FLASH_GLYPH]);
            }
        }
    }
    m.set_reg(Reg::Ax, u16::from(hit_something));
}
