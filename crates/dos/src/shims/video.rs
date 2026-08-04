//! Video-mode detection in the program's own startup.

use crate::shims::machine::{Flag, Machine, Reg};

const GRAPHICS_DATA: u32 = crate::shims::turbo_c::PROGRAM_DATA;

/// Near pointer to the active BGI driver-state block. Its maximum X and Y
/// coordinates are the second and third words in that block.
const ACTIVE_DRIVER: u32 = 0x292;
const DRIVER_MAX_X: u32 = 2;
const DRIVER_MAX_Y: u32 = 4;

/// Public GRAPHC state returned by the small getter functions below.
const GRAPHICS_BUFFER_SIZE: u32 = 0x101;
const GRAPHICS_ERROR: u32 = 0x2AE;
const REGISTRY_MODE: u32 = 0x2C1;
const X_ASPECT: u32 = 0x2A8;
const Y_ASPECT: u32 = 0x2AA;
const CURRENT_COLOUR: u32 = 0x2B8;
const CURRENT_BACKGROUND_COLOUR: u32 = 0x2BA;
const CURRENT_LINE_SETTINGS: u32 = 0x2D1;
const CURRENT_FILL_SETTINGS: u32 = 0x2D7;
const CURRENT_FILL_PATTERN: u32 = 0x2DB;
const CURRENT_PALETTE: u32 = 0x2E3;
const CURRENT_TEXT_SETTINGS: u32 = 0x2F4;
const ACTIVE_DRIVER_IMAGE: u32 = 0x29A;
const SAVED_DRIVER_IMAGE: u32 = 0x231;
const CURRENT_MODE: u32 = 0x298;
const MAXIMUM_MODE: u32 = 0x2AC;
const DRIVER_STATE_STORAGE: u32 = 0x239;
const DRIVER_STATE_BYTES: u32 = 19;
const DRIVER_WORKSPACE: u16 = 0x24C;
const ACTIVE_DRIVER_WORKSPACE: u32 = 0x294;
const DRIVER_STATE_OFFSET: u32 = 0x2B4;
const DRIVER_X_ASPECT: u32 = 14;
const DEFAULT_DRIVER_IMAGE: u16 = 0x4E3;
const PUBLIC_MODE_NAME: u16 = 0x479;
const ERROR_NUMBER_BUFFER: u16 = 0x405;
const ERROR_NUMBER_BUFFER_BYTES: u16 = 6;
const GRAPH_ERROR_MESSAGE: u16 = 0x40D;
const DRIVER_NAME: u16 = 0x0A3;
const FONT_NAME: u16 = 0x09A;
const DRIVER_COUNT: u32 = 0x2FE;
const DRIVER_ENTRIES: u32 = 0x300;
const DRIVER_ENTRY_BYTES: u32 = 26;
const DRIVER_ENTRY_NAME_BYTES: u32 = 8;
const DRIVER_ENTRY_FILE_NAME: u32 = 9;
const DRIVER_ENTRY_DETECT: u32 = 18;
const FONT_COUNT: u32 = 0x103;
const FONT_ENTRIES: u32 = 0x105;
const FONT_ENTRY_BYTES: u32 = 15;
const FONT_ENTRY_NAME: u32 = 10;
const FONT_ENTRY_ALLOCATION: u32 = 0;
const FONT_ENTRY_IMAGE: u32 = 4;
const FONT_ENTRY_ALLOCATION_SIZE: u32 = 8;
const ACTIVE_FONT: u32 = 0x2B0;
const LOADED_FONT: u32 = 0x2C5;
const FONT_PATH: u16 = 0x0B0;
const GRAPHICS_FILE_HANDLE: u32 = 0x40B;
const DEFAULT_FILL_PATTERN: u16 = 0x471;
const GRAPHICS_NOT_INITIALIZED: u16 = 0x6AE;
const NOT_IN_GRAPHICS_MODE: u16 = 0x687;
const GRAPH_ACTIVE: u32 = 0x291;
const GRAPHICS_BUFFER: u32 = 0x2A4;
const DRIVER_ALLOCATION: u32 = 0x29E;
const DRIVER_ALLOCATION_SIZE: u32 = 0x2A2;
const CURRENT_DRIVER: u32 = 0x296;
const DRIVER_ENTRY_ALLOCATION: u32 = 22;
const DETECTED_DRIVER_IMAGE: u32 = 0x235;
const FREE_GRAPHICS_MEMORY: u32 = 0x3_EB56;
const GET_GRAPHICS_MEMORY: u32 = 0x3_EB6F;

fn copy_c_string(m: &mut dyn Machine, destination: u32, source: u32) -> u32 {
    let mut index = 0;
    loop {
        let byte = m.read8(source + index);
        m.write8(destination + index, byte);
        index += 1;
        if byte == 0 {
            return index;
        }
    }
}

fn c_string_length(m: &dyn Machine, text: u32) -> u32 {
    let mut length = 0;
    while m.read8(text + length) != 0 {
        length += 1;
    }
    length
}

fn write_c_string(m: &mut dyn Machine, destination: u32, text: &str) {
    for (index, byte) in text.bytes().chain(std::iter::once(0)).enumerate() {
        m.write8(destination + index as u32, byte);
    }
}

fn trim_and_uppercase_name(m: &mut dyn Machine, text: u32) -> u32 {
    let mut length = c_string_length(m, text);
    while length != 0 && m.read8(text + length - 1) == b' ' {
        length -= 1;
        m.write8(text + length, 0);
    }
    for index in 0..length {
        let byte = m.read8(text + index);
        if byte.is_ascii_lowercase() {
            m.write8(text + index, byte & 0x5F);
        }
    }
    length
}

fn equal_bytes(m: &dyn Machine, left: u32, right: u32, bytes: u32) -> bool {
    (0..bytes).all(|index| m.read8(left + index) == m.read8(right + index))
}

fn adjusted_string_cost(base: u64, length: u32, measured_length: u32) -> u64 {
    (base as i64 + 4 * (i64::from(length) - i64::from(measured_length))) as u64
}

fn graphics_data(m: &dyn Machine) -> u32 {
    m.image(GRAPHICS_DATA)
}

fn copy_graphics_state(m: &mut dyn Machine, source: u32, bytes: u32) {
    let destination = m.bytes_of(m.ref_arg(0));
    let base = graphics_data(m);
    for index in 0..bytes {
        m.write8(destination + index, m.read8(base + source + index));
    }
}

fn format_graphics_error_number_at(m: &mut dyn Machine, base: u32, mut error: u16) -> (u16, u32) {
    let mut cursor = ERROR_NUMBER_BUFFER + ERROR_NUMBER_BUFFER_BYTES - 1;
    m.write8(base + u32::from(cursor), 0);
    let mut digits = 0;
    loop {
        cursor -= 1;
        m.write8(base + u32::from(cursor), (error % 10) as u8 + b'0');
        error /= 10;
        digits += 1;
        if error == 0 {
            return (cursor, digits);
        }
    }
}

/// Original: MAJIK+0x001C4 (`FORMAT_GRAPHICS_ERROR_NUMBER`), entered by a
/// Pascal near call.
pub fn format_graphics_error_number_abi(m: &mut dyn Machine) {
    let error = m.arg16(0);
    let base = m.data();
    let (cursor, digits) = format_graphics_error_number_at(m, base, error);
    m.set_reg(Reg::Ax, cursor);
    m.set_cost(12 + 13 * u64::from(digits));
}

