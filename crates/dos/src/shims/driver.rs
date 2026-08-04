//! Reaching the graphics driver.
//!
//! The driver is loaded from disk at run time and reached through one slot: a
//! far pointer at a fixed place in its own data block. Every drawing operation
//! goes through that slot with a number in SI saying which one, so the thirty-odd
//! wrappers in this program differ only in the number and in which registers
//! they load first.
//!
//! That is why they are a table here rather than thirty functions.

use crate::shims::machine::{Machine, Ref, Reg};

/// Where the driver's data block number is kept, as a load-image offset, and
/// where the dispatch pointer sits within that block.
const DRIVER_BLOCK: u32 = 0x1C2;
const DISPATCH: u32 = 0x231;

/// How a wrapper gets an argument into a register.
///
/// Not every argument is a whole word: some are bytes, and a byte argument
/// still occupies a whole word on the stack, so the two differ in what reaches
/// the register and not in where they come from.
#[derive(Clone, Copy)]
pub enum Load {
    /// A whole word into a register.
    Word(Reg),
    /// The low byte only, leaving the register's high half as it was.
    LowByte(Reg),
    /// The high byte only.
    HighByte(Reg),
    /// The low byte, zero-extended over the whole register.
    ZeroExtended(Reg),
    /// A pointer into the driver's buffer register pair, advanced by this many
    /// bytes. One wrapper steps past a length byte at the front.
    Buffer(u16),
    /// A pointer written into the driver's own state rather than a register.
    StoredPointer(u32),
}

/// Which registers a wrapper loads from its arguments before dispatching.
#[derive(Clone, Copy)]
pub struct Wrapper {
    /// The driver operation, as it arrives in SI.
    pub operation: u16,
    /// Which argument word becomes what. Given by index rather than in order,
    /// because a pointer occupies two words and the wrappers do not load them
    /// in the order they arrive.
    pub arguments: &'static [(u16, Load)],
    /// A register whose low byte is cleared before dispatch.
    pub cleared: Option<Reg>,
    /// A driver setting written from the low byte of AL before dispatch, and
    /// one read back into the high byte of AX.
    pub writes_setting: Option<u32>,
    pub reads_setting: Option<u32>,
    /// A register set to a fixed value before dispatch.
    pub fixed: Option<(Reg, u16)>,
    /// Bits set in a register before dispatch, on top of whatever was loaded.
    pub raised: Option<(Reg, u16)>,
    /// Bits set only when the named argument is nought -- so the flag means
    /// "the caller did not ask for the other thing" rather than "the caller
    /// asked for this".
    pub raised_unless: Option<(u16, Reg, u16)>,
    /// Driver settings written from the low byte of a register.
    pub stores: &'static [(u32, Reg)],
    /// Where the answer comes from, when it is not whatever the driver left in
    /// AX.
    pub answers_with: Option<Reg>,
    /// Answered with the whole buffer pointer the driver left behind.
    pub answers_with_buffer: bool,
}

/// A wrapper that only dispatches.
pub const fn plain(operation: u16) -> Wrapper {
    Wrapper {
        operation,
        arguments: &[],
        cleared: None,
        writes_setting: None,
        reads_setting: None,
        fixed: None,
        raised: None,
        raised_unless: None,
        stores: &[],
        answers_with: None,
        answers_with_buffer: false,
    }
}

/// Dispatch with values the caller already has, rather than off the stack.
///
/// For the wrappers that are reached from another port rather than from the
/// original's own code.
pub fn dispatch_values(m: &mut dyn Machine, operation: u16, values: &[(Reg, u16)]) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let target = m.read_ref(m.bytes_of(data) + DISPATCH);
    let (si, di) = (m.reg(Reg::Si), m.reg(Reg::Di));

    for (register, value) in values {
        m.set_reg(*register, *value);
    }
    m.set_reg(Reg::Si, operation);
    m.call_through(target, data);
    m.set_reg(Reg::Si, si);
    m.set_reg(Reg::Di, di);
}

/// Load the arguments into their registers and dispatch to the driver.
pub fn dispatch(m: &mut dyn Machine, wrapper: &Wrapper) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let target = m.read_ref(m.bytes_of(data) + DISPATCH);

    // The wrappers save these around the dispatch, so the operation number the
    // driver is given in SI does not leak back to the caller.
    let (si, di) = (m.reg(Reg::Si), m.reg(Reg::Di));

    for (index, load) in wrapper.arguments {
        match load {
            Load::Word(register) => {
                let value = m.arg16(*index);
                m.set_reg(*register, value);
            }
            Load::LowByte(register) => {
                let value = m.arg16(*index);
                let whole = (m.reg(*register) & 0xFF00) | (value & 0x00FF);
                m.set_reg(*register, whole);
            }
            Load::HighByte(register) => {
                let value = m.arg16(*index);
                let whole = (m.reg(*register) & 0x00FF) | (value << 8);
                m.set_reg(*register, whole);
            }
            Load::ZeroExtended(register) => {
                let value = m.arg16(*index) & 0x00FF;
                m.set_reg(*register, value);
            }
            Load::StoredPointer(offset) => {
                let pointer = m.ref_arg(*index);
                let at = m.bytes_of(data) + offset;
                m.write_ref(at, pointer);
            }
            Load::Buffer(past) => {
                let pointer = m.ref_arg(*index);
                let moved = m.ref_plus(pointer, *past);
                m.set_buffer(moved);
            }
        }
    }
    if let Some((register, value)) = wrapper.fixed {
        m.set_reg(register, value);
    }
    if let Some((register, bits)) = wrapper.raised {
        let raised = m.reg(register) | bits;
        m.set_reg(register, raised);
    }
    if let Some((index, register, bits)) = wrapper.raised_unless {
        if m.arg16(index) & 0x00FF == 0 {
            let raised = m.reg(register) | bits;
            m.set_reg(register, raised);
        }
    }
    for (offset, register) in wrapper.stores {
        let value = m.reg(*register) as u8;
        let at = m.bytes_of(data) + offset;
        m.write8(at, value);
    }
    if let Some(register) = wrapper.cleared {
        let whole = m.reg(register) & 0xFF00;
        m.set_reg(register, whole);
    }
    if let Some(offset) = wrapper.writes_setting {
        let value = m.reg(Reg::Ax) as u8;
        let at = m.bytes_of(data) + offset;
        m.write8(at, value);
    }
    if let Some(offset) = wrapper.reads_setting {
        let value = m.read8(m.bytes_of(data) + offset);
        let whole = (m.reg(Reg::Ax) & 0x00FF) | (u16::from(value) << 8);
        m.set_reg(Reg::Ax, whole);
    }
    m.set_reg(Reg::Si, wrapper.operation);
    m.call_through(target, data);
    if wrapper.answers_with_buffer {
        let answer = m.buffer();
        m.set_ref_result(answer);
    } else if let Some(register) = wrapper.answers_with {
        let value = m.reg(register);
        m.set_reg(Reg::Ax, value);
    }

    m.set_reg(Reg::Si, si);
    m.set_reg(Reg::Di, di);
}

/// Original: MAJIK+0x01D3B (0810:1D3B), entered by far call, 107 times.
///
/// Draw at a point: the driver's operation eight, with the two coordinates in
/// AX and BX.
pub fn draw_point_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::Word(Reg::Ax)), (1, Load::Word(Reg::Bx))],
            ..plain(8)
        },
    );
}

/// Original: MAJIK+0x021EC (0810:21EC), entered by far call, 143 times.
///
/// Operation forty-eight, with a point and a byte. The byte goes into DL alone,
/// so whatever was in DH reaches the driver untouched -- the wrapper does not
/// clear it, and the driver is entitled to notice.
pub fn draw_point_with_byte_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[
                (0, Load::Word(Reg::Ax)),
                (1, Load::Word(Reg::Bx)),
                (2, Load::LowByte(Reg::Dx)),
            ],
            ..plain(0x30)
        },
    );
}

