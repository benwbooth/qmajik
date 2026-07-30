//! Video-mode detection in the program's own startup.

use crate::shims::machine::{Flag, Machine, Reg};

/// Original: MAJIK+0x023C1 (0810:23C1), entered by near call, 2 instructions.
///
/// Clear the low byte of AX, and with it the carry flag.
///
/// The carry is the part that matters. The one caller follows this with `jae`,
/// which tests carry -- and `xor` always clears it, so that branch is taken
/// every time and the code it skips can never run. Declaring only the register
/// would have left the port free to leave a stale carry behind and send the
/// caller down a path the original never takes.
pub fn clear_low_byte_and_carry_abi(m: &mut dyn Machine) {
    m.set_reg(Reg::Ax, m.reg(Reg::Ax) & 0xFF00);
    m.set_flag(Flag::Carry, false);
    m.set_flag(Flag::Zero, true);
}

/// Original: MAJIK+0x02391 (0810:2391), entered by near call, 7 instructions.
///
/// Classify a video mode, answering in carry.
///
/// The original is a chain of comparisons that falls through to whichever one
/// decides the answer, and it uses `cmc` to invert a comparison rather than
/// spending an instruction on the opposite test -- so reading the carry out of
/// it means following the complement as well as the compares. Carry ends up set
/// for a mode below two or in the range six to seven, which is the set of modes
/// the caller treats differently.

pub fn classify_video_mode_abi(m: &mut dyn Machine) {
    let mode = m.reg(Reg::Cx) as u8;
    m.set_flag(Flag::Carry, port::display::classify_video_mode(mode));
    // The last comparison the original reaches is against eight, and only the
    // branch that gets there leaves a meaningful zero flag.
    m.set_flag(Flag::Zero, mode == 8);
}

/// Original: MAJIK+0x04003 (0810:4003).
///
/// Turbo C's `int86` for the video interrupt: forwards whatever it was given,
/// saving BP around the call because the BIOS may destroy it.
///
/// **Not registered as a port.** It is reached from twelve far call sites and
/// five near ones, and the near ones push CS first to fake a far frame -- so
/// what it returns to depends on how it was entered, and a port has to declare
/// one convention for all of them. Getting that wrong unbalances the stack
/// somewhere other than where the mistake is, which is exactly what happened:
/// the shadow check caught the port returning to a different address entirely.
///
/// Left written but uninstalled until the call sites are classified rather than
/// counted.
#[allow(dead_code)]
pub fn bios_video_call_abi(m: &mut dyn Machine) {
    m.bios_video();
}

/// The request that names the display, and the answer that means it was
/// understood.
const DISPLAY_REQUEST: u16 = 0x1A00;
const DISPLAY_UNDERSTOOD: u8 = 0x1A;
/// The displays this test accepts. Two singly and two as a range, exactly as
/// the original spells them.
const ACCEPTED_DISPLAYS: [u8; 4] = [7, 8, 0x0B, 0x0C];

/// Original: MAJIK+0x023A0 (0810:23A0), entered by near call, twice.
///
/// Whether the display is one this game will draw on, answered in carry.
///
/// The BIOS answers a request it understands by echoing the request number, so
/// a machine too old to know the question is refused rather than guessed at.
///
/// The accepted displays are two singletons and a run of two -- the original
/// tests them separately and this keeps them a list, because they are four
/// particular adapters and not a range with a hole in it.
pub fn display_is_supported(m: &mut dyn Machine) -> bool {
    m.set_reg(Reg::Ax, DISPLAY_REQUEST);
    if !m.bios_video() {
        return false;
    }
    let understood = m.reg(Reg::Ax) as u8 == DISPLAY_UNDERSTOOD;
    let display = m.reg(Reg::Bx) as u8;
    understood && ACCEPTED_DISPLAYS.contains(&display)
}

pub fn display_is_supported_abi(m: &mut dyn Machine) {
    let supported = display_is_supported(m);
    m.set_flag(Flag::Carry, supported);
}

/// Original: MAJIK+0x02333 (0810:2333), entered by near call.
///
/// Whether the display is one of the older adapters, answered in carry.
///
/// The request it makes -- AH=12h, return configuration -- may not be one the
/// handler serves. A port is told when that happens and answers no, where an
/// interrupt would have stopped the machine; the two differ only on a machine
/// this game does not run on.
///
/// It asks the BIOS for its configuration and carries only if *all three*
/// answers are small: the memory size below twelve, the feature bits at most
/// one, and the switch setting at most three. A newer adapter fails any one of
/// them and the carry stays clear, so this is a test for "old", not a test for
/// "known".
pub fn display_is_old_abi(m: &mut dyn Machine) {
    const REQUEST: u16 = 0x1200;
    const RETURN_CONFIGURATION: u16 = 0x10;
    const NEWEST_OLD_MEMORY: u8 = 0xC;
    const NEWEST_OLD_FEATURES: u8 = 1;
    const NEWEST_OLD_SWITCHES: u8 = 3;

    m.set_reg(Reg::Ax, REQUEST);
    m.set_reg(Reg::Bx, 0xFF00 | RETURN_CONFIGURATION);
    m.set_reg(Reg::Cx, 0x000F);
    if !m.bios_video() {
        m.set_flag(Flag::Carry, false);
        return;
    }

    let memory = m.reg(Reg::Cx) as u8;
    let features = (m.reg(Reg::Bx) >> 8) as u8;
    let switches = m.reg(Reg::Bx) as u8;
    let old = (memory as i8) < NEWEST_OLD_MEMORY as i8
        && (features as i8) <= NEWEST_OLD_FEATURES as i8
        && (switches as i8) <= NEWEST_OLD_SWITCHES as i8;
    m.set_flag(Flag::Carry, old);
}

/// Where the adapter's classification is recorded, as an offset within the
/// data the caller has addressable.
const ADAPTER_KIND: u32 = 0x6F8;

/// The classifications, in the order the original assigns them. Each is written
/// before the test that might replace it, so an early return leaves the last
/// one written -- the value is a running best guess and not a conclusion.
const KIND_DEFAULT: u8 = 4;
const KIND_MONOCHROME: u8 = 5;
const KIND_INTERMEDIATE: u8 = 3;
const KIND_BEST: u8 = 9;

/// The signature the best adapter's own ROM carries, at a fixed address.
const ROM_SIGNATURE_AT: u32 = 0xC_0039;
const ROM_SIGNATURE: [u16; 2] = [0x345A, 0x3934];

/// Original: MAJIK+0x02351 (0810:2351), entered by near call.
///
/// Work out which display adapter this is, and record it.
///
/// The classification is written *before* each test that might replace it, so
/// every early return leaves the last value written rather than a final answer.
/// That makes the recorded kind a running best guess: a machine that fails the
/// second test keeps the number the first test assigned, and nothing
/// distinguishes that from a machine the second test approved.
///
/// The best adapter is recognised two ways -- either the BIOS says so, or its
/// ROM carries a particular signature at a fixed address. The second exists
/// because some of these adapters answered the BIOS question wrongly.
pub fn classify_adapter_abi(m: &mut dyn Machine) {
    let base = m.data();
    m.write8(base + ADAPTER_KIND, KIND_DEFAULT);

    if (m.reg(Reg::Bx) >> 8) as u8 == 1 {
        m.write8(base + ADAPTER_KIND, KIND_MONOCHROME);
        return;
    }
    if port::display::classify_video_mode(m.reg(Reg::Cx) as u8) || m.reg(Reg::Bx) as u8 == 0 {
        return;
    }
    m.write8(base + ADAPTER_KIND, KIND_INTERMEDIATE);

    let known_best = display_is_supported(m)
        || (m.read16(ROM_SIGNATURE_AT) == ROM_SIGNATURE[0]
            && m.read16(ROM_SIGNATURE_AT + 2) == ROM_SIGNATURE[1]);
    if known_best {
        let base = m.data();
        m.write8(base + ADAPTER_KIND, KIND_BEST);
    }
}

/// Where the original video mode and equipment byte are kept so they can be put
/// back, and the value meaning "nothing saved yet".
const SAVED_MODE: u32 = 0x6FF;
const SAVED_EQUIPMENT: u32 = 0x700;
const NOTHING_SAVED: u8 = 0xFF;
/// A marker meaning the display is already in a state this game set up.
const ALREADY_SET_UP: u32 = 0x98;
const ALREADY_SET_UP_MARK: u8 = 0xA5;