/// Original: MAJIK+0x00357 (`grapherrormsg`), entered by far call.
pub fn graphics_error_message_abi(m: &mut dyn Machine) {
    let error = m.arg16(0);
    let (message, mut prefix, formatted_digits) = match error {
        0 => (0x4A1, None, 0),
        0xFFFF => (0x4AA, None, 0),
        0xFFFE => (0x4C7, None, 0),
        0xFFFD => (0x4E6, Some(DRIVER_NAME), 0),
        0xFFFC => (0x505, Some(DRIVER_NAME), 0),
        0xFFFB => (0x522, None, 0),
        0xFFFA => (0x543, None, 0),
        0xFFF9 => (0x55E, None, 0),
        0xFFF8 => (0x57A, Some(FONT_NAME), 0),
        0xFFF7 => (0x590, None, 0),
        0xFFF6 => (0x5AF, None, 0),
        0xFFF5 => (0x5D9, None, 0),
        0xFFF4 => (0x5E8, None, 0),
        0xFFF3 => (0x5FB, Some(FONT_NAME), 0),
        0xFFF2 => (0x60F, None, 0),
        0xFFF0 => (0x623, None, 0),
        0xFFEF => (0x63E, None, 0),
        0xFFEE => (0x658, None, 0),
        _ => {
            let base = graphics_data(m);
            let (number, digits) = format_graphics_error_number_at(m, base, error);
            (0x674, Some(number), digits)
        }
    };

    let base = graphics_data(m);
    let output = base + u32::from(GRAPH_ERROR_MESSAGE);
    let message = base + message;
    if let Some(prefix_offset) = prefix.take() {
        let mut written = copy_c_string(m, output, message) - 1;
        written += copy_c_string(m, output + written, base + u32::from(prefix_offset)) - 1;
        copy_c_string(m, output + written, base + 0x685);
    } else {
        copy_c_string(m, output, message);
    }
    m.set_ref_result(m.ref_within(GRAPHICS_DATA, GRAPH_ERROR_MESSAGE));

    let cost = match error {
        0 => 81,
        0xFFFF => 161,
        0xFFFE => 169,
        0xFFFD => adjusted_string_cost(243, c_string_length(m, base + u32::from(DRIVER_NAME)), 7),
        0xFFFC => adjusted_string_cost(234, c_string_length(m, base + u32::from(DRIVER_NAME)), 7),
        0xFFFB => 177,
        0xFFFA => 153,
        0xFFF9 => 157,
        0xFFF8 => adjusted_string_cost(211, c_string_length(m, base + u32::from(FONT_NAME)), 8),
        0xFFF7 => 169,
        0xFFF6 => 213,
        0xFFF5 => 105,
        0xFFF4 => 121,
        0xFFF3 => adjusted_string_cost(202, c_string_length(m, base + u32::from(FONT_NAME)), 8),
        0xFFF2 => 125,
        0xFFF0 => 153,
        0xFFEF => 149,
        0xFFEE => 157,
        _ => {
            189 + 17 * u64::from(formatted_digits.saturating_sub(1))
                + u64::from(error == 0xFFF1) * 2
        }
    };
    m.set_cost(cost);
}

/// Original: MAJIK+0x00D91 (`installuserdriver`), entered by far call.
pub fn install_user_driver_abi(m: &mut dyn Machine) {
    const DRIVER_LIMIT: u16 = 10;
    const NO_SLOT: u16 = 0xFFF5;

    let name = m.bytes_of(m.ref_arg(0));
    let detect = m.ref_arg(2);
    trim_and_uppercase_name(m, name);

    let base = graphics_data(m);
    let count = m.read16(base + DRIVER_COUNT);
    for index in 0..count {
        let entry = base + DRIVER_ENTRIES + u32::from(index) * DRIVER_ENTRY_BYTES;
        if equal_bytes(m, name, entry, DRIVER_ENTRY_NAME_BYTES) {
            m.write_ref(entry + DRIVER_ENTRY_DETECT, detect);
            m.set_reg(Reg::Ax, index + 1);
            m.set_cost(161);
            return;
        }
    }
    if count >= DRIVER_LIMIT {
        m.write16(base + GRAPHICS_ERROR, NO_SLOT);
        m.set_reg(Reg::Ax, NO_SLOT);
        m.set_cost(471);
        return;
    }

    let entry = base + DRIVER_ENTRIES + u32::from(count) * DRIVER_ENTRY_BYTES;
    copy_c_string(m, entry, name);
    copy_c_string(m, entry + DRIVER_ENTRY_FILE_NAME, name);
    m.write_ref(entry + DRIVER_ENTRY_DETECT, detect);
    m.write16(base + DRIVER_COUNT, count + 1);
    m.set_reg(Reg::Ax, count);
    m.set_cost(262);
}

/// Original: MAJIK+0x00E7F (`installuserfont`), entered by far call.
pub fn install_user_font_abi(m: &mut dyn Machine) {
    const FONT_LIMIT: u16 = 20;
    const NO_SLOT: u16 = 0xFFF5;

    let name_ref = m.ref_arg(0);
    let name = m.bytes_of(name_ref);
    trim_and_uppercase_name(m, name);

    let base = graphics_data(m);
    let count = m.read16(base + FONT_COUNT);
    for index in 0..count {
        let registered =
            base + FONT_ENTRIES + u32::from(index) * FONT_ENTRY_BYTES + FONT_ENTRY_NAME;
        if equal_bytes(m, name, registered, 4) {
            m.set_reg(Reg::Ax, index + 1);
            m.set_cost(160);
            return;
        }
    }
    if count >= FONT_LIMIT {
        m.write16(base + GRAPHICS_ERROR, NO_SLOT);
        m.set_reg(Reg::Ax, NO_SLOT);
        m.set_cost(811);
        return;
    }

    let registered = base + FONT_ENTRIES + u32::from(count) * FONT_ENTRY_BYTES + FONT_ENTRY_NAME;
    // The original casts the far `name` argument to a `_ds` pointer for this
    // final dword assignment. Its offset survives but its segment does not.
    let near_name = base + (name_ref.raw() & 0xFFFF);
    for index in 0..4 {
        m.write8(registered + index, m.read8(near_name + index));
    }
    let count = count + 1;
    m.write16(base + FONT_COUNT, count);
    m.set_reg(Reg::Ax, count);
    m.set_cost(483);
}

/// Original: MAJIK+0x0074F (`setgraphbufsize`), entered by far call.
///
/// A buffer cannot be resized once the registry is active, and the smallest
/// accepted size is 256 bytes. Rejection leaves the previous size intact and
/// records BGI's invalid-value error.
pub fn set_graphics_buffer_size_abi(m: &mut dyn Machine) {
    const MINIMUM_SIZE: u16 = 256;
    const INVALID_VALUE: u16 = 0xFFF5;

    let base = graphics_data(m);
    let previous = m.read16(base + GRAPHICS_BUFFER_SIZE);
    let requested = m.arg16(0);
    let registry_active = m.read16(base + REGISTRY_MODE) != 0;
    if registry_active || requested < MINIMUM_SIZE {
        m.write16(base + GRAPHICS_ERROR, INVALID_VALUE);
    } else {
        m.write16(base + GRAPHICS_BUFFER_SIZE, requested);
    }
    m.set_reg(Reg::Ax, previous);
    m.set_cost(if registry_active { 16 } else { 18 });
}

/// Original: MAJIK+0x0077F (`getmoderange`), entered by far call.
pub fn get_mode_range_abi(m: &mut dyn Machine) {
    let driver = m.arg16(0);
    let low = m.bytes_of(m.ref_arg(1));
    let high = m.bytes_of(m.ref_arg(3));
    m.write16(low, 0);

    let (low_mode, high_mode, cost) = match driver {
        1 => (0, 4, 20),
        2 | 8 => (0, 5, 20),
        9 => (0, 2, 20),
        5 => (3, 3, 22),
        7 | 10 => (0, 0, 20),
        3 | 4 | 6 => (0, 1, 20),
        u16::MAX => {
            // The switch increments -1 to zero before calling getmaxmode.
            // getmaxmode then replaces only AL with one, so the driver sees
            // AX=0001 rather than inheriting the hook caller's AH.
            // The preceding LES and switch-table index also leave ES on the
            // low-output segment and BX at zero; both are observable to the
            // private driver even though the C caller treats them as scratch.
            m.set_buffer(m.ref_arg(1));
            m.set_reg(Reg::Bx, 0);
            m.set_reg(Reg::Ax, 0);
            (0, crate::shims::driver::highest_mode(m), 61)
        }
        _ => (u16::MAX, u16::MAX, 18),
    };
    m.write16(low, low_mode);
    m.write16(high, high_mode);
    m.set_cost(cost);
}

/// Original: MAJIK+0x0081E (`detectgraph`), entered by far call.
///
/// GRAPH performs the hardware probe. The GRAPHC public layer translates any
/// negative driver result to BGI's `grNotDetected` value in both the caller's
/// output and the module error word.
pub fn detect_graph_abi(m: &mut dyn Machine) {
    crate::shims::driver::detect_graph_abi(m);
    let driver_result = m.bytes_of(m.ref_arg(0));
    let failed = (m.read16(driver_result) as i16) < 0;
    if failed {
        const NOT_DETECTED: u16 = 0xFFFE;
        m.write16(driver_result, NOT_DETECTED);
        m.write16(graphics_data(m) + GRAPHICS_ERROR, NOT_DETECTED);
    }
    m.set_cost(if failed { 117 } else { 114 });
}

/// Original: MAJIK+0x01221 (`getmaxx`), entered by far call.
pub fn get_max_x_abi(m: &mut dyn Machine) {
    let base = graphics_data(m);
    let driver = base + u32::from(m.read16(base + ACTIVE_DRIVER));
    m.set_reg(Reg::Ax, m.read16(driver + DRIVER_MAX_X));
}

/// Original: MAJIK+0x01230 (`getmaxy`), entered by far call.
pub fn get_max_y_abi(m: &mut dyn Machine) {
    let base = graphics_data(m);
    let driver = base + u32::from(m.read16(base + ACTIVE_DRIVER));
    m.set_reg(Reg::Ax, m.read16(driver + DRIVER_MAX_Y));
}