/// Original: MAJIK+0x01D75 (0810:1D75), entered by far call, 96 times.
///
/// Operation twelve, with two points -- a line.
pub fn draw_line_abi(m: &mut dyn Machine) {
    let v = (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));
    draw_line(m, v.0, v.1, v.2, v.3);
}

pub fn draw_line(m: &mut dyn Machine, x1: u16, y1: u16, x2: u16, y2: u16) {
    dispatch_values(
        m,
        0x0C,
        &[(Reg::Ax, x1), (Reg::Bx, y1), (Reg::Cx, x2), (Reg::Dx, y2)],
    );
}

/// Original: MAJIK+0x0133E (0810:133E), entered by far call, 24 times.
///
/// Draw a rectangle as four lines: top, right, bottom, left.
///
/// An outline and not a fill, and the corners are drawn twice -- each line ends
/// where the next begins. With a solid style that is invisible; with a pattern
/// or an inverting mode it is not, because the corner pixels get the operation
/// applied to them twice.
pub fn draw_rectangle_outline_abi(m: &mut dyn Machine) {
    let (left, top, right, bottom) = (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));
    draw_line(m, left, top, right, top);
    draw_line(m, right, top, right, bottom);
    draw_line(m, right, bottom, left, bottom);
    draw_line(m, left, bottom, left, top);
}

/// Original: MAJIK+0x01D24 (0810:1D24), entered by far call, 6 times.
///
/// Operation four, taking nothing.
pub fn driver_operation_four_abi(m: &mut dyn Machine) {
    dispatch(m, &plain(4));
}

/// Original: MAJIK+0x01A4D (0810:1A4D), entered by far call.
///
/// Tell the installed driver that the caller has finished a device operation.
/// This is the GRAPH module's command-six wrapper, not the overlay's bare
/// command-six vector.
pub fn post_device_abi(m: &mut dyn Machine) {
    dispatch(m, &plain(6));
}

/// Reinstall a BGI device around the caller's workspace.
///
/// The workspace's byte at offset twenty-two selects whether the driver sees
/// that workspace with AH set, or the library's built-in BGI address with AX
/// cleared. The driver returns the state pointer stored in the public
/// `_StatOfs`/`_StatSeg` pair.
fn reinstall_device(m: &mut dyn Machine, workspace: Ref) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let bytes = m.bytes_of(data);
    let mut high_mode = u16::from(m.read8(bytes + 0x6F9));
    if m.read8(bytes + 0x6F8) == 5 {
        high_mode = 3;
    }
    let mode = u16::from(m.read8(bytes + 0x6F7));
    let request = if m.read8(m.bytes_of(workspace) + 22) != 0 {
        m.set_buffer(workspace);
        0x0100
    } else {
        m.set_buffer(m.read_ref(bytes + 0x235));
        0
    };

    dispatch_values(
        m,
        0,
        &[(Reg::Ax, request), (Reg::Cx, (high_mode << 8) | mode)],
    );
    let state = m.buffer();
    m.write_ref(bytes + 0x2B4, state);
}

/// Original: MAJIK+0x01A64 (0810:1A64), entered by far call.
///
/// Reset the saved text-mode marker and fall through to the common reinstall
/// path, exactly as the adjacent original entry points do.
pub fn install_device_abi(m: &mut dyn Machine) {
    // The entry instruction precedes the shared prologue and still sees the
    // caller's DS. Preserve that observable distinction for direct callers.
    m.write8(m.data() + 0x6FF, 0xFF);
    let workspace = m.ref_arg(0);
    install_device(m, workspace, false);
}

/// Original: MAJIK+0x01A69 (0810:1A69), entered by far call.
pub fn reinstall_device_abi(m: &mut dyn Machine) {
    let workspace = m.ref_arg(0);
    install_device(m, workspace, false);
}

pub fn install_device(m: &mut dyn Machine, workspace: Ref, fresh: bool) {
    if fresh {
        // A typed GRAPHC caller shares GRAPH's DGROUP in the linked executable.
        let data = m.block_at(m.image(DRIVER_BLOCK));
        m.write8(m.bytes_of(data) + 0x6FF, 0xFF);
    }
    reinstall_device(m, workspace);
}

/// Preserve the text mode and equipment byte before a graphics mode is
/// installed. This is the ordinary Rust form of the near helper at 0x1A0E.
fn save_text_mode(m: &mut dyn Machine, data: Ref) {
    let bytes = m.bytes_of(data);
    if m.read8(bytes + 0x6FF) != 0xFF {
        return;
    }
    if m.read8(bytes + 0x98) == 0xA5 {
        m.write8(bytes + 0x6FF, 0);
        return;
    }

    let request = (m.reg(Reg::Ax) & 0x00FF) | 0x0F00;
    m.set_reg(Reg::Ax, request);
    m.bios_video();
    m.write8(bytes + 0x6FF, m.reg(Reg::Ax) as u8);

    let equipment = m.read8(0x410);
    m.write8(bytes + 0x700, equipment);
    let driver = m.read8(bytes + 0x6F8);
    if driver != 5 && driver != 7 {
        m.write8(0x410, (equipment & 0xCF) | 0x20);
    }
    m.set_reg(Reg::Ax, u16::from(equipment));
}

/// Original: MAJIK+0x01CFF (0810:1CFF), entered by far call.
///
/// Save the current text mode, retain the workspace pointer, and pass it to
/// driver operation two.
pub fn initialise_device_abi(m: &mut dyn Machine) {
    let workspace = m.ref_arg(0);
    initialise_device(m, workspace);
}

pub fn initialise_device(m: &mut dyn Machine, workspace: Ref) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    save_text_mode(m, data);
    m.write_ref(m.bytes_of(data) + 0x6FB, workspace);
    m.set_buffer(workspace);
    dispatch_values(m, 2, &[]);
}

/// Original: MAJIK+0x01AD9 (0810:1AD9), entered by far call.
///
/// Save the text mode, reinstall valid modes zero through nine, then always
/// activate the retained device workspace through operation two.
pub fn set_graph_mode_abi(m: &mut dyn Machine) {
    let mode = m.arg16(0);
    set_graph_mode(m, mode);
}

pub fn set_graph_mode(m: &mut dyn Machine, mode: u16) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let bytes = m.bytes_of(data);
    save_text_mode(m, data);
    let mode = mode & 0x00FF;
    let workspace = m.read_ref(bytes + 0x6FB);
    if mode < 10 {
        m.write8(bytes + 0x6F7, mode as u8);
        reinstall_device(m, workspace);
        // The original cleans the two pushed workspace words into AX after
        // the far call; the second pop leaves the segment word there.
        m.set_reg(Reg::Ax, m.read16(bytes + 0x6FD));
    }
    m.set_buffer(workspace);
    dispatch_values(m, 2, &[]);
}

/// Original: MAJIK+0x01B0F (0810:1B0F), entered by far call.
///
/// Shut down the graphics driver and restore the saved BIOS mode/equipment
/// unless the auto-driver marker says there was no real text mode to restore.
pub fn restore_crt_mode_abi(m: &mut dyn Machine) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let bytes = m.bytes_of(data);
    let saved_mode = m.read8(bytes + 0x6FF);
    if saved_mode != 0xFF {
        dispatch_values(m, 6, &[]);
        if m.read8(bytes + 0x98) != 0xA5 {
            m.write8(0x410, m.read8(bytes + 0x700));
            m.set_reg(Reg::Ax, u16::from(saved_mode));
            m.bios_video();
        }
    }
    m.write8(bytes + 0x6FF, 0xFF);
}

const INTERNAL_DRIVER: u32 = 0x6F6;
const GRAPH_MODE: u32 = 0x6F7;
const GRAPH_DRIVER: u32 = 0x6F8;
const MAXIMUM_MODE: u32 = 0x6F9;
const INTERNAL_DRIVER_MAP: u32 = 0x226C;
const DEFAULT_MODE_MAP: u32 = 0x227A;
const MAXIMUM_MODE_MAP: u32 = 0x2288;

