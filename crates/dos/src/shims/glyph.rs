//! Choosing the character that stands for a map position.
//!
//! Four sources are consulted in order and the first that answers wins: a
//! record on the position, a creature on it, an object on it, and finally the
//! ground itself. Everything above the ground can decline, which is why the
//! ground is not a case but a fallthrough.

use crate::shims::machine::{Machine, Reg};
use crate::shims::records::{find_record_by_kind_from, find_record_by_tag_from, RECORD_NEXT};
use crate::shims::turbo_c::draw_random;

/// The player, as a load-image offset, and the flags that change what is seen.
const PLAYER: u32 = 0x4_06B3;
const CREATURE_FLAGS: u32 = 0x2D;
/// Set while the player cannot tell one thing from another.
const FLAG_CONFUSED: u8 = 0x10;
/// A creature that hides, and the sight that sees through it.
const FLAG_HIDDEN: u8 = 0x20;
const FLAG_SEES_HIDDEN: u8 = 0x40;

/// The printable range a confused glyph is drawn from: a roll of 58 raised past
/// the control characters.
const CONFUSED_FACES: i16 = 0x3A;
const CONFUSED_BASE: u16 = 0x40;

/// The tag every source is searched for, and the value that means "ask
/// elsewhere" rather than being a glyph in its own right.
const GLYPH_TAG: u16 = 0x413;
const GLYPH_DEFERRED: u16 = 0xFA;
/// The glyph used when a source defers.
const DEFERRED_GLYPH: u32 = 0x4_4BC2;

/// Where a record keeps its own glyph, and the list hanging beneath it.
const RECORD_GLYPH: u32 = 0x12;
const RECORD_CONTENTS: u32 = 0x14;
const RECORD_QUALITIES: u32 = 0x10;
/// Set on an object that is not to be drawn.
const QUALITY_UNSEEN: u16 = 0x10;
/// A record of this kind on an object hides it too.
const KIND_CONCEALS: u16 = 0x55;

/// An object drawn from a table: which table, and which entry.
const OBJECT_TABLE: u32 = 0x13;
const OBJECT_ENTRY: u32 = 0x12;
const OBJECT_TABLES: u32 = 0x4_4C67;
const OBJECT_TABLE_STRIDE: u32 = 4;
const OBJECT_ENTRY_STRIDE: u32 = 0xB;

/// The ground's own glyphs, one entry per kind.
const GROUND_GLYPHS: u32 = 0x4_4BAC;
const GROUND_STRIDE: u32 = 0xB;

/// Where a creature keeps its glyph list and its concealment byte.
const CREATURE_CONTENTS: u32 = 8;
const CREATURE_CONCEALED_GLYPH: u32 = 0x2E;

/// Original: MAJIK+0x0DEFF (1511:0EEF), entered by far call, 212 times from 10
/// sites.
///
/// The character shown for a position.
///
/// A confused player sees a random character and nothing else is consulted --
/// the roll happens first and returns immediately, so confusion costs a draw
/// from the generator on every position drawn.
///
/// Otherwise the sources are asked in order and the first to answer wins. A
/// source that carries the deferred marker instead of a glyph answers with the
/// shared fallback rather than passing the question on, which is the difference
/// between "I have nothing to say" and "draw this".
pub fn glyph_at_abi(m: &mut dyn Machine) {
    let (row, column) = (m.arg16(0), m.arg16(1));

    let player = m.read_ref(m.image(PLAYER));
    if m.read8(m.bytes_of(player) + CREATURE_FLAGS) & FLAG_CONFUSED != 0 {
        let (_, drawn) = draw_random(m);
        let glyph =
            port::dice::roll_die(crate::shims::machine::signed(drawn), CONFUSED_FACES) as u16;
        m.set_reg(Reg::Ax, glyph.wrapping_add(CONFUSED_BASE));
        return;
    }

    if let Some(glyph) = from_position(m, row, column)
        .or_else(|| from_creature(m, row, column))
        .or_else(|| from_objects(m, row, column))
    {
        m.set_reg(Reg::Ax, glyph);
        return;
    }
    let ground = from_ground(m, row, column);
    m.set_reg(Reg::Ax, ground);
}