/// Original: MAJIK+0x0156C (`getcolor`), entered by far call.
pub fn get_colour_abi(m: &mut dyn Machine) {
    let colour = m.read8(graphics_data(m) + CURRENT_COLOUR);
    m.set_reg(Reg::Ax, u16::from(colour));
}

/// Original: MAJIK+0x01579 (`getbkcolor`), entered by far call.
pub fn get_background_colour_abi(m: &mut dyn Machine) {
    let colour = m.read8(graphics_data(m) + CURRENT_BACKGROUND_COLOUR);
    m.set_reg(Reg::Ax, u16::from(colour));
}

/// Original: MAJIK+0x014D2 (`getaspectratio`), entered by far call.
pub fn get_aspect_ratio_abi(m: &mut dyn Machine) {
    let base = graphics_data(m);
    let x = m.bytes_of(m.ref_arg(0));
    let y = m.bytes_of(m.ref_arg(2));
    m.write16(x, m.read16(base + X_ASPECT));
    m.write16(y, m.read16(base + Y_ASPECT));
}

/// Original: MAJIK+0x014F0 (`setaspectratio`), entered by far call.
pub fn set_aspect_ratio_abi(m: &mut dyn Machine) {
    let base = graphics_data(m);
    m.write16(base + X_ASPECT, m.arg16(0));
    m.write16(base + Y_ASPECT, m.arg16(1));
}

/// Original: MAJIK+0x012DF (`getlinesettings`), entered by far call.
pub fn get_line_settings_abi(m: &mut dyn Machine) {
    copy_graphics_state(m, CURRENT_LINE_SETTINGS, 6);
}

/// Original: MAJIK+0x01394 (`getfillsettings`), entered by far call.
pub fn get_fill_settings_abi(m: &mut dyn Machine) {
    copy_graphics_state(m, CURRENT_FILL_SETTINGS, 4);
}

/// Original: MAJIK+0x013E2 (`getfillpattern`), entered by far call.
pub fn get_fill_pattern_abi(m: &mut dyn Machine) {
    copy_graphics_state(m, CURRENT_FILL_PATTERN, 8);
}

/// Original: MAJIK+0x0166D (`getpalette`), entered by far call.
pub fn get_palette_abi(m: &mut dyn Machine) {
    copy_graphics_state(m, CURRENT_PALETTE, 17);
}

/// Original: MAJIK+0x01741 (`gettextsettings`), entered by far call.
pub fn get_text_settings_abi(m: &mut dyn Machine) {
    copy_graphics_state(m, CURRENT_TEXT_SETTINGS, 10);
}

/// Original: MAJIK+0x0168B (`imagesize`), entered by far call.
///
/// The private GRAPH wrapper does the actual inclusive rectangle arithmetic.
/// GRAPHC only translates its `-1` failure into the public BGI error word and
/// returns the value unchanged.
pub fn image_size_abi(m: &mut dyn Machine) {
    crate::shims::driver::image_size_abi(m);
    let failed = m.reg(Reg::Ax) == u16::MAX;
    if failed {
        m.write16(graphics_data(m) + GRAPHICS_ERROR, 0xFFF5);
    }
    m.set_cost(if failed { 63 } else { 62 });
}

/// Original: MAJIK+0x019FA (`textheight`), entered by far call.
///
/// Borland's public function ignores the supplied string and asks GRAPH to
/// measure its linked one-character height sample.
pub fn text_height_abi(m: &mut dyn Machine) {
    // The huge-function prologue loads GRAPHC's data segment through AX.
    // `_gr_textheight` does not replace AX before dispatching, so the private
    // driver can observe that scratch value even though the C caller cannot.
    let data_segment = (m.ref_within(GRAPHICS_DATA, 0).raw() >> 16) as u16;
    m.set_reg(Reg::Ax, data_segment);
    crate::shims::driver::text_height_abi(m);
    m.set_cost(51);
}

/// Original: MAJIK+0x00FCB (`restorecrtmode`), entered by far call.
///
/// GRAPH shuts the active device down. When the public layer has no active
/// driver image, it then rotates the saved image into the active slot and
/// restores the linked default image as the saved fallback.
pub fn restore_crt_mode_abi(m: &mut dyn Machine) {
    // The huge-function prologue leaves GRAPHC's data segment in AX, and the
    // private restore wrapper does not replace AX before calling operation 6.
    let data = m.ref_within(GRAPHICS_DATA, 0);
    let default = m.ref_within(0, DEFAULT_DRIVER_IMAGE);
    m.set_reg(Reg::Ax, (data.raw() >> 16) as u16);
    crate::shims::driver::restore_crt_mode_abi(m);

    let base = graphics_data(m);
    if m.read_ref(base + ACTIVE_DRIVER_IMAGE).is_null() {
        let saved = m.read_ref(base + SAVED_DRIVER_IMAGE);
        m.write_ref(base + ACTIVE_DRIVER_IMAGE, saved);
        m.write_ref(base + SAVED_DRIVER_IMAGE, default);
        m.set_cost(49);
    } else {
        m.set_cost(44);
    }
}

/// Original: MAJIK+0x01261 (`getmodename`), entered by far call.
///
/// GRAPH returns a private length-prefixed name. GRAPHC copies the C string
/// after that length byte into its stable public buffer and returns the buffer.
pub fn get_mode_name_abi(m: &mut dyn Machine) {
    // Loading the destination offset immediately before the private call
    // clears AH, which is observable in GRAPH's operation-zero query.
    m.set_reg(Reg::Ax, PUBLIC_MODE_NAME);
    crate::shims::driver::get_mode_name_abi(m);

    let source = m.bytes_of(m.ref_in(Reg::Dx, Reg::Ax));
    let destination = m.ref_within(GRAPHICS_DATA, PUBLIC_MODE_NAME);
    let destination_bytes = m.bytes_of(destination);
    let mut index = 0;
    loop {
        let byte = m.read8(source + index);
        m.write8(destination_bytes + index, byte);
        if byte == 0 {
            break;
        }
        index += 1;
    }
    m.set_ref_result(destination);
    m.set_cost(72 + 4 * u64::from(index));
}

/// Original: MAJIK+0x0162A (`setpalette`), entered by far call.
///
/// The public layer updates its shadow palette only while the BGI registry is
/// active, the unsigned index fits the palette, and the signed colour is not
/// negative. Accepted values are then forwarded to GRAPH operation 26.
pub fn set_palette_abi(m: &mut dyn Machine) {
    let base = graphics_data(m);
    let index = m.arg16(0);
    let colour = m.arg16(1);
    let maximum = u16::from(m.read8(base + CURRENT_PALETTE)).wrapping_sub(1);
    if m.read16(base + REGISTRY_MODE) == 0 {
        m.set_cost(13);
        return;
    }
    if index > maximum {
        m.set_cost(18);
        return;
    }
    if (colour as i16).is_negative() {
        m.set_cost(20);
        return;
    }

    m.write8(base + CURRENT_PALETTE + 1 + u32::from(index), colour as u8);
    if index == 0 {
        m.write8(base + CURRENT_BACKGROUND_COLOUR, 0);
    }
    crate::shims::driver::set_palette_abi(m);
    m.set_cost(if index == 0 { 63 } else { 62 });
}

/// Original: MAJIK+0x01151 (`clearviewport`), entered by far call.
///
/// Clearing is a temporary solid black fill over the current viewport. The
/// prior fixed or caller-supplied fill is then reinstalled and the remembered
/// drawing position is returned to the viewport origin.
pub fn clear_viewport_abi(m: &mut dyn Machine) {
    const VIEWPORT_LEFT: u32 = 0x2C7;
    const VIEWPORT_TOP: u32 = 0x2C9;
    const VIEWPORT_RIGHT: u32 = 0x2CB;
    const VIEWPORT_BOTTOM: u32 = 0x2CD;
    const USER_PATTERN: u16 = 12;

    let base = graphics_data(m);
    let saved_pattern = m.read16(base + CURRENT_FILL_SETTINGS);
    let saved_colour = m.read16(base + CURRENT_FILL_SETTINGS + 2);

    m.write16(base + CURRENT_FILL_SETTINGS, 0);
    m.write16(base + CURRENT_FILL_SETTINGS + 2, 0);
    crate::shims::driver::set_two_settings(m, 0, 0);

    let right = m
        .read16(base + VIEWPORT_RIGHT)
        .wrapping_sub(m.read16(base + VIEWPORT_LEFT));
    let bottom = m
        .read16(base + VIEWPORT_BOTTOM)
        .wrapping_sub(m.read16(base + VIEWPORT_TOP));
    crate::shims::driver::dispatch_values(
        m,
        0x12,
        &[
            (Reg::Ax, 0),
            (Reg::Bx, 0),
            (Reg::Cx, right),
            (Reg::Dx, bottom),
        ],
    );

    if saved_pattern == USER_PATTERN {
        let maximum = crate::shims::driver::read_driver_value(m);
        if maximum >= saved_colour {
            m.write16(base + CURRENT_FILL_SETTINGS, USER_PATTERN);
            m.write16(base + CURRENT_FILL_SETTINGS + 2, saved_colour);
            let pattern = m.ref_within(GRAPHICS_DATA, CURRENT_FILL_PATTERN as u16);
            crate::shims::driver::draw_fixed_style(m, pattern, saved_colour);
        } else {
            m.write16(base + GRAPHICS_ERROR, 0xFFF5);
        }
    } else {
        m.write16(base + CURRENT_FILL_SETTINGS, saved_pattern);
        m.write16(base + CURRENT_FILL_SETTINGS + 2, saved_colour);
        crate::shims::driver::set_two_settings(m, saved_pattern, saved_colour);
        // The caller cleans setfillstyle's two words with POP CX twice. The
        // second pop leaves the saved colour visible to the final move.
        m.set_reg(Reg::Cx, saved_colour);
    }
    crate::shims::turbo_c::move_to(m, 0, 0);
    m.set_cost(if saved_pattern == USER_PATTERN {
        327
    } else {
        279
    });
}