fn vga_present(m: &mut dyn Machine) -> bool {
    m.set_reg(Reg::Ax, 0x1A00);
    if !m.bios_video() || m.reg(Reg::Ax) as u8 != 0x1A {
        return false;
    }
    matches!(m.reg(Reg::Bx) as u8, 7 | 8 | 0x0B | 0x0C)
}

fn ega_information(m: &mut dyn Machine) -> bool {
    m.set_reg(Reg::Ax, 0x1200);
    m.set_reg(Reg::Bx, 0xFF10);
    m.set_reg(Reg::Cx, (m.reg(Reg::Cx) & 0xFF00) | 0x000F);
    if !m.bios_video() {
        return false;
    }
    let memory = m.reg(Reg::Cx) as u8 as i8;
    let features = (m.reg(Reg::Bx) >> 8) as u8 as i8;
    let switches = m.reg(Reg::Bx) as u8 as i8;
    memory < 12 && features <= 1 && switches <= 3
}

fn refine_ega(m: &mut dyn Machine, bytes: u32) {
    m.write8(bytes + GRAPH_DRIVER, 4);
    if (m.reg(Reg::Bx) >> 8) as u8 == 1 {
        m.write8(bytes + GRAPH_DRIVER, 5);
        return;
    }
    if port::display::classify_video_mode(m.reg(Reg::Cx) as u8) || m.reg(Reg::Bx) as u8 == 0 {
        return;
    }

    m.write8(bytes + GRAPH_DRIVER, 3);
    if vga_present(m) || (m.read16(0xC_0039) == 0x345A && m.read16(0xC_003B) == 0x3934) {
        m.write8(bytes + GRAPH_DRIVER, 9);
    }
}

fn hercules_kind(m: &mut dyn Machine) -> u8 {
    let mut changes = 0u8;
    let mut previous = m.port_in(0x3BA) & 0x80;
    for _ in 0..0x8000u32 {
        let current = m.port_in(0x3BA) & 0x80;
        if current != previous {
            previous = current;
            changes = changes.wrapping_add(1);
            if changes >= 10 {
                break;
            }
        }
    }
    if changes < 10 {
        return 0;
    }
    for _ in 0..0x8000u32 {
        if m.port_in(0x3BA) & 0x30 != 0x10 {
            return 1;
        }
    }
    2
}

fn pc3270_present(m: &mut dyn Machine) -> bool {
    m.set_reg(Reg::Ax, 0x3006);
    m.set_reg(Reg::Cx, 0);
    m.set_reg(Reg::Dx, 0);
    if !m.bios_video() || (m.reg(Reg::Cx) | m.reg(Reg::Dx)) == 0 {
        return false;
    }
    let description = m.segment_base(Reg::Cx) + u32::from(m.reg(Reg::Dx));
    let kind = m.read8(description + 2);
    (kind == 0 || kind == 2) && m.port_in(0x188) & 4 != 0
}

fn color_memory_present(m: &mut dyn Machine) -> bool {
    const CELL: u32 = 0xB_8000;
    let inverted = !m.read16(CELL);
    m.write16(CELL, inverted);
    m.read16(CELL) == inverted
}

fn detect_hardware(m: &mut dyn Machine, bytes: u32) {
    m.set_reg(Reg::Ax, (m.reg(Reg::Ax) & 0x00FF) | 0x0F00);
    m.bios_video();
    if m.reg(Reg::Ax) as u8 == 7 {
        if ega_information(m) {
            refine_ega(m, bytes);
            return;
        }
        if hercules_kind(m) != 0 {
            m.write8(bytes + GRAPH_DRIVER, 7);
            return;
        }
        if color_memory_present(m) {
            m.write8(bytes + GRAPH_DRIVER, 1);
        }
        return;
    }

    if ega_information(m) {
        refine_ega(m, bytes);
        return;
    }
    if pc3270_present(m) {
        m.write8(bytes + GRAPH_DRIVER, 10);
        return;
    }
    m.write8(bytes + GRAPH_DRIVER, 1);
    if vga_present(m) {
        m.write8(bytes + GRAPH_DRIVER, 2);
    }
}

fn apply_detected_driver(m: &mut dyn Machine, bytes: u32) {
    let driver = m.read8(bytes + GRAPH_DRIVER);
    if driver >= 14 {
        return;
    }
    let index = u32::from(driver);
    m.write8(
        bytes + INTERNAL_DRIVER,
        m.read8(m.image(INTERNAL_DRIVER_MAP) + index),
    );
    m.write8(
        bytes + GRAPH_MODE,
        m.read8(m.image(DEFAULT_MODE_MAP) + index),
    );
    m.write8(
        bytes + MAXIMUM_MODE,
        m.read8(m.image(MAXIMUM_MODE_MAP) + index),
    );
}

fn apply_explicit_driver(m: &mut dyn Machine, bytes: u32) {
    let driver = m.read8(bytes + GRAPH_DRIVER);
    if driver >= 14 {
        return;
    }
    let index = u32::from(driver);
    m.write8(
        bytes + MAXIMUM_MODE,
        m.read8(m.image(MAXIMUM_MODE_MAP) + index),
    );
    m.write8(
        bytes + INTERNAL_DRIVER,
        m.read8(m.image(INTERNAL_DRIVER_MAP) + index),
    );
}

fn detect_and_apply(m: &mut dyn Machine, bytes: u32) {
    m.write8(bytes + INTERNAL_DRIVER, 0xFF);
    m.write8(bytes + GRAPH_DRIVER, 0xFF);
    m.write8(bytes + GRAPH_MODE, 0);
    detect_hardware(m, bytes);
    apply_detected_driver(m, bytes);
}

fn write_detection_results(m: &mut dyn Machine, bytes: u32, driver_result: u32, mode_result: u32) {
    let driver = m.read8(bytes + GRAPH_DRIVER);
    m.write16(
        driver_result,
        if driver == 0xFF {
            0xFFFF
        } else {
            u16::from(driver)
        },
    );
    m.write16(mode_result, u16::from(m.read8(bytes + GRAPH_MODE)));
}

/// Original: MAJIK+0x01C5B (0810:1C5B), entered by far call.
///
/// Resolve an explicit BGI driver or run Borland's BIOS/port-I/O hardware
/// detector, then return the internal driver, public driver, and mode through
/// the caller's three pointers.
pub fn autodetect_abi(m: &mut dyn Machine) {
    let current_result = m.bytes_of(m.ref_arg(0));
    let driver_result = m.bytes_of(m.ref_arg(2));
    let mode_result = m.bytes_of(m.ref_arg(4));
    autodetect(m, current_result, driver_result, mode_result);
}

pub fn autodetect(m: &mut dyn Machine, current_result: u32, driver_result: u32, mode_result: u32) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let bytes = m.bytes_of(data);

    m.write8(bytes + INTERNAL_DRIVER, 0xFF);
    m.write8(bytes + GRAPH_MODE, 0);
    m.write8(bytes + MAXIMUM_MODE, 10);
    let requested_driver = m.read16(driver_result) as u8;
    m.write8(bytes + GRAPH_DRIVER, requested_driver);

    if requested_driver == 0 {
        detect_and_apply(m, bytes);
        write_detection_results(m, bytes, driver_result, mode_result);
        m.set_cost(110);
    } else {
        m.write8(bytes + GRAPH_MODE, m.read16(mode_result) as u8);
        if (requested_driver as i8) < 0 {
            m.set_cost(26);
            return;
        }
        apply_explicit_driver(m, bytes);
        m.set_cost(34);
    }
    m.write16(current_result, u16::from(m.read8(bytes + INTERNAL_DRIVER)));
}