/// The BIOS equipment byte, at the address the BIOS keeps it.
const EQUIPMENT: u32 = 0x410;
/// The two bits naming the display type, and the value meaning colour.
const DISPLAY_TYPE_MASK: u8 = 0xCF;
const DISPLAY_TYPE_COLOUR: u8 = 0x20;

/// Adapter kinds whose equipment byte is left alone.
const KINDS_LEFT_ALONE: [u8; 2] = [5, 7];

/// The request that reads the current video mode.
const READ_MODE: u16 = 0x0F00;

/// Original: MAJIK+0x01A0E (0810:1A0E), entered by near call, from 2 sites.
///
/// Remember the display's state so it can be put back, and tell the BIOS the
/// display is colour.
///
/// It refuses to run twice: the saved mode starts as all-ones and anything else
/// means a save already happened, so a second call does nothing and cannot
/// overwrite the state it is meant to preserve.
///
/// The marker check is the odder half. If the display already carries this
/// game's own mark, the saved mode is set to nought rather than to whatever the
/// BIOS reports -- so restoring afterwards puts the display into mode nought
/// and not back where it started. That is what the original does with a display
/// it believes it already owns.
///
/// Two adapter kinds keep their equipment byte. The rest are told the display
/// is colour whatever they actually are, which is how a monochrome-reporting
/// BIOS ends up drawing in colour.
pub fn save_display_state_abi(m: &mut dyn Machine) {
    let base = m.data();
    if m.read8(base + SAVED_MODE) != NOTHING_SAVED {
        return;
    }
    if m.read8(base + ALREADY_SET_UP) == ALREADY_SET_UP_MARK {
        m.write8(base + SAVED_MODE, 0);
        return;
    }

    m.set_reg(Reg::Ax, READ_MODE);
    m.bios_video();
    let mode = m.reg(Reg::Ax) as u8;
    m.write8(base + SAVED_MODE, mode);

    let equipment = m.read8(EQUIPMENT);
    m.write8(base + SAVED_EQUIPMENT, equipment);

    if KINDS_LEFT_ALONE.contains(&m.read8(base + ADAPTER_KIND)) {
        return;
    }
    m.write8(
        EQUIPMENT,
        (equipment & DISPLAY_TYPE_MASK) | DISPLAY_TYPE_COLOUR,
    );
}

/// Where the chosen colour and the palette live, as offsets within the
/// program's own data.
const CHOSEN_COLOUR: u32 = 0x2BA;
const PALETTE: u32 = 0x2E4;

/// Original: MAJIK+0x01532 (0810:1532), entered by far call, 3 times.
///
/// Choose the drawing colour.
///
/// A colour outside the range changes nothing at all -- not the recorded
/// colour, not the palette entry, and the driver is not told -- so an
/// out-of-range request is silently the previous colour rather than an error.
pub fn choose_colour_abi(m: &mut dyn Machine) {
    let requested = m.arg16(0);
    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);

    let entry = match port::display::choose_colour(requested) {
        port::display::ColourChoice::OutOfRange => return,
        port::display::ColourChoice::Black => 0,
        port::display::ColourChoice::FromPalette(n) => m.read8(base + PALETTE + u32::from(n)),
    };
    m.write8(base + CHOSEN_COLOUR, requested as u8);
    m.write8(base + PALETTE, entry);

    // Sign-extended before it is handed on, so a palette entry with its top bit
    // set reaches the driver as a negative word rather than a large one.
    let widened = i16::from(entry as i8) as u16;
    crate::shims::driver::dispatch_values(m, 0x1A, &[(Reg::Bx, widened), (Reg::Ax, 0xFFFF)]);
}

/// Where the chosen line style is recorded, and what is noted when one is
/// refused.
const CHOSEN_STYLE: u32 = 0x2D7;
const CHOSEN_STYLE_ARGUMENT: u32 = 0x2D9;
const BAD_STYLE_NOTE: u32 = 0x2AE;
const BAD_STYLE: u16 = 0xFFF5;

/// Original: MAJIK+0x013B1 (0810:13B1), entered by far call, twice.
///
/// Choose a line style.
///
/// A style outside the range is refused by leaving a note and changing nothing
/// -- not the recorded style, not the driver. So a caller that ignores the note
/// keeps drawing in whatever style was set before, and the refusal is only
/// visible to a caller that goes looking for it.
pub fn choose_style_abi(m: &mut dyn Machine) {
    let requested = m.arg16(0);
    let argument = m.arg16(1);
    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);

    if !port::display::style_is_valid(requested) {
        m.write16(base + BAD_STYLE_NOTE, BAD_STYLE);
        return;
    }
    m.write16(base + CHOSEN_STYLE, requested);
    m.write16(base + CHOSEN_STYLE_ARGUMENT, argument);
    crate::shims::driver::set_two_settings(m, requested, argument);
}

/// Where the chosen fill is recorded: the pattern, its argument and its variant.
const CHOSEN_FILL: u32 = 0x2D1;
const CHOSEN_FILL_ARGUMENT: u32 = 0x2D3;
const CHOSEN_FILL_VARIANT: u32 = 0x2D5;

/// Original: MAJIK+0x012FD (0810:12FD), entered by far call, twice.
///
/// Choose a fill pattern.
///
/// Refused the same way a style is: a note, and nothing else changed. The two
/// limits differ -- five patterns and four variants -- so a number valid as one
/// is not necessarily valid as the other, and the check has to be told which it
/// is looking at.
pub fn choose_fill_abi(m: &mut dyn Machine) {
    let fill = m.arg16(0);
    let argument = m.arg16(1);
    let variant = m.arg16(2);
    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);

    if !port::display::fill_is_valid(fill, variant) {
        m.write16(base + BAD_STYLE_NOTE, BAD_STYLE);
        return;
    }
    m.write16(base + CHOSEN_FILL, fill);
    m.write16(base + CHOSEN_FILL_ARGUMENT, argument);
    m.write16(base + CHOSEN_FILL_VARIANT, variant);
    crate::shims::driver::draw_recorded(m, fill, argument, variant);
}

/// Where the driver's size limits are found, and a word cleared on every call.
const LIMITS_POINTER: u32 = 0x292;
const LIMIT_WIDEST: u32 = 2;
const LIMIT_TALLEST: u32 = 4;
const CLEARED_ON_EVERY_CALL: u32 = 0x2F8;

/// Original: MAJIK+0x019B0 (0810:19B0), entered by far call, from 5 sites.
///
/// Draw a rectangle if it fits, and clear a word either way.
///
/// The clearing happens on both paths, so it is not a record of having drawn --
/// whatever it means, a refused rectangle clears it as thoroughly as a drawn
/// one. Only the drawing is conditional.
pub fn draw_rectangle_if_it_fits_abi(m: &mut dyn Machine) {
    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);
    let limits = base + u32::from(m.read16(base + LIMITS_POINTER));
    let (widest, tallest) = (
        m.read16(limits + LIMIT_WIDEST),
        m.read16(limits + LIMIT_TALLEST),
    );
    let (left, right, top, bottom) = (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));

    if port::display::rectangle_within(left, right, top, bottom, widest, tallest) {
        crate::shims::driver::draw_flagged_rectangle(m, left, right, top, bottom);
    }
    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);
    m.write16(base + CLEARED_ON_EVERY_CALL, 0);
}

/// Where the two text settings are recorded.
const TEXT_SETTING_FIRST: u32 = 0x2FA;
const TEXT_SETTING_SECOND: u32 = 0x2FC;

/// Original: MAJIK+0x017AB (0810:17AB), entered by far call, from 6 sites.
///
/// Choose how text is placed.
///
/// Refused with a note like the other choosers, but the range is checked signed
/// where theirs are unsigned -- so this one has a lower bound that can actually
/// be crossed. A negative setting is rejected for being negative rather than
/// for being enormous.
pub fn choose_text_placement_abi(m: &mut dyn Machine) {
    let first = m.arg16(0);
    let second = m.arg16(1);
    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);

    if !port::display::text_settings_are_valid(first as i16, second as i16) {
        m.write16(base + BAD_STYLE_NOTE, BAD_STYLE);
        return;
    }
    m.write16(base + TEXT_SETTING_FIRST, first);
    m.write16(base + TEXT_SETTING_SECOND, second);
    crate::shims::driver::driver_two_bytes(m, first, second);
}

/// The style number that means "the pattern the caller supplied", and where
/// that pattern is kept. Eight bytes, one per row of an eight-by-eight tile.
const USER_STYLE: u16 = 0x0C;
const USER_PATTERN: u32 = 0x2DB;
const USER_PATTERN_BYTES: u32 = 8;