fn write_dollar_string(m: &mut dyn Machine, offset: u16) {
    let base = graphics_data(m);
    let mut bytes = 0u16;
    while m.read8(base + u32::from(offset.wrapping_add(bytes))) != b'$' {
        bytes = bytes.wrapping_add(1);
    }
    m.dos_write(1, base + u32::from(offset), bytes);
}

fn graph_not_installed(m: &mut dyn Machine) {
    let message = if m.read16(graphics_data(m) + REGISTRY_MODE) == 0 {
        GRAPHICS_NOT_INITIALIZED
    } else {
        NOT_IN_GRAPHICS_MODE
    };
    write_dollar_string(m, message);
    m.terminate(u16::MAX);
}

/// Original: MAJIK+0x004E3 (`_GraphNotInstalled`).
///
/// This helper reports which half of graphics initialisation is absent and
/// ends the DOS process. It must not return through the caller's frame:
/// Turbo C's `_graphexit(-1)` never does.
pub fn graph_not_installed_abi(m: &mut dyn Machine) {
    graph_not_installed(m);
}

/// Install the deterministic defaults after a driver has become active.
///
/// Kept as a typed helper because `setgraphmode` reaches the same composition
/// after replacing the active driver state.
fn graph_defaults_active(m: &mut dyn Machine) {
    let base = graphics_data(m);
    let active = base + u32::from(m.read16(base + ACTIVE_DRIVER));
    let right = m.read16(active + DRIVER_MAX_X);
    let bottom = m.read16(active + DRIVER_MAX_Y);

    for (offset, value) in [
        (WINDOW_LEFT, 0),
        (WINDOW_TOP, 0),
        (WINDOW_RIGHT, right),
        (WINDOW_BOTTOM, bottom),
        (WINDOW_FLAG, 1),
    ] {
        m.write16(base + offset, value);
    }
    crate::shims::driver::draw_rectangle_variant(m, 0, 0, right, bottom, 1);
    crate::shims::turbo_c::move_to(m, 0, 0);

    let default_palette = crate::shims::driver::read_driver_pointer(m);
    let source = m.bytes_of(default_palette);
    for index in 0..PALETTE_BLOCK_BYTES {
        m.write8(base + PALETTE_WITH_LENGTH + index, m.read8(source + index));
    }
    let current_palette = m.ref_within(GRAPHICS_DATA, CURRENT_PALETTE as u16);
    install_palette(m, current_palette);

    if crate::shims::driver::read_driver_other_value(m) != 1 {
        m.write8(base + CURRENT_BACKGROUND_COLOUR, 0);
        m.write8(base + PALETTE, 0);
        crate::shims::driver::dispatch_values(m, 0x1A, &[(Reg::Ax, u16::MAX), (Reg::Bx, 0)]);
    }

    // This store is separate in the executable even when setbkcolor(0) just
    // made the same write. It is the public background/current-selection byte,
    // not GRAPH's private driver setting at its own +02B8.
    m.write8(base + CURRENT_BACKGROUND_COLOUR, 0);
    let maximum = crate::shims::driver::read_driver_value(m);
    crate::shims::driver::set_driver_setting(m, maximum);

    let maximum = crate::shims::driver::read_driver_value(m);
    let default_fill = m.ref_within(GRAPHICS_DATA, DEFAULT_FILL_PATTERN);
    install_fill_pattern(m, default_fill, maximum);

    let maximum = crate::shims::driver::read_driver_value(m);
    m.write16(base + CURRENT_FILL_SETTINGS, 1);
    m.write16(base + CURRENT_FILL_SETTINGS + 2, maximum);
    crate::shims::driver::set_two_settings(m, 1, maximum);

    m.write16(base + CURRENT_LINE_SETTINGS, 0);
    m.write16(base + CURRENT_LINE_SETTINGS + 2, 0);
    m.write16(base + CURRENT_LINE_SETTINGS + 4, 1);
    crate::shims::driver::draw_recorded(m, 0, 0, 1);

    m.write16(base + CURRENT_TEXT_SETTINGS, 0);
    m.write16(base + CURRENT_TEXT_SETTINGS + 2, 0);
    m.write16(base + CURRENT_TEXT_SETTINGS + 4, 1);
    crate::shims::driver::set_text_style(m, 0, 0, 1);

    m.write16(base + CURRENT_TEXT_SETTINGS + 6, 0);
    m.write16(base + CURRENT_TEXT_SETTINGS + 8, 2);
    crate::shims::driver::driver_two_bytes(m, 0, 2);
    crate::shims::driver::set_write_mode(m, 0);
    // Both zero arguments are removed with POP CX before the final move.
    m.set_reg(Reg::Cx, 0);
    crate::shims::turbo_c::move_to(m, 0, 0);
}

/// Original: MAJIK+0x00A39 (`graphdefaults`), entered by far call.
pub fn graph_defaults_abi(m: &mut dyn Machine) {
    if m.read16(graphics_data(m) + REGISTRY_MODE) == 0 {
        graph_not_installed(m);
        return;
    }
    graph_defaults_active(m);
    m.set_cost(1_279);
}

fn normalize_overlay_pointer(overlay: crate::shims::machine::Ref) -> crate::shims::machine::Ref {
    let raw = overlay.raw();
    let offset = raw as u16;
    let segment = (raw >> 16) as u16;
    crate::shims::machine::Ref::from_raw(
        u32::from(segment.wrapping_add(offset.wrapping_add(32) >> 4)) << 16,
    )
}

fn copy_font_path(m: &mut dyn Machine, base: u32, path: crate::shims::machine::Ref) -> String {
    let destination = base + u32::from(FONT_PATH);
    if path.is_null() {
        m.write8(destination, 0);
        return String::new();
    }
    let mut value = m.read_string(m.bytes_of(path));
    write_c_string(m, destination, &value);
    if !value.is_empty() && !value.ends_with(':') && !value.ends_with('\\') {
        value.push('\\');
        write_c_string(m, destination, &value);
    }
    value
}

fn load_graphics_driver(m: &mut dyn Machine, base: u32, driver: u16, path: &str) -> bool {
    let entry = base + DRIVER_ENTRIES + u32::from(driver) * DRIVER_ENTRY_BYTES;
    let name = format!("{}.BGI", m.read_string(entry));
    write_c_string(m, base + u32::from(DRIVER_NAME), &name);

    let resident = m.read_ref(entry + DRIVER_ENTRY_ALLOCATION);
    m.write_ref(base + DETECTED_DRIVER_IMAGE, resident);
    if !resident.is_null() {
        m.write_ref(base + DRIVER_ALLOCATION, m.null_ref());
        m.write16(base + DRIVER_ALLOCATION_SIZE, 0);
        return true;
    }

    let size = match open_graphics_file(m, base, path, &name, 0xFFFC) {
        Ok(size) => size,
        Err(_) => return false,
    };
    m.write16(base + DRIVER_ALLOCATION_SIZE, size);
    let allocation = allocate_graphics_memory(m, base + DRIVER_ALLOCATION, size);
    if allocation.is_null() {
        close_graphics_file(m, base);
        m.write16(base + GRAPHICS_ERROR, 0xFFFB);
        return false;
    }
    if !read_graphics_file(m, base, 0, size, allocation) {
        release_graphics_memory(m, base + DRIVER_ALLOCATION, size);
        return false;
    }
    if register_far_bgi_driver(m, allocation) != driver {
        close_graphics_file(m, base);
        m.write16(base + GRAPHICS_ERROR, 0xFFFC);
        release_graphics_memory(m, base + DRIVER_ALLOCATION, size);
        return false;
    }

    m.write_ref(
        base + DETECTED_DRIVER_IMAGE,
        m.read_ref(entry + DRIVER_ENTRY_ALLOCATION),
    );
    close_graphics_file(m, base);
    true
}