/// Original: MAJIK+0x01CC2 (0810:1CC2), entered by far call.
///
/// Probe the hardware and report driver/mode while preserving the library's
/// previously selected internal driver.
pub fn detect_graph_abi(m: &mut dyn Machine) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let bytes = m.bytes_of(data);
    let driver_result = m.bytes_of(m.ref_arg(0));
    let mode_result = m.bytes_of(m.ref_arg(2));
    let saved_internal = m.read8(bytes + INTERNAL_DRIVER);

    detect_and_apply(m, bytes);
    write_detection_results(m, bytes, driver_result, mode_result);
    m.write8(bytes + INTERNAL_DRIVER, saved_internal);
    m.set_cost(97);
}

/// Original: MAJIK+0x01D58 (0810:1D58), entered by far call.
///
/// Continue the current line to one point through operation ten.
pub fn line_to_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::Word(Reg::Ax)), (1, Load::Word(Reg::Bx))],
            ..plain(0x0A)
        },
    );
}

/// Original: MAJIK+0x01D98 (0810:1D98), entered by far call.
///
/// Hand a caller-owned point array to polygon operation fourteen, selecting
/// the outline subcommand in AX.
pub fn draw_polygon_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::Word(Reg::Cx)), (1, Load::Buffer(0))],
            fixed: Some((Reg::Ax, 6)),
            ..plain(0x0E)
        },
    );
}

/// Original: MAJIK+0x01DB8 (0810:1DB8), entered by far call.
///
/// The filled polygon wrapper differs from [`draw_polygon_abi`] only in its
/// controller subcommand.
pub fn fill_polygon_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::Word(Reg::Cx)), (1, Load::Buffer(0))],
            fixed: Some((Reg::Ax, 7)),
            ..plain(0x0E)
        },
    );
}

/// Original: MAJIK+0x01DD8 (0810:1DD8), entered by far call.
///
/// Fill one rectangle through operation eighteen.
pub fn fill_bar_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[
                (0, Load::Word(Reg::Ax)),
                (1, Load::Word(Reg::Bx)),
                (2, Load::Word(Reg::Cx)),
                (3, Load::Word(Reg::Dx)),
            ],
            ..plain(0x12)
        },
    );
}

/// Original: MAJIK+0x01DFB (0810:1DFB), entered by far call.
///
/// Normalise the box, move to its near corner, then hand the opposite corner,
/// depth, and top-face flag to operation sixteen.
pub fn bar_3d_abi(m: &mut dyn Machine) {
    let (mut left, mut top, mut right, mut bottom) =
        (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));
    let depth = m.arg16(4);
    let top_flag = m.arg16(5) & 0x00FF;
    if (left as i16) > (right as i16) {
        std::mem::swap(&mut left, &mut right);
    }
    if (top as i16) < (bottom as i16) {
        std::mem::swap(&mut top, &mut bottom);
    }

    dispatch_values(m, 8, &[(Reg::Ax, left), (Reg::Bx, top)]);
    dispatch_values(
        m,
        0x10,
        &[
            (Reg::Ax, right),
            (Reg::Bx, bottom),
            (Reg::Cx, depth),
            (Reg::Dx, top_flag),
        ],
    );
}

/// Original: MAJIK+0x01E3C (0810:1E3C), entered by far call.
///
/// Move to the centre, then draw the requested angular span and radii.
pub fn ellipse_abi(m: &mut dyn Machine) {
    let args = [
        m.arg16(0),
        m.arg16(1),
        m.arg16(2),
        m.arg16(3),
        m.arg16(4),
        m.arg16(5),
    ];
    dispatch_values(m, 8, &[(Reg::Ax, args[0]), (Reg::Bx, args[1])]);
    dispatch_values(
        m,
        0x14,
        &[
            (Reg::Ax, args[2]),
            (Reg::Bx, args[3]),
            (Reg::Cx, args[4]),
            (Reg::Dx, args[5]),
        ],
    );
}

/// Original: MAJIK+0x01E6C (0810:1E6C), entered by far call.
///
/// A filled ellipse is three driver operations: move to its centre, fill by
/// radius, then trace the complete zero-to-360-degree outline.
pub fn filled_ellipse_abi(m: &mut dyn Machine) {
    let (x, y, x_radius, y_radius) = (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));
    dispatch_values(m, 8, &[(Reg::Ax, x), (Reg::Bx, y)]);
    dispatch_values(m, 0x18, &[(Reg::Ax, x_radius), (Reg::Bx, y_radius)]);
    dispatch_values(
        m,
        0x14,
        &[
            (Reg::Ax, 0),
            (Reg::Bx, 360),
            (Reg::Cx, x_radius),
            (Reg::Dx, y_radius),
        ],
    );
}

/// Original: MAJIK+0x01EA9 (0810:1EA9), entered by far call.
///
/// Move to the centre and ask operation twenty-two for a filled angular
/// sector.
pub fn sector_abi(m: &mut dyn Machine) {
    let args = [
        m.arg16(0),
        m.arg16(1),
        m.arg16(2),
        m.arg16(3),
        m.arg16(4),
        m.arg16(5),
    ];
    dispatch_values(m, 8, &[(Reg::Ax, args[0]), (Reg::Bx, args[1])]);
    dispatch_values(
        m,
        0x16,
        &[
            (Reg::Ax, args[2]),
            (Reg::Bx, args[3]),
            (Reg::Cx, args[4]),
            (Reg::Dx, args[5]),
        ],
    );
}

/// Original: MAJIK+0x01ED9 (0810:1ED9), entered by far call.
///
/// Ask the arc operation for its private six-word result and copy that result
/// into the caller's public `arccoordstype` buffer.
pub fn get_arc_coordinates_abi(m: &mut dyn Machine) {
    let destination = m.bytes_of(m.ref_arg(0));
    dispatch_values(m, 0x14, &[(Reg::Ax, 0xFFFF)]);
    let source = m.bytes_of(m.buffer());
    for index in 0..6 {
        let value = m.read16(source + index * 2);
        m.write16(destination + index * 2, value);
    }
}

/// Original: MAJIK+0x01F23 (0810:1F23), entered by far call, 4 times from 2
/// sites.
///
/// Operation fifty-eight with AL cleared, answering from CX rather than AX.
/// Whatever the driver leaves in AX is discarded.
pub fn read_driver_value_abi(m: &mut dyn Machine) {
    let value = read_driver_value(m);
    m.set_reg(Reg::Ax, value);
}

pub fn read_driver_value(m: &mut dyn Machine) -> u16 {
    let cleared = m.reg(Reg::Ax) & 0xFF00;
    dispatch_values(m, 0x3A, &[(Reg::Ax, cleared)]);
    m.reg(Reg::Cx)
}

/// Original: MAJIK+0x02017 (0810:2017), entered by far call.
///
/// Operation twenty-eight with a buffer, stepped one byte past its start --
/// the first byte is a length the driver is not shown.
pub fn driver_write_buffer_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::Buffer(1))],
            ..plain(0x1C)
        },
    );
}

/// Original: MAJIK+0x01F02 (0810:1F02), entered by far call, 69 times from 5
/// sites.
///
/// Operation thirty, which both writes a driver setting and reads another back
/// before dispatching. The written one comes from the caller; the read one is
/// handed to the driver in the high half of the same register. So one call
/// changes a setting and reports a different one.
pub fn set_driver_setting_abi(m: &mut dyn Machine) {
    let value = m.arg16(0);
    set_driver_setting(m, value);
}

pub fn set_driver_setting(m: &mut dyn Machine, value: u16) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let base = m.bytes_of(data);
    let low = value as u8;
    m.write8(base + 0x2B8, low);
    let paired = m.read8(base + 0x2B9);
    let both = (u16::from(paired) << 8) | u16::from(low);
    dispatch_values(m, 0x1E, &[(Reg::Ax, both)]);
}