/// Original: MAJIK+0x01402 (0810:1402), entered by far call.
///
/// Install a fill pattern of the caller's own.
///
/// The colour is checked against what the driver says it supports rather than
/// against a constant, so this is the one range check in the program that
/// depends on the hardware. A colour the driver cannot show is refused with the
/// same note the fixed styles use.
///
/// The style is then recorded as the user one whatever was set before, so
/// installing a pattern also selects it -- there is no way to supply a pattern
/// without switching to it.
pub fn install_fill_pattern_abi(m: &mut dyn Machine) {
    let requested = m.arg16(2);
    let supported = crate::shims::driver::read_driver_value(m);
    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);

    if supported < requested {
        m.write16(base + BAD_STYLE_NOTE, BAD_STYLE);
        return;
    }
    m.write16(base + CHOSEN_STYLE, USER_STYLE);
    m.write16(base + CHOSEN_STYLE_ARGUMENT, requested);

    let pattern = m.ref_arg(0);
    let from = m.bytes_of(pattern);
    for i in 0..USER_PATTERN_BYTES {
        let byte = m.read8(from + i);
        m.write8(base + USER_PATTERN + i, byte);
    }
    crate::shims::driver::draw_fixed_style(m, pattern, requested);
}

/// An image header: its width, then its height.
const IMAGE_WIDTH: u32 = 0;
const IMAGE_HEIGHT: u32 = 2;
/// Where drawing is offset from, as offsets within the program's data.
const ORIGIN_X: u32 = 0x2C7;
const ORIGIN_Y: u32 = 0x2C9;

/// Original: MAJIK+0x016BC (0810:16BC), entered by far call, 1,312 times from
/// 22 sites.
///
/// Draw an image, shortened if it would run off the bottom.
///
/// The clipping is done by *editing the image's own header* -- the height is
/// overwritten before the draw and put back after -- so an image drawn near the
/// bottom is temporarily a different image. Anything that read the header
/// during the draw would see the clipped height.
///
/// Only the height is clipped. Width is checked and the whole draw refused if
/// it would overflow, so an image too wide is not drawn at all while one too
/// tall is drawn short. That asymmetry is the behaviour, not an oversight to
/// even out.
///
/// One of the four guards is dead: the original tests the clipped height with a
/// `jb` immediately after an `or`, and `or` always clears carry, so that branch
/// can never be taken. Reproduced by omission, and noted rather than silently
/// left out.
pub fn draw_clipped_image_abi(m: &mut dyn Machine) {
    let (x, y) = (m.arg16(0), m.arg16(1));
    let header = m.ref_arg(2);
    let flags = m.arg16(4);
    draw_clipped_image_at(m, x, y, header, flags);
}

pub fn draw_clipped_image_at(
    m: &mut dyn Machine,
    x: u16,
    y: u16,
    header: crate::shims::machine::Ref,
    flags: u16,
) {
    let at = m.bytes_of(header);
    let width = m.read16(at + IMAGE_WIDTH);
    let full_height = m.read16(at + IMAGE_HEIGHT);

    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);
    let limits = base + u32::from(m.read16(base + LIMITS_POINTER));
    let (widest, tallest) = (
        m.read16(limits + LIMIT_WIDEST),
        m.read16(limits + LIMIT_TALLEST),
    );
    let (origin_x, origin_y) = (m.read16(base + ORIGIN_X), m.read16(base + ORIGIN_Y));

    let placed_x = x.wrapping_add(origin_x);
    let placed_y = y.wrapping_add(origin_y);
    let room = tallest.wrapping_sub(placed_y);
    let height = room.min(full_height);

    if placed_x.wrapping_add(width) > widest || (placed_x as i16) < 0 || (placed_y as i16) < 0 {
        return;
    }

    m.write16(at + IMAGE_HEIGHT, height);
    crate::shims::driver::draw_buffer(m, x, y, header, flags);
    m.write16(at + IMAGE_HEIGHT, full_height);
}

/// Where the drawing window is recorded: near corner, far corner, and a flag.
const WINDOW_LEFT: u32 = 0x2C7;
const WINDOW_TOP: u32 = 0x2C9;
const WINDOW_RIGHT: u32 = 0x2CB;
const WINDOW_BOTTOM: u32 = 0x2CD;
const WINDOW_FLAG: u32 = 0x2CF;

/// Original: MAJIK+0x010B5 (0810:10B5), entered by far call.
///
/// Set the drawing window: check it, record it, frame it, and go to its origin.
///
/// The move afterwards is to nought and nought *in the new window*, which is
/// the whole reason it is there -- the origin the window just established is
/// not where the drawing position was, so without the move the next thing drawn
/// would land relative to the old one.
///
/// A refused window changes nothing and leaves the same note the other choosers
/// leave, so a caller that ignores it keeps drawing in the previous window.
pub fn set_drawing_window_abi(m: &mut dyn Machine) {
    let (left, top) = (m.arg16(0), m.arg16(1));
    let (right, bottom) = (m.arg16(2), m.arg16(3));
    let flag = m.arg16(4);

    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);
    let limits = base + u32::from(m.read16(base + LIMITS_POINTER));
    let (widest, tallest) = (
        m.read16(limits + LIMIT_WIDEST),
        m.read16(limits + LIMIT_TALLEST),
    );

    if !port::display::window_is_valid(left as i16, top as i16, right, bottom, widest, tallest) {
        m.write16(base + BAD_STYLE_NOTE, BAD_STYLE);
        return;
    }
    for (offset, value) in [
        (WINDOW_LEFT, left),
        (WINDOW_TOP, top),
        (WINDOW_RIGHT, right),
        (WINDOW_BOTTOM, bottom),
        (WINDOW_FLAG, flag),
    ] {
        m.write16(base + offset, value);
    }
    crate::shims::driver::draw_rectangle_variant(m, left, top, right, bottom, flag);
    crate::shims::turbo_c::move_to(m, 0, 0);
}

/// The palette as the driver is given it: a length byte, sixteen entries, and a
/// trailing byte taken from elsewhere.
const PALETTE_WITH_LENGTH: u32 = 0x2E3;
const PALETTE_BLOCK_BYTES: u32 = 0x11;
const PALETTE_TRAILER: u32 = 0x2C3;
/// Whether a palette may be installed at all.
const PALETTE_ENABLED: u32 = 0x2C1;
/// The most entries that will be taken, however many are offered.
const MOST_PALETTE_ENTRIES: u8 = 0x10;

/// Original: MAJIK+0x01586 (0810:1586), entered by far call.
///
/// Install a palette.
///
/// Entries are copied only if they are *positive* -- the test is signed against
/// all-ones -- so an entry with its top bit set leaves the existing colour in
/// place. That is how a caller says "leave this one alone" without a separate
/// mechanism, and it means a palette is a set of changes rather than a
/// replacement.
///
/// More entries than sixteen are silently ignored rather than refused, and a
/// palette whose first entry is the leave-alone marker also skips resetting the
/// chosen colour -- two different meanings for the same byte, depending where
/// it sits.
pub fn install_palette_abi(m: &mut dyn Machine) {
    let palette = m.ref_arg(0);
    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);
    if m.read16(base + PALETTE_ENABLED) == 0 {
        return;
    }

    const LEAVE_ALONE: u8 = 0xFF;
    let at = m.bytes_of(palette);
    let count = m.read8(at).min(MOST_PALETTE_ENTRIES);
    for i in 0..u32::from(count) {
        let entry = m.read8(at + 1 + i);
        if entry as i8 > -1 {
            m.write8(base + PALETTE + i, entry);
        }
    }
    if m.read8(at + 1) != LEAVE_ALONE {
        m.write8(base + CHOSEN_COLOUR, 0);
    }

    // The driver is handed a copy with a different trailing byte, so the
    // palette it sees is not the one that was recorded.
    let buffer = m.scratch(PALETTE_BLOCK_BYTES as u16 + 1);
    let into = m.bytes_of(buffer);
    for i in 0..PALETTE_BLOCK_BYTES {
        let byte = m.read8(base + PALETTE_WITH_LENGTH + i);
        m.write8(into + i, byte);
    }
    let trailer = m.read8(base + PALETTE_TRAILER);
    m.write8(into + PALETTE_BLOCK_BYTES, trailer);

    let stepped = m.ref_plus(buffer, 1);
    m.set_buffer(stepped);
    crate::shims::driver::dispatch_values(m, 0x1C, &[]);
}

