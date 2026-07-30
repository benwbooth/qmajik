//! The dungeon map.

use crate::shims::machine::{signed, Flag, Machine, Ref, Reg};

/// Playable width of the map, from the bounds the original enforces.
///
/// Coordinates are one-based: the original rejects zero as out of bounds
/// rather than treating it as the first column.
pub const MAP_WIDTH: i16 = 98;
pub const MAP_HEIGHT: i16 = 48;

/// Original: MAJIK+0x09854, entered by far call, 2,743 times from 24 sites.
///
/// Whether a coordinate lies on the map. The original compares signed, so a
/// negative coordinate is below the minimum rather than a large positive one,
/// which matters because callers do pass negatives when stepping off an edge.

/// The original is entered by far call with both coordinates on the stack.
pub fn position_in_bounds_abi(m: &mut dyn Machine) {
    let inside = port::map::position_in_bounds(signed(m.arg16(0)), signed(m.arg16(1)));
    m.set_reg(Reg::Ax, u16::from(inside));
}

/// Where the grid's base pointer is stored, as an offset into the load image.
pub const GRID_POINTER: u32 = 0x4_0678;
/// Bytes per grid row, and per entry, as the original's multiply and shifts
/// spell them. Fifty entries to a row.
pub const ROW_STRIDE: u16 = 400;
pub const ENTRY_STRIDE: u32 = 8;
/// The word within an entry that the marker below writes.
const ENTRY_STATE: u32 = 6;

/// Original: MAJIK+0x0B980 (1305:0A30), entered by far call, 2,006 times from
/// 4 sites.
///
/// Mark one grid entry, writing the state the original writes as a bare
/// constant. It returns zero regardless, so the callers that read the result
/// are reading a value that never varies.
pub fn mark_grid_entry_abi(m: &mut dyn Machine) {
    const MARKED: u16 = 2;

    let (row, column) = (m.arg16(0), m.arg16(1));
    // The original multiplies into DX:AX and keeps only AX, so a row far enough
    // down wraps rather than reaching past the grid. Reproduced deliberately:
    // it is the addressing the rest of the game agrees with.
    let offset = u32::from(row.wrapping_mul(ROW_STRIDE)) + u32::from(column) * ENTRY_STRIDE;

    if let Some(grid) = m.read_pointer(m.image(GRID_POINTER)) {
        m.write16(grid + offset + ENTRY_STATE, MARKED);
    }
    m.set_reg(Reg::Ax, 0);
}

/// The per-direction step tables, as load-image offsets. Each holds one word
/// per direction and is indexed by the direction number.
const COLUMN_STEPS: u32 = 0x4_0580;
const ROW_STEPS: u32 = 0x4_0594;

/// The kind that always counts as a match, whatever the caller asked for.
/// What it denotes is not established; only that it is privileged.
const KIND_ALWAYS_MATCHES: u16 = 8;

/// Directions, numbered as on a keypad, in the order the fall-through chains
/// test them -- the order is load-bearing for the instruction price: each
/// entry passed costs its compare and taken jump.
const DIAGONAL_TESTS: [u16; 4] = [9, 7, 3, 1];
const VERTICAL_TESTS: [u16; 2] = [8, 2];
const HORIZONTAL_TESTS: [u16; 2] = [6, 4];

// -- exact instruction prices, counted from the listing at 0xC5B3 --

/// The prologue and the two doubled table-step loads, before any test.
const STEP_LOADS: u64 = 24;
/// One passed chain entry: its compare and the jump taken to the probes.
const CHAIN_STEP: u64 = 2;
/// Falling off a chain unmatched: its compares, its failed jumps, and the
/// escaping jmp. The diagonal chain has four entries, the others two.
const DIAGONALS_MISSED: u64 = 9;
const VERTICALS_MISSED: u64 = 5;
const HORIZONTALS_MISSED: u64 = 5;
/// One unrolled probe block: address arithmetic, the kind read, the compare
/// and its branch. The middle cell of a span needs no inc/dec and is one
/// cheaper; comparing against the privileged kind folds the load into the
/// compare and is one cheaper again.
const PROBES_FOR_ASKED: [u64; 3] = [17, 16, 17];
const PROBES_FOR_PRIVILEGED: [u64; 3] = [16, 15, 16];
/// A matching probe jumps to the answer through a trampoline, one more
/// instruction -- except the last three horizontal blocks, whose compare
/// branches there directly.
const MATCH_JUMP: u64 = 1;
const MATCH_FALLS_IN: u64 = 0;
/// The shared epilogue is seven instructions; the found answer adds its mov
/// and jmp on the way there.
const EXIT_FOUND: u64 = 8;
const EXIT_EMPTY: u64 = 7;

/// Walk one unrolled triple of probes as the original does: every block runs
/// until one matches, and the first cell holding the target pays its jump to
/// the answer and stops the walk.
fn probe_span(
    kinds: &[Option<u16>; 3],
    target: u16,
    prices: &[u64; 3],
    match_jump: u64,
    cost: &mut u64,
) -> bool {
    for (kind, price) in kinds.iter().zip(prices) {
        *cost += price;
        if *kind == Some(target) {
            *cost += match_jump;
            return true;
        }
    }
    false
}

/// Original: MAJIK+0x0C5B3 (1305:1663), entered by far call, 3,850 times.
///
/// Whether a cell of the given kind lies beside a step in the given direction.
///
/// The original is 461 instructions because the compiler unrolled it: the same
/// probe appears twenty-four times with different offsets, and the direction
/// test is a fall-through chain rather than a switch, so a diagonal runs its
/// twelve probes and then falls into the tests for the other cases and fails
/// them. Written out, it is two three-cell spans and a rule about which
/// directions look at which.
///
/// Two details are rules rather than shape. The privileged kind matches
/// whatever the caller asked for, so a caller looking for one kind can still be
/// answered by another. And the steps are taken from the tables *doubled* --
/// the original shifts each table entry left once before using it -- so the
/// spans sit two cells out, not one.
///
/// The cost is declared per path because no constant is right for a chain of
/// fall-throughs: the probes walk the original's own order -- a span against
/// the asked kind, the same span against the privileged one -- and each block
/// pays its counted price until one matches; a walk that matches nothing then
/// pays for failing the remaining direction chains on its way out.
pub fn matching_cell_near_step_abi(m: &mut dyn Machine) {
    let (row, column, direction, wanted) = (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));

    let step = |m: &mut dyn Machine, table: u32| {
        m.read16(m.image(table) + u32::from(direction) * 2)
            .wrapping_mul(2)
    };
    let column_step = step(m, COLUMN_STEPS);
    let row_step = step(m, ROW_STEPS);

    // The span across the columns, and the span across the rows.
    let across_rows = [
        (row.wrapping_sub(1), column.wrapping_add(column_step)),
        (row, column.wrapping_add(column_step)),
        (row.wrapping_add(1), column.wrapping_add(column_step)),
    ];
    let across_columns = [
        (row.wrapping_add(row_step), column.wrapping_sub(1)),
        (row.wrapping_add(row_step), column),
        (row.wrapping_add(row_step), column.wrapping_add(1)),
    ];
    let kinds = |m: &mut dyn Machine, span: [(u16, u16); 3]| span.map(|(r, c)| kind_at(m, r, c));

    let mut cost = STEP_LOADS;
    let found;
    if let Some(passed) = DIAGONAL_TESTS.iter().position(|d| *d == direction) {
        cost += CHAIN_STEP * (passed as u64 + 1);
        let rows = kinds(m, across_rows);
        let columns = kinds(m, across_columns);
        found = probe_span(&rows, wanted, &PROBES_FOR_ASKED, MATCH_JUMP, &mut cost)
            || probe_span(
                &rows,
                KIND_ALWAYS_MATCHES,
                &PROBES_FOR_PRIVILEGED,
                MATCH_JUMP,
                &mut cost,
            )
            || probe_span(&columns, wanted, &PROBES_FOR_ASKED, MATCH_JUMP, &mut cost)
            || probe_span(
                &columns,
                KIND_ALWAYS_MATCHES,
                &PROBES_FOR_PRIVILEGED,
                MATCH_JUMP,
                &mut cost,
            );
        if !found {
            cost += VERTICALS_MISSED + HORIZONTALS_MISSED;
        }
    } else if let Some(passed) = VERTICAL_TESTS.iter().position(|d| *d == direction) {
        cost += DIAGONALS_MISSED + CHAIN_STEP * (passed as u64 + 1);
        let rows = kinds(m, across_rows);
        found = probe_span(&rows, wanted, &PROBES_FOR_ASKED, MATCH_JUMP, &mut cost)
            || probe_span(
                &rows,
                KIND_ALWAYS_MATCHES,
                &PROBES_FOR_PRIVILEGED,
                MATCH_JUMP,
                &mut cost,
            );
        if !found {
            cost += HORIZONTALS_MISSED;
        }
    } else if let Some(passed) = HORIZONTAL_TESTS.iter().position(|d| *d == direction) {
        cost += DIAGONALS_MISSED + VERTICALS_MISSED + CHAIN_STEP * (passed as u64 + 1);
        let columns = kinds(m, across_columns);
        found = probe_span(&columns, wanted, &PROBES_FOR_ASKED, MATCH_JUMP, &mut cost)
            || probe_span(
                &columns,
                KIND_ALWAYS_MATCHES,
                &PROBES_FOR_PRIVILEGED,
                MATCH_FALLS_IN,
                &mut cost,
            );
    } else {
        // Any other direction probes nothing and is answered no, which is what
        // the original's chain of failed comparisons amounts to.
        cost += DIAGONALS_MISSED + VERTICALS_MISSED + HORIZONTALS_MISSED;
        found = false;
    }

    cost += if found { EXIT_FOUND } else { EXIT_EMPTY };
    m.set_cost(cost);
    m.set_reg(Reg::Ax, u16::from(found));
}

/// The kinds that count as open on both of these checks. Kind 8 is the same
/// privileged one [`matching_cell_near_step`] answers to whatever was asked.
const OPEN_KINDS: [u16; 2] = [3, KIND_ALWAYS_MATCHES];

/// Original: MAJIK+0x07E2E (0F5E:094E), entered by far call, 166 times.
///
/// Whether a position has open cells on both sides of either axis.
///
/// The original is written as a chain of falls-through rather than two tests,
/// which hides the shape: if the cell below is not open it goes straight to the
/// horizontal pair, and if it *is* open but the cell above is not, it goes to
/// the same place. Either way the horizontal pair gets its own chance, so this
/// is an `or` of two `and`s and not a single ordered walk.
pub fn flanked_on_an_axis_abi(m: &mut dyn Machine) {
    let (row, column) = (m.arg16(0), m.arg16(1));

    let open = |m: &mut dyn Machine, r: u16, c: u16| matches!(kind_at(m, r, c), Some(kind) if OPEN_KINDS.contains(&kind));
    let vertical = open(m, row.wrapping_add(1), column) && open(m, row.wrapping_sub(1), column);
    let horizontal = open(m, row, column.wrapping_add(1)) && open(m, row, column.wrapping_sub(1));

    m.set_reg(Reg::Ax, u16::from(vertical || horizontal));
}

/// The kind stored in a grid cell.
fn kind_at(m: &mut dyn Machine, row: u16, column: u16) -> Option<u16> {
    let grid = m.read_pointer(m.image(GRID_POINTER))?;
    // The original multiplies into DX:AX and keeps only AX, so the addressing
    // wraps rather than reaching past the grid. Reproduced, because every other
    // part of the game agrees with it.
    let offset = u32::from(row.wrapping_mul(ROW_STRIDE))
        + u32::from(column.wrapping_mul(ENTRY_STRIDE as u16));
    Some(m.read16(grid + offset + ENTRY_KIND))
}

/// The word within a grid entry holding its kind. The same word the marker
/// writes.
pub const ENTRY_KIND: u32 = 6;

/// The view window: where it sits on the map, and how large it is. Load-image
/// offsets.
const VIEW_ROW: u32 = 0x4_0684;
const VIEW_COLUMN: u32 = 0x4_0686;
const VIEW_HEIGHT: u32 = 0x4_057E;
const VIEW_WIDTH: u32 = 0x4_057C;

/// Original: MAJIK+0x05C03 (0F5E:0723), entered by far call, 212 times from 27
/// sites -- more call sites than almost anything else.
///
/// Whether a position falls inside the part of the map currently on screen.
///
/// Both bounds are signed and the far edge is exclusive: the original tests the
/// near edge with `jl` and the far edge with `jle` against the sum, so a
/// position exactly on the far edge is outside. Treating it as inclusive would
/// draw a row that belongs to the next screenful.

/// Where the view sits and how big it is.

/// Read the view window out of the game's own state.
fn view_window(m: &dyn Machine) -> port::map::ViewWindow {
    port::map::ViewWindow {
        row: signed(m.read16(m.image(VIEW_ROW))),
        column: signed(m.read16(m.image(VIEW_COLUMN))),
        height: signed(m.read16(m.image(VIEW_HEIGHT))),
        width: signed(m.read16(m.image(VIEW_WIDTH))),
    }
}

/// Where a record keeps the position it occupies. Bytes, not words, so a
/// coordinate here cannot be negative however the comparisons are spelled.
const RECORD_ROW: u32 = 0x2B;
const RECORD_COLUMN: u32 = 0x2C;

/// Original: MAJIK+0x05BB1 (0C2D:19E1), entered by far call, 5 times from 9
/// sites.
///
/// Whether the position a record occupies is on screen.
///
/// The same test as [`within_view`], against a position taken from the record
/// rather than from the caller. The record holds its coordinates as single
/// bytes, so they are always positive -- the signed comparisons the original
/// uses cannot make one negative, and the lower bounds are the only thing that
/// can reject a small coordinate.
pub fn record_within_view_abi(m: &mut dyn Machine) {
    let record = m.ref_arg(0);
    let at = m.bytes_of(record);
    let inside = port::map::within_view(
        i16::from(m.read8(at + RECORD_ROW)),
        i16::from(m.read8(at + RECORD_COLUMN)),
        view_window(m),
    );
    m.set_reg(Reg::Ax, u16::from(inside));
}

pub fn within_view_abi(m: &mut dyn Machine) {
    let view = view_window(m);
    let inside = port::map::within_view(signed(m.arg16(0)), signed(m.arg16(1)), view);
    m.set_reg(Reg::Ax, u16::from(inside));
}

/// The character grid the game draws into: where its pointer is kept, and its
/// shape. Two bytes to a cell -- the character and its attributes.
const SCREEN_POINTER: u32 = 0x4_06AB;
const SCREEN_ROWS: u16 = 100;
const SCREEN_COLUMNS: u16 = 50;
const SCREEN_ROW_STRIDE: u16 = 100;
const SCREEN_CELL_STRIDE: u16 = 2;
/// What a cleared cell holds, and the attribute bit set on every one.
const BLANK: u8 = b' ';
const ATTRIBUTE_CLEARED: u8 = 1;

/// Original: MAJIK+0x0565B (0C2D:148B), entered by far call, twice from 3
/// sites.
///
/// Blank the character grid.
///
/// The attribute byte is *or*-ed rather than assigned, so whatever else it
/// carried survives being blanked -- the cell is cleared of its character but
/// not of everything the game knows about it.
pub fn blank_screen_abi(m: &mut dyn Machine) {
    if let Some(screen) = m.read_pointer(m.image(SCREEN_POINTER)) {
        for row in 0..SCREEN_ROWS {
            for column in 0..SCREEN_COLUMNS {
                let at = screen
                    + u32::from(row.wrapping_mul(SCREEN_ROW_STRIDE))
                    + u32::from(column.wrapping_mul(SCREEN_CELL_STRIDE));
                m.write8(at, BLANK);
                let attributes = m.read8(at + 1);
                m.write8(at + 1, attributes | ATTRIBUTE_CLEARED);
            }
        }
    }
    m.set_reg(Reg::Ax, 0);
}

/// The whole grid, as this sweep walks it. Larger than the playable area: the
/// border rows and columns are swept too.
const GRID_ROWS: u16 = 100;
const GRID_COLUMNS: u16 = 50;

/// The kinds these sweeps deal in.
const KIND_PLAIN: u16 = 6;
const KIND_MARKED: u16 = 2;
const KIND_WALL: u16 = 8;
const KIND_DOORWAY: u16 = 3;

/// Change every position of one kind into another, over a given extent.
///
/// Only positions of exactly the old kind are touched; everything else is
/// passed over. So a sweep marks what is *left* rather than everything, and
/// running one twice does nothing the second time.
fn convert(
    m: &mut dyn Machine,
    rows: std::ops::Range<u16>,
    columns: std::ops::Range<u16>,
    from: u16,
    to: u16,
) {
    for row in rows {
        for column in columns.clone() {
            if crate::shims::records::kind_of_position(m, row, column) == from {
                crate::shims::records::set_position_kind_directly(m, row, column, to);
            }
        }
    }
}