/// The glyph a record lying on the position carries, if any.
fn from_position(m: &mut dyn Machine, row: u16, column: u16) -> Option<u16> {
    let head = crate::shims::records::position_record_list(m, row, column)?;
    let found = find_record_by_tag_from(m, head, GLYPH_TAG)?;
    Some(resolved(m, found))
}

/// The glyph the creature standing there carries.
///
/// A hidden creature shows its concealment glyph instead -- unless the player
/// can see hidden things, in which case it is drawn as itself. Either way a
/// concealment glyph of zero means "not concealed after all" and the creature
/// is skipped entirely.
fn from_creature(m: &mut dyn Machine, row: u16, column: u16) -> Option<u16> {
    let creature = crate::shims::records::position_creature(m, row, column)?;
    let at = m.bytes_of(creature);

    let mut glyph = 0u16;
    let hidden = m.read8(at + CREATURE_FLAGS) & FLAG_HIDDEN != 0;
    let seen_through =
        m.read8(m.bytes_of(m.read_ref(m.image(PLAYER))) + CREATURE_FLAGS) & FLAG_SEES_HIDDEN != 0;
    if !hidden || !seen_through {
        glyph = u16::from(m.read8(at + CREATURE_CONCEALED_GLYPH));
    }

    let contents = m.read_ref(at + CREATURE_CONTENTS);
    if let Some(found) = find_record_by_tag_from(m, contents, GLYPH_TAG) {
        if glyph != 0 {
            glyph = resolved(m, found);
        }
    }
    (glyph != 0).then_some(glyph)
}

/// The glyph an object on the position carries.
fn from_objects(m: &mut dyn Machine, row: u16, column: u16) -> Option<u16> {
    let mut cursor = crate::shims::records::position_object_list(m, row, column)?;
    while let Some(object) = cursor.non_null() {
        let at = m.bytes_of(object);
        let unseen = m.read16(at + RECORD_QUALITIES) & QUALITY_UNSEEN != 0;
        let contents = m.read_ref(at + RECORD_CONTENTS);

        if !unseen {
            if let Some(found) = find_record_by_tag_from(m, contents, GLYPH_TAG) {
                return Some(resolved(m, found));
            }
        }
        // A concealing record, or an unseen object, is drawn from its table
        // rather than skipped.
        if find_record_by_kind_from(m, contents, KIND_CONCEALS).is_none() && !unseen {
            let table = u32::from(m.read8(at + OBJECT_TABLE)) * OBJECT_TABLE_STRIDE;
            let entry = u32::from(m.read8(at + OBJECT_ENTRY)) * OBJECT_ENTRY_STRIDE;
            let base = m.read_pointer(m.image(OBJECT_TABLES) + table)?;
            return Some(u16::from(m.read8(base + entry)));
        }
        cursor = m.read_ref(at + RECORD_NEXT);
    }
    None
}

/// The ground itself, indexed by the position's kind.
fn from_ground(m: &mut dyn Machine, row: u16, column: u16) -> u16 {
    let kind = crate::shims::records::kind_of_position(m, row, column);
    let at = m.image(GROUND_GLYPHS) + u32::from(kind) * GROUND_STRIDE;
    u16::from(m.read8(at))
}

/// What a found record answers with: its own glyph, or the shared fallback when
/// it carries the deferred marker.
fn resolved(m: &dyn Machine, found: crate::shims::machine::Ref) -> u16 {
    let glyph = m.read16(m.bytes_of(found) + RECORD_GLYPH);
    if glyph == GLYPH_DEFERRED {
        u16::from(m.read8(m.image(DEFERRED_GLYPH)))
    } else {
        glyph
    }
}