/// The presentation state, as load-image offsets.
const RUN_LIMIT: u32 = 0x5_22EB;
const RUN_HEIGHT_SOURCE: u32 = 0x5_22E9;
const RUN_COLUMN_STEP: u32 = 0x5_22CB;
const RUN_SPACING: u32 = 0x5_22D3;
/// The image drawn repeatedly, and the height the map is allowed.
const RUN_IMAGE: u32 = 0x4_0670;
const MAP_HEIGHT_LIMIT: u32 = 0x4_057E;

/// The value the limit is stretched from, and to. Two bare numbers in the
/// original, and the stretch happens only when they match exactly.
const NARROW_LIMIT: u16 = 0x35;
const WIDE_LIMIT: u16 = 0x3E;
/// The offset added after halving, before scaling.
const RUN_ROW_OFFSET: u16 = 5;

/// Original: MAJIK+0x0774E (0F5E:026E), entered by far call, 9 times from 7
/// sites.
///
/// Draw a run of the same image across the screen.
///
/// The run's length is stretched -- from one particular value to another -- but
/// only when the map is *not* taller than the column asked for and the stored
/// limit is exactly the narrow one. Two conditions and an equality rather than
/// a range, so the stretch is a special case for one configuration and not a
/// general rule.
///
/// The step between images is the same number that offsets the first one, so
/// the run is evenly spaced from the left edge rather than centred.
pub fn draw_image_run_abi(m: &mut dyn Machine) {
    let (column, row) = (m.arg16(0), m.arg16(1));

    let mut limit = m.read16(m.image(RUN_LIMIT));
    if m.read16(m.image(MAP_HEIGHT_LIMIT)) as i16 <= column as i16 && limit == NARROW_LIMIT {
        limit = WIDE_LIMIT;
    }

    let halved = (m.read16(m.image(RUN_HEIGHT_SOURCE)) as i16 / 2) as u16;
    let y = halved.wrapping_add(RUN_ROW_OFFSET).wrapping_mul(row);
    let spacing = m.read16(m.image(RUN_SPACING));
    let start = m
        .read16(m.image(RUN_COLUMN_STEP))
        .wrapping_mul(column)
        .wrapping_add(spacing);
    let picture = m.read_ref(m.image(RUN_IMAGE));

    let mut drawn: u16 = 0;
    while (column.wrapping_mul(2).wrapping_add(drawn) as i16) < limit as i16 {
        let x = start.wrapping_add(spacing.wrapping_mul(drawn));
        draw_clipped_image_at(m, x, y, picture, 0);
        drawn = drawn.wrapping_add(1);
    }
    m.set_reg(Reg::Ax, 0);
}

/// Where the graphics driver parks BP across a BIOS call, in its own data.
const DRIVER_SAVED_BP: u32 = 0x5_33F1;

/// Original: MAJIK+0x4003 (0810:4003), entered by far call.
///
/// Ask the BIOS for video, from inside the graphics driver.
///
/// The driver saves BP in its own data rather than on the stack, because a BIOS
/// that clobbers BP would otherwise take the frame with it. Everything else the
/// convention calls scratch is left as the BIOS returned it -- that is the
/// point of the wrapper, which passes a request through untouched.
pub fn driver_bios_video_abi(m: &mut dyn Machine) {
    let slot = m.image(DRIVER_SAVED_BP);
    let saved = m.reg(Reg::Bp);
    m.write16(slot, saved);
    m.bios_video();
    let restored = m.read16(slot);
    m.set_reg(Reg::Bp, restored);
}

/// The text window the driver keeps, as four bytes: left, top, right, bottom.
const TEXT_WINDOW: u32 = 0x5_33E0;
const EDGE_LEFT: u32 = 0;
const EDGE_TOP: u32 = 1;
const EDGE_RIGHT: u32 = 2;
const EDGE_BOTTOM: u32 = 3;
/// Asking the BIOS to move the cursor, on the first page.
const SET_CURSOR: u16 = 2;
const FIRST_PAGE: u16 = 0;
const BIOS_VIDEO: u32 = 0x0_4003;

/// Original: MAJIK+0x3EDF1 (46EF:0001), entered by far call.
///
/// Move the text cursor, counting from the corner of the text window rather
/// than the corner of the screen.
///
/// A position outside the window is dropped rather than clamped or reported --
/// the cursor simply stays where it was. Everything is done in single bytes and
/// compared unsigned, so a column of zero wraps to 255 and is dropped by the
/// same test that catches a column past the right edge.
pub fn move_text_cursor_abi(m: &mut dyn Machine) {
    let window = m.image(TEXT_WINDOW);
    let left = m.read8(window + EDGE_LEFT);
    let top = m.read8(window + EDGE_TOP);
    let right = m.read8(window + EDGE_RIGHT);
    let bottom = m.read8(window + EDGE_BOTTOM);

    let row = (m.arg16(1) as u8).wrapping_sub(1).wrapping_add(top);
    let column = (m.arg16(0) as u8).wrapping_sub(1).wrapping_add(left);
    if top > row || bottom < row || left > column || right < column {
        return;
    }

    // The original leaves the last byte it compared in AL and clears only the
    // high half of BX, so the request is built on top of that rather than from
    // nothing.
    m.set_reg(Reg::Ax, (SET_CURSOR << 8) | u16::from(right));
    let page = m.reg(Reg::Bx) & 0x00FF | (FIRST_PAGE << 8);
    m.set_reg(Reg::Bx, page);
    m.set_reg(Reg::Dx, (u16::from(row) << 8) | u16::from(column));
    let target = m.ref_at(m.image(BIOS_VIDEO));
    m.call_with(target, &[]);
}

// ---------------------------------------------------------------------------
// The graphics set-up the game runs once per session.
// ---------------------------------------------------------------------------

/// The block the set-up loads as its data segment, as a load-image offset.
/// Everything named as an offset within it comes from the
/// `mov ax, 0x59A4; mov ds, ax` at MAJIK+0x36264.
const GAME_DATA: u32 = 0x5_1940;

/// The strings the set-up hands around, as offsets within [`GAME_DATA`].
/// Each is quoted from the binary beside its name.
const DRIVER_PATH: u16 = 0x9AF; // ".."
const GRAPHICS_ERROR_FORMAT: u16 = 0x9B2; // "graphics error: %s\n"
const MODES_REQUIRED: u16 = 0x9C6; // "You must use CGA or VGA 640x480 or EGA HIRES\n"
const CGA_NAME: u16 = 0x9F4; // "CGA"
const WIDTH_SAMPLE: u16 = 0x9F6; // "A"
const CGA_COLOUR_QUESTION: u16 = 0x9F8; // "turn on CGA color?(y/n)\n"
const NAME_FORMAT: u16 = 0xA11; // "%s"
const CGA_COLOUR_TILES: u16 = 0xA14; // "cga"
const CGA_MONO_TILES: u16 = 0xA18; // "cgah"
const EGAVGA_NAME: u16 = 0xA1D; // "EGAVGA"
const EGA_TILES: u16 = 0xA24; // "ega"
const VGA_TILES: u16 = 0xA28; // "vga"
const TILE_SUFFIX: u16 = 0xA2C; // "terr"
const MODE_UNAVAILABLE: u16 = 0xA31; // " graphics mode is unavailable!"
const MODES_SUPPORTED: u16 = 0xA50; // " VGA STD (640x480), EGA HIRES and CGA only"
/// The buffer the chosen tile-set name is formatted into.
const MODE_NAME: u16 = 0x134;

/// Where the tile file's name is assembled: a static buffer in its own block,
/// spelled 0x571F:0006 by the original under the 0x810 load base.
const TILE_FILE_BLOCK: u32 = 0x4_F0F0;
const TILE_FILE_NAME: u16 = 6;

/// The machine-speed class, picked from how many timer ticks five fixed spins
/// took. The classes are the original's own steps, not a scale of ours.
const MACHINE_PACE: u32 = 0x5_195C;
/// Characters allowed on a text line, narrowed only by the CGA colour path;
/// strings.rs reads this address as LINE_LIMIT.
const LINE_LIMIT: u32 = 0x5_194C;
/// panel.rs reads this address as PANEL_GAP; set on the CGA path only.
const PANEL_GAP: u32 = 0x5_194E;
/// Three colour words glyph.rs layers glyphs with (LAYER_COLOURS there);
/// written on the CGA paths only.
const LAYER_COLOURS: u32 = 0x5_195E;