/// Read the whole grid out of the machine.
///
/// The sweeps below are ordinary Rust over this, which is the shape every shim
/// is meant to end up: marshal in, compute, marshal out. It costs a pass over
/// five thousand cells either way, which is nothing against what the original
/// spends walking the same grid an instruction at a time.
fn read_grid(m: &dyn Machine) -> Option<port::map::Grid> {
    let base = m.read_pointer(m.image(GRID_POINTER))?;
    let mut cells = Vec::with_capacity(
        usize::from(port::map::GRID_ROWS) * usize::from(port::map::GRID_COLUMNS),
    );
    for row in 0..port::map::GRID_ROWS {
        for column in 0..port::map::GRID_COLUMNS {
            let at = base + entry_offset(row, column);
            cells.push(port::map::Cell {
                objects: m.read16(at),
                creature: m.read16(at + 2),
                records: m.read16(at + 4),
                kind: m.read16(at + ENTRY_KIND),
            });
        }
    }
    Some(port::map::Grid::new(cells))
}

/// Write back only the kinds, which is all the sweeps change.
fn write_kinds(m: &mut dyn Machine, grid: &port::map::Grid) {
    let Some(base) = m.read_pointer(m.image(GRID_POINTER)) else {
        return;
    };
    for row in 0..port::map::GRID_ROWS {
        for column in 0..port::map::GRID_COLUMNS {
            let at = base + entry_offset(row, column);
            m.write16(at + ENTRY_KIND, grid.at(row, column).kind);
        }
    }
}

fn entry_offset(row: u16, column: u16) -> u32 {
    u32::from(row.wrapping_mul(ROW_STRIDE)) + u32::from(column) * ENTRY_STRIDE
}

/// What the whole-map teardown leans on. The kind writer and the record
/// clearer are already ported and reached through the machine like any other
/// callee. The two per-cell teardowns and the final reclaimer are still
/// emulated; none of the three has a jump table, but each is entered at the
/// true segment split its `lcall` spells (1305:1592, 1305:14FF, 3B8F:0B6F)
/// rather than a normalised one.
const SET_POSITION_KIND: u32 = 0x0_BA4E;
const CLEAR_POSITION_RECORDS: u32 = 0x0_C382;
/// The block the two teardowns live in -- segment 1305 of the image -- and
/// their entries: releasing a position's blocker, and taking down whatever
/// creature stands there.
const POSITION_BLOCK: u32 = 0x0_AF50;
const RELEASE_BLOCKER: u16 = 0x1592;
const TAKE_DOWN_CREATURE: u16 = 0x14FF;
/// The record pool's block -- segment 3B8F -- and the reclaimer that sweeps
/// every freed record back into it.
const POOL_BLOCK: u32 = 0x3_37F0;
const RECLAIM_EVERYTHING: u16 = 0x0B6F;

/// The kind every position is filled back with -- the unbroken ground the
/// builder then carves a level out of -- and the nought passed where other
/// callers of the kind writer pass the dungeon level. Both are bare numbers
/// at MAJIK+0x095C0.
const KIND_UNCARVED: u16 = 3;
const NO_LEVEL: u16 = 0;

/// The exact instruction prices of MAJIK+0x095AB, counted from the listing.
/// Entry and exit are seven each, the closing `lcall` and `retf` included.
/// Loop control is the `xor`+`jmp` into each loop, a two-instruction bound
/// test run once more than the body, and a back-jump and an increment per
/// iteration: 2 + 101*2 + 100 + 100 outer, 2 + 51*2 + 50 + 50 per row. The
/// fixed cell price is the kind call with its four pushes and `add sp` (8),
/// the first slot probe (22), and the two shorter probes (22 each); every
/// release taken adds its two pushes, the call, and two `pop cx`.
const RAZE_ENTRY_AND_EXIT: u64 = 14;
const RAZE_OUTER_CONTROL: u64 = 404;
const RAZE_ROW_CONTROL: u64 = 204;
const RAZE_CELL: u64 = 74;
const RAZE_RELEASE: u64 = 5;