/// Original: MAJIK+0x02249 (0810:2249), entered by far call, 1,312 times --
/// the busiest of all the wrappers.
///
/// Operation fifty-four: a rectangle in CX and DX, a buffer, and a byte.
pub fn draw_buffer_abi(m: &mut dyn Machine) {
    let (x, y) = (m.arg16(0), m.arg16(1));
    let buffer = m.ref_arg(2);
    let flags = m.arg16(4);
    draw_buffer(m, x, y, buffer, flags);
}

pub fn draw_buffer(m: &mut dyn Machine, x: u16, y: u16, buffer: Ref, flags: u16) {
    m.set_buffer(buffer);
    let low = (m.reg(Reg::Ax) & 0xFF00) | (flags & 0x00FF);
    dispatch_values(m, 0x36, &[(Reg::Cx, x), (Reg::Dx, y), (Reg::Ax, low)]);
}

/// Original: MAJIK+0x01BED (0810:1BED), entered by far call, twice.
///
/// Operation forty-two, taking two bytes -- the first into the *high* half of
/// AX and the second into the low, so the pair arrives as one word with the
/// arguments in the order they were written and not the order they were passed.
pub fn driver_two_bytes_abi(m: &mut dyn Machine) {
    let (high, low) = (m.arg16(0), m.arg16(1));
    driver_two_bytes(m, high, low);
}

pub fn driver_two_bytes(m: &mut dyn Machine, high: u16, low: u16) {
    let packed = ((high & 0x00FF) << 8) | (low & 0x00FF);
    dispatch_values(m, 0x2A, &[(Reg::Ax, packed)]);
}

/// Original: MAJIK+0x01FB3 (0810:1FB3), entered by far call, 3 times.
///
/// Operation twenty-six, with a zero-extended byte and AX fixed at all ones --
/// the constant is part of the request, not a leftover.
pub fn driver_select_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::ZeroExtended(Reg::Bx))],
            fixed: Some((Reg::Ax, 0xFFFF)),
            ..plain(0x1A)
        },
    );
}

/// Original: MAJIK+0x01F76 (0810:1F76), entered by far call.
///
/// Ask operation zero for a mode descriptor string and skip the private
/// length byte at its front before returning the far pointer.
pub fn get_mode_name_abi(m: &mut dyn Machine) {
    let query = (m.reg(Reg::Ax) & 0xFF00) | 2;
    let mode = m.arg16(0);
    dispatch_values(m, 0, &[(Reg::Ax, query), (Reg::Cx, mode)]);
    let name = m.ref_plus(m.buffer(), 1);
    m.set_ref_result(name);
}

/// Ask operation fifty for the current mode descriptor, select one callback
/// offset from that descriptor, and invoke it in the descriptor's segment.
///
/// The callback runs with the graphics driver's data block in DS. Its one
/// value arrives in AX rather than on the stack. The surrounding GRAPH
/// wrapper preserves SI and DI across both calls.
fn mode_callback(
    m: &mut dyn Machine,
    field: u32,
    request_ax: u16,
    callback_ax: Option<u16>,
) -> u16 {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let (si, di) = (m.reg(Reg::Si), m.reg(Reg::Di));

    m.set_reg(Reg::Ax, request_ax);
    dispatch_values(m, 0x32, &[]);
    let descriptor = m.bytes_of(m.buffer());
    let callback_offset = m.read16(descriptor + field);
    m.set_reg(Reg::Bx, callback_offset);
    let callback = m.buffer();
    if let Some(value) = callback_ax {
        m.set_reg(Reg::Ax, value);
    }
    // The original does not restore SI between the descriptor query and its
    // callback. The outer wrapper restores the caller's SI only afterwards.
    m.set_reg(Reg::Si, 0x32);
    m.call_through(callback, data);
    let answer = m.reg(Reg::Ax);

    m.set_reg(Reg::Si, si);
    m.set_reg(Reg::Di, di);
    answer
}

/// Original: MAJIK+0x01B4E (0810:1B4E), entered by far call.
///
/// Select the mode descriptor's visual-page callback at offset twelve.
pub fn set_visual_page_abi(m: &mut dyn Machine) {
    let page = m.arg16(0) & 0x00FF;
    mode_callback(m, 12, page, Some(page));
}

/// Original: MAJIK+0x01B71 (0810:1B71), entered by far call.
///
/// Select the mode descriptor's active-page callback at offset ten.
pub fn set_active_page_abi(m: &mut dyn Machine) {
    let page = m.arg16(0) & 0x00FF;
    mode_callback(m, 10, page, Some(page));
}

/// Original: MAJIK+0x01B97 (0810:1B97), entered by far call.
///
/// Select the mode descriptor's write-mode callback at offset fourteen.
pub fn set_write_mode_abi(m: &mut dyn Machine) {
    let mode = m.arg16(0) & 0x00FF;
    set_write_mode(m, mode);
}

pub fn set_write_mode(m: &mut dyn Machine, mode: u16) {
    mode_callback(m, 14, mode, Some(mode));
}

/// Original: MAJIK+0x01C0A (0810:1C0A), entered by far call.
///
/// Compute the storage needed for a captured rectangle. The horizontal span
/// is rounded up to whole bytes. Operation fifty returns a mode descriptor
/// whose field at offset eight is a callback offset in the descriptor's own
/// segment; that callback supplies the scanline multiplier. The product of
/// both values and the inclusive height gets a six-byte header. Any 16-bit
/// overflow is reported as zero.
pub fn image_size_abi(m: &mut dyn Machine) {
    let absolute_span = |first: u16, second: u16| {
        let difference = second.wrapping_sub(first);
        if (difference as i16) < 0 {
            difference.wrapping_neg()
        } else {
            difference
        }
    };

    let width = absolute_span(m.arg16(0), m.arg16(2))
        .wrapping_add(1)
        .wrapping_add(7)
        >> 3;
    let height = absolute_span(m.arg16(1), m.arg16(3)).wrapping_add(1);
    let stride = mode_callback(m, 8, width, None);
    let size = u32::from(width)
        .wrapping_mul(u32::from(stride))
        .wrapping_mul(u32::from(height))
        .wrapping_add(6);
    m.set_reg(
        Reg::Ax,
        if size > u32::from(u16::MAX) {
            0
        } else {
            size as u16
        },
    );
}

/// Original: MAJIK+0x01FD2 (0810:1FD2), entered by far call.
///
/// Install one RGB palette entry. The top bit distinguishes RGB component
/// values from the indexed-palette form of the same driver operation.
pub fn set_rgb_palette_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[
                (0, Load::Word(Reg::Ax)),
                (1, Load::Word(Reg::Bx)),
                (2, Load::Word(Reg::Cx)),
                (3, Load::Word(Reg::Dx)),
            ],
            raised: Some((Reg::Ax, 0x8000)),
            ..plain(0x1A)
        },
    );
}

/// Original: MAJIK+0x01FF8 (0810:1FF8), entered by far call.
///
/// Install one indexed palette entry. Only the low byte of the index reaches
/// the driver; the colour value remains a whole word.
pub fn set_palette_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::ZeroExtended(Reg::Ax)), (1, Load::Word(Reg::Bx))],
            ..plain(0x1A)
        },
    );
}