/// The box the map view is drawn in, handed to the box drawer as left,
/// right, top, bottom.
const VIEW_LEFT: u32 = 0x5_1A68;
const VIEW_TOP: u32 = 0x5_1A6A;
const VIEW_RIGHT: u32 = 0x5_1A6C;
const VIEW_BOTTOM: u32 = 0x5_1A6E;
/// Where the loading loop parks the tile buffer it has just been handed; the
/// last one loaded is what remains visible afterwards.
const LOADED_PICTURE: u32 = 0x5_1A70;

/// The video class the rest of the presentation dispatches on: 0 for CGA
/// mono, 1 for EGA or VGA, 2 for CGA colour. Other modules read it under the
/// names DETAIL (glyph.rs), BORDER_STYLE (bgi.rs) and DOUBLED_STYLE
/// (strings.rs).
const VIDEO_CLASS: u32 = 0x5_22B1;
/// The six tile images read from the tile file, far pointers spelled the way
/// the allocator answered them. bgi.rs draws from them as RUBBLE_IMAGES.
const TILE_IMAGES: u32 = 0x5_22B3;
const TILE_COUNT: u16 = 6;
const TILE_POINTER_STRIDE: u32 = 4;

/// The tile step across a row and down a column: [`RUN_COLUMN_STEP`] above,
/// STEP_ACROSS and STEP_DOWN elsewhere.
const STEP_ACROSS: u32 = 0x5_22CB;
const STEP_DOWN: u32 = 0x5_22E3;
/// How many squares a region spans; REGION_SQUARES in strings.rs.
const REGION_SQUARES: u32 = 0x5_22CD;
/// The width of a character, measured from "A" and widened by one.
const CHAR_WIDTH: u32 = 0x5_22D5;
/// The colour scheme, one word each. The named ones match map.rs
/// (RING_COLOUR) and bgi.rs (INNER/TEXT/SECOND/THIRD); the two blanked ones
/// have not been seen read by anything ported yet, so they are named only for
/// being cleared here.
const BLANKED_COLOUR_LOW: u32 = 0x5_22D7;
const RING_COLOUR: u32 = 0x5_22D9;
const INNER_COLOUR: u32 = 0x5_22DB;
const TEXT_COLOUR: u32 = 0x5_22DD;
const SECOND_COLOUR: u32 = 0x5_22E1;
const BLANKED_COLOUR_HIGH: u32 = 0x5_22E7;
const THIRD_COLOUR: u32 = 0x5_22ED;

/// The two screen captures and the region buffer, in the block other modules
/// already name: the tile-sized wipe image (WIPE_IMAGE in map.rs), the run
/// image [`RUN_IMAGE`] above (WIPE_TILE in strings.rs), and the region buffer
/// (REGION_BUFFER in strings.rs). Far pointers, low word first.
const WIPE_IMAGE: u32 = 0x4_0680;
const REGION_BUFFER: u32 = 0x4_0674;

/// The graphics library's entry points, as offsets in the block at the start
/// of the image. Named for what each visibly does at its call sites here;
/// initgraph, graphresult and their siblings are what they are in any
/// Turbo C program.
const LIBRARY: u32 = 0x0_0000;
const INIT_GRAPHICS: u16 = 0x0B29;
const GRAPHICS_RESULT: u16 = 0x04CD; // ported as take_pending_word
const GRAPHICS_ERROR_TEXT: u16 = 0x0357; // jump table inside: true split only
const SET_GRAPH_MODE: u16 = 0x0F28;
const CURRENT_GRAPH_MODE: u16 = 0x0FAE; // ported as pending_word_source
const NAME_OF_DRIVER: u16 = 0x123F; // ported as current_table_entry
const PLACE_TEXT: u16 = 0x17AB; // ported as choose_text_placement
const DRAW_BOX: u16 = 0x19B0; // ported as draw_rectangle_if_it_fits
const TEXT_STYLE: u16 = 0x17EC;
/// A guess from its single argument and its place in the sequence: which page
/// drawing lands on. Emulated either way.
const DRAWING_PAGE: u16 = 0x1B97;
const CLEAR_VIEW: u16 = 0x109D; // ported as begin_drawing
const DRAW_SETTING: u16 = 0x1F02; // ported as set_driver_setting
const IMAGE_BYTES: u16 = 0x168B; // imagesize
const CAPTURE_IMAGE: u16 = 0x220C; // getimage, ported as measure_rectangle
const MEASURE_STRING: u16 = 0x217D; // ported as draw_string; answers a width
const PUT_STRING_AT: u16 = 0x20D0; // ported as draw_string_at

/// The runtime routines reached by far call, each at its true
/// segment:offset split so a rebased CS cannot mislead anything with a
/// table inside.
const CLOCK_BLOCK: u32 = 0x3_EC30;
const CLOCK: u16 = 0xA; // ported as elapsed_ticks
const PRINT_BLOCK: u32 = 0x3_DCC0;
const PRINT: u16 = 0x7;
const EXIT_BLOCK: u32 = 0x3_C300;
const EXIT: u16 = 0x16;
const ALLOC_BLOCK: u32 = 0x3_C390;
const WORD_ALLOC: u16 = 0x9;
const LONG_ALLOC: u16 = 0x22D;
const OPEN_BLOCK: u32 = 0x3_CBD0;
const OPEN: u16 = 0x50;
const CLOSE_BLOCK: u32 = 0x3_D450;
const CLOSE: u16 = 0x3;
const READ_BLOCK: u32 = 0x3_D540;
const READ: u16 = 0x8;
const CONSOLE_KEY_BLOCK: u32 = 0x3_EAE0;
const CONSOLE_KEY: u16 = 0x3;
const KEY_BLOCK: u32 = 0x0_41D0;
const FOLDED_KEY: u16 = 0x3114; // ported as read_key
const STRING_BLOCK: u32 = 0x1_BBC0;
const COPY_STRING: u16 = 0x1498; // ported
const CONCATENATE: u16 = 0x14CA; // ported
const STRINGS_DIFFER: u16 = 0x152B; // ported
const FORMAT_BLOCK: u32 = 0x3_F4A0;
const FORMAT: u16 = 0x43; // ported as format_into_string
/// The two siblings in the set-up's own segment: the CGA colour screen
/// arrangement, and the per-mode screen arrangement that also loads the
/// picture files.
const OWN_BLOCK: u32 = 0x3_6250;
const CGA_COLOUR_SCREEN: u16 = 0x1FAA;
const MODE_SCREEN: u16 = 0x2186;

/// The original's own spin bound, and what one spin loop costs: `xor` and
/// `jmp` in, then `cmp` and `jb` once per count plus a final pair, and `inc`
/// once per count.
const DELAY_SPINS: u64 = 0xC350;
const DELAY_LOOP_COST: u64 = 2 + 3 * DELAY_SPINS + 2;
const DELAY_LOOPS: u64 = 5;

/// The pace classes, each from the tick delta that picks it.
const PACE_STEPS: [(u16, u16); 5] = [(0x14, 0x14), (0x10, 0x11), (0xC, 5), (7, 3), (3, 2)];
const SLOWEST_PACE: u16 = 1;

/// Opening the tile file the way the original spells it: Turbo C's
/// O_RDWR|O_BINARY, with owner read and write permission bits.
const OPEN_READ_WRITE_BINARY: u16 = 0x8004;
const OWNER_READ_WRITE: u16 = 0x0180;
const NO_HANDLE: u16 = 0xFFFF;

/// Flush what has accrued, then make the far call. Every call flushes first
/// so each callee runs at the same point on the clock as it does under the
/// emulated original -- a callee is entitled to read that clock.
fn call_paced(
    m: &mut dyn Machine,
    pending: &mut u64,
    block: u32,
    offset: u16,
    arguments: &[u16],
) -> u16 {
    m.spend_instructions(*pending);
    *pending = 0;
    let target = m.ref_within(block, offset);
    m.call_with(target, arguments)
}

/// The low and high words of a far pointer, as the stack convention wants
/// them: offset first.
fn words_of(reference: crate::shims::machine::Ref) -> (u16, u16) {
    let raw = reference.raw();
    (raw as u16, (raw >> 16) as u16)
}

