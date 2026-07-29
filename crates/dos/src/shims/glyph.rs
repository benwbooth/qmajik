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