/// Original: MAJIK+0x0205B (0810:205B), entered by far call.
///
/// Flood fill is the exceptional public driver wrapper: command forty-four
/// runs on a stack owned by the active BGI workspace. The workspace stores a
/// base offset, segment, and byte count at offsets twelve, fourteen, and
/// sixteen. The wrapper leaves two bytes unused at the top, saves its old
/// stack beneath that, calls the driver, then restores the caller's stack.
pub fn flood_fill_abi(m: &mut dyn Machine) {
    const WORKSPACE_POINTER: u32 = 0x6FB;
    const STACK_BASE: u32 = 0x0C;
    const STACK_SEGMENT: u32 = 0x0E;
    const STACK_BYTES: u32 = 0x10;

    let data = m.block_at(m.image(DRIVER_BLOCK));
    let bytes = m.bytes_of(data);
    let target = m.read_ref(bytes + DISPATCH);
    let workspace = m.read_ref(bytes + WORKSPACE_POINTER);
    let workspace_bytes = m.bytes_of(workspace);
    let stack_base = m.read16(workspace_bytes + STACK_BASE);
    let stack_segment = m.read16(workspace_bytes + STACK_SEGMENT);
    let stack_bytes = m.read16(workspace_bytes + STACK_BYTES);
    let stack_top = stack_base.wrapping_add(stack_bytes).wrapping_sub(2);
    let alternate_stack = m.ref_plus(m.block_at(workspace_bytes + STACK_SEGMENT), stack_top);
    let return_site = m.ref_within(0, 0x2093);
    let (si, di) = (m.reg(Reg::Si), m.reg(Reg::Di));

    // LES SI,[workspace] leaves ES naming the workspace while the public
    // arguments occupy AX, BX, and CX. DX still contains the alternate SS
    // when the driver is entered.
    m.set_buffer(workspace);
    m.set_reg(Reg::Ax, m.arg16(0));
    m.set_reg(Reg::Bx, m.arg16(1));
    m.set_reg(Reg::Cx, m.arg16(2));
    m.set_reg(Reg::Dx, stack_segment);
    m.set_reg(Reg::Si, 0x2C);
    m.call_through_on_stack(target, data, alternate_stack, 8, return_site);

    m.set_reg(Reg::Si, si);
    m.set_reg(Reg::Di, di);
}

/// Original: MAJIK+0x01F3E (0810:1F3E), entered by far call.
///
/// The same query as [`read_driver_value_abi`] -- operation fifty-eight with AL
/// cleared -- answering from BX instead of CX. One driver call, two wrappers,
/// two different halves of the answer.
pub fn read_driver_other_value_abi(m: &mut dyn Machine) {
    let value = read_driver_other_value(m);
    m.set_reg(Reg::Ax, value);
}

pub fn read_driver_other_value(m: &mut dyn Machine) -> u16 {
    let cleared = m.reg(Reg::Ax) & 0xFF00;
    dispatch_values(m, 0x3A, &[(Reg::Ax, cleared)]);
    m.reg(Reg::Bx)
}

/// Original: MAJIK+0x01F59 (0810:1F59), entered by far call.
///
/// Operation fifty-eight again, this time asked with AL set rather than
/// cleared, and answering with the whole pointer the driver left behind.
pub fn read_driver_pointer_abi(m: &mut dyn Machine) {
    let value = read_driver_pointer(m);
    m.set_ref_result(value);
}

pub fn read_driver_pointer(m: &mut dyn Machine) -> Ref {
    dispatch_values(m, 0x3A, &[(Reg::Ax, 1)]);
    m.buffer()
}

/// Original: MAJIK+0x01F97 (0810:1F97), entered by far call.
///
/// Operation nought with AL set, answering from CX.
///
/// **Not registered as a port**: it answers two where the original answers
/// three, so the driver is being asked something subtly different. Not yet
/// established what.
#[allow(dead_code)]
pub fn read_driver_size_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            fixed: Some((Reg::Ax, 1)),
            answers_with: Some(Reg::Cx),
            ..plain(0)
        },
    );
}

/// Original: MAJIK+0x01CFF (0810:1CFF), entered by far call.
///
/// Operation two, which puts a pointer into the driver's own state rather than
/// into a register -- so the driver keeps it after the call rather than being
/// handed it for the duration of one.
///
/// **Not registered as a port.** Installed, it makes the driver write different
/// bytes than the original does, so something handed over differs -- and since
/// the pointer goes into the driver's state rather than a register, the
/// difference shows up in what the driver then does rather than at the boundary.
/// Which of the two is wrong is not established, so it waits.
#[allow(dead_code)]
pub fn give_driver_pointer_abi(m: &mut dyn Machine) {
    dispatch(
        m,
        &Wrapper {
            arguments: &[(0, Load::StoredPointer(0x6FB))],
            ..plain(2)
        },
    );
}

/// Original: MAJIK+0x020A0 (0810:20A0), entered by far call, 17 times.
///
/// Set two driver settings, one per dispatch.
///
/// The first writes the caller's second argument into one setting and hands
/// the *other* setting to the driver alongside it -- so the driver is always
/// told both, whichever one changed. The second writes the first argument and
/// hands that same value in both halves of AX.
///
/// Two dispatches rather than one, so a caller cannot set one without the
/// other: the pair is the operation.
pub fn set_two_settings_abi(m: &mut dyn Machine) {
    let (first, second) = (m.arg16(0), m.arg16(1));
    set_two_settings(m, first, second);
}

pub fn set_two_settings(m: &mut dyn Machine, first: u16, second: u16) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let base = m.bytes_of(data);

    m.write8(base + 0x2B9, second as u8);
    let paired = m.read8(base + 0x2B8);
    let both = (u16::from(second as u8) << 8) | u16::from(paired);
    dispatch_values(m, 0x1E, &[(Reg::Ax, both)]);

    m.write8(base + 0x2BC, first as u8);
    let doubled = (first & 0x00FF) * 0x0101;
    dispatch_values(m, 0x20, &[(Reg::Ax, doubled)]);
}

/// Original: MAJIK+0x02157 (0810:2157), entered by far call, twice.
///
/// Operation thirty-six over a rectangle, with the top bit of the first
/// coordinate raised.
///
/// The bit is set *after* the coordinate is loaded, so it is a flag carried
/// alongside a coordinate rather than part of it -- which means the coordinate
/// itself cannot use the whole word, and a position beyond thirty-two thousand
/// would be read as the flag.
pub fn draw_flagged_rectangle_abi(m: &mut dyn Machine) {
    let v = (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));
    draw_flagged_rectangle(m, v.0, v.1, v.2, v.3);
}

pub fn draw_flagged_rectangle(m: &mut dyn Machine, left: u16, right: u16, top: u16, bottom: u16) {
    dispatch_values(
        m,
        0x24,
        &[
            (Reg::Ax, left | 0x8000),
            (Reg::Bx, right),
            (Reg::Cx, top),
            (Reg::Dx, bottom),
        ],
    );
}

/// Original: MAJIK+0x02032 (0810:2032), entered by far call, 5 times.
///
/// Operation thirty-four, which records two of its arguments in the driver's
/// own state as well as handing them over -- so the driver keeps them after the
/// call and the next operation sees them without being told again.
pub fn draw_recorded_abi(m: &mut dyn Machine) {
    let values = (m.arg16(0), m.arg16(1), m.arg16(2));
    draw_recorded(m, values.0, values.1, values.2);
}

pub fn draw_recorded(m: &mut dyn Machine, first: u16, second: u16, third: u16) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let base = m.bytes_of(data);
    m.write8(base + 0x2BB, first as u8);
    m.write8(base + 0x6FA, third as u8);
    dispatch_values(
        m,
        0x22,
        &[
            (Reg::Ax, first),
            (Reg::Bx, second),
            (Reg::Cx, third & 0x00FF),
        ],
    );
}

/// Original: MAJIK+0x01AAD (0810:1AAD), entered by far call.
///
/// Operation fifty-six over a rectangle, flagged when the caller passes nought.
///
/// The flag is raised on the *absence* of the fifth argument, not its presence,
/// so passing nothing asks for something rather than for nothing. Reading the
/// condition the other way round would invert what every caller gets.
pub fn draw_rectangle_variant_abi(m: &mut dyn Machine) {
    let v = (m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3), m.arg16(4));
    draw_rectangle_variant(m, v.0, v.1, v.2, v.3, v.4);
}

