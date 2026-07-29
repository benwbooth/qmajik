//! The dungeon map.

use crate::machine::{signed, Machine, Reg};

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
pub fn position_in_bounds(x: i16, y: i16) -> bool {
    (1..=MAP_WIDTH).contains(&x) && (1..=MAP_HEIGHT).contains(&y)
}

/// The original is entered by far call with both coordinates on the stack.
pub fn position_in_bounds_abi(m: &mut dyn Machine) {
    let inside = position_in_bounds(signed(m.arg16(0)), signed(m.arg16(1)));
    m.set_reg(Reg::Ax, u16::from(inside));
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn corners_are_inside_and_the_edges_just_outside_are_not() {
        assert!(position_in_bounds(1, 1));
        assert!(position_in_bounds(98, 48));
        assert!(!position_in_bounds(0, 1));
        assert!(!position_in_bounds(1, 0));
        assert!(!position_in_bounds(99, 48));
        assert!(!position_in_bounds(98, 49));
    }

    #[test]
    fn negatives_are_outside_rather_than_wrapping() {
        // The original's comparisons are signed, so this is not the same as
        // treating the coordinate as unsigned and finding it enormous.
        assert!(!position_in_bounds(-1, 5));
        assert!(!position_in_bounds(5, -1));
    }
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

/// Directions, numbered as on a keypad.
const DIAGONALS: [u16; 4] = [1, 3, 7, 9];
const VERTICALS: [u16; 2] = [2, 8];
const HORIZONTALS: [u16; 2] = [4, 6];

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

    let mut probes: Vec<(u16, u16)> = Vec::new();
    if DIAGONALS.contains(&direction) {
        probes.extend(across_rows);
        probes.extend(across_columns);
    } else if VERTICALS.contains(&direction) {
        probes.extend(across_rows);
    } else if HORIZONTALS.contains(&direction) {
        probes.extend(across_columns);
    }
    // Any other direction probes nothing and is answered no, which is what the
    // original's chain of failed comparisons amounts to.

    let found = probes
        .into_iter()
        .any(|(r, c)| matches!(kind_at(m, r, c), Some(kind) if kind == wanted || kind == KIND_ALWAYS_MATCHES));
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
pub fn within_view(row: i16, column: i16, view: ViewWindow) -> bool {
    (view.row..view.row.wrapping_add(view.height)).contains(&row)
        && (view.column..view.column.wrapping_add(view.width)).contains(&column)
}

/// Where the view sits and how big it is.
#[derive(Clone, Copy, Debug)]
pub struct ViewWindow {
    pub row: i16,
    pub column: i16,
    pub height: i16,
    pub width: i16,
}

/// Read the view window out of the game's own state.
fn view_window(m: &dyn Machine) -> ViewWindow {
    ViewWindow {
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
    let inside = within_view(
        i16::from(m.read8(at + RECORD_ROW)),
        i16::from(m.read8(at + RECORD_COLUMN)),
        view_window(m),
    );
    m.set_reg(Reg::Ax, u16::from(inside));
}

pub fn within_view_abi(m: &mut dyn Machine) {
    let view = view_window(m);
    let inside = within_view(signed(m.arg16(0)), signed(m.arg16(1)), view);
    m.set_reg(Reg::Ax, u16::from(inside));
}

#[cfg(test)]
mod view_tests {
    use super::*;

    const VIEW: ViewWindow = ViewWindow {
        row: 10,
        column: 20,
        height: 5,
        width: 8,
    };

    #[test]
    fn the_far_edge_is_outside() {
        assert!(within_view(10, 20, VIEW));
        assert!(within_view(14, 27, VIEW));
        // row + height and column + width both belong to the next screenful.
        assert!(!within_view(15, 20, VIEW));
        assert!(!within_view(10, 28, VIEW));
    }

    #[test]
    fn positions_before_the_window_are_outside() {
        assert!(!within_view(9, 20, VIEW));
        assert!(!within_view(10, 19, VIEW));
        // Signed, so a negative is before the window rather than far past it.
        assert!(!within_view(-1, 20, VIEW));
    }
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
            if crate::records::kind_of_position(m, row, column) == from {
                crate::records::set_position_kind_directly(m, row, column, to);
            }
        }
    }
}

/// Original: MAJIK+0x096EA (0F5E:220A), entered by far call, from 3 sites.
///
/// Mark every plain position, over the whole grid including its border.
pub fn mark_plain_positions_abi(m: &mut dyn Machine) {
    convert(m, 0..GRID_ROWS, 0..GRID_COLUMNS, KIND_PLAIN, KIND_MARKED);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x09757 (0F5E:2277), entered by far call.
///
/// Turn every wall into a doorway -- but only inside the border, which the
/// bounds exclude at both ends. The border walls are what keep the map closed,
/// so opening them would let everything out.
pub fn open_inner_walls_abi(m: &mut dyn Machine) {
    convert(
        m,
        1..GRID_ROWS - 1,
        1..GRID_COLUMNS - 1,
        KIND_WALL,
        KIND_DOORWAY,
    );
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
            crate::records::set_position_kind(m, row, column, KIND_WALL);
        }
    }
    for column in 0..GRID_COLUMNS {
        for row in [0, GRID_ROWS - 1] {
            crate::records::set_position_kind(m, row, column, KIND_WALL);
        }
    }
    m.set_reg(Reg::Ax, 0);
}