/// The five glyphs a square of rubble can be drawn as. The first is not part of
/// the run the other four form, which is why this is a table and not a sum.
const RUBBLE_GLYPHS: [u8; 5] = [0xFA, 0xF2, 0xF3, 0xF4, 0xF5];
/// Where the chosen glyph is left, as a byte for drawing and as a word beside
/// it.
const CHOSEN_GLYPH: u32 = 0x4_4BC2;
const CHOSEN_GLYPH_WORD: u32 = 0x4_057A;
/// The roll that picks between them.
const PICK: u32 = 0x0_7A53;

/// Original: MAJIK+0x0AEA5 (0F5E:39C5), entered by far call.
///
/// Pick one of five glyphs at random and record it as the one to draw.
///
/// A roll outside the five leaves both places untouched, so whatever was chosen
/// last time stands. The original reaches the five through a jump table whose
/// cases are identical but for the glyph, and the first glyph is not adjacent
/// to the other four -- there is no arithmetic that would produce the set.
pub fn choose_rubble_glyph_abi(m: &mut dyn Machine) {
    let target = m.ref_at(m.image(PICK));
    let rolled = m.call_with(target, &[RUBBLE_GLYPHS.len() as u16]);

    if let Some(glyph) = rolled
        .checked_sub(1)
        .and_then(|which| RUBBLE_GLYPHS.get(usize::from(which)))
    {
        let byte = m.image(CHOSEN_GLYPH);
        m.write8(byte, *glyph);
        let word = m.image(CHOSEN_GLYPH_WORD);
        m.write16(word, u16::from(*glyph));
    }
    m.set_reg(Reg::Ax, 0);
}

/// The glyph table: three layers per kind, each ten bytes, thirty to a kind.
const KIND_REMAP: u32 = 0x5_1964;
const LAYER_COLOURS: u32 = 0x5_195E;
const LAYER_TABLE: u32 = 0x5_1A79;
const KIND_BYTES: u32 = 0x1E;
const LAYER_BYTES: u32 = 0x0A;
const LAYERS: u16 = 3;
/// Within a layer: whether it is there at all, how wide, how tall, and the bits.
const LAYER_WIDTH: u32 = 2;
const LAYER_HEIGHT: u32 = 4;
const LAYER_BITS: u32 = 6;
/// The setting that decides whether the layers past the first are drawn -- the
/// same one the window border bands on.
const DETAIL: u32 = 0x5_22B1;
/// Putting a single pixel down.
const PUT_PIXEL: u32 = 0x0_21EC;
/// A byte of the bitmap is eight pixels, read from the top bit down.
const PIXELS_PER_BYTE: i16 = 8;
const TOP_BIT: u8 = 0x80;

/// Original: MAJIK+0x385C1 (3E35:2371), entered by far call, from 2 sites.
///
/// Draw a glyph as up to three one-bit layers, each in its own colour, one over
/// the other. A layer whose table entry is empty is skipped, and with the
/// detail setting off only the first is drawn at all.
///
/// The bitmap is walked a byte at a time and a byte of zero skips its eight
/// pixels outright rather than testing them, which is what makes the blank
/// parts of a glyph cheap. A row ends when the pen reaches the layer's width,
/// and the bitmap pointer is advanced an extra byte on odd passes -- rows are
/// stored padded to an even number of bytes.
///
/// It draws, so none of its calls can be compared against the original. What
/// checks it is the aggregate: the ported run lights the same pixels.
pub fn draw_glyph_layers_abi(m: &mut dyn Machine) {
    let left = m.arg16(0) as i16;
    let top = m.arg16(1);
    let kind = u32::from(m.read8(m.image(KIND_REMAP) + u32::from(m.arg16(2) as u8)));

    let mut row = top;
    for layer in 0..LAYERS {
        let entry = m.image(LAYER_TABLE) + kind * KIND_BYTES + u32::from(layer) * LAYER_BYTES;
        if m.read16(entry) == 0 {
            continue;
        }
        let colour = m.read16(m.image(LAYER_COLOURS) + u32::from(layer) * 2);
        let width = m.read16(entry + LAYER_WIDTH) as i16;
        let height = m.read16(entry + LAYER_HEIGHT) as i16;
        let mut bits = m.bytes_of(m.read_ref(entry + LAYER_BITS));

        let mut pen = left;
        for _ in 0..height {
            let mut carry_on = true;
            let mut pass = 0i16;
            while carry_on {
                pass += 1;
                let byte = m.read8(bits);
                if byte == 0 {
                    // Eight blank pixels, skipped without being tested.
                    bits += 1;
                    pen += PIXELS_PER_BYTE;
                    if width + left <= pen {
                        pen = left;
                        row = row.wrapping_add(1);
                        if pass & 1 != 0 {
                            bits += 1;
                        }
                        break;
                    }
                    continue;
                }
                let mut mask = TOP_BIT;
                for _ in 0..PIXELS_PER_BYTE {
                    if m.read8(bits) & mask != 0 {
                        let target = m.ref_at(m.image(PUT_PIXEL));
                        m.call_with(target, &[pen as u16, row, colour]);
                    }
                    pen += 1;
                    if width + left <= pen {
                        pen = left;
                        row = row.wrapping_add(1);
                        if pass & 1 != 0 {
                            bits += 1;
                        }
                        carry_on = false;
                        break;
                    }
                    mask >>= 1;
                }
                bits += 1;
            }
        }
        row = top;
        if m.read16(m.image(DETAIL)) == 0 {
            break;
        }
    }
    m.set_reg(Reg::Ax, 0);
}