/// Original: MAJIK+0x00B29 (`initgraph`), entered by far call.
///
/// This is the full BGI orchestration path: optional installed-driver probes,
/// GRAPH autodetection, driver search/load/relocation, graphics-buffer
/// allocation, device installation, state capture and deterministic defaults.
/// File and heap services stay expressed as typed operations rather than DOS
/// interrupts or assembly escape hatches.
pub fn init_graph_abi(m: &mut dyn Machine) {
    let graph_driver = m.ref_arg(0);
    let graph_mode = m.ref_arg(2);
    let path = m.ref_arg(4);
    let driver_at = m.bytes_of(graph_driver);
    let mode_at = m.bytes_of(graph_mode);
    let base = graphics_data(m);

    let overlay = m.read_ref(base + 0x94);
    m.write_ref(
        base + SAVED_DRIVER_IMAGE,
        normalize_overlay_pointer(overlay),
    );

    if m.read16(driver_at) == 0 {
        let count = m.read16(base + DRIVER_COUNT);
        for driver in 0..count {
            if m.read16(driver_at) != 0 {
                break;
            }
            let entry = base + DRIVER_ENTRIES + u32::from(driver) * DRIVER_ENTRY_BYTES;
            let detect = m.read_ref(entry + DRIVER_ENTRY_DETECT);
            if detect.is_null() {
                continue;
            }
            let detected_mode = m.call_with(detect, &[]);
            if (detected_mode as i16) >= 0 {
                m.write16(base + CURRENT_DRIVER, driver);
                m.write16(driver_at, driver + 128);
                m.write16(mode_at, detected_mode);
                break;
            }
        }
    }

    crate::shims::driver::autodetect(m, base + CURRENT_DRIVER, driver_at, mode_at);
    if (m.read16(driver_at) as i16) < 0 {
        m.write16(base + GRAPHICS_ERROR, 0xFFFE);
        m.write16(driver_at, 0xFFFE);
        close_driver_state(m, base);
        m.set_cost(101);
        return;
    }

    m.write16(base + CURRENT_MODE, m.read16(mode_at));
    let font_path = copy_font_path(m, base, path);
    if m.read16(driver_at) > 128 {
        m.write16(base + CURRENT_DRIVER, m.read16(driver_at) & 127);
    }
    let driver = m.read16(base + CURRENT_DRIVER);
    if !load_graphics_driver(m, base, driver, &font_path) {
        m.write16(driver_at, m.read16(base + GRAPHICS_ERROR));
        close_driver_state(m, base);
        m.set_cost(0);
        return;
    }

    let workspace = base + u32::from(DRIVER_WORKSPACE);
    for index in 0..69 {
        m.write8(workspace + index, 0);
    }
    let graphics_size = m.read16(base + GRAPHICS_BUFFER_SIZE);
    let graphics_buffer = allocate_graphics_memory(m, workspace + 12, graphics_size);
    if graphics_buffer.is_null() {
        m.write16(base + GRAPHICS_ERROR, 0xFFFB);
        m.write16(driver_at, 0xFFFB);
        let driver_size = m.read16(base + DRIVER_ALLOCATION_SIZE);
        release_graphics_memory(m, base + DRIVER_ALLOCATION, driver_size);
        close_driver_state(m, base);
        m.set_cost(0);
        return;
    }

    m.write8(workspace + 1, 0);
    m.write8(workspace + 22, 0);
    m.write_ref(base + GRAPHICS_BUFFER, graphics_buffer);
    m.write_ref(workspace + 38, graphics_buffer);
    m.write16(workspace + 16, graphics_size);
    m.write16(workspace + 42, graphics_size);
    m.write_ref(
        workspace + 26,
        m.ref_within(GRAPHICS_DATA, GRAPHICS_ERROR as u16),
    );
    let workspace_ref = m.ref_within(GRAPHICS_DATA, DRIVER_WORKSPACE);
    let install = if m.read8(base + GRAPH_ACTIVE) != 0 {
        false
    } else {
        true
    };
    crate::shims::driver::install_device(m, workspace_ref, install);

    let source = m.read_ref(base + DRIVER_STATE_OFFSET);
    let source_bytes = m.bytes_of(source);
    for index in 0..DRIVER_STATE_BYTES {
        m.write8(
            base + DRIVER_STATE_STORAGE + index,
            m.read8(source_bytes + index),
        );
    }
    crate::shims::driver::initialise_device(m, workspace_ref);
    let driver_error = u16::from(m.read8(base + DRIVER_STATE_STORAGE));
    if driver_error != 0 {
        m.write16(base + GRAPHICS_ERROR, driver_error);
        close_driver_state(m, base);
        m.set_cost(0);
        return;
    }

    m.write16(base + ACTIVE_DRIVER_WORKSPACE, DRIVER_WORKSPACE);
    m.write16(base + ACTIVE_DRIVER, DRIVER_STATE_STORAGE as u16);
    let maximum_mode = crate::shims::driver::highest_mode(m);
    m.write16(base + MAXIMUM_MODE, maximum_mode);
    m.write16(
        base + X_ASPECT,
        m.read16(base + DRIVER_STATE_STORAGE + DRIVER_X_ASPECT),
    );
    m.write16(base + Y_ASPECT, 10_000);
    m.write8(base + GRAPH_ACTIVE, 3);
    m.write16(base + REGISTRY_MODE, 3);
    graph_defaults_active(m);
    m.write16(base + GRAPHICS_ERROR, 0);
    // The real EGAVGA path is 3,955 instructions end to end. Calls that still
    // execute through the machine (allocator and driver vectors) retire 1,947
    // of those themselves, leaving this orchestration layer to charge 2,008.
    m.set_cost(2_008);
}

/// Original: MAJIK+0x00F28 (`setgraphmode`), entered by far call.
///
/// A valid mode is installed through GRAPH, its nineteen-byte driver state is
/// copied out of the overlay, and the same verified defaults used by
/// `initgraph` are applied. Driver-image ownership rotates before the mode
/// change so an embedded image can be reclaimed later by `closegraph`.
pub fn set_graph_mode_abi(m: &mut dyn Machine) {
    let mode = m.arg16(0);
    let base = graphics_data(m);
    if m.read16(base + REGISTRY_MODE) == 2 {
        m.set_cost(13);
        return;
    }
    if (mode as i16) > (m.read16(base + MAXIMUM_MODE) as i16) {
        m.write16(base + GRAPHICS_ERROR, 0xFFF6);
        m.set_cost(17);
        return;
    }

    let had_active_image = !m.read_ref(base + ACTIVE_DRIVER_IMAGE).is_null();
    if had_active_image {
        let active = m.read_ref(base + ACTIVE_DRIVER_IMAGE);
        m.write_ref(base + SAVED_DRIVER_IMAGE, active);
        m.write_ref(base + ACTIVE_DRIVER_IMAGE, m.null_ref());
    }

    m.write16(base + CURRENT_MODE, mode);
    crate::shims::driver::set_graph_mode(m, mode);

    let source = m.read_ref(base + DRIVER_STATE_OFFSET);
    let source_bytes = m.bytes_of(source);
    for index in 0..DRIVER_STATE_BYTES {
        m.write8(
            base + DRIVER_STATE_STORAGE + index,
            m.read8(source_bytes + index),
        );
    }
    m.write16(base + ACTIVE_DRIVER, DRIVER_STATE_STORAGE as u16);
    m.write16(base + ACTIVE_DRIVER_WORKSPACE, DRIVER_WORKSPACE);
    m.write16(
        base + X_ASPECT,
        m.read16(base + DRIVER_STATE_STORAGE + DRIVER_X_ASPECT),
    );
    m.write16(base + Y_ASPECT, 10_000);
    graph_defaults_active(m);

    // The active-image branch is five instructions longer in the executable.
    m.set_cost(if had_active_image { 1_429 } else { 1_424 });
}

fn release_graphics_memory(m: &mut dyn Machine, pointer_at: u32, size: u16) {
    let allocation = m.read_ref(pointer_at);
    if !allocation.is_null() && size != 0 {
        let raw = allocation.raw();
        let free = m.ref_at(m.image(FREE_GRAPHICS_MEMORY));
        m.call_with(free, &[raw as u16, (raw >> 16) as u16, size]);
    }
    m.write_ref(pointer_at, m.null_ref());
}

fn allocate_graphics_memory(
    m: &mut dyn Machine,
    pointer_at: u32,
    size: u16,
) -> crate::shims::machine::Ref {
    let allocate = m.ref_at(m.image(GET_GRAPHICS_MEMORY));
    let offset = m.call_with(allocate, &[size]);
    let allocation = m.ref_in(Reg::Dx, Reg::Ax);
    debug_assert_eq!(offset, m.reg(Reg::Ax));
    m.write_ref(pointer_at, allocation);
    allocation
}

