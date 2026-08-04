//! Carving the dungeon.

use crate::shims::machine::{signed, Machine, Reg};
use crate::shims::map;
use crate::shims::records::{
    kind_of_position, position_object_list, reset_position, set_position_kind,
    set_position_kind_directly,
};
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

// -- exact instruction prices for carve_room, counted from the listing at
// 0x869B. Its callees are all ported, so each call site is priced as the
// counted instructions around the call plus the callee's declared charge,
// looked up from the hook table so the two cannot drift apart. --

/// The prologue, the four spread draws (eight instructions each around their
/// rand call), and clearing the occupied flag.
const CARVE_ENTRY: u64 = 41;
/// The spread draws and the shrink rolls: four of each.
const CARVE_DRAWS: u64 = 4;
const CARVE_SHRINKS: u64 = 4;
/// Seeding a pass's row counter and jumping to its test.
const PASS_ENTER: u64 = 2;
/// One loop test, row or column: the compare and its branch. It runs once per
/// iteration taken and once more to fail.
const LOOP_TEST: u64 = 2;
/// Starting a row: seeding the column counter and jumping to its test.
const ROW_START: u64 = 2;
/// Stepping the row or column counter.
const ROW_STEP: u64 = 1;
const CELL_STEP: u64 = 1;
/// Calling the bounds check on a cell: two pushes, the call, two pops, and
/// the test and branch on its answer.
const BOUNDS_CALL: u64 = 7;
/// The first pass reads an in-bounds cell's kind inline, notes an occupied
/// one with one more instruction, and resets it with six around the call.
const CLEAR_PROBE: u64 = 14;
const OCCUPIED_NOTE: u64 = 1;
const CLEAR_CALL: u64 = 6;
/// The four shrink rolls: each edge's arithmetic around its near call,
/// including the push cs that turns it into a far one.
const SHRINK_ROLLS: u64 = 39;
/// The second pass fills an in-bounds cell with eight instructions around
/// the call.
const FILL_CALL: u64 = 8;
/// Reading the answer and the epilogue.
const CARVE_EXIT: u64 = 7;