/// Original: MAJIK+0x095AB (0F5E:20CB), entered by far call, once a session.
///
/// Raze the whole map -- border rows included -- before the builder carves a
/// level. Every position is set back to uncarved ground, which releases the
/// records standing on it, and is then swept for what the kind change leaves
/// behind: a floor list whose table slot is still non-null, its blocker, and
/// its creature, each through its own teardown. One reclaim pass at the end
/// puts everything freed back in the record pool.
///
/// The floor probe re-reads the position's list index *after* the kind change
/// has already emptied an occupied position -- and zeroed its index with it,
/// so on those positions the probe reads slot nought of the table rather than
/// the position's own list. Reproduced rather than smoothed over: the order
/// records are released in is the order the pool hands them back out, and the
/// builder draws from that pool.
pub fn raze_the_map_abi(m: &mut dyn Machine) {
    let mut releases: u64 = 0;
    for row in 0..GRID_ROWS {
        for column in 0..GRID_COLUMNS {
            call_at(
                m,
                SET_POSITION_KIND,
                &[row, column, KIND_UNCARVED, NO_LEVEL],
            );

            if !record_at(m, row as i16, column as i16, CELL_FLOOR, FLOOR_TABLE).is_null() {
                call_at(m, CLEAR_POSITION_RECORDS, &[row, column]);
                releases += 1;
            }
            if !record_at(m, row as i16, column as i16, CELL_BLOCKER, BLOCKER_TABLE).is_null() {
                let target = m.ref_within(POSITION_BLOCK, RELEASE_BLOCKER);
                m.call_with(target, &[row, column]);
                releases += 1;
            }
            if !record_at(m, row as i16, column as i16, CELL_CREATURE, CREATURE_TABLE).is_null() {
                let target = m.ref_within(POSITION_BLOCK, TAKE_DOWN_CREATURE);
                m.call_with(target, &[row, column]);
                releases += 1;
            }
        }
    }
    let target = m.ref_within(POOL_BLOCK, RECLAIM_EVERYTHING);
    m.call_with(target, &[]);

    // The exact price of the path taken: the fixed sweep plus five
    // instructions for every release that fired. Everything reached through
    // `call_with` charges itself.
    m.set_cost(
        RAZE_ENTRY_AND_EXIT
            + RAZE_OUTER_CONTROL
            + u64::from(GRID_ROWS) * RAZE_ROW_CONTROL
            + u64::from(GRID_ROWS) * u64::from(GRID_COLUMNS) * RAZE_CELL
            + releases * RAZE_RELEASE,
    );
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x096EA (0F5E:220A), entered by far call, from 3 sites.
pub fn mark_plain_positions_abi(m: &mut dyn Machine) {
    if let Some(mut grid) = read_grid(m) {
        port::map::mark_plain_positions(&mut grid);
        write_kinds(m, &grid);
    }
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x09757 (0F5E:2277), entered by far call.
pub fn open_inner_walls_abi(m: &mut dyn Machine) {
    if let Some(mut grid) = read_grid(m) {
        port::map::open_inner_walls(&mut grid);
        write_kinds(m, &grid);
    }
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x097C6 (0F5E:22E6), entered by far call, from 2 sites.
///
/// Wall the border in.
///
/// Both loops run to the *full* extent, so the four corners are written twice
/// -- once by the column pass and once by the row pass. Harmless here because
/// the kind written is the same, and worth knowing because it is not a mistake
/// to tidy: skipping the overlap would change how many times the position's
/// records are released.
pub fn wall_the_border_abi(m: &mut dyn Machine) {
    for row in 0..GRID_ROWS {
        for column in [0, GRID_COLUMNS - 1] {
            crate::shims::records::set_position_kind(m, row, column, KIND_WALL);
        }
    }
    for column in 0..GRID_COLUMNS {
        for row in [0, GRID_ROWS - 1] {
            crate::shims::records::set_position_kind(m, row, column, KIND_WALL);
        }
    }
    m.set_reg(Reg::Ax, 0);
}

/// The map, as a grid of eight-byte cells reached through a pointer the game
/// keeps in one place, and the creature table each cell indexes into.
const MAP_GRID: u32 = 0x4_0678;
const CELL_BYTES: u32 = 8;
const CELL_CREATURE: u32 = 2;
const CREATURE_TABLE: u32 = 0x4_0ACE;
const CREATURE_SLOT_BYTES: u32 = 4;

/// Creature flags, in the two bytes that hold them.
const FLAGS: u32 = 0x2D;
const SEES_THROUGH_WALLS: u8 = 0x08;
const CAN_BE_SEEN: u8 = 0x20;
const SEES_THE_UNSEEABLE: u8 = 0x40;
const OTHER_FLAGS: u32 = 0x30;
const CANNOT_SEE: u8 = 0x80;

/// Nothing is looked for beyond this many squares on either axis, so the walk
/// is bounded before it starts.
const SIGHT_LIMIT: i16 = 12;
/// A noticing roll is out of a hundred, and stealth is subtracted from it.
const OUT_OF: i16 = 100;

/// The two functions the walk leans on: whether a square stops sight, and the
/// roll that decides whether something is noticed.
const BLOCKS_SIGHT: u32 = 0x0_CC06;
const NOTICING_ROLL: u32 = 0x2_3760;
const STEALTH: u32 = 0x3_4F95;

/// How the walk steps, which depends on the shape of the line. The original
/// keeps these as a bitmask it switches on, and only ever sets one bit.
const DIAGONAL: u16 = 1;
const VERTICAL: u16 = 2;
const HORIZONTAL: u16 = 4;
const MOSTLY_VERTICAL: u16 = 8;
const MOSTLY_HORIZONTAL: u16 = 0x10;

/// Read whichever creature stands on a square, which may be none.
fn creature_at(m: &mut dyn Machine, row: u16, column: u16) -> Ref {
    let grid = m.read_ref(m.image(MAP_GRID));
    // The offset arithmetic is the original's: a sixteen-bit multiply whose
    // low half joins the pointer's offset, so a wild row folds back into the
    // segment instead of walking out of it.
    let offset = row
        .wrapping_mul(ROW_STRIDE)
        .wrapping_add(column.wrapping_mul(CELL_BYTES as u16));
    let cell = m.bytes_of(m.ref_plus(grid, offset));
    let which = m.read16(cell + CELL_CREATURE);
    let table = m.read_ref(m.image(CREATURE_TABLE));
    let slot = m.bytes_of(table) + u32::from(which) * CREATURE_SLOT_BYTES;
    m.read_ref(slot)
}

/// Original: MAJIK+0x05071 (0C2D:0EA1), entered by far call, from 43 sites.
///
/// Whether whoever stands on one square can see whoever stands on another, and
/// if so, which creature that is -- the answer is the creature itself, or
/// nothing.
///
/// The line between the two squares is walked a square at a time, and anything
/// that stops sight on the way ends the walk short. Arriving is not enough on
/// its own: the creature there must then fail a noticing roll against its own
/// stealth, and must be the kind of thing that can be seen at all -- unless the
/// watcher is the kind that sees what cannot be.
///
/// The walk steps differently depending on the shape of the line. A diagonal
/// steps both ways at once and a straight line steps one way; anything else
/// steps along its longer axis and interpolates the other from the cross
/// product, which is what keeps the line straight without fractions.
pub fn creature_in_view_abi(m: &mut dyn Machine) {
    let mut row = m.arg16(0) as i16;
    let mut column = m.arg16(1) as i16;
    let target_row = m.arg16(2) as i16;
    let target_column = m.arg16(3) as i16;

    let nothing = m.null_ref();
    let watcher = creature_at(m, row as u16, column as u16);
    if watcher.raw() == nothing.raw() {
        return answer(m, nothing);
    }
    if (target_row - row).abs() > SIGHT_LIMIT || (target_column - column).abs() > SIGHT_LIMIT {
        return answer(m, nothing);
    }
    let at = m.bytes_of(watcher);
    if m.read8(at + OTHER_FLAGS) & CANNOT_SEE != 0 {
        return answer(m, nothing);
    }
    let ignores_walls = m.read8(at + FLAGS) & SEES_THROUGH_WALLS != 0;

    let stealth = call_at(m, STEALTH, &far_words(watcher)) as i16;
    let to_notice = OUT_OF - stealth;

    // The shape of the line is settled once, from where the walk starts.
    let across = target_row - row;
    let down = target_column - column;
    let step_row = if across > 0 { 1 } else { -1 };
    let step_column = if down > 0 { 1 } else { -1 };
    // Each test overwrites the last, so the final one that holds decides -- a
    // straight line is classified straight even though it is also "mostly".
    let mut shape = 0u16;
    if across.abs() == down.abs() {
        shape = DIAGONAL;
    }
    if down.abs() > across.abs() {
        shape = MOSTLY_VERTICAL;
    }
    if across.abs() > down.abs() {
        shape = MOSTLY_HORIZONTAL;
    }
    if across.abs() == 0 {
        shape = VERTICAL;
    }
    if down.abs() == 0 {
        shape = HORIZONTAL;
    }
    // Held in sixteen bits and allowed to wrap, exactly as the original's
    // multiplies do -- the line stays straight because both sides wrap alike.
    let cross = (across as u16)
        .wrapping_mul(column as u16)
        .wrapping_sub((down as u16).wrapping_mul(row as u16));

    let mut remaining_across = across;
    let mut remaining_down = down;
    while remaining_across != 0 || remaining_down != 0 {
        match shape {
            DIAGONAL => {
                row += step_row;
                column += step_column;
            }
            VERTICAL => column += step_column,
            HORIZONTAL => row += step_row,
            MOSTLY_VERTICAL => {
                column += step_column;
                let known = (across as u16).wrapping_mul(column as u16);
                let over = (down as u16).wrapping_mul(0xFFFF) as i16;
                row = divide(cross.wrapping_sub(known) as i16, over);
            }
            MOSTLY_HORIZONTAL => {
                row += step_row;
                let known = (down as u16).wrapping_mul(row as u16);
                column = divide(known.wrapping_add(cross) as i16, across);
            }
            _ => {}
        }

        if !ignores_walls && call_at(m, BLOCKS_SIGHT, &[row as u16, column as u16]) == 0 {
            // A wall on the far square is what is being looked at, not through.
            if row != target_row || column != target_column {
                return answer(m, nothing);
            }
        }
        remaining_across = target_row - row;
        remaining_down = target_column - column;
    }

    if row != target_row || column != target_column {
        return answer(m, nothing);
    }
    let seen = creature_at(m, row as u16, column as u16);
    if seen.raw() == nothing.raw() {
        return answer(m, nothing);
    }
    if (call_at(m, NOTICING_ROLL, &[row as u16, column as u16]) as i16) < to_notice {
        return answer(m, nothing);
    }
    let seen_at = m.bytes_of(seen);
    if m.read8(seen_at + FLAGS) & CAN_BE_SEEN != 0 && m.read8(at + FLAGS) & SEES_THE_UNSEEABLE == 0
    {
        return answer(m, nothing);
    }
    answer(m, seen)
}

/// A far pointer as the pair of words a result is carried in.
fn answer(m: &mut dyn Machine, pointer: Ref) {
    let raw = pointer.raw();
    m.set_reg(Reg::Ax, raw as u16);
    m.set_reg(Reg::Dx, (raw >> 16) as u16);
}

fn far_words(pointer: Ref) -> [u16; 2] {
    let raw = pointer.raw();
    [raw as u16, (raw >> 16) as u16]
}

fn call_at(m: &mut dyn Machine, at: u32, arguments: &[u16]) -> u16 {
    let target = m.ref_at(m.image(at));
    m.call_with(target, arguments)
}

/// Sixteen-bit signed division, as `cwd` then `idiv` performs it.
fn divide(dividend: i16, divisor: i16) -> i16 {
    if divisor == 0 {
        return 0;
    }
    (i32::from(dividend) / i32::from(divisor)) as i16
}

/// The cell fields the two sight walks read, and the tables they index.
/// The floor word and its table are shared with the vein walker in mapgen.
const CELL_BLOCKER: u32 = 4;
pub const CELL_FLOOR: u32 = 0;
const CELL_TERRAIN: u32 = 6;
const BLOCKER_TABLE: u32 = 0x4_0AD2;
pub const FLOOR_TABLE: u32 = 0x4_0ACA;
/// Where a blocker keeps the thing it stands on, and its own next layer.
const BLOCKER_OWNER: u32 = 0x14;

/// The property that stops sight, and the one that lets it through anyway.
const STOPS_SIGHT: u16 = 0x45C;
const SEE_THROUGH: u16 = 0x55;
/// The terrain that only blocks for those who cannot see through walls.
const OPEN_TERRAIN: u16 = 3;
const DOORWAY_TERRAIN: u16 = 8;

/// Looking a property up on a record.
const FIND_PROPERTY: u32 = 0x0_6818;
/// Where the watcher keeps the square it stands on.
const CREATURE_ROW: u32 = 0x2B;
const CREATURE_COLUMN: u32 = 0x2C;
/// Whether a square is on the map at all.
const IN_BOUNDS: u32 = 0x0_9854;

/// Withdrawn once for over-blocking, and the fault was not in the blocking at
/// all: the original enters its walk at the loop *test*, so a watcher already
/// standing on the target square answers yes without taking a step. The first
/// version stepped first -- a watcher looking at its own square walked away and
/// never arrived. Found by comparing the loop shape against
/// [`creature_in_view_abi`], whose while-loop tests first and verified clean.
///
/// Original: MAJIK+0x052F8 (0C2D:1128), entered by far call, from 29 sites.
///
/// Whether a creature can see a given square: the same walk as
/// [`creature_in_view_abi`], started from the creature's own square rather than
/// one passed in, and answering yes or no rather than naming what was found.
///
/// What differs past the walk is what counts as blocking. This reads the
/// blocker on each square rather than the creature, and a blocker stops sight
/// only if it has the property for it *and* lacks the one that overrides it --
/// a window has both. Failing that, open terrain with nothing standing on it
/// stops nobody, and a doorway stops only those who cannot see through walls.
///
/// The last instructions are not in the disassembler's listing, which stops at
/// 285: the ending is `xor ax, ax` for no and `mov ax, 1` for yes, with the
/// loop test written twice. The second copy is the loop; the first is the
/// arrival check, which is why a blocker on the target square is looked at
/// rather than through.
pub fn creature_can_see_abi(m: &mut dyn Machine) {
    let watcher = m.ref_arg(0);
    let target_row = m.arg16(2) as i16;
    let target_column = m.arg16(3) as i16;

    let at = m.bytes_of(watcher);
    let mut row = i16::from(m.read8(at + CREATURE_ROW));
    let mut column = i16::from(m.read8(at + CREATURE_COLUMN));

    let no = |m: &mut dyn Machine| m.set_reg(Reg::Ax, 0);
    if call_at(m, IN_BOUNDS, &[row as u16, column as u16]) == 0 {
        return no(m);
    }
    if (target_row - row).abs() > SIGHT_LIMIT || (target_column - column).abs() > SIGHT_LIMIT {
        return no(m);
    }
    if m.read8(at + OTHER_FLAGS) & CANNOT_SEE != 0 {
        return no(m);
    }
    let stealth = call_at(m, STEALTH, &far_words(watcher)) as i16;
    if (call_at(m, NOTICING_ROLL, &[target_row as u16, target_column as u16]) as i16)
        < OUT_OF - stealth
    {
        return no(m);
    }
    let through_walls = m.read8(at + FLAGS) & SEES_THROUGH_WALLS != 0;

    let across = target_row - row;
    let down = target_column - column;
    let step_row = if across > 0 { 1 } else { -1 };
    let step_column = if down > 0 { 1 } else { -1 };
    let mut shape = 0u16;
    if across.abs() == down.abs() {
        shape = DIAGONAL;
    }
    if down.abs() > across.abs() {
        shape = MOSTLY_VERTICAL;
    }
    if across.abs() > down.abs() {
        shape = MOSTLY_HORIZONTAL;
    }
    if across.abs() == 0 {
        shape = VERTICAL;
    }
    if down.abs() == 0 {
        shape = HORIZONTAL;
    }
    let cross = (across as u16)
        .wrapping_mul(column as u16)
        .wrapping_sub((down as u16).wrapping_mul(row as u16));

    while row != target_row || column != target_column {
        match shape {
            DIAGONAL => {
                row += step_row;
                column += step_column;
            }
            VERTICAL => column += step_column,
            HORIZONTAL => row += step_row,
            MOSTLY_VERTICAL => {
                column += step_column;
                let known = (across as u16).wrapping_mul(column as u16);
                let over = (down as u16).wrapping_mul(0xFFFF) as i16;
                row = divide(cross.wrapping_sub(known) as i16, over);
            }
            MOSTLY_HORIZONTAL => {
                row += step_row;
                let known = (down as u16).wrapping_mul(row as u16);
                column = divide(known.wrapping_add(cross) as i16, across);
            }
            _ => {}
        }
        let arrived = row == target_row && column == target_column;

        // What stands on the square, and whether it stops sight. A blocker
        // stops it outright unless the watcher sees through walls.
        let blocker = record_at(m, row, column, CELL_BLOCKER, BLOCKER_TABLE);
        if has_property(m, blocker, STOPS_SIGHT) && !through_walls {
            return arrival(m, arrived);
        }

        // Otherwise walk the chain of things lying on the square. Each one is
        // asked about the thing it holds rather than itself, and stops sight
        // only if that holds the property *and* lacks the one overriding it --
        // a window has both, so it is looked through.
        let mut lying = record_at(m, row, column, CELL_FLOOR, FLOOR_TABLE);
        while lying.raw() != m.null_ref().raw() {
            let held = m.read_ref(m.bytes_of(lying) + BLOCKER_OWNER);
            if has_property(m, held, STOPS_SIGHT)
                && !has_property(m, held, SEE_THROUGH)
                && !through_walls
            {
                return arrival(m, arrived);
            }
            lying = m.read_ref(m.bytes_of(lying));
        }

        // Nothing lying on it: the square itself decides. Open ground stops
        // only those who cannot see through walls, and a doorway stops even
        // those who can.
        let terrain = cell_field(m, row, column, CELL_TERRAIN);
        if terrain == OPEN_TERRAIN && !through_walls {
            return arrival(m, arrived);
        }
        if terrain == DOORWAY_TERRAIN {
            return arrival(m, arrived);
        }

        if arrived {
            break;
        }
    }
    // Arrived, or never had anywhere to go: the watcher's own square is
    // visible to it without a step being taken.
    m.set_reg(Reg::Ax, 1)
}

/// Something stops the line here. That is only a failure if the walk had
/// further to go: whatever stands on the square being looked at is what is
/// being looked at.
fn arrival(m: &mut dyn Machine, arrived: bool) {
    m.set_reg(Reg::Ax, u16::from(arrived));
}

/// The record a square's chosen field indexes into one of the tables.
fn record_at(m: &mut dyn Machine, row: i16, column: i16, field: u32, table: u32) -> Ref {
    let grid = m.read_ref(m.image(MAP_GRID));
    let offset = (row as u16)
        .wrapping_mul(ROW_STRIDE)
        .wrapping_add((column as u16).wrapping_mul(CELL_BYTES as u16));
    let cell = m.bytes_of(m.ref_plus(grid, offset));
    let which = m.read16(cell + field);
    let list = m.read_ref(m.image(table));
    let slot = m.bytes_of(list) + u32::from(which) * CREATURE_SLOT_BYTES;
    m.read_ref(slot)
}

fn cell_field(m: &mut dyn Machine, row: i16, column: i16, field: u32) -> u16 {
    let grid = m.read_ref(m.image(MAP_GRID));
    let offset = (row as u16)
        .wrapping_mul(ROW_STRIDE)
        .wrapping_add((column as u16).wrapping_mul(CELL_BYTES as u16));
    m.read16(m.bytes_of(m.ref_plus(grid, offset)) + field)
}

fn has_property(m: &mut dyn Machine, record: Ref, property: u16) -> bool {
    let raw = record.raw();
    let found = call_at(
        m,
        FIND_PROPERTY,
        &[raw as u16, (raw >> 16) as u16, property],
    );
    found != 0 || m.reg(Reg::Dx) != 0
}

/// The creature bytes the noticing reads: the sense whose half-plus-ten is
/// its hearing radius, the temperament byte the chase ladder switches on, and
/// the far pointer to its quarry. The meanings are inferences from this one
/// function; the offsets are facts.
const CREATURE_SENSE: u32 = 0x28;
const TEMPERAMENT: u32 = 0x2F;
const QUARRY: u32 = 0x10;
/// Bits of the two flag bytes: a sleeper on FLAGS, a quarry no longer there
/// on FLAGS, and on OTHER_FLAGS a creature that never notices anything and a
/// hero whose steps make no sound.
const ASLEEP: u8 = 0x02;
const NO_LONGER_THERE: u8 = 0x80;
const NEVER_NOTICES: u8 = 0x01;
const TREADS_SOFTLY: u8 = 0x10;
/// The record kind that muffles footsteps on a square -- "it cannot hear your
/// feet" is shown when one lies under either party.
const KIND_MUFFLING: u16 = 0x98;
/// The first of set_record_state's three modes: awake and hunting.
const STATE_HUNTING: u16 = 1;
/// The rolls: waking on noise is two of forty and needs the noise within a
/// hundred squares squared; a temperament-two chase is fifteen of twenty.
const WAKE_FACES: u16 = 0x28;
const WAKES_UNDER: i16 = 2;
const CLOSE_ENOUGH_TO_HEAR: i16 = 0x64;
const NEXT_TO: i16 = 9;
const CHASE_FACES: u16 = 0x14;
const CHASES_FROM: i16 = 5;
/// The temperaments, in the order the ladder tests them: four that always
/// hunt, the timid one that hunts only a hero grown past five, the wary one
/// that hunts only a hero still under three, and the fickle one that rolls.
const ALWAYS_HUNTS: [u8; 4] = [7, 8, 4, 5];
const TIMID: u8 = 0;
const PROVOKED_PAST: u8 = 5;
const WARY: u8 = 6;
const EMBOLDENED_UNDER: u8 = 3;
const FICKLE: u8 = 2;
/// What the noticing leans on: the sight walk above, the state setter, the
/// message strings in the data segment, the scratch line they are assembled
/// in, and the string helpers that do it.
const CREATURE_IN_VIEW: u32 = 0x0_5071;
const SET_STATE: u32 = 0x3_3709;
const MESSAGE_BLOCK: u32 = 0x4_0570;
const CANNOT_HEAR_YOUR_FEET: u16 = 0x17F;
const FOOTSTEPS_AWOKE: u16 = 0x198;
const THE_WORD: u16 = 0x1B9;
const SEES_YOU: u16 = 0x1BE;
const SCRATCH_TEXT_BLOCK: u32 = 0x4_F0F0;
const SCRATCH_TEXT: u16 = 6;
const COPY_TO: u32 = 0x1_D058;
const APPEND_TO: u32 = 0x1_D08A;
/// The name builder (MAJIK+0x0F4DF, still emulated) spells out a creature's
/// display name. It switches through jump tables, so it is entered at its
/// true segment split.
const NAME_OF_BLOCK: u32 = 0x0_F480;
const NAME_OF_OFFSET: u16 = 0x5F;
/// The two exits: clear AX and return, or set it to one first -- the yes path
/// is one instruction longer for its jump over the clear.
const NOTICE_NO: u64 = 7;
const NOTICE_YES: u64 = 8;

/// Original: MAJIK+0x04C8B (0C2D:0ABB), entered by far call, from 3 sites.
///
/// A creature reacts to the hero: hearing, waking, spotting, giving chase.
/// Answers one when it locks on and zero otherwise.
///
/// Nothing happens beyond hearing range -- half the sense byte plus ten,
/// squared against the squared distance. Within it, a sleeper close enough
/// may be woken by footsteps, two chances in forty, unless a muffling record
/// lies on the hero's square or the hero treads softly; a creature whose
/// quarry is still there stays hunting; and a sleeper right next to the hero
/// wakes outright on the same conditions, telling the player -- or, when
/// muffled, only "it cannot hear your feet", and only if the hero can see it.
/// A creature still asleep after all that does nothing. Awake, its
/// temperament decides whether it hunts; the hunt needs it to actually see
/// the hero, who becomes its quarry, and a hero looking back is told who has
/// noticed.
pub fn creature_notices_hero_abi(m: &mut dyn Machine) {
    let (cost, noticed) = notice_the_hero(m);
    m.set_cost(cost);
    m.set_reg(Reg::Ax, noticed);
}

/// The body, answering the exact instruction price of the path taken --
/// counted from the listing -- and what goes in AX.
fn notice_the_hero(m: &mut dyn Machine) -> (u64, u16) {
    let creature = m.ref_arg(0);
    let cat = m.bytes_of(creature);
    let hero = m.read_ref(m.image(HERO_POINTER));
    let hat = m.bytes_of(hero);

    // Entry through the first branch.
    let mut cost: u64 = 11;
    if m.read8(cat + OTHER_FLAGS) & NEVER_NOTICES != 0 {
        return (cost + 1 + NOTICE_NO, 0);
    }

    // Hearing range, all of it in the original's sixteen bits: the squares
    // wrap under `mul` and the comparison is signed.
    cost += 33;
    let reach = (i16::from(m.read8(cat + CREATURE_SENSE)) / 2 + 10) as u16;
    let d_row =
        u16::from(m.read8(hat + CREATURE_ROW)).wrapping_sub(u16::from(m.read8(cat + CREATURE_ROW)));
    let d_column = u16::from(m.read8(hat + CREATURE_COLUMN))
        .wrapping_sub(u16::from(m.read8(cat + CREATURE_COLUMN)));
    let squares = d_row
        .wrapping_mul(d_row)
        .wrapping_add(d_column.wrapping_mul(d_column));
    if signed(reach.wrapping_mul(reach)) <= signed(squares) {
        return (cost + 1 + NOTICE_NO, 0);
    }

    // A sleeper may be woken by footsteps: two of forty, close enough, and
    // neither muffled nor crept past.
    cost += 6;
    if signed(call_at(m, ROLL_DIE, &[WAKE_FACES])) >= WAKES_UNDER {
        cost += 1;
    } else {
        cost += 2;
        if signed(squares) > CLOSE_ENOUGH_TO_HEAR {
            cost += 1;
        } else {
            cost += 3;
            if m.read8(cat + FLAGS) & ASLEEP != 0 {
                cost += 33;
                if !footsteps_muffled(m, hat) {
                    cost += 3;
                    if m.read8(hat + OTHER_FLAGS) & TREADS_SOFTLY == 0 {
                        cost += 6;
                        set_creature_state(m, creature, STATE_HUNTING);
                    }
                }
            }
        }
    }

    // A creature whose quarry is still there stays hunting.
    cost += 4;
    let quarry = m.read_ref(cat + QUARRY);
    if quarry.raw() != m.null_ref().raw() {
        cost += 3;
        if m.read8(m.bytes_of(quarry) + FLAGS) & NO_LONGER_THERE == 0 {
            cost += 6;
            set_creature_state(m, creature, STATE_HUNTING);
        }
    }

    // A sleeper right next to the hero wakes outright, on the same terms.
    cost += 2;
    if signed(squares) > NEXT_TO {
        cost += 1;
    } else {
        cost += 3;
        if m.read8(cat + FLAGS) & ASLEEP == 0 {
            cost += 1;
        } else {
            cost += 33;
            let muffled = footsteps_muffled(m, hat) || {
                cost += 33;
                footsteps_muffled(m, cat)
            };
            if muffled {
                // Only a hero who can see the creature is told why it slept
                // through.
                cost += 18;
                let (low, high) = view_between(m, hat, cat);
                if low | high == 0 {
                    return (cost + 1 + NOTICE_NO, 0);
                }
                tell(m, CANNOT_HEAR_YOUR_FEET);
                return (cost + 7 + NOTICE_NO, 0);
            }
            cost += 18;
            let (low, high) = view_between(m, cat, hat);
            if low | high != 0 {
                cost += 3;
                if m.read8(hat + OTHER_FLAGS) & TREADS_SOFTLY == 0 {
                    cost += 12;
                    tell(m, FOOTSTEPS_AWOKE);
                    set_creature_state(m, creature, STATE_HUNTING);
                }
            }
        }
    }

    // Still asleep: nothing more happens. Awake, the temperament ladder.
    cost += 3;
    if m.read8(cat + FLAGS) & ASLEEP != 0 {
        return (cost + 1 + NOTICE_NO, 0);
    }
    let temper = m.read8(cat + TEMPERAMENT);
    if let Some(position) = ALWAYS_HUNTS.iter().position(|t| *t == temper) {
        cost += 2 * (position as u64 + 1);
    } else {
        cost += 10;
        let mut hunts = false;
        if temper == TIMID {
            cost += 3;
            hunts = m.read8(hat + TEMPERAMENT) > PROVOKED_PAST;
        }
        if !hunts {
            cost += 3;
            if temper == WARY {
                cost += 3;
                hunts = m.read8(hat + TEMPERAMENT) < EMBOLDENED_UNDER;
            }
            if !hunts {
                cost += 3;
                if temper == FICKLE {
                    cost += 6;
                    if signed(call_at(m, ROLL_DIE, &[CHASE_FACES])) < CHASES_FROM {
                        return (cost + 1 + NOTICE_NO, 0);
                    }
                } else {
                    cost += 2;
                    return (cost + 1 + NOTICE_NO, 0);
                }
            }
        }
    }

    // The hunt needs the creature to actually see the hero, who becomes its
    // quarry -- stored exactly as the sight walk spelled it.
    cost += 22;
    let (low, high) = view_between(m, cat, hat);
    if low | high == 0 {
        return (cost + 1 + NOTICE_NO, 0);
    }
    cost += 21;
    m.write16(cat + QUARRY, low);
    m.write16(cat + QUARRY + 2, high);

    // A hero looking back is told who has noticed: "the <name> sees you."
    let (back_low, back_high) = view_between(m, hat, cat);
    if back_low | back_high == 0 {
        return (cost + NOTICE_YES, 1);
    }
    cost += 38;
    let line = m.ref_within(SCRATCH_TEXT_BLOCK, SCRATCH_TEXT);
    let the = m.ref_within(MESSAGE_BLOCK, THE_WORD);
    let (l, t) = (line.raw(), the.raw());
    call_at(
        m,
        COPY_TO,
        &[l as u16, (l >> 16) as u16, t as u16, (t >> 16) as u16],
    );
    let name_target = m.ref_within(NAME_OF_BLOCK, NAME_OF_OFFSET);
    let name_low = m.call_with(name_target, &far_words(creature));
    let name_high = m.reg(Reg::Dx);
    call_at(
        m,
        APPEND_TO,
        &[l as u16, (l >> 16) as u16, name_low, name_high],
    );
    let sees = m.ref_within(MESSAGE_BLOCK, SEES_YOU).raw();
    call_at(
        m,
        APPEND_TO,
        &[l as u16, (l >> 16) as u16, sees as u16, (sees >> 16) as u16],
    );
    call_at(m, SHOW_MESSAGE, &[l as u16, (l >> 16) as u16]);
    (cost + NOTICE_YES, 1)
}

/// Whether a muffling record lies on the square of whoever's bytes sit at
/// `at` -- the same cell-to-list walk the sight blockers use.
fn footsteps_muffled(m: &mut dyn Machine, at: u32) -> bool {
    let row = i16::from(m.read8(at + CREATURE_ROW));
    let column = i16::from(m.read8(at + CREATURE_COLUMN));
    let standing = record_at(m, row, column, CELL_BLOCKER, BLOCKER_TABLE);
    has_property(m, standing, KIND_MUFFLING)
}

/// The sight walk between two creatures' squares, from the first's to the
/// second's, answering both halves of what it found.
fn view_between(m: &mut dyn Machine, from: u32, to: u32) -> (u16, u16) {
    let arguments = [
        u16::from(m.read8(from + CREATURE_ROW)),
        u16::from(m.read8(from + CREATURE_COLUMN)),
        u16::from(m.read8(to + CREATURE_ROW)),
        u16::from(m.read8(to + CREATURE_COLUMN)),
    ];
    let low = call_at(m, CREATURE_IN_VIEW, &arguments);
    (low, m.reg(Reg::Dx))
}

/// Put a creature into one of the three states.
fn set_creature_state(m: &mut dyn Machine, creature: Ref, state: u16) {
    let words = far_words(creature);
    call_at(m, SET_STATE, &[words[0], words[1], state]);
}

/// Show one of the fixed messages in the data segment.
fn tell(m: &mut dyn Machine, offset: u16) {
    let text = m.ref_within(MESSAGE_BLOCK, offset).raw();
    call_at(m, SHOW_MESSAGE, &[text as u16, (text >> 16) as u16]);
}

/// Where a thing keeps the square it is standing on, as two bytes.
const THING_ROW: u32 = 0xD;
const THING_COLUMN: u32 = 0xE;
/// How far a random square may fall. Rolled, so counted from one.
const RANDOM_ROWS: u16 = 0x63;
const RANDOM_COLUMNS: u16 = 0x31;
/// The only terrain a thing may be dropped on.
const OPEN_FLOOR: u16 = 2;
/// Rolling a die, and hooking a thing into the square it landed on.
const ROLL_DIE: u32 = 0x0_7A53;
const LINK_INTO_SQUARE: u32 = 0x0_B27C;

/// Original: MAJIK+0x0CD9D (1305:1E4D), entered by far call, from 17 sites.
///
/// Put a thing on the map, on a named square or on a random acceptable one.
///
/// A square is acceptable if it is on the map, its terrain is open floor, and
/// nothing already lying there blocks. Rejection means rolling again rather than
/// searching outward, so a crowded level takes more rolls and a full one would
/// roll for ever -- the original has no bound on this either.
///
/// Naming a square skips every check. A caller that knows where it wants
/// something gets it there whatever is in the way, which is how the level
/// builder places what has to be somewhere particular.
pub fn place_on_map_abi(m: &mut dyn Machine) {
    let thing = m.ref_arg(2);
    if thing.raw() == m.null_ref().raw() {
        return m.set_reg(Reg::Ax, 0);
    }
    let asked_row = m.arg16(0);
    let asked_column = m.arg16(1);

    let (row, column) = if asked_row != 0 && asked_column != 0 {
        (asked_row, asked_column)
    } else {
        loop {
            let row = call_at(m, ROLL_DIE, &[RANDOM_ROWS]);
            let column = call_at(m, ROLL_DIE, &[RANDOM_COLUMNS]);
            if call_at(m, IN_BOUNDS, &[row, column]) == 0 {
                continue;
            }
            if cell_field(m, row as i16, column as i16, CELL_TERRAIN) != OPEN_FLOOR {
                continue;
            }
            // Walk what is lying there; anything that blocks rules the square out.
            let mut blocked = false;
            let mut lying = record_at(m, row as i16, column as i16, CELL_FLOOR, FLOOR_TABLE);
            while lying.raw() != m.null_ref().raw() {
                let held = m.read_ref(m.bytes_of(lying) + BLOCKER_OWNER);
                if has_property(m, held, STOPS_SIGHT) {
                    blocked = true;
                }
                lying = m.read_ref(m.bytes_of(lying));
            }
            if !blocked {
                break (row, column);
            }
        }
    };

    let at = m.bytes_of(thing);
    m.write8(at + THING_ROW, row as u8);
    m.write8(at + THING_COLUMN, column as u8);
    let raw = thing.raw();
    call_at(
        m,
        LINK_INTO_SQUARE,
        &[row, column, raw as u16, (raw >> 16) as u16],
    );
    m.set_reg(Reg::Ax, 0);
}

/// Standing a creature onto a square: allocates its slot in the creature
/// table, writes where it stands, and lets its effects know. Emulated, and
/// entered at its true segment split (1305:0528) as every code reference is.
const STAND_ONTO_SQUARE_BLOCK: u32 = 0x0_AF50;
const STAND_ONTO_SQUARE_OFFSET: u16 = 0x0528;

/// Original: MAJIK+0x0CEC3 (1305:1F73), entered by far call, from 15 sites.
///
/// Put a creature on the map: on the named square when no creature already
/// stands there, otherwise on a random acceptable one.
///
/// The creature-placing sibling of [`place_on_map_abi`], differing where it
/// matters (the two were ported from their own listings): naming a square
/// does *not* skip the occupancy test -- two creatures never share a square,
/// so a taken square falls back to rolling -- and a rolled square must be
/// free of creatures as well as of anything carrying the blocking property.
/// The property is the same one that stops sight: what cannot be seen past
/// cannot be stood on either.
pub fn place_creature_abi(m: &mut dyn Machine) {
    let asked_row = m.arg16(0);
    let asked_column = m.arg16(1);
    let creature = m.ref_arg(2);
    let raw = creature.raw();

    // Exact instruction price, counted from the listing per path: ten to
    // refuse a nought row, twelve a nought column, twenty-six a taken square
    // -- each falling to the rolling loop -- and forty-one for the whole
    // named-square path, call and exit included.
    let mut cost: u64;
    let mut named = None;
    if asked_row == 0 {
        cost = 10;
    } else if asked_column == 0 {
        cost = 12;
    } else if cell_field(m, asked_row as i16, asked_column as i16, CELL_CREATURE) != 0 {
        cost = 26;
    } else {
        cost = 41;
        named = Some((asked_row, asked_column));
    }

    let (row, column) = match named {
        Some(square) => square,
        None => loop {
            // Seventeen instructions roll and bounds-test a square; fifteen
            // more read its terrain, fourteen more its occupant, twenty-three
            // more fetch what lies on it -- each test's failure rolling again.
            cost += 17;
            let row = call_at(m, ROLL_DIE, &[RANDOM_ROWS]);
            let column = call_at(m, ROLL_DIE, &[RANDOM_COLUMNS]);
            if call_at(m, IN_BOUNDS, &[row, column]) == 0 {
                continue;
            }
            cost += 15;
            if cell_field(m, row as i16, column as i16, CELL_TERRAIN) != OPEN_FLOOR {
                continue;
            }
            cost += 14;
            if cell_field(m, row as i16, column as i16, CELL_CREATURE) != 0 {
                continue;
            }
            cost += 23;

            // Walk everything lying there; the walk runs to the end even
            // after a blocker is found, as the original's does. One
            // instruction hops into the loop, each test costs three, each
            // record thirteen, and each blocking one a further one.
            let mut blocked = false;
            let head = record_at(m, row as i16, column as i16, CELL_FLOOR, FLOOR_TABLE);
            if head.raw() != m.null_ref().raw() {
                cost += 1 + 3;
                let mut lying = head;
                while lying.raw() != m.null_ref().raw() {
                    cost += 13 + 3;
                    let held = m.read_ref(m.bytes_of(lying) + BLOCKER_OWNER);
                    if has_property(m, held, STOPS_SIGHT) {
                        blocked = true;
                        cost += 1;
                    }
                    lying = m.read_ref(m.bytes_of(lying));
                }
            }
            // Two instructions judge the walk; a blocked square costs one
            // more to reroll, an accepted one seven to call and seven out.
            cost += 2;
            if blocked {
                cost += 1;
                continue;
            }
            cost += 7 + 7;
            break (row, column);
        },
    };

    let stand = m.ref_within(STAND_ONTO_SQUARE_BLOCK, STAND_ONTO_SQUARE_OFFSET);
    m.call_with(stand, &[row, column, raw as u16, (raw >> 16) as u16]);
    m.set_cost(cost);
    m.set_reg(Reg::Ax, 0);
}

/// The blocker-list table is probed from slot one to here for a free entry,
/// and an attach gives up from one below that -- so its last two slots are
/// unreachable by design.
const LAST_BLOCKER_SLOT: u16 = 0x3E7;
const BLOCKER_SLOTS_FULL: u16 = 0x3E6;
/// A list slot is a far pointer, four bytes.
const LIST_SLOT_BYTES: u32 = 4;
/// A record's back-link sits after its forward one.
const PREVIOUS_LINK: u32 = 4;
/// "noMa", the message reported when the table is full, kept as a far pointer
/// the original pushes as stored -- and the reporter it is handed to, at its
/// true segment split.
const NO_MORE_ATTACH_SLOTS: u32 = 0x4_0A12;
const GIVE_UP_BLOCK: u32 = 0x0_74E0;
const GIVE_UP_OFFSET: u16 = 0x061E;

/// Original: MAJIK+0x0B0EE (1305:019E), entered by far call, from 11 sites.
///
/// Hook a chain of records into a square's blocker list, and mark the square
/// changed.
///
/// A square with no list is given the first free slot in the table, probed
/// from slot one, and the slot points at the chain; a full table is reported
/// and nothing is attached. A square that already has one gets the chain put
/// in front: the slot takes the new chain, the chain is walked to its tail,
/// the tail's forward link takes the old head and the old head's back-link
/// the tail. The walk keeps its cursor in the caller's argument slot, and the
/// old head's back-link is written without a null test -- both exactly as the
/// original has them.
pub fn attach_to_square_abi(m: &mut dyn Machine) {
    let row = m.arg16(0);
    let column = m.arg16(1);
    let attached = m.ref_arg(2);

    // Twenty-three instructions reach the square's slot word and branch on it.
    let mut cost: u64 = 23;
    let grid = m.read_ref(m.image(MAP_GRID));
    let offset = row
        .wrapping_mul(ROW_STRIDE)
        .wrapping_add(column.wrapping_mul(CELL_BYTES as u16));
    let cell = m.bytes_of(m.ref_plus(grid, offset));
    let table = m.bytes_of(m.read_ref(m.image(BLOCKER_TABLE)));

    if m.read16(cell + CELL_BLOCKER) == 0 {
        // Two instructions enter the probe loop, each probe costs eight, each
        // taken slot three more to step past -- two instead to fall out at
        // the last -- and two judge where the probing stopped.
        cost += 2;
        let mut slot = 1u16;
        loop {
            cost += 8;
            if m.read_ref(table + u32::from(slot) * LIST_SLOT_BYTES)
                .is_null()
            {
                break;
            }
            if slot < LAST_BLOCKER_SLOT {
                cost += 3;
                slot += 1;
            } else {
                cost += 2;
                break;
            }
        }
        cost += 2;
        if slot < BLOCKER_SLOTS_FULL {
            // Twenty-nine put the slot on the square and the chain in the
            // slot, the last of them the jump to the shared exit.
            cost += 29;
            m.write16(cell + CELL_BLOCKER, slot);
            m.write_ref(table + u32::from(slot) * LIST_SLOT_BYTES, attached);
        } else {
            // Eight report the full table, jump included.
            cost += 8;
            let message = m.read_ref(m.image(NO_MORE_ATTACH_SLOTS)).raw();
            let report = m.ref_within(GIVE_UP_BLOCK, GIVE_UP_OFFSET);
            m.call_with(report, &[message as u16, (message >> 16) as u16]);
        }
    } else {
        // Forty-seven instructions (the hop across the empty-slot arm and the
        // twice-computed addressing) read the old head and point the slot at
        // the new chain; the walk to the chain's tail costs four a test and
        // four a step, and nine relink tail and old head.
        cost += 47;
        let which = m.read16(cell + CELL_BLOCKER);
        let slot = table + u32::from(which) * LIST_SLOT_BYTES;
        let old_head = m.read_ref(slot);
        m.write_ref(slot, attached);

        let mut tail = attached;
        cost += 4;
        while !m.read_ref(m.bytes_of(tail)).is_null() {
            tail = m.read_ref(m.bytes_of(tail));
            m.write_ref_arg(2, tail);
            cost += 4 + 4;
        }
        cost += 9;
        m.write_ref(m.bytes_of(tail), old_head);
        m.write_ref(m.bytes_of(old_head) + PREVIOUS_LINK, tail);
    }

    // The shared exit: eighteen instructions mark the square changed and
    // return nought.
    cost += 18;
    let terrain = m.read_ref(m.image(TERRAIN_TABLE));
    let changed = row
        .wrapping_mul(TERRAIN_ROW_BYTES)
        .wrapping_add(column.wrapping_mul(SQUARE_BYTES))
        .wrapping_add(1);
    let at = m.bytes_of(m.ref_plus(terrain, changed));
    let flags = m.read8(at);
    m.write8(at, flags | CHANGED_BIT);
    m.set_cost(cost);
    m.set_reg(Reg::Ax, 0);
}

/// The corner of the map the view is showing.
const VIEW_TOP: u32 = 0x4_0684;
const VIEW_LEFT: u32 = 0x4_0686;
/// The terrain the view is filled from: a hundred bytes a row, two to a square,
/// of which only the first is read.
const TERRAIN_TABLE: u32 = 0x4_06AB;
const TERRAIN_ROW_BYTES: u16 = 0x64;
const SQUARE_BYTES: u16 = 2;
/// The buffer the view is built in: forty bytes a row, two to a square.
const VIEW_BUFFER: u32 = 0x4_B006;
const VIEW_ROW_BYTES: u16 = 0x28;
/// How tall the view is, and the last row and column the map has.
const VIEW_ROWS: u16 = 0x18;
const LAST_MAP_ROW: i16 = 0x63;
const LAST_MAP_COLUMN: i16 = 0x31;
/// Shown where the map does not reach.
const OFF_MAP: u16 = 0x20;
/// The style that skips building a view at all.
const VIEW_STYLE: u32 = 0x5_22B1;
const STYLE_WITHOUT_VIEW: u16 = 2;

/// Original: MAJIK+0x129B6 (1A8B:0206), entered by far call, from 3 sites, leaf.
///
/// Fill the view buffer from the map, one column at a time.
///
/// Anywhere the view reaches past the edge of the map gets a space rather than
/// being left alone, so the buffer never shows what was in it last. Only the first
/// byte of each square's pair is read, and it is widened to a word on the way in --
/// the view holds words where the map holds pairs.
///
/// One style skips the whole thing, leaving the buffer as it was, which is why the
/// setting has to be checked before anything is written and not after.
pub fn fill_view_window_abi(m: &mut dyn Machine) {
    if m.read16(m.image(VIEW_STYLE)) == STYLE_WITHOUT_VIEW {
        return m.set_reg(Reg::Ax, 0);
    }
    let columns = m.arg16(0) as i16;
    let terrain = m.read_ref(m.image(TERRAIN_TABLE));

    for column in 0..columns {
        for row in 0..VIEW_ROWS as i16 {
            let on_map_row = m.read16(m.image(VIEW_TOP)) as i16 + row;
            let on_map_column = m.read16(m.image(VIEW_LEFT)) as i16 + column;
            let into = m.image(VIEW_BUFFER)
                + u32::from((row as u16).wrapping_mul(VIEW_ROW_BYTES))
                + u32::from((column as u16).wrapping_mul(SQUARE_BYTES));

            if on_map_row > LAST_MAP_ROW || on_map_column > LAST_MAP_COLUMN {
                m.write16(into, OFF_MAP);
                continue;
            }
            let from = m.bytes_of(terrain)
                + u32::from((on_map_row as u16).wrapping_mul(TERRAIN_ROW_BYTES))
                + u32::from((on_map_column as u16).wrapping_mul(SQUARE_BYTES));
            let square = u16::from(m.read8(from));
            m.write16(into, square);
        }
    }
    m.set_reg(Reg::Ax, 0);
}

/// How large the view is, in squares, and where its corner was the last time it
/// was drawn -- kept so a scroll can redraw only the squares that changed.
const SHOWN_TOP: u32 = 0x4_0699;
const SHOWN_LEFT: u32 = 0x4_069B;
/// The image a square is wiped with before anything is drawn over it.
const WIPE_IMAGE: u32 = 0x4_0680;
/// A square's step on each screen axis, in pixels. Rows run *across* the
/// screen: the row index scales the horizontal step, the column the vertical.
const STEP_ACROSS: u32 = 0x5_22CB;
const STEP_DOWN: u32 = 0x5_22E3;
/// The one-character string a glyph is drawn through -- the same byte the key
/// echo parks its character in.
const GLYPH_BLOCK: u32 = 0x4_0570;
const GLYPH_OFFSET: u16 = 0x60;
/// What the redraw leans on, all reached through the machine.
const WIPE_DRAW: u32 = 0x0_16BC;
const MOVE_PEN: u32 = 0x0_11C6;
const DRAW_ONE_GLYPH: u32 = 0x3_6F9C;
const DRAW_BORDER: u32 = 0x3_719D;

/// Original: MAJIK+0x059E6 (0C2D:1816), entered by far call, from 5 sites.
///
/// Redraw the view for a new corner, touching only the squares that changed.
///
/// The corner the view showed last time is kept in two globals, so each view
/// cell can be compared: the character it would show now against the character
/// it was showing before the scroll. A square that would show the same thing is
/// left alone -- which is what makes scrolling affordable -- unless the caller's
/// flag forces everything, in which case the border is drawn again too.
///
/// A square going blank is wiped but not drawn; one going non-blank is wiped,
/// the pen is moved onto it, and its glyph is drawn as a one-character string.
/// Cells past the map's edge are always wiped.
///
/// The comparison for a *blank* square skips the bounds check the non-blank
/// path makes, so it can read past the table's end; the original does exactly
/// that, and the read is reproduced rather than guarded.
pub fn redraw_moved_view_abi(m: &mut dyn Machine) {
    let top = m.arg16(0) as i16;
    let left = m.arg16(1) as i16;
    let redraw_all = m.arg16(2) != 0;

    let width = m.read16(m.image(VIEW_WIDTH)) as i16;
    let height = m.read16(m.image(VIEW_HEIGHT)) as i16;
    let last_column = (left + width).min(LAST_MAP_COLUMN);
    let last_row = (top + height).min(LAST_MAP_ROW);

    let terrain = m.read_ref(m.image(TERRAIN_TABLE));
    let shown_top = m.read16(m.image(SHOWN_TOP)) as i16;
    let shown_left = m.read16(m.image(SHOWN_LEFT)) as i16;

    for row in 0..height {
        for column in 0..width {
            let now_row = top + row;
            let now_column = left + column;
            let was_row = shown_top + row;
            let was_column = shown_left + column;

            let mut glyph_to_draw = None;
            let wipe = if now_row > last_row || now_column > last_column {
                true
            } else {
                let glyph = terrain_at(m, terrain, now_row, now_column);
                if u16::from(glyph) == OFF_MAP {
                    u16::from(terrain_at(m, terrain, was_row, was_column)) != OFF_MAP
                } else {
                    let unchanged = was_row <= LAST_MAP_ROW
                        && was_column <= LAST_MAP_COLUMN
                        && terrain_at(m, terrain, was_row, was_column) == glyph;
                    if unchanged && !redraw_all {
                        false
                    } else {
                        glyph_to_draw = Some(glyph);
                        true
                    }
                }
            };
            if !wipe {
                continue;
            }

            let x = (row as u16)
                .wrapping_add(1)
                .wrapping_mul(m.read16(m.image(STEP_ACROSS)));
            let y = (column as u16)
                .wrapping_add(1)
                .wrapping_mul(m.read16(m.image(STEP_DOWN)));
            let blank = m.read_ref(m.image(WIPE_IMAGE)).raw();
            call_at(m, WIPE_DRAW, &[x, y, blank as u16, (blank >> 16) as u16, 0]);

            if let Some(glyph) = glyph_to_draw {
                call_at(m, MOVE_PEN, &[x, y]);
                let slot = m.image(GLYPH_BLOCK) + u32::from(GLYPH_OFFSET);
                m.write8(slot, glyph);
                let text = m.ref_within(GLYPH_BLOCK, GLYPH_OFFSET).raw();
                call_at(m, DRAW_ONE_GLYPH, &[0, text as u16, (text >> 16) as u16]);
            }
        }
    }

    let top_now = m.read16(m.image(VIEW_TOP));
    m.write16(m.image(SHOWN_TOP), top_now);
    let left_now = m.read16(m.image(VIEW_LEFT));
    m.write16(m.image(SHOWN_LEFT), left_now);
    if redraw_all {
        call_at(m, DRAW_BORDER, &[]);
    }
    m.set_reg(Reg::Ax, 0);
}

/// One byte of the terrain table, indexed the way the original indexes it --
/// with the offset arithmetic done in sixteen bits, so an index past the table
/// wraps within the segment rather than walking out of it.
fn terrain_at(m: &mut dyn Machine, terrain: Ref, row: i16, column: i16) -> u8 {
    let offset = (row as u16)
        .wrapping_mul(TERRAIN_ROW_BYTES)
        .wrapping_add((column as u16).wrapping_mul(SQUARE_BYTES));
    let at = m.ref_plus(terrain, offset);
    m.read8(m.bytes_of(at))
}

/// The two still-emulated graphics-library choosers the repaint leans on,
/// both in the 0810 block (image base nought) and entered at their true
/// segment splits -- the text-style chooser reads data through CS
/// (`mov ds, cs:[0x1C2]`), which a rebased CS would send elsewhere. The mode
/// chooser checks the asked mode (its refusal note is -10, the library's
/// invalid-mode), resets the text machinery and the size limits to their
/// defaults; the style chooser is the library's own text-style setter,
/// asked here for the default font, direction and size.
const GRAPHICS_BLOCK: u32 = 0x0_0000;
const SET_GRAPH_MODE: u16 = 0x0F28;
const SET_TEXT_STYLE: u16 = 0x17EC;
/// The modes the two repaint functions ask for under the no-view style.
const REPAINT_MODE: u16 = 0;
const WIPE_MODE: u16 = 4;
/// The default text style: font, direction and size all nought.
const DEFAULT_TEXT_STYLE: u16 = 0;
/// The placement the no-view repaint chooses before framing the view.
const PLACEMENT_FIRST: u16 = 0;
const PLACEMENT_SECOND: u16 = 2;
/// The unit rectangle drawn before the view frame, and the frame's own
/// corners, kept by the presentation context.
const UNIT_CORNER: u16 = 1;
const VIEW_FRAME_LEFT: u32 = 0x5_1A68;
const VIEW_FRAME_TOP: u32 = 0x5_1A6A;
const VIEW_FRAME_RIGHT: u32 = 0x5_1A6C;
const VIEW_FRAME_BOTTOM: u32 = 0x5_1A6E;
/// The rest of what the no-view repaint redraws, and whose panel it fills.
const CHOOSE_PLACEMENT: u32 = 0x0_17AB;
const DRAW_RECTANGLE: u32 = 0x0_19B0;
const PANEL_PLACE: u32 = 0x3_8799;
const REFRESH_PANEL_OF: u32 = 0x3_874A;
const SHOWN_HERO: u32 = 0x4_06B3;

/// Original: MAJIK+0x1293A (1A8B:018A), entered by far call, from 3 sites.
///
/// Wipe the first so-many columns of the view -- the band a closing list
/// window covered -- by stamping the blank square image over every row of
/// each. Under the no-view style there are no squares to stamp: the graphics
/// mode is chosen afresh and the window border redrawn instead.
pub fn wipe_view_columns_abi(m: &mut dyn Machine) {
    // Eleven instructions reach the style test; the ledger is declared once
    // at the end, since a nested ported call consumes any earlier price.
    let mut cost: u64 = 11;

    if m.read16(m.image(VIEW_STYLE)) == STYLE_WITHOUT_VIEW {
        cost += 6;
        let target = m.ref_within(GRAPHICS_BLOCK, SET_GRAPH_MODE);
        m.call_with(target, &[WIPE_MODE]);
        call_at(m, DRAW_BORDER, &[]);
    } else {
        // Two instructions enter the column loop; each column admitted costs
        // four to test, two to enter its row loop and one to count, each row
        // two to test and twenty to wipe, the last row test two, and the
        // refusing column test four.
        cost += 2;
        let columns = signed(m.arg16(0));
        for column in 1..=columns.max(0) {
            cost += 4 + 2;
            for row in 0..VIEW_ROWS {
                cost += 2 + 20;
                let x = row
                    .wrapping_add(1)
                    .wrapping_mul(m.read16(m.image(STEP_ACROSS)));
                let y = (column as u16).wrapping_mul(m.read16(m.image(STEP_DOWN)));
                let blank = m.read_ref(m.image(WIPE_IMAGE)).raw();
                call_at(m, WIPE_DRAW, &[x, y, blank as u16, (blank >> 16) as u16, 0]);
            }
            cost += 2 + 1;
        }
        cost += 4;
    }

    // The shared exit.
    cost += 6;
    m.set_cost(cost);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x12A74 (1A8B:02C4), entered by far call, from 3 sites.
///
/// Repaint the whole view from the view buffer, square by square: every
/// square is wiped, and any holding more than a blank has its glyph drawn
/// back in the colour the buffer's high byte keeps -- read arithmetically,
/// as the original's `sar` reads it.
///
/// Under the no-view style the buffer holds nothing: the mode and text
/// placement are chosen afresh, the view is framed (a unit rectangle first,
/// then the frame the presentation context keeps), the panel is placed and
/// the hero's panel refilled, and the view is redrawn in full through the
/// scroll redraw with its force flag up.
pub fn repaint_view_abi(m: &mut dyn Machine) {
    // Eleven instructions reach the style test.
    let mut cost: u64 = 11;

    if m.read16(m.image(VIEW_STYLE)) == STYLE_WITHOUT_VIEW {
        cost += 63;
        let target = m.ref_within(GRAPHICS_BLOCK, SET_GRAPH_MODE);
        m.call_with(target, &[REPAINT_MODE]);
        call_at(m, CHOOSE_PLACEMENT, &[PLACEMENT_FIRST, PLACEMENT_SECOND]);
        call_at(
            m,
            DRAW_RECTANGLE,
            &[UNIT_CORNER, UNIT_CORNER, UNIT_CORNER, UNIT_CORNER],
        );
        let style = m.ref_within(GRAPHICS_BLOCK, SET_TEXT_STYLE);
        m.call_with(
            style,
            &[DEFAULT_TEXT_STYLE, DEFAULT_TEXT_STYLE, DEFAULT_TEXT_STYLE],
        );
        let frame = [
            m.read16(m.image(VIEW_FRAME_LEFT)),
            m.read16(m.image(VIEW_FRAME_RIGHT)),
            m.read16(m.image(VIEW_FRAME_TOP)),
            m.read16(m.image(VIEW_FRAME_BOTTOM)),
        ];
        call_at(m, DRAW_RECTANGLE, &frame);
        let style = m.ref_within(GRAPHICS_BLOCK, SET_TEXT_STYLE);
        m.call_with(
            style,
            &[DEFAULT_TEXT_STYLE, DEFAULT_TEXT_STYLE, DEFAULT_TEXT_STYLE],
        );
        call_at(m, PANEL_PLACE, &[]);
        let hero = m.read_ref(m.image(SHOWN_HERO)).raw();
        call_at(m, REFRESH_PANEL_OF, &[hero as u16, (hero >> 16) as u16]);
        let top = m.read16(m.image(VIEW_TOP));
        let left = m.read16(m.image(VIEW_LEFT));
        call_at(m, REDRAW_VIEW, &[top, left, 1]);
    } else {
        // One more instruction hops here, two enter the column loop; each
        // column costs three to test, two to enter its row loop and one to
        // count; each row three to test, then thirty-five for a blank square
        // or sixty-seven for a drawn one; the last row test two, and the
        // refusing column test two.
        cost += 1 + 2;
        let columns = signed(m.arg16(0));
        for column in 0..columns.max(0) {
            cost += 3 + 2;
            for row in 0..VIEW_ROWS {
                cost += 3;
                let x = row
                    .wrapping_add(1)
                    .wrapping_mul(m.read16(m.image(STEP_ACROSS)));
                let y = (column as u16)
                    .wrapping_add(1)
                    .wrapping_mul(m.read16(m.image(STEP_DOWN)));
                let blank = m.read_ref(m.image(WIPE_IMAGE)).raw();
                call_at(m, WIPE_DRAW, &[x, y, blank as u16, (blank >> 16) as u16, 0]);

                let square = m.image(VIEW_BUFFER)
                    + u32::from(row.wrapping_mul(VIEW_ROW_BYTES))
                    + u32::from((column as u16).wrapping_mul(SQUARE_BYTES));
                let glyph = m.read8(square);
                m.write8(m.image(GLYPH_BLOCK) + u32::from(GLYPH_OFFSET), glyph);
                if u16::from(glyph) == OFF_MAP {
                    cost += 35;
                    continue;
                }
                cost += 67;
                call_at(m, MOVE_PEN, &[x, y]);
                let colour = (signed(m.read16(square)) >> 8) as u16;
                let text = m.ref_within(GLYPH_BLOCK, GLYPH_OFFSET).raw();
                call_at(
                    m,
                    DRAW_ONE_GLYPH,
                    &[colour, text as u16, (text >> 16) as u16],
                );
            }
            cost += 2 + 1;
        }
        cost += 2;
    }

    // The shared exit.
    cost += 6;
    m.set_cost(cost);
    m.set_reg(Reg::Ax, 0);
}

/// A creature's equipment: a far pointer to an array of slot pointers, of
/// which only the first two follow their holder from square to square here.
const HOLDER_SLOTS: u32 = 0x1C;
const SLOT_BYTES: u32 = 4;
/// The tag run through a creature and its held things as it leaves a square
/// -- the counterpart of the 0x3F0 its arrival runs -- and the two runners.
const LEAVING_TAG: u16 = 0x3EE;
const RUN_TAG_HOLDER: u32 = 0x0_74BE;
const RUN_TAG_ITEMS: u32 = 0x0_73F3;
/// What the square redraw leans on beyond the wipe-and-glyph helpers above
/// and the sight check and glyph lookup named further down (`CAN_SEE`,
/// `GLYPH_AT`).
const SQUARE_WITHIN_VIEW: u32 = 0x0_5C03;
/// Zero until the dungeon view is on screen; nothing is redrawn before then.
const MAP_SHOWING: u32 = 0x4_05DC;
/// "lmmx", reported when the square's creature slot does not hold the
/// creature being lifted. The original spells the pointer DS:0x24.
const NOT_THE_OCCUPANT_BLOCK: u32 = 0x4_0AC0;
const NOT_THE_OCCUPANT: u16 = 0x24;

/// Original: MAJIK+0x0BFCB (1305:107B), entered by far call, from 10 sites.
///
/// Take a creature off its square, telling everything that cares and
/// redrawing the square it left.
///
/// The leaving tag runs through the creature and through its first two
/// equipment slots -- each held thing also takes the creature's square as its
/// own, the second only when it is not the same thing as the first. The
/// square's creature slot must hold this creature; anything else is reported
/// ("lmmx") and nothing is changed. Otherwise slot and cell are emptied and
/// the creature's square zeroed -- kept for the hero, whose square the redraw
/// below still needs, and zeroed again after it.
///
/// The redraw happens only once the map is showing, and only if the hero
/// could see the square and it sits within the view: the square's glyph is
/// re-fetched, the square wiped, and the glyph drawn in its colour, exactly
/// as the scroller's redraw does it.
pub fn unplace_creature_abi(m: &mut dyn Machine) {
    let creature = m.ref_arg(0);
    let at = m.bytes_of(creature);
    let raw = creature.raw();
    let row = u16::from(m.read8(at + CREATURE_ROW));
    let column = u16::from(m.read8(at + CREATURE_COLUMN));

    // Forty-two instructions save the square, mark it changed, run the tag
    // through the creature and test its equipment pointer.
    let mut cost: u64 = 42;
    let terrain = m.read_ref(m.image(TERRAIN_TABLE));
    let square = row
        .wrapping_mul(TERRAIN_ROW_BYTES)
        .wrapping_add(column.wrapping_mul(SQUARE_BYTES));
    let marked = m.bytes_of(m.ref_plus(terrain, square)) + 1;
    let held = m.read8(marked);
    m.write8(marked, held | CHANGED_BIT);
    call_at(
        m,
        RUN_TAG_HOLDER,
        &[raw as u16, (raw >> 16) as u16, LEAVING_TAG],
    );

    let slots = m.read_ref(at + HOLDER_SLOTS);
    if slots.raw() == m.null_ref().raw() {
        cost += 1;
    } else {
        // Four instructions test the first slot, eighteen move its item and
        // run the tag through it; five test the second, eight compare it with
        // the first (two more when the segments already match), and the same
        // eighteen when it is a different thing.
        cost += 4;
        let first = m.read_ref(m.bytes_of(slots));
        if first.raw() != m.null_ref().raw() {
            cost += 18;
            let fat = m.bytes_of(first);
            m.write8(fat + THING_ROW, row as u8);
            m.write8(fat + THING_COLUMN, column as u8);
            let f = first.raw();
            call_at(m, RUN_TAG_ITEMS, &[f as u16, (f >> 16) as u16, LEAVING_TAG]);
        }
        cost += 5;
        let second = m.read_ref(m.bytes_of(slots) + SLOT_BYTES);
        if second.raw() != m.null_ref().raw() {
            cost += 8;
            let again = m.read_ref(m.bytes_of(slots)).raw();
            let mut different = true;
            if second.raw() >> 16 == again >> 16 {
                cost += 2;
                different = second.raw() != again;
            }
            if different {
                cost += 18;
                let sat = m.bytes_of(second);
                m.write8(sat + THING_ROW, row as u8);
                m.write8(sat + THING_COLUMN, column as u8);
                let s = second.raw();
                call_at(m, RUN_TAG_ITEMS, &[s as u16, (s >> 16) as u16, LEAVING_TAG]);
            }
        }
    }

    // Thirty-two instructions fetch the square's occupant and compare its
    // segment half, two more its offset; a stranger costs one to hop to the
    // report, six to make it, and six out.
    cost += 32;
    let grid = m.read_ref(m.image(MAP_GRID));
    let offset = row
        .wrapping_mul(ROW_STRIDE)
        .wrapping_add(column.wrapping_mul(CELL_BYTES as u16));
    let cell = m.bytes_of(m.ref_plus(grid, offset));
    let which = m.read16(cell + CELL_CREATURE);
    let table = m.read_ref(m.image(CREATURE_TABLE));
    let slot = m.bytes_of(table) + u32::from(which) * CREATURE_SLOT_BYTES;
    let occupant = m.read_ref(slot).raw();

    let mut stranger = occupant >> 16 != raw >> 16;
    if !stranger {
        cost += 2;
        stranger = occupant as u16 != raw as u16;
    }
    if stranger {
        cost += 1 + 6 + 6;
        let message = m.ref_within(NOT_THE_OCCUPANT_BLOCK, NOT_THE_OCCUPANT).raw();
        let report = m.ref_within(GIVE_UP_BLOCK, GIVE_UP_OFFSET);
        m.call_with(report, &[message as u16, (message >> 16) as u16]);
        m.set_cost(cost);
        return m.set_reg(Reg::Ax, 0);
    }

    // Fifty-five instructions empty the slot, the cell and the creature's own
    // square, and test whether the map is showing yet.
    cost += 55;
    m.write_ref(slot, m.null_ref());
    m.write16(cell + CELL_CREATURE, 0);
    m.write8(at + CREATURE_ROW, 0);
    m.write8(at + CREATURE_COLUMN, 0);

    if m.read16(m.image(MAP_SHOWING)) == 0 {
        cost += 1 + 6;
        m.set_cost(cost);
        return m.set_reg(Reg::Ax, 0);
    }

    // Six instructions fetch the hero and compare segments, two more offsets,
    // five restore the hero's own square for the redraw below.
    cost += 6;
    let hero = m.read_ref(m.image(HERO_POINTER)).raw();
    if hero >> 16 == raw >> 16 {
        cost += 2;
        if hero == raw {
            cost += 5;
            m.write8(at + CREATURE_ROW, row as u8);
            m.write8(at + CREATURE_COLUMN, column as u8);
        }
    }

    // Ten instructions ask whether the hero could see the square (one more to
    // skip when not), seven whether it is within the view, and ninety-four
    // wipe it and draw its glyph again.
    cost += 10;
    let sees = call_at(m, CAN_SEE, &[hero as u16, (hero >> 16) as u16, row, column]);
    if sees == 0 {
        cost += 1;
    } else {
        cost += 7;
        if call_at(m, SQUARE_WITHIN_VIEW, &[row, column]) == 0 {
            cost += 1;
        } else {
            cost += 94;
            let glyph = call_at(m, GLYPH_AT, &[row, column]);
            let shown = m.bytes_of(m.ref_plus(terrain, square));
            m.write8(shown, glyph as u8);

            let x = row
                .wrapping_sub(m.read16(m.image(VIEW_TOP)))
                .wrapping_add(1)
                .wrapping_mul(m.read16(m.image(STEP_ACROSS)));
            let y = column
                .wrapping_sub(m.read16(m.image(VIEW_LEFT)))
                .wrapping_add(1)
                .wrapping_mul(m.read16(m.image(STEP_DOWN)));
            let blank = m.read_ref(m.image(WIPE_IMAGE)).raw();
            call_at(m, WIPE_DRAW, &[x, y, blank as u16, (blank >> 16) as u16, 0]);
            call_at(m, MOVE_PEN, &[x, y]);
            m.write8(m.image(GLYPH_BLOCK) + u32::from(GLYPH_OFFSET), glyph as u8);
            let text = m.ref_within(GLYPH_BLOCK, GLYPH_OFFSET).raw();
            let colour = ((glyph as i16) >> 8) as u16;
            call_at(
                m,
                DRAW_ONE_GLYPH,
                &[colour, text as u16, (text >> 16) as u16],
            );

            let held = m.read8(marked);
            m.write8(marked, held & !CHANGED_BIT);
        }
    }

    // The tail compares the hero once more -- six instructions, two more on
    // matching segments, four to zero the hero's square again -- and six out.
    cost += 6;
    if hero >> 16 == raw >> 16 {
        cost += 2;
        if hero == raw {
            cost += 4;
            m.write8(at + CREATURE_ROW, 0);
            m.write8(at + CREATURE_COLUMN, 0);
        }
    }
    cost += 6;
    m.set_cost(cost);
    m.set_reg(Reg::Ax, 0);
}

/// The extended codes of the eight movement keys, as the keypad sends them.
/// Rows run across the screen, so the left/right keys move along map rows and
/// the up/down keys along map columns; the diagonals belong to both axes.
const KEY_HOME: u16 = 0x147;
const KEY_UP: u16 = 0x148;
const KEY_PGUP: u16 = 0x149;
const KEY_LEFT: u16 = 0x14B;
const KEY_RIGHT: u16 = 0x14D;
const KEY_END: u16 = 0x14F;
const KEY_DOWN: u16 = 0x150;
const KEY_PGDN: u16 = 0x151;
/// How the map measures, as counts rather than last indexes.
const ROWS_ON_MAP: i16 = 0x64;
const COLUMNS_ON_MAP: i16 = 0x32;
/// Centring puts the creature this far from the view's corner.
const CENTRE_ROWS: i16 = 12;
const CENTRE_COLUMNS: i16 = 8;
/// A scroll moves the view three margins at a time.
const SCROLL_STEP: i16 = 3;
/// What the scroller leans on, all already ported and reached through the
/// machine regardless.
const WITHIN_VIEW: u32 = 0x0_5BB1;
const CLAMP_COLUMN: u32 = 0x0_56B0;
const CLAMP_ROW: u32 = 0x0_56DD;
const REDRAW_VIEW: u32 = 0x0_59E6;

/// Original: MAJIK+0x0570A (0C2D:153A), entered by far call, from 12 sites.
///
/// Scroll the view to follow whoever stands on a square, and say whether it
/// moved.
///
/// Off screen entirely, the view is re-centred on the creature and redrawn.
/// On screen, each edge is tried in turn: standing within the margin of an
/// edge *and* having pressed a key that moves toward it slides the view three
/// margins that way, clamped to the map. An edge that ends up where the view
/// already was falls through to try the next, so a diagonal step can scroll
/// either axis -- whichever edge bites first wins, and only one ever scrolls.
///
/// The margins are measured from where the view was on entry, but each edge's
/// slide starts from wherever the previous edges left it -- the original reads
/// the globals fresh each time, and so does this.
pub fn scroll_view_after_step_abi(m: &mut dyn Machine) {
    let row = m.arg16(0) as i16;
    let column = m.arg16(1) as i16;
    let key = m.arg16(2);
    let margin = m.arg16(3) as i16;

    let creature = creature_at(m, row as u16, column as u16);
    let raw = creature.raw();
    let seen = call_at(m, WITHIN_VIEW, &[raw as u16, (raw >> 16) as u16]);

    let scrolled = if seen == 0 {
        let at = m.bytes_of(creature);
        let top = i16::from(m.read8(at + CREATURE_ROW)) - CENTRE_ROWS;
        m.write16(m.image(VIEW_TOP), top as u16);
        let left = i16::from(m.read8(at + CREATURE_COLUMN)) - CENTRE_COLUMNS;
        m.write16(m.image(VIEW_LEFT), left as u16);
        let left = call_at(m, CLAMP_COLUMN, &[left as u16]);
        m.write16(m.image(VIEW_LEFT), left);
        let top = m.read16(m.image(VIEW_TOP));
        let top = call_at(m, CLAMP_ROW, &[top]);
        m.write16(m.image(VIEW_TOP), top);
        true
    } else {
        let width = m.read16(m.image(VIEW_WIDTH)) as i16;
        let height = m.read16(m.image(VIEW_HEIGHT)) as i16;
        let entry_left = m.read16(m.image(VIEW_LEFT)) as i16;
        let entry_top = m.read16(m.image(VIEW_TOP)) as i16;
        let slide = margin.wrapping_mul(SCROLL_STEP);

        let toward_high_column =
            column >= entry_left + width - margin && matches!(key, KEY_DOWN | KEY_END | KEY_PGDN);
        let toward_low_column =
            column <= entry_left + margin && matches!(key, KEY_UP | KEY_HOME | KEY_PGUP);
        let toward_high_row =
            row >= entry_top + height - margin && matches!(key, KEY_PGUP | KEY_RIGHT | KEY_PGDN);
        let toward_low_row =
            row <= entry_top + margin && matches!(key, KEY_LEFT | KEY_HOME | KEY_END);

        'moved: {
            if toward_high_column {
                let left = m.read16(m.image(VIEW_LEFT)) as i16 + width - slide;
                let left = left.min(COLUMNS_ON_MAP - width / 2);
                m.write16(m.image(VIEW_LEFT), left as u16);
                if m.read16(m.image(SHOWN_LEFT)) != left as u16 {
                    break 'moved true;
                }
            }
            if toward_low_column {
                let left = m.read16(m.image(VIEW_LEFT)) as i16 - width + slide;
                m.write16(m.image(VIEW_LEFT), left as u16);
                let left = call_at(m, CLAMP_COLUMN, &[left as u16]);
                m.write16(m.image(VIEW_LEFT), left);
                if m.read16(m.image(SHOWN_LEFT)) != left {
                    break 'moved true;
                }
            }
            if toward_high_row {
                let top = m.read16(m.image(VIEW_TOP)) as i16 + height - slide;
                let top = top.min(ROWS_ON_MAP - height / 2);
                m.write16(m.image(VIEW_TOP), top as u16);
                if m.read16(m.image(SHOWN_TOP)) != top as u16 {
                    break 'moved true;
                }
            }
            if toward_low_row {
                let top = m.read16(m.image(VIEW_TOP)) as i16 - height + slide;
                m.write16(m.image(VIEW_TOP), top as u16);
                let top = call_at(m, CLAMP_ROW, &[top as u16]);
                m.write16(m.image(VIEW_TOP), top);
                if m.read16(m.image(SHOWN_TOP)) != top {
                    break 'moved true;
                }
            }
            false
        }
    };

    if scrolled {
        let top = m.read16(m.image(VIEW_TOP));
        let left = m.read16(m.image(VIEW_LEFT));
        call_at(m, REDRAW_VIEW, &[top, left, 0]);
    }
    m.set_reg(Reg::Ax, u16::from(scrolled));
}

/// Whether a square will take what is being placed.
const SQUARE_TAKES: u32 = 0x0_CABA;
/// Showing a message, and the one shown on giving up: "fnc1", a debug marker
/// the developers left in rather than a sentence for the player.
const SHOW_MESSAGE: u32 = 0x0_77EB;
const GIVING_UP_BLOCK: u32 = 0x4_5D50;
const GIVING_UP_TEXT: u16 = 0x41E2;
/// The search: start close, try a fistful of spots, then widen, up to a cap.
const FIRST_REACH: i16 = 2;
const WIDER_BY: i16 = 2;
const REACH_CAP: i16 = 0x41;
const TRIES_PER_REACH: i16 = 0x20;

/// Original: MAJIK+0x0FB23 (1758:06A3), entered by far call, from 8 sites.
///
/// Move a position onto a square that will take it, searching nearby at
/// random.
///
/// The position is given and answered through pointers. If the square already
/// takes it, nothing moves. Otherwise random spots are tried within a reach
/// that starts small and widens after a fistful of failures; on success the
/// pointers are rewritten to the spot found. Giving up prints the developers'
/// "fnc1" marker and zeroes both coordinates.
///
/// When the reach widens, the spot that just failed is tested once more before
/// a new one is rolled -- that is in the original's loop shape, and it matters
/// because the test is a call whose cost and order the comparison sees.
pub fn settle_onto_free_square_abi(m: &mut dyn Machine) {
    let row_slot = m.ref_arg(0);
    let column_slot = m.ref_arg(2);
    let row0 = m.read16(m.bytes_of(row_slot));
    let column0 = m.read16(m.bytes_of(column_slot));

    if call_at(m, SQUARE_TAKES, &[row0, column0]) != 0 {
        return m.set_reg(Reg::Ax, 1);
    }

    let mut reach = FIRST_REACH;
    let roll_spot = |m: &mut dyn Machine, reach: i16| {
        let faces = (reach * 2 - 1) as u16;
        let rolled = call_at(m, ROLL_DIE, &[faces]) as i16;
        let row = reach - rolled + m.read16(m.bytes_of(row_slot)) as i16;
        let rolled = call_at(m, ROLL_DIE, &[faces]) as i16;
        let column = reach - rolled + m.read16(m.bytes_of(column_slot)) as i16;
        (row, column)
    };

    let (mut row, mut column) = roll_spot(m, reach);
    let mut tried = 0i16;
    loop {
        if call_at(m, SQUARE_TAKES, &[row as u16, column as u16]) != 0 {
            m.write16(m.bytes_of(row_slot), row as u16);
            m.write16(m.bytes_of(column_slot), column as u16);
            return m.set_reg(Reg::Ax, 1);
        }
        if reach >= REACH_CAP {
            let text = m.ref_within(GIVING_UP_BLOCK, GIVING_UP_TEXT).raw();
            call_at(m, SHOW_MESSAGE, &[text as u16, (text >> 16) as u16]);
            m.write16(m.bytes_of(row_slot), 0);
            m.write16(m.bytes_of(column_slot), 0);
            return m.set_reg(Reg::Ax, 0);
        }
        if tried >= TRIES_PER_REACH {
            reach += WIDER_BY;
            tried = 0;
            continue;
        }
        let spot = roll_spot(m, reach);
        row = spot.0;
        column = spot.1;
        tried += 1;
    }
}

/// Clamping a sight-ring coordinate to the map, and visiting one ring square.
/// The visitor is the largest function still emulated; this only drives it,
/// and it enters it at its true segment split because a function that size
/// dispatches through jump tables, which do not survive a rebased CS.
const CLAMP_RING_ROW: u32 = 0x2_0B97;
const CLAMP_RING_COLUMN: u32 = 0x2_0BC4;
const VISITOR_BLOCK: u32 = 0x1_DE80;
const VISITOR_OFFSET: u16 = 0x24D7;
/// The ring sits this far out from the creature.
const RING_REACH: i16 = 12;

/// Original: MAJIK+0x20BF1 (25F8:2D71), entered by far call, from 18 sites.
///
/// Visit every square on the border of the sight box around a creature: the
/// two vertical edges first, top to bottom, then the two horizontal ones, left
/// to right -- corners twice, exactly as the original has them.
///
/// The edges are clamped to the map once, from where the creature stands on
/// entry; but the creature's own position is read afresh before every visit,
/// because the original reads it that way and a visitor is free to move things.
pub fn visit_sight_ring_abi(m: &mut dyn Machine) {
    let creature = m.ref_arg(0);
    let at = m.bytes_of(creature);
    let row = i16::from(m.read8(at + CREATURE_ROW));
    let column = i16::from(m.read8(at + CREATURE_COLUMN));

    let top = call_at(m, CLAMP_RING_ROW, &[(row - RING_REACH) as u16]) as i16;
    let bottom = call_at(m, CLAMP_RING_ROW, &[(row + RING_REACH) as u16]) as i16;
    let left = call_at(m, CLAMP_RING_COLUMN, &[(column - RING_REACH) as u16]) as i16;
    let right = call_at(m, CLAMP_RING_COLUMN, &[(column + RING_REACH) as u16]) as i16;

    let visit = |m: &mut dyn Machine, ring_row: i16, ring_column: i16| {
        let row = u16::from(m.read8(at + CREATURE_ROW));
        let column = u16::from(m.read8(at + CREATURE_COLUMN));
        let target = m.ref_within(VISITOR_BLOCK, VISITOR_OFFSET);
        m.call_with(target, &[row, column, ring_row as u16, ring_column as u16]);
    };
    let mut ring_row = top;
    while ring_row <= bottom {
        visit(m, ring_row, left);
        visit(m, ring_row, right);
        ring_row += 1;
    }
    let mut ring_column = left;
    while ring_column <= right {
        visit(m, top, ring_column);
        visit(m, bottom, ring_column);
        ring_column += 1;
    }
    m.set_reg(Reg::Ax, 0);
}

/// The "seen" bit, in the second byte of a terrain square's pair.
const SEEN_BIT: u8 = 2;

/// Mark one square of the terrain table as seen.
fn mark_seen(m: &mut dyn Machine, terrain: Ref, row: i16, column: i16) {
    let offset = (row as u16)
        .wrapping_mul(TERRAIN_ROW_BYTES)
        .wrapping_add((column as u16).wrapping_mul(SQUARE_BYTES))
        .wrapping_add(1);
    let at = m.bytes_of(m.ref_plus(terrain, offset));
    let flags = m.read8(at);
    m.write8(at, flags | SEEN_BIT);
}

/// Original: MAJIK+0x1F95F (25F8:1ADF), entered by near call, from 2 sites,
/// leaf.
///
/// Walk from a square toward a target, marking every square on the way seen,
/// and stop early at terrain that blocks the view -- the blocking square is
/// marked too, since a wall is seen even though nothing behind it is.
///
/// The walk is the same stepping as the two sight walks: diagonals step both
/// axes, straight lines one, and anything else steps its longer axis and
/// interpolates the other from the cross product. Without the through-walls
/// flag terrain three and eight both stop the walk; with it only eight does.
pub fn mark_line_seen_abi(m: &mut dyn Machine) {
    let mut row = m.arg16(0) as i16;
    let mut column = m.arg16(1) as i16;
    let target_row = m.arg16(2) as i16;
    let target_column = m.arg16(3) as i16;
    let through_walls = m.arg16(4) != 0;

    let terrain = m.read_ref(m.image(TERRAIN_TABLE));
    mark_seen(m, terrain, row, column);

    let across = target_row - row;
    let down = target_column - column;
    let step_row = if across > 0 { 1 } else { -1 };
    let step_column = if down > 0 { 1 } else { -1 };
    let mut shape = 0u16;
    if across.abs() == down.abs() {
        shape = DIAGONAL;
    }
    if down.abs() > across.abs() {
        shape = MOSTLY_VERTICAL;
    }
    if across.abs() > down.abs() {
        shape = MOSTLY_HORIZONTAL;
    }
    if across.abs() == 0 {
        shape = VERTICAL;
    }
    if down.abs() == 0 {
        shape = HORIZONTAL;
    }
    let cross = (across as u16)
        .wrapping_mul(column as u16)
        .wrapping_sub((down as u16).wrapping_mul(row as u16));

    while row != target_row || column != target_column {
        match shape {
            DIAGONAL => {
                row += step_row;
                column += step_column;
            }
            VERTICAL => column += step_column,
            HORIZONTAL => row += step_row,
            MOSTLY_VERTICAL => {
                column += step_column;
                let known = (across as u16).wrapping_mul(column as u16);
                let over = (down as u16).wrapping_mul(0xFFFF) as i16;
                row = divide(cross.wrapping_sub(known) as i16, over);
            }
            MOSTLY_HORIZONTAL => {
                row += step_row;
                let known = (down as u16).wrapping_mul(row as u16);
                column = divide(known.wrapping_add(cross) as i16, across);
            }
            _ => {}
        }
        mark_seen(m, terrain, row, column);
        let kind = cell_field(m, row, column, CELL_TERRAIN);
        let stopped = if through_walls {
            kind == DOORWAY_TERRAIN
        } else {
            kind == OPEN_TERRAIN || kind == DOORWAY_TERRAIN
        };
        if stopped {
            break;
        }
    }
    m.set_reg(Reg::Ax, 0);
}

/// A square's property records: finding one, making one, and hooking it on or
/// off the square. The attach hook is ported ([`attach_to_square_abi`]) and
/// reached through the machine like everything else; the finder, the maker and
/// the detach hook are still emulated, and none has a jump table, so the
/// normalised entry is safe for them.
const FIND_SQUARE_PROPERTY: u32 = 0x0_6818;
const MAKE_PROPERTY_RECORD: u32 = 0x2_1C29;
const ATTACH_TO_SQUARE: u32 = 0x0_B0EE;
const REMOVE_FROM_SQUARE: u32 = 0x0_AF54;
/// The changed bit, beside the seen bit in the square's second byte.
const CHANGED_BIT: u8 = 1;

/// Original: MAJIK+0x21379 (25F8:34F9), entered by far call from the sight
/// visitor.
///
/// Adjust a property on a square's blocker by an amount, and mark the square
/// changed.
///
/// The property record is found on the blocker, or made and attached to the
/// square when it is missing -- made empty, so the adjustment below is what
/// gives it a magnitude. The amount is the product of the caller's two words,
/// added to the record's magnitude; a magnitude brought exactly to zero takes
/// the record off the square again. Off the map, nothing happens at all.
pub fn adjust_square_property_abi(m: &mut dyn Machine) {
    let row = m.arg16(0);
    let column = m.arg16(1);
    let property = m.arg16(2);

    if call_at(m, IN_BOUNDS, &[row, column]) == 0 {
        return m.set_reg(Reg::Ax, 0);
    }

    let blocker = record_at(m, row as i16, column as i16, CELL_BLOCKER, BLOCKER_TABLE);
    let raw = blocker.raw();
    call_at(
        m,
        FIND_SQUARE_PROPERTY,
        &[raw as u16, (raw >> 16) as u16, property],
    );
    let mut record = m.ref_in(Reg::Dx, Reg::Ax);

    if record.raw() == m.null_ref().raw() {
        call_at(m, MAKE_PROPERTY_RECORD, &[property, 0, 0, 0, 0]);
        record = m.ref_in(Reg::Dx, Reg::Ax);
        let fresh = record.raw();
        call_at(
            m,
            ATTACH_TO_SQUARE,
            &[row, column, fresh as u16, (fresh >> 16) as u16],
        );
    }

    if record.raw() != m.null_ref().raw() {
        let amount = m.arg16(3).wrapping_mul(m.arg16(4));
        let at = m.bytes_of(record) + 0x12;
        let magnitude = m.read16(at).wrapping_add(amount);
        m.write16(at, magnitude);
        if magnitude == 0 {
            let gone = record.raw();
            call_at(
                m,
                REMOVE_FROM_SQUARE,
                &[row, column, gone as u16, (gone >> 16) as u16],
            );
        }
    }

    let terrain = m.read_ref(m.image(TERRAIN_TABLE));
    let offset = row
        .wrapping_mul(TERRAIN_ROW_BYTES)
        .wrapping_add(column.wrapping_mul(SQUARE_BYTES))
        .wrapping_add(1);
    let at = m.bytes_of(m.ref_plus(terrain, offset));
    let flags = m.read8(at);
    m.write8(at, flags | CHANGED_BIT);
    m.set_reg(Reg::Ax, 0);
}

/// The master variant table the ring effects index by a record's kind word,
/// thirty-three bytes an entry: the glyph it shows, and three handler indexes
/// -- one run when a creature stands on the square, one when something lies
/// there, one always.
const RING_VARIANTS: u32 = 0x4_CA50;
const RING_VARIANT_BYTES: u16 = 0x21;
const RING_GLYPH: u32 = 4;
const RING_ON_CREATURE: u32 = 0x11;
const RING_ON_LYING: u32 = 0xF;
const RING_ALWAYS: u32 = 0x13;
/// The handler table the indexes select from -- the same one total_effects
/// dispatches through.
const RING_HANDLERS: u32 = 0x4_E121;
/// What a ring glyph is drawn in, and who has to see the square first.
const RING_COLOUR: u32 = 0x5_22D9;
const HERO_POINTER: u32 = 0x4_06B3;
const CAN_SEE: u32 = 0x0_52F8;

/// Original: MAJIK+0x20071 (25F8:21F1), entered from the sight visitor, from
/// 4 sites.
///
/// Apply a ring effect to one square: draw its glyph if the hero can see the
/// square, remember the glyph as the square's character, then run the
/// variant's handlers -- creature-touched, thing-touched, and always -- each
/// overwriting the answer of the one before.
///
/// A square not marked seen gets nothing, and the seen bit is cleared on the
/// way out either way. The answer returned when no handler ran is the
/// *uninitialised local* of the original -- whatever sits at that stack slot --
/// and the port reads the same slot rather than inventing a value, because the
/// comparison sees AX.
pub fn apply_ring_effect_abi(m: &mut dyn Machine) {
    let row = m.arg16(0);
    let column = m.arg16(1);
    let record = m.ref_arg(2);

    // The original's [bp-2], two bytes below its saved BP.
    let slot = m.ref_plus(m.argument_address(0), 0xFFF8);
    let slot = m.bytes_of(slot);
    let mut answer = m.read16(slot);

    let kind = m.read16(m.bytes_of(record) + 8) & 0x7FFF;
    let variant = m.image(RING_VARIANTS) + u32::from(kind.wrapping_mul(RING_VARIANT_BYTES));
    let glyph = m.read8(variant + RING_GLYPH);

    let terrain = m.read_ref(m.image(TERRAIN_TABLE));
    let flags_offset = row
        .wrapping_mul(TERRAIN_ROW_BYTES)
        .wrapping_add(column.wrapping_mul(SQUARE_BYTES))
        .wrapping_add(1);
    let flags_at = m.bytes_of(m.ref_plus(terrain, flags_offset));
    if m.read8(flags_at) & SEEN_BIT == 0 {
        return m.set_reg(Reg::Ax, answer);
    }

    let hero = m.read_ref(m.image(HERO_POINTER)).raw();
    if glyph != 0
        && call_at(m, WITHIN_VIEW, &[row, column]) != 0
        && call_at(m, CAN_SEE, &[hero as u16, (hero >> 16) as u16, row, column]) != 0
    {
        let x = row
            .wrapping_sub(m.read16(m.image(VIEW_TOP)))
            .wrapping_add(1)
            .wrapping_mul(m.read16(m.image(STEP_ACROSS)));
        let y = column
            .wrapping_sub(m.read16(m.image(VIEW_LEFT)))
            .wrapping_add(1)
            .wrapping_mul(m.read16(m.image(STEP_DOWN)));
        call_at(m, MOVE_PEN, &[x, y]);

        m.write8(m.image(GLYPH_BLOCK) + u32::from(GLYPH_OFFSET), glyph);
        let text = m.ref_within(GLYPH_BLOCK, GLYPH_OFFSET).raw();
        let colour = m.read16(m.image(RING_COLOUR));
        call_at(
            m,
            DRAW_ONE_GLYPH,
            &[colour, text as u16, (text >> 16) as u16],
        );

        let char_at = m.bytes_of(m.ref_plus(terrain, flags_offset.wrapping_sub(1)));
        m.write8(char_at, glyph);
        let flags = m.read8(flags_at);
        m.write8(flags_at, flags | CHANGED_BIT);
    }

    let rec = record.raw();
    let dispatch = |m: &mut dyn Machine, index: u16, first: u32, second: u32| {
        let target = m.read_ref(m.image(RING_HANDLERS) + u32::from(index) * 4);
        m.call_with(
            target,
            &[
                first as u16,
                (first >> 16) as u32 as u16,
                second as u16,
                (second >> 16) as u32 as u16,
            ],
        )
    };

    let on_creature = m.read16(variant + RING_ON_CREATURE);
    if on_creature != 0 {
        let creature = creature_at(m, row, column);
        if creature.raw() != m.null_ref().raw() {
            answer = dispatch(m, on_creature, creature.raw(), rec);
        }
    }
    let on_lying = m.read16(variant + RING_ON_LYING);
    if on_lying != 0 {
        let lying = record_at(m, row as i16, column as i16, CELL_FLOOR, FLOOR_TABLE);
        if lying.raw() != m.null_ref().raw() {
            answer = dispatch(m, on_lying, lying.raw(), rec);
        }
    }
    let always = m.read16(variant + RING_ALWAYS);
    if always != 0 {
        let target = m.read_ref(m.image(RING_HANDLERS) + u32::from(always) * 4);
        answer = m.call_with(target, &[rec as u16, (rec >> 16) as u16, row, column]);
    }

    let flags = m.read8(flags_at);
    m.write8(flags_at, flags & !SEEN_BIT);
    m.set_reg(Reg::Ax, answer);
}

/// The wall glyph, which is remembered rather than erased, and the pieces the
/// square pass leans on.
const WALL_CHAR: u8 = 0xDB;
const BLANK_CHAR: u8 = 0x20;
const GLYPH_AT: u32 = 0x0_DEFF;
const DRAW_AT: u32 = 0x3_70A5;
const NOTICING: u32 = 0x2_3760;
const HERO_STEALTH: u32 = 0x3_4F95;
const SIGHT_BLOCKED_AT: u32 = 0x0_CC06;

/// One square of the sight walk: keep what is remembered about it in step with
/// what the hero can currently tell.
///
/// A square the hero fails to notice ("hidden") keeps a remembered character:
/// missing one, it is fetched, drawn in colour zero and remembered; matching,
/// only the changed bit clears; out of view, remembered without drawing; a
/// blank fetch just wipes the pixels and leaves the changed bit for later. A
/// square the hero *does* notice is un-remembered instead -- wiped and blanked
/// unless it is the wall character, which stays -- and out of view it keeps its
/// changed bit so the scroll can deal with it. An unchanged noticed square
/// with a stale character is blanked too. Answers whether the square is now
/// dealt with.
fn keep_square_current(m: &mut dyn Machine, row: u16, column: u16, hidden: bool) -> bool {
    let terrain = m.read_ref(m.image(TERRAIN_TABLE));
    let pair = row
        .wrapping_mul(TERRAIN_ROW_BYTES)
        .wrapping_add(column.wrapping_mul(SQUARE_BYTES));
    let char_at = m.bytes_of(m.ref_plus(terrain, pair));
    let flags_at = m.bytes_of(m.ref_plus(terrain, pair.wrapping_add(1)));

    let x = row
        .wrapping_sub(m.read16(m.image(VIEW_TOP)))
        .wrapping_add(1)
        .wrapping_mul(m.read16(m.image(STEP_ACROSS)));
    let y = column
        .wrapping_sub(m.read16(m.image(VIEW_LEFT)))
        .wrapping_add(1)
        .wrapping_mul(m.read16(m.image(STEP_DOWN)));
    let wipe = |m: &mut dyn Machine| {
        let image = m.read_ref(m.image(WIPE_IMAGE)).raw();
        call_at(m, WIPE_DRAW, &[x, y, image as u16, (image >> 16) as u16, 0]);
    };

    let known = m.read8(char_at);
    if hidden && known == BLANK_CHAR {
        let flags = m.read8(flags_at);
        m.write8(flags_at, flags | CHANGED_BIT);
    }

    let mut handled = hidden;
    if m.read8(flags_at) & CHANGED_BIT != 0 {
        if hidden {
            let glyph = call_at(m, GLYPH_AT, &[row, column]) as u8;
            if call_at(m, WITHIN_VIEW, &[row, column]) == 0 {
                m.write8(char_at, glyph);
                let flags = m.read8(flags_at);
                m.write8(flags_at, flags & !CHANGED_BIT);
            } else if glyph == BLANK_CHAR {
                wipe(m);
            } else {
                // Parked before the comparison: the original writes the byte
                // even when nothing gets drawn, and the journal sees it.
                m.write8(m.image(GLYPH_BLOCK) + u32::from(GLYPH_OFFSET), glyph);
                if known != glyph {
                    wipe(m);
                    let text = m.ref_within(GLYPH_BLOCK, GLYPH_OFFSET).raw();
                    call_at(m, DRAW_AT, &[0, x, y, text as u16, (text >> 16) as u16]);
                    m.write8(char_at, glyph);
                }
                let flags = m.read8(flags_at);
                m.write8(flags_at, flags & !CHANGED_BIT);
            }
        } else {
            if call_at(m, WITHIN_VIEW, &[row, column]) != 0 {
                if m.read8(char_at) != WALL_CHAR {
                    wipe(m);
                }
                let flags = m.read8(flags_at);
                m.write8(flags_at, flags & !CHANGED_BIT);
            }
            if m.read8(char_at) != WALL_CHAR {
                m.write8(char_at, BLANK_CHAR);
            }
            handled = true;
        }
    }

    if !handled {
        let stale = m.read8(char_at);
        if stale != BLANK_CHAR && stale != WALL_CHAR && call_at(m, WITHIN_VIEW, &[row, column]) != 0
        {
            m.write8(char_at, BLANK_CHAR);
            wipe(m);
        }
    }
    handled
}

/// Original: MAJIK+0x20357 (25F8:24D7), entered by far call from the ring
/// sweep, 576 times a session.
///
/// Walk from the hero to a ring square, keeping every square on the way
/// current: rolled against the hero's perception square by square, redrawn or
/// un-remembered accordingly, and stopped where something blocks sight --
/// unless the hero sees through walls.
pub fn keep_sight_line_current_abi(m: &mut dyn Machine) {
    let mut row = m.arg16(0) as i16;
    let mut column = m.arg16(1) as i16;
    let ring_row = m.arg16(2) as i16;
    let ring_column = m.arg16(3) as i16;

    let hero = m.read_ref(m.image(HERO_POINTER));
    let at = m.bytes_of(hero);
    let through_walls = m.read8(at + FLAGS) & SEES_THROUGH_WALLS != 0;
    let blind = m.read8(at + OTHER_FLAGS) & CANNOT_SEE != 0;
    let raw = hero.raw();
    let to_notice =
        100i16.wrapping_sub(call_at(m, HERO_STEALTH, &[raw as u16, (raw >> 16) as u16]) as i16);

    let roll_hidden = |m: &mut dyn Machine, row: i16, column: i16| {
        let rolled = call_at(m, NOTICING, &[row as u16, column as u16]) as i16;
        rolled > to_notice && !blind
    };

    let hidden = roll_hidden(m, row, column);
    keep_square_current(m, row as u16, column as u16, hidden);

    let across = ring_row - row;
    let down = ring_column - column;
    let step_row = if across > 0 { 1 } else { -1 };
    let step_column = if down > 0 { 1 } else { -1 };
    let mut shape = 0u16;
    if across.abs() == down.abs() {
        shape = DIAGONAL;
    }
    if down.abs() > across.abs() {
        shape = MOSTLY_VERTICAL;
    }
    if across.abs() > down.abs() {
        shape = MOSTLY_HORIZONTAL;
    }
    if across.abs() == 0 {
        shape = VERTICAL;
    }
    if down.abs() == 0 {
        shape = HORIZONTAL;
    }
    let cross = (across as u16)
        .wrapping_mul(column as u16)
        .wrapping_sub((down as u16).wrapping_mul(row as u16));

    while row != ring_row || column != ring_column {
        match shape {
            DIAGONAL => {
                row += step_row;
                column += step_column;
            }
            VERTICAL => column += step_column,
            HORIZONTAL => row += step_row,
            MOSTLY_VERTICAL => {
                column += step_column;
                let over = (down as u16).wrapping_mul(0xFFFF) as i16;
                let axis = (across as u16).wrapping_mul(column as u16);
                row = divide(cross.wrapping_sub(axis) as i16, over);
            }
            MOSTLY_HORIZONTAL => {
                row += step_row;
                let axis = (down as u16).wrapping_mul(row as u16);
                column = divide(axis.wrapping_add(cross) as i16, across);
            }
            _ => {}
        }
        let hidden = roll_hidden(m, row, column);
        keep_square_current(m, row as u16, column as u16, hidden);

        if !through_walls && call_at(m, SIGHT_BLOCKED_AT, &[row as u16, column as u16]) == 0 {
            break;
        }
    }
    m.set_reg(Reg::Ax, 0);
}

/// Where `main`'s code block begins in the image. Its segment 0C2D is the
/// paragraph at MAJIK+0x041D0, and every 0C2D:offset below is spelled from it.
const MAIN_BLOCK: u32 = 0x0_41D0;
/// Where the port hands `main` back to the machine: 0C2D:026B = MAJIK+0x0443B,
/// the first instruction after the furnishing.
const MAIN_RESUME: u16 = 0x026B;
/// The out-of-memory handler `main` names when an allocation answers null:
/// 0C2D:0546 = MAJIK+0x04716. It announces the failure and exits the program;
/// it does not return.
const OUT_OF_MEMORY: u16 = 0x0546;
/// The runtime's allocator, 4449:022D = MAJIK+0x3C5BD: takes a byte count as a
/// long, answers a far pointer in DX:AX, null when the heap is spent.
const ALLOCATOR_BLOCK: u32 = 0x3_C390;
const ALLOCATOR: u16 = 0x022D;
/// `clear_bytes`, 1511:05C1 = MAJIK+0x0D5D1 -- ported, and reached the same
/// way whether it is or not.
const CLEAR_BYTES_BLOCK: u32 = 0x0_D010;
const CLEAR_BYTES: u16 = 0x05C1;

/// What `main` allocates, sized as it pushes them at MAJIK+0x041E3, 0x0428C,
/// 0x042ED, 0x04343 and 0x04398: the grid (a hundred rows of fifty eight-byte
/// entries), the character screen (a hundred rows of fifty two-byte cells),
/// and the three record-list tables, four bytes -- one far pointer -- to a
/// list head.
const GRID_BYTES: u16 = 0x9C40;
const SCREEN_BYTES: u16 = 0x2710;
const FLOOR_LIST_SLOTS: u16 = 0x12C;
const CREATURE_LIST_SLOTS: u16 = 0x41;
const BLOCKER_LIST_SLOTS: u16 = 0x3E8;
const FAR_POINTER_BYTES: u16 = 4;
/// The per-kind name slots at 48BE:423A = MAJIK+0x44D1A, indexed by the kind a
/// record carries at +0x12 (MAJIK+0x0F50C copies names in through them). Kinds
/// nine through thirty-nine each get a forty-byte block, allocated untested --
/// the original does not null-check these.
const KIND_NAME_SLOTS: u32 = 0x4_4D1A;
const NAME_BYTES: u16 = 0x28;
const FIRST_NAMED_KIND: u16 = 9;
const KINDS: u16 = 0x28;
/// The furnishing assigns the screen's attribute byte to nought, where
/// [`blank_screen_abi`] *or*s [`ATTRIBUTE_CLEARED`] in. Two near-identical
/// loops, one load-bearing difference; do not consolidate them.
const NO_ATTRIBUTES: u8 = 0;
/// A far return address is two words.
const RETURN_ADDRESS_BYTES: u32 = 4;

/// The exact instruction price of each stretch of the replaced region, counted
/// from the listing: each allocation's argument push, call, store and null
/// test; each clearing loop's entry, checks and body times its fixed trip
/// count; and the name-slot loop whole. They sum to 358,842, which is also
/// what the emulated run measures from MAJIK+0x041E1 to MAJIK+0x0443B.
const GRID_ALLOC_COST: u64 = 11;
const GRID_CLEAR_COST: u64 = 235_804;
const SCREEN_ALLOC_COST: u64 = 11;
const SCREEN_CLEAR_COST: u64 = 105_704;
const LIST_ALLOC_COST: u64 = 16;
const FLOOR_CLEAR_COST: u64 = 3_604;
const CREATURE_CLEAR_COST: u64 = 784;
const BLOCKER_CLEAR_COST: u64 = 12_004;
const NAME_SLOTS_COST: u64 = 872;
/// The one extra instruction a failing allocation executes: the far call into
/// the handler that never comes back.
const OUT_OF_MEMORY_CALL_COST: u64 = 1;

/// One allocation, the way the original makes them: the byte count passed as a
/// long whose high word is nought, and the answer stored home before anything
/// tests it -- a failing allocation still writes its null.
fn allocate_table(m: &mut dyn Machine, bytes: u16, home: u32) -> Ref {
    const NO_HIGH_WORD: u16 = 0;
    m.call_with(
        m.ref_within(ALLOCATOR_BLOCK, ALLOCATOR),
        &[bytes, NO_HIGH_WORD],
    );
    let table = m.ref_in(Reg::Dx, Reg::Ax);
    m.write_ref(home, table);
    table
}

/// A first-five allocation came back null: charge the path walked so far plus
/// the call, and enter the handler, which exits the program. Nothing after
/// this is reachable, so the caller returns without touching anything else.
fn out_of_memory(m: &mut dyn Machine, cost_so_far: u64) {
    m.set_cost(cost_so_far + OUT_OF_MEMORY_CALL_COST);
    m.call_with(m.ref_within(MAIN_BLOCK, OUT_OF_MEMORY), &[]);
}

/// Original: MAJIK+0x041E1 (0C2D:0011), the furnishing that opens `main`
/// (entry MAJIK+0x041D3, 0C2D:0003), reached once per session by fall-through
/// from `main`'s own prologue.
///
/// `main` furnishes every world table -- the map grid, the character screen,
/// the three record-list tables, the per-kind name slots -- then seeds the
/// generator from the clock, opens the first level, and turns forever: an
/// unconditional jump closes its turn loop, and the only way out of the
/// program is `exit` inside a callee. A port cannot stand in for a function
/// that never returns -- the turn processors block for keystrokes, which
/// `call_with` cannot survive -- so this port replaces only the furnishing,
/// which is where the weight sits (358,842 instructions, in fixed-count
/// clearing loops), and hands the rest of `main` back to the machine.
///
/// Two placements are deliberate:
///
/// - The hook sits *after* the prologue, not at `main`'s entry. A port cannot
///   load a data segment, and everything from the furnishing on needs the
///   game's own addressable; letting the eight prologue instructions run
///   emulated is what makes it so (the runtime startup enters `main` with the
///   startup data segment still loaded -- measured, 47F3 against the game's
///   4867).
/// - Instead of returning to a caller, the port writes the resume address
///   over the two words at the top of the stack and lets the ordinary return
///   pop them. Those words held the prologue's saved DS and DI, which only
///   the epilogue would ever pop again -- and the epilogue sits after the
///   turn loop's unconditional jump, unreachable. The table entry's `pops` of
///   minus four then puts the stack pointer back exactly where the original's
///   body runs, so every frame the game builds for the rest of the session
///   sits at the original's own addresses.
///
/// The resumed code inherits the machine as the original leaves it at
/// MAJIK+0x0443B: BP, DS and SS untouched since the prologue; SI and DI on
/// the bounds the furnishing counted to; the flags on the last comparison's
/// result (the kind counter reached its bound: zero set, carry clear); AX
/// nought from the final `clear_bytes`. The rest is scratch by convention,
/// and the resumed code writes each register before reading it.
pub fn furnish_world_tables_abi(m: &mut dyn Machine) {
    // Hand-back first, so it cannot be forgotten along any path: the ordinary
    // return will pop whatever these two words hold as the return address.
    let stack_top = m.bytes_of(m.argument_address(0)) - RETURN_ADDRESS_BYTES;
    m.write_ref(stack_top, m.ref_within(MAIN_BLOCK, MAIN_RESUME));

    let mut cost = 0u64;

    // The map grid, every entry's four fields written to nought, creature
    // word first as the original orders it. Offsets are the original's own
    // sixteen-bit row multiply and entry shift.
    cost += GRID_ALLOC_COST;
    let grid_home = m.image(GRID_POINTER);
    let grid = allocate_table(m, GRID_BYTES, grid_home);
    if grid.is_null() {
        out_of_memory(m, cost);
        return;
    }
    for row in 0..GRID_ROWS {
        for column in 0..GRID_COLUMNS {
            let entry = m.bytes_of(
                m.ref_plus(
                    grid,
                    row.wrapping_mul(ROW_STRIDE)
                        .wrapping_add(column.wrapping_mul(ENTRY_STRIDE as u16)),
                ),
            );
            m.write16(entry + CELL_CREATURE, 0);
            m.write16(entry + CELL_FLOOR, 0);
            m.write16(entry + CELL_BLOCKER, 0);
            m.write16(entry + CELL_TERRAIN, 0);
        }
    }
    cost += GRID_CLEAR_COST;

    // The character screen, blanked to spaces with *no* attributes -- see
    // [`NO_ATTRIBUTES`] before reaching for [`blank_screen_abi`].
    cost += SCREEN_ALLOC_COST;
    let screen_home = m.image(SCREEN_POINTER);
    let screen = allocate_table(m, SCREEN_BYTES, screen_home);
    if screen.is_null() {
        out_of_memory(m, cost);
        return;
    }
    for row in 0..SCREEN_ROWS {
        for column in 0..SCREEN_COLUMNS {
            let cell = m.bytes_of(
                m.ref_plus(
                    screen,
                    row.wrapping_mul(SCREEN_ROW_STRIDE)
                        .wrapping_add(column.wrapping_mul(SCREEN_CELL_STRIDE)),
                ),
            );
            m.write8(cell, BLANK);
            m.write8(cell + 1, NO_ATTRIBUTES);
        }
    }
    cost += SCREEN_CLEAR_COST;

    // The three record-list tables, every head nulled.
    for (slots, home, clear_cost) in [
        (FLOOR_LIST_SLOTS, FLOOR_TABLE, FLOOR_CLEAR_COST),
        (CREATURE_LIST_SLOTS, CREATURE_TABLE, CREATURE_CLEAR_COST),
        (BLOCKER_LIST_SLOTS, BLOCKER_TABLE, BLOCKER_CLEAR_COST),
    ] {
        cost += LIST_ALLOC_COST;
        let table_home = m.image(home);
        let table = allocate_table(m, slots * FAR_POINTER_BYTES, table_home);
        if table.is_null() {
            out_of_memory(m, cost);
            return;
        }
        for slot in 0..slots {
            let head = m.bytes_of(m.ref_plus(table, slot.wrapping_mul(FAR_POINTER_BYTES)));
            m.write_ref(head, m.null_ref());
        }
        cost += clear_cost;
    }

    // The name slots: a forty-byte block per nameable kind, kept in the
    // per-kind table and cleared through `clear_bytes`, which is handed the
    // pointer exactly as stored -- pushed back off the slot, offset word then
    // segment word, the way the original re-reads what it just wrote.
    for kind in FIRST_NAMED_KIND..KINDS {
        let slot = m.image(KIND_NAME_SLOTS) + u32::from(kind) * u32::from(FAR_POINTER_BYTES);
        allocate_table(m, NAME_BYTES, slot);
        let offset = m.read16(slot);
        let segment = m.read16(slot + 2);
        m.call_with(
            m.ref_within(CLEAR_BYTES_BLOCK, CLEAR_BYTES),
            &[offset, segment, NAME_BYTES],
        );
    }
    cost += NAME_SLOTS_COST;

    // What the original's loops leave in the callee-saved registers and the
    // flags at the resume point, measured against the emulated run: the kind
    // counter's bound in SI, the column bound the screen clear ended on in
    // DI, and the final comparison's equality in the flags.
    m.set_reg(Reg::Si, KINDS);
    m.set_reg(Reg::Di, SCREEN_COLUMNS);
    m.set_flag(Flag::Zero, true);
    m.set_flag(Flag::Carry, false);

    m.set_cost(cost);
}