/// Original: MAJIK+0x3625B (3E35:000B), entered by far call, 539
/// instructions, once per session from either boot path.
///
/// Set the screen up and load the artwork: measure the machine's speed with
/// five fixed spins between two tick reads, start the graphics library,
/// classify the driver it detected -- CGA asks its colour question, EGAVGA
/// picks metrics by mode -- then assemble the tile file's name ("cga",
/// "cgah", "ega" or "vga" plus "terr"), read the six tile images out of it,
/// capture the two erase images off the cleared screen, and allocate the
/// region buffer.
///
/// The spins are charged *between* the tick reads with `spend_instructions`,
/// and every call is made through [`call_paced`], so each callee and both
/// reads sit at exactly the clock position they have under the emulated
/// original; the remainder is declared with `set_cost` at the end. Those
/// spins are most of what this function weighs, and they are the reason it
/// was worth porting.
///
/// Two blocking reads sit on paths a working installation never takes, and a
/// port cannot park inside a callee the way the original does. Both are
/// taken only when a key is already queued; arriving with none asks the
/// whole call to be re-entered, which would repeat set-up work the original
/// did once. The harness's machine reports a VGA and ships the tile files,
/// so neither path runs under any gate -- they are written from the
/// disassembly and unchecked, like every uncovered path.
pub fn set_up_graphics_abi(m: &mut dyn Machine) {
    let mut pending: u64 = 0;

    // push bp; mov; sub; push si; push di; push ds; mov ax; mov ds; lcall.
    pending += 9;
    let first_read = call_paced(m, &mut pending, CLOCK_BLOCK, CLOCK, &[]);

    // The two stores after the read, five spins, and the second read's lcall.
    pending += 2 + DELAY_LOOPS * DELAY_LOOP_COST + 1;
    let second_read = call_paced(m, &mut pending, CLOCK_BLOCK, CLOCK, &[]);

    // The low words are all the original compares: mov, mov, mov, sub.
    pending += 4;
    let ticks_taken = second_read.wrapping_sub(first_read);
    let mut pace = SLOWEST_PACE;
    // Each class tried costs its cmp and jb; a hit adds its mov and jmp, and
    // falling out of the bottom adds only the last mov.
    let mut matched = false;
    for (threshold, class) in PACE_STEPS {
        pending += 2;
        if ticks_taken >= threshold {
            pace = class;
            pending += 2;
            matched = true;
            break;
        }
    }
    if !matched {
        pending += 1;
    }
    m.write16(m.image(MACHINE_PACE), pace);

    // The move of the detect request, eight pushes and moves, and the lcall.
    // The driver and mode words live in the caller's dead stack in the
    // original, so scratch is the same kind of place; only the detect request
    // is initialised, exactly as there.
    pending += 11;
    let request = m.scratch(4);
    const DETECT: u16 = 0;
    m.write16(m.bytes_of(request), DETECT);
    let (driver_low, driver_high) = words_of(request);
    let (mode_low, mode_high) = words_of(m.ref_plus(request, 2));
    let (path_low, path_high) = words_of(m.ref_within(GAME_DATA, DRIVER_PATH));
    call_paced(
        m,
        &mut pending,
        LIBRARY,
        INIT_GRAPHICS,
        &[
            driver_low,
            driver_high,
            mode_low,
            mode_high,
            path_low,
            path_high,
        ],
    );

    // add sp and the lcall.
    pending += 2;
    let fault = call_paced(m, &mut pending, LIBRARY, GRAPHICS_RESULT, &[]);
    // mov, or, je.
    pending += 3;
    if fault != 0 {
        // The refusal: name the error, name the requirement, leave. Nothing
        // returns from the exit, so neither does this.
        pending += 2;
        let message_low = call_paced(m, &mut pending, LIBRARY, GRAPHICS_ERROR_TEXT, &[fault]);
        let message_high = m.reg(Reg::Dx);
        pending += 7;
        let (format_low, format_high) = words_of(m.ref_within(GAME_DATA, GRAPHICS_ERROR_FORMAT));
        call_paced(
            m,
            &mut pending,
            PRINT_BLOCK,
            PRINT,
            &[format_low, format_high, message_low, message_high],
        );
        pending += 5;
        let (required_low, required_high) = words_of(m.ref_within(GAME_DATA, MODES_REQUIRED));
        call_paced(
            m,
            &mut pending,
            PRINT_BLOCK,
            PRINT,
            &[required_low, required_high],
        );
        pending += 5;
        call_paced(m, &mut pending, EXIT_BLOCK, EXIT, &[1]);
        return;
    }

    // The name's lcall, where the taken je lands.
    pending += 1;
    let name_low = call_paced(m, &mut pending, LIBRARY, NAME_OF_DRIVER, &[]);
    let name_high = m.reg(Reg::Dx);

    // Two moves of the literal, two stores, four pushes, lcall.
    pending += 9;
    let (cga_low, cga_high) = words_of(m.ref_within(GAME_DATA, CGA_NAME));
    let differs_from_cga = call_paced(
        m,
        &mut pending,
        STRING_BLOCK,
        STRINGS_DIFFER,
        &[name_low, name_high, cga_low, cga_high],
    );
    // add sp, or, je.
    pending += 3;
    if differs_from_cga == 0 {
        // The CGA colour question. The prompt has to go out before the key
        // can be waited for, which is why a bare arrival here re-runs the
        // set-up: the original parks inside its reader, which a port cannot.
        pending += 5;
        m.write16(m.image(PANEL_GAP), 1);
        let (ask_low, ask_high) = words_of(m.ref_within(GAME_DATA, CGA_COLOUR_QUESTION));
        call_paced(m, &mut pending, PRINT_BLOCK, PRINT, &[ask_low, ask_high]);

        // pop, pop, then the reader -- called only with its key already
        // queued, since a callee that blocks cannot be returned from.
        pending += 3;
        if !m.key_waiting() {
            let _ = m.take_key();
            return;
        }
        let key = call_paced(m, &mut pending, KEY_BLOCK, FOLDED_KEY, &[]);

        // cmp, jne.
        pending += 2;
        if key == u16::from(b'y') {
            // Colour on: the narrow line, the colour screen arrangement, and
            // the "cga" tile set.
            pending += 4;
            m.write16(m.image(LINE_LIMIT), 0x23);
            const FIRST_MODE: u16 = 0;
            call_paced(m, &mut pending, LIBRARY, SET_GRAPH_MODE, &[FIRST_MODE]);
            pending += 11;
            m.write16(m.image(VIEW_LEFT), 0x11);
            m.write16(m.image(VIEW_RIGHT), 0x72);
            m.write16(m.image(VIEW_TOP), 0xA);
            m.write16(m.image(VIEW_BOTTOM), 0x2C);
            m.write16(m.image(VIDEO_CLASS), 2);
            m.write16(m.image(RUN_LIMIT), 0x4E);
            m.write16(m.image(REGION_SQUARES), 0x23);
            m.write16(m.image(STEP_DOWN), 9);
            m.write16(m.image(STEP_ACROSS), 9);
            call_paced(m, &mut pending, OWN_BLOCK, CGA_COLOUR_SCREEN, &[]);
            pending += 10;
            let (dest_low, dest_high) = words_of(m.ref_within(GAME_DATA, MODE_NAME));
            let (fmt_low, fmt_high) = words_of(m.ref_within(GAME_DATA, NAME_FORMAT));
            let (set_low, set_high) = words_of(m.ref_within(GAME_DATA, CGA_COLOUR_TILES));
            call_paced(
                m,
                &mut pending,
                FORMAT_BLOCK,
                FORMAT,
                &[dest_low, dest_high, fmt_low, fmt_high, set_low, set_high],
            );
            pending += 4;
            m.write16(m.image(LAYER_COLOURS), 3);
            m.write16(m.image(LAYER_COLOURS + 2), 2);
        } else {
            // Colour off: the "cgah" tile set on a wider grid.
            pending += 19;
            m.write16(m.image(VIEW_LEFT), 0x12);
            m.write16(m.image(VIEW_RIGHT), 0x30);
            m.write16(m.image(VIEW_TOP), 0xA);
            m.write16(m.image(VIEW_BOTTOM), 0x2C);
            m.write16(m.image(RUN_LIMIT), 0x35);
            m.write16(m.image(REGION_SQUARES), 0x1E);
            m.write16(m.image(STEP_DOWN), 9);
            m.write16(m.image(STEP_ACROSS), 0x15);
            m.write16(m.image(VIDEO_CLASS), 0);
            let (dest_low, dest_high) = words_of(m.ref_within(GAME_DATA, MODE_NAME));
            let (fmt_low, fmt_high) = words_of(m.ref_within(GAME_DATA, NAME_FORMAT));
            let (set_low, set_high) = words_of(m.ref_within(GAME_DATA, CGA_MONO_TILES));
            call_paced(
                m,
                &mut pending,
                FORMAT_BLOCK,
                FORMAT,
                &[dest_low, dest_high, fmt_low, fmt_high, set_low, set_high],
            );
            pending += 3;
            m.write16(m.image(LAYER_COLOURS), 1);
            m.write16(m.image(LAYER_COLOURS + 2), 1);
        }
        pending += 2;
        m.write16(m.image(LAYER_COLOURS + 4), 1);
        call_paced(m, &mut pending, OWN_BLOCK, MODE_SCREEN, &[]);
        pending += 7;
        m.write16(m.image(INNER_COLOUR), 0);
        m.write16(m.image(SECOND_COLOUR), 0);
        m.write16(m.image(RING_COLOUR), 0);
        m.write16(m.image(THIRD_COLOUR), 0);
        m.write16(m.image(TEXT_COLOUR), 3);
        m.write16(m.image(BLANKED_COLOUR_HIGH), 0);
        m.write16(m.image(BLANKED_COLOUR_LOW), 0);
    } else {
        // The jmp past the whole question.
        pending += 1;
    }

    // The EGAVGA comparison: two stores, four pushes, lcall.
    pending += 7;
    let (egavga_low, egavga_high) = words_of(m.ref_within(GAME_DATA, EGAVGA_NAME));
    let differs_from_egavga = call_paced(
        m,
        &mut pending,
        STRING_BLOCK,
        STRINGS_DIFFER,
        &[name_low, name_high, egavga_low, egavga_high],
    );
    // add sp, or, je.
    pending += 3;
    if differs_from_egavga == 0 {
        pending += 5;
        m.write16(m.image(VIDEO_CLASS), 1);
        m.write16(m.image(VIEW_LEFT), 0x11);
        m.write16(m.image(VIEW_RIGHT), 0x30);
        m.write16(m.image(VIEW_TOP), 6);
        let mode = call_paced(m, &mut pending, LIBRARY, CURRENT_GRAPH_MODE, &[]);

        // The chain of comparisons the original spends deciding the bottom
        // edge, counted past the two moves it starts with: mode one is
        // recognised after one test, mode nought after two, and everything
        // past one falls all the way through with no jmp after its store.
        let (edge, chain) = match mode {
            1 => (0xF, 4),
            0 => (0xF, 6),
            _ => (0xA, 9),
        };
        pending += 2 + chain;
        m.write16(m.image(VIEW_BOTTOM), edge);

        // or, jne.
        pending += 2;
        if mode == 0 {
            // The low EGA mode keeps whatever tile name was there and skips
            // the screen arrangement: seven stores and the jmp out.
            pending += 8;
            m.write16(m.image(INNER_COLOUR), 0);
            m.write16(m.image(SECOND_COLOUR), 0);
            m.write16(m.image(RING_COLOUR), 0);
            m.write16(m.image(THIRD_COLOUR), 0);
            m.write16(m.image(TEXT_COLOUR), 1);
            m.write16(m.image(BLANKED_COLOUR_HIGH), 0);
            m.write16(m.image(BLANKED_COLOUR_LOW), 0);
        } else {
            // cmp, jne.
            pending += 2;
            let tiles = if mode == 1 { EGA_TILES } else { VGA_TILES };
            m.write16(m.image(INNER_COLOUR), 0);
            m.write16(m.image(SECOND_COLOUR), 0);
            m.write16(m.image(RING_COLOUR), 0);
            m.write16(m.image(THIRD_COLOUR), 0);
            m.write16(m.image(TEXT_COLOUR), 0xF);
            m.write16(m.image(BLANKED_COLOUR_HIGH), 0);
            m.write16(m.image(BLANKED_COLOUR_LOW), 0);
            m.write16(m.image(STEP_DOWN), if mode == 1 { 0x10 } else { 0x17 });
            m.write16(m.image(STEP_ACROSS), 0x14);
            // Nine stores, nine pushes and moves, the lcall.
            pending += 19;
            let (dest_low, dest_high) = words_of(m.ref_within(GAME_DATA, MODE_NAME));
            let (fmt_low, fmt_high) = words_of(m.ref_within(GAME_DATA, NAME_FORMAT));
            let (set_low, set_high) = words_of(m.ref_within(GAME_DATA, tiles));
            call_paced(
                m,
                &mut pending,
                FORMAT_BLOCK,
                FORMAT,
                &[dest_low, dest_high, fmt_low, fmt_high, set_low, set_high],
            );
            // add sp, the mode-one jmp, and the lcall.
            pending += if mode == 1 { 3 } else { 2 };
            call_paced(m, &mut pending, OWN_BLOCK, MODE_SCREEN, &[]);
        }
        pending += 2;
        m.write16(m.image(RUN_LIMIT), 0x35);
        m.write16(m.image(REGION_SQUARES), 0x1F);
    } else {
        // The jmp past the whole block.
        pending += 1;
    }

    // The shared tail. Text against the bottom left, a box probed and then
    // the view box drawn.
    pending += 5;
    const LEFT_JUSTIFIED: u16 = 0;
    const BOTTOM_JUSTIFIED: u16 = 2;
    call_paced(
        m,
        &mut pending,
        LIBRARY,
        PLACE_TEXT,
        &[LEFT_JUSTIFIED, BOTTOM_JUSTIFIED],
    );
    pending += 8;
    const PROBE_EDGE: u16 = 1;
    call_paced(
        m,
        &mut pending,
        LIBRARY,
        DRAW_BOX,
        &[PROBE_EDGE, PROBE_EDGE, PROBE_EDGE, PROBE_EDGE],
    );
    pending += 6;
    const PLAIN_TEXT: u16 = 0;
    call_paced(
        m,
        &mut pending,
        LIBRARY,
        TEXT_STYLE,
        &[PLAIN_TEXT, PLAIN_TEXT, PLAIN_TEXT],
    );
    pending += 6;
    let view = [
        m.read16(m.image(VIEW_LEFT)),
        m.read16(m.image(VIEW_RIGHT)),
        m.read16(m.image(VIEW_TOP)),
        m.read16(m.image(VIEW_BOTTOM)),
    ];
    call_paced(m, &mut pending, LIBRARY, DRAW_BOX, &view);

    // add sp, two moves, cmp, je -- then whichever way the message column is
    // derived from the step: signed halving off the colour path, whole on it.
    pending += 5;
    m.write16(m.image(RUN_HEIGHT_SOURCE), m.read16(m.image(STEP_DOWN)));
    let step_across = m.read16(m.image(STEP_ACROSS));
    if m.read16(m.image(VIDEO_CLASS)) != 2 {
        pending += 6;
        m.write16(m.image(RUN_SPACING), ((step_across as i16) / 2) as u16);
    } else {
        pending += 2;
        m.write16(m.image(RUN_SPACING), step_across);
    }

    // xor, push, lcall.
    pending += 3;
    const FIRST_PAGE_SELECTED: u16 = 0;
    call_paced(m, &mut pending, LIBRARY, DRAWING_PAGE, &[FIRST_PAGE_SELECTED]);
    pending += 2;
    call_paced(m, &mut pending, LIBRARY, CLEAR_VIEW, &[]);
    pending += 2;
    let text_colour = m.read16(m.image(TEXT_COLOUR));
    call_paced(m, &mut pending, LIBRARY, DRAW_SETTING, &[text_colour]);

    // The tile image's size, from the origin to one step each way.
    pending += 7;
    const ORIGIN: u16 = 0;
    let step_down = m.read16(m.image(STEP_DOWN));
    let step_across = m.read16(m.image(STEP_ACROSS));
    let tile_bytes = call_paced(
        m,
        &mut pending,
        LIBRARY,
        IMAGE_BYTES,
        &[ORIGIN, ORIGIN, step_across, step_down],
    );

    // The file name: the mode's tile set, then the suffix.
    pending += 13;
    let (file_low, file_high) = words_of(m.ref_within(TILE_FILE_BLOCK, TILE_FILE_NAME));
    let (fmt_low, fmt_high) = words_of(m.ref_within(GAME_DATA, NAME_FORMAT));
    let (set_low, set_high) = words_of(m.ref_within(GAME_DATA, MODE_NAME));
    call_paced(
        m,
        &mut pending,
        FORMAT_BLOCK,
        FORMAT,
        &[file_low, file_high, fmt_low, fmt_high, set_low, set_high],
    );
    pending += 9;
    let (suffix_low, suffix_high) = words_of(m.ref_within(GAME_DATA, TILE_SUFFIX));
    call_paced(
        m,
        &mut pending,
        STRING_BLOCK,
        CONCATENATE,
        &[file_low, file_high, suffix_low, suffix_high],
    );

    pending += 10;
    let handle = call_paced(
        m,
        &mut pending,
        OPEN_BLOCK,
        OPEN,
        &[
            file_low,
            file_high,
            OPEN_READ_WRITE_BINARY,
            OWNER_READ_WRITE,
        ],
    );
    // add sp, mov, cmp, jne.
    pending += 4;
    if handle == NO_HANDLE {
        // No tile file: plain text, two lines naming the problem, a key, and
        // out. Never reached with the artwork installed; the key is guarded
        // the same way as the colour question's.
        pending += 5;
        call_paced(
            m,
            &mut pending,
            LIBRARY,
            TEXT_STYLE,
            &[PLAIN_TEXT, PLAIN_TEXT, PLAIN_TEXT],
        );
        pending += 9;
        let (gone_low, gone_high) = words_of(m.ref_within(GAME_DATA, MODE_UNAVAILABLE));
        call_paced(
            m,
            &mut pending,
            STRING_BLOCK,
            COPY_STRING,
            &[file_low, file_high, gone_low, gone_high],
        );
        pending += 9;
        const FIRST_LINE: u16 = 1;
        call_paced(
            m,
            &mut pending,
            LIBRARY,
            PUT_STRING_AT,
            &[FIRST_LINE, FIRST_LINE, file_low, file_high],
        );
        pending += 9;
        let (allowed_low, allowed_high) = words_of(m.ref_within(GAME_DATA, MODES_SUPPORTED));
        call_paced(
            m,
            &mut pending,
            STRING_BLOCK,
            COPY_STRING,
            &[file_low, file_high, allowed_low, allowed_high],
        );
        pending += 10;
        const SECOND_LINE: u16 = 2;
        call_paced(
            m,
            &mut pending,
            LIBRARY,
            PUT_STRING_AT,
            &[FIRST_LINE, SECOND_LINE, file_low, file_high],
        );
        pending += 2;
        if !m.key_waiting() {
            let _ = m.take_key();
            return;
        }
        call_paced(m, &mut pending, CONSOLE_KEY_BLOCK, CONSOLE_KEY, &[]);
        pending += 3;
        call_paced(m, &mut pending, EXIT_BLOCK, EXIT, &[1]);
        return;
    }

    // Six tiles: allocate, read, remember. The size is sign-extended into
    // the allocator's long exactly as `cdq` extends it.
    // The loop's mov and jmp, its first cmp and jl, and the five down to the
    // first allocation call.
    pending += 9;
    for tile in 0..TILE_COUNT {
        let extended = tile_bytes as i16 as i32;
        let buffer_low = call_paced(
            m,
            &mut pending,
            ALLOC_BLOCK,
            LONG_ALLOC,
            &[extended as u16, (extended >> 16) as u16],
        );
        let buffer_high = m.reg(Reg::Dx);
        m.write16(m.image(LOADED_PICTURE), buffer_low);
        m.write16(m.image(LOADED_PICTURE + 2), buffer_high);
        // Two pops, two stores, four pushes, the read's lcall.
        pending += 9;
        call_paced(
            m,
            &mut pending,
            READ_BLOCK,
            READ,
            &[handle, buffer_low, buffer_high, tile_bytes],
        );
        let slot = m.image(TILE_IMAGES) + u32::from(tile) * TILE_POINTER_STRIDE;
        m.write16(slot, buffer_low);
        m.write16(slot + 2, buffer_high);
        // The eleven from the read back through the loop test, then either
        // the five down to the next allocation or the push and lcall out to
        // the close.
        pending += 11;
        pending += if tile + 1 < TILE_COUNT { 5 } else { 2 };
    }
    call_paced(m, &mut pending, CLOSE_BLOCK, CLOSE, &[handle]);

    // pop, push, lcall: the tile-sized capture buffer.
    pending += 3;
    let wipe_low = call_paced(m, &mut pending, ALLOC_BLOCK, WORD_ALLOC, &[tile_bytes]);
    let wipe_high = m.reg(Reg::Dx);
    m.write16(m.image(WIPE_IMAGE), wipe_low);
    m.write16(m.image(WIPE_IMAGE) + 2, wipe_high);

    // The run image's size: the message column wide, half a step and the
    // fixed offset tall. Sixteen instructions from the store to the lcall.
    pending += 16;
    const RUN_ROWS_PAST_HALF: u16 = 5;
    let half_step = ((m.read16(m.image(RUN_HEIGHT_SOURCE)) as i16) / 2) as u16;
    let run_bottom = half_step.wrapping_add(RUN_ROWS_PAST_HALF);
    let run_right = m.read16(m.image(RUN_SPACING));
    let run_bytes = call_paced(
        m,
        &mut pending,
        LIBRARY,
        IMAGE_BYTES,
        &[ORIGIN, ORIGIN, run_right, run_bottom],
    );
    pending += 4;
    let run_low = call_paced(m, &mut pending, ALLOC_BLOCK, WORD_ALLOC, &[run_bytes]);
    let run_high = m.reg(Reg::Dx);
    m.write16(m.image(RUN_IMAGE), run_low);
    m.write16(m.image(RUN_IMAGE) + 2, run_high);

    // Capture both erase images off the freshly cleared screen, reading the
    // slots back the way the original does.
    pending += 15;
    let capture_low = m.read16(m.image(WIPE_IMAGE));
    let capture_high = m.read16(m.image(WIPE_IMAGE) + 2);
    call_paced(
        m,
        &mut pending,
        LIBRARY,
        CAPTURE_IMAGE,
        &[
            PROBE_EDGE,
            PROBE_EDGE,
            step_across,
            step_down,
            capture_low,
            capture_high,
        ],
    );
    pending += 16;
    let capture_low = m.read16(m.image(RUN_IMAGE));
    let capture_high = m.read16(m.image(RUN_IMAGE) + 2);
    call_paced(
        m,
        &mut pending,
        LIBRARY,
        CAPTURE_IMAGE,
        &[
            PROBE_EDGE,
            PROBE_EDGE,
            run_right,
            run_bottom,
            capture_low,
            capture_high,
        ],
    );

    // The character width, from a sample "A" widened by one.
    pending += 5;
    let (sample_low, sample_high) = words_of(m.ref_within(GAME_DATA, WIDTH_SAMPLE));
    let width = call_paced(
        m,
        &mut pending,
        LIBRARY,
        MEASURE_STRING,
        &[sample_low, sample_high],
    );
    m.write16(m.image(CHAR_WIDTH), width.wrapping_add(1));

    // The region's height in squares, by class -- and what the original's
    // comparison ladder costs to decide each.
    let (squares, ladder) = match m.read16(m.image(VIDEO_CLASS)) {
        0 => (0x1E, 8),
        2 => (0x23, 10),
        _ => (0x1F, 9),
    };
    pending += ladder;
    m.write16(m.image(REGION_SQUARES), squares);

    // The region buffer: every square wide, five half-step rows less one
    // tall, allocated long. `mul` keeps only the low word, as the original's
    // pushes do.
    pending += 16;
    const REGION_ROW_SCALE: u16 = 5;
    let region_bottom = half_step
        .wrapping_add(RUN_ROWS_PAST_HALF)
        .wrapping_mul(REGION_ROW_SCALE)
        .wrapping_sub(1);
    let region_right = m
        .read16(m.image(STEP_ACROSS))
        .wrapping_mul(m.read16(m.image(REGION_SQUARES)));
    let region_bytes = call_paced(
        m,
        &mut pending,
        LIBRARY,
        IMAGE_BYTES,
        &[ORIGIN, ORIGIN, region_right, region_bottom],
    );
    pending += 6;
    let extended = region_bytes as i16 as i32;
    let region_low = call_paced(
        m,
        &mut pending,
        ALLOC_BLOCK,
        LONG_ALLOC,
        &[extended as u16, (extended >> 16) as u16],
    );
    let region_high = m.reg(Reg::Dx);
    m.write16(m.image(REGION_BUFFER), region_low);
    m.write16(m.image(REGION_BUFFER) + 2, region_high);

    // The thirteen from that allocation back out through retf.
    pending += 13;
    m.set_cost(pending);
    m.set_reg(Reg::Ax, 0);
}
