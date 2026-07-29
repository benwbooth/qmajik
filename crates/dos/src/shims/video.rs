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