/// Loading the glyph table: the file it comes from and the routines that read
/// it, each by load-image offset (with its true seg:off split where the callee
/// is still emulated).
///
/// The name is assembled in a static buffer (571F:0006): a `"%s"` format over
/// a prefix the display setup filled in earlier, then the literal `"pic"`.
const NAME_BUFFER: u32 = 0x4_F0F6;
/// `"%s"` (59A4:0A11).
const NAME_FORMAT: u32 = 0x5_2351;
/// The display prefix (59A4:0134), written before this runs.
const NAME_PREFIX: u32 = 0x5_1A74;
/// `"pic"` (59A4:0D34).
const NAME_SUFFIX: u32 = 0x5_2674;
/// `" is unavailable"` (59A4:0D38), appended to the name when it will not open.
const UNAVAILABLE: u32 = 0x5_2678;
/// `"no memory - see p. 37 of Guide."` (59A4:0D48).
const NO_MEMORY: u32 = 0x5_2688;
/// How many kinds the file holds a row of layers for.
const SHAPE_KINDS: u16 = 0x46;

/// `sprintf` (475A:0043) and `strcat` (23CC:14CA), both ported.
const FORMAT_INTO_STRING: u32 = 0x3_F4E3;
const CONCATENATE: u32 = 0x1_D08A;
/// `read` (4564:0008) and `malloc` (4449:022D), both ported.
const READ: u32 = 0x3_D548;
const HEAP_ALLOCATE: u32 = 0x3_C5BD;
/// `open` at 44CD:0050 and `close` at 4555:0003, still emulated, so each is
/// entered at its true segment split.
const OPEN_BLOCK: u32 = 0x3_CBD0;
const OPEN_OFFSET: u16 = 0x0050;
const CLOSE_BLOCK: u32 = 0x3_D450;
const CLOSE_OFFSET: u16 = 0x0003;
/// `open`'s arguments, as Turbo C spells them: O_RDWR|O_CREAT|O_BINARY, and
/// S_IREAD|S_IWRITE.
const OPEN_READ_WRITE_BINARY: u16 = 0x8104;
const OPEN_PERMISSIONS: u16 = 0x0180;
/// The handle `open` answers when it fails.
const OPEN_FAILED: u16 = 0xFFFF;

