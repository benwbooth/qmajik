//! The C string routines the program links.
//!
//! All of them walk with the caller's own copy of the pointer rather than a
//! register, so every one leaves its arguments advanced to wherever it stopped.
//! That is visible to the caller, so the ports reproduce it.

use crate::shims::machine::{Machine, Ref, Reg};

/// How many bytes until the terminator.
fn length(m: &dyn Machine, at: u32) -> u32 {
    let mut n = 0;
    while m.read8(at + n) != 0 {
        n += 1;
    }
    n
}

/// Original: MAJIK+0x1D058 (23CC:1498), entered by far call, from 61 sites.
///
/// `strcpy`. Copies the source over the destination, terminator included.
///
/// Like [`concatenate_abi`] it takes no length and checks nothing, so the
/// destination must already be large enough. Both arguments are left advanced
/// to their terminators.
pub fn copy_string_abi(m: &mut dyn Machine) {
    if let (Some(destination), Some(source)) = (m.pointer_arg(0), m.pointer_arg(2)) {
        let copied = length(m, source);
        for i in 0..copied {
            let byte = m.read8(source + i);
            m.write8(destination + i, byte);
        }
        m.write8(destination + copied, 0);

        m.advance_pointer_arg(0, copied);
        m.advance_pointer_arg(2, copied);
    }
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x1D08A (23CC:14CA), entered by far call, from 65 sites --
/// the most called-from function in the program after the record search.
///
/// `strcat`. Appends the source to the destination and terminates it.
///
/// No length is passed and none is checked, so the destination must already
/// have room; nothing here can tell whether it does. Both arguments are left
/// advanced -- the destination to its new terminator, the source to its own.
pub fn concatenate_abi(m: &mut dyn Machine) {
    if let (Some(destination), Some(source)) = (m.pointer_arg(0), m.pointer_arg(2)) {
        let already = length(m, destination);
        let added = length(m, source);
        for i in 0..added {
            let byte = m.read8(source + i);
            m.write8(destination + already + i, byte);
        }
        m.write8(destination + already + added, 0);

        m.advance_pointer_arg(0, already + added);
        m.advance_pointer_arg(2, added);
    }
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x1D0CA (23CC:150A), entered by far call, 13 times from 7
/// sites.
///
/// `strlen`.
pub fn string_length_abi(m: &mut dyn Machine) {
    let counted = m.pointer_arg(0).map(|at| length(m, at)).unwrap_or(0);
    m.advance_pointer_arg(0, counted);
    m.set_reg(Reg::Ax, counted as u16);
}

/// Original: MAJIK+0x1D0EB (23CC:152B), entered by far call, 6 times from 4
/// sites.
///
/// Whether two strings differ -- zero when they are the same, one when they are
/// not.
///
/// Not `strcmp`: it answers a truth rather than an ordering, so it cannot be
/// used to sort. The comparison stops at the *first* string's terminator and
/// then checks whether the second has ended too, which is what makes a string
/// and its own prefix count as different rather than equal.
pub fn strings_differ_abi(m: &mut dyn Machine) {
    let differ = match (m.pointer_arg(0), m.pointer_arg(2)) {
        (Some(a), Some(b)) => {
            let mut i = 0;
            let differ = loop {
                if m.read8(a + i) == 0 {
                    // The first has ended; they differ only if the second has not.
                    break m.read8(b + i) != 0;
                }
                if m.read8(a + i) != m.read8(b + i) {
                    break true;
                }
                i += 1;
            };
            m.advance_pointer_arg(0, i);
            m.advance_pointer_arg(2, i);
            differ
        }
        _ => false,
    };
    m.set_reg(Reg::Ax, u16::from(differ));
}

/// Original: MAJIK+0x0025A (0810:025A), entered by near call.
///
/// A pointer to a string's terminator.
///
/// The original scans with `repne scasb`, which stops one past the byte it
/// matched, and then steps back -- so the answer points *at* the zero and not
/// past it. The pointer keeps the caller's own segment rather than being
/// renormalised, because a caller that subtracts it from the pointer it passed
/// in is expecting a length and would get nonsense otherwise.
pub fn string_end_abi(m: &mut dyn Machine) {
    let start = m.ref_arg(0);
    let length = length(m, m.bytes_of(start));
    let end = m.ref_plus(start, length as u16);
    m.set_ref_result(end);
}

/// Original: MAJIK+0x001F7 (0810:01F7), entered by near call, from 2 sites.
///
/// Copy a string and answer where it was put.
///
/// The arguments arrive source first, which is the opposite way round from the
/// other copy in this program -- the two are not variants of each other and
/// swapping them would silently copy the wrong way.
pub fn copy_string_returning_end_abi(m: &mut dyn Machine) {
    let destination = m.ref_arg(2);
    if let (Some(from), Some(to)) = (m.pointer_arg(0), m.pointer_arg(2)) {
        // The terminator is copied too, which is why this walks one past the
        // length rather than up to it.
        for i in 0..=length(m, from) {
            let byte = m.read8(from + i);
            m.write8(to + i, byte);
        }
    }
    m.set_ref_result(destination);
}

/// Original: MAJIK+0x00216 (0810:0216), entered by near call.
///
/// Compare two blocks of bytes, answering the difference at the first byte
/// that differs.
///
/// The answer is the *source* byte less the destination one, sign-extended, so
/// it orders as well as distinguishes. Two details are worth keeping. The
/// comparison stops after the differing pair, so the byte examined is the one
/// that ended the run and not the one after it. And a count of zero examines
/// the byte *before* each block -- the original reads back from where the scan
/// left the pointers, and with nothing scanned that is one before the start.
/// Answering zero instead would be tidier and would not be what it does.
pub fn compare_bytes_abi(m: &mut dyn Machine) {
    let count = u32::from(m.arg16(0));
    let difference = match (m.pointer_arg(3), m.pointer_arg(1)) {
        (Some(source), Some(destination)) => {
            let mut examined = 0u32;
            while examined < count {
                let (a, b) = (m.read8(source + examined), m.read8(destination + examined));
                examined += 1;
                if a != b {
                    break;
                }
            }
            let at = examined.wrapping_sub(1);
            i16::from(m.read8(source.wrapping_add(at)) as i8)
                - i16::from(m.read8(destination.wrapping_add(at)) as i8)
        }
        _ => 0,
    };
    m.set_reg(Reg::Ax, difference as u16);
}

/// Original: MAJIK+0x00275 (0810:0275), entered by near call, from 4 sites.
///
/// Join two strings into a destination, answering where the terminator ended up.
///
/// Only the first source is checked for null; the second is copied whatever it
/// is. That is not symmetry lost in translation -- the original tests one and
/// not the other, so a caller may omit the first and may not omit the second.
///
/// The answer points *at* the terminator rather than past it, which is what
/// lets a caller join a third string on by calling again with the result.
pub fn join_strings_abi(m: &mut dyn Machine) {
    let destination = m.ref_arg(4);
    let mut written = 0u32;

    let into = m.bytes_of(destination);
    let first = m.ref_arg(2);
    if !first.is_null() {
        let from = m.bytes_of(first);
        written += copy_through_terminator(m, from, into);
    }
    let second = m.bytes_of(m.ref_arg(0));
    written += copy_through_terminator(m, second, into + written);

    let end = m.ref_plus(destination, written as u16);
    m.set_ref_result(end);
}

/// Copy a string including its terminator, answering the length without it --
/// which is where the next string goes, overwriting the terminator just written.
fn copy_through_terminator(m: &mut dyn Machine, from: u32, to: u32) -> u32 {
    let len = length(m, from);
    for i in 0..=len {
        let byte = m.read8(from + i);
        m.write8(to + i, byte);
    }
    len
}

/// Where the pen sits between one piece of text and the next, and the two
/// settings that stop it being moved along.
const PEN_ACROSS: u32 = 0x4_00ED;
const PEN_DOWN: u32 = 0x4_00EF;
const HOLD_PEN: [u32; 2] = [0x4_012A, 0x4_0126];

/// The three routines this leans on, by load-image offset.
const DRAW_STRING_AT: u32 = 0x0_20D0;
const DRAW_STRING: u32 = 0x0_217D;
const MOVE_TO: u32 = 0x0_11C6;

/// The pen is moved with *two* coordinates, which took three attempts to see.
///
/// The original never pushes the second one: it hands `0x217D` three words,
/// takes back two, and leaves the vertical position sitting on the stack for
/// `move_to` to find as its own second argument. Both calls are then paid for
/// together by the two pops afterwards, so the stack balances exactly -- three
/// down, two up, one down, two up.
///
/// That is why this once looked like a function pushing one argument and popping
/// two. It is not: it is two calls sharing an argument, and reading it as one
/// call cost a whole session's worth of wrong conclusions.
///
/// Original: MAJIK+0x0175F (0810:175F), entered by far call.
///
/// Draw a string where the pen is, then move the pen past it, so that the next
/// string carries on from where this one stopped.
///
/// The pen is only moved when both settings are clear. Either one set leaves it
/// where it was, which is how the same text can be drawn twice in a place --
/// the caller decides whether writing advances.
pub fn draw_string_and_advance_abi(m: &mut dyn Machine) {
    let text = m.ref_arg(0);
    let raw = text.raw();
    let across = m.read16(m.image(PEN_ACROSS));
    let down = m.read16(m.image(PEN_DOWN));

    call_at(
        m,
        DRAW_STRING_AT,
        &[across, down, raw as u16, (raw >> 16) as u16],
    );

    if HOLD_PEN.iter().any(|held| m.read16(m.image(*held)) != 0) {
        return;
    }
    let width = call_at(m, DRAW_STRING, &[raw as u16, (raw >> 16) as u16, down]);
    let moved = width.wrapping_add(m.read16(m.image(PEN_ACROSS)));
    call_at(m, MOVE_TO, &[moved, down]);
    m.set_reg(Reg::Ax, moved);
}

fn call_at(m: &mut dyn Machine, at: u32, arguments: &[u16]) -> u16 {
    let target = m.ref_at(m.image(at));
    m.call_with(target, arguments)
}

/// The formatter every printing routine funnels into, and the writer this one
/// hands it. The writer lives six bytes into this function's own code segment,
/// which is what `push cs; push 6` names -- so it is addressed as an offset
/// within the paragraph the function starts in, not as a load-image offset.
///
/// The formatter must be entered with its *true* segment split, not a
/// normalised one. It dispatches on the format character through a table of
/// offsets fixed at link time, and an indirect near jump takes such an offset
/// within whatever CS is current -- rebase the segment and every entry lands
/// thousands of bytes wide of the code it names. That is what produced "%s"
/// copied literally: the dispatch jumped into the weeds and what it hit there
/// happened to copy. Relative jumps and calls survive rebasing; jump tables do
/// not, and a formatter is made of jump tables.
const FORMATTER_BLOCK: u32 = 0x3_DF80;
const FORMATTER_OFFSET: u16 = 0x41;
const WRITER_BLOCK: u32 = 0x3_F4A0;
const WRITER_OFFSET: u16 = 6;
/// Where the varargs begin: past the destination and the format, both of which
/// are far pointers.
const FIRST_VARARG: u16 = 4;

/// Withdrawn once, and both counts against it were artifacts of a harness
/// fault since fixed. `call_far` then detected return by the stack pointer
/// settling, which cut the formatter off mid-run -- that is where "%s" instead
/// of "vga" came from, and where the sixteen-byte stack discrepancy came from.
/// The original's own epilogue has no `mov sp, bp`, so the formatter *must*
/// remove the eight words itself, and [`Machine::call_leaving_arguments`] is
/// exactly right now that return is detected by address.
///
/// Original: MAJIK+0x3F4E3 (475A:0043), entered by far call, from 40 sites.
///
/// Format into a string.
///
/// The destination is emptied first, so a format that writes nothing leaves an
/// empty string rather than whatever was there. Then the formatter is handed
/// four things: where the remaining arguments start, the format, the
/// destination *by reference*, and a routine to write one character with.
///
/// The destination goes by reference because the formatter advances it as it
/// writes; the argument list is not built anywhere, it is simply the address of
/// the first argument this function did not name. Both are addresses into this
/// frame, which is why they are taken before anything is pushed.
///
/// The formatter removes the arguments itself rather than leaving that to its
/// caller, which is why nothing here adjusts the stack afterwards.
pub fn format_into_string_abi(m: &mut dyn Machine) {
    let destination = m.ref_arg(0);
    let empty = m.bytes_of(destination);
    m.write8(empty, 0);

    // Before pushing: pushing moves what these are measured from.
    let destination_slot = m.argument_address(0);
    let varargs = m.argument_address(FIRST_VARARG);
    let frame = (destination_slot.raw() >> 16) as u16;
    let format_low = m.arg16(2);
    let format_high = m.arg16(3);
    let writer = m.ref_within(WRITER_BLOCK, WRITER_OFFSET);

    let target = m.ref_within(FORMATTER_BLOCK, FORMATTER_OFFSET);
    m.call_leaving_arguments(
        target,
        &[
            varargs.raw() as u16,
            frame,
            format_low,
            format_high,
            destination_slot.raw() as u16,
            frame,
            WRITER_OFFSET,
            (writer.raw() >> 16) as u16,
        ],
    );
}

/// The table of names the player has given things: sixty-four bytes an entry,
/// the name first and two words after it.
const NAMES_BLOCK: u32 = 0x4_A140;
const NAMES_TABLE: u16 = 0xB2;
const NAME_STRIDE: u16 = 64;
const NAME_FIRST_WORD: u32 = 0xEE;
const NAME_SECOND_WORD: u32 = 0xF0;
/// How many entries are in use, and a second count beside it.
const NAMES_USED: u32 = 0xEC4;
const NAMES_OTHER: u32 = 0xEC2;
/// The text every name is reset to, in the same block.
const NAME_DEFAULT: u16 = 0x13D9;
/// Copying one string over another.
const COPY_STRING: u32 = 0x1_D058;

/// Original: MAJIK+0x12826 (1A8B:0076), entered by far call, from 8 sites.
///
/// Empty the item list, clearing every line in full.
///
/// First read as the player's names being forgotten; MAJIK+0x1704A shows what
/// the table really is -- the display list the inventory screens build -- so
/// this is the reset that runs before a list is rebuilt.
///
/// Each entry is cleared in full -- both its words zeroed and its name overwritten
/// with the default text -- before the count is reset. Clearing the entries first
/// and the count last matters: the loop reads the count as it goes, so resetting it
/// early would leave the tail of the table holding old names for whatever fills it
/// next.
pub fn clear_item_list_abi(m: &mut dyn Machine) {
    let mut entry = 0u16;
    while entry < m.read16(m.image(NAMES_BLOCK) + NAMES_USED) {
        let within = u32::from(entry.wrapping_mul(NAME_STRIDE));
        let base = m.image(NAMES_BLOCK) + within;
        m.write16(base + NAME_SECOND_WORD, 0);
        m.write16(base + NAME_FIRST_WORD, 0);

        let name = m.ref_within(NAMES_BLOCK, NAMES_TABLE.wrapping_add(within as u16));
        let default = m.ref_within(NAMES_BLOCK, NAME_DEFAULT);
        let (to, from) = (name.raw(), default.raw());
        let target = m.ref_at(m.image(COPY_STRING));
        m.call_with(
            target,
            &[
                to as u16,
                (to >> 16) as u16,
                from as u16,
                (from >> 16) as u16,
            ],
        );
        entry += 1;
    }
    m.write16(m.image(NAMES_BLOCK) + NAMES_OTHER, 0);
    m.write16(m.image(NAMES_BLOCK) + NAMES_USED, 0);
    m.set_reg(Reg::Ax, 0);
}

/// The most entries the table holds. Compared as "not greater than", so this
/// index is still usable and the table takes one more than the number suggests.
const LAST_NAME_ENTRY: i16 = 0x33;
/// The templates a new name is built from, as far pointers taken in turn.
const NAME_TEMPLATES: u32 = 0xDF2;
const TEMPLATE_STRIDE: u16 = 4;
/// What goes between the parts of a built name.
const NAME_SEPARATOR: u16 = 0x13DB;
/// Adding to the end of a string.
const APPEND_STRING: u32 = 0x1_D08A;

/// Original: MAJIK+0x1287B (1A8B:00CB), entered by far call, from 11 sites.
///
/// Add one line to the item list, building the text it is shown as.
///
/// First read as remembering a player-given name; MAJIK+0x1704A shows the
/// callers are the inventory screens and the "template taken in turn" is the
/// line's selection letter.
///
/// The entry keeps the two words identifying whatever is being named, and its text
/// is assembled rather than stored: a template taken from a list in turn, then a
/// separator, then -- if the caller supplied any -- its own text and a second
/// separator. The template index advances every time, so successive names come out
/// differently worded even when nothing else about them differs.
///
/// A full table is not an error and not reported: the call simply does nothing and
/// answers zero, so a player who names more things than there is room for stops
/// being able to and is never told why.
pub fn add_item_line_abi(m: &mut dyn Machine) {
    let block = m.image(NAMES_BLOCK);
    let used = m.read16(block + NAMES_USED) as i16;
    if used > LAST_NAME_ENTRY {
        return m.set_reg(Reg::Ax, 0);
    }
    let within = u32::from((used as u16).wrapping_mul(NAME_STRIDE));
    m.write16(block + within + NAME_SECOND_WORD, m.arg16(1));
    m.write16(block + within + NAME_FIRST_WORD, m.arg16(0));

    // The template to use, and the next caller gets the one after.
    let turn = m.read16(block + NAMES_OTHER);
    m.write16(block + NAMES_OTHER, turn.wrapping_add(1));
    let template =
        m.read_ref(block + NAME_TEMPLATES + u32::from(turn.wrapping_mul(TEMPLATE_STRIDE)));

    let name = m.ref_within(NAMES_BLOCK, NAMES_TABLE.wrapping_add(within as u16));
    let separator = m.ref_within(NAMES_BLOCK, NAME_SEPARATOR);
    join(m, COPY_STRING, name, template);
    join(m, APPEND_STRING, name, separator);

    let given = m.ref_arg(2);
    if given.raw() != m.null_ref().raw() {
        join(m, APPEND_STRING, name, given);
        join(m, APPEND_STRING, name, separator);
    }
    m.write16(block + NAMES_USED, (used + 1) as u16);
    m.set_reg(Reg::Ax, 0);
}

/// Copy or append one string to another, both as far pointers.
fn join(m: &mut dyn Machine, how: u32, to: Ref, from: Ref) {
    let (to, from) = (to.raw(), from.raw());
    let target = m.ref_at(m.image(how));
    m.call_with(
        target,
        &[
            to as u16,
            (to >> 16) as u16,
            from as u16,
            (from >> 16) as u16,
        ],
    );
}

/// The message area under the view: where a line starts, how wide it may be,
/// how lines are spaced, which line is next, and the mode that scrolls a line
/// early.
const MESSAGE_X: u32 = 0x5_22D3;
const LINE_LIMIT: u32 = 0x5_194C;
const CHAR_HEIGHT: u32 = 0x5_22E9;
const MESSAGE_LINE: u32 = 0x4_06A9;
const SCROLL_EARLY: u32 = 0x5_1956;
/// How wide the last printed line came out, kept for whoever asks.
const LAST_WIDTH: u32 = 0x4_0A04;
/// The view's extent on the vertical axis and a square's pixel step down it --
/// the message area begins on the row below the view.
const VIEW_COLUMNS: u32 = 0x4_057C;
const STEP_DOWN: u32 = 0x5_22E3;
/// The colour that routes a draw down the text path.
const MESSAGE_COLOUR: u32 = 0x5_22DD;
/// What the printer leans on.
const MEASURE_STRING: u32 = 0x1_D0CA;
const SCROLL_MESSAGES: u32 = 0x0_757E;
const DRAW_TEXT: u32 = 0x3_6F9C;
/// Lines above this scroll first; one mode scrolls a line early.
const FULL_AT_LINE: u16 = 5;
const EARLY_AT_LINE: u16 = 4;
const SPACE: u8 = 0x20;
/// The wrap buffer's size, from the original's stack frame.
const WRAP_BYTES: u16 = 0x5A;

/// Ported together with its scroller, because they are one unit in the
/// original: the scroller ends by falling off its last instruction into this
/// function, so a port that reaches it through call_with recurses through its
/// own hook until the host dies. Here the scroll is a Rust function print_line
/// calls directly, and the fall-through has nothing to fall into.
///
/// Original: MAJIK+0x077EB (0F5E:030B), entered by far call, from 154 sites --
/// more than anything else unported had.
///
/// Show a message under the view, wrapped once at the last space that fits.
///
/// A line too wide is cut in place: the tail from the space onward -- space
/// included, so a wrapped line starts with one -- is copied aside, a zero goes
/// over the space, and the tail is printed as a second line. There is no loop,
/// so a tail still too long simply overflows; nothing the game says is that
/// wide.
///
/// The width of whatever was printed last is left in a global, capped just
/// under the limit for the first line but uncapped for the tail, exactly as
/// the original leaves it.
pub fn show_message_abi(m: &mut dyn Machine) {
    let text = m.ref_arg(0);

    // A scroll in the prompting mode waits for a key, and a port that waits is
    // re-entered whole -- so the wait must be met before anything is mutated.
    // Checking here covers a prompt dismissed with one key; a prompt fed
    // several wrong keys on an emptying buffer could still catch a wrapped
    // message mid-cut, which is noted rather than hidden.
    let full_at = if m.read16(m.image(SCROLL_EARLY)) != 0 {
        EARLY_AT_LINE
    } else {
        FULL_AT_LINE
    };
    if m.read16(m.image(SCROLL_EARLY)) != 0
        && m.read16(m.image(MESSAGE_LINE)) == full_at
        && !m.key_waiting()
    {
        m.take_key();
        return;
    }

    // Standing in for the original's stack buffer; nothing reads it after the
    // return, so where it lives does not matter, only what is printed from it.
    let tail = m.scratch(WRAP_BYTES);
    m.write8(m.bytes_of(tail), 0);

    let width = measure(m, text) as i16;
    let limit = m.read16(m.image(LINE_LIMIT)) as i16;
    if width >= limit {
        let mut cut = limit;
        while cut > 0 {
            let at = m.ref_plus(text, cut as u16);
            if m.read8(m.bytes_of(at)) == SPACE {
                join(m, COPY_STRING, tail, at);
                m.write8(m.bytes_of(at), 0);
                break;
            }
            cut -= 1;
        }
    }

    if !print_line(m, text) {
        return;
    }
    let printed = measure(m, text) as i16;
    let capped = if limit > printed { printed } else { limit - 1 };
    m.write16(m.image(LAST_WIDTH), capped as u16);

    if m.read8(m.bytes_of(tail)) != 0 {
        if !print_line(m, tail) {
            return;
        }
        let tail_width = measure(m, tail);
        m.write16(m.image(LAST_WIDTH), tail_width);
    }
    m.set_reg(Reg::Ax, 0);
}

/// The scroller's pieces: the more-prompt and the key that dismisses it, the
/// helper that clears the area after it, the saved-region pair that slides the
/// pixels up one line, the images the slide and the wipe draw with, and the
/// width of the message region in squares.
const MORE_PROMPT_BLOCK: u32 = 0x4_09F0;
const MORE_PROMPT: u16 = 0x97;
const SPACEBAR: u16 = 0x20;
const CLEAR_AFTER_PROMPT_BLOCK: u32 = 0x0_74E0;
const CLEAR_AFTER_PROMPT: u16 = 7;
const GRAB_REGION: u32 = 0x0_220C;
const PUT_REGION: u32 = 0x0_16BC;
const REGION_BUFFER: u32 = 0x4_0674;
const WIPE_TILE: u32 = 0x4_0670;
const REGION_SQUARES: u32 = 0x5_22CD;
const STEP_ACROSS: u32 = 0x5_22CB;
const DOUBLED_STYLE: u32 = 0x5_22B1;
const STYLE_DOUBLES_WIDTH: u16 = 2;

/// Scroll the message area, answering false when it needs a key it has not
/// got -- in which case nothing has been touched and the whole printer re-runs.
///
/// With the prompting mode set, "<spacebar for more>" is drawn at the fourth
/// line and keys are taken until a space arrives; then a helper clears the
/// area. Without it, the region below the first line slides up one line -- a
/// grab and a put of the pixels -- the line count goes down one, and the last
/// line is wiped a tile at a time, one more tile than the last width covers,
/// doubled in the style that doubles text.
fn scroll_messages(m: &mut dyn Machine) -> bool {
    let below = m
        .read16(m.image(VIEW_COLUMNS))
        .wrapping_add(1)
        .wrapping_mul(m.read16(m.image(STEP_DOWN)));
    let spacing = (m.read16(m.image(CHAR_HEIGHT)) as i16 / 2 + 5) as u16;

    if m.read16(m.image(SCROLL_EARLY)) != 0 {
        loop {
            let x = m.read16(m.image(MESSAGE_X));
            let y = below.wrapping_add(spacing.wrapping_mul(4));
            call_at(m, MOVE_TO, &[x, y]);
            let prompt = m.ref_within(MORE_PROMPT_BLOCK, MORE_PROMPT).raw();
            let colour = m.read16(m.image(MESSAGE_COLOUR));
            call_at(
                m,
                DRAW_TEXT,
                &[colour, prompt as u16, (prompt >> 16) as u16],
            );
            let Some(raw) = m.take_key() else {
                return false;
            };
            let ascii = raw & 0xFF;
            let key = if ascii == 0 {
                (raw >> 8) + 0x100
            } else {
                ascii
            };
            if key == SPACEBAR {
                break;
            }
        }
        let target = m.ref_within(CLEAR_AFTER_PROMPT_BLOCK, CLEAR_AFTER_PROMPT);
        m.call_with(target, &[]);
        return true;
    }

    let line = m.read16(m.image(MESSAGE_LINE));
    m.write16(m.image(MESSAGE_LINE), line.wrapping_sub(1));

    let buffer = m.read_ref(m.image(REGION_BUFFER)).raw();
    let char_height = m.read16(m.image(CHAR_HEIGHT)) as i16;
    let top = below.wrapping_add((char_height / 2) as u16).wrapping_add(5);
    let bottom = below.wrapping_add(spacing.wrapping_mul(5)).wrapping_sub(2);
    let width = m
        .read16(m.image(STEP_ACROSS))
        .wrapping_mul(m.read16(m.image(REGION_SQUARES)));
    call_at(
        m,
        GRAB_REGION,
        &[0, top, width, bottom, buffer as u16, (buffer >> 16) as u16],
    );
    call_at(
        m,
        PUT_REGION,
        &[0, below, buffer as u16, (buffer >> 16) as u16, 0],
    );

    let mut tiles = m.read16(m.image(LAST_WIDTH));
    if m.read16(m.image(DOUBLED_STYLE)) == STYLE_DOUBLES_WIDTH {
        tiles = tiles.wrapping_mul(2);
    }
    let wipe = m.read_ref(m.image(WIPE_TILE)).raw();
    let step = m.read16(m.image(MESSAGE_X));
    let y = below.wrapping_add(spacing.wrapping_mul(4));
    let mut tile = 0u16;
    while (tiles.wrapping_add(3) as i16) > tile as i16 {
        let x = step.wrapping_mul(tile.wrapping_add(1));
        call_at(m, PUT_REGION, &[x, y, wipe as u16, (wipe >> 16) as u16, 0]);
        tile += 1;
    }
    true
}

/// Print one line at the next message position, scrolling the area first if it
/// is full, and count the line as used. Answers false when the scroll is
/// waiting on a key.
fn print_line(m: &mut dyn Machine, text: Ref) -> bool {
    let full_at = if m.read16(m.image(SCROLL_EARLY)) != 0 {
        EARLY_AT_LINE
    } else {
        FULL_AT_LINE
    };
    if m.read16(m.image(MESSAGE_LINE)) == full_at && !scroll_messages(m) {
        return false;
    }

    let below_view = m
        .read16(m.image(VIEW_COLUMNS))
        .wrapping_add(1)
        .wrapping_mul(m.read16(m.image(STEP_DOWN)));
    let spacing = (m.read16(m.image(CHAR_HEIGHT)) as i16 / 2 + 5) as u16;
    let line = m.read16(m.image(MESSAGE_LINE));
    let y = below_view.wrapping_add(spacing.wrapping_mul(line));
    let x = m.read16(m.image(MESSAGE_X));
    call_at(m, MOVE_TO, &[x, y]);

    let colour = m.read16(m.image(MESSAGE_COLOUR));
    let t = text.raw();
    call_at(m, DRAW_TEXT, &[colour, t as u16, (t >> 16) as u16]);
    m.write16(m.image(MESSAGE_LINE), line.wrapping_add(1));
    true
}

/// How wide a string draws, in pixels.
fn measure(m: &mut dyn Machine, text: Ref) -> u16 {
    let raw = text.raw();
    let target = m.ref_at(m.image(MEASURE_STRING));
    m.call_with(target, &[raw as u16, (raw >> 16) as u16])
}