/// The charge the hook table declares for a ported callee.
///
/// In lockstep the reference machine runs this function emulated with every
/// callee ported, so each call it makes is billed the callee's declaration by
/// the hook. A call made from Rust bypasses the hook, so the port must bill
/// itself the same amount by hand; the call instruction itself is part of the
/// counted price of each call site.
fn declared_charge(image_offset: u32) -> u64 {
    crate::shims::PORTED
        .iter()
        .find(|f| f.image_offset == image_offset)
        .expect("carve_room's pricing needs its callee in the ported table")
        .instruction_cost
}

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
///
/// The cost is declared per path because the extents are drawn, not fixed: the
/// counted price of every test, step and call site is accumulated as the
/// passes run, and each call adds what the hook table declares for its callee.
pub fn carve_room_abi(m: &mut dyn Machine) {
    let (row, column) = (signed(m.arg16(0)), signed(m.arg16(1)));

    let bounds_charge = declared_charge(ON_THE_MAP);
    let clear_charge = declared_charge(DRAW_SQUARE);
    let fill_charge = declared_charge(APPLY_EFFECT);
    let mut cost: u64 = CARVE_ENTRY + CARVE_DRAWS * declared_charge(RANDOM);

    // Four draws, in the original's order: bottom, top, right, left.
    let mut bottom = spread(m).wrapping_add(row).wrapping_add(MARGIN);
    let mut top = row.wrapping_sub(MARGIN).wrapping_sub(spread(m));
    let mut right = spread(m).wrapping_add(column).wrapping_add(MARGIN);
    let mut left = column.wrapping_sub(MARGIN).wrapping_sub(spread(m));

    let mut found_occupied = false;
    cost += PASS_ENTER + LOOP_TEST;
    for r in top..=bottom {
        cost += LOOP_TEST + ROW_START + ROW_STEP + LOOP_TEST;
        for c in left..=right {
            cost += LOOP_TEST + CELL_STEP + BOUNDS_CALL + bounds_charge;
            if !port::map::position_in_bounds(r, c) {
                continue;
            }
            cost += CLEAR_PROBE + CLEAR_CALL + clear_charge;
            // Every in-bounds position is reset. The kind decides only whether
            // the caller is told something was there -- reading the original as
            // "reset the occupied ones" leaves the rest of the widest extent
            // untouched, which is not what it does.
            if kind_of_position(m, r as u16, c as u16) == KIND_OCCUPIED {
                found_occupied = true;
                cost += OCCUPIED_NOTE;
            }
            reset_position(m, r as u16, c as u16);
        }
    }

    // Shrink each edge by its own roll, again in the original's order. Each
    // roll is over the distance from the centre, so a wider edge shrinks by
    // more on average than a narrow one. The rolls can never see nought faces
    // here -- every extent is at least the margin -- so each one reaches the
    // roller and is billed its declared charge.
    cost += SHRINK_ROLLS + CARVE_SHRINKS * declared_charge(ROLL);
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

    cost += PASS_ENTER + LOOP_TEST;
    for r in top..=bottom {
        cost += LOOP_TEST + ROW_START + ROW_STEP + LOOP_TEST;
        for c in left..=right {
            cost += LOOP_TEST + CELL_STEP + BOUNDS_CALL + bounds_charge;
            if port::map::position_in_bounds(r, c) {
                cost += FILL_CALL + fill_charge;
                set_position_kind(m, r as u16, c as u16, KIND_CARVED);
            }
        }
    }

    cost += CARVE_EXIT;
    m.set_cost(cost);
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

/// The vein walker's frame: it starts at the grid's centre and, unless told
/// how many, marks fifty squares per dungeon level plus a hundred.
const VEIN_START_ROW: u16 = 0x32;
const VEIN_START_COLUMN: u16 = 0x19;
const MARKS_PER_LEVEL: u16 = 0x32;
const MARKS_LEAST: u16 = 0x64;
/// Seventeen blocked steps -- in total, not in a row: nothing resets the count
/// short of the drop itself -- pick the walker up and drop it somewhere else.
const BLOCKED_STEPS_BORNE: i16 = 0x10;
/// Where it can be dropped: two in from the top and left, over spans that stop
/// two short of the far edges of the hundred-row, fifty-column grid.
const DROP_ROW_FACES: i16 = 0x60;
const DROP_COLUMN_FACES: i16 = 0x2E;
const DROP_MARGIN: u16 = 2;
/// The three vein styles, by the number the map generator passes: rook-wise
/// steps only, bishop-wise only, or any of the eight ways.
const VEIN_CARDINAL: i16 = 1;
const VEIN_DIAGONAL: i16 = 2;
const VEIN_ANY_WAY: i16 = 3;
/// The direction rolls behind those styles. Four faces doubled make the even
/// directions; doubled and raised by one they make the odd, rerolled when the
/// middle comes up -- which shuts direction nine out of the bishop style
/// entirely, since four faces doubled reach only one, three, five and seven.
const CARDINAL_FACES: i16 = 4;
const DIAGONAL_FACES: i16 = 4;
const ANY_WAY_FACES: i16 = 9;
/// A find is buried under a marked square on a roll of one: out of a hundred
/// below dungeon level ten, two hundred below twenty, and six thousand from
/// twenty on -- the deeper the level, the rarer the find.
const SHALLOWEST_LEVELS: i16 = 0xA;
const MIDDLING_LEVELS: i16 = 0x14;
const SHALLOW_RARITY: u16 = 0x64;
const MIDDLING_RARITY: u16 = 0xC8;
const DEEP_RARITY: u16 = 0x1770;
const FIND_LANDS: i16 = 2;
/// After every marked square one draw of ten re-aims the vein when it lands
/// at two or below: three chances in ten.
const RE_AIM_FACES: i16 = 0xA;
const RE_AIM_BELOW: i16 = 2;
/// The step checker and the square marker, both already ported; and the find
/// placer, still emulated, entered at its true 1511:000D split.
const CELL_NEAR_STEP: u32 = 0x0_C5B3;
const MARK_SQUARE: u32 = 0x0_B980;
const BURY_BLOCK: u32 = 0x0_D010;
const BURY_OFFSET: u16 = 0x000D;
/// A slot in the floor table is four bytes, as everywhere.
const SLOT_BYTES: u16 = 4;
/// The kind the walker's two dead guards test: a plain square would not be
/// buried into. Neither guard can fire -- one reads a square the drop just
/// required to be marked, the other a square the marker just marked -- but
/// both are read and both are priced, so both are kept.
const KIND_PLAIN: u16 = 6;

/// Original: MAJIK+0x09073 (0F5E:1B93), entered by far call, once per map
/// from the generator's style switch, always with the count left to default.
///
/// Trace a vein: a self-avoiding walk from the grid's centre that marks one
/// square per step until it has marked its count.
///
/// Each step is probed before it is taken -- would it land beside a square
/// already marked, two table-steps out, as [`matching_cell_near_step`] asks it?
/// A blocked step marks nothing: the walker re-rolls its direction in the
/// caller's style and the step still counts toward the total, so a boxed-in
/// walker spends its budget standing still. Every seventeenth blocked step
/// picks it up and drops it on a random square that is already marked and has
/// no record lying on it -- back onto its own vein -- and, when the count was
/// left to default, buries a find under the landing square.
///
/// A taken step marks the square, rolls once against the level's rarity to
/// bury a find under it, and then one draw in ten re-aims the walk. Every
/// draw here is taken in listing order, the re-roll loops included, because
/// the dungeon is the draw sequence.
///
/// [`matching_cell_near_step`]: crate::shims::map::matching_cell_near_step_abi
pub fn trace_veins_abi(m: &mut dyn Machine) {
    let style = signed(m.arg16(0));
    let asked = m.arg16(1);

    // The instruction prices below are counts from the listing at 0x9073,
    // block by block: every push, call and cleanup around a replaced call is
    // counted, the callees' bodies are not -- the machine retires those (or
    // charges the callee's own declaration) when they run. Ten instructions
    // reach the first branch.
    let mut cost: u64 = 10;
    let marks = if asked != 0 {
        cost += 3;
        asked
    } else {
        cost += 7;
        m.read16(m.image(DUNGEON_LEVEL))
            .wrapping_mul(MARKS_PER_LEVEL)
            .wrapping_add(MARKS_LEAST)
    };

    let mut row = VEIN_START_ROW;
    let mut column = VEIN_START_COLUMN;
    cost += 4;
    // A style outside the three assigns no direction at all, and the walk
    // uses whatever the caller left in SI. No caller does; kept because the
    // original would walk with it.
    let entered_with = m.reg(Reg::Si);
    let mut direction = roll_vein_direction(m, style, entered_with, &mut cost);
    cost += 2;

    let mut steps: u16 = 0;
    let mut blocked_steps: i16 = 0;
    let mut done = false;
    loop {
        if done {
            // The loop test read true, and the epilogue through the return.
            cost += 9;
            break;
        }
        cost += 3;

        let ahead_row = row.wrapping_add(step(m, ROW_STEPS, direction as i16) as u16);
        let ahead_column = column.wrapping_add(step(m, COLUMN_STEPS, direction as i16) as u16);
        let blocked = call_at(
            m,
            CELL_NEAR_STEP,
            &[ahead_row, ahead_column, direction, KIND_OCCUPIED],
        ) == 1;
        if blocked {
            cost += 21;
            direction = roll_vein_direction(m, style, direction, &mut cost);
            blocked_steps += 1;
            // The count, its test, and either the escape jump or the reset.
            cost += 4;
            if blocked_steps > BLOCKED_STEPS_BORNE {
                blocked_steps = 0;
                loop {
                    row = (roll_within(m, DROP_ROW_FACES) as u16).wrapping_add(DROP_MARGIN);
                    column = (roll_within(m, DROP_COLUMN_FACES) as u16).wrapping_add(DROP_MARGIN);
                    if square_kind(m, row, column) != KIND_OCCUPIED {
                        cost += 28;
                        continue;
                    }
                    cost += 50;
                    if !floor_is_claimed(m, row, column) {
                        break;
                    }
                }
                cost += 2;
                if asked != 0 {
                    cost += 1;
                } else {
                    cost += 14;
                    if square_kind(m, row, column) == KIND_PLAIN {
                        cost += 1;
                    } else {
                        cost += 8;
                        bury_find(m, row, column);
                    }
                }
            }
        } else {
            cost += 22;
            // The original re-reads the same table entries the probe used.
            row = ahead_row;
            column = ahead_column;
            let level = m.read16(m.image(DUNGEON_LEVEL));
            call_at(m, MARK_SQUARE, &[row, column, level]);
            cost += 25;
            let rarity = if signed(level) < SHALLOWEST_LEVELS {
                cost += 2;
                SHALLOW_RARITY
            } else if signed(m.read16(m.image(DUNGEON_LEVEL))) < MIDDLING_LEVELS {
                cost += 4 + 2;
                MIDDLING_RARITY
            } else {
                cost += 4 + 1;
                DEEP_RARITY
            };

            let landed = {
                let target = m.ref_at(m.image(ROLL));
                signed(m.call_with(target, &[rarity]))
            };
            cost += 6;
            if landed < FIND_LANDS {
                cost += 14;
                if square_kind(m, row, column) != KIND_PLAIN {
                    cost += 7;
                    bury_find(m, row, column);
                }
            }

            cost += 6;
            if roll_within(m, RE_AIM_FACES) <= RE_AIM_BELOW {
                direction = roll_vein_direction(m, style, direction, &mut cost);
            }
        }

        steps = steps.wrapping_add(1);
        cost += 4;
        if steps == marks {
            done = true;
            cost += 1;
        }
    }

    m.set_reg(Reg::Ax, 0);
    m.set_cost(cost);
}

/// One direction roll in the asked style, charging the exact instructions of
/// the original's dispatch chain, the chosen case, and its re-roll loop. A
/// style outside the three rolls nothing and keeps the direction it was given.
fn roll_vein_direction(m: &mut dyn Machine, style: i16, current: u16, cost: &mut u64) -> u16 {
    match style {
        VEIN_CARDINAL => {
            // Three instructions of dispatch and nine of case.
            *cost += 3 + 9;
            (roll_within(m, CARDINAL_FACES) as u16)
                .wrapping_mul(2)
                .wrapping_add(2)
        }
        VEIN_DIAGONAL => {
            // Five of dispatch, one to leave the loop, ten per roll.
            *cost += 5 + 1;
            loop {
                *cost += 10;
                let rolled = (roll_within(m, DIAGONAL_FACES) as u16)
                    .wrapping_mul(2)
                    .wrapping_add(1);
                if rolled != NO_DIRECTION {
                    break rolled;
                }
            }
        }
        VEIN_ANY_WAY => {
            // Seven of dispatch, nine per roll; the loop falls straight out.
            *cost += 7;
            loop {
                *cost += 9;
                let rolled = (roll_within(m, ANY_WAY_FACES) as u16).wrapping_add(1);
                if rolled != NO_DIRECTION {
                    break rolled;
                }
            }
        }
        _ => {
            // The dispatch chain runs to its end and rolls nothing.
            *cost += 8;
            current
        }
    }
}

/// The kind stored in a square, addressed as the original addresses it: the
/// row and column products wrap at sixteen bits before reaching the grid.
fn square_kind(m: &mut dyn Machine, row: u16, column: u16) -> u16 {
    let grid = m.read_ref(m.image(GRID));
    let offset = row
        .wrapping_mul(crate::shims::map::ROW_STRIDE)
        .wrapping_add(column.wrapping_mul(crate::shims::map::ENTRY_STRIDE as u16));
    m.read16(m.bytes_of(m.ref_plus(grid, offset)) + TERRAIN)
}

/// Whether any record lies on a square's floor: its floor word indexes the
/// floor table, and a slot with either half set is claimed.
fn floor_is_claimed(m: &mut dyn Machine, row: u16, column: u16) -> bool {
    let grid = m.read_ref(m.image(GRID));
    let offset = row
        .wrapping_mul(crate::shims::map::ROW_STRIDE)
        .wrapping_add(column.wrapping_mul(crate::shims::map::ENTRY_STRIDE as u16));
    let which = m.read16(m.bytes_of(m.ref_plus(grid, offset)) + crate::shims::map::CELL_FLOOR);
    let table = m.read_ref(m.image(crate::shims::map::FLOOR_TABLE));
    let slot = m.bytes_of(m.ref_plus(table, which.wrapping_mul(SLOT_BYTES)));
    m.read16(slot) != 0 || m.read16(slot + 2) != 0
}

/// Bury a find under a square. The placer builds a record and lays it there,
/// rarer on deeper levels by its own rolls; it is still emulated, so it is
/// entered at its true segment split and retires its own instructions.
fn bury_find(m: &mut dyn Machine, row: u16, column: u16) {
    let level = m.read16(m.image(DUNGEON_LEVEL));
    let target = m.ref_within(BURY_BLOCK, BURY_OFFSET);
    m.call_with(target, &[row, column, level]);
}

/// Doors are class nine, kind four in the descriptor tables, and a record
/// names its class and kind in these two bytes.
const DOOR_CLASS: u16 = 9;
const DOOR_KIND: u16 = 4;
const RECORD_CLASS: u32 = 0x13;
const RECORD_KIND: u32 = 0x12;
/// The square kinds the placer contends with: a wall refuses a door outright,
/// and a doorway square becomes plain floor as the door record takes over.
/// KIND_PLAIN is shared with the vein walker's dead guards above.
const KIND_WALL: u16 = 8;
const KIND_DOORWAY: u16 = 3;
/// Deep in the dungeon doors thin out: past level forty a roll of twenty must
/// come up sixteen or better. In the shallows the maker's last word is forced
/// instead: below level six, fifteen of twenty give the common choice.
const DEEP: i16 = 0x28;
const TWENTY: u16 = 0x14;
const DEEP_KEEPS: i16 = 0x10;
const SHALLOW: i16 = 6;
const COMMON_SHARE: i16 = 0xF;
/// The maker's sixth word: minus one lets it choose for itself, and the
/// shallows force one of two fixed choices.
const MAKER_CHOOSES: u16 = 0xFFFF;
const COMMON_CHOICE: u16 = 0;
const RARE_CHOICE: u16 = 2;
/// The maker that builds a record of a class and kind (MAJIK+0x0E7C6, still
/// emulated), entered at its true segment split, and the ported placer that
/// sets the result down.
const MAKER_BLOCK: u32 = 0x0_D010;
const MAKER_OFFSET: u16 = 0x17B6;
const PLACE_ON_MAP: u32 = 0x0_CD9D;
/// The shared exit: clear AX, restore the saved registers, and return.
const DOOR_EXIT: u64 = 7;

/// Original: MAJIK+0x0D01D (1511:000D), entered by far call, from 8 sites --
/// all of them dungeon builders.
///
/// Put a door on a square, maybe.
///
/// The square must be on the map and not a wall; a doorway square is first
/// broken open to plain floor, written directly with nothing released. Past
/// level forty most doors are skipped, four of twenty surviving the roll. A
/// door already lying on the square -- found by walking the square's own
/// records -- ends it there, after the floor was already rewritten and the
/// depth roll already drawn. Otherwise the maker builds one, forced to the
/// common of two choices in the shallows, and whatever it answers is placed
/// on the map. Always answers zero.
pub fn place_door_abi(m: &mut dyn Machine) {
    let cost = place_door(m);
    m.set_cost(cost + DOOR_EXIT);
    m.set_reg(Reg::Ax, 0);
}

/// The body, answering the exact instruction price of the path it took --
/// counted from the listing, each early return one longer for its jump to the
/// shared exit.
fn place_door(m: &mut dyn Machine) -> u64 {
    let row = m.arg16(0);
    let column = m.arg16(1);
    let level = signed(m.arg16(2));

    // Entry through the bounds check.
    let mut cost: u64 = 17;
    if call_at(m, ON_THE_MAP, &[row, column]) == 0 {
        return cost + 1;
    }
    cost += 14;
    if kind_of_position(m, row, column) == KIND_WALL {
        return cost + 1;
    }
    cost += 14;
    if kind_of_position(m, row, column) == KIND_DOORWAY {
        set_position_kind_directly(m, row, column, KIND_PLAIN);
        cost += 13;
    }
    cost += 2;
    if level > DEEP {
        cost += 6;
        if signed(call_at(m, ROLL, &[TWENTY])) < DEEP_KEEPS {
            return cost + 1;
        }
    }

    // Walk the square's own records: a door already lying here wins.
    cost += 23;
    let mut cursor = position_object_list(m, row, column);
    loop {
        cost += 3;
        let Some(record) = cursor else { break };
        let at = m.bytes_of(record);
        if u16::from(m.read8(at + RECORD_CLASS)) == DOOR_CLASS {
            if u16::from(m.read8(at + RECORD_KIND)) == DOOR_KIND {
                return cost + 6;
            }
            cost += 9;
        } else {
            cost += 7;
        }
        cursor = m.read_ref(at).non_null();
    }

    cost += 2;
    let chosen = if level < SHALLOW {
        cost += 6 + 15;
        if signed(call_at(m, ROLL, &[TWENTY])) < COMMON_SHARE {
            COMMON_CHOICE
        } else {
            RARE_CHOICE
        }
    } else {
        cost += 13;
        MAKER_CHOOSES
    };
    let target = m.ref_within(MAKER_BLOCK, MAKER_OFFSET);
    let low = m.call_with(
        target,
        &[
            DOOR_CLASS,
            DOOR_KIND,
            MAKER_CHOOSES,
            level as u16,
            MAKER_CHOOSES,
            chosen,
        ],
    );
    let high = m.reg(Reg::Dx);
    cost += 3;
    if low | high != 0 {
        cost += 6;
        call_at(m, PLACE_ON_MAP, &[row, column, low, high]);
    }
    cost
}

/// One field of a grid square, addressed exactly as the original addresses it:
/// the row times the row stride plus the column times the entry stride, folded
/// to sixteen bits before it meets the grid pointer -- a distant row wraps
/// rather than reaching past the grid.
fn square_field(m: &dyn Machine, row: i16, column: i16, field: u32) -> u16 {
    let grid = m.read_ref(m.image(GRID));
    let offset = (row as u16)
        .wrapping_mul(map::ROW_STRIDE)
        .wrapping_add((column as u16).wrapping_mul(map::ENTRY_STRIDE as u16));
    m.read16(m.bytes_of(m.ref_plus(grid, offset)) + field)
}

/// The enclosure: how far its wall reaches from the centre, and how much of
/// the inside is given back. The original spells them as the bare pairs plus
/// and minus five and plus and minus four.
const ENCLOSURE_REACH: i16 = 5;
const ENCLOSURE_INSIDE: i16 = 4;
/// The kind the wall is written as -- the same three the placement checks and
/// the sight walk treat as solid -- while carved squares (KIND_CARVED above)
/// are left alone by both passes.
const KIND_WALLED: u16 = 3;
/// The level the enclosure gets its entrance on.
const ENTRANCE_LEVEL: u16 = 1;
/// Rewriting a square's kind and resetting one to plain: the ported records
/// functions, the same two entries the blasts above reach as APPLY_EFFECT and
/// DRAW_SQUARE -- each caller names what it uses them for.
const SET_SQUARE_KIND: u32 = 0x0_BA4E;
const RESET_SQUARE: u32 = 0x0_B9B3;
/// The entrance placer, still emulated, called at its true seg:off split
/// (1511:000D). It knocks a walled square back to plain and stands a kind-9,
/// variant-4 thing there -- the way in -- unless the square is carved or one
/// already stands.
const PLACE_ENTRANCE_SEGMENT: u32 = 0x0_D010;
const PLACE_ENTRANCE: u16 = 0x000D;

/// Original: MAJIK+0x099E4 (0F5E:2504), entered by far call.
///
/// Wall an eleven-by-eleven enclosure around a point, restoring the nine-by-
/// nine inside to plain ground.
///
/// Two passes, both skipping whatever is off the map or carved. The first
/// writes the walled kind over the whole outer box -- releasing each square's
/// records as it goes -- and the second resets the inner box to plain, so the
/// wall that remains is the one-square ring between them.
///
/// On the first dungeon level only, an entrance is placed in the middle of a
/// side wall: at column plus five when the third argument is nought, at
/// column minus five otherwise. The placer is still emulated; it re-checks
/// the map, knocks the wall square back to plain, and stands the entrance
/// thing there.
pub fn wall_enclosure_abi(m: &mut dyn Machine) {
    let row = signed(m.arg16(0));
    let column = signed(m.arg16(1));
    let entrance_flag = m.arg16(2);

    // The exact instruction price of the path taken, counted from the
    // listing: ten instructions in, three stepping from the first box to the
    // second, and the passes and the tail price themselves.
    let mut cost: u64 = 10;
    cost += enclosure_pass(m, row, column, ENCLOSURE_REACH, true);
    cost += 3;
    cost += enclosure_pass(m, row, column, ENCLOSURE_INSIDE, false);

    // Four instructions test the level; on the entrance level two more choose
    // the side, and the entrance call is ten one way and nine the other --
    // the first ends with a jump to the shared exit, the second falls into
    // it.
    cost += 4;
    let level = m.read16(m.image(DUNGEON_LEVEL));
    if level == ENTRANCE_LEVEL {
        cost += 2;
        let (side, price) = if entrance_flag == 0 {
            (ENCLOSURE_REACH, 10)
        } else {
            (-ENCLOSURE_REACH, 9)
        };
        cost += price;
        let target = m.ref_within(PLACE_ENTRANCE_SEGMENT, PLACE_ENTRANCE);
        m.call_with(
            target,
            &[row as u16, column.wrapping_add(side) as u16, level],
        );
    }
    cost += 6;
    m.set_cost(cost);
    m.set_reg(Reg::Ax, 0);
}

/// One pass over the box around the centre: every square on the map that is
/// not carved is rewritten -- walled on the way out, plain on the way in.
///
/// Answers the exact instruction price of the pass, counted from the listing:
/// four per loop test (each recomputes its bound), three to start a row's
/// columns and one to step the row, and per square nine off the map,
/// twenty-three carved, and the write path's own thirty-one or twenty-nine.
fn enclosure_pass(m: &mut dyn Machine, row: i16, column: i16, reach: i16, walling: bool) -> u64 {
    let mut cost = 0u64;
    let mut r = row.wrapping_sub(reach);
    loop {
        cost += 4;
        if row.wrapping_add(reach) < r {
            break;
        }
        cost += 3;
        let mut c = column.wrapping_sub(reach);
        loop {
            cost += 4;
            if column.wrapping_add(reach) < c {
                break;
            }
            if call_at(m, ON_THE_MAP, &[r as u16, c as u16]) == 0 {
                cost += 9;
            } else if square_field(m, r, c, TERRAIN) == KIND_CARVED {
                cost += 23;
            } else if walling {
                call_at(m, SET_SQUARE_KIND, &[r as u16, c as u16, KIND_WALLED, 0]);
                cost += 31;
            } else {
                call_at(m, RESET_SQUARE, &[r as u16, c as u16, 0]);
                cost += 29;
            }
            c = c.wrapping_add(1);
        }
        cost += 1;
        r = r.wrapping_add(1);
    }
    cost
}

/// The darkener's proportions: levels per extra region, marks per region, and
/// the dice a region's base square is found with -- plus the margin the
/// original adds with two increments.
const LEVELS_PER_REGION: i16 = 0x14;
const MARKS_PER_REGION: u16 = 3;
const BASE_ROW_FACES: u16 = 0x60;
const BASE_COLUMN_FACES: u16 = 0x2E;
const BASE_MARGIN: i16 = 2;
// KIND_PLAIN, the six a square must be to take a mark, is shared with the
// vein walker's dead guards above.
/// A room's light record: its kind, where its magnitude lives, and how much
/// darkness one mark sinks it per ten dungeon levels.
const LIGHT_KIND: u16 = 0x25;
const LIGHT_MAGNITUDE: u32 = 0x12;
const DARKNESS_PER_MARK: u16 = 0x78;
const LEVELS_PER_DARKNESS: i16 = 0xA;
/// The per-square room slot: the square's word four, four bytes a slot in the
/// registry whose pointer sits at 0x4_0AD2 -- the table the sight walk in
/// map.rs reads under another name.
const SQUARE_ROOM: u32 = 4;
const ROOM_SLOTS: u32 = 0x4_0AD2;
const ROOM_SLOT_BYTES: u16 = 4;
/// Finding a record of a kind on a chain, and making one: both ported.
const FIND_BY_KIND: u32 = 0x0_6818;
const MAKE_RECORD: u32 = 0x2_1C29;
/// Heading a square's room chain with a fresh record: still emulated, called
/// at its true split (1305:019E).
const ATTACH_SEGMENT: u32 = 0x0_AF50;
const ATTACH: u16 = 0x019E;

/// Original: MAJIK+0x09C9F (0F5E:27BF), entered by far call. Its one caller
/// only enters it past dungeon level twenty.
///
/// Darken the dungeon's rooms, in regions that multiply with depth.
///
/// One region per twenty levels of depth, plus one. Each region picks a plain
/// square by rolling the whole map until one comes up, then scatters three
/// marks per region around it, each mark on its own plain, on-map square
/// within the region's band of the base. A mark finds the square's room
/// record chain through the square's slot word, looks for the room's light
/// record, makes and attaches an empty one when there is none, and sinks its
/// magnitude by a hundred and twenty per ten levels of depth -- two marks on
/// one room darken it twice.
///
/// Every search loop here looks at row nought, column nought before its first
/// roll -- the original jumps straight to the test with freshly zeroed
/// counters -- and that look reads the grid for real, so the port takes it
/// too.
pub fn darken_rooms_abi(m: &mut dyn Machine) {
    // The exact instruction price of the path taken, counted from the
    // listing: ten instructions in, seven out, and each loop's own prices
    // below.
    let mut cost: u64 = 10;

    let mut region: i16 = 0;
    loop {
        // The region test recomputes its bound each time: nine instructions
        // leaving, ten going round again.
        if regions(m) <= region {
            cost += 9;
            break;
        }
        cost += 10;

        // Find a plain square to base the region on: fourteen instructions a
        // look, sixteen more for each roll after a miss.
        cost += 3;
        let (mut base_row, mut base_column) = (0i16, 0i16);
        loop {
            cost += 14;
            if square_field(m, base_row, base_column, TERRAIN) == KIND_PLAIN {
                break;
            }
            cost += 16;
            base_row = signed(call_at(m, ROLL, &[BASE_ROW_FACES])).wrapping_add(BASE_MARGIN);
            base_column = signed(call_at(m, ROLL, &[BASE_COLUMN_FACES])).wrapping_add(BASE_MARGIN);
        }

        cost += 2;
        let mut mark: i16 = 0;
        loop {
            // The mark test: eleven instructions leaving, twelve going round.
            let marks = signed((regions(m) as u16).wrapping_mul(MARKS_PER_REGION));
            if marks <= mark {
                cost += 11;
                break;
            }
            cost += 12;

            // Scatter the mark near the base: each miss is fifteen
            // instructions on the kind or twenty-three on the map test, a
            // fresh pair of offsets is forty-seven, and the hit is
            // twenty-two. The offsets straddle the base by the region band:
            // band plus one minus a roll of twice that.
            cost += 3;
            let (mut row, mut column) = (0i16, 0i16);
            loop {
                if square_field(m, row, column, TERRAIN) != KIND_PLAIN {
                    cost += 15;
                } else if call_at(m, ON_THE_MAP, &[row as u16, column as u16]) != 0 {
                    cost += 22;
                    break;
                } else {
                    cost += 23;
                }
                cost += 47;
                let band = regions(m).wrapping_sub(1);
                let faces = (regions(m) as u16) << 1;
                let rolled = signed(call_at(m, ROLL, &[faces]));
                row = band
                    .wrapping_add(base_row)
                    .wrapping_add(1)
                    .wrapping_sub(rolled);
                let rolled = signed(call_at(m, ROLL, &[faces]));
                column = band
                    .wrapping_add(base_column)
                    .wrapping_add(1)
                    .wrapping_sub(rolled);
            }

            // The room's light record: found on the square's chain, or made
            // and attached. Twenty-nine instructions to the found test,
            // seventeen more to make and attach.
            let slot = square_field(m, row, column, SQUARE_ROOM);
            let table = m.read_ref(m.image(ROOM_SLOTS));
            let head =
                m.read_ref(m.bytes_of(m.ref_plus(table, slot.wrapping_mul(ROOM_SLOT_BYTES))));
            let raw = head.raw();
            call_at(
                m,
                FIND_BY_KIND,
                &[raw as u16, (raw >> 16) as u16, LIGHT_KIND],
            );
            let mut light = m.ref_in(Reg::Dx, Reg::Ax);
            cost += 29;
            if light.raw() == m.null_ref().raw() {
                call_at(m, MAKE_RECORD, &[LIGHT_KIND, 0, 0, 0, 0]);
                light = m.ref_in(Reg::Dx, Reg::Ax);
                let fresh = light.raw();
                let attach = m.ref_within(ATTACH_SEGMENT, ATTACH);
                m.call_with(
                    attach,
                    &[
                        row as u16,
                        column as u16,
                        fresh as u16,
                        (fresh >> 16) as u16,
                    ],
                );
                cost += 17;
            }

            // Eleven instructions sink the magnitude. There is no null check:
            // the original subtracts through whatever the find or the make
            // handed back, and so does the port.
            let sink = (level_over(m, LEVELS_PER_DARKNESS) as u16).wrapping_mul(DARKNESS_PER_MARK);
            let at = m.bytes_of(light) + LIGHT_MAGNITUDE;
            m.write16(at, m.read16(at).wrapping_sub(sink));
            cost += 11;
            mark = mark.wrapping_add(1);
        }
        cost += 1;
        region = region.wrapping_add(1);
    }
    cost += 7;
    m.set_cost(cost);
    m.set_reg(Reg::Ax, 0);
}

/// How many regions the level darkens: the dungeon level over twenty, plus
/// one. Recomputed wherever the original recomputes it.
fn regions(m: &dyn Machine) -> i16 {
    level_over(m, LEVELS_PER_REGION).wrapping_add(1)
}

/// The dungeon level over a divisor, divided as `cwd` then `idiv` divides:
/// signed, truncating towards nought.
fn level_over(m: &dyn Machine, divisor: i16) -> i16 {
    let level = i32::from(signed(m.read16(m.image(DUNGEON_LEVEL))));
    (level / i32::from(divisor)) as i16
}