pub fn draw_rectangle_variant(
    m: &mut dyn Machine,
    left: u16,
    top: u16,
    right: u16,
    bottom: u16,
    flag: u16,
) {
    // Raised on the absence of the flag, not its presence.
    let first = if flag & 0x00FF == 0 {
        left | 0x8000
    } else {
        left
    };
    dispatch_values(
        m,
        0x38,
        &[
            (Reg::Ax, first),
            (Reg::Bx, top),
            (Reg::Cx, right),
            (Reg::Dx, bottom),
        ],
    );
}

/// Original: MAJIK+0x01BBA (0810:1BBA), entered by far call.
///
/// Set a colour, then draw with a fixed setting.
///
/// The second setting is written as a bare constant rather than taken from the
/// caller, so this operation always draws in the same style whatever it is
/// asked for -- the only thing the caller chooses is the colour and the buffer.
pub fn draw_fixed_style_abi(m: &mut dyn Machine) {
    let buffer = m.ref_arg(0);
    let colour = m.arg16(2);
    draw_fixed_style(m, buffer, colour);
}

pub fn draw_fixed_style(m: &mut dyn Machine, buffer: Ref, requested: u16) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let base = m.bytes_of(data);

    let colour = requested as u8;
    m.write8(base + 0x2B9, colour);
    let paired = m.read8(base + 0x2B8);
    let both = (u16::from(colour) << 8) | u16::from(paired);
    dispatch_values(m, 0x1E, &[(Reg::Ax, both)]);

    const FIXED_STYLE: u8 = 0x0C;
    m.write8(base + 0x2BC, FIXED_STYLE);
    m.set_buffer(buffer);
    dispatch_values(m, 0x20, &[(Reg::Ax, 0xFFFF)]);
}

/// Original: MAJIK+0x0217D (0810:217D), entered by far call, 50 times from 5
/// sites.
///
/// Draw a string, measuring it first.
///
/// The length handed to the driver excludes the terminator, so the driver is
/// told how many characters to draw rather than how many bytes it was given.
/// The answer is whatever the driver left in the pointer register, not the
/// string that went in -- so a driver that advanced past what it drew reports
/// where it stopped.
pub fn draw_string_abi(m: &mut dyn Machine) {
    let text = m.ref_arg(0);
    let length = text_length(m, m.bytes_of(text));
    m.set_buffer(text);
    dispatch_values(m, 0x28, &[(Reg::Cx, length)]);

    let left = m.reg(Reg::Bx);
    m.set_reg(Reg::Ax, left);
}

/// Original: MAJIK+0x021AA (0810:21AA), entered by far call.
///
/// Measure the one-character sample stored immediately before this routine and
/// return the height the driver leaves in CX.
pub fn text_height_abi(m: &mut dyn Machine) {
    const HEIGHT_SAMPLE: u16 = 0x21A8;

    let sample = m.ref_within(0, HEIGHT_SAMPLE);
    m.set_buffer(sample);
    dispatch_values(m, 0x28, &[(Reg::Cx, 1)]);
    m.set_reg(Reg::Ax, m.reg(Reg::Cx));
}

/// Original: MAJIK+0x021CB (0810:21CB), entered by far call.
///
/// Query a pixel and return only the low byte of the driver's DX result.
pub fn get_pixel_abi(m: &mut dyn Machine) {
    let (x, y) = (m.arg16(0), m.arg16(1));
    dispatch_values(m, 0x2E, &[(Reg::Ax, x), (Reg::Bx, y)]);
    m.set_reg(Reg::Ax, m.reg(Reg::Dx) & 0x00FF);
}

/// Original: MAJIK+0x0109D (0810:109D), entered by far call, 12 times.
///
/// Start a fresh drawing: reset the driver, then move to the origin.
///
/// The move is to nought and nought rather than to anywhere remembered, so
/// whatever the current position was is discarded -- this is a beginning and
/// not a continuation.
pub fn begin_drawing_abi(m: &mut dyn Machine) {
    dispatch_values(m, 4, &[]);
    crate::shims::turbo_c::move_to(m, 0, 0);
}

/// Measure a string, not counting its terminator.
fn text_length(m: &dyn Machine, at: u32) -> u16 {
    let mut length = 0u16;
    while m.read8(at + u32::from(length)) != 0 {
        length += 1;
    }
    length
}

/// Original: MAJIK+0x020D0 (0810:20D0), entered by far call, 51 times from 4
/// sites.
///
/// Draw a string at a point: go there, then draw.
///
/// Two dispatches, and the move is not the one the port's own move makes -- it
/// goes straight to the driver without recording the position, so drawing text
/// somewhere does not leave the drawing position there afterwards.
pub fn draw_string_at_abi(m: &mut dyn Machine) {
    let (x, y) = (m.arg16(0), m.arg16(1));
    dispatch_values(m, 8, &[(Reg::Ax, x), (Reg::Bx, y)]);

    let text = m.ref_arg(2);
    let length = text_length(m, m.bytes_of(text));
    m.set_buffer(text);
    dispatch_values(m, 0x26, &[(Reg::Cx, length)]);
}

/// Original: MAJIK+0x0220C (0810:220C), entered by far call, 26 times from 3
/// sites.
///
/// Ask the driver about a rectangle, and tell the caller how big it was.
///
/// The corners are sorted rather than rejected, so a rectangle given the wrong
/// way round is quietly turned around -- and the size written back is the
/// *normalised* one, so a caller that passed its corners backwards is handed a
/// positive size rather than told it made a mistake.
pub fn measure_rectangle_abi(m: &mut dyn Machine) {
    let extent = port::display::normalise_rectangle(m.arg16(0), m.arg16(1), m.arg16(2), m.arg16(3));
    let into = m.ref_arg(4);
    let at = m.bytes_of(into);
    m.write16(at, extent.width);
    m.write16(at + 2, extent.height);

    m.set_buffer(into);
    dispatch_values(
        m,
        0x34,
        &[
            (Reg::Cx, extent.left),
            (Reg::Dx, extent.top),
            (Reg::Si, extent.width),
            (Reg::Di, extent.height),
        ],
    );
}

/// Where the current font is found in the driver's data, the pair of sizes
/// within it, and a fallback the special case uses instead.
const FONT_POINTER: u32 = 0x2B4;
const FONT_SIZES: u32 = 0x10;
const FONT_KIND: u32 = 1;
const FALLBACK_SIZE: u32 = 0x2B2;
/// The kind of font the special case does *not* apply to.
const FONT_KIND_EXCLUDED: u8 = 3;
/// Both sizes are packed into one word with the top bit of each unused.
const SIZE_MASK: u16 = 0x7F7F;

/// Original: MAJIK+0x02106 (0810:2106), entered by far call, twice.
///
/// Work out how large text will be, and tell the driver.
///
/// Both dimensions live in one word with the top bit of each byte unused, so
/// they are masked before being scaled -- a font that set those bits would
/// otherwise be scaled to something enormous.
///
/// The scaling is an eight-bit multiply, which cannot overflow into the high
/// half, so a large font at a large scale wraps rather than growing. And the
/// special case throws the scaled width away entirely, substituting the scale
/// itself and a fallback size -- so for most fonts the answer is not the
/// product that was just computed.
pub fn text_metrics_abi(m: &mut dyn Machine) {
    let (font, direction, size) = (m.arg16(0), m.arg16(1), m.arg16(2));
    set_text_style(m, font, direction, size);
}