/// The failure path's helpers: the graphics reset at 0810:17EC, text at a
/// position (ported, 0810:20D0), a keystroke (ported, 0C2D:3114), the two
/// shutdown calls at 0810:0FF9 and 0810:0FCB, console output at 45DC:0007,
/// and `exit` at 4440:0016.
const RESET_TEXT_SETTINGS_BLOCK: u32 = 0x0_0000;
const RESET_TEXT_SETTINGS_OFFSET: u16 = 0x17EC;
const DRAW_TEXT_AT: u32 = 0x0_20D0;
const READ_KEY: u32 = 0x0_72E4;
const SHUTDOWN_BLOCK: u32 = 0x0_0000;
const SHUTDOWN_FIRST_OFFSET: u16 = 0x0FF9;
const SHUTDOWN_SECOND_OFFSET: u16 = 0x0FCB;
const CONSOLE_WRITE_BLOCK: u32 = 0x3_DCC0;
const CONSOLE_WRITE_OFFSET: u16 = 0x0007;
const EXIT_BLOCK: u32 = 0x3_C300;
const EXIT_OFFSET: u16 = 0x0016;

/// A pointer as the two words an argument list carries it in.
fn far_words(pointer: crate::shims::machine::Ref) -> [u16; 2] {
    let raw = pointer.raw();
    [raw as u16, (raw >> 16) as u16]
}

/// Read one word of the file into a slot of the scratch frame.
fn read_word(m: &mut dyn Machine, handle: u16, into: crate::shims::machine::Ref) -> u16 {
    let target = m.ref_at(m.image(READ));
    let words = far_words(into);
    m.call_with(target, &[handle, words[0], words[1], 2])
}