fn close_graphics_file(m: &mut dyn Machine, base: u32) {
    m.dos_close(m.read16(base + GRAPHICS_FILE_HANDLE));
}

fn open_graphics_file_name(
    m: &mut dyn Machine,
    base: u32,
    name: &str,
    invalid_error: u16,
) -> Result<u16, u16> {
    m.dos_open_named(name, false);
    if m.flag(Flag::Carry) {
        return Err(0xFFFD);
    }
    let handle = m.reg(Reg::Ax);
    m.write16(base + GRAPHICS_FILE_HANDLE, handle);
    m.dos_seek(handle, 0, 2);
    let size = (u32::from(m.reg(Reg::Dx)) << 16) | u32::from(m.reg(Reg::Ax));
    if m.flag(Flag::Carry) || size == 0 || size > 0x7FFF {
        close_graphics_file(m, base);
        return Err(invalid_error);
    }
    Ok(size as u16)
}

fn open_graphics_file(
    m: &mut dyn Machine,
    base: u32,
    path: &str,
    name: &str,
    invalid_error: u16,
) -> Result<u16, u16> {
    let full_name = format!("{path}{name}");
    match open_graphics_file_name(m, base, &full_name, invalid_error) {
        Ok(size) => {
            m.write16(base + GRAPHICS_ERROR, 0);
            Ok(size)
        }
        Err(_) => match open_graphics_file_name(m, base, name, invalid_error) {
            Ok(size) => {
                m.write16(base + GRAPHICS_ERROR, 0);
                Ok(size)
            }
            Err(error) => {
                m.write16(base + GRAPHICS_ERROR, error);
                Err(error)
            }
        },
    }
}

fn read_graphics_file(
    m: &mut dyn Machine,
    base: u32,
    offset: u16,
    size: u16,
    destination: crate::shims::machine::Ref,
) -> bool {
    let handle = m.read16(base + GRAPHICS_FILE_HANDLE);
    m.dos_seek(handle, i32::from(offset), 0);
    if !m.flag(Flag::Carry) {
        m.dos_read(handle, m.bytes_of(destination), size);
    }
    if !m.flag(Flag::Carry) {
        return true;
    }
    close_graphics_file(m, base);
    m.write16(base + GRAPHICS_ERROR, 0xFFF4);
    false
}

/// Original: MAJIK+0x017EC (`settextstyle`), entered by far call.
///
/// The resident/default cases remain entirely in memory. A stroked font that
/// is not resident follows Borland's original CHR search, paragraph-aligned
/// allocation, registration and ownership transfer; rejection falls back to
/// the default font and size one after preserving the precise BGI error.
pub fn set_text_style_abi(m: &mut dyn Machine) {
    let mut font = m.arg16(0);
    let direction = m.arg16(1);
    let mut size = m.arg16(2);
    let base = graphics_data(m);
    let active_driver = base + u32::from(m.read16(base + ACTIVE_DRIVER));
    let mut selected_entry = None;
    let driver_kind = m.read8(active_driver + 1);
    let mut path = if driver_kind == 3 && font != 0 {
        TextStylePath::Raster
    } else {
        TextStylePath::Default
    };

    if driver_kind != 3 && font != 0 {
        if (font as i16) < 0 || font > m.read16(base + FONT_COUNT) {
            m.write16(base + GRAPHICS_ERROR, 0xFFF2);
            font = 0;
            size = 1;
            let size_argument = m.argument_address(2);
            m.write16(m.bytes_of(size_argument), 1);
            path = TextStylePath::InvalidNumber;
        } else if font == m.read16(base + CURRENT_TEXT_SETTINGS) {
            path = TextStylePath::Current;
        } else {
            let entry = base + FONT_ENTRIES + u32::from(font - 1) * FONT_ENTRY_BYTES;
            selected_entry = Some(entry);
            // The executable's entry-index multiply leaves the high half of
            // DX zero, which the driver's byte-sized size load preserves.
            m.set_reg(Reg::Dx, 0);
            if font == m.read16(base + LOADED_FONT) {
                path = TextStylePath::AlreadyLoaded;
            } else {
                let old_font = m.read16(base + LOADED_FONT);
                let old_entry =
                    base.wrapping_add(FONT_ENTRIES + u32::from(old_font.wrapping_sub(1)) * 15);
                let old_size = m.read16(old_entry + FONT_ENTRY_ALLOCATION_SIZE);
                if old_size != 0 {
                    release_graphics_memory(m, old_entry + FONT_ENTRY_ALLOCATION, old_size);
                    m.write_ref(old_entry + FONT_ENTRY_IMAGE, m.null_ref());
                    m.write16(old_entry + FONT_ENTRY_ALLOCATION_SIZE, 0);
                }

                if m.read_ref(entry + FONT_ENTRY_IMAGE).is_null() {
                    path = TextStylePath::File;
                    let name = format!("{}.CHR", m.read_string(entry + FONT_ENTRY_NAME));
                    write_c_string(m, base + u32::from(FONT_NAME), &name);
                    let font_path = m.read_string(base + u32::from(FONT_PATH));
                    let loaded = (|| {
                        let font_size = match open_graphics_file(m, base, &font_path, &name, 0xFFF3)
                        {
                            Ok(size) => size,
                            Err(error) => {
                                path = TextStylePath::FileMissing;
                                if error == 0xFFFD {
                                    m.write16(base + GRAPHICS_ERROR, 0xFFF8);
                                }
                                return None;
                            }
                        };
                        let holder_ref = m.scratch(4);
                        let holder = m.bytes_of(holder_ref);
                        let allocation =
                            allocate_graphics_memory(m, holder, font_size.wrapping_add(16));
                        if allocation.is_null() {
                            close_graphics_file(m, base);
                            m.write16(base + GRAPHICS_ERROR, 0xFFF7);
                            return None;
                        }
                        let raw = allocation.raw();
                        let segment = (raw >> 16) as u16;
                        let offset = raw as u16;
                        let aligned_segment = segment.wrapping_add(offset.wrapping_add(15) >> 4);
                        m.set_reg(Reg::Dx, aligned_segment);
                        m.set_reg(Reg::Ax, 0);
                        let aligned = m.ref_in(Reg::Dx, Reg::Ax);
                        if !read_graphics_file(m, base, 0, font_size, aligned) {
                            release_graphics_memory(m, holder, font_size.wrapping_add(16));
                            return None;
                        }
                        close_graphics_file(m, base);
                        let installed = register_far_bgi_font(m, aligned);
                        if installed != font {
                            release_graphics_memory(m, holder, font_size.wrapping_add(16));
                            m.write16(base + GRAPHICS_ERROR, 0xFFF3);
                            return None;
                        }
                        m.write_ref(entry + FONT_ENTRY_ALLOCATION, allocation);
                        m.write16(
                            entry + FONT_ENTRY_ALLOCATION_SIZE,
                            font_size.wrapping_add(16),
                        );
                        Some(())
                    })()
                    .is_some();
                    if !loaded {
                        font = 0;
                        size = 1;
                        let size_argument = m.argument_address(2);
                        m.write16(m.bytes_of(size_argument), 1);
                        selected_entry = None;
                    }
                } else {
                    path = TextStylePath::Resident;
                }

                if selected_entry.is_some() {
                    m.write16(base + LOADED_FONT, font);
                }
            }
        }
    }

    if let Some(entry) = selected_entry {
        m.write_ref(base + ACTIVE_FONT, m.read_ref(entry + FONT_ENTRY_IMAGE));
    }
    m.write16(base + CURRENT_TEXT_SETTINGS, font);
    m.write16(base + CURRENT_TEXT_SETTINGS + 2, direction);
    m.write16(base + CURRENT_TEXT_SETTINGS + 4, size);
    crate::shims::driver::set_text_style(m, font, direction, size);

    // Every price is an executable-oracle measurement. The successful file
    // path also retires instructions in its emulated heap and driver callees;
    // 193 is the remaining orchestration work needed to reach its 936 total.
    m.set_cost(match path {
        TextStylePath::Default => 75,
        TextStylePath::Raster => 76,
        TextStylePath::InvalidNumber => 80,
        TextStylePath::Current => 84,
        TextStylePath::AlreadyLoaded => 96,
        TextStylePath::Resident => 107,
        TextStylePath::FileMissing => 382,
        TextStylePath::File => 193,
    });
}

#[derive(Clone, Copy)]
enum TextStylePath {
    Default,
    Raster,
    InvalidNumber,
    Current,
    AlreadyLoaded,
    Resident,
    FileMissing,
    File,
}