pub fn set_text_style(m: &mut dyn Machine, font_number: u16, direction: u16, size: u16) {
    let data = m.block_at(m.image(DRIVER_BLOCK));
    let base = m.bytes_of(data);
    let font = m.read_ref(base + FONT_POINTER);
    // `LES BX,[font]` leaves ES naming the font when BX is repurposed for the
    // scaled width. The driver is allowed to observe that segment.
    m.set_buffer(font);
    let at = m.bytes_of(font);

    let packed = m.read16(at + FONT_SIZES) & SIZE_MASK;
    let scale = u16::from(size as u8);
    // An eight-bit multiply, so a large font at a large scale wraps rather than
    // growing past a word.
    let tall = u16::from((packed >> 8) as u8).wrapping_mul(scale);
    let mut wide = u16::from(packed as u8).wrapping_mul(scale);

    let first = font_number as u8;
    let second = direction as u8;
    let requested = (u16::from(second) << 8) | u16::from(first);
    // The scale sits in the low half of a register whose high half the caller
    // left there, and the multiply above is too narrow to have disturbed it.
    let mut other = (m.reg(Reg::Dx) & 0xFF00) | scale;

    if first != 0 && m.read8(at + FONT_KIND) != FONT_KIND_EXCLUDED {
        wide = scale;
        other = m.read16(base + FALLBACK_SIZE);
    }

    dispatch_values(
        m,
        0x24,
        &[
            (Reg::Ax, requested),
            (Reg::Bx, wide),
            (Reg::Cx, tall),
            (Reg::Dx, other),
        ],
    );
}

/// The runtime's driver registry, in the data block at DS 0x47F3: a mode word,
/// the graphics errno, how many drivers the table holds, and the table itself
/// -- twenty-six bytes an entry, the name first, the loaded address at +0xD.
const REGISTRY_BLOCK: u32 = 0x3_FE30;
const REGISTRY_MODE: u32 = 0x2C1;
const GRAPHICS_ERRNO: u32 = 0x2AE;
const DRIVER_COUNT: u32 = 0x2FE;
const DRIVER_NAMES: u32 = 0x309;
const DRIVER_POINTERS: u32 = 0x316;
const DRIVER_ENTRY_BYTES: u16 = 0x1A;
/// A driver file opens with "pk", carries its version at +0x86/+0x88, and its
/// name eleven bytes into the header block at +0x80.
const DRIVER_MAGIC: u16 = 0x6B70;
const HEADER_BLOCK: u16 = 0x80;
const NAME_IN_HEADER: u16 = 0xB;
/// The errors, as the library numbers them.
const NOT_A_DRIVER: u16 = 0xFFFC;
const WRONG_VERSION: u16 = 0xFFEE;
const NOT_KNOWN: u16 = 0xFFF5;
/// Comparing names, and pulling the code down to a paragraph.
const COMPARE_BYTES: u16 = 0x216;
const REALIGN: u16 = 0x56F;
const NAME_BYTES: u16 = 8;

/// NOT INSTALLED: entered by a jump, not a call. The comparison proved the
/// logic right -- every instruction matched -- and the return wrong: at hook
/// entry the stack top is not a return address, so the hook's return
/// simulation pops garbage. The original is reached by a tail transfer from
/// whatever loads the file, and its retf uses a frame built further up. Same
/// category as the 0x1A0B and 0x2625 fragments: hookable only when the hook
/// can express "entered by jump".
///
/// Original: MAJIK+0x005AB (0810:05AB), entered by tail transfer.
///
/// Register a loaded graphics driver: check it is one, check its version, find
/// which table slot its name belongs to, pull its code down to a paragraph
/// boundary, and remember where it landed. Answers the slot, or an error that
/// is also left in the graphics errno.
///
/// The remembered address is the DX:AX the realigner returns -- which is why
/// that helper's exit registers were load-bearing: the segment it leaves in DX
/// is the paragraph the driver now starts at.
pub fn register_driver_abi(m: &mut dyn Machine) {
    let header = m.ref_arg(0);
    let block = m.ref_plus(header, HEADER_BLOCK);

    let fail = |m: &mut dyn Machine, error: u16| {
        m.write16(m.image(REGISTRY_BLOCK) + GRAPHICS_ERRNO, error);
        m.set_reg(Reg::Ax, error);
    };

    if m.read16(m.image(REGISTRY_BLOCK) + REGISTRY_MODE) != 3 {
        if m.read16(m.bytes_of(header)) != DRIVER_MAGIC {
            return fail(m, NOT_A_DRIVER);
        }
        let at = m.bytes_of(block);
        if m.read8(at + 6) < 2 || m.read8(at + 8) > 1 {
            return fail(m, WRONG_VERSION);
        }

        let count = m.read16(m.image(REGISTRY_BLOCK) + DRIVER_COUNT) as i16;
        let mut slot = 0i16;
        while slot < count {
            let entry = u32::from((slot as u16).wrapping_mul(DRIVER_ENTRY_BYTES));
            let table_name = m
                .ref_within(REGISTRY_BLOCK, DRIVER_NAMES as u16 + entry as u16)
                .raw();
            let header_name = m.ref_plus(block, NAME_IN_HEADER).raw();
            let target = m.ref_within(0x0_0000, COMPARE_BYTES);
            let differ = m.call_near_with(
                target,
                &[
                    NAME_BYTES,
                    table_name as u16,
                    (table_name >> 16) as u16,
                    header_name as u16,
                    (header_name >> 16) as u16,
                ],
            );
            if differ == 0 {
                let code_bytes = m.read16(m.bytes_of(block) + 4);
                let slot_ptr = block.raw();
                let file = header.raw();
                let target = m.ref_within(0x0_0000, REALIGN);
                let low = m.call_near_with(
                    target,
                    &[
                        code_bytes,
                        slot_ptr as u16,
                        (slot_ptr >> 16) as u16,
                        file as u16,
                        (file >> 16) as u16,
                    ],
                );
                let high = m.reg(Reg::Dx);
                let landed = m.image(REGISTRY_BLOCK) + DRIVER_POINTERS + entry;
                m.write16(landed, low);
                m.write16(landed + 2, high);
                m.write16(m.image(REGISTRY_BLOCK) + GRAPHICS_ERRNO, 0);
                return m.set_reg(Reg::Ax, slot as u16);
            }
            slot += 1;
        }
    }
    fail(m, NOT_KNOWN)
}

/// Original: MAJIK+0x01F97 (0810:1F97), `getmaxmode`, entered by far call.
///
/// Ask the driver how many modes it offers and answer one less -- the highest
/// usable mode index. The request sets only the low byte of AX, so the high
/// byte goes to the driver as whatever the caller left there, exactly as the
/// original leaves it.
pub fn highest_mode(m: &mut dyn Machine) -> u16 {
    let ax = (m.reg(Reg::Ax) & 0xFF00) | 1;
    dispatch_values(m, 0, &[(Reg::Ax, ax)]);
    let modes = m.reg(Reg::Cx);
    modes.wrapping_sub(1)
}

pub fn highest_mode_abi(m: &mut dyn Machine) {
    let mode = highest_mode(m);
    m.set_reg(Reg::Ax, mode);
}

/// The helper that remembers the pre-graphics video state, entered by near
/// call inside the wrapper segment, and the slot the output pointer goes in.
const REMEMBER_VIDEO_STATE: u16 = 0x1A0E;
const OUTPUT_POINTER: u32 = 0x6FB;

/// NOT INSTALLED. The first palette write of the session came out with BH=0x0E
/// where the original sends zero, so the driver's mode entry reads registers
/// this port does not reproduce -- the remember-video-state helper at 0x1A0E
/// is a state machine over the marker at driver-data 0x6FF, set by 0x1A64's
/// first entry point and skipped by its second, and the whole wrapper family
/// needs that state machine decoded together before any of it is ported. The
/// palette-content check caught it on the first run.
pub fn enter_graphics_abi(m: &mut dyn Machine) {
    let target = m.ref_within(0x0_0000, REMEMBER_VIDEO_STATE);
    m.call_near_with(target, &[]);

    let data = m.block_at(m.image(DRIVER_BLOCK));
    let slot = m.bytes_of(data) + OUTPUT_POINTER;
    let buffer = m.ref_arg(0).raw();
    m.write16(slot, buffer as u16);
    m.write16(slot + 2, (buffer >> 16) as u16);

    dispatch_values(m, 2, &[]);
}