/// Original: MAJIK+0x383D6 (3E35:2186), entered by far call, 210 instructions,
/// from 1 site.
///
/// Load the glyph layer table from the "pic" file.
///
/// The file is a row of up to seventy kinds, each up to three layers: a size
/// word, then -- unless the size is nought -- a width, a height, and that many
/// bytes of bitmap into a fresh allocation. With the detail setting off only
/// the first layer of each kind is in the file, and reading nothing where a
/// size should be ends the whole load mid-table, leaving the rest as it was.
///
/// A missing file appends " is unavailable" to the name, shows it, waits for a
/// key and exits; an allocation that fails prints the manual reference and
/// exits. Neither path returns.
pub fn load_glyph_pictures_abi(m: &mut dyn Machine) {
    let name = m.ref_at(m.image(NAME_BUFFER));
    let name_words = far_words(name);

    let target = m.ref_at(m.image(FORMAT_INTO_STRING));
    let format = far_words(m.ref_at(m.image(NAME_FORMAT)));
    let prefix = far_words(m.ref_at(m.image(NAME_PREFIX)));
    m.call_with(
        target,
        &[
            name_words[0],
            name_words[1],
            format[0],
            format[1],
            prefix[0],
            prefix[1],
        ],
    );

    let target = m.ref_at(m.image(CONCATENATE));
    let suffix = far_words(m.ref_at(m.image(NAME_SUFFIX)));
    m.call_with(
        target,
        &[name_words[0], name_words[1], suffix[0], suffix[1]],
    );

    let target = m.ref_within(OPEN_BLOCK, OPEN_OFFSET);
    let handle = m.call_with(
        target,
        &[
            name_words[0],
            name_words[1],
            OPEN_READ_WRITE_BINARY,
            OPEN_PERMISSIONS,
        ],
    );
    // Forty-two instructions from entry through the test on the handle.
    let mut cost: u64 = 42;

    if handle == OPEN_FAILED {
        let target = m.ref_within(RESET_TEXT_SETTINGS_BLOCK, RESET_TEXT_SETTINGS_OFFSET);
        m.call_with(target, &[0, 0, 0]);
        let target = m.ref_at(m.image(CONCATENATE));
        let complaint = far_words(m.ref_at(m.image(UNAVAILABLE)));
        m.call_with(
            target,
            &[name_words[0], name_words[1], complaint[0], complaint[1]],
        );
        let target = m.ref_at(m.image(DRAW_TEXT_AT));
        m.call_with(target, &[1, 1, name_words[0], name_words[1]]);
        let target = m.ref_at(m.image(READ_KEY));
        m.call_with(target, &[]);
        let target = m.ref_within(SHUTDOWN_BLOCK, SHUTDOWN_FIRST_OFFSET);
        m.call_with(target, &[]);
        let target = m.ref_within(SHUTDOWN_BLOCK, SHUTDOWN_SECOND_OFFSET);
        m.call_with(target, &[]);
        // Thirty instructions through this path to `exit`, which never
        // returns; the price is declared for form's sake.
        m.set_cost(cost + 30);
        let target = m.ref_within(EXIT_BLOCK, EXIT_OFFSET);
        m.call_with(target, &[0]);
        return;
    }
    // Clearing the kind counter and jumping to its test.
    cost += 2;

    // The three words of each entry land in the original's stack frame; the
    // scratch stands in for it, and like the frame it keeps stale bytes
    // between reads.
    let frame = m.scratch(6);
    let size_slot = frame;
    let width_slot = m.ref_plus(frame, 2);
    let height_slot = m.ref_plus(frame, 4);

    let mut finished = false;
    let mut kind: u16 = 0;
    'kinds: while !finished {
        // The kind test: two instructions when the table is full, five
        // through to the layer test when another kind remains.
        if kind >= SHAPE_KINDS {
            cost += 2;
            break;
        }
        cost += 5;
        let mut layer: u16 = 0;
        loop {
            // The layer test: three instructions into the body, or two and
            // the kind step when the layers are done.
            if layer >= LAYERS {
                cost += 3;
                kind += 1;
                continue 'kinds;
            }
            cost += 3;

            let entry = m.image(LAYER_TABLE)
                + u32::from(kind) * KIND_BYTES
                + u32::from(layer) * LAYER_BYTES;

            // Ten instructions through the size read and its test; reading
            // nothing is the end of the file and one jump reaches the close.
            let got = read_word(m, handle, size_slot);
            cost += 10;
            if got == 0 {
                cost += 1;
                finished = true;
                break;
            }
            // Fourteen through storing the size and testing it; a bare jump
            // when nought, the full read otherwise.
            let size = m.read16(m.bytes_of(size_slot));
            m.write16(entry, size);
            cost += 14;
            if size == 0 {
                cost += 1;
            } else {
                read_word(m, handle, width_slot);
                let width = m.read16(m.bytes_of(width_slot));
                m.write16(entry + LAYER_WIDTH, width);
                read_word(m, handle, height_slot);
                let height = m.read16(m.bytes_of(height_slot));
                m.write16(entry + LAYER_HEIGHT, height);

                let target = m.ref_at(m.image(HEAP_ALLOCATE));
                let low = m.call_with(target, &[size, 0]);
                let high = m.reg(Reg::Dx);
                let bits = m.ref_in(Reg::Dx, Reg::Ax);
                m.write_ref(entry + LAYER_BITS, bits);
                if low | high == 0 {
                    let target = m.ref_within(CONSOLE_WRITE_BLOCK, CONSOLE_WRITE_OFFSET);
                    let message = far_words(m.ref_at(m.image(NO_MEMORY)));
                    m.call_with(target, &[message[0], message[1]]);
                    // Nine instructions from the failed test to `exit`.
                    m.set_cost(cost + 63 + 9);
                    let target = m.ref_within(EXIT_BLOCK, EXIT_OFFSET);
                    m.call_with(target, &[1]);
                    return;
                }
                let bits_words = far_words(bits);
                let target = m.ref_at(m.image(READ));
                m.call_with(target, &[handle, bits_words[0], bits_words[1], size]);
                // Sixty-three instructions through the two reads, the
                // allocation and its test, fourteen more through the bitmap
                // read.
                cost += 63 + 14;
            }
            // The layer step: three instructions either way, to the next
            // layer or -- with the detail setting off -- the next kind.
            cost += 3;
            if m.read16(m.image(DETAIL)) == 0 {
                kind += 1;
                continue 'kinds;
            }
            layer += 1;
        }
    }

    // The close and the shared exit: ten instructions.
    let target = m.ref_within(CLOSE_BLOCK, CLOSE_OFFSET);
    m.call_with(target, &[handle]);
    cost += 10;
    m.set_cost(cost);
    m.set_reg(Reg::Ax, 0);
}