fn close_driver_state(m: &mut dyn Machine, base: u32) {
    let default = m.ref_within(0, DEFAULT_DRIVER_IMAGE);
    m.write_ref(base + 0x235, default);
    m.write_ref(base + SAVED_DRIVER_IMAGE, default);
    m.write16(base + ACTIVE_DRIVER_WORKSPACE, DRIVER_WORKSPACE);
    m.write_ref(base + ACTIVE_DRIVER_IMAGE, m.null_ref());
    m.write_ref(base + 0x2B0, m.null_ref());
    m.write_ref(base + DRIVER_ALLOCATION, m.null_ref());
    m.write_ref(base + GRAPHICS_BUFFER, m.null_ref());

    let workspace = base + u32::from(DRIVER_WORKSPACE);
    for offset in [0x0C, 0x0E, 0x10, 0x26, 0x28, 0x2A] {
        m.write16(workspace + offset, 0);
    }
    m.write8(workspace + 0x16, 0);
    m.write16(base + X_ASPECT, 1);
    m.write16(base + Y_ASPECT, 1);
    m.write16(base + 0x2C5, 0);
    m.write16(base + REGISTRY_MODE, 0);
}

/// Original: MAJIK+0x00FF9 (`closegraph`), entered by far call.
pub fn close_graph_abi(m: &mut dyn Machine) {
    let base = graphics_data(m);
    if m.read8(base + GRAPH_ACTIVE) == 0 {
        m.write16(base + GRAPHICS_ERROR, u16::MAX);
        m.set_cost(13);
        return;
    }

    m.write8(base + GRAPH_ACTIVE, 0);
    restore_crt_mode_abi(m);
    let graphics_buffer_size = m.read16(base + GRAPHICS_BUFFER_SIZE);
    release_graphics_memory(m, base + GRAPHICS_BUFFER, graphics_buffer_size);

    if !m.read_ref(base + DRIVER_ALLOCATION).is_null() {
        let driver_allocation_size = m.read16(base + DRIVER_ALLOCATION_SIZE);
        release_graphics_memory(m, base + DRIVER_ALLOCATION, driver_allocation_size);
        let driver = u32::from(m.read16(base + CURRENT_DRIVER));
        let entry = base + DRIVER_ENTRIES + driver * DRIVER_ENTRY_BYTES;
        m.write_ref(entry + DRIVER_ENTRY_ALLOCATION, m.null_ref());
    }
    close_driver_state(m, base);

    for index in 0..20u32 {
        let entry = base + FONT_ENTRIES + index * FONT_ENTRY_BYTES;
        if m.read8(entry + FONT_ENTRY_NAME) != 0
            && m.read16(entry + FONT_ENTRY_ALLOCATION_SIZE) != 0
        {
            let size = m.read16(entry + FONT_ENTRY_ALLOCATION_SIZE);
            release_graphics_memory(m, entry + FONT_ENTRY_ALLOCATION, size);
            m.write_ref(entry + FONT_ENTRY_ALLOCATION, m.null_ref());
            m.write_ref(entry + FONT_ENTRY_IMAGE, m.null_ref());
            m.write16(entry + FONT_ENTRY_ALLOCATION_SIZE, 0);
        }
    }
    m.set_cost(251);
}

fn initialize_graphics_image(
    m: &mut dyn Machine,
    mut target_segment: u16,
    mut source_offset: u16,
    header: crate::shims::machine::Ref,
    length: u16,
) -> crate::shims::machine::Ref {
    let header_bytes = m.bytes_of(header);
    source_offset = source_offset.wrapping_add(m.read16(header_bytes));
    let misalignment = source_offset & 0x000F;
    m.write16(
        header_bytes,
        m.read16(header_bytes).wrapping_sub(misalignment),
    );
    target_segment = target_segment.wrapping_add(source_offset >> 4);
    source_offset &= 0x000F;

    m.set_reg(Reg::Dx, target_segment);
    m.set_reg(Reg::Ax, 0);
    if source_offset != 0 {
        let destination = m.segment_base(Reg::Dx);
        for index in 0..u32::from(length) {
            let byte = m.read8(destination + u32::from(source_offset) + index);
            m.write8(destination + index, byte);
        }
    }
    m.ref_in(Reg::Dx, Reg::Ax)
}

/// Original: MAJIK+0x00669 (`registerfarbgifont`), entered by far call.
pub fn register_far_bgi_font_abi(m: &mut dyn Machine) {
    let font = m.ref_arg(0);
    let result = register_far_bgi_font(m, font);
    m.set_reg(Reg::Ax, result);
}

fn register_far_bgi_font(m: &mut dyn Machine, font: crate::shims::machine::Ref) -> u16 {
    const FONT_MAGIC: u16 = 0x4B50;
    const HEADER_MARKER: u8 = 0x1A;
    const INVALID_FONT: u16 = 0xFFF3;
    const NO_REGISTRY_SLOT: u16 = 0xFFF5;

    let font_bytes = m.bytes_of(font);
    if m.read16(font_bytes) != FONT_MAGIC {
        m.write16(graphics_data(m) + GRAPHICS_ERROR, INVALID_FONT);
        m.set_reg(Reg::Ax, INVALID_FONT);
        m.set_cost(20);
        return INVALID_FONT;
    }

    let mut cursor = 0u16;
    loop {
        let byte = m.read8(m.bytes_of(m.ref_plus(font, cursor)));
        cursor = cursor.wrapping_add(1);
        if byte == HEADER_MARKER {
            break;
        }
    }
    let header = m.ref_plus(font, cursor);
    let header_bytes = m.bytes_of(header);
    if m.read8(header_bytes + 8) < 1 || m.read8(header_bytes + 10) > 1 {
        m.write16(graphics_data(m) + GRAPHICS_ERROR, INVALID_FONT);
        m.set_reg(Reg::Ax, INVALID_FONT);
        m.set_cost(30);
        return INVALID_FONT;
    }

    let font_data = m.ref_plus(header, 2);
    let font_data_bytes = m.bytes_of(font_data);
    let base = graphics_data(m);
    for index in 0..20u16 {
        let entry = base + FONT_ENTRIES + u32::from(index) * FONT_ENTRY_BYTES;
        if equal_bytes(m, font_data_bytes, entry + FONT_ENTRY_NAME, 4) {
            let allocation_size = m.read16(entry + FONT_ENTRY_ALLOCATION_SIZE);
            release_graphics_memory(m, entry + FONT_ENTRY_ALLOCATION, allocation_size);
            m.write_ref(entry + FONT_ENTRY_ALLOCATION, m.null_ref());

            let raw = font.raw();
            let length = m.read16(header_bytes + 6);
            let installed =
                initialize_graphics_image(m, (raw >> 16) as u16, raw as u16, header, length);
            m.write_ref(entry + FONT_ENTRY_IMAGE, installed);
            m.write16(entry + FONT_ENTRY_ALLOCATION_SIZE, 0);
            m.set_reg(Reg::Ax, index + 1);
            m.set_cost(115 + 19 * u64::from(index));
            return index + 1;
        }
    }

    m.write16(base + GRAPHICS_ERROR, NO_REGISTRY_SLOT);
    m.set_reg(Reg::Ax, NO_REGISTRY_SLOT);
    m.set_cost(381);
    NO_REGISTRY_SLOT
}

/// Original: MAJIK+0x005AB (`registerfarbgidriver`), entered by far call.
pub fn register_far_bgi_driver_abi(m: &mut dyn Machine) {
    let driver = m.ref_arg(0);
    let result = register_far_bgi_driver(m, driver);
    m.set_reg(Reg::Ax, result);
}

fn register_far_bgi_driver(m: &mut dyn Machine, driver: crate::shims::machine::Ref) -> u16 {
    const DRIVER_MAGIC: u16 = 0x6B70;
    const HEADER_OFFSET: u16 = 0x80;
    const INVALID_DRIVER: u16 = 0xFFFC;
    const INVALID_VERSION: u16 = 0xFFEE;
    const NO_REGISTRY_SLOT: u16 = 0xFFF5;

    let driver_bytes = m.bytes_of(driver);
    let header = m.ref_plus(driver, HEADER_OFFSET);
    let header_bytes = m.bytes_of(header);
    let base = graphics_data(m);

    let reject = if m.read16(base + REGISTRY_MODE) == 3 {
        Some((NO_REGISTRY_SLOT, 21))
    } else if m.read16(driver_bytes) != DRIVER_MAGIC {
        Some((INVALID_DRIVER, 24))
    } else if m.read8(header_bytes + 6) < 2 || m.read8(header_bytes + 8) > 1 {
        Some((INVALID_VERSION, 27))
    } else {
        None
    };
    if let Some((error, cost)) = reject {
        m.write16(base + GRAPHICS_ERROR, error);
        m.set_reg(Reg::Ax, error);
        m.set_cost(cost);
        return error;
    }

    let count = m.read16(base + DRIVER_COUNT);
    for index in 0..count {
        let entry = base + DRIVER_ENTRIES + u32::from(index) * DRIVER_ENTRY_BYTES;
        if equal_bytes(m, header_bytes + 11, entry + DRIVER_ENTRY_FILE_NAME, 8) {
            let raw = driver.raw();
            let length = m.read16(header_bytes + 4);
            let installed =
                initialize_graphics_image(m, (raw >> 16) as u16, raw as u16, header, length);
            m.write_ref(entry + DRIVER_ENTRY_ALLOCATION, installed);
            m.write16(base + GRAPHICS_ERROR, 0);
            m.set_reg(Reg::Ax, index);
            m.set_cost(106 + 18 * u64::from(index));
            return index;
        }
    }

    m.write16(base + GRAPHICS_ERROR, NO_REGISTRY_SLOT);
    m.set_reg(Reg::Ax, NO_REGISTRY_SLOT);
    m.set_cost(51 + 18 * u64::from(count));
    NO_REGISTRY_SLOT
}

fn relative_target(m: &dyn Machine, dx: u16, dy: u16) -> (u16, u16) {
    let base = graphics_data(m);
    (
        m.read16(base + crate::shims::turbo_c::CURRENT_X)
            .wrapping_add(dx),
        m.read16(base + crate::shims::turbo_c::CURRENT_Y)
            .wrapping_add(dy),
    )
}

/// Original: MAJIK+0x011EB (`moverel`), entered by far call.
pub fn move_relative_abi(m: &mut dyn Machine) {
    let (x, y) = relative_target(m, m.arg16(0), m.arg16(1));
    crate::shims::turbo_c::move_to(m, x, y);
    // The caller cleans both arguments with POP CX, leaving Y in the register.
    m.set_reg(Reg::Cx, y);
    m.set_cost(67);
}

/// Original: MAJIK+0x01285 (`lineto`), entered by far call.
pub fn line_to_abi(m: &mut dyn Machine) {
    let (x, y) = (m.arg16(0), m.arg16(1));
    crate::shims::driver::dispatch_values(m, 0x0A, &[(Reg::Ax, x), (Reg::Bx, y)]);
    // The two POP CX instructions between calls are observable to operation 8.
    m.set_reg(Reg::Cx, y);
    crate::shims::turbo_c::move_to(m, x, y);
    m.set_reg(Reg::Cx, y);
    m.set_cost(100);
}

/// Original: MAJIK+0x012AA (`linerel`), entered by far call.
pub fn line_relative_abi(m: &mut dyn Machine) {
    let (dx, dy) = (m.arg16(0), m.arg16(1));
    let (x, y) = relative_target(m, dx, dy);
    crate::shims::driver::dispatch_values(m, 0x0A, &[(Reg::Ax, x), (Reg::Bx, y)]);
    m.set_reg(Reg::Cx, y);

    // The original reloads the current point after the first callback rather
    // than reusing its first calculation. Preserve that callback boundary.
    let (x, y) = relative_target(m, dx, dy);
    crate::shims::turbo_c::move_to(m, x, y);
    m.set_reg(Reg::Cx, y);
    m.set_cost(108);
}

fn scaled_radius(m: &dyn Machine, radius: u16) -> u16 {
    let base = graphics_data(m);
    let x = i32::from(m.read16(base + X_ASPECT) as i16);
    let y = i32::from(m.read16(base + Y_ASPECT) as i16);
    if y == 0 {
        return 0;
    }
    (i32::from(radius) * x / y) as u16
}

fn ellipse(
    m: &mut dyn Machine,
    x: u16,
    y: u16,
    start: u16,
    end: u16,
    radius: u16,
    scaled: u16,
    operation: u16,
) {
    crate::shims::driver::dispatch_values(m, 8, &[(Reg::Ax, x), (Reg::Bx, y)]);
    crate::shims::driver::dispatch_values(
        m,
        operation,
        &[
            (Reg::Ax, start),
            (Reg::Bx, end),
            (Reg::Cx, radius),
            (Reg::Dx, scaled),
        ],
    );
}

/// Original: MAJIK+0x0147D (`arc`), entered by far call.
pub fn arc_abi(m: &mut dyn Machine) {
    let args = [m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3), m.arg16(4)];
    let radius = args[4];
    let scaled = scaled_radius(m, radius);
    ellipse(m, args[0], args[1], args[2], args[3], radius, scaled, 0x14);
    m.set_cost(466);
}

/// Original: MAJIK+0x014A7 (`circle`), entered by far call.
pub fn circle_abi(m: &mut dyn Machine) {
    let args = [m.arg16(0), m.arg16(1), m.arg16(2)];
    let radius = args[2];
    let scaled = scaled_radius(m, radius);
    ellipse(m, args[0], args[1], 0, 360, radius, scaled, 0x14);
    m.set_cost(468);
}

/// Original: MAJIK+0x01508 (`pieslice`), entered by far call.
pub fn pie_slice_abi(m: &mut dyn Machine) {
    let args = [m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3), m.arg16(4)];
    let radius = args[4];
    let scaled = scaled_radius(m, radius);
    ellipse(m, args[0], args[1], args[2], args[3], radius, scaled, 0x16);
    m.set_cost(466);
}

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

/// Where the chosen fill pattern and colour are recorded, and what is noted
/// when one is refused.
const CHOSEN_FILL_PATTERN: u32 = 0x2D7;
const CHOSEN_FILL_COLOUR: u32 = 0x2D9;
const BAD_STYLE_NOTE: u32 = 0x2AE;
const BAD_STYLE: u16 = 0xFFF5;

/// Original: MAJIK+0x013B1 (0810:13B1), entered by far call, twice.
///
/// Choose a fill pattern and colour.
///
/// A pattern outside the range is refused by leaving a note and changing
/// nothing -- not the recorded fill, not the driver. So a caller that ignores
/// the note keeps drawing with whatever fill was set before, and the refusal is
/// only visible to a caller that goes looking for it.
///
/// The identity and field names are confirmed by the exact Turbo C 2.01
/// `GRAPHC` object: this public is `_setfillstyle`.
pub fn set_fill_style_abi(m: &mut dyn Machine) {
    let pattern = m.arg16(0);
    let colour = m.arg16(1);
    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);

    if !port::display::fill_pattern_is_valid(pattern) {
        m.write16(base + BAD_STYLE_NOTE, BAD_STYLE);
        return;
    }
    m.write16(base + CHOSEN_FILL_PATTERN, pattern);
    m.write16(base + CHOSEN_FILL_COLOUR, colour);
    crate::shims::driver::set_two_settings(m, pattern, colour);
}

/// Where the chosen line style, user pattern, and thickness are recorded.
const CHOSEN_LINE_STYLE: u32 = 0x2D1;
const CHOSEN_LINE_PATTERN: u32 = 0x2D3;
const CHOSEN_LINE_THICKNESS: u32 = 0x2D5;

/// Original: MAJIK+0x012FD (0810:12FD), entered by far call, twice.
///
/// Choose a line style.
///
/// Refused the same way as a fill pattern: a note, and nothing else changed.
/// The two limits differ -- five styles and four thickness values -- so a
/// number valid as one is not necessarily valid as the other.
///
/// The identity and field names are confirmed by the exact Turbo C 2.01
/// `GRAPHC` object: this public is `_setlinestyle`.
pub fn set_line_style_abi(m: &mut dyn Machine) {
    let style = m.arg16(0);
    let pattern = m.arg16(1);
    let thickness = m.arg16(2);
    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);

    if !port::display::line_style_is_valid(style, thickness) {
        m.write16(base + BAD_STYLE_NOTE, BAD_STYLE);
        return;
    }
    m.write16(base + CHOSEN_LINE_STYLE, style);
    m.write16(base + CHOSEN_LINE_PATTERN, pattern);
    m.write16(base + CHOSEN_LINE_THICKNESS, thickness);
    crate::shims::driver::draw_recorded(m, style, pattern, thickness);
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
    let pattern = m.ref_arg(0);
    let requested = m.arg16(2);
    install_fill_pattern(m, pattern, requested);
}

fn install_fill_pattern(m: &mut dyn Machine, pattern: crate::shims::machine::Ref, requested: u16) {
    let supported = crate::shims::driver::read_driver_value(m);
    let base = m.image(crate::shims::turbo_c::PROGRAM_DATA);

    if supported < requested {
        m.write16(base + BAD_STYLE_NOTE, BAD_STYLE);
        return;
    }
    m.write16(base + CHOSEN_FILL_PATTERN, USER_STYLE);
    m.write16(base + CHOSEN_FILL_COLOUR, requested);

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
    install_palette(m, palette);
}

fn install_palette(m: &mut dyn Machine, palette: crate::shims::machine::Ref) {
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
    call_paced(
        m,
        &mut pending,
        LIBRARY,
        DRAWING_PAGE,
        &[FIRST_PAGE_SELECTED],
    );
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
